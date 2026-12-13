# Teammate Setup — Koshi FloodGuard 2.1

This guide is for someone receiving the project and working on it for the
first time. It explains what runs where, what can be simulated, what needs
real hardware, and how to contribute without breaking the official project.

**Official Wokwi project:** https://wokwi.com/projects/483296757987164161

---

## 1. Project overview

Koshi FloodGuard 2.1 is an ESP32 flood-monitoring and automatic road-safety
prototype. The firmware reads two water-level sources (analog water input and
HC-SR04 ultrasonic), rain, light, temperature and humidity. It classifies the
flood state with hysteresis, drives LEDs/buzzer/LCD, controls a servo barrier,
logs CSV to microSD, and publishes telemetry over MQTT. A static dashboard
shows LIVE or DEMO data.

The project ships in three layers:

1. **Wokwi simulation** — the full circuit and firmware, no hardware needed.
2. **Local dashboard** — HTML/CSS/JS + bundled mqtt.js, no install needed.
3. **Physical build** — ESP32 and modules, documented wiring and calibration.

## 2. Folder structure

```
Koshi-FloodGuard-2.1-Share/
├── README.md
├── QUICK_START.md
├── TEAMMATE_SETUP.md
├── CHANGELOG.md
├── V2_1_RELEASE_REPORT.md
├── LICENSE_STATUS.md
├── FILE_MANIFEST.md
├── DISTRIBUTION_REPORT.md
├── .gitignore
├── firmware/
│   ├── koshi_floodguard.ino
│   └── secrets.h.example
├── wokwi/
│   ├── diagram.json
│   └── libraries.txt
├── dashboard/
│   ├── index.html
│   ├── style.css
│   ├── app.js
│   └── vendor/mqtt.min.js
├── docs/
│   ├── AUDIT_V2_1.md
│   ├── ARCHITECTURE.md
│   ├── WIRING.md
│   ├── SENSOR_CALIBRATION.md
│   ├── TESTING.md
│   └── HARDWARE_IMPLEMENTATION.md
├── screenshots/
│   ├── wokwi-normal.png
│   ├── wokwi-warning.png
│   ├── wokwi-danger.png
│   ├── wokwi-critical.png
│   ├── dashboard-desktop.png
│   └── dashboard-mobile.png
└── examples/
    ├── README.md
    └── topic-namespaces.md
```

## 3. Required software

| Task | Software |
|---|---|
| Run the simulation | A modern browser; Wokwi account (free) |
| Open the dashboard | Chrome, Edge, Firefox or Safari |
| Edit firmware | VS Code, Notepad++, Arduino IDE or any text editor |
| Compile/flash physical | Arduino IDE 2.x or `arduino-cli` |
| Physical board package | `esp32` by Espressif |
| Version control (optional) | Git |

No Python, Node.js, npm or build tool is required for the dashboard or the
Wokwi simulation. The dashboard's MQTT library is bundled.

## 4. Wokwi access

1. Create/sign in to a free Wokwi account.
2. Open https://wokwi.com/projects/483296757987164161.
3. Press **Start the simulation**.
4. The project is the **official** copy. Do not edit or overwrite it unless
   you are the owner.

### Create your own copy

- Use the Wokwi project menu's **Save a copy** / **Duplicate** function if
  your account offers it.
- Otherwise, create a new **ESP32** project and copy:
  - `firmware/koshi_floodguard.ino` into `sketch.ino`
  - `wokwi/diagram.json` into `diagram.json`
  - install the libraries named in `wokwi/libraries.txt` with the Wokwi
    Library Manager.
- Keep your copy's URL separate and identify it in your notes.

### Avoiding damage to the official project

- Do not press Save in the official project after changing files.
- Do not rename or delete the official project.
- Do not change its visibility or sharing settings.
- Work in your own copy or in the local package.

## 5. Firmware instructions

The main file is `firmware/koshi_floodguard.ino`.

Key sections:

- **1. Configuration:** `KOSHI_BUILD_MODE`, pin constants, thresholds, timing,
  MQTT/TLS/HTTP security policy.
- **2. Types and state:** warning states, event/history structures, FreeRTOS
  queues, health state.
- **3. Hardware init:** fail-safe GPIO order, servo CLOSED, LCD/RTC/SD.
- **4. Sensors:** analog readers, interrupt-driven ultrasonic state machine.
- **5. Validation/state:** hysteresis, rapid rise, mismatch, barriers.
- **6. Barrier/recovery:** continuous interlocks, 20 s recovery, ACK policy.
- **7. Outputs:** LEDs, buzzer, LCD, clock.
- **8. Logging:** event ring, 29-column sensor CSV, 12-column event CSV.
- **9. Networking:** FreeRTOS network task, Wi-Fi/MQTT/HTTP, SD write queue.
- **10–12:** JSON builders, HTTP API, serial bench console.
- **13. Setup/loop:** startup ordering, safety-loop metrics.
- **14. Embedded dashboard:** the ESP32-served copy.

Do not change safety thresholds or the startup ordering without testing all
32 scenarios in `docs/TESTING.md`.

## 6. Dashboard instructions

1. Open `dashboard/index.html`.
2. Confirm the badge is **DEMO MODE · SIMULATED** at first.
3. Wait for telemetry; it switches to **LIVE · WOKWI ESP32**.
4. Use **DEMO** / **LIVE MQTT** to switch manually.
5. If no live data arrives, the badge shows **LIVE STALE** or
   **DISCONNECTED**; it never labels old/demo data as live.

The dashboard loads only relative files from its own folder. If CSS or JS is
missing, check that the complete `dashboard/` folder was extracted.

## 7. Arduino/ESP32 environment

1. Install Arduino IDE 2.x or `arduino-cli`.
2. Add the Espressif board package URL in Preferences:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Install **esp32 by Espressif Systems** in Boards Manager.
4. Select **ESP32 DevKit C V4** (or a compatible ESP32-WROOM-32 board).
5. Install these libraries via Library Manager:
   - `LiquidCrystal I2C`
   - `DHT sensor library for ESPx`
   - `RTClib`
   - `ESP32Servo`
   - `PubSubClient`
6. Open `firmware/koshi_floodguard.ino`.
7. For physical mode, set `KOSHI_BUILD_MODE` to `KOSHI_MODE_PHYSICAL`, create
   `firmware/secrets.h` from `secrets.h.example`, and fill in your own values.
8. Compile and upload.

**Wokwi mode must keep `KOSHI_BUILD_MODE` as `KOSHI_MODE_WOKWI`.** Physical
mode uses DHT11 on GPIO4; the Wokwi circuit uses DHT22 on GPIO15.

## 8. Physical hardware configuration

Read `docs/WIRING.md` and `docs/SENSOR_CALIBRATION.md` before wiring.

Minimum purchases: **ESP32 DevKit C V4**, a regulated 5 V ≥1 A supply for the
servo, and a microSD breakout/card if not already available. The existing
Arduino kit's LEDs, resistors, breadboard, buzzer, LCD, servo, ultrasonic,
water sensor, rain sensor, LDR and DHT11 can be reused.

Critical checks:

- HC-SR04 ECHO → 1 kΩ/2 kΩ divider → GPIO27.
- DS1307 5 V I²C → bidirectional level shifter (or DS3231).
- Servo V+ → external 5 V, common ground.
- DHT11 DATA → GPIO4 + 10 kΩ pull-up to 3.3 V.
- Analog module outputs must never exceed 3.3 V.
- microSD CS → 10 kΩ pull-up to 3.3 V.

## 9. Simulation vs real hardware

| Feature | Wokwi | Physical |
|---|---|---|
| ESP32, circuit, firmware logic | Yes | Yes |
| Wi-Fi/MQTT/dashboard | Yes | Yes, with your network/broker |
| Water/rain/light inputs | Potentiometers/LDR controls | Real sensors; must calibrate |
| Ultrasonic | Simulated HC-SR04 | Real HC-SR04; divider required |
| DHT | DHT22 on GPIO15 | DHT11 on GPIO4 + pull-up |
| Servo barrier | Simulated servo | Real servo + external supply |
| microSD logging | Simulated card; contents not browsable | Real card; inspect on PC |
| RTC | Simulated DS1307 | Real DS1307/DS3231 + level shifting |
| Security/TLS | Demo public broker, plain TCP | TLS + CA + credentials required |

You can inspect and demonstrate almost the entire system without buying
hardware. Only electrical behaviour, real sensor noise, power integrity and
the physical barrier need real components.

## 10. Making local changes

- Work on a copy of the package or a Git branch.
- Keep `KOSHI_MODE_WOKWI` working; do not break the official simulation.
- If you change pins, update `firmware/koshi_floodguard.ino`,
  `wokwi/diagram.json`, and `docs/WIRING.md` together.
- If you change the MQTT topic prefix, update the firmware default and the
  dashboard's **Topic prefix** field; keep them synchronized.
- If you change the CSV schema, update `docs/ARCHITECTURE.md` and the
  dashboard/API consumers.
- Re-run the relevant tests in `docs/TESTING.md`.
- Do not commit `secrets.h`, `.env`, keys or certificates.

## 11. Reporting bugs

Please include:

1. What you expected.
2. What happened.
3. Steps to reproduce (Wokwi or physical).
4. The serial log around the event (remove any credentials).
5. Firmware version (`2.1.0`), build mode, browser/OS.
6. A screenshot if it is a dashboard issue.

Do not include Wi-Fi passwords, MQTT passwords, tokens or private keys.
Open an issue in the repository if one exists, or send the report to the
project owner.

## 12. Contributing improvements

- Keep the existing visual design and safety behaviour.
- Prefer small, tested changes over rewrites.
- Update documentation and the changelog with behaviour changes.
- Add or update a test in `docs/TESTING.md` with real evidence.
- Do not weaken safety rules to make a demo pass.
- Do not add a licence or publish the project without the owner's
  authorization (see `LICENSE_STATUS.md`).

## 13. Security notes

- The public MQTT broker and default namespace are for demonstration only.
- Multiple copies using the same namespace will interfere; assign a unique
  namespace per team/device (see `examples/topic-namespaces.md`).
- Physical mode requires MQTT over TLS with CA verification and a private
  namespace.
- Remote ACK is mute-only; the local button is the only critical-reset
  authority.
- Keep the serial console local; do not expose it over the network.
