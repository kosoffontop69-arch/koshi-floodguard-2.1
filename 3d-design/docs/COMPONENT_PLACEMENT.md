# COMPONENT PLACEMENT AND WIRING MAP (corrected)

Coordinates are model millimetres, origin at the centre of the base footprint,
Z = 0 at the table, −Y toward the viewer. Source of truth:
`THE_HYDROALERT.blend` and `sketch.ino`.

## 1. Pin map (matches `sketch.ino` and `diagram.json`)

| Component | Arduino Uno pin | Wire colour in the model |
|---|---|---|
| Ultrasonic TRIG | D2 | white |
| Ultrasonic ECHO | D3 | green |
| Green LED (NORMAL) | D5 | white |
| Yellow LED (CAUTION) | D6 | yellow |
| Red LED (DANGER / FAULT) | D7 | red |
| Streetlight 1 | D8 | white |
| Streetlight 2 | D9 | white |
| Servo signal | D10 | orange |
| Buzzer | D11 | yellow |
| Water-level signal | A0 | green |
| LDR output | A1 | yellow |
| LCD SDA | A4 | blue |
| LCD SCL | A5 | yellow |
| 5 V | 5V | red |
| GND | GND (common) | black |

LCD I²C address: **0x27**. No other sensors exist in this build (no ESP32,
Wi-Fi, MQTT, rain sensor, DHT, RTC or microSD).

## 2. Power budget — read this before wiring

The SG90 draws ~0.7 A when it stalls against the arm. The Uno's 5 V pin is
fed from USB and cannot supply that comfortably; the classic symptom is the
LCD resetting the instant the barrier moves.

- Feed the servo from a **separate regulated 5 V ≥1 A supply**, with a common
  ground to the Uno.
- Fit a **470–1000 µF electrolytic** across the servo supply near the servo.
- Never power the servo from the 3.3 V pin or GPIO.
- Never connect an external 5 V supply to the Uno 5V pin while USB is plugged
  in (back-feeding).
- Every LED (3 status + 2 streetlights) has its own **220 Ω** series resistor.

## 3. Panel layout (front face, X across, Z up)

The panel is **raised 20 mm**: shelf at Z 75–81, board bottom Z 81.1, pivot
Y = 176 / Z = 81, 6° backward tilt, top Z ≈ 270.5, sign 278–374.

| Part | Centre X | Local Z | World Z range | Mounting |
|---|---:|---:|---|---|
| Arduino Uno R3 | −228 | 114 | 169.5–222.6 | 4 × M3, standoffs panel → PCB |
| LCD1602 + I²C | −58 | 114 | 177.8–213.6 | 4 × M3 standoffs |
| LED board | 95 | 114 | 168.5–222.2 | 4 × M3 standoffs |
| Buzzer | 222 | 116 | 182.1–213.1 | 2 pins + adhesive |
| Label row | — | 16 | ≈ 90–106 | printed plates |
| Wire bus | — | 40 | ≈ 101–111 | routed on panel |
| Riser plinth | — | — | 55–75 | y 166–198 |
| Splash shield | — | — | 68–106 | clear acrylic at y 164.2–165.4 |

Printed labels on the model: **ARDUINO UNO, LCD DISPLAY 16x2, STATUS LEDS,
BUZZER, GREEN - NORMAL, YELLOW - CAUTION, RED - DANGER / FAULT,
ULTRASONIC SENSOR, WATER LEVEL SENSOR, LDR (Light Sensor), AUTOMATIC
STREETLIGHTS, ROAD SAFETY BARRIER**, plus the sign **THE HYDROALERT —
Smart Flood Monitoring & Road Safety System**.

## 4. Off-panel positions

| Item | X | Y | Z | Notes |
|---|---:|---:|---:|---|
| Servo shaft | −95 | 53 | 92 | one servo, arm sweeps 0° → 90° |
| HC-SR04 acoustic face | −31 / −5 | 70 | **86.4** | faces straight down |
| Water probe PCB | 25 | −110 | 76–107 | prongs 24–76 |
| Streetlight L | −215 | −70 | 55–225 | lamp panel 228–230 |
| Streetlight R | 215 | −70 | 55–225 | |
| LDR | −215 | −75 | 148 | faces −Y, away from its lamp |

## 5. Cable routing rules

1. Nothing crosses the road on the surface.
2. Servo, ultrasonic and LDR leads run along the rear/left bank and rise onto
   the raised shelf in front of/behind the riser; keep connectors above Z 75
   and behind the splash shield.
3. The water-probe lead enters a 10 mm groove in the foam under the road and
   emerges at the grommet (x 74–92, y −120…−108).
4. Panel drops meet the 4-wire bus at local Z 40; the bus turns down at the
   right edge to the shelf.
5. Leave service loops at the shelf, servo and both sensor feet.
6. Route all electronics wiring above the waterline; the acrylic splash shield
   at the panel front blocks splashes from the channel.

## 6. Clearance zones (measured, corrected)

| Zone | Requirement |
|---|---|
| HC-SR04 cone below acoustic face Z 86.4 | keep clear of rails, labels, rocks, splash |
| Arm sweep radius 95 around (−95, 53) at Z 89–95 | clear of road railings/trees/signage; 26.8 mm above road |
| 20 mm around probe prongs at (25, −110) | free water, no rock |
| Panel bottom Z 81.1 vs DANGER crest ≈ 49.6 / rim 55.0 | **31.5 / 26.1 mm** vertical plus splash shield |
| Probe PCB Z 76 vs DANGER crest ≈ 49.6 / rim 55.0 | **26.4 / 21.0 mm**; only prongs immersed |
| LDR face | out of streetlight cone, or dusk detection oscillates |

## 7. State table (firmware behaviour)

| State | Water % | Green | Yellow | Red | Buzzer | Barrier | LCD line 2 |
|---|---|---|---|---|---|---|---|
| NORMAL | < 50 | ON | OFF | OFF | off | open after recovery | `NORMAL \| OPEN` |
| CAUTION | 50–74 | OFF | ON | OFF | 1000 Hz beep / 2 s | stays open | `CAUTION \| OPEN` |
| DANGER | ≥ 75 | OFF | OFF | ON | continuous 2000 Hz | **CLOSED** | `DANGER \| CLOSED` |
| FAULT | ultrasonic < 0 | OFF | OFF | ON | 1500 Hz beep / 1 s | **CLOSED** | `FAULT \| CLOSED` |

The barrier starts CLOSED at boot and reopens only after **5 continuous
seconds** at ≤ 65 % (`REOPEN_LEVEL`, `RECOVERY_MS`). The four status renders
follow this table. Model water levels 32.0 / 41.8 / 48.9 mm correspond to
32 % / 61 % / 82 % under the firmware calibration
(`EMPTY_GAP_MM 65.2`, `FULL_GAP_MM 31.4`).
