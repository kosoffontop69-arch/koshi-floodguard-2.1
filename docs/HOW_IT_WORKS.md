# How It Works — THE HYDROALERT 1.0

## 1. Two independent water measurements

### Water-level probe (A0)

The probe produces an analog voltage that rises with water depth. The sketch
averages four ADC samples, scales the result from the calibrated dry/full
range to **0–100 %** as a float, and constrains it to that range:

```cpp
float readWaterProbe() {
  long total = 0;
  for (byte i = 0; i < 4; i++) total += analogRead(WATER_PIN);
  float raw = total / 4.0f;
  float percent = (raw - WATER_DRY) * 100.0f / (WATER_FULL - WATER_DRY);
  return constrain(percent, 0.0f, 100.0f);
}
```

### HC-SR04 ultrasonic sensor (D2 / D3)

The sensor measures the **air gap** between the sensor and the water surface.
The sketch sends a 10 µs trigger pulse, times the echo, converts the echo to a
**millimetre-precision gap** (`gap_mm = duration_us × 0.1715`, speed of sound
343 m/s round trip), and maps the gap to a level percentage using the measured
calibration endpoints:

```cpp
constexpr float EMPTY_GAP_MM = 65.2f;  // acoustic face -> dry bed  =   0 %
constexpr float FULL_GAP_MM  = 31.4f;  // acoustic face -> basin rim = 100 %
float percent = (EMPTY_GAP_MM - gapMm) * 100.0f
                / (EMPTY_GAP_MM - FULL_GAP_MM);
```

A reading is rejected (`-1.0f`) when:

- no echo returns within 25 ms;
- the gap is below `MIN_GAP_MM` = 20 mm (sensor too close to an obstacle);
- the gap is above `EMPTY_GAP_MM + 30` = 95.2 mm (container empty or sensor
  misaimed).

An invalid ultrasonic reading is **never** treated as 0 %. It triggers
**FAULT**, closes the barrier and sounds the fault alarm.

### Combined level

```cpp
waterLevel = max(probe, ultrasonic);
waterPercent = (int)(waterLevel + 0.5f);  // rounded for LCD and thresholds
```

The higher of the two valid readings is used, so a real high level from either
sensor is not averaged away. The sensors remain separate values in the Serial
output:

```
Probe: 62.0% | Ultrasonic: 64.0% | Level: 64% | Gate: OPEN
```

## 2. Warning classification

| Condition | State | LEDs | Buzzer | Barrier |
|---|---|---|---|---|
| Ultrasonic invalid | FAULT | Red | 1500 Hz, 250 ms every 1 s | CLOSED |
| Level ≥ 75 % | DANGER | Red | continuous 2000 Hz | CLOSED |
| 50 % ≤ level < 75 % | CAUTION | Yellow | 1000 Hz, 150 ms every 2 s | unchanged |
| Level < 50 % | NORMAL | Green | off | opens after recovery |

The status LEDs are always mutually exclusive: exactly one of green, yellow or
red is lit. FAULT and DANGER both use red.

## 3. Automatic road barrier

The servo starts at `CLOSED_ANGLE` (90°) on every boot. The barrier is stored as
a state (`gateClosed`), not just a servo command, so the code never reopens the
road merely because a `write()` was issued.

```cpp
if (risk == FAULT || risk == DANGER) {
  setBarrier(true);       // close immediately
  recovering = false;
}
```

`setBarrier()` only moves the servo when the requested position differs from
the current one, which prevents unnecessary jitter.

## 4. Five-second recovery

After a DANGER or FAULT has closed the barrier, reopening requires the level to
stay at or below `REOPEN_LEVEL` (65 %) for **five continuous seconds**:

```cpp
if (waterPercent <= REOPEN_LEVEL) {
  if (!recovering) {
    recovering = true;
    safeSince = now;
  } else if (now - safeSince >= RECOVERY_MS) {
    setBarrier(false);
    recovering = false;
  }
} else recovering = false;
```

Any sample above the reopen level resets the timer. If the level rises into
DANGER or the sensor faults, recovery is cancelled immediately.

## 5. Automatic streetlights

The LDR is read every 250 ms. Two thresholds provide hysteresis:

- reading **≥ 700** → streetlights ON (dark);
- reading **≤ 550** → streetlights OFF (daylight);
- between 550 and 700 → keep the previous state, so dusk does not flicker.

Both streetlight LEDs switch together from D8 and D9.

## 6. Buzzer patterns

The buzzer is updated on every loop pass, independent of the 250 ms sensor
sample. Three patterns identify the state without looking at the LCD:

| State | Pattern |
|---|---|
| CAUTION | 1000 Hz for 150 ms every 2 s |
| DANGER | continuous 2000 Hz |
| FAULT | 1500 Hz for 250 ms every 1 s |
| NORMAL | silent |

The code only calls `tone()` / `noTone()` when the frequency changes, so the
buzzer does not restart continuously.

## 7. LCD layout

The 16×2 display is fully rewritten every sample, padded to exactly 16 columns
so old characters never remain on screen.

| State | Line 1 | Line 2 |
|---|---|---|
| NORMAL (model water 32 mm) | `Water:  32%` | `NORMAL \| OPEN` |
| CAUTION (model water 41.8 mm) | `Water:  61%` | `CAUTION \| OPEN` |
| DANGER (model water 48.9 mm) | `Water:  82%` | `DANGER \| CLOSED` |
| FAULT | `Ultrasonic fault` | `FAULT \| CLOSED` |

At startup, before the first sample, the display shows:

```
HYDROALERT
Starting...
```

## 8. Timing and memory

| Item | Value |
|---|---|
| Sensor sample interval | 250 ms |
| Barrier recovery time | 5000 ms |
| Serial baud rate | 9600 |
| Control model | single `loop()`, no RTOS, no network |
| String model | fixed `char` buffers and `F()` flash strings |

The sketch avoids `String`, JSON, network stacks and dynamic allocation, so it
fits comfortably on an Arduino Uno's 2 KB SRAM and 32 KB flash.

## 9. Fail-safe behaviour

- The barrier starts **CLOSED** after every reset or power loss.
- A missing or invalid ultrasonic echo closes the barrier and sounds the fault
  alarm.
- The system never reports NORMAL while the ultrasonic sensor is invalid.
- The water probe alone can still raise CAUTION or DANGER; it cannot mask an
  ultrasonic fault.
