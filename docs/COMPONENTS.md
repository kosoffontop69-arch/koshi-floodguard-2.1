# Components — THE HYDROALERT 1.0

## 1. Final bill of materials

| # | Component | Qty | Purpose | Notes |
|---:|---|---:|---|---|
| 1 | Arduino Uno (or compatible Uno R3) | 1 | Main controller | USB cable for programming |
| 2 | Water-level sensor | 1 | Analog water measurement | Resistive strip or capacitive module with analog output |
| 3 | HC-SR04 ultrasonic sensor | 1 | Independent water-level measurement | 5 V, 2–400 cm |
| 4 | LCD1602 with I²C backpack | 1 | Status and water-level display | Address 0x27 (some 0x3F) |
| 5 | Micro servo (SG90 / MG90S) | 1 | Road barrier | Signal on D10 |
| 6 | Green LED | 1 | NORMAL indication | 5 mm |
| 7 | Yellow LED | 1 | CAUTION indication | 5 mm |
| 8 | Red LED | 1 | DANGER / FAULT indication | 5 mm |
| 9 | LDR sensor module | 1 | Automatic streetlights | Analog output |
| 10 | White LEDs | 2 | Streetlights | 5 mm |
| 11 | Piezo buzzer (passive) | 1 | Audible warning | `tone()` needs a passive buzzer |
| 12 | 220 Ω resistor | 5+ | LED current limiting | One per LED |
| 13 | Breadboard | 1 | Prototype assembly | Half-size is enough |
| 14 | Jumper wires | as needed | Connections | Male–male and male–female |

Optional but recommended:

| Item | Purpose |
|---|---|
| Separate regulated 5 V, ≥1 A supply | Stable servo power |
| 470–1000 µF electrolytic capacitor | Absorbs servo current spikes |
| Small cardboard / foam board | Road, barrier arm and streetlight scenery |

## 2. Reuse from a standard Arduino kit

These parts usually come in a starter kit and can be reused directly:

- Arduino Uno and USB cable
- Breadboard and jumper wires
- Green, yellow and red LEDs
- 220 Ω resistors
- LDR module
- Piezo buzzer
- Micro servo
- LCD1602 with I²C backpack
- HC-SR04 ultrasonic sensor

If your kit's water sensor is a bare two-probe resistive strip, it still works:
connect it as a voltage divider and feed the midpoint to A0. Calibrate
`WATER_DRY` and `WATER_FULL` with the Serial Monitor.

## 3. What you do not need

This version deliberately does **not** use:

- ESP32, ESP8266 or any second microcontroller
- Wi-Fi, Bluetooth or a network gateway
- MQTT broker, cloud database or web API
- DHT11 / DHT22 temperature and humidity sensor
- Rain sensor
- DS1307 / DS3231 RTC
- MicroSD card or data-logging shield
- GPS or GSM module
- RFID reader

Do not buy those parts for this project. The Arduino Uno alone runs the
complete system.

## 4. Only necessary purchases

If you already own a standard Arduino Uno kit, the only likely purchase is the
**water-level sensor** and possibly a **separate 5 V servo supply**. Everything
else is commonly included in a kit.

## 5. Cost-saving substitutions

| Original | Substitute | Effect |
|---|---|---|
| Water-level module | Two metal probes + 10 kΩ resistor divider | Works, but needs calibration and drifts over time |
| SG90 servo | Any 5 V hobby servo | Same signal, check current draw |
| LCD1602 I²C | LCD1602 parallel | Requires 6 data wires; change the library and wiring |
| White streetlight LEDs | Any two LEDs | Colour is cosmetic |
| Separate 5 V supply | 4×AA battery pack (6 V) with common ground | Portable, but voltage falls over time |

Do not substitute the HC-SR04 with a 3.3 V-only module on the Uno without
checking that its ECHO output is safe for 5 V logic.
