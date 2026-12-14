# PHYSICAL WIRING GUIDE — Koshi FloodGuard 2.1

This guide is for the real ESP32 build. The Wokwi circuit uses the same logical connections, with the documented simulation substitutions. **Do not power the physical build from an Arduino Uno** — the Uno has no Wi-Fi and its 5 V logic would need level shifting everywhere. Use an **ESP32 DevKit C V4** (or equivalent ESP32-WROOM-32 board).

## 1. Build-mode pin map

The firmware selects pins by build mode. The Wokwi build is verified; the
physical build is prepared and compile-checked but has not been tested on real
hardware.

| Function | Wokwi mode | Physical mode | Notes |
|---|---|---|---|
| LCD1602 SDA / SCL | 21 / 22 | 21 / 22 | I²C 0x27 backpack; 3.3 V |
| DS1307 SDA / SCL | 21 / 22 | 21 / 22 | I²C 0x68; **5 V module needs a bidirectional level shifter** |
| HC-SR04 TRIG | 26 | 26 | 3.3 V trigger works with the module |
| HC-SR04 ECHO | 27 | 27 | **5 V output → 1 kΩ/2 kΩ divider → GPIO27** |
| Water input SIG | 34 (pot) | 34 (analog water sensor) | ADC1, input-only; keep the module output ≤ 3.3 V |
| Rain input SIG | 35 (pot) | 35 (FC-37 AO) | ADC1, input-only; calibrate/invert in software |
| Photoresistor AO | 32 | 32 | ADC1; module VCC 3.3 V |
| DHT data | **15**, DHT22 | **4**, DHT11 | Physical DHT11 needs a **10 kΩ pull-up to 3.3 V** |
| Servo signal | 13 | 13 | Signal only; servo V+ from an external 5 V supply |
| Buzzer + | 14 | 14 | Piezo; other leg to GND |
| Green LED | 16 | 16 | 220 Ω to GND |
| Yellow LED | 17 | 17 | 220 Ω to GND |
| Red LED | 25 | 25 | 220 Ω to GND |
| Button | 33 | 33 | `INPUT_PULLUP`; other side to GND |
| microSD CS | 5 | 5 | 3.3 V module; 10 kΩ pull-up on CS recommended |
| microSD SCK | 18 | 18 | SPI |
| microSD MISO | 19 | 19 | SPI (module `DO`) |
| microSD MOSI | 23 | 23 | SPI (module `DI`) |

Power/ground:

- 3V3: LCD backpack, DHT11, photoresistor module, water/rain modules **if they
  accept 3.3 V**, microSD module.
- 5V: HC-SR04, DS1307 (through its VCC pin), servo **V+ from a separate 5 V
  supply**, not the ESP32 5 V pin.
- Common ground: ESP32 GND, external 5 V supply GND, all modules. Use a star
  ground at the supply.

**DHT pin note:** Wokwi's GPIO4 DHT22 timing fails even in Wokwi's official
example; the simulation uses GPIO15. Physical mode uses DHT11 on GPIO4, which
is a normal GPIO with the required 10 kΩ pull-up. Do not compile the physical
pin map into the Wokwi project.

## 2. Critical real-world details

### HC-SR04 ECHO divider

The HC-SR04 ECHO pin outputs 5 V. The ESP32 is not 5 V tolerant. Use:

```
ECHO ──[ 1 kΩ ]──●── GPIO27
                 │
              [ 2 kΩ ]
                 │
                GND
```

`Vout = 5 V × 2 kΩ / (1 kΩ + 2 kΩ) = 3.33 V`. The Wokwi diagram includes these
two resistors (`rEcho1` = 1 kΩ, `rEcho2` = 2 kΩ).

### DS1307 I²C level shifting

The DS1307 is a 5 V device, and its module pull-ups can hold SDA/SCL at 5 V.
Use a **bidirectional I²C level shifter** (e.g., BSS138 4-channel) between the
5 V RTC side and the 3.3 V ESP32/LCD side. A DS3231 module (3.3 V compatible)
is a simpler substitute. Never connect 5 V I²C pull-ups directly to GPIO21/22.

### Servo power

A micro servo can draw several hundred mA and cause brown-outs/resets if
powered from the ESP32. Use a separate regulated 5 V supply rated at least
1 A, common ground, and a 470–1000 µF electrolytic capacitor across the servo
supply. Add a series resistor/diode if the servo back-EMFs; follow the servo
datasheet.

### microSD

Use a 3.3 V microSD breakout. The ESP32's VSPI pins are 18/19/23 with CS 5.
GPIO5 is a boot-strapping pin; fit a 10 kΩ pull-up from CS to 3.3 V so the card
does not hold the pin low at boot. Keep the SPI wires short.

### DHT11 (physical)

Use a DHT11 module with its built-in 4.7–10 kΩ pull-up, or a bare DHT11 with a
**10 kΩ resistor from DATA to 3.3 V**. Power it from 3.3 V. The firmware uses
`DHTesp::DHT11` in physical mode; the read interval is 5 s (DHT11 minimum is
~1 s, so this is conservative).

### Water-level sensor (physical)

Most low-cost water-level boards output an analog voltage that rises with
water depth. **Power the module from 3.3 V if it supports it**, or use a
resistor divider so the AO voltage cannot exceed 3.3 V. Measure the raw ADC
in dry air and in the deepest water you will calibrate, then set:

```cpp
constexpr int WATER_RAW_DRY = ...;
constexpr int WATER_RAW_WET = ...;
constexpr bool WATER_INVERTED = false;
```

If your sensor decreases with depth, set `WATER_INVERTED = true` or swap the
raw values. Do not assume the Wokwi 0–4095 potentiometer scale.

### Rain module (FC-37 / YL-83)

The FC-37 analog output usually **falls** as the board gets wet (the electrode
resistance drops). The default physical calibration is
`RAIN_RAW_DRY = 4095`, `RAIN_RAW_WET = 1200`; measure your own module and
adjust. Power from 3.3 V if possible. The comparator `DO` output is not used.
Rain remains context only and never drives the warning state by itself.

### LDR module

Use a 3.3 V-compatible LDR module. The firmware maps the raw ADC to brightness
and classifies DAYTIME / LOW LIGHT / NIGHTTIME with
`LDR_DAY_MAX_RAW` and `LDR_LOW_MAX_RAW`. Measure your module in daylight and at
night and adjust those constants.

### Button and LEDs

The button uses the internal pull-up; connect the other side to GND. LEDs need
220 Ω series resistors (3.3 V GPIO → LED → 220 Ω → GND). Do not drive a motor,
pump or solenoid directly from a GPIO; use a relay module or a MOSFET with a
flyback diode.

## 3. Physical substitutes for the Wokwi parts

| Wokwi part | Physical substitute |
|---|---|
| `wokwi-potentiometer` (water) | analog water-level sensor or a float arm + potentiometer; calibrate in software |
| `wokwi-potentiometer` (rain) | FC-37/YL-83 rain module AO, or a tipping-bucket pulse input (not supported by this firmware) |
| `wokwi-photoresistor-sensor` | LDR module (e.g., GL5528 + comparator) or a bare LDR + 10 kΩ divider |
| `wokwi-dht22` | DHT11 (physical mode) or DHT22/AM2302 (change `DHT_MODEL` and the pull-up) |
| `wokwi-hc-sr04` | HC-SR04 (or JSN-SR04T waterproof for a channel) |
| `wokwi-ds1307` | DS1307 module + level shifter, or DS3231 |
| `wokwi-microsd-card` | microSD SPI breakout + card |
| `wokwi-servo` | SG90/MG90S micro servo + barrier arm; external 5 V |
| `wokwi-buzzer` | 5 V piezo buzzer (or active buzzer with a transistor) |
| `wokwi-pushbutton` | Momentary pushbutton to GND |

## 4. Build order

1. Power off. Wire the 3.3 V and 5 V rails and the common ground; check with a
   multimeter before inserting the ESP32.
2. Wire I²C: LCD and RTC (through the level shifter). Scan the bus if possible.
3. Wire the HC-SR04 with the divider. Double-check the divider node goes to
   GPIO27, not 5 V.
4. Wire the analog sensors to ADC1 pins only (32/34/35); verify no output can
   exceed 3.3 V.
5. Wire the LEDs with resistors, the button, the buzzer and the servo signal.
   Connect the servo V+ to the external supply.
6. Wire the microSD (3.3 V, CS pull-up).
7. Copy `firmware/koshi_floodguard/secrets.h.example` to
   `firmware/koshi_floodguard/secrets.h`, fill in Wi-Fi and MQTT TLS values,
   set `KOSHI_BUILD_MODE` to `KOSHI_MODE_PHYSICAL`, and flash the firmware.
8. Open Serial at 115200 and verify `[RTC]`, `[SD]`, `[WIFI]`, `[MQTT]`, then
   each sensor and the `metrics` command.
9. Calibrate the water/rain/LDR/ultrasonic inputs (see
   `SENSOR_CALIBRATION.md`); verify each warning state and the barrier
   direction. Test the local ACK with the physical button.
10. Enclose the electronics in a dry box, strain-relieve cables, and protect
    the sensors from direct water ingress. Use a fuse and reverse-polarity
    protection on the external supply.

## 5. Security wiring and deployment notes

- `secrets.h` holds Wi-Fi, MQTT TLS and HTTP control token values. It is
  git-ignored. Never paste real credentials into `diagram.json`, the Wokwi
  editor, screenshots or documentation.
- Physical mode requires MQTT over TLS with a CA certificate. If the secure
  configuration is incomplete, the firmware deliberately disables MQTT and
  remote ACK; local safety continues.
- The physical dashboard is served on the local network; `POST /api/ack`
  requires `X-Koshi-Token`. The ACK is mute-only.
- Use a private MQTT topic namespace per installation; the public demo topic
  is not a safety-control channel.
- Protect the enclosure from water ingress; use a float/sonic sensor rated for
  the channel, strain relief, and a common ground bus.

## 6. Safety and limitations

This is a demonstration prototype, not a certified flood warning or road-safety
system. Do not deploy it as the sole means of closing a real road. Use proper
enclosures, surge/ESD protection, and a licensed electrician for mains-powered
pumps or barriers. The ESP32 and all modules must share a common ground; never
connect 5 V logic directly to ESP32 GPIOs. The physical build has not been
tested on real hardware.
