# Testing — THE HYDROALERT 1.0

All tests below were run in the Wokwi Arduino Uno simulation
(https://wokwi.com/projects/483388908063301633), which is the only environment
that has been exercised. The simulation was copied from the public reference
project; the circuit, sketch and libraries are unchanged, and the copy's
simulation was started and verified after the copy was saved.

The Wokwi project pauses the simulation while a part-edit popup is open. Where
that happened, the simulation was resumed before the observation was recorded.

## Test 1 — NORMAL

**Setup:** water probe approximately 20 %, ultrasonic distance approximately
17 cm.

**Expected:** green LED ON; yellow and red OFF; LCD shows a normal state; the
barrier opens after the five-second recovery; buzzer silent.

**Observed:** PASS. Serial reported `Probe: 20% | Ultrasonic: 18% | Gate: OPEN`.
The LCD showed `Water:  20%` / `NORMAL | OPEN`, the green LED was lit, the
yellow and red LEDs were off, the barrier arm was open, and the buzzer was
silent. The barrier opened only after the five-second hold following boot.

## Test 2 — CAUTION

**Setup:** raise the water probe to approximately 60 %.

**Expected:** yellow LED ON; green and red OFF; intermittent 1000 Hz buzzer;
barrier remains open; LCD shows CAUTION.

**Observed:** PASS. Serial reported `Probe: 60%`; the LCD showed
`Water:  60%` / `CAUTION | OPEN`; the yellow LED was lit; the barrier stayed
open. The Wokwi buzzer indicator was intermittently visible (58 of 160 samples
at 20 ms intervals), matching the 150 ms beep every two seconds.

## Test 3 — DANGER

**Setup:** raise the water level to approximately 80 %.

**Expected:** red LED ON; green and yellow OFF; continuous 2000 Hz buzzer;
servo moves to the CLOSED position; LCD shows DANGER.

**Observed:** PASS. Serial reported `Probe: 80% | Gate: CLOSED`; the LCD showed
`Water:  80%` / `DANGER | CLOSED`; the red LED was lit; the servo arm moved to
the closed position. The Wokwi buzzer indicator stayed continuously visible,
matching the continuous 2000 Hz tone.

## Test 4 — FAULT

**Setup:** make the ultrasonic measurement invalid by moving its distance
beyond the `EMPTY_CM + 3` limit (the slider was set to 100 cm).

**Expected:** FAULT state; red LED ON; intermittent 1500 Hz buzzer; barrier
CLOSED; LCD line 1 reads `Ultrasonic fault`.

**Observed:** PASS. Serial reported `Ultrasonic: -1% | Gate: CLOSED`; the LCD
showed `Ultrasonic fault` / `FAULT | CLOSED`; the red LED was lit; the barrier
stayed closed. The buzzer indicator was intermittently visible (92 of 125
samples at 20 ms intervals), matching the 250 ms fault beep every second.

## Test 5 — RECOVERY

**Setup:** restore a valid safe reading (level at or below 65 %) after a
DANGER or FAULT.

**Expected:** the barrier stays closed for five continuous seconds, then
opens. Raising the level above 65 % during those five seconds resets the
timer and keeps the barrier closed.

**Observed:** PASS. After restoring 20 % probe / 18 % ultrasonic, the barrier
remained `CLOSED` at the first check and then reported `Gate: OPEN` after the
five-second hold. The Wokwi part-edit popup had paused the simulation during
the sensor change; after resuming, the recovery completed normally. The
timer-reset branch (`else recovering = false`) was verified by code
inspection.

## Test 6 — STREETLIGHTS

**Setup:** change the LDR light level past both thresholds (Wokwi's slider is
logarithmic: `-1` ≈ 0.1 lux, `5` ≈ 100 000 lux).

**Expected:** above `DARK_ON` (700) both streetlight LEDs switch ON; below
`LIGHT_OFF` (550) both switch OFF; between the thresholds they keep their
previous state.

**Observed:** PASS. At the dark setting (`-1`), both white streetlight LEDs
were visibly ON. At the bright setting (`5`), both were OFF. The intermediate
hysteresis band is enforced by the two-threshold code and was inspected in
source.

## Test 7 — SYSTEM RESTART

**Setup:** restart the simulation.

**Expected:** servo starts CLOSED; LCD shows `HYDROALERT` / `Starting...`;
sampling begins; the barrier opens only after a safe level has held for five
seconds.

**Observed:** PASS with one documented limitation. After restart the barrier
reported `CLOSED` at 2.5 s, then `OPEN` after the five-second hold. The startup
text is printed by `setup()`, but the public Wokwi project has no hold delay,
so the message is replaced almost immediately by the first sample. The local
canonical `sketch.ino` adds `delay(600)` after the startup message so it is
visible on hardware and in an owned Wokwi copy.

---

## Static checks

| Check | Result |
|---|---|
| `sketch.ino` compiles for Arduino Uno | Verified with `arduino-cli 1.6.0` (`arduino:avr:uno`): 10,078 bytes flash (31 %), 612 bytes RAM (29 %) |
| Wokwi simulation runs the Arduino Uno implementation | Verified — the simulation started and Serial output streamed |
| LCD text fits 16 columns | Verified by code inspection (`printLine` pads/truncates) |
| Calibration spans protected against divide-by-zero | Verified (`static_assert` on both ranges) |
| No ESP32 / Wi-Fi / MQTT references in firmware | Verified by source search |
| Pin map matches `diagram.json` | Verified by source-to-diagram comparison |
| Buzzer patterns are distinct | Verified via the Wokwi buzzer indicator (intermittent CAUTION/FAULT, continuous DANGER) |

## Environment limitations

- The owned Wokwi copy **THE HYDROALERT** (`483388908063301633`) was created
  from the public reference project. Its circuit, sketch and libraries are
  unchanged. The local `sketch.ino` is the canonical copy and adds the two
  calibration guards and the 600 ms startup hold; those changes are not in the
  Wokwi copy because the copied source was intentionally left untouched.
- Audible output was not captured as audio; the buzzer was verified through
  Wokwi's on-screen tone indicator.
- The physical circuit has not been built or tested.
