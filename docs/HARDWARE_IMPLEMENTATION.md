# HARDWARE IMPLEMENTATION — Koshi FloodGuard 2.1

## 1. Bill of materials

| Item | Qty | Reuse from existing kit? | Notes / substitute |
|---|---:|---|---|
| ESP32 DevKit C V4 (ESP32-WROOM-32) | 1 | **No — purchase** | The Arduino Uno cannot provide Wi-Fi, dual-core headroom or 3.3 V logic |
| LCD1602 + I²C backpack (PCF8574, 0x27) | 1 | Yes, if the Uno kit has a 16×2 LCD | 16×2, 3.3 V |
| DS1307 RTC module | 1 | Maybe | 5 V; add a bidirectional I²C level shifter, or use a 3.3 V DS3231 |
| HC-SR04 ultrasonic | 1 | **Yes** | Or JSN-SR04T waterproof for a channel |
| Water-level sensor | 1 | **Yes** | Analog water-level board; calibrate dry/wet raw values |
| Rain sensor (FC-37/YL-83) | 1 | **Yes** | Analog AO; calibrate and account for inversion |
| Photoresistor module (GL5528) | 1 | **Yes** | 3.3 V; AO to GPIO32 |
| DHT11 | 1 | **Yes** | Physical mode; 10 kΩ pull-up to 3.3 V |
| microSD SPI breakout + card | 1 | Maybe | 3.3 V; 10 kΩ pull-up on CS |
| SG90/MG90S micro servo | 1 | **Yes** | With a barrier arm; external 5 V supply |
| 5 V piezo buzzer | 1 | **Yes** | Or active buzzer + transistor |
| Green/yellow/red LEDs | 3 | **Yes** | 5 mm |
| 220 Ω resistors | 3 | **Yes** | LED current limiting |
| 1 kΩ + 2 kΩ resistors | 1 each | **Yes** | HC-SR04 ECHO divider |
| 10 kΩ resistor | 2 | **Yes** | microSD CS pull-up; DHT11 data pull-up |
| Momentary pushbutton | 1 | **Yes** | ACK/reset |
| 4×4 keypad | 1 | **Yes, but unused** | Not required by 2.1 firmware; could be a future local keypad |
| Breadboard + jumpers | as needed | **Yes** | Or soldered perfboard |
| Regulated 5 V 1 A supply | 1 | Maybe | Servo; common ground |
| Enclosure, cable glands, fuse | as needed | No | Dry box for the electronics |

**Must purchase for this project:** ESP32 DevKit C V4. Everything else can be
sourced from the existing Arduino kit or is already available, subject to the
sensor types above.

## 2. Physical build configuration

1. Set the build mode in the firmware configuration section:
   `#define KOSHI_BUILD_MODE KOSHI_MODE_PHYSICAL`.
2. Copy `firmware/koshi_floodguard/secrets.h.example` to
   `firmware/koshi_floodguard/secrets.h`, fill in Wi-Fi, MQTT TLS
   host/port/user/password/CA and `KOSHI_HTTP_CONTROL_TOKEN`.
3. Keep `secrets.h` out of git and out of screenshots.
4. If the secure MQTT values are incomplete, the firmware deliberately stays
   local-only (no MQTT, no remote ACK). Local flood safety still runs.
5. The physical DHT is a **DHT11 on GPIO4** with a 10 kΩ pull-up to 3.3 V.
6. The physical water/rain inputs need their raw calibration values set; see
   `SENSOR_CALIBRATION.md`.

## 3. Simulation vs physical differences

| Topic | Wokwi 2.1 | Physical 2.1 |
|---|---|---|
| DHT | DHT22 on GPIO15 (GPIO4 fails in Wokwi) | DHT11 on GPIO4 + 10 kΩ pull-up |
| HC-SR04 ECHO | 1 kΩ/2 kΩ divider included | Divider required; never connect 5 V directly |
| DS1307 I²C | Direct to 21/22 | Level shifter required for the 5 V module; or DS3231 |
| Servo power | Board 5 V in simulation | Separate 5 V supply + bulk capacitor + common ground |
| SD card | In-memory simulated card | Real FAT32 card; CS pull-up; short SPI wires |
| Water/rain/light | Potentiometers/LDR controls | Real sensor, rain module, LDR; calibrate raw values |
| HTTP dashboard | Private Gateway not enabled | Local network; control token required |
| Wi-Fi | `Wokwi-GUEST` | Your router; credentials in `secrets.h` |
| MQTT | Public demo broker, plain TCP | TLS + CA + credentials; private namespace |
| Remote ACK | Open in the documented demo | Token-protected, mute-only; local reset only |

## 4. Build and enclosure notes

- Mount the electronics in a dry box above the expected flood line; run sensor
  cables through cable glands with a drip loop.
- Keep the HC-SR04 above the maximum water level and aimed at the surface;
  account for foam/turbulence with the three-sample median.
- Use a float switch or a second ultrasonic as a plausibility check in a real
  deployment. The firmware already uses the higher valid sensor and flags
  disagreement.
- The servo/barrier must fail safe: on power loss, the barrier should close by
  gravity/spring. Use a counterweight or a spring-return arm; do not rely on
  the servo holding position indefinitely.
- Drive any pump/barrier motor through a relay or MOSFET with a flyback diode;
  add a fuse and reverse-polarity protection.
- Add surge/ESD protection on long sensor cables; keep the I²C/SPI buses short.
- Label every cable; provide a common ground bus and a 3.3 V/5 V colour
  convention.
- The physical water/rain modules may output up to their supply voltage. Power
  them from 3.3 V where possible; otherwise use a divider so no GPIO sees more
  than 3.3 V.

## 5. Security configuration checklist

- [ ] `secrets.h` created and git-ignored.
- [ ] MQTT over TLS with a valid CA certificate; certificate verification on.
- [ ] Broker username/password set; no anonymous physical access.
- [ ] Unique `KOSHI_TOPIC_NAMESPACE` per installation.
- [ ] `KOSHI_HTTP_CONTROL_TOKEN` set to a long random value.
- [ ] Public demo namespace and public broker not used for real control.
- [ ] Remote ACK remains mute-only; local button is the critical-reset authority.
- [ ] Firmware serial console is local-only and not exposed over the network.

## 6. Physical validation checklist

1. Power rails and common ground checked with a multimeter before inserting the
   ESP32.
2. I²C bus scan finds the LCD (0x27) and RTC (0x68).
3. HC-SR04 divider node measures ≤3.3 V.
4. Serial boot shows `[RTC]`, `[SD]`, `[WIFI]`, `[MQTT]` (when configured) and
   `[RTOS] network task started`.
5. `metrics` shows an average safety-loop time well below one second and a
   bounded maximum.
6. Each warning state can be reached with the water input; barrier direction
   and LEDs are correct.
7. Local ACK mutes the alarm; after a critical event it clears the latch only
   when safe.
8. Remote ACK over MQTT/HTTP mutes but never clears the latch or opens the
   barrier.
9. Remove Wi-Fi: local warnings, LCD, servo and SD logging continue.
10. Remove the SD card: `SD FAULT/ERROR` is reported; safety continues.
11. Disconnect each water sensor in turn: degraded mode is visible, then
    SENSOR_FAILURE when both are invalid.
12. Reboot at 20 %, 80 % and 95 %: the barrier starts CLOSED and only opens
    after the safe-recovery gate.

## 7. Competition setup

1. Power the ESP32 and the external 5 V servo supply; keep the common ground.
2. Open the Wokwi project (or the physical prototype) and the local dashboard.
3. Start at NORMAL; walk through the 32 scenarios in `TESTING.md`.
4. Show the live MQTT dashboard and the clearly labelled DEMO mode; never
   present demo values as live.
5. Emphasise the 2.1 safety logic: fail-safe startup, continuous barrier
   interlocks, non-blocking ultrasonic, network isolation, sensor health,
   mute-only remote ACK and local-only critical reset.

## 8. Cost/availability

The ESP32 and modules are widely available in Nepal (Kathmandu electronics
shops/online). The ESP32 is the only item the existing Arduino Uno kit cannot
substitute. Reuse the Uno kit's LEDs, resistors, breadboard, buzzer, LCD,
servo, ultrasonic, water sensor, rain sensor, LDR and jumpers where possible.
The DHT11 is reusable; the DHT22 is only needed for the Wokwi simulation.

**This is a demonstration prototype, not a certified flood-warning or
road-safety system.** Do not deploy it as the sole means of closing a real
road.
