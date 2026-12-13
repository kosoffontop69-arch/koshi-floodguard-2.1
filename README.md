# KOSHI FLOODGUARD 2.1

**Smart Flood Monitoring, Early Warning & Automatic Road Safety System**

A competition-grade ESP32 prototype built for the Mero Coding Class Robotics & IoT Competition (Nepal), addressing the flood risk faced by communities in Koshi Province. The system monitors a river/road channel with two independent water-level methods, tracks rainfall, temperature, humidity and ambient light, classifies danger with hysteresis, closes a miniature road barrier automatically, and streams a live dashboard. It keeps working locally when Wi-Fi is lost.

> **Demonstration prototype only.** It is not a certified flood-warning system and must never be the sole basis for a real road closure or safety decision.

**Wokwi project:** https://wokwi.com/projects/483296757987164161
**Local folder:** `C:\Users\KRISH\koshi-floodguard-2`

---

## 1. What changed in 2.1

The upgrade is a safety and reliability release, not a redesign. The circuit,
pin map and dashboard identity are preserved.

| Area | 2.0 | 2.1 |
|---|---|---|
| Boot barrier | Servo driven OPEN, then sensors evaluated | Servo driven **CLOSED** before sensors/network; startup interlock |
| Wi-Fi boot | Blocking connect up to 12 s | Asynchronous; network task starts last |
| Warning combination | Evaluated only on the WARNING transition | Evaluated **every safety cycle** |
| Ultrasonic | 3 × `pulseIn()` + `delay(60)` | Interrupt edge capture, non-blocking state machine, median |
| Networking | In the safety loop | Dedicated FreeRTOS task on core 0 |
| Remote ACK | Substring match, could clear critical reset | Strict `{"cmd":"ack"}`, MUTE-ONLY, local reset only |
| Invalid samples | History used `0` | `null` in JSON, empty CSV fields with validity columns |
| Sensor health | ONLINE/FAULT only | INITIALIZING / ONLINE / FAULT / STALE / SIMULATED |
| Build | Wokwi only | `KOSHI_MODE_WOKWI` and `KOSHI_MODE_PHYSICAL` |
| Physical security | None | TLS + CA + credentials + HTTP token; disabled if incomplete |

A full list is in [`CHANGELOG.md`](CHANGELOG.md) and the engineering audit is
in [`docs/AUDIT_V2_1.md`](docs/AUDIT_V2_1.md).

## 2. What the prototype does

- Measures water level with a potentiometer (virtual water-level sensor) **and** an HC-SR04 ultrasonic sensor.
- Detects **rapid rises** (8 percentage points in a 30-second window) and **sensor disagreement** (>20 points for 10 seconds).
- Classifies **NORMAL → CAUTION → WARNING → DANGER → CRITICAL** with 5-point hysteresis.
- Monitors rainfall (context only), temperature/humidity (DHT22 in Wokwi, DHT11 physical), and ambient light.
- Drives green/yellow/red LEDs and a piezo buzzer with distinct non-blocking patterns.
- Closes a servo road barrier at DANGER/CRITICAL, on total sensor failure, on the WARNING + rapid-rise + heavy-rain combination, and while the critical latch is unresolved.
- Reopens only after a safe level is stable for 20 seconds, sensors agree, no advisory is active, and any critical event has been locally acknowledged.
- Shows rotating information on a 16×2 I²C LCD.
- Connects to Wi-Fi and serves an HTTP dashboard/API on the ESP32.
- Publishes live telemetry over MQTT so the local competition dashboard works without Wokwi's paid Private Gateway.
- Logs sensor readings and events to a microSD card as CSV, with a Serial fallback.
- Keeps local sensing, warnings, barrier control, LCD and logging running when Wi-Fi, MQTT or the SD card fails.

## 3. Repository layout

```
koshi-floodguard-2/
├── firmware/koshi_floodguard.ino     # complete ESP32 firmware (Wokwi sketch.ino)
├── firmware/secrets.h.example        # physical TLS/Wi-Fi/token template
├── wokwi/diagram.json                # Wokwi circuit: 20 parts, 50 connections
├── wokwi/libraries.txt               # exact Wokwi Library Manager names
├── dashboard/index.html              # local competition dashboard
├── dashboard/style.css
├── dashboard/app.js                  # LIVE MQTT + clearly labelled DEMO engine
├── dashboard/vendor/mqtt.min.js      # pinned mqtt.js (v5.10.1)
├── docs/AUDIT_V2_1.md                # 2.1 engineering audit
├── docs/ARCHITECTURE.md              # startup, safety loop, tasks, data flow
├── docs/WIRING.md                    # Wokwi and physical wiring
├── docs/SENSOR_CALIBRATION.md        # ADC, pots, water/rain modules, LDR
├── docs/TESTING.md                   # 32 scenarios, evidence, limitations
├── docs/HARDWARE_IMPLEMENTATION.md   # BOM, purchases, build notes
├── screenshots/                      # verified session screenshots
├── CHANGELOG.md
├── V2_1_RELEASE_REPORT.md
└── README.md
```

## 4. Components and pin map

| Component | Wokwi part | ESP32 pin | Physical module |
|---|---|---|---|
| ESP32 DevKit C V4 | `board-esp32-devkit-c-v4` | — | ESP32 DevKit C V4 (purchase) |
| LCD1602 I²C (0x27) | `wokwi-lcd1602` (`pins: i2c`) | SDA 21, SCL 22 | LCD1602 + PCF8574 backpack |
| DS1307 RTC (0x68) | `wokwi-ds1307` | SDA 21, SCL 22 | DS1307 module (level shift) |
| HC-SR04 ultrasonic | `wokwi-hc-sr04` | TRIG 26, ECHO 27 via 1k/2k divider | HC-SR04 |
| Water-level potentiometer | `wokwi-potentiometer` | SIG 34 | analog water-level sensor |
| Rainfall potentiometer | `wokwi-potentiometer` | SIG 35 | FC-37 rain module AO |
| Photoresistor module | `wokwi-photoresistor-sensor` | AO 32 | LDR module AO |
| DHT22 (Wokwi) | `wokwi-dht22` | SDA **15** | — |
| DHT11 (physical) | — | SDA **4** + 10 kΩ pull-up | DHT11 |
| Micro servo barrier | `wokwi-servo` | PWM 13 | SG90/MG90S + external 5 V |
| Piezo buzzer | `wokwi-buzzer` | signal 14 | passive/active buzzer |
| Green / yellow / red LEDs | `wokwi-led` + 220 Ω | 16 / 17 / 25 | LEDs + 220 Ω |
| Acknowledgment button | `wokwi-pushbutton` | 1.l → 33, 2.l → GND | momentary button |
| microSD (SPI) | `wokwi-microsd-card` | CS 5, SCK 18, MISO 19, MOSI 23 | microSD module (3.3 V) |

Power in Wokwi: LCD/DHT/LDR/pots/microSD on **3V3**; HC-SR04, DS1307 and servo on **5V**; grounds distributed across GND.1/2/3. The firmware uses only ADC1 pins (32/34/35) for analog inputs, avoiding the Wi-Fi/ADC2 conflict.

**DHT pin note:** Wokwi's GPIO4 DHT22 timing fails even in Wokwi's official DHT22 example; GPIO15 was verified working. The simulation therefore uses **GPIO15** with a DHT22. Physical mode uses **GPIO4** with a **DHT11** (10 kΩ pull-up to 3.3 V). Do not compile physical mode into the Wokwi project.

**Libraries (`wokwi/libraries.txt`):** `LiquidCrystal I2C`, `DHT sensor library for ESPx`, `RTClib`, `ESP32Servo`, `PubSubClient`. The microSD uses the ESP32 core's SD library. `WiFiClientSecure` is part of the ESP32 core.

## 5. Build modes

The firmware has one switch near the top of the configuration section:

```cpp
#ifndef KOSHI_BUILD_MODE
#define KOSHI_BUILD_MODE KOSHI_MODE_WOKWI   // or KOSHI_MODE_PHYSICAL
#endif
```

| Mode | DHT | Water input | Rain input | Network |
|---|---|---|---|---|
| `KOSHI_MODE_WOKWI` | DHT22, GPIO15 | potentiometer 0–4095 → 0–100 % | potentiometer 0–4095 → 0–100 % | `Wokwi-GUEST`, public MQTT demo |
| `KOSHI_MODE_PHYSICAL` | DHT11, GPIO4 | analog sensor, calibration constants | FC-37 module, calibration constants | credentials from `secrets.h`; TLS required |

For physical builds: copy `firmware/secrets.h.example` to `firmware/secrets.h`, fill in Wi-Fi, MQTT TLS host/port/user/password/CA and the HTTP control token, then switch the build mode. `secrets.h` is git-ignored. If any secure value is missing, **MQTT and remote acknowledgment stay disabled**; local flood safety still runs.

## 6. How the warning logic works

| Fused water level | State | Indicators |
|---|---|---|
| 0–34 % | NORMAL | Green ON, buzzer off |
| 35–54 % | CAUTION | Yellow ON, short beep every 5 s |
| 55–74 % | WARNING | Yellow flashing, repeated beeps |
| 75–89 % | DANGER | Red ON, fast alarm; barrier CLOSED |
| 90–100 % | CRITICAL | Red flashing, critical alarm; barrier CLOSED + reset latched |
| both water sensors invalid | SENSOR FAILURE | Red fault double-blink, distinct fault tone; fail-safe barrier CLOSED |

- **Hysteresis:** thresholds step up at 35/55/75/90 and step down 5 points below the current threshold, preventing chatter.
- **Dual-sensor safety fusion:** when both sensors are valid the firmware uses the **higher** reading (never an average); the dashboard shows both and marks `SENSOR CHECK` if they differ by >20 points for 10 s.
- **Degraded mode:** if only one water sensor is valid, that sensor drives the state and the dashboard/serial/CSV mark `DEGRADED` and name the trusted sensor. This is visible, never silent.
- **Rapid rise:** a rolling 30 s buffer detects ≥8 points of rise; the advisory is held for 30 s and logged separately from the normal classification.
- **Barrier safety:** closure is re-evaluated continuously. DANGER/CRITICAL, total sensor failure, the WARNING + rapid-rise + rainfall ≥70 % combination, the critical latch and the startup interlock all hold the barrier closed. WARNING alone leaves it open.
- **Recovery:** requires level ≤30 %, healthy sensor(s), no unresolved mismatch/rapid-rise advisory, 20 s stable, and (after CRITICAL) a **local** ACK.
- **ACK policy:** local button/serial `ack` mutes the audible alarm for 60 s and, once safe, clears the latched critical reset. Remote ACK over MQTT/HTTP is **MUTE-ONLY** and can never clear the latch, change a threshold or open the barrier.
- **Startup interlock:** after every boot the barrier is closed and the system waits for the sensor grace period plus the full 20 s safe-recovery gate before the first opening. A restart cannot open the road automatically.

## 7. Wokwi simulation

The 2.1 firmware compiles and runs in the existing Wokwi project. The circuit
is unchanged from 2.0 (20 parts, 50 connections); only the firmware was
updated. The verified 2.1 session showed:

- fail-safe boot with the barrier CLOSED;
- asynchronous Wi-Fi/MQTT coming online after local safety init;
- NORMAL at ~20 % opening only after the 20 s recovery gate;
- WARNING at ~57 %, then automatic closure when rapid rise + heavy rain
  (90 %) became true **without a state change**;
- DANGER at ~79 %, CRITICAL at ~91 % with the latch;
- remote ACK muting the alarm while the critical latch stayed set;
- local ACK clearing the latch and the barrier reopening after the 20 s
  recovery;
- runtime sensor failure (`fault water on` + `fault ultra on`) producing
  SENSOR_FAILURE, empty invalid CSV fields and a closed barrier;
- Wi-Fi off leaving local monitoring and logging active, then Wi-Fi on
  restoring MQTT.

**Run:** open the project, press **Start the simulation**, adjust the two
potentiometers and the HC-SR04 distance slider. The LCD rotates five pages
every 3 s; the Serial Monitor shows boot, events, `[METRICS]` and `[DATA]`
CSV lines. Wokwi's simulated clock can run slower than wall time under load;
the demo therefore uses a 120 s MQTT keepalive.

**Bench console (Serial):** `status`, `metrics`, `ack`, `ack remote`,
`wifi off`, `wifi on`, `fault water|ultra|dht|sd on|off`, `fault clear`,
`reboot`. These are local test commands; the dashboard cannot reach them.

## 8. Dashboard access

### Local competition dashboard (recommended)

Open **`dashboard/index.html`** directly in Chrome (no server required for DEMO mode; the MQTT library is local).

- **LIVE mode** connects to the public EMQX MQTT broker over WSS and subscribes to:
  - `koshi/floodguard2/sim2026/telemetry`
  - `koshi/floodguard2/sim2026/events`
  - acknowledges with the exact JSON `{"cmd":"ack"}` on `koshi/floodguard2/sim2026/cmd`
- The source badge distinguishes **LIVE · WOKWI ESP32**, **LIVE · PHYSICAL ESP32**, **LIVE STALE · LAST FRAME SHOWN**, **DISCONNECTED · NO LIVE LINK** and **DEMO MODE · SIMULATED**. The age of the last telemetry frame is always shown.
- Invalid samples are drawn as **gaps**, never as zero.
- Sensor health shows water, ultrasonic, rain, DHT, LDR, RTC, microSD, Wi-Fi and MQTT, with `SIMULATED`/`STALE`/`INITIALIZING` states.
- **DEMO mode** runs a local digital twin of the same logic and is always labelled `DEMO MODE · SIMULATED`. If no live telemetry arrives, no value is ever shown as live.
- HiveMQ WSS (`wss://broker.hivemq.com:8884/mqtt`) is selectable as an alternate broker.
- The broker/topic preferences are stored only in the browser's `localStorage`.
- The ACK button is disabled when the firmware reports remote control unavailable; it is labelled mute-only.

#### Link health: broker ≠ device

The sensor-health panel shows two independent rows, because a healthy browser
socket says nothing about the ESP32:

| Row | Values |
| --- | --- |
| **BROKER LINK** | `CONNECTED`, `RECONNECTING`, `DISCONNECTED`, `ERROR` |
| **ESP32 TELEMETRY** | `RECEIVING LIVE DATA`, `WAITING FOR DEVICE`, `LIVE STALE`, `DEVICE DISCONNECTED` |
| **LAST TELEMETRY** | wall-clock time, age, source (`WOKWI_ESP32` / `PHYSICAL_ESP32`) and payload size |
| **SUBSCRIBED TOPIC** | the exact `…/telemetry` topic the broker acknowledged |

**If BROKER LINK is CONNECTED but ESP32 TELEMETRY never leaves
WAITING FOR DEVICE, the Wokwi tab is the problem, not the dashboard.** Wokwi
throttles a simulation whose tab is hidden, so the ESP32 stops publishing while
you watch the dashboard. Keep the Wokwi tab visible (tile the Wokwi and
dashboard windows side by side, or use two monitors), and run **one**
simulation at a time. Two simulator windows of this project share one simulated
chip ID; the firmware now appends a per-boot token to its MQTT client ID so the
sessions cannot kick each other, but Wokwi still runs only the visible tab at
full speed.

The browser console prints a `[kf-mqtt]` trail: connect, subscribe request,
subscribe acknowledgement, topic, payload bytes, JSON parse result and the
accept/reject decision.

Verified screenshots: `screenshots/dashboard-live-2.1-desktop.png`,
`screenshots/dashboard-live-2.1-mobile.png`. The 2.0 screenshots are retained
for historical reference.

### ESP32 HTTP dashboard

The firmware also serves a self-contained responsive dashboard and:

| Endpoint | Purpose |
|---|---|
| `GET /` | dashboard page |
| `GET /api/status` | latest state JSON (null for invalid values) |
| `GET /api/history` | recent samples (null gaps) |
| `GET /api/events` | recent events |
| `GET /api/health` | component health and last-good ages |
| `POST /api/ack` | mute-only acknowledgment; physical mode requires `X-Koshi-Token` |

Reaching that server from the browser requires Wokwi's **paid Private IoT Gateway** and `http://localhost:9080/`. The Wi-Fi menu in this session confirms only the Public gateway is enabled, so the HTTP dashboard was exercised through the same `/api` builders in firmware, but not reached from the host. MQTT is the verified live path.

## 9. microSD logging

The firmware creates/appends two CSV files on the simulated card. A schema
column lets 2.1 detect and preserve 2.0 files (`*_v20.csv`) instead of mixing
columns.

- `sensor_log.csv` every 10 s (29 columns):
  `schema,timestamp,water_level,fused_valid,pot_level,pot_valid,ultrasonic_distance_cm,ultrasonic_level_pct,ultrasonic_valid,rainfall,rain_valid,temperature,humidity,dht_valid,ambient_light_pct,ambient_light_raw,warning_state,barrier_state,startup_interlock,recovery_active,recovery_remaining_s,rapid_rise,sensor_mismatch,sensor_failure,degraded_mode,trusted_sensor,mode,sensor_health,loop_max_us`
- `event_log.csv` on every transition/event (12 columns):
  `schema,timestamp,event_type,severity,water_level,mode,barrier_state,startup_interlock,recovery_active,rapid_rise,sensor_mismatch,description`

Invalid measurements are **empty fields** with `0` in the validity column,
never a fake zero. Timestamps come from the DS1307 (`YYYY-MM-DD HH:MM:SS`). If
the RTC is missing or invalid, the firmware uses a clearly labelled
`T+<seconds>s` uptime timestamp. If the card fails, the system keeps running,
reports `SD FAULT/ERROR`, and prints the same CSV line to Serial. CSV writes
run in the network task, not the safety loop. Wokwi's web **SD Card tab is
upload-only** ("No files yet") and does not browse runtime-written files; the
continuous `[DATA]` lines, `SD: READY`, and absence of write errors are the
verified evidence. See `docs/TESTING.md`.

## 10. Competition demonstration script

1. **Startup safety** — restart with water at ~80 %; the barrier stays CLOSED and the display shows STARTUP CHECK, then DANGER.
2. **Normal (20 %)** — green LED, `STATUS: NORMAL`, barrier opens only after the 20 s startup/recovery gate.
3. **Caution (40 %)** — yellow LED, CAUTION, short periodic beep.
4. **Warning (65 %)** — yellow flashing, WARNING, repeated beeps, barrier stays OPEN.
5. **Rapid rise** — raise the water input quickly; the RAPID RISE advisory appears after the 30 s window.
6. **Heavy-rain interlock** — while still in WARNING with rapid rise active, set rainfall to 90 %; the barrier CLOSES even though the warning state did not change. This is the 2.1 fix.
7. **Danger (80 %)** — red LED, DANGER, barrier CLOSED, fast alarm.
8. **Critical (95 %)** — red flashing, CRITICAL, critical reset latched.
9. **Remote ACK restriction** — send `ack remote`; the alarm mutes but the latch and closed barrier remain.
10. **Local reset** — return to 20 %, press the physical ACK button (or serial `ack`); the 20 s countdown starts and the barrier reopens.
11. **Sensor failure** — `fault water on` + `fault ultra on`; SENSOR FAILURE, empty invalid fields, fail-safe barrier.
12. **Wi-Fi loss** — `wifi off`; LCD/LEDs/buzzer/servo/logging continue; the dashboard shows STALE/DISCONNECTED; `wifi on` restores telemetry.
13. **Dashboard** — show LIVE MQTT, the gap-aware chart, the nine-row health grid and mobile layout. Switch to DEMO only to explain the digital twin; never label demo data as live.

## 11. Physical hardware requirements

The existing Arduino Uno boards **cannot** run this prototype as-is: the ESP32 is required for built-in Wi-Fi, dual-core headroom, ADC1 pins, and the Wokwi-compatible pin map. Purchase an **ESP32 DevKit C V4** (or equivalent ESP32-WROOM-32 DevKit) plus the sensors/modules in the table.

Real-world electrical notes:

- ESP32 GPIOs are **3.3 V**. The HC-SR04 ECHO output is 5 V; use the included **1 kΩ / 2 kΩ divider** (node → GPIO27, 2 kΩ to GND) or a level shifter. The simulation models the divider.
- The DS1307 module is a 5 V I²C device. Its pull-ups can hold SDA/SCL at 5 V. Use a **bidirectional I²C level shifter** (or a 3.3 V-compatible RTC such as DS3231) before connecting to GPIO21/22.
- Power the servo from a **separate regulated 5 V supply** with a common ground; do not draw servo current from the ESP32's 5 V pin. Add a bulk capacitor (e.g., 470–1000 µF) near the servo.
- LEDs use 220 Ω series resistors. The button uses the ESP32 internal pull-up; wire the other side to GND. The DHT11 data line needs a **10 kΩ pull-up to 3.3 V**.
- The physical water-level sensor and rain module outputs vary by model. Measure them with a multimeter and set `WATER_RAW_DRY`, `WATER_RAW_WET`, `RAIN_RAW_DRY`, `RAIN_RAW_WET` and `WATER_INVERTED` in the configuration section. Do not assume the Wokwi potentiometer scale.
- Use a **relay/MOSFET driver** for any real pump or barrier motor; never drive a motor directly from a GPIO.
- Protect the enclosure and sensors from water ingress; use a float/sonic sensor rated for the channel, strain relief, and a common ground bus. Add a fuse and reverse-polarity protection on the external supply.
- For physical MQTT, use TLS (port 8883) with CA verification and a private topic namespace. The public demo broker is not a safety-control channel.
- Do not treat this prototype as a certified flood warning system.

See `docs/HARDWARE_IMPLEMENTATION.md` for the reusable-parts list and purchase
list.

## 12. Limitations

- Wokwi's GPIO4 DHT22 emulation fails; the simulation uses GPIO15. Physical mode uses DHT11 on GPIO4.
- The DHT one-wire read still runs in the safety loop and can block ~100 ms; the 2.1 measured maximum was ~105 ms, average ~0.4 ms. Moving DHT to its own task is recommended for production.
- Wokwi's **Private IoT Gateway is not enabled**, so the ESP32 HTTP page/API cannot be reached at `localhost:9080` in this session. MQTT is the verified live path.
- Wokwi's web SD Card tab manages uploaded files only; runtime CSV contents are not browsable, though the writes and Serial fallback execute.
- Wokwi's simulated clock can run slower than wall time; MQTT keepalive is 120 s for the demo.
- The physical build mode compiled and booted in Wokwi with no credentials, but it has **not** been tested on real hardware.
- The potentiometers, rain sensor and light sensor are **simulated** in Wokwi; the dashboard distinguishes SIMULATED from ONLINE.
- Remote ACK is intentionally restricted to mute/unmute; critical reset is local-only.
- This is not a certified system.

## 13. Documentation

- [`docs/AUDIT_V2_1.md`](docs/AUDIT_V2_1.md) — 2.1 engineering audit, confirmed bugs and fixes.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — startup state machine, safety loop, FreeRTOS task, data flow, API/CSV schemas.
- [`docs/WIRING.md`](docs/WIRING.md) — Wokwi and physical wiring, divider, level shifting, power, DHT11/DHT22.
- [`docs/SENSOR_CALIBRATION.md`](docs/SENSOR_CALIBRATION.md) — ADC/pot mapping, water/rain module calibration, ultrasonic geometry, LDR curve.
- [`docs/TESTING.md`](docs/TESTING.md) — all 32 scenarios with evidence and limitations.
- [`docs/HARDWARE_IMPLEMENTATION.md`](docs/HARDWARE_IMPLEMENTATION.md) — BOM, substitutions, build/enclosure/security notes.
- [`CHANGELOG.md`](CHANGELOG.md) — version 2.1 changes.
- [`V2_1_RELEASE_REPORT.md`](V2_1_RELEASE_REPORT.md) — release report and test summary.

---

Built as a demonstration prototype for the Mero Coding Class Robotics & IoT Competition, Nepal. No credentials or personal data are stored in this project.
