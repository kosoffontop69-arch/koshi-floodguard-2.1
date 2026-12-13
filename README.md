# KOSHI FLOODGUARD 2.1

**Smart Flood Monitoring, Early Warning & Automatic Road Safety System**

A competition-grade ESP32 IoT demonstration developed for the **Mero Coding
Class Robotics & IoT Competition** in Nepal. It monitors a river/road channel
with two independent water-level methods, tracks rainfall, temperature,
humidity and ambient light, classifies flood danger with hysteresis, closes a
miniature road barrier automatically, and streams a live dashboard. It keeps
working locally when Wi-Fi is lost.

> **Engineering demonstration only.** Koshi FloodGuard is not a certified
> flood-warning or road-safety device. Never use it as the sole basis for a
> real road closure or personal-safety decision.

## Live links

| Resource | URL |
|---|---|
| **Live dashboard** | https://koshi-floodguard.vercel.app |
| **Source code** | https://github.com/kosoffontop69-arch/koshi-floodguard-2.1 |
| **Wokwi simulation** | https://wokwi.com/projects/483296757987164161 |
| **Downloads** | https://github.com/kosoffontop69-arch/koshi-floodguard-2.1/archive/refs/heads/main.zip |

The Vercel site is the existing static dashboard. It starts in DEMO mode and
switches to LIVE only when telemetry arrives from the Wokwi ESP32 over MQTT.
A public deployment does not guarantee MQTT availability and does not make the
telemetry private. The Wokwi project remains the separate interactive
electronics simulation.

---

## 1. The problem

Koshi Province's rivers rise quickly during monsoon rain. Road crossings can
become dangerous before communities receive an official warning. Koshi
FloodGuard explores a low-cost, locally buildable approach: continuous local
sensing, a clear escalating warning state, an automatic physical barrier,
audible and visual alarms, a dashboard for responders, and CSV records for
later review.

## 2. What the prototype does

- Measures water level with a water-level input **and** an HC-SR04 ultrasonic
  sensor.
- Detects **rapid rises** (8 percentage points in a 30-second window) and
  **sensor disagreement** (>20 points for 10 seconds).
- Classifies **NORMAL → CAUTION → WARNING → DANGER → CRITICAL** with
  5-point hysteresis.
- Monitors rainfall (context only), temperature/humidity (DHT22 in Wokwi,
  DHT11 on physical hardware), and ambient light.
- Drives green/yellow/red LEDs and a piezo buzzer with distinct non-blocking
  patterns.
- Closes a servo road barrier at DANGER/CRITICAL, on total sensor failure, on
  the WARNING + rapid-rise + heavy-rain combination, and while the critical
  latch is unresolved.
- Reopens only after a safe level is stable for 20 seconds, sensors agree, no
  advisory is active, and any critical event has been acknowledged.
- Shows rotating information on a 16×2 I²C LCD.
- Publishes live telemetry over MQTT and serves an HTTP dashboard/API.
- Logs sensor readings and events to a microSD card as CSV, with a Serial
  fallback.
- Keeps local sensing, warnings, barrier control, LCD and logging running when
  Wi-Fi, MQTT or the SD card fails.

## 3. Architecture overview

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
  through a mutex and bounded queues.
- The ultrasonic reader uses an ECHO edge ISR and a non-blocking state machine
  (no `pulseIn()` loop).
- Remote ACK is **MUTE-ONLY**. The physical/local ACK is the only
  critical-reset authority.

## 4. Wokwi project

**Official link:** https://wokwi.com/projects/483296757987164161

The project is saved as **Koshi FloodGuard 2.1**. It contains the ESP32
DevKit C V4, the full circuit (34 parts including notes, 51 connections), the
firmware, and the library list. See [`QUICK_START.md`](QUICK_START.md) for how
to run it and how to make your own copy.

## 5. Dashboard

Open [`dashboard/index.html`](dashboard/index.html) directly in Chrome, Edge,
Firefox or Safari. It loads its CSS, JavaScript and MQTT library from the
packaged `dashboard/` folder — no web server or install is required.

- **LIVE · WOKWI ESP32 / LIVE · PHYSICAL ESP32** — telemetry received over
  MQTT.
- **LIVE STALE · LAST FRAME SHOWN** — the last frame is older than the
  freshness window; the age is displayed.
- **DISCONNECTED · NO LIVE LINK** — no current MQTT link.
- **DEMO MODE · SIMULATED** — a local digital twin, always labelled.

Live MQTT uses `wss://broker.emqx.io:8084/mqtt` and the default topic prefix
`koshi/floodguard2/sim2026`. Multiple independent teams sharing that prefix
will see each other's data. See [`examples/topic-namespaces.md`](examples/topic-namespaces.md)
for assigning a unique namespace to each installation.

### Link health: broker ≠ device

The sensor-health panel shows two independent rows, because a healthy browser
socket says nothing about the ESP32:

| Row | Values |
|---|---|
| **BROKER LINK** | `CONNECTED`, `RECONNECTING`, `DISCONNECTED`, `ERROR` |
| **ESP32 TELEMETRY** | `RECEIVING LIVE DATA`, `WAITING FOR DEVICE`, `LIVE STALE`, `DEVICE DISCONNECTED` |
| **LAST TELEMETRY** | wall-clock time, age, source (`WOKWI_ESP32` / `PHYSICAL_ESP32`) and payload size |
| **SUBSCRIBED TOPIC** | the exact `…/telemetry` topic the broker acknowledged |

If **BROKER LINK** is `CONNECTED` but **ESP32 TELEMETRY** stays
`WAITING FOR DEVICE`, the Wokwi tab is the problem, not the dashboard:

- Wokwi throttles a simulation whose tab is hidden. Keep the Wokwi tab visible
  (tile the Wokwi and dashboard windows side by side, or use two monitors)
  while presenting.
- Run **one** simulation at a time. Every instance shares the same simulated
  chip ID; the firmware appends a per-boot token to the MQTT client ID so two
  windows cannot kick each other, but the hidden one still stops publishing.
- If Wi-Fi never associates after a build, press **Restart** once. The serial
  console reports `[WIFI] status=` and `[MQTT] diag` so the state is visible
  instead of silent.

The browser console prints a `[kf-mqtt]` trail: connect, subscribe request,
subscribe acknowledgement, topic, payload bytes, JSON parse result and the
accept/reject decision.

## 6. Technology stack

| Layer | Technology |
|---|---|
| Controller | ESP32 DevKit C V4 (ESP32-WROOM-32), Arduino-ESP32 |
| Firmware | C++ / Arduino, FreeRTOS tasks, queues and mutex |
| Sensors | HC-SR04, analog water sensor, rain module, LDR, DHT11/DHT22 |
| Outputs | LCD1602 I²C, servo, LEDs, piezo buzzer |
| Storage | DS1307 RTC, microSD (SPI, FAT32) |
| Connectivity | Wi-Fi, HTTP `WebServer`, MQTT via PubSubClient |
| Dashboard | HTML5, CSS3, vanilla JavaScript, mqtt.js over WebSocket |
| Simulation | Wokwi web simulator |
| Security (physical) | MQTT over TLS, CA verification, HTTP control token |

## 7. Components

| Component | Quantity | Notes |
|---|---:|---|
| ESP32 DevKit C V4 | 1 | Required purchase |
| LCD1602 + I²C backpack (0x27) | 1 | 16×2, 3.3 V |
| DS1307 RTC | 1 | 5 V module; use a level shifter or DS3231 |
| HC-SR04 ultrasonic | 1 | Or JSN-SR04T waterproof |
| Water-level sensor | 1 | Analog; calibrate dry/wet raw values |
| Rain sensor (FC-37/YL-83) | 1 | Analog AO; calibrate and account for inversion |
| LDR module | 1 | 3.3 V AO |
| DHT11 (physical) / DHT22 (Wokwi) | 1 | DHT11 on GPIO4, 10 kΩ pull-up |
| microSD breakout + card | 1 | 3.3 V, SPI |
| SG90/MG90S servo | 1 | External 5 V supply recommended |
| Piezo buzzer | 1 | 5 V |
| Green/yellow/red LEDs | 3 | 220 Ω series resistors |
| 1 kΩ + 2 kΩ resistors | 1 each | HC-SR04 ECHO divider |
| 10 kΩ resistors | 2 | DHT pull-up, SD CS pull-up |
| Momentary pushbutton | 1 | ACK/reset, to GND |
| Breadboard + jumpers | as needed | Or perfboard |
| Regulated 5 V ≥1 A supply | 1 | Servo, common ground |

See [`docs/HARDWARE_IMPLEMENTATION.md`](docs/HARDWARE_IMPLEMENTATION.md) for
the reusable-parts list and purchase notes.

## 8. Installation

1. Extract the ZIP/folder to any location. Avoid paths with unusual
   permissions; the package itself is path-independent.
2. Optional: open the Wokwi project (no install needed) and start the
   simulation.
3. Open `dashboard/index.html` in a modern browser for the dashboard.
4. For a physical build, install the Arduino IDE or `arduino-cli`, the
   ESP32 board package, and the five libraries listed in
   [`wokwi/libraries.txt`](wokwi/libraries.txt).
5. Copy `firmware/secrets.h.example` to `firmware/secrets.h` only for a
   physical deployment; fill in your own Wi-Fi/MQTT values. Never commit it.

## 9. Running

### Simulator

Open the Wokwi link, press **Start the simulation**, and adjust the two
potentiometers and the HC-SR04 distance slider. The LCD rotates five pages;
the Serial Monitor shows boot, events, `[METRICS]` and `[DATA]` rows.

### Dashboard

Open `dashboard/index.html`. It starts in DEMO mode and automatically switches
to LIVE when valid telemetry arrives. Use the DEMO/LIVE MQTT buttons to switch
manually. The dashboard never presents demo values as live.

### Physical build

Wire per [`docs/WIRING.md`](docs/WIRING.md), set the build mode to
`KOSHI_MODE_PHYSICAL`, configure `firmware/secrets.h`, flash the firmware, and
open Serial at 115200. Verify RTC/SD/Wi-Fi/MQTT, then calibrate the sensors
using [`docs/SENSOR_CALIBRATION.md`](docs/SENSOR_CALIBRATION.md).

## 10. Physical construction

- ESP32 GPIOs are **3.3 V**. Use the 1 kΩ/2 kΩ divider on the HC-SR04 ECHO.
- Level-shift the 5 V DS1307 I²C module, or use a 3.3 V DS3231.
- Power the servo from a separate regulated 5 V supply with a common ground
  and a bulk capacitor.
- Power the water/rain/LDR modules from 3.3 V where possible; never let an
  analog output exceed 3.3 V.
- Use a 10 kΩ pull-up on the DHT11 data line and on the microSD CS line.
- Use a relay/MOSFET driver for any real pump or barrier motor.
- Enclose the electronics in a dry box, add strain relief, a fuse and
  reverse-polarity protection.

Full details: [`docs/WIRING.md`](docs/WIRING.md) and
[`docs/HARDWARE_IMPLEMENTATION.md`](docs/HARDWARE_IMPLEMENTATION.md).

## 11. Documentation

- [`QUICK_START.md`](QUICK_START.md) — seven-step guide for a new person.
- [`TEAMMATE_SETUP.md`](TEAMMATE_SETUP.md) — software, Wokwi, firmware,
  dashboard and contribution workflow.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — startup state machine,
  safety loop, FreeRTOS task, data flow, API/CSV schemas.
- [`docs/WIRING.md`](docs/WIRING.md) — Wokwi and physical wiring.
- [`docs/SENSOR_CALIBRATION.md`](docs/SENSOR_CALIBRATION.md) — ADC, water,
  rain, LDR, ultrasonic and DHT calibration.
- [`docs/TESTING.md`](docs/TESTING.md) — 32 scenarios with evidence.
- [`docs/HARDWARE_IMPLEMENTATION.md`](docs/HARDWARE_IMPLEMENTATION.md) — BOM,
  build, security and validation checklists.
- [`docs/AUDIT_V2_1.md`](docs/AUDIT_V2_1.md) — engineering audit and fixes.
- [`CHANGELOG.md`](CHANGELOG.md) — version 2.1 changes.
- [`V2_1_RELEASE_REPORT.md`](V2_1_RELEASE_REPORT.md) — release report.
- [`FILE_MANIFEST.md`](FILE_MANIFEST.md) — file list and SHA-256 checksums.
- [`LICENSE_STATUS.md`](LICENSE_STATUS.md) — licensing status.

## 12. Known limitations

- The DHT one-wire read can block the safety loop for ~100 ms; a dedicated DHT
  task is recommended for production.
- The physical build is compile/boot verified but has **not** been tested on
  real hardware in this package.
- Wokwi's Private IoT Gateway is not enabled, so the ESP32-served HTTP page
  cannot be reached from the host in the demo; MQTT is the verified live path.
- Wokwi's SD Card tab is upload-only; runtime CSV contents are not browsable
  in the simulator.
- The public MQTT broker is a demonstration transport. Physical deployments
  must use TLS, authentication and a private topic namespace.
- Tests 12/32 cannot inspect runtime CSV bytes in Wokwi; serial rows are the
  evidence. Test 17 (startup with both sensors failed) is blocked by RAM-only
  fault flags; the runtime equivalent passes.
- The prototype is not a certified flood-warning system.

## 13. Safety disclaimer

This is an educational and competition prototype. It must not be used as the
sole means of closing a real road, operating a pump, or making a personal
safety decision. Real deployments require certified sensors, redundant
communications, fail-safe mechanical design, electrical protection, and
authorization from the responsible road/emergency authority.

---

**Wokwi:** https://wokwi.com/projects/483296757987164161
**Version:** 2.1.0 · **Released:** 2026-12-13
