# Wiring — THE HYDROALERT 1.0

All connections are low voltage (5 V). Disconnect power before changing any
wire.

## 1. Pin map

| Component | Module pin | Arduino Uno pin | Wire note |
|---|---|---|---|
| HC-SR04 ultrasonic | VCC | 5V | |
| | TRIG | D2 | |
| | ECHO | D3 | |
| | GND | GND | |
| Water-level sensor | VCC | 5V | |
| | AO | A0 | analog output |
| | GND | GND | |
| LDR module | VCC | 5V | |
| | AO | A1 | analog output |
| | GND | GND | |
| LCD1602 + I²C backpack | VCC | 5V | |
| | GND | GND | |
| | SDA | A4 | |
| | SCL | A5 | |
| | — | — | address **0x27** |
| Green LED | anode | D5 | through 220 Ω |
| | cathode | GND | |
| Yellow LED | anode | D6 | through 220 Ω |
| | cathode | GND | |
| Red LED | anode | D7 | through 220 Ω |
| | cathode | GND | |
| Streetlight LED 1 | anode | D8 | through 220 Ω |
| | cathode | GND | |
| Streetlight LED 2 | anode | D9 | through 220 Ω |
| | cathode | GND | |
| Servo | signal (PWM) | D10 | |
| | V+ | external 5 V | see power note |
| | GND | common GND | |
| Buzzer (passive piezo) | + | D11 | |
| | − | GND | |

Keep the LCD address at `0x27` in the sketch. Some backpacks use `0x3F`; run a
simple I²C scanner if the display stays blank, then change the address in
`sketch.ino`.

## 2. Wiring order

1. **Power rails.** Connect the breadboard red rail to the Uno **5V** pin and
   the blue/black rail to **GND**.
2. **LCD.** VCC and GND to the rails, SDA to **A4**, SCL to **A5**.
3. **Status LEDs.** Anode → 220 Ω → D5 / D6 / D7. Cathode → GND rail.
4. **Streetlights.** Anode → 220 Ω → D8 / D9. Cathode → GND rail.
5. **Water probe.** VCC and GND to the rails, AO to **A0**.
6. **LDR module.** VCC and GND to the rails, AO to **A1**.
7. **HC-SR04.** VCC and GND to the rails, TRIG to **D2**, ECHO to **D3**.
8. **Buzzer.** + to **D11**, − to GND.
9. **Servo.** Signal to **D10**, GND to the common ground, V+ to the separate
   regulated 5 V supply (see below).

Use a passive piezo buzzer. An active buzzer can only make one tone, so the
CAUTION / DANGER / FAULT patterns will not sound different.

## 3. Power requirements

- The Uno can be powered from USB while you test.
- A micro servo can draw **0.5–1.5 A** when it starts or stalls. The Uno's
  5 V rail and USB port are not intended to supply that reliably.
- **Recommended:** power the servo from a separate regulated **5–6 V, ≥1 A**
  supply. Join its **GND** to the Uno **GND** (common ground), and add a
  **470–1000 µF** capacitor across the servo supply.
- Never connect an external 5 V supply to the Uno's 5V pin while USB is also
  connected; that back-feeds the regulator. Power the Uno from USB and the
  servo from its own supply, sharing only ground.
- Every LED needs its own 220 Ω series resistor. Do not connect an LED
  directly across 5 V and GND.

## 4. Physical safety

- Keep water in a shallow tray, well away from mains sockets, chargers and the
  laptop.
- Use only the low-voltage sensor probe in the water. Do not immerse the
  module board or the Uno.
- Disconnect power before moving wires or the water tray.
- Check polarity twice before powering up.
- The servo arm can pinch; keep fingers clear while it moves.
- This is a demonstration model, not a certified road-safety device.

## 5. LDR behaviour

The sketch assumes the LDR module's analog output **rises in darkness**:
`DARK_ON = 700`, `LIGHT_OFF = 550`. Verify this with the Serial Monitor by
covering the sensor:

- If the reading rises when covered, the default constants are correct.
- If the reading falls when covered, either use the module's other output
  arrangement or invert the reading in `updateStreetlights()`:

  ```cpp
  int light = 1023 - analogRead(LDR_PIN);
  ```

  Then re-check the two thresholds.

The gap between 700 and 550 provides hysteresis, so the streetlights do not
flicker at dusk.

## 6. Calibration

Open the Serial Monitor at **9600 baud** and watch the `Probe:` value.

### Water probe

| Constant | Meaning | How to measure |
|---|---|---|
| `WATER_DRY` | ADC value with the probe dry | Read `Probe` in air |
| `WATER_FULL` | ADC value at the maximum water level | Submerge to the chosen full mark |

The two values must differ. The sketch has a `static_assert` that stops the
build if they are equal, preventing a division by zero inside `map()`.

### Ultrasonic

| Constant | Meaning | How to measure |
|---|---|---|
| `EMPTY_CM` | Distance from the sensor to the container bottom (dry) | Ruler |
| `FULL_CM` | Distance from the sensor at the full water level | Ruler |

`EMPTY_CM` must be greater than `FULL_CM`. The sketch also rejects readings
below 2 cm or above `EMPTY_CM + 3` as invalid, which produces **FAULT**.

### Warning levels

| Constant | Default | Effect |
|---|---:|---|
| `CAUTION_LEVEL` | 50 | Yellow warning starts |
| `DANGER_LEVEL` | 75 | Red warning and barrier close |
| `REOPEN_LEVEL` | 65 | Barrier may recover after five safe seconds |

Keep `REOPEN_LEVEL` below `DANGER_LEVEL` so the barrier does not chatter at the
danger boundary.

### Streetlights

Read the LDR value with the Serial Monitor (add a temporary print if needed).
Set `DARK_ON` just above the brightest "dark" reading you want to trigger on,
and `LIGHT_OFF` below it. The defaults 700 / 550 work with the Wokwi photoresistor
module.

## 7. Troubleshooting

| Symptom | Check |
|---|---|
| LCD blank | 5 V and GND, SDA/SCL not swapped, I²C address 0x27 or 0x3F |
| No ultrasonic reading | TRIG on D2, ECHO on D3, 5 V supply, sensor not facing a soft surface |
| Water reading stuck at 0 or 100 | `WATER_DRY` / `WATER_FULL` calibration |
| Servo jitters or the Uno resets | Separate 5 V servo supply, common ground, bulk capacitor |
| Streetlights work backwards | Invert the LDR reading (section 5) |
| Buzzer only clicks | Use a passive piezo buzzer; `tone()` needs one |
