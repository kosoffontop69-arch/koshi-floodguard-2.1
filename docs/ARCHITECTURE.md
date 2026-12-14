# ARCHITECTURE — Koshi FloodGuard 2.1

## 1. Block diagram

```
 Sensors (safety loop, core 1)                Network task (core 0)
 ────────────────────────────                 ──────────────────────
 Water pot / water sensor ─┐                   Wi-Fi station
 Ultrasonic HC-SR04 ───────┤                   MQTT (PubSubClient)
 Rain pot / rain module ───┤  ┌──────────┐     HTTP server (/api/*)
 LDR ──────────────────────┼─►│ fusion & │     MQTT event publish
 DHT22 / DHT11 ────────────┘  │ validation│     SD CSV writes
                              │ state    │     ▲
 DS1307 RTC ─── I2C 21/22 ───►│ machine  │     │ bounded queues
 LCD1602 ────── I2C 21/22 ◄───│ barrier  │─────┘ (events, storage)
 Servo 13 / LEDs 16/17/25 ◄───│ recovery │◄──── commands (remote ACK)
 Buzzer 14 ◄──────────────────│ outputs  │
 Button 33 ──────────────────►│ ACK      │
                              └──────────┘
```

The **safety loop** owns the warning state, barrier, recovery, LEDs, buzzer,
LCD, local sensors, RTC and SD initialization. It never performs Wi-Fi, MQTT
or HTTP I/O. The **network task** owns connectivity, HTTP and SD writes. They
share a mutex-protected state block and bounded FreeRTOS queues.

## 2. Startup state machine (fail-safe)

`setup()` performs these steps in this exact order:

1. Configure GPIOs. LEDs off, buzzer off, **servo written to CLOSED**.
2. LCD boot message, DS1307 init, first clock read.
3. microSD init and CSV schema check.
4. Local sensor init: analog sensors, DHT, first ultrasonic trigger. No
   network calls. `startupGraceUntilMs = now + 3 s`.
5. Create the mutex and queues, then start Wi-Fi asynchronously and configure
   HTTP/MQTT (no connect loop).
6. Create the network task on core 0. It is started **last**.
7. Safety loop starts on core 1.

Startup state:

```
BARRIER CLOSED
startupInterlock = true
sensor grace 3 s → then SENSOR_FAILURE if both water sensors are invalid
safe level + sensors healthy + no advisory/latch
        └─ recovery timer 20 s ──► openBarrier()
                                   startupInterlock = false
```

A restart never opens the road automatically. At 80 % the state becomes
DANGER but the barrier is already closed; at 95 % CRITICAL latches the reset.
If both water sensors are invalid, SENSOR_FAILURE keeps it closed and no
recovery timer runs.

## 3. Safety loop timing

| Work | Interval | Notes |
|---|---:|---|
| Water/rain/light ADC | 200 ms | 8/8/6 samples, EMA α = 0.45 on water |
| Ultrasonic state machine | every loop | trigger every 500 ms; 3 attempts, 60 ms echo deadline, 60 ms gap |
| DHT22 / DHT11 | 5000 ms | one-wire read; largest remaining loop block (~100 ms) |
| Fusion / validation / state | 250 ms | mismatch timers, hysteresis, recovery |
| Barrier interlocks | every loop | continuous closure evaluation |
| Rise sample | 1000 ms | 31-sample ring, 30 s window, 30 s hold |
| LCD | 500 ms | 5 pages, 3 s each; changed lines only |
| History | 5000 ms | 48 samples, `-1` = invalid |
| Sensor CSV | 10000 ms | row queued to the storage queue |
| Clock | 1000 ms | DS1307; `T+<s>` fallback |
| Servo step | 20 ms | 5° steps, 15° open / 100° closed |

Measured on the 2.1 Wokwi build: **avg 404 µs**, **max 105.8 ms** (DHT
one-wire), **max loop gap 107 ms**, **lock wait max 5.4 ms**. The network
task's worst MQTT connect was **812 ms** and did not affect the safety loop.

## 4. Ultrasonic acquisition (non-blocking)

```
IDLE ──500 ms──► trigger 10 µs pulse ──► WAIT_ECHO
                                            │ rising edge → record micros()
                                            │ falling edge → width
                                            ▼
                                        COOLDOWN 60 ms
                                            │ 3 attempts / 3 valid samples
                                            ▼
                                        median → distance → percent
```

- The ECHO ISR only stores `micros()` timestamps in `volatile` variables
  inside a `portMUX` critical section. No Serial, allocation or maths in the
  ISR.
- A 60 ms deadline in the service function guarantees a stuck measurement
  cannot remain active; the edge state is reset before the next trigger.
- Fewer than two valid samples in three attempts → `ultraValid=false`,
  `ultrasonicDistance=null`, and no fake zero.
- `ultraMaxMeasureUs` and `ultraMaxCycleMs` are exposed in `metrics`/JSON.

## 5. Warning state machine

```
NORMAL ──≥35──► CAUTION ──≥55──► WARNING ──≥75──► DANGER ──≥90──► CRITICAL
  ▲               │                │                │                 │
  └──≤30──────────┴──≤50──────────┴──≤70──────────┴──≤85─────────────┘
                         (downward transitions use threshold − 5)
```

- **Fused level:** both valid → **higher** value (`POT_MAX`/`ULTRA_MAX`);
  one valid → that sensor with `degradedMode=true` and `trustedSensor`;
  neither → `fusedValid=false`, `SENSOR_FAILURE`, `waterLevel=null`.
- **Mismatch:** both valid and |pot − ultrasonic| > 20 for 10 s; clears after
  10 s of agreement. Never averaged.
- **Rapid rise:** fused level sampled each second; a ≥8-point rise across the
  configured 30 s window (±5 s tolerance derived from
  `RAPID_RISE_WINDOW_MS`) sets the advisory for 30 s.
- **Barrier interlocks (continuous):**
  1. both water sensors invalid after startup grace,
  2. DANGER/CRITICAL,
  3. WARNING + rapid rise + rain ≥ 70 %,
  4. unresolved critical reset latch,
  5. startup interlock.
- **Opening:** level ≤ 30 %, valid sensor(s), state NORMAL/CAUTION, no rapid
  rise, no mismatch, no latch, 20 s stable. Degraded opening is allowed with
  one sensor but remains visible.
- **Critical latch:** entering CRITICAL sets `criticalResetRequired`; it
  survives de-escalation. Only a **local** ACK while state ≤ CAUTION clears
  it. Remote ACK can mute/unmute only.

## 6. FreeRTOS sharing

| Object | Direction | Size |
|---|---|---|
| `stateMutex` | mutual exclusion for telemetry/sensor/barrier state | — |
| `commandQueue` | network → safety (remote ACK) | 8 × 1 B |
| `netEventQueue` | network → safety (Wi-Fi/MQTT event text) | 12 × 116 B |
| `eventPublishQueue` | safety → network (event MQTT publish) | 16 × 148 B |
| `storageQueue` | safety → network (CSV rows) | 16 × 322 B |

Rules:

- The safety loop takes `stateMutex` for its update block and releases it
  before `delay(2)`. It never holds it during network I/O.
- The network task takes the mutex only for short memory/JSON operations. It
  builds the telemetry JSON under the lock, releases it, then calls
  `mqtt.publish()`.
- HTTP handlers build JSON under the mutex; `POST /api/ack` only enqueues a
  command and reads a short snapshot.
- The network task drains the publish/storage queues. SD writes therefore
  never block the safety loop.
- The network task takes the mutex while writing `wifiConnected`,
  `mqttConnected`, `ipText`, `wifiRssi` and `sdReady`.

## 7. MQTT and HTTP

- **Wokwi demo:** plain MQTT to `broker.emqx.io:1883`, topic prefix
  `koshi/floodguard2/sim2026`, client `koshi-fg21-<chip>-<boot>`, 2 s telemetry,
  120 s keepalive (tolerates Wokwi's slow simulated clock).
- **Physical:** MQTT over TLS only. Host/port/user/password/CA come from
  `secrets.h`. `mqttConfigured()` is false if the host or CA is missing, so
  the firmware stays local-only rather than falling back to plain TCP.
- **Strict command:** exact topic, payload ≤ 96 bytes, exactly
  `{"cmd":"ack"}` (whitespace allowed). Any other key, value, type or trailing
  data is rejected. The command is queued to the safety loop.
- **HTTP:** `GET /`, `/api/status`, `/api/history`, `/api/events`,
  `/api/health`; `POST /api/ack`. Physical mode requires
  `X-Koshi-Token`; Wokwi demo is documented as open. CORS `*` is used only in
  the demo build; physical mode is same-origin.

## 8. Data schemas

`/api/status` adds: `fusedValid`, `barrierReason`, `startupInterlock`,
`recoveryActive`, `warningCombination`, `degradedMode`, `trustedSensor`,
`waterSensorStatus`, `ultrasonicStatus`, `dhtStatus`, `rainStatus`,
`lightStatus`, `remoteControl`, `remoteAckMode`, `loopMaxUs`, `loopAvgUs`,
`loopGapMaxUs`, `ultraMaxMeasureUs`, `ultraMaxCycleMs`, `netMaxConnectMs`.
`waterLevel`, `waterPotLevel`, `ultrasonicDistance`, `ultrasonicWaterLevel`,
`temperature` and `humidity` are `null` when invalid.

`/api/history` returns `w`/`u` as `null` for invalid samples; the dashboard
draws a gap. CSV schemas are listed in `README.md` and `docs/TESTING.md`.

## 9. Memory and failure handling

Fixed buffers: 24 events × 148 B, 48 history samples × 12 B, 31 rise samples
× 8 B, 2 KB status JSON, 2 KB PubSubClient buffer, 16 storage rows × 322 B,
16 event-publish rows × 148 B. No dynamic allocation in the safety path;
`String` is used only to assemble API history/event responses.

- **Wi-Fi/MQTT loss:** local safety, LCD, LEDs, buzzer, servo and SD continue;
  dashboard shows STALE/DISCONNECTED; reconnect is automatic.
- **SD write failure:** the storage task sets `sdReady=false`; safety keeps
  running; retry every 30 s; serial `[DATA]` remains the fallback.
- **DHT/RTC failure:** last-good values are kept; health shows FAULT/STALE;
  safety classification is unaffected.
- **Both water sensors invalid:** SENSOR_FAILURE + fail-safe closure; no
  recovery until a sensor is valid again.
- **HTTP/MQTT blocking:** confined to the network task; the safety loop's
  measured lock wait is bounded by short JSON builds (5.4 ms measured).
