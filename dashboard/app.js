/* ============================================================================
 * KOSHI FLOODGUARD 2.1 - local competition dashboard
 * ----------------------------------------------------------------------------
 * Two clearly separated data sources:
 *   DEMO  : a local digital twin of the firmware logic (always labelled).
 *   LIVE  : telemetry published by the Wokwi ESP32 to a public MQTT broker,
 *           subscribed over MQTT-over-WebSocket.
 * No mock value is ever displayed under a LIVE label.
 * ==========================================================================*/
(() => {
  'use strict';

  const $ = (id) => document.getElementById(id);

  const BROKERS = {
    emqx: { url: 'wss://broker.emqx.io:8084/mqtt', label: 'broker.emqx.io' },
    hivemq: { url: 'wss://broker.hivemq.com:8884/mqtt', label: 'broker.hivemq.com' }
  };

  const STATE_ORDER = ['NORMAL', 'CAUTION', 'WARNING', 'DANGER', 'CRITICAL'];
  const STATE_CLASS = {
    NORMAL: 'normal', CAUTION: 'caution', WARNING: 'warning',
    DANGER: 'danger', CRITICAL: 'critical', SENSOR_FAILURE: 'fault'
  };

  const LIMITS = {
    caution: 35, warning: 55, danger: 75, critical: 90,
    hysteresis: 5, recoveryLevel: 30, recoveryMs: 20000,
    rapidPct: 8, rapidWindowMs: 30000, rapidHoldMs: 30000,
    mismatchPct: 20, mismatchMs: 10000, agreeMs: 10000
  };

  // -------------------------------------------------------------------------
  // DOM references
  // -------------------------------------------------------------------------
  const el = {
    sourceBadge: $('sourceBadge'),
    gaugeFill: $('gaugeFill'),
    waterValue: $('waterValue'),
    statePill: $('statePill'),
    sensorLine: $('sensorLine'),
    recoveryLine: $('recoveryLine'),
    qualityFlags: $('qualityFlags'),
    barrierArm: $('barrierArm'),
    barrierLabel: $('barrierLabel'),
    barrierAngle: $('barrierAngle'),
    barrierReason: $('barrierReason'),
    alarmNote: $('alarmNote'),
    eventList: $('eventList'),
    healthGrid: $('healthGrid'),
    linkMeta: $('linkMeta'),
    lineWater: $('lineWater'),
    lineUltra: $('lineUltra'),
    lineRain: $('lineRain'),
    modeDemo: $('modeDemo'),
    modeLive: $('modeLive'),
    waterSlider: $('waterSlider'),
    waterSliderVal: $('waterSliderVal'),
    ultraSlider: $('ultraSlider'),
    ultraSliderVal: $('ultraSliderVal'),
    rainSlider: $('rainSlider'),
    rainSliderVal: $('rainSliderVal'),
    tempSlider: $('tempSlider'),
    tempSliderVal: $('tempSliderVal'),
    humSlider: $('humSlider'),
    humSliderVal: $('humSliderVal'),
    luxSlider: $('luxSlider'),
    luxSliderVal: $('luxSliderVal'),
    linkSensors: $('linkSensors'),
    faultWater: $('faultWater'),
    faultUltra: $('faultUltra'),
    faultDht: $('faultDht'),
    demoHint: $('demoHint'),
    brokerSelect: $('brokerSelect'),
    topicInput: $('topicInput'),
    connectBtn: $('connectBtn'),
    mqttStatus: $('mqttStatus'),
    brokerState: $('brokerState'),
    deviceState: $('deviceState'),
    lastTelemetry: $('lastTelemetry'),
    subscribedTopic: $('subscribedTopic'),
    linkHint: $('linkHint'),
    ackBtn: $('ackBtn'),
    refreshBtn: $('refreshBtn'),
    clearEventsBtn: $('clearEventsBtn')
  };

  // -------------------------------------------------------------------------
  // Application state
  // -------------------------------------------------------------------------
  let mode = 'auto';              // auto | demo | live
  let currentStatus = null;
  let currentSource = 'demo';

  let liveStatus = null;
  let liveEvents = [];
  let liveHistory = [];
  let liveLastAt = 0;
  let liveEverSeen = false;
  const LIVE_HISTORY_LIMIT = 60;   // 2 s frames -> the labelled 2-minute window

  let mqttClient = null;
  let mqttConnected = false;
  let mqttTopic = 'koshi/floodguard2/sim2026';
  let mqttGeneration = 0;          // ignores events from a superseded client

  // Rendering is throttled to 1 Hz and each expensive list/chart is rebuilt
  // only when its content signature changes. The MQTT message handler still
  // renders immediately, so live data is never delayed by the timer.
  const RENDER_INTERVAL_MS = 1000;
  let lastEventsSig = '';
  let lastHealthSig = '';
  let lastChartSig = '';
  let lastFlagsSig = '';
  let lastLinkSig = '';

  // Link health is deliberately split in two: a healthy browser-to-broker
  // socket says nothing about whether the ESP32 is publishing.
  let brokerLink = 'idle';        // idle | connecting | connected | reconnecting | closed | error
  let subscribedTo = '';          // exact telemetry topic the broker accepted
  let lastTelemetrySource = '';
  let lastTelemetryBytes = 0;
  const MQTT_FRESH_MS = 20000;    // 2 s publish interval + Wokwi slowdown margin

  function mqttLog(...args) {
    // Diagnostic trail for the live link. Never includes credentials.
    console.info('[kf-mqtt]', ...args);
  }

  function fmtAge(ms) {
    if (!ms) return null;
    const s = Math.max(0, Math.floor((Date.now() - ms) / 1000));
    if (s < 60) return s + ' s ago';
    if (s < 3600) return Math.floor(s / 60) + ' min ago';
    return Math.floor(s / 3600) + ' h ago';
  }

  function updateLinkHealth() {
    if (!el.brokerState || !el.deviceState) return;
    const brokerText = {
      connecting: 'CONNECTING',
      connected: 'CONNECTED',
      reconnecting: 'RECONNECTING',
      closed: 'DISCONNECTED',
      error: 'ERROR',
      idle: 'DISCONNECTED'
    }[brokerLink] || 'DISCONNECTED';

    const age = liveLastAt ? Date.now() - liveLastAt : null;
    let device;
    let tone;
    if (age === null) {
      device = 'WAITING FOR DEVICE';
      tone = 'idle';
    } else if (age < MQTT_FRESH_MS) {
      device = 'RECEIVING LIVE DATA';
      tone = 'ok';
    } else if (brokerLink === 'connected') {
      device = 'LIVE STALE';
      tone = 'warn';
    } else {
      device = 'DEVICE DISCONNECTED';
      tone = 'bad';
    }

    const lastTelemetryText = liveLastAt
      ? `${new Date(liveLastAt).toLocaleTimeString()} · ${fmtAge(liveLastAt)} · ${lastTelemetrySource || 'unknown source'} · ${lastTelemetryBytes} B`
      : '—';
    const subscribedText = subscribedTo || `${mqttTopic}/telemetry`;
    const quiet = age === null || age >= MQTT_FRESH_MS;
    const showingDemo = mode === 'demo' || (mode === 'auto' && !liveEverSeen);
    const showHint = brokerLink === 'connected' && quiet && !showingDemo;
    const hintText = showHint
      ? (age === null
        ? 'Broker link is up but no ESP32 frame has arrived. Keep the Wokwi tab visible (Wokwi pauses a hidden simulation), run only one simulation, and press Restart in Wokwi if its serial monitor shows "[WIFI] status=0".'
        : 'Broker link is up but the ESP32 stopped publishing. Wokwi pauses a hidden tab; bring the Wokwi tab to the front, or check its serial monitor for Wi-Fi/MQTT status.')
      : '';

    const sig = [brokerText, tone, lastTelemetryText, subscribedText, showHint, hintText].join('|');
    if (sig === lastLinkSig) return;
    lastLinkSig = sig;

    el.brokerState.textContent = brokerText;
    el.brokerState.className = 'lh-v ' + (brokerLink === 'connected' ? 'ok'
      : (brokerLink === 'connecting' || brokerLink === 'reconnecting') ? 'warn' : 'bad');
    el.deviceState.textContent = device;
    el.deviceState.className = 'lh-v ' + tone;
    if (el.lastTelemetry) el.lastTelemetry.textContent = lastTelemetryText;
    if (el.subscribedTopic) el.subscribedTopic.textContent = subscribedText;
    if (el.linkHint) {
      el.linkHint.hidden = !showHint;
      if (showHint) el.linkHint.textContent = hintText;
    }
  }

  const demo = {
    start: Date.now(),
    pot: 20,
    ultraCm: 82,
    rain: 10,
    temp: 24,
    hum: 45,
    lux: 500,
    link: true,
    faultWater: false,
    faultUltra: false,
    faultDht: false,
    state: 'NORMAL',
    barrierClosed: false,
    barrierReason: 'Normal operation',
    criticalReset: false,
    alarmMuted: false,
    alarmMuteUntil: 0,
    rapidRise: false,
    rapidLast: 0,
    riseRate: 0,
    mismatch: false,
    mismatchSince: 0,
    agreeSince: 0,
    recoveryStart: 0,
    rise: [],
    lastRiseSample: 0,
    history: [],
    lastHistory: 0,
    events: [],
    scenarioTimer: null
  };

  // -------------------------------------------------------------------------
  // Small helpers
  // -------------------------------------------------------------------------
  const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));

  const num = (v, fallback = 0) => {
    const n = Number(v);
    return Number.isFinite(n) ? n : fallback;
  };

  const nowTime = () => new Date().toLocaleTimeString('en-GB', { hour12: false });

  const rainLabel = (pct) => {
    const p = num(pct);
    if (p <= 20) return 'DRY';
    if (p <= 40) return 'LIGHT';
    if (p <= 70) return 'MODERATE';
    return 'HEAVY';
  };

  const ultraLevelFromCm = (cm) => clamp(Math.round(((100 - num(cm)) / 90) * 100), 0, 100);

  const stateRank = (state) => {
    const i = STATE_ORDER.indexOf(state);
    return i < 0 ? 0 : i;
  };

  const classify = (level, previous) => {
    let severity;
    if (level >= LIMITS.critical) severity = 4;
    else if (level >= LIMITS.danger) severity = 3;
    else if (level >= LIMITS.warning) severity = 2;
    else if (level >= LIMITS.caution) severity = 1;
    else severity = 0;

    if (previous !== 'SENSOR_FAILURE' && severity < stateRank(previous)) {
      const thresholds = [0, LIMITS.caution, LIMITS.warning, LIMITS.danger, LIMITS.critical];
      const threshold = thresholds[stateRank(previous)];
      if (level > threshold - LIMITS.hysteresis) severity = stateRank(previous);
    }
    return STATE_ORDER[severity];
  };

  const faultLabel = () => {
    if (demo.faultWater && demo.faultUltra) return 'WATER+ULTRA';
    if (demo.faultWater) return 'WATER';
    if (demo.faultUltra) return 'ULTRA';
    if (demo.faultDht) return 'DHT';
    return 'NONE';
  };

  const sourceLabel = (kind, status) => {
    if (kind === 'demo') return 'DEMO MODE · SIMULATED';
    if (kind === 'live') {
      return status?.source === 'PHYSICAL_ESP32' ? 'LIVE · PHYSICAL ESP32' : 'LIVE · WOKWI ESP32';
    }
    if (kind === 'stale') return 'LIVE STALE · LAST FRAME SHOWN';
    if (kind === 'disconnected') return 'DISCONNECTED · NO LIVE LINK';
    return 'WAITING FOR LIVE TELEMETRY';
  };

  function setSource(kind, status) {
    el.sourceBadge.textContent = sourceLabel(kind, status);
    el.sourceBadge.className = 'badge source ' + kind;
  }

  function setMqttStatus(text, kind) {
    el.mqttStatus.textContent = text;
    el.mqttStatus.className = 'mqtt-status' + (kind ? ' ' + kind : '');
  }

  function syncModeButtons() {
    // While the dashboard is waiting in auto mode it is showing the demo
    // engine, so the DEMO button must be the active one.
    const showingDemo = mode === 'demo' || (mode === 'auto' && !liveEverSeen);
    el.modeDemo.classList.toggle('active', showingDemo);
    el.modeLive.classList.toggle('active', mode === 'live');
  }

  function savePrefs() {
    try {
      localStorage.setItem('kf2.prefs', JSON.stringify({
        broker: el.brokerSelect.value,
        topic: el.topicInput.value
      }));
    } catch (err) { /* storage may be unavailable; preferences are optional */ }
  }

  function loadPrefs() {
    try {
      const prefs = JSON.parse(localStorage.getItem('kf2.prefs') || '{}');
      if (prefs.broker && BROKERS[prefs.broker]) el.brokerSelect.value = prefs.broker;
      if (prefs.topic) el.topicInput.value = prefs.topic;
    } catch (err) { /* ignore malformed preferences */ }
  }

  // -------------------------------------------------------------------------
  // Demo event log and barrier helpers
  // -------------------------------------------------------------------------
  function demoEvent(type, severity, description) {
    demo.events.push({
      ts: nowTime(),
      type,
      severity,
      water: Math.round(displayWaterLevel()),
      desc: description
    });
    if (demo.events.length > 24) demo.events.shift();
  }

  function demoClose(reason) {
    if (demo.barrierClosed) return;
    demo.barrierClosed = true;
    demo.barrierReason = reason;
    demo.recoveryStart = 0;
    demoEvent('BARRIER', 'DANGER', reason);
  }

  function demoOpen(reason) {
    if (!demo.barrierClosed) return;
    demo.barrierClosed = false;
    demo.barrierReason = reason;
    demo.recoveryStart = 0;
    demoEvent('BARRIER', 'INFO', reason);
  }

  function displayWaterLevel() {
    if (!demo.faultWater && !demo.faultUltra) return Math.max(demo.pot, ultraLevelFromCm(demo.ultraCm));
    if (!demo.faultWater) return demo.pot;
    if (!demo.faultUltra) return ultraLevelFromCm(demo.ultraCm);
    return 0;
  }

  // -------------------------------------------------------------------------
  // Demo engine - mirrors the firmware state machine
  // -------------------------------------------------------------------------
  function demoStatus(now) {
    const potValid = !demo.faultWater;
    const ultraValid = !demo.faultUltra;
    const potPct = clamp(Math.round(demo.pot), 0, 100);
    const uPct = ultraLevelFromCm(demo.ultraCm);

    let fused = 0;
    let levelSource = 'NONE';
    if (potValid && ultraValid) {
      fused = Math.max(potPct, uPct);
      levelSource = potPct >= uPct ? 'POT_MAX' : 'ULTRA_MAX';
    } else if (potValid) {
      fused = potPct;
      levelSource = 'POT';
    } else if (ultraValid) {
      fused = uPct;
      levelSource = 'ULTRA';
    }
    const sensorFailure = !potValid && !ultraValid;

    // Dual-sensor disagreement, sustained 10 s.
    if (potValid && ultraValid) {
      const diff = Math.abs(potPct - uPct);
      if (diff > LIMITS.mismatchPct) {
        demo.agreeSince = 0;
        if (!demo.mismatchSince) demo.mismatchSince = now;
        if (!demo.mismatch && now - demo.mismatchSince >= LIMITS.mismatchMs) {
          demo.mismatch = true;
          demoEvent('SENSOR', 'WARN', `Sensors disagree by ${diff}% (limit 20%)`);
        }
      } else {
        demo.mismatchSince = 0;
        if (demo.mismatch) {
          if (!demo.agreeSince) demo.agreeSince = now;
          if (now - demo.agreeSince >= LIMITS.agreeMs) {
            demo.mismatch = false;
            demo.agreeSince = 0;
            demoEvent('SENSOR', 'INFO', 'Pot and ultrasonic readings agree again');
          }
        } else {
          demo.agreeSince = 0;
        }
      }
    } else {
      demo.mismatchSince = 0;
      demo.agreeSince = 0;
    }

    // Rapid-rise advisory: 8 points in 30 s, held 30 s.
    if (now - demo.lastRiseSample >= 1000) {
      demo.lastRiseSample = now;
      if (potValid || ultraValid) {
        demo.rise.push({ t: now, v: fused });
        while (demo.rise.length > 31) demo.rise.shift();
        if (demo.rise.length >= 30) {
          const oldest = demo.rise[0];
          const newest = demo.rise[demo.rise.length - 1];
          const dt = newest.t - oldest.t;
          const delta = newest.v - oldest.v;
          if (dt > 0) demo.riseRate = (delta * 60000) / dt;
          if (dt >= 25000 && dt <= 35000 && delta >= LIMITS.rapidPct) {
            if (!demo.rapidRise) {
              demo.rapidRise = true;
              demoEvent('RAPID_RISE', 'WARN', `Rise ${delta}% in ${(dt / 1000).toFixed(1)}s`);
            }
            demo.rapidLast = now;
          } else if (demo.rapidRise && now - demo.rapidLast > LIMITS.rapidHoldMs) {
            demo.rapidRise = false;
            demoEvent('RAPID_RISE', 'INFO', 'Rapid-rise advisory cleared');
          }
        }
      } else {
        demo.rise = [];
        demo.rapidRise = false;
        demo.riseRate = 0;
      }
    }

    // Warning classification.
    const next = sensorFailure ? 'SENSOR_FAILURE' : classify(fused, demo.state);
    if (next !== demo.state) {
      const previous = demo.state;
      demo.state = next;
      if (next === 'DANGER' || next === 'CRITICAL') {
        demoClose('Barrier CLOSED: dangerous water level');
        demo.alarmMuted = false;
        demo.alarmMuteUntil = 0;
        if (next === 'CRITICAL') demo.criticalReset = true;
      } else if (next === 'SENSOR_FAILURE') {
        demoClose('Barrier CLOSED: both water sensors invalid (fail-safe)');
      } else if (next === 'WARNING' && demo.rapidRise && demo.rain >= 70) {
        demoClose('Barrier CLOSED: warning + rapid rise + heavy rain');
      }
      demoEvent('STATE', ['DANGER', 'CRITICAL', 'SENSOR_FAILURE'].includes(next) ? 'DANGER'
        : (next === 'WARNING' ? 'WARN' : 'INFO'),
        `${previous} -> ${next} (water ${fused}%)`);
    }

    // Recovery: safe level, stable 20 s, sensors healthy, no unresolved reset.
    if (demo.barrierClosed) {
      const sensorsHealthy = (potValid || ultraValid) && !sensorFailure;
      const safe = ['NORMAL', 'CAUTION'].includes(demo.state) &&
        fused <= LIMITS.recoveryLevel && !demo.rapidRise && !demo.mismatch;
      if (sensorsHealthy && safe && !demo.criticalReset) {
        if (!demo.recoveryStart) demo.recoveryStart = now;
        else if (now - demo.recoveryStart >= LIMITS.recoveryMs) {
          demoOpen('Stable safe level for 20 s - barrier reopened');
        }
      } else {
        demo.recoveryStart = 0;
      }
    } else {
      demo.recoveryStart = 0;
    }

    if (demo.alarmMuted && now >= demo.alarmMuteUntil) demo.alarmMuted = false;

    // Rolling history for the chart, one sample per second.
    if (now - demo.lastHistory >= 1000) {
      demo.lastHistory = now;
      demo.history.push({
        t: now,
        w: sensorFailure ? null : fused,
        u: ultraValid ? uPct : null,
        r: Math.round(demo.rain)
      });
      if (demo.history.length > 120) demo.history.shift();
    }

    const recoveryRemaining = demo.recoveryStart
      ? Math.max(0, Math.ceil((LIMITS.recoveryMs - (now - demo.recoveryStart)) / 1000))
      : 0;

    const trusted = sensorFailure ? 'NONE' : (potValid && ultraValid ? 'BOTH' : (potValid ? 'POT' : 'ULTRA'));
    return {
      system: 'KOSHI FLOODGUARD 2.1',
      version: '2.1.0',
      mode: 'DEMO',
      source: 'LOCAL_DIGITAL_TWIN',
      waterLevel: sensorFailure ? null : fused,
      fusedValid: !sensorFailure,
      waterPotLevel: potPct,
      waterValid: potValid,
      ultrasonicDistance: ultraValid ? Math.round(demo.ultraCm) : null,
      ultrasonicWaterLevel: ultraValid ? uPct : null,
      ultrasonicValid: ultraValid,
      rainfall: Math.round(demo.rain),
      rainLabel: rainLabel(demo.rain),
      temperature: demo.faultDht ? null : demo.temp,
      humidity: demo.faultDht ? null : demo.hum,
      dhtValid: !demo.faultDht,
      lightLevel: Math.round((demo.lux / 1000) * 100),
      lightRaw: Math.round(4095 - (demo.lux / 1000) * 4095),
      lightLabel: demo.lux >= 300 ? 'DAYTIME' : (demo.lux >= 50 ? 'LOW LIGHT' : 'NIGHTTIME'),
      warning: demo.state,
      rapidRise: demo.rapidRise,
      riseRate: demo.riseRate,
      sensorMismatch: demo.mismatch,
      sensorFailure,
      levelSource,
      degradedMode: !sensorFailure && !(potValid && ultraValid),
      trustedSensor: trusted,
      barrier: demo.barrierClosed ? 'CLOSED' : 'OPEN',
      barrierAngle: demo.barrierClosed ? 100 : 15,
      barrierReason: demo.barrierReason,
      startupInterlock: false,
      recoveryActive: Boolean(demo.recoveryStart),
      recoveryRemaining,
      warningCombination: demo.state === 'WARNING' && demo.rapidRise && demo.rain >= 70,
      criticalReset: demo.criticalReset,
      alarmMuted: demo.alarmMuted,
      sensorHealth: sensorFailure ? 'BOTH_FAULT' : (!potValid ? 'WATER_FAULT' : (!ultraValid ? 'ULTRA_FAULT' : (demo.faultDht ? 'DHT_FAULT' : 'OK'))),
      waterSensorStatus: potValid ? 'SIMULATED' : 'FAULT',
      ultrasonicStatus: ultraValid ? 'SIMULATED' : 'FAULT',
      dhtStatus: demo.faultDht ? 'FAULT' : 'SIMULATED',
      rainStatus: 'SIMULATED',
      lightStatus: 'SIMULATED',
      remoteControl: false,
      wifi: 'DEMO',
      ip: 'local simulation',
      rssi: 0,
      sdCard: 'DEMO',
      rtc: 'BROWSER',
      // A connected browser socket is not device telemetry. Keep the demo
      // health row explicitly simulated; the link-health block reports the
      // broker socket separately.
      mqtt: 'DEMO',
      timestamp: new Date().toLocaleString('en-GB', { hour12: false }),
      uptime: Math.max(0, Math.floor((now - demo.start) / 1000)),
      injectedFault: faultLabel()
    };
  }

  // -------------------------------------------------------------------------
  // Demo acknowledgement and scenarios
  // -------------------------------------------------------------------------
  function demoAck() {
    const now = Date.now();
    if (demo.state === 'NORMAL' && !demo.criticalReset) {
      demoEvent('ACK', 'INFO', 'Acknowledgment ignored - no active warning');
      return;
    }
    if (demo.criticalReset && ['NORMAL', 'CAUTION'].includes(demo.state)) {
      demo.criticalReset = false;
      demo.recoveryStart = now;
      demoEvent('ACK', 'INFO', 'Critical reset acknowledged - 20 s stability check started');
      return;
    }
    if (demo.alarmMuted) {
      demo.alarmMuted = false;
      demo.alarmMuteUntil = 0;
      demoEvent('ACK', 'INFO', 'Audible alarm unmuted by operator');
    } else {
      demo.alarmMuted = true;
      demo.alarmMuteUntil = now + 60000;
      demoEvent('ACK', 'INFO', 'Audible alarm muted 60 s - visual warnings remain active');
    }
  }

  function stopScenarioTimer() {
    if (demo.scenarioTimer) {
      clearInterval(demo.scenarioTimer);
      demo.scenarioTimer = null;
    }
  }

  function setScenarioActive(button) {
    document.querySelectorAll('#scenarioRow button').forEach((b) => b.classList.remove('active'));
    if (button) button.classList.add('active');
  }

  function setDemoValues(pot, ultraCm, rain, temp, hum, lux) {
    if (pot !== undefined) demo.pot = pot;
    if (ultraCm !== undefined) demo.ultraCm = ultraCm;
    if (rain !== undefined) demo.rain = rain;
    if (temp !== undefined) demo.temp = temp;
    if (hum !== undefined) demo.hum = hum;
    if (lux !== undefined) demo.lux = lux;
    syncSlidersFromDemo();
  }

  function syncSlidersFromDemo() {
    el.waterSlider.value = String(Math.round(demo.pot));
    el.ultraSlider.value = String(Math.round(demo.ultraCm));
    el.rainSlider.value = String(Math.round(demo.rain));
    el.tempSlider.value = String(Math.round(demo.temp));
    el.humSlider.value = String(Math.round(demo.hum));
    el.luxSlider.value = String(Math.round(demo.lux));
    updateSliderLabels();
  }

  function updateSliderLabels() {
    el.waterSliderVal.textContent = Math.round(demo.pot) + '%';
    el.ultraSliderVal.textContent = Math.round(demo.ultraCm) + ' cm';
    el.rainSliderVal.textContent = Math.round(demo.rain) + '%';
    el.tempSliderVal.textContent = Math.round(demo.temp) + ' °C';
    el.humSliderVal.textContent = Math.round(demo.hum) + '%';
    el.luxSliderVal.textContent = Math.round(demo.lux) + ' lux';
  }

  function ensureDemoMode() {
    if (mode !== 'demo') {
      mode = 'demo';
      demo.rise = [];
      demo.lastRiseSample = 0;
      demo.recoveryStart = 0;
      syncModeButtons();
    }
  }

  function applyScenario(name, button) {
    ensureDemoMode();
    stopScenarioTimer();
    setScenarioActive(button);
    el.demoHint.textContent = '';

    switch (name) {
      case 'normal':
        setDemoValues(20, 82, 10, 24, 45, 500);
        demo.faultWater = false; demo.faultUltra = false; demo.faultDht = false;
        el.faultWater.checked = false; el.faultUltra.checked = false; el.faultDht.checked = false;
        if (demo.criticalReset) el.demoHint.textContent = 'Critical reset outstanding — press ACK when safe.';
        break;
      case 'caution':
        setDemoValues(40, 64, 10, 24, 45, 500);
        break;
      case 'warning':
        setDemoValues(65, 42, 10, 24, 45, 500);
        break;
      case 'danger':
        setDemoValues(80, 28, 10, 24, 45, 500);
        break;
      case 'critical':
        setDemoValues(95, 15, 10, 24, 45, 500);
        break;
      case 'heavy':
        setDemoValues(20, 82, 90, 24, 45, 500);
        el.demoHint.textContent = 'Rain is context only — the flood state must not rise by itself.';
        break;
      case 'mismatch':
        setDemoValues(80, 55, 10, 24, 45, 500);
        demo.link = false;
        el.linkSensors.checked = false;
        el.demoHint.textContent = 'Independent sensors; SENSOR CHECK appears after 10 s of >20% disagreement.';
        break;
      case 'rapid': {
        setDemoValues(20, 82, 10, 24, 45, 500);
        const started = Date.now();
        const from = demo.pot;
        demo.scenarioTimer = setInterval(() => {
          const progress = Math.min(1, (Date.now() - started) / 10000);
          const value = from + (70 - from) * progress;
          demo.pot = value;
          if (demo.link) demo.ultraCm = 100 - 0.9 * value;
          syncSlidersFromDemo();
          if (progress >= 1) stopScenarioTimer();
        }, 250);
        el.demoHint.textContent = 'Water rising 20→70% in 10 s; the 8-point/30 s advisory appears once the window fills.';
        break;
      }
      case 'failure':
        demo.faultWater = true;
        demo.faultUltra = true;
        el.faultWater.checked = true;
        el.faultUltra.checked = true;
        el.demoHint.textContent = 'Both water sensors invalid — fail-safe barrier closure and fault pattern.';
        break;
      case 'recovery':
        setDemoValues(20, 82, 10, 24, 45, 500);
        demo.faultWater = false; demo.faultUltra = false; demo.faultDht = false;
        el.faultWater.checked = false; el.faultUltra.checked = false; el.faultDht.checked = false;
        demo.mismatch = false;
        demo.rapidRise = false;
        demo.rise = [];
        el.demoHint.textContent = demo.criticalReset
          ? 'Press ACK to clear the critical reset, then hold safe for 20 s.'
          : 'Safe level: recovery countdown runs for 20 s before the barrier opens.';
        break;
      case 'ack':
        demoAck();
        el.demoHint.textContent = 'Acknowledgment never removes the visual warning or reopens the barrier while unsafe.';
        break;
      default:
        break;
    }
    renderDemo();
  }

  // -------------------------------------------------------------------------
  // Rendering
  // -------------------------------------------------------------------------
  function setMetric(id, value, sub, tone) {
    const card = $(id);
    if (!card) return;
    const v = card.querySelector('.v');
    const s = card.querySelector('.s');
    if (v) v.textContent = value;
    if (s && sub !== undefined) s.textContent = sub;
    card.className = 'metric' + (tone ? ' ' + tone : '');
  }

  function addFlag(text, kind) {
    const span = document.createElement('span');
    span.className = 'flag ' + (kind || '');
    span.textContent = text;
    el.qualityFlags.appendChild(span);
  }

  function barrierReason(status) {
    if (status.barrierReason) {
      return status.barrierReason.replace(/^Barrier (CLOSED|OPEN):\s*/i, '');
    }
    if (status.startupInterlock) return 'Startup interlock — checks in progress';
    if (status.criticalReset) return 'Critical event — local reset required';
    if (status.degradedMode) return 'Degraded mode — one water sensor trusted';
    if (status.sensorFailure) return 'Fail-safe: sensor failure';
    if (status.barrier !== 'CLOSED') return 'Normal operation';
    if (status.warning === 'DANGER' || status.warning === 'CRITICAL') return 'Dangerous water level';
    if (status.sensorMismatch) return 'Safety closure: sensor check';
    if (status.rapidRise) return 'Safety closure: rapid rise';
    return 'Closed by safety logic';
  }

  function renderStatus(status, sourceKind) {
    currentStatus = status;
    currentSource = sourceKind;

    let badgeKind = sourceKind;
    if (sourceKind !== 'demo') {
      if (!mqttConnected) {
        badgeKind = (liveLastAt && (Date.now() - liveLastAt) < 20000) ? 'stale' : 'disconnected';
      } else if (!liveIsFresh()) {
        badgeKind = 'stale';
      }
    }
    setSource(badgeKind, status);

    const state = status.warning || 'NORMAL';
    const stateClass = STATE_CLASS[state] || 'normal';
    const fusedMissing = status.fusedValid === false || status.waterLevel === null || status.waterLevel === undefined;
    const water = fusedMissing ? 0 : clamp(num(status.waterLevel), 0, 100);

    el.waterValue.innerHTML = fusedMissing ? '--<small>%</small>' : water + '<small>%</small>';
    el.statePill.textContent = state.replace('_', ' ');
    el.statePill.className = 'state-pill ' + stateClass;

    el.gaugeFill.style.height = fusedMissing ? '0%' : water + '%';
    el.gaugeFill.style.background = (state === 'NORMAL')
      ? 'linear-gradient(180deg,#5ad7ff 0%,#1d9bd6 55%,#0b6ea8 100%)'
      : (state === 'CAUTION' || state === 'WARNING')
        ? 'linear-gradient(180deg,#ffd66b 0%,#e8a900 55%,#a86f00 100%)'
        : 'linear-gradient(180deg,#ff8f8f 0%,#e23c3c 55%,#9f1d1d 100%)';

    el.sensorLine.textContent = `Pot ${status.waterPotLevel ?? '—'}% · Ultrasonic ${status.ultrasonicWaterLevel ?? '—'}% · source ${status.levelSource || '—'}${status.degradedMode ? ' · DEGRADED: trusting ' + (status.trustedSensor || 'one sensor') : ''}`;

    let recovery = '';
    if (status.startupInterlock) recovery = 'STARTUP INTERLOCK — barrier stays closed until sensor checks and the 20 s recovery pass.';
    else if (status.criticalReset) recovery = 'CRITICAL RESET REQUIRED — press the LOCAL button when safe.';
    else if (status.recoveryRemaining > 0) recovery = `Recovery stable: ${status.recoveryRemaining} s / 20 s`;
    el.recoveryLine.textContent = recovery;

    const flags = [];
    if (status.startupInterlock) flags.push(['STARTUP INTERLOCK', 'on']);
    if (status.rapidRise) flags.push(['RAPID RISE', 'on']);
    if (status.warningCombination) flags.push(['WARNING COMBO', 'bad']);
    if (status.sensorMismatch) flags.push(['SENSOR CHECK', 'on']);
    if (status.sensorFailure) flags.push(['SENSOR FAILURE', 'bad']);
    if (status.degradedMode) flags.push(['DEGRADED · ' + (status.trustedSensor || 'ONE SENSOR'), 'on']);
    if (status.criticalReset) flags.push(['CRITICAL RESET', 'bad']);
    if (status.alarmMuted) flags.push(['ALARM MUTED', 'on']);
    if (status.dhtValid === false) flags.push(['DHT FAULT', 'bad']);
    if (flags.length === 0) {
      // "ALL CLEAR" is only honest at NORMAL/CAUTION. At WARNING or above,
      // show the level itself instead of a clean bill of health.
      if (state === 'NORMAL' || state === 'CAUTION') {
        flags.push(['ALL CLEAR', 'ok']);
      } else {
        flags.push([state.replace('_', ' ') + ' LEVEL',
          ['DANGER', 'CRITICAL', 'SENSOR_FAILURE'].includes(state) ? 'bad' : 'on']);
      }
    }

    const flagSig = flags.map(([text, kind]) => text + ':' + kind).join('|');
    if (flagSig !== lastFlagsSig) {
      lastFlagsSig = flagSig;
      el.qualityFlags.textContent = '';
      flags.forEach(([text, kind]) => addFlag(text, kind));
    }

    const closed = status.barrier === 'CLOSED';
    el.barrierLabel.textContent = closed ? 'CLOSED' : 'OPEN';
    el.barrierLabel.className = 'barrier-state ' + (closed ? 'closed' : 'open');
    el.barrierArm.classList.toggle('closed', closed);
    el.barrierAngle.textContent = (status.barrierAngle ?? (closed ? 100 : 15)) + '°';
    el.barrierReason.textContent = barrierReason(status);
    const remoteOk = status.remoteControl !== false;
    el.ackBtn.disabled = !remoteOk && sourceKind !== 'demo';
    if (!remoteOk && sourceKind !== 'demo') {
      el.alarmNote.textContent = 'Remote acknowledgment disabled — use the physical button.';
    } else if (status.alarmMuted) {
      el.alarmNote.textContent = 'Audible alarm muted — visual warnings remain active.';
    } else {
      el.alarmNote.textContent = sourceKind === 'demo'
        ? 'Local demo acknowledgment — no barrier override.'
        : 'Remote ACK is MUTE-ONLY; critical reset needs the local button.';
    }

    const waterTone = fusedMissing ? 'bad' : (water >= 75 ? 'bad' : (water >= 35 ? 'warn' : 'ok'));
    setMetric('mWater', fusedMissing ? '—' : water + '%',
      fusedMissing ? 'no valid water sensor' : `pot ${status.waterPotLevel ?? '—'}%`, waterTone);

    const ultraOk = status.ultrasonicValid !== false && status.ultrasonicDistance !== null && status.ultrasonicDistance !== undefined;
    setMetric('mUltra', ultraOk ? `${status.ultrasonicDistance} cm` : 'FAULT',
      ultraOk ? `${status.ultrasonicWaterLevel}% parsed` : 'no echo', ultraOk ? '' : 'bad');

    setMetric('mRain', `${status.rainfall ?? '—'}%`,
      `${status.rainLabel || '—'} · context only`, (num(status.rainfall) >= 70 ? 'warn' : ''));

    const dhtOk = status.dhtValid !== false && status.temperature !== null && status.temperature !== undefined;
    const dhtName = status.source === 'PHYSICAL_ESP32' ? 'DHT11' : 'DHT22';
    setMetric('mTemp', dhtOk ? `${num(status.temperature).toFixed(1)} °C` : 'FAULT',
      dhtOk ? `${dhtName} online` : `${dhtName} fault`, dhtOk ? '' : 'bad');
    setMetric('mHum', dhtOk ? `${num(status.humidity).toFixed(1)}%` : 'FAULT',
      dhtOk ? 'relative humidity' : `${dhtName} fault`, dhtOk ? '' : 'bad');

    setMetric('mLight', `${status.lightLevel ?? '—'}%`,
      `${status.lightLabel || '—'} · raw ${status.lightRaw ?? '—'}`, '');

    const warnTone = ['DANGER', 'CRITICAL', 'SENSOR_FAILURE'].includes(state) ? 'bad'
      : (['CAUTION', 'WARNING'].includes(state) ? 'warn' : 'ok');
    setMetric('mWarn', state.replace('_', ' '),
      status.rapidRise ? 'rapid rise active' : 'water driven', warnTone);

    setMetric('mBarrier', status.barrier || '—',
      `${status.barrierAngle ?? '—'}° servo`, closed ? 'bad' : 'ok');

    const wifiOk = status.wifi === 'CONNECTED';
    const wifiDemo = ['DEMO', 'local simulation'].includes(status.wifi) || sourceKind === 'demo';
    setMetric('mWifi', status.wifi || '—', status.ip || '—',
      wifiDemo ? '' : (wifiOk ? 'ok' : 'bad'));

    const sdBad = ['ERROR', 'FAULT'].includes(status.sdCard) || status.rtc === 'FAULT';
    setMetric('mSd', `${status.sdCard || '—'} / ${status.rtc || '—'}`,
      `MQTT ${status.mqtt || '—'}`, sdBad ? 'bad' : (sourceKind === 'demo' ? '' : 'ok'));

    const events = sourceKind === 'demo' ? demo.events : liveEvents;
    renderEvents(events);
    renderHealth(status, sourceKind);

    if (sourceKind === 'demo') {
      el.linkMeta.textContent = `Local digital twin · simulated · ${status.timestamp} · uptime ${status.uptime}s`;
    } else {
      const age = liveLastAt ? Math.max(0, Math.floor((Date.now() - liveLastAt) / 1000)) : null;
      el.linkMeta.textContent = `MQTT ${mqttTopic}/telemetry · ${age === null ? 'no message yet' : age + ' s since last message'} · firmware clock ${status.timestamp || '—'} · ${status.mode || 'LIVE'}`;
      if (!mqttConnected) {
        el.linkMeta.textContent += ' · link DISCONNECTED — the last received frame is shown, not a live reading.';
      } else if (sourceKind === 'stale' || !liveIsFresh()) {
        el.linkMeta.textContent += ' · STALE — values are the last received frame.';
      }
    }

    const history = sourceKind === 'demo' ? demo.history : liveHistory;
    drawChart(history);
    updateLinkHealth();
  }

  function eventsSignature(events) {
    if (!Array.isArray(events) || events.length === 0) return '0';
    const first = events[0];
    const last = events[events.length - 1];
    return [events.length, first.ts, first.type, last.ts, last.type,
      last.severity, last.desc].join('|');
  }

  function renderEvents(events) {
    const sig = eventsSignature(events);
    if (sig === lastEventsSig) return;
    lastEventsSig = sig;
    el.eventList.textContent = '';
    if (!Array.isArray(events) || events.length === 0) {
      const li = document.createElement('li');
      li.className = 'empty';
      li.textContent = 'No events yet.';
      el.eventList.appendChild(li);
      return;
    }
    events.slice(-12).reverse().forEach((ev) => {
      const li = document.createElement('li');
      li.className = 'sev-' + (ev.severity || 'INFO');
      const main = document.createElement('div');
      main.className = 'ev-main';
      const strong = document.createElement('strong');
      strong.textContent = ev.type || 'EVENT';
      const span = document.createElement('span');
      span.textContent = ev.desc || '';
      main.appendChild(strong);
      main.appendChild(span);
      const time = document.createElement('time');
      time.textContent = ev.ts || '';
      li.appendChild(main);
      li.appendChild(time);
      el.eventList.appendChild(li);
    });
  }

  function renderHealth(status, sourceKind) {
    const isDemo = sourceKind === 'demo';
    const dhtName = status.source === 'PHYSICAL_ESP32' ? 'DHT11' : 'DHT22';
    const items = [
      ['Water sensor', status.waterSensorStatus || (status.waterValid === false ? 'FAULT' : (isDemo ? 'SIMULATED' : 'ONLINE')),
        isDemo ? 'simulated pot' : (status.degradedMode ? `trusting ${status.trustedSensor || 'one sensor'}` : 'water-level input')],
      ['Ultrasonic', status.ultrasonicStatus || (status.ultrasonicValid === false ? 'FAULT' : (isDemo ? 'SIMULATED' : 'ONLINE')),
        isDemo ? 'simulated HC-SR04' : 'HC-SR04 (interrupt echo)'],
      ['Rain sensor', status.rainStatus || 'SIMULATED', isDemo ? 'simulated pot' : 'rain module'],
      ['Temp / humidity', status.dhtStatus || (status.dhtValid === false ? 'FAULT' : (isDemo ? 'SIMULATED' : 'ONLINE')), dhtName],
      ['Ambient light', status.lightStatus || 'SIMULATED', isDemo ? 'simulated LDR' : 'LDR module AO'],
      ['RTC', status.rtc || (isDemo ? 'BROWSER' : 'UNKNOWN'), isDemo ? 'browser clock' : 'DS1307'],
      ['microSD', status.sdCard || 'UNKNOWN', isDemo ? 'demo only' : 'CSV logger'],
      ['Wi-Fi', status.wifi || 'UNKNOWN', isDemo ? 'no radio in demo' : 'station link'],
      ['MQTT', status.mqtt || 'UNKNOWN', isDemo ? 'local twin' : 'live telemetry']
    ];
    const sig = (isDemo ? 'demo' : 'live') + '|' +
      items.map(([label, value, detail]) => label + ':' + value + ':' + detail).join('|');
    if (sig === lastHealthSig) return;
    lastHealthSig = sig;

    el.healthGrid.textContent = '';
    items.forEach(([label, value, detail]) => {
      const div = document.createElement('div');
      div.className = 'hitem';
      const b = document.createElement('b');
      b.textContent = label;
      const span = document.createElement('span');
      span.textContent = value;
      const ok = /^(ONLINE|READY|CONNECTED)$/.test(value);
      const sim = /^(SIMULATED|DEMO|BROWSER|CONFIGURED|INITIALIZING)$/.test(value);
      span.className = ok ? 'ok' : (value === 'STALE' ? 'stale' : (sim ? 'sim' : 'bad'));
      div.title = detail;
      div.appendChild(b);
      div.appendChild(span);
      el.healthGrid.appendChild(div);
    });
  }

  function chartSignature(history) {
    if (!Array.isArray(history) || history.length === 0) return '0';
    const first = history[0];
    const last = history[history.length - 1];
    return [history.length, first.t, last.t, last.w, last.u, last.r].join('|');
  }

  function drawChart(history) {
    const sig = chartSignature(history);
    if (sig === lastChartSig) return;
    lastChartSig = sig;
    // Invalid samples are null: start a new sub-path instead of drawing a
    // false drop to zero. A gap means "no valid measurement".
    const pathFor = (key) => {
      if (!Array.isArray(history) || history.length < 1) return '';
      const n = history.length;
      let d = '';
      let penDown = false;
      history.forEach((sample, i) => {
        const raw = sample[key];
        if (raw === null || raw === undefined || !Number.isFinite(Number(raw))) {
          penDown = false;
          return;
        }
        const value = clamp(Number(raw), 0, 100);
        const x = 45 + (i * 940) / Math.max(1, n - 1);
        const y = 240 - (value / 100) * 210;
        d += `${penDown ? ' L ' : ' M '}${x.toFixed(1)},${y.toFixed(1)}`;
        penDown = true;
      });
      return d.trim();
    };
    el.lineWater.setAttribute('d', pathFor('w'));
    el.lineUltra.setAttribute('d', pathFor('u'));
    el.lineRain.setAttribute('d', pathFor('r'));
  }

  function renderWaiting() {
    setSource('waiting');
    el.waterValue.innerHTML = '--<small>%</small>';
    el.statePill.textContent = 'WAITING';
    el.statePill.className = 'state-pill waiting';
    el.gaugeFill.style.height = '0%';
    el.gaugeFill.style.background = 'linear-gradient(180deg,#2a4f72,#122a40)';
    el.sensorLine.textContent = 'No live telemetry received yet.';
    el.recoveryLine.textContent = '';
    if (lastFlagsSig !== 'AWAITING MQTT:ok') {
      lastFlagsSig = 'AWAITING MQTT:ok';
      el.qualityFlags.textContent = '';
      addFlag('AWAITING MQTT', 'ok');
    }
    el.barrierLabel.textContent = '—';
    el.barrierLabel.className = 'barrier-state open';
    el.barrierArm.classList.remove('closed');
    el.barrierAngle.textContent = '—';
    el.barrierReason.textContent = 'No live link';
    el.alarmNote.textContent = 'Live link not established.';
    ['mWater', 'mUltra', 'mRain', 'mTemp', 'mHum', 'mLight', 'mWarn', 'mBarrier', 'mWifi', 'mSd'].forEach((id) => setMetric(id, '—', 'waiting for live data', ''));
    renderEvents(liveEvents);
    renderHealth({
      waterSensorStatus: 'INITIALIZING', ultrasonicStatus: 'INITIALIZING',
      rainStatus: 'INITIALIZING', dhtStatus: 'INITIALIZING', lightStatus: 'INITIALIZING',
      rtc: 'UNKNOWN', sdCard: 'UNKNOWN', wifi: 'UNKNOWN', mqtt: 'DISCONNECTED'
    }, 'live');
    el.linkMeta.textContent = `Waiting for ${mqttTopic}/telemetry on ${BROKERS[el.brokerSelect.value]?.label || 'MQTT'}…`;
    drawChart(liveHistory);
    updateLinkHealth();
  }

  function renderDemo() {
    const status = demoStatus(Date.now());
    renderStatus(status, 'demo');
  }

  // -------------------------------------------------------------------------
  // MQTT live link
  // -------------------------------------------------------------------------
  function liveIsFresh() {
    // 2 s publish interval, with margin for Wokwi's slowed simulated clock.
    // The age is always displayed; after this window the frame is STALE.
    return liveLastAt > 0 && (Date.now() - liveLastAt) < 20000;
  }

  function onLiveTelemetry(data) {
    if (!data || typeof data !== 'object') return;
    const first = !liveEverSeen;
    liveStatus = data;
    liveLastAt = Date.now();
    lastTelemetrySource = data.source || '';
    liveEverSeen = true;
    mqttLog('telemetry timestamp', data.timestamp || 'missing', 'age 0 s');

    const w = (data.fusedValid === false || data.waterLevel === null || data.waterLevel === undefined)
      ? null : clamp(num(data.waterLevel), 0, 100);
    const u = (data.ultrasonicValid && data.ultrasonicWaterLevel !== null && data.ultrasonicWaterLevel !== undefined)
      ? clamp(num(data.ultrasonicWaterLevel), 0, 100) : null;
    const r = clamp(num(data.rainfall), 0, 100);
    liveHistory.push({ t: Date.now(), w, u, r });
    if (liveHistory.length > LIVE_HISTORY_LIMIT) liveHistory.shift();

    if (first) {
      liveEvents.push({
        ts: data.timestamp || nowTime(),
        type: 'LINK',
        severity: 'INFO',
        water: w === null ? -1 : Math.round(w),
        desc: `Live telemetry received from ${data.source === 'PHYSICAL_ESP32' ? 'the physical ESP32' : 'the Wokwi ESP32'} over MQTT`
      });
      if (liveEvents.length > 24) liveEvents.shift();
    }

    if (mode === 'auto') {
      mode = 'live';
      syncModeButtons();
    }
    if (mode === 'live') {
      renderStatus(data, liveIsFresh() ? 'live' : 'stale');
    } else {
      setMqttStatus('live data available — DEMO is active', 'connected');
    }
  }

  function onLiveEvent(data) {
    if (!data || !data.type) return;
    liveEvents.push({
      ts: data.ts || nowTime(),
      type: data.type,
      severity: data.severity || 'INFO',
      water: num(data.water),
      desc: data.desc || ''
    });
    if (liveEvents.length > 24) liveEvents.shift();
    if (mode === 'live' || (mode === 'auto' && liveIsFresh())) {
      if (mode === 'auto') { mode = 'live'; syncModeButtons(); }
      if (liveStatus) renderStatus(liveStatus, liveIsFresh() ? 'live' : 'stale');
    }
  }

  function connectMqtt() {
    mqttTopic = (el.topicInput.value || '').trim().replace(/\/+$/, '');
    if (!mqttTopic) {
      setMqttStatus('topic cannot be empty', 'error');
      return;
    }
    savePrefs();
    const broker = BROKERS[el.brokerSelect.value] || BROKERS.emqx;

    // A generation token makes events from an old client harmless after a
    // reconnect: without it, the old socket's close event can overwrite the
    // new connection's state.
    const generation = ++mqttGeneration;
    if (mqttClient) {
      try { mqttClient.end(true); } catch (err) { /* ignore shutdown errors */ }
      mqttClient = null;
    }
    mqttConnected = false;
    subscribedTo = '';
    brokerLink = 'connecting';
    updateLinkHealth();

    if (typeof mqtt === 'undefined') {
      brokerLink = 'error';
      setMqttStatus('mqtt.js did not load — check vendor/mqtt.min.js', 'error');
      updateLinkHealth();
      return;
    }

    setMqttStatus(`connecting to ${broker.label}…`, '');
    mqttLog('connecting', broker.url, 'topic', mqttTopic);
    let client;
    try {
      client = mqtt.connect(broker.url, {
        clientId: 'koshi-dash-' + Math.random().toString(16).slice(2, 10),
        clean: true,
        connectTimeout: 8000,
        reconnectPeriod: 4000,
        keepalive: 30
      });
      mqttClient = client;
    } catch (err) {
      brokerLink = 'error';
      setMqttStatus('MQTT error: ' + err.message, 'error');
      updateLinkHealth();
      return;
    }

    client.on('connect', () => {
      if (generation !== mqttGeneration) return;
      mqttConnected = true;
      brokerLink = 'connected';
      setMqttStatus(`connected · ${broker.label}`, 'connected');
      mqttLog('browser connected to broker', broker.label, 'client', client.options.clientId);
      const wanted = [mqttTopic + '/telemetry', mqttTopic + '/events'];
      mqttLog('subscribe request', wanted);
      client.subscribe(wanted, { qos: 0 }, (err, granted) => {
        if (generation !== mqttGeneration) return;
        if (err) {
          setMqttStatus('subscribe error: ' + err.message, 'error');
          mqttLog('subscribe FAILED', err.message);
        } else {
          subscribedTo = mqttTopic + '/telemetry';
          mqttLog('subscribe acknowledged', (granted || []).map((g) => `${g.topic} qos=${g.qos}`));
          showSubscribedStatus();
        }
        updateLinkHealth();
      });
    });
    client.on('reconnect', () => {
      if (generation !== mqttGeneration) return;
      mqttConnected = false;
      brokerLink = 'reconnecting';
      setMqttStatus('reconnecting…', '');
      mqttLog('reconnecting');
      updateLinkHealth();
    });
    client.on('close', () => {
      if (generation !== mqttGeneration) return;
      mqttConnected = false;
      brokerLink = 'closed';
      subscribedTo = '';
      setMqttStatus('link closed · retrying', '');
      mqttLog('link closed');
      updateLinkHealth();
    });
    client.on('error', (err) => {
      if (generation !== mqttGeneration) return;
      mqttConnected = false;
      brokerLink = 'error';
      setMqttStatus('MQTT error: ' + err.message, 'error');
      mqttLog('error', err.message);
      updateLinkHealth();
    });
    client.on('message', (topic, payload) => {
      if (generation !== mqttGeneration) return;
      const text = payload.toString();
      mqttLog('message', topic, text.length, 'B');
      let data;
      try { data = JSON.parse(text); } catch (err) {
        mqttLog('JSON parse FAILED', topic, err.message);
        return;
      }
      if (topic === mqttTopic + '/telemetry') {
        mqttLog('telemetry accepted', data && data.source, data && data.waterLevel);
        lastTelemetryBytes = text.length;
        onLiveTelemetry(data);
      } else if (topic === mqttTopic + '/events') {
        mqttLog('event accepted', data && data.type);
        onLiveEvent(data);
      } else {
        mqttLog('message ignored - unexpected topic', topic);
      }
    });
  }

  function showSubscribedStatus() {
    setMqttStatus(`connected · ${BROKERS[el.brokerSelect.value]?.label || 'MQTT'} · subscribed`, 'connected');
  }

  // -------------------------------------------------------------------------
  // Actions
  // -------------------------------------------------------------------------
  function acknowledge() {
    if (mode === 'demo' || (mode === 'auto' && !liveEverSeen)) {
      demoAck();
      renderDemo();
      return;
    }
    if (liveStatus && liveStatus.remoteControl === false) {
      el.alarmNote.textContent = 'Remote acknowledgment is disabled; use the physical button.';
      return;
    }
    if (!mqttClient || !mqttConnected) {
      el.alarmNote.textContent = 'Live link is not connected; acknowledgment was not sent.';
      return;
    }
    mqttClient.publish(mqttTopic + '/cmd', JSON.stringify({ cmd: 'ack' }));
    el.alarmNote.textContent = liveStatus?.criticalReset
      ? 'Mute-only ACK sent. The critical reset can only be cleared by the local button.'
      : 'Mute-only acknowledgment sent — the safety logic decides the result.';
    setTimeout(() => {
      if (liveStatus) renderStatus(liveStatus, liveIsFresh() ? 'live' : 'stale');
    }, 900);
  }

  function setMode(nextMode) {
    mode = nextMode;
    syncModeButtons();
    if (mode === 'demo') {
      demo.rise = [];
      demo.lastRiseSample = 0;
      demo.recoveryStart = 0;
      setMqttStatus(mqttConnected ? 'demo active · broker connected'
        : 'demo active · no broker', mqttConnected ? 'connected' : '');
      renderDemo();
      return;
    }
    if (liveStatus) {
      renderStatus(liveStatus, liveIsFresh() ? 'live' : 'stale');
      if (mqttConnected) showSubscribedStatus();
      else setMqttStatus('live mode · broker disconnected', 'error');
      return;
    }
    setMqttStatus(mqttConnected ? 'connected · waiting for telemetry'
      : 'waiting for broker', mqttConnected ? 'connected' : '');
    renderWaiting();
  }

  // -------------------------------------------------------------------------
  // Event bindings
  // -------------------------------------------------------------------------
  el.ackBtn.addEventListener('click', acknowledge);

  el.refreshBtn.addEventListener('click', () => {
    if (mode === 'demo' || (mode === 'auto' && !liveEverSeen)) renderDemo();
    else if (liveStatus) renderStatus(liveStatus, liveIsFresh() ? 'live' : 'stale');
    else renderWaiting();
  });

  el.clearEventsBtn.addEventListener('click', () => {
    if (mode === 'demo' || !liveEverSeen) {
      demo.events = [];
      renderDemo();
    } else {
      el.demoHint.textContent = 'Live events are retained for the record.';
    }
  });

  el.modeDemo.addEventListener('click', () => setMode('demo'));
  el.modeLive.addEventListener('click', () => setMode('live'));

  el.connectBtn.addEventListener('click', connectMqtt);
  el.brokerSelect.addEventListener('change', () => { savePrefs(); connectMqtt(); });
  el.topicInput.addEventListener('change', savePrefs);

  document.querySelectorAll('#scenarioRow button').forEach((button) => {
    button.addEventListener('click', () => applyScenario(button.dataset.scenario, button));
  });

  el.waterSlider.addEventListener('input', () => {
    ensureDemoMode();
    demo.pot = num(el.waterSlider.value);
    if (demo.link) demo.ultraCm = 100 - 0.9 * demo.pot;
    syncSlidersFromDemo();
    renderDemo();
  });
  el.ultraSlider.addEventListener('input', () => {
    ensureDemoMode();
    demo.ultraCm = num(el.ultraSlider.value);
    if (demo.link) {
      demo.link = false;
      el.linkSensors.checked = false;
    }
    updateSliderLabels();
    renderDemo();
  });
  el.rainSlider.addEventListener('input', () => {
    ensureDemoMode();
    demo.rain = num(el.rainSlider.value);
    updateSliderLabels();
    renderDemo();
  });
  el.tempSlider.addEventListener('input', () => {
    ensureDemoMode();
    demo.temp = num(el.tempSlider.value);
    updateSliderLabels();
    renderDemo();
  });
  el.humSlider.addEventListener('input', () => {
    ensureDemoMode();
    demo.hum = num(el.humSlider.value);
    updateSliderLabels();
    renderDemo();
  });
  el.luxSlider.addEventListener('input', () => {
    ensureDemoMode();
    demo.lux = num(el.luxSlider.value);
    updateSliderLabels();
    renderDemo();
  });

  el.linkSensors.addEventListener('change', () => {
    ensureDemoMode();
    demo.link = el.linkSensors.checked;
    if (demo.link) demo.ultraCm = 100 - 0.9 * demo.pot;
    syncSlidersFromDemo();
    renderDemo();
  });

  [el.faultWater, el.faultUltra, el.faultDht].forEach((input) => {
    input.addEventListener('change', () => {
      ensureDemoMode();
      demo.faultWater = el.faultWater.checked;
      demo.faultUltra = el.faultUltra.checked;
      demo.faultDht = el.faultDht.checked;
      renderDemo();
    });
  });

  // -------------------------------------------------------------------------
  // Timers and boot
  // -------------------------------------------------------------------------
  loadPrefs();
  syncModeButtons();
  syncSlidersFromDemo();
  demoEvent('BOOT', 'INFO', 'Demo engine ready — all values are simulated.');
  renderDemo();

  function renderTick() {
    // A hidden tab does not need a repaint. MQTT state is still updated by
    // the message handler; the next visible tick paints the latest frame.
    if (document.hidden) return;
    const now = Date.now();
    if (mode === 'demo' || (mode === 'auto' && !liveEverSeen)) {
      const status = demoStatus(now);
      renderStatus(status, 'demo');
    } else if (liveStatus && liveIsFresh()) {
      renderStatus(liveStatus, 'live');
    } else if (liveStatus) {
      renderStatus(liveStatus, 'stale');
    } else {
      renderWaiting();
    }
    updateLinkHealth();
  }

  setInterval(renderTick, RENDER_INTERVAL_MS);
  document.addEventListener('visibilitychange', () => {
    if (!document.hidden) renderTick();
  });

  setTimeout(connectMqtt, 700);

  window.addEventListener('beforeunload', () => {
    if (mqttClient) {
      try { mqttClient.end(true); } catch (err) { /* ignore */ }
    }
  });
})();
