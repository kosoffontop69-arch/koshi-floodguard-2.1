# Koshi FloodGuard 2.1 — Quick Start

This guide gets a completely new person from the ZIP to a running simulation
and dashboard in about ten minutes. No physical components are required.

**Official Wokwi project:** https://wokwi.com/projects/483296757987164161

---

## Step 1 — Download

You should have received either:

- `Koshi-FloodGuard-2.1-Share.zip`, or
- a link to the GitHub repository / shared folder.

If you downloaded a ZIP, keep it somewhere you can find it, such as your
Downloads folder. Do not rename the internal files.

## Step 2 — Extract

### Windows

Right-click the ZIP → **Extract All…** → choose a folder → **Extract**.

### macOS

Double-click the ZIP. It extracts to a folder with the same name.

### Linux

```bash
unzip Koshi-FloodGuard-2.1-Share.zip
```

You should see a root folder named `Koshi-FloodGuard-2.1-Share` containing
`README.md`, `firmware/`, `dashboard/`, `wokwi/`, `docs/`,
`screenshots/`, `examples/`, and the distribution reports.

## Step 3 — Open Wokwi

1. Open https://wokwi.com/projects/483296757987164161 in a modern browser.
2. Press **Start the simulation** (the green play/restart control).
3. Watch the serial monitor. After boot, the barrier is **CLOSED** during the
   startup interlock. After about 20 seconds of safe readings it opens.
4. Adjust the **WATER LEVEL** potentiometer. The LCD and serial monitor show
   NORMAL → CAUTION → WARNING → DANGER → CRITICAL.
5. Adjust the **RAINFALL** potentiometer. Rain is context only; heavy rain
   alone must not raise the flood state.
6. Move the **HC-SR04** distance slider to change the ultrasonic water level.
7. Observe the green/yellow/red LEDs, the servo barrier, the buzzer, and the
   LCD pages.

### Make your own Wokwi copy

Do not edit the official project unless you are the owner.

- In Wokwi, open the project menu (the **⋯** or project title menu) and look
  for **Save a copy** / **Duplicate**. If available, save it to your own
  account and rename it.
- If your account does not show that option, create a **new ESP32 project**
  and copy the three project files from this package:
  - `firmware/koshi_floodguard.ino` → the new `sketch.ino`
  - `wokwi/diagram.json` → the new `diagram.json`
  - `wokwi/libraries.txt` → install those libraries with the Wokwi Library
    Manager (the names are listed in the file).
- Never overwrite the official project. Keep your copy’s URL separate.

## Step 4 — Open the dashboard

1. Open the extracted folder.
2. Double-click `dashboard/index.html` (or right-click → Open With → Chrome).
3. The dashboard loads its CSS, JavaScript and MQTT library from the same
   folder. No server or install is required.

### Dashboard states

| Badge | Meaning |
|---|---|
| **LIVE · WOKWI ESP32** | Telemetry is arriving from the Wokwi simulation over MQTT |
| **LIVE · PHYSICAL ESP32** | Telemetry is arriving from a physical ESP32 |
| **LIVE STALE · LAST FRAME SHOWN** | The last frame is older than the freshness window; the age is shown |
| **DISCONNECTED · NO LIVE LINK** | No current MQTT link |
| **DEMO MODE · SIMULATED** | The local digital twin is running; every value is simulated |

The dashboard starts in DEMO mode and switches to LIVE automatically when
valid telemetry arrives. Use the **DEMO** and **LIVE MQTT** buttons to switch
manually.

**Live MQTT requirements:** the public EMQX broker over WSS
(`wss://broker.emqx.io:8084/mqtt`) and the topic prefix
`koshi/floodguard2/sim2026`. If your browser blocks WebSockets, try another
modern browser or network. The public broker is a demo service and may be
unavailable.

## Step 5 — Inspect the firmware

Open `firmware/koshi_floodguard.ino` in any text editor (VS Code, Notepad++,
Arduino IDE).

- **Build mode and pins:** the `1. CONFIGURATION` section near the top.
  `KOSHI_BUILD_MODE` selects Wokwi or physical; `PIN_*` constants define the
  pin map.
- **Warning thresholds:** `WATER_CAUTION`, `WATER_WARNING`, `WATER_DANGER`,
  `WATER_CRITICAL`, `WATER_HYSTERESIS`, `WATER_RECOVERY_LEVEL`.
- **Timing:** `FAST_SENSOR_MS`, `ULTRA_SENSOR_MS`, `DHT_SENSOR_MS`,
  `RECOVERY_STABLE_MS`, `RAPID_RISE_WINDOW_MS`.
- **Security:** `REMOTE_ACK_ENABLED`, the strict `{"cmd":"ack"}` parser, and
  the TLS/token configuration in `firmware/secrets.h.example`.
- **Startup sequence:** `setup()` and `initializePins()` show the fail-safe
  barrier-closed ordering.

The file is heavily commented. Do not change safety thresholds unless you
understand the consequences.

## Step 6 — Read the hardware documentation

- `docs/WIRING.md` — Wokwi and physical pin map, ECHO divider, I²C level
  shifting, servo power, DHT11/DHT22.
- `docs/SENSOR_CALIBRATION.md` — ADC raw values, water/rain calibration, LDR,
  ultrasonic geometry.
- `docs/HARDWARE_IMPLEMENTATION.md` — bill of materials, reusable parts,
  purchase list, build and security checklists.
- `docs/ARCHITECTURE.md` — startup state machine, safety loop, FreeRTOS task,
  data flow and CSV/API schemas.

## Step 7 — Run the tests

Use the Wokwi controls and the Serial Monitor. You can type commands into the
Serial input box:

| Demonstration | What to do | What to expect |
|---|---|---|
| NORMAL | Water ~20 % | Green LED, barrier OPEN after startup, no buzzer |
| CAUTION | Water ~40 % | Yellow LED, short periodic beep |
| WARNING | Water ~60 % | Flashing yellow, repeated beeps, barrier stays OPEN |
| DANGER | Water ~80 % | Red LED, barrier CLOSES, fast alarm |
| CRITICAL | Water ~92 % | Red flashing, critical reset latched, barrier CLOSED |
| Rapid rise | Step water from ~20 % to ~57 % | `RAPID RISE` advisory after the 30 s window |
| Heavy rain | Rain 90 %, water 20 % | State stays NORMAL; rain is context only |
| Sensor disagreement | Water 57 %, ultrasonic 21 % | `SENSOR CHECK` after 10 s; higher reading drives the state |
| Warning combination | WARNING + rapid rise + rain 90 % | Barrier closes without a warning-state change |
| Sensor failure | Serial `fault water on`, then `fault ultra on` | SENSOR_FAILURE, barrier CLOSED, empty invalid fields |
| Remote ACK limit | Serial `ack remote` during CRITICAL | Alarm mutes; critical latch stays |
| Local recovery | Return to 20 %, serial `ack`, wait 20 s | Barrier reopens after the countdown |
| Wi-Fi loss | Serial `wifi off`, then `wifi on` | Local monitoring continues; MQTT recovers |
| SD failure | Serial `fault sd on`, then `fault sd off` | `SD FAULT`, safety and `[DATA]` continue |
| Dashboard stale | Pause the Wokwi simulation | `LIVE STALE · LAST FRAME SHOWN` with age |

Full evidence and honest gaps are in `docs/TESTING.md`.

---

**Safety:** this is an engineering demonstration, not a certified flood
warning or road-safety system. Do not use it to close a real road.
