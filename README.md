# THE HYDROALERT 1.0

**Flood Monitoring & Automatic Road Safety System**

An affordable Arduino Uno project that watches a road channel with two
independent water-level methods, warns drivers with LEDs and a buzzer, and
automatically lowers a miniature road barrier before flood water can reach the
road. A photoresistor switches the streetlights on when it gets dark.

> **School demonstration prototype.** This is not a certified flood-warning or
> road-safety system. Never use it as the sole basis for a real road closure or
> a personal-safety decision.

| Resource | Link |
|---|---|
| **Project website** | https://koshi-floodguard.vercel.app |
| **Source code** | https://github.com/kosoffontop69-arch/the-hydroalert |
| **Download ZIP** | https://github.com/kosoffontop69-arch/the-hydroalert/archive/refs/heads/main.zip |
| **Wokwi simulation** | https://wokwi.com/projects/483388908063301633 |

---

## 1. What it does

- Measures the water level with an **analog water-level probe** on A0.
- Independently measures the air gap above the water with an **HC-SR04
  ultrasonic sensor** on D2/D3.
- Uses the **higher valid reading** to classify the situation. The two sensors
  are never averaged away.
- Shows the water level, state and barrier position on a **16×2 I²C LCD**.
- Drives **green / yellow / red** status LEDs and a buzzer with three distinct
  warning patterns.
- Closes a **servo road barrier** at DANGER or when the ultrasonic sensor is
  invalid (fail-safe).
- Reopens the barrier only after **five continuous seconds** at a safe level.
- Switches **two streetlights** on in darkness and off in daylight using a
  two-threshold LDR routine that prevents flicker at dusk.

Everything runs on the Arduino Uno. There is no Wi-Fi, MQTT, cloud service,
database, RTC or SD card in this version.

## 2. Quick start

### Wokwi (no hardware needed)

1. Open https://wokwi.com/projects/483388908063301633.
2. Press **Start the simulation**.
3. Move the **WATER LEVEL** potentiometer and the **HC-SR04** distance slider.
4. Watch the LCD, LEDs, servo, buzzer and Serial Monitor.

### Real hardware

1. Wire the circuit using [`docs/WIRING.md`](docs/WIRING.md).
2. Install the two libraries with the Arduino IDE Library Manager:
   - **LiquidCrystal I2C**
   - **Servo** (bundled with the Arduino IDE)
3. Open [`sketch.ino`](sketch.ino), select **Arduino Uno**, and upload.
4. Calibrate `WATER_DRY`, `WATER_FULL`, `EMPTY_GAP_MM` and `FULL_GAP_MM` for
   your own sensor and container. The model-derived starting values are
   `EMPTY_GAP_MM = 65.2` (acoustic face 86.4 mm to dry bed 21.2 mm) and
   `FULL_GAP_MM = 31.4` (to basin rim 55.0 mm); verify with a ruler on the
   physical build. See [`docs/WIRING.md`](docs/WIRING.md#6-calibration).
5. Power the servo from a separate regulated 5 V supply with a common ground
   if the Arduino's 5 V rail cannot supply its current.

## 3. How it works

```
Water probe (A0) ─┐
                  ├─► Arduino Uno ─► LCD, green/yellow/red LEDs, buzzer
HC-SR04 (D2/D3) ──┘                └─► servo road barrier (D10)
LDR (A1) ─────────► streetlights (D8, D9)
```

1. The probe turns the water depth into a 0–100 % reading.
2. The ultrasonic sensor turns the air gap into a second 0–100 % reading.
3. The higher valid reading selects **NORMAL**, **CAUTION** or **DANGER**. An
   invalid ultrasonic reading selects **FAULT**.
4. NORMAL / CAUTION / DANGER / FAULT drive the LEDs, buzzer and barrier.
5. The LDR controls the two streetlights with hysteresis.
6. The barrier stays closed for five safe seconds before reopening.

Full explanation: [`docs/HOW_IT_WORKS.md`](docs/HOW_IT_WORKS.md).

## 4. Warning states

| State | Trigger | Green | Yellow | Red | Buzzer | Barrier |
|---|---|---|---|---|---|---|
| NORMAL | level < 50 % | ON | OFF | OFF | off | open after recovery |
| CAUTION | 50–74 % | OFF | ON | OFF | 1000 Hz beep every 2 s | stays open |
| DANGER | ≥ 75 % | OFF | OFF | ON | continuous 2000 Hz | CLOSED |
| FAULT | ultrasonic invalid | OFF | OFF | ON | 1500 Hz beep every 1 s | CLOSED |

The barrier starts **CLOSED** on every boot and reopens only after a safe level
has held for five seconds.

## 5. Components

| Component | Qty | Purpose |
|---|---:|---|
| Arduino Uno | 1 | Controller |
| Water-level sensor | 1 | Analog water measurement |
| HC-SR04 ultrasonic sensor | 1 | Independent level measurement |
| LCD1602 with I²C backpack (0x27) | 1 | Status display |
| Micro servo (SG90 / MG90S) | 1 | Road barrier |
| Green LED | 1 | NORMAL |
| Yellow LED | 1 | CAUTION |
| Red LED | 1 | DANGER / FAULT |
| LDR sensor module | 1 | Automatic streetlights |
| White LEDs | 2 | Streetlights |
| Piezo buzzer | 1 | Audible warning |
| 220 Ω resistors | 5+ | LED current limiting |
| Breadboard and jumper wires | — | Assembly |

No ESP32, Wi-Fi module, DHT sensor, rain sensor, RTC, SD card, GPS or GSM is
required. Details and reuse notes: [`docs/COMPONENTS.md`](docs/COMPONENTS.md).

## 6. Pin map

| Component | Arduino Uno pin |
|---|---|
| HC-SR04 TRIG | D2 |
| HC-SR04 ECHO | D3 |
| Green LED | D5 |
| Yellow LED | D6 |
| Red LED | D7 |
| Streetlight LED 1 | D8 |
| Streetlight LED 2 | D9 |
| Servo signal | D10 |
| Buzzer | D11 |
| Water-level sensor | A0 |
| LDR module | A1 |
| LCD SDA | A4 |
| LCD SCL | A5 |

LCD I²C address: **0x27**. Wiring and power notes:
[`docs/WIRING.md`](docs/WIRING.md).

## 7. Project structure

```
the-hydroalert/
├── README.md
├── LICENSE_STATUS.md
├── .gitignore
├── .gitattributes
├── sketch.ino              # canonical Arduino Uno firmware
├── diagram.json            # canonical Wokwi circuit
├── libraries.txt           # Wokwi library list
├── website/
│   ├── index.html
│   ├── style.css
│   └── assets/             # circuit and warning-state screenshots
├── docs/
│   ├── WIRING.md
│   ├── COMPONENTS.md
│   ├── HOW_IT_WORKS.md
│   ├── TESTING.md
│   ├── FINAL_ENGINEERING_AUDIT.md
│   └── FINAL_CONSISTENCY_REPORT.md
├── 3d-design/              # physical construction model (see its own README)
│   ├── THE_HYDROALERT.blend
│   ├── exports/            # full uncompressed GLB + 11 watertight STLs
│   ├── renders/            # 12 presentation renders (1600×1100)
│   ├── forma/              # Sculta parametric sources for the sensor holders
│   └── docs/               # dimensions, assembly, printing, BOM, placement, checklist
└── screenshots/            # the same images, for repository browsing
```

The Wokwi project is the owned copy **THE HYDROALERT**. The local `sketch.ino`
is canonical (millimetre-precision ultrasonic calibration, compile-time guards
and a 600 ms startup-message hold). **Synchronization caveat:** the last save
of the online Wokwi project still holds the pre-correction sketch because no
Wokwi account session is signed in on the build machine; the corrected sketch
and `diagram.json` (`distance: "5"`) were compiled in an unsaved editor session.
The website is a static showcase with no backend, database or paid service.

## 8. Testing

The seven demonstrations (NORMAL, CAUTION, DANGER, FAULT, RECOVERY,
STREETLIGHTS and SYSTEM RESTART) and their observed results are recorded in
[`docs/TESTING.md`](docs/TESTING.md). The physical prototype has **not** been
assembled; only the Wokwi simulation has been run.

## 9. Safety notes

- Use only low-voltage, isolated supplies around water.
- Disconnect power before changing wiring.
- Use a 220 Ω series resistor for every LED.
- Power the servo from a separate regulated 5 V supply (≥1 A) with a **common
  ground** if the Arduino rail browns out or the board resets.
- Keep the water container away from mains wiring and laptops.
- This is a demonstration model, not a certified safety device.

## 10. Licence

No open-source licence is granted. See
[`LICENSE_STATUS.md`](LICENSE_STATUS.md).

---

Built as a school competition prototype. The website's illustrative
simulation is not live physical hardware telemetry.
