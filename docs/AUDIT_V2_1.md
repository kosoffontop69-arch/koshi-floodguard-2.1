# Koshi FloodGuard 2.1 — Engineering Audit

**Audit date:** 2026-12-13
**Baseline:** Koshi FloodGuard 2.0 (Wokwi project 483296757987164161)
**Audited source:** `firmware/koshi_floodguard.ino` (2,199 lines in the 2.0 baseline)
**Upgrade target:** `C:\Users\KRISH\koshi-floodguard-2`

This new audit document supersedes no existing file: `docs/ARCHITECTURE.md`,
`docs/TESTING.md` and `docs/WIRING.md` remain the design/test/wiring guides and
are updated separately. This file is linked from `README.md`, `docs/TESTING.md`
and `V2_1_RELEASE_REPORT.md`.

User instruction: "Create: docs/AUDIT_V2_1.md Document: 1. Existing
architecture. 2. Existing pin configuration. 3. Actual firmware functions.
4. Existing warning state machine. 5. Barrier-control implementation.
6. Sensor acquisition and timing. 7. MQTT implementation. 8. HTTP
implementation. 9. Dashboard communication. 10. Data logging. 11. Existing
test results. 12. Confirmed bugs. 13. Potential risks. 14. Improvements
completed."

This audit was produced by reading the actual 2.0 source, the diagram, the
dashboard and the documentation, then comparing them with the observed Wokwi
behaviour. Every finding below was reproduced in the source before it was
changed.

---

## 1. Existing architecture

| Layer | 2.0 implementation |
|---|---|
| Board | ESP32 DevKit C V4, Arduino-ESP32 |
| Safety control | One cooperative `loop()` using `millis()` deadlines |
| Sensors | Water potentiometer (GPIO34), rain potentiometer (GPIO35), LDR (GPIO32), HC-SR04 (TRIG 26 / ECHO 27), DHT22 (GPIO15) |
| Outputs | LCD1602 I2C (0x27), servo barrier (GPIO13), LEDs 16/17/25, buzzer 14, ACK button 33 |
| Storage | DS1307 RTC on I2C; microSD on VSPI (CS 5, SCK 18, MISO 19, MOSI 23) |
| Connectivity | Wi-Fi `Wokwi-GUEST`, HTTP server on port 80, PubSubClient MQTT to `broker.emqx.io:1883` |
| Dashboard | Static `dashboard/` over MQTT-over-WSS; an ESP32-served copy behind the Private Gateway |
| Logging | `/sensor_log.csv`, `/event_log.csv` |

## 2. Actual pin configuration

The pin map above matched `diagram.json` and the firmware at audit time. The
DHT22 data line was on **GPIO15**, not GPIO4, because Wokwi's GPIO4 DHT timing
does not work; this was verified in 2.0 and retained in simulation mode.

## 3. Firmware functions (2.0 baseline)

`initializePins`, `initializeDisplay`, `initializeRTC`, `initializeSD`,
`initializeSensors`, `initializeWiFi`, `initializeWebServer`,
`initializeMQTT`; sensor readers; `updateSensorValidation`,
`updateRiseDetection`, `determineWarningState`; `updateBarrierServo`,
`closeBarrier`, `openBarrier`, `updateRecovery`, `handleAlarmAcknowledgment`;
`updateLEDs`, `updateBuzzer`, `updateLCD`, `serviceClock`; event/history/CSV
writers; `serviceWiFi`, `serviceMQTT`; JSON builders; HTTP handlers; serial
bench console.

## 4. Warning state machine (2.0)

States: `NORMAL`, `CAUTION`, `WARNING`, `DANGER`, `CRITICAL`,
`SENSOR_FAILURE`. Thresholds 35/55/75/90 %, hysteresis 5 %, recovery level
30 %, 20 s stable recovery. Rapid rise: +8 points in a 25–35 s window, held
30 s. Sensor disagreement: >20 % for 10 s, cleared after 10 s of agreement.
Safety fusion used the **higher** of the two valid water sensors.

## 5. Barrier control (2.0)

The servo was attached and written to `BARRIER_OPEN_ANGLE` during
`initializePins()`, followed by `delay(200)`. Closure happened on a state
transition to DANGER/CRITICAL/SENSOR_FAILURE, or on the WARNING transition
when rapid rise and heavy rain were already true. Recovery required 20 s of
safe readings and no critical latch.

## 6. Sensor acquisition and timing (2.0)

- Fast analog sensors every 200 ms.
- Ultrasonic every 500 ms using **three sequential `pulseIn()` calls** with a
  30 ms timeout each and `delay(60)` between them.
- DHT every 5 s.
- State/validation every 250 ms.
- Networking and HTTP called directly from `loop()`.

## 7. MQTT (2.0)

Plain TCP to `broker.emqx.io:1883`, topic `koshi/floodguard2/sim2026`,
client ID `koshi-fg2-XXXX`, 2 s publish interval, 15 s retry. The command
callback used `strstr(command, "ack")` and `strstr(command, "reset")`.

## 8. HTTP (2.0)

Endpoints `/`, `/api/status`, `/api/history`, `/api/events`, `/api/health`,
and unauthenticated `POST /api/ack`. CORS was `Access-Control-Allow-Origin: *`
for every response.

## 9. Dashboard (2.0)

`dashboard/index.html`, `style.css`, `app.js` with a DEMO digital twin and a
LIVE MQTT-over-WSS link. Invalid ultrasonic samples were pushed as `0` in the
live history; the chart therefore drew false drops to zero. Sensor health
showed only `ONLINE`/`FAULT`, not simulated/stale/initialising states.

## 10. Data logging (2.0)

Two CSV files with fixed headers. Rows were written synchronously from
`addEvent()` and `writeSensorLog()` inside the main loop. Invalid ultrasonic
values were written as `-1`, but the history API used `0`.

## 11. Existing test evidence

The 2.0 build passed the 14 scenarios documented in `docs/TESTING.md`,
including NORMAL/CAUTION/WARNING/DANGER/CRITICAL, rapid rise, heavy rain,
mismatch, ACK, recovery, sensor failure, logging, Wi-Fi loss and mobile
layout. Those results remain the regression baseline.

---

## 12. Confirmed bugs and risks (verified in source)

| # | Severity | Finding | Why it matters |
|---|---|---|---|
| 1 | Critical | Barrier driven **OPEN** at boot before sensors were evaluated | An unsafe road state during every restart |
| 2 | Critical | `initializeWiFi()` blocked up to 12 s before the first loop | Safety monitoring was blind during startup |
| 3 | Critical | WARNING + rapid rise + heavy rain was evaluated **only on the state transition** | The barrier could stay open if the inputs became true later |
| 4 | High | `pulseIn()` ×3 plus `delay(60)` inside the ultrasonic reader | Up to ~100 ms of blocking; the “non-blocking” claim was false |
| 5 | High | `server.handleClient()`, `serviceWiFi()` and `serviceMQTT()` ran in the safety loop | A 3 s MQTT socket timeout could stall flood control |
| 6 | High | `addEvent()` published MQTT directly from the safety loop | Network outage could delay safety logging/control |
| 7 | High | MQTT used substring matching and accepted any message containing `ack` or `reset` | Unauthenticated remote ACK could clear the critical latch |
| 8 | High | Invalid ultrasonic samples became `0` in the history API | Dashboard showed a false water-level drop |
| 9 | Medium | Rapid-rise window hardcoded `25000`/`35000` ms | Changing `RAPID_RISE_WINDOW_MS` did not change behaviour |
| 10 | Medium | Sensor health was a single boolean per sensor | No INITIALIZING/STALE/SIMULATED distinction |
| 11 | Medium | `POST /api/ack` was unauthenticated and CORS was `*` | Any origin could mute the alarm |
| 12 | Medium | CSVs had no validity/degraded/interlock columns | Invalid data could not be distinguished from zero |
| 13 | Medium | No physical/Wokwi build mode; DHT22 hardcoded | Physical DHT11 build could not be selected safely |
| 14 | Low | Critical latch could be cleared by a remote command | The local button was not the only authority |
| 15 | Low | Startup had no explicit interlock state | Operators could not tell why the barrier was closed |

## 13. Changes implemented in 2.1

1. **Fail-safe startup** — servo CLOSED in `initializePins()`, barrier closed
   before any sensor or network work, startup interlock held until a full safe
   recovery period. Wi-Fi is started asynchronously after local safety init.
2. **Continuous barrier interlocks** — `updateBarrierInterlocks()` runs every
   safety cycle and closes on sensor failure, DANGER/CRITICAL, the WARNING +
   rapid-rise + heavy-rain combination, and the critical latch.
3. **Non-blocking ultrasonic** — ECHO edge ISR records `micros()` timestamps;
   a state machine collects up to three samples over separate loop iterations,
   uses the median of valid samples, and times out after 60 ms per sample.
4. **Network isolation** — Wi-Fi, MQTT, HTTP, MQTT publish and SD CSV writes
   run in a FreeRTOS task on core 0. The safety loop on core 1 shares state
   through a mutex and bounded queues; it never performs network I/O.
5. **Security** — strict `{"cmd":"ack"}` parser, exact topic check, size limit,
   MUTE-ONLY remote ACK, local-only critical reset, TLS + CA + credentials in
   physical mode, per-installation topic namespace, HTTP control token and
   same-origin policy on hardware. Remote control disabled when the physical
   secure configuration is incomplete.
6. **Sensor health** — INITIALIZING / ONLINE / FAULT / STALE / SIMULATED
   states with last-good age. Invalid data is `null`, CSV fields are empty with
   explicit validity columns, and the chart draws gaps.
7. **Configuration** — Wokwi/physical build modes, DHT22/DHT11 selection,
   calibration constants, derived rapid-rise window, central timings.
8. **Diagnostics** — max/avg safety-loop time, max loop gap, lock wait,
   ultrasonic measure/cycle time, network connect time/attempts, exposed in
   serial `metrics`, `/api/status`, `/api/health` and MQTT telemetry.
9. **Logging** — 29-column sensor CSV and 12-column event CSV with validity,
   interlock, recovery, advisory, degraded mode, hardware mode and health.
10. **Dashboard** — 2.1 labels, physical/Wokwi live labels, DISCONNECTED and
    STALE states, startup/degraded/warning-combination flags, 9 sensor-health
    rows, null-safe gauges/charts, mute-only ACK with remote-control gating.

## 14. Measured results after the upgrade

From the Wokwi serial console after the 2.1 build:

```
[METRICS] loop samples=15342 max=105784us avg=404us maxGap=107000us
lockMaxWait=5371us ultraMaxMeasure=20874us ultraMaxCycle=293ms
netConnects=2 netFails=0 netLastConnect=74ms netMaxConnect=812ms
```

The remaining ~105 ms maximum was the DHT one-wire read, not networking or
ultrasonic. Ultrasonic acquisition is non-blocking; the longest single echo
was ~20.9 ms, and a three-sample cycle completed in ~293 ms. A failed network
connect blocked the **network task** for up to 812 ms while the safety loop
continued.

## 15. Residual risks / limitations

- DHT reads still run in the safety loop and can block ~100 ms. This does not
  affect the water-level path; moving DHT to a sensor task is recommended for
  a production build.
- The Wokwi SD web tab is upload-only, so runtime CSV contents cannot be
  browsed in the simulator. Rows are evidenced by serial `[DATA]` output.
- The physical build was compiled and booted in Wokwi with dummy part wiring;
  it has **not** been tested on real hardware.
- Wokwi's simulated clock runs slower than wall time under load, so the demo
  uses a 120 s MQTT keepalive.
- The public MQTT broker is a demonstration transport only. Real deployments
  must use TLS, authentication and a private namespace.
