# KOSHI FLOODGUARD 2.1

**Smart flood monitoring, early warning and automatic road safety — an ESP32
demonstration prototype for Koshi Province, Nepal.**

Koshi FloodGuard watches a river or road channel with two independent
water-level methods, tracks rainfall, temperature, humidity and ambient light,
classifies flood danger with hysteresis, closes a miniature road barrier, and
streams a live dashboard. Local sensing, alarms, barrier control, LCD and CSV
logging keep working when Wi-Fi or the MQTT broker is unavailable.

> **Demonstration prototype only.** This is not a certified flood-warning or
> road-safety system. Never use it as the sole basis for a real road closure
> or a personal-safety decision.

| Resource | Link |
|---|---|
| **Live dashboard** | https://koshi-floodguard.vercel.app |
| **Source code** | https://github.com/kosoffontop69-arch/koshi-floodguard-2.1 |
| **Download ZIP** | https://github.com/kosoffontop69-arch/koshi-floodguard-2.1/archive/refs/heads/main.zip |
| **Wokwi simulation** | https://wokwi.com/projects/483296757987164161 |

---

## 1. What it does

- Measures water level with an analog water-level input **and** an HC-SR04
  ultrasonic sensor. The higher valid reading drives the safety state; the
  sensors are never averaged.
- Detects **rapid rises** (8 percentage points in a 30-second window) and
  **sensor disagreement** (>20 points for 10 seconds).
- Classifies **NORMAL → CAUTION → WARNING → DANGER → CRITICAL** with 5-point
  hysteresis.
- Monitors rainfall (context only), temperature/humidity (DHT22 in Wokwi,
  DHT11 on physical hardware) and ambient light.
- Drives green/yellow/red LEDs and a piezo buzzer with distinct non-blocking
  patterns.
- Closes a servo barrier at DANGER/CRITICAL, on total sensor failure, on the
  WARNING + rapid-rise + heavy-rain combination, while the critical latch is
  unresolved, and during the startup interlock.
- Reopens only after a safe level is stable for 20 seconds, sensors agree, no
  advisory is active, and any critical event has been acknowledged locally.
- Shows rotating information on a 16×2 I²C LCD.
- Publishes live telemetry and events over MQTT so the static dashboard works
  without Wokwi's paid Private Gateway.
- Logs sensor readings and events to a microSD card as CSV, with a Serial
  fallback.
- Serves a self-contained HTTP dashboard/API on the ESP32 when that network
  path is reachable.

## 2. System architecture

```
Water input ─┐
Ultrasonic  ─┤   ESP32 safety loop (core 1)          Network task (core 0)
Rain input  ─┼─► fusion → validation → state ──┬──► Wi-Fi / MQTT / HTTP
LDR         ─┤   machine → barrier/recovery    │    MQTT event publishing
DHT11/22    ─┘   LEDs / buzzer / LCD / RTC     │    SD CSV writes
                    ▲                           │
                    │  mutex + bounded queues   │
                    └───────────────────────────┘
```

- The **safety loop** owns sensors, warning state, barrier, recovery, LEDs,
  buzzer, LCD, RTC and SD initialization. It never performs network I/O.
- The **network task** owns Wi-Fi, MQTT, HTTP and SD writes. It shares state
  through a mutex and bounded FreeRTOS queues.
- The ultrasonic reader uses an ECHO-edge ISR and a non-blocking state machine
  (no `pulseIn()` loop).
- The barrier starts **CLOSED** on every boot. A restart can never open the
  road automatically.
- Remote ACK is **MUTE-ONLY**; the physical/local ACK is the only
  critical-reset authority.

Full details: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## 3. Repository layout

```
koshi-floodguard-2/
├── README.md
├── CHANGELOG.md
├── LICENSE_STATUS.md
├── V2_1_RELEASE_REPORT.md
├── .gitignore
├── .gitattributes
├── firmware/
│   └── koshi_floodguard/
│       ├── koshi_floodguard.ino     # complete ESP32 firmware (Wokwi sketch.ino)
│       └── secrets.h.example        # physical TLS/Wi-Fi/token template
├── wokwi/
│   ├── diagram.json                 # 34 items (20 components + 14 labels), 51 connections
│   └── libraries.txt                # exact Wokwi Library Manager names
├── dashboard/
│   ├── index.html
│   ├── style.css
│   ├── app.js                       # LIVE MQTT + clearly labelled DEMO engine
│   └── vendor/mqtt.min.js           # pinned mqtt.js (v5.10.1)
├── docs/
│   ├── ARCHITECTURE.md
│   ├── AUDIT_V2_1.md
│   ├── MQTT.md
│   ├── WIRING.md
│   ├── SENSOR_CALIBRATION.md
│   ├── TESTING.md
│   └── HARDWARE_IMPLEMENTATION.md
├── examples/
│   ├── README.md
│   ├── topic-namespaces.md
│   └── physical-configuration.md
└── screenshots/
```

The Arduino sketch lives in a folder of the same name so Arduino IDE 2.x can
open it directly. `secrets.h.example` sits beside the `.ino`, which is where
`#include "secrets.h"` looks first. There is no Node/npm build step and no
Python dependency for the dashboard.

## 4. Wokwi simulation

**Open:** https://wokwi.com/projects/483296757987164161

1. Press **Start the simulation** (green play control).
2. Keep the Wokwi tab visible. Wokwi throttles a hidden simulation, which can
   stop telemetry even though the dashboard's broker link stays healthy.
3. Adjust the **WATER LEVEL** potentiometer, the **RAINFALL** potentiometer and
   the **HC-SR04** distance slider.
4. Watch the Serial Monitor, LEDs, buzzer, servo barrier and LCD pages.

The saved project contains the verified 2.1.0 `KOSHI_MODE_WOKWI` firmware.
The repository's 2.1.2 cleanup removes unused symbols and fixes the
physical-mode event label; Wokwi-mode behaviour is unchanged, so the
simulation does not need to be re-saved. The circuit has 34 diagram items
(20 components and 14 text labels) and 51 connections. The project ID is
preserved; do not overwrite the official project when experimenting — make
your own Wokwi copy.

The firmware uses DHT22 on **GPIO15** in Wokwi because Wokwi's GPIO4 DHT
timing fails. Physical mode uses DHT11 on **GPIO4**. Do not compile the
physical pin map into the Wokwi project.

## 5. Live dashboard

**Production:** https://koshi-floodguard.vercel.app

The Vercel site is a static deployment of `dashboard/`; Vercel's project root
directory is `dashboard`. It has no serverless functions, database or paid
service.

The dashboard distinguishes its data sources:

| Badge | Meaning |
|---|---|
| **LIVE · WOKWI ESP32** | Valid telemetry arriving from the Wokwi ESP32 over MQTT |
| **LIVE · PHYSICAL ESP32** | Valid telemetry arriving from a physical ESP32 |
| **LIVE STALE · LAST FRAME SHOWN** | The last frame is older than the 20 s freshness window; its age is shown |
| **DISCONNECTED · NO LIVE LINK** | No current MQTT link |
| **DEMO MODE · SIMULATED** | The local digital twin is running; every value is simulated |

- The dashboard starts in DEMO and switches to LIVE automatically when valid
  telemetry arrives. Use **DEMO** / **LIVE MQTT** to switch manually.
- **BROKER LINK** and **ESP32 TELEMETRY** are independent rows: a healthy
  browser-to-broker socket does not prove the ESP32 is publishing.
- Invalid samples are drawn as **gaps**, never as zero.
- The ACK button is labelled mute-only and is disabled when the firmware
  reports remote control unavailable.
- Broker and topic preferences are stored only in the browser's
  `localStorage`.

## 6. Run the dashboard locally

No install or build is required.

**Option A — open the file directly**

Open `dashboard/index.html` in Chrome, Edge, Firefox or Safari. CSS, JavaScript
and the MQTT library load from the same folder.

**Option B — serve the folder**

```bash
cd koshi-floodguard-2
python -m http.server 8080 --directory dashboard
```

Then open http://localhost:8080/. Any static file server works.

**Live MQTT:** the dashboard connects to
`wss://broker.emqx.io:8084/mqtt` by default and subscribes to the
`koshi/floodguard2/sim2026` namespace. HiveMQ
(`wss://broker.hivemq.com:8884/mqtt`) is selectable as an alternate broker.
The public broker is a demonstration service and may be unavailable.

## 7. Configure the ESP32 firmware

The complete sketch is `firmware/koshi_floodguard/koshi_floodguard.ino`.

1. Install **Arduino IDE 2.x** or `arduino-cli`.
2. Add the Espressif board package URL:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Install **esp32 by Espressif Systems** and select **ESP32 DevKit C V4**
   (or a compatible ESP32-WROOM-32 board).
4. Install these libraries with the Library Manager (or use
   `wokwi/libraries.txt` in Wokwi):
   - `LiquidCrystal I2C`
   - `DHT sensor library for ESPx`
   - `RTClib`
   - `ESP32Servo`
   - `PubSubClient`
5. Open `firmware/koshi_floodguard/koshi_floodguard.ino`.

Build modes:

```cpp
#ifndef KOSHI_BUILD_MODE
#define KOSHI_BUILD_MODE KOSHI_MODE_WOKWI   // or KOSHI_MODE_PHYSICAL
#endif
```

| Mode | DHT | Water input | Rain input | Network |
|---|---|---|---|---|
| `KOSHI_MODE_WOKWI` | DHT22, GPIO15 | potentiometer 0–4095 → 0–100 % | potentiometer 0–4095 → 0–100 % | `Wokwi-GUEST`, public MQTT demo |
| `KOSHI_MODE_PHYSICAL` | DHT11, GPIO4 | analog sensor, calibration constants | FC-37 module, calibration constants | credentials from `secrets.h`; TLS required |

**Physical secrets:** copy
`firmware/koshi_floodguard/secrets.h.example` to
`firmware/koshi_floodguard/secrets.h`, fill in Wi-Fi, MQTT TLS
host/port/user/password/CA and the HTTP control token, then select
`KOSHI_MODE_PHYSICAL`. `secrets.h` is git-ignored. If any secure value is
missing, MQTT and remote acknowledgment stay disabled; local flood safety still
runs.

Never paste real credentials into the Wokwi editor, screenshots, issues or the
repository.

## 8. MQTT communication

The demo uses the public EMQX broker and this namespace:

```
koshi/floodguard2/sim2026/telemetry   ESP32 → dashboard (every 2 s)
koshi/floodguard2/sim2026/events      ESP32 → dashboard (on transitions/events)
koshi/floodguard2/sim2026/cmd         dashboard → ESP32 (exact {"cmd":"ack"})
```

- **Transport:** MQTT over WebSocket (`wss://broker.emqx.io:8084/mqtt`) for the
  browser; plain MQTT TCP `broker.emqx.io:1883` for the Wokwi ESP32.
- **QoS:** 0. **Retain:** false. **Keepalive:** 30 s browser / 120 s firmware
  (the longer firmware keepalive tolerates Wokwi's slowed clock).
- **Command parser:** the firmware accepts only the exact payload
  `{"cmd":"ack"}` on the exact command topic. Empty, oversized, malformed or
  extra-field payloads are rejected.
- **ACK policy:** remote ACK can only mute/unmute the audible alarm. It can
  never clear the critical-reset latch, change a threshold or open the barrier.
- **Reconnect:** the firmware retries the broker every 15 s and uses a unique
  per-boot client ID so two simulator windows cannot kick each other. The
  dashboard reconnects every 4 s and ignores events from a superseded client.
- **Stale detection:** after 20 s without a telemetry frame the dashboard shows
  **LIVE STALE** and the age of the last frame.

Full payload and topic reference: [`docs/MQTT.md`](docs/MQTT.md).

## 9. Use a unique MQTT namespace

The default namespace is **public**. Any copy using it can see another team's
telemetry and can send commands to the wrong device.

1. Choose a short, lowercase prefix, for example
   `koshi/floodguard2/kathmandu-a-01`.
2. In the firmware, change:

   ```cpp
   #define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/kathmandu-a-01"
   ```

   For a physical build, put the override in `secrets.h` instead of editing
   the public default.
3. In the dashboard's **Topic prefix** field, enter exactly the same prefix and
   click **RECONNECT LIVE**.
4. Confirm the firmware boot log prints `[MQTT] topic <your-prefix>` and the
   dashboard shows **LIVE** with a small age.

A unique namespace reduces accidental cross-talk; it is **not**
authentication. Physical deployments must use MQTT over TLS with broker
credentials and a CA certificate.

See [`examples/topic-namespaces.md`](examples/topic-namespaces.md).

## 10. Build the physical prototype

The physical build is documented and compile-checked, but it has **not** been
tested on real hardware. The existing Arduino Uno cannot run this firmware:
the ESP32 is required for built-in Wi-Fi, dual-core headroom, ADC1 pins and the
Wokwi-compatible pin map.

Read these before wiring:

- [`docs/WIRING.md`](docs/WIRING.md) — pin map, ECHO divider, I²C level
  shifting, servo power, DHT11 pull-up, microSD.
- [`docs/SENSOR_CALIBRATION.md`](docs/SENSOR_CALIBRATION.md) — ADC raw values,
  water/rain calibration, LDR curve, ultrasonic geometry.
- [`docs/HARDWARE_IMPLEMENTATION.md`](docs/HARDWARE_IMPLEMENTATION.md) — BOM,
  substitutions, build order, enclosure and security checklist.
- [`examples/physical-configuration.md`](examples/physical-configuration.md) —
  sanitized build-mode and secrets checklist.

Critical electrical notes:

- ESP32 GPIOs are **3.3 V**. The HC-SR04 ECHO output is 5 V; use the
  **1 kΩ / 2 kΩ divider** (node → GPIO27, 2 kΩ to GND) or a level shifter.
- The DS1307 is a 5 V I²C device. Use a **bidirectional I²C level shifter**
  (or a 3.3 V-compatible DS3231) before connecting to GPIO21/22.
- Power the servo from a **separate regulated 5 V supply** with a common
  ground; add a 470–1000 µF bulk capacitor. Never drive a motor directly from
  a GPIO.
- The DHT11 data line needs a **10 kΩ pull-up to 3.3 V**.
- LEDs use 220 Ω series resistors; the button uses the internal pull-up and
  shorts to GND.
- Measure the water/rain/LDR raw values with a multimeter and set the
  calibration constants. Do not assume the Wokwi potentiometer scale.
- Use a relay/MOSFET driver for any real pump or barrier motor, and add a fuse
  and reverse-polarity protection.

## 11. Required components

| Component | Wokwi part | ESP32 pin | Physical module |
|---|---|---|---|
| ESP32 DevKit C V4 | `board-esp32-devkit-c-v4` | — | ESP32 DevKit C V4 (purchase) |
| LCD1602 I²C (0x27) | `wokwi-lcd1602` (`pins: i2c`) | SDA 21, SCL 22 | LCD1602 + PCF8574 backpack |
| DS1307 RTC (0x68) | `wokwi-ds1307` | SDA 21, SCL 22 | DS1307 module (level shift) |
| HC-SR04 ultrasonic | `wokwi-hc-sr04` | TRIG 26, ECHO 27 via 1k/2k divider | HC-SR04 |
| Water-level input | `wokwi-potentiometer` | SIG 34 | analog water-level sensor |
| Rainfall input | `wokwi-potentiometer` | SIG 35 | FC-37 rain module AO |
| Photoresistor module | `wokwi-photoresistor-sensor` | AO 32 | LDR module AO |
| DHT22 (Wokwi) | `wokwi-dht22` | SDA **15** | — |
| DHT11 (physical) | — | SDA **4** + 10 kΩ pull-up | DHT11 |
| Micro servo barrier | `wokwi-servo` | PWM 13 | SG90/MG90S + external 5 V |
| Piezo buzzer | `wokwi-buzzer` | signal 14 | passive/active buzzer |
| Green / yellow / red LEDs | `wokwi-led` + 220 Ω | 16 / 17 / 25 | LEDs + 220 Ω |
| Acknowledgment button | `wokwi-pushbutton` | 1.l → 33, 2.l → GND | momentary button |
| microSD (SPI) | `wokwi-microsd-card` | CS 5, SCK 18, MISO 19, MOSI 23 | microSD module (3.3 V) |

**Must purchase:** ESP32 DevKit C V4. A separate regulated 5 V ≥1 A servo
supply is strongly recommended. Most other parts can be reused from a standard
Arduino kit; see the BOM for substitutions.

## 12. Safety and warning logic

| Fused water level | State | Indicators |
|---|---|---|
| 0–34 % | NORMAL | Green ON, buzzer off |
| 35–54 % | CAUTION | Yellow ON, short beep every 5 s |
| 55–74 % | WARNING | Yellow flashing, repeated beeps |
| 75–89 % | DANGER | Red ON, fast alarm; barrier CLOSED |
| 90–100 % | CRITICAL | Red flashing, critical alarm; barrier CLOSED + reset latched |
| both water sensors invalid | SENSOR FAILURE | Red fault double-blink, distinct fault tone; fail-safe barrier CLOSED |

- **Hysteresis:** thresholds step up at 35/55/75/90 and step down 5 points
  below the current threshold.
- **Dual-sensor fusion:** the higher valid reading wins; the dashboard shows
  both and marks `SENSOR CHECK` if they differ by >20 points for 10 s.
- **Degraded mode:** if only one water sensor is valid, that sensor drives the
  state and the dashboard/serial/CSV mark `DEGRADED` and name the trusted
  sensor.
- **Barrier safety:** closure is re-evaluated continuously. DANGER/CRITICAL,
  total sensor failure, the WARNING + rapid-rise + rainfall ≥70 % combination,
  the critical latch and the startup interlock all hold the barrier closed.
- **Recovery:** requires level ≤30 %, healthy sensor(s), no unresolved
  advisory, 20 s stable, and (after CRITICAL) a **local** ACK.
- **ACK policy:** local button/serial `ack` mutes the alarm for 60 s and, once
  safe, clears the latched critical reset. Remote ACK is mute-only.

## 13. Data logging

The firmware creates/appends two CSV files on the microSD card. A schema
column lets 2.1 detect and preserve 2.0 files (`*_v20.csv`) instead of mixing
columns. If the card fails, the system keeps running, reports `SD FAULT/ERROR`,
and prints the same CSV line to Serial. CSV writes run in the network task, not
the safety loop.

- `sensor_log.csv` every 10 s (29 columns):
  `schema,timestamp,water_level,fused_valid,pot_level,pot_valid,ultrasonic_distance_cm,ultrasonic_level_pct,ultrasonic_valid,rainfall,rain_valid,temperature,humidity,dht_valid,ambient_light_pct,ambient_light_raw,warning_state,barrier_state,startup_interlock,recovery_active,recovery_remaining_s,rapid_rise,sensor_mismatch,sensor_failure,degraded_mode,trusted_sensor,mode,sensor_health,loop_max_us`
- `event_log.csv` on every transition/event (12 columns):
  `schema,timestamp,event_type,severity,water_level,mode,barrier_state,startup_interlock,recovery_active,rapid_rise,sensor_mismatch,description`

Invalid measurements are **empty fields** with `0` in the validity column,
never a fake zero. Timestamps come from the DS1307 (`YYYY-MM-DD HH:MM:SS`). If
the RTC is missing or invalid, the firmware uses a clearly labelled
`T+<seconds>s` uptime timestamp.

## 14. Known limitations

- The DHT one-wire read still runs in the safety loop and can block ~100 ms.
  Moving it to its own task is recommended for a production build.
- Wokwi's **Private IoT Gateway is not enabled**, so the ESP32 HTTP page/API
  cannot be reached at `localhost:9080` in this session. MQTT is the verified
  live path.
- Wokwi's web SD Card tab is upload-only; runtime CSV contents are not
  browsable. The continuous `[DATA]` serial lines are the evidence.
- Wokwi's simulated clock can run slower than wall time; the firmware uses a
  120 s MQTT keepalive and the dashboard a 20 s freshness window.
- The physical build mode compiled and booted in Wokwi with no credentials,
  but it has **not** been tested on real hardware.
- The potentiometers, rain sensor and light sensor are simulated in Wokwi; the
  dashboard distinguishes SIMULATED from ONLINE.
- The public MQTT broker and default namespace are for demonstration only.
  They are not a safety-control channel and provide no authentication.
- This is not a certified flood-warning or road-safety system.

## 15. Documentation and project files

- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — startup state machine,
  safety loop, FreeRTOS task, data flow, API/CSV schemas.
- [`docs/MQTT.md`](docs/MQTT.md) — topics, payloads, reconnection, namespace
  and security.
- [`docs/WIRING.md`](docs/WIRING.md) — Wokwi and physical wiring, divider,
  level shifting, power, DHT11/DHT22.
- [`docs/SENSOR_CALIBRATION.md`](docs/SENSOR_CALIBRATION.md) — ADC/pot mapping,
  water/rain module calibration, ultrasonic geometry, LDR curve.
- [`docs/TESTING.md`](docs/TESTING.md) — 32 scenarios with evidence and
  limitations.
- [`docs/HARDWARE_IMPLEMENTATION.md`](docs/HARDWARE_IMPLEMENTATION.md) — BOM,
  substitutions, build/enclosure/security notes.
- [`docs/AUDIT_V2_1.md`](docs/AUDIT_V2_1.md) — 2.1 engineering audit, confirmed
  bugs and fixes.
- [`CHANGELOG.md`](CHANGELOG.md) — version history.
- [`V2_1_RELEASE_REPORT.md`](V2_1_RELEASE_REPORT.md) — release verification
  summary.
- [`LICENSE_STATUS.md`](LICENSE_STATUS.md) — no open-source licence is granted.

---

Built as a demonstration prototype for the Mero Coding Class Robotics & IoT
Competition, Nepal. No credentials or personal data are stored in this
repository.
