# SENSOR CALIBRATION — Koshi FloodGuard 2.1

## 1. Three different numbers

Do not confuse these scales:

| Scale | Meaning | Where |
|---|---|---|
| **Wokwi UI value** | The slider on a Wokwi potentiometer (typically 0–1023) | Wokwi editor only |
| **ESP32 ADC raw** | 12-bit ADC reading, 0–4095, after the Wokwi part drives the pin | `waterRaw`, `rainRaw`, `lightRaw` in JSON |
| **User percentage** | 0–100 % after the configured mapping/filter | `waterLevel`, `rainfall`, `lightLevel` |

The Wokwi UI value is **not** the raw ADC and is **not** the percentage. The
dashboard shows the percentage and the raw value separately where relevant.

## 2. Wokwi water potentiometer

The water pot is wired across 3.3 V/GND; its wiper drives GPIO34. The firmware
averages 8 samples and applies an EMA (45 % new value) before classification.

Observed in Wokwi (diagram initial value 205):

| Wokwi pot value (0–1023) | Fused level | Expected state |
|---:|---:|---|
| 205 | 20–21 % | NORMAL |
| 410 | 39–40 % | CAUTION |
| 665 | 64–65 % | WARNING |
| 819 | 79–80 % | DANGER |
| 973 | 94–95 % | CRITICAL |

At 100 % the ADC reaches ~4095; the firmware clamps. If a physical sensor is
wired backwards, set `WATER_INVERTED = true` or swap the calibration values.

## 3. Physical water-level sensor

The physical build uses `KOSHI_MODE_PHYSICAL`, which maps the raw ADC with:

```cpp
constexpr int WATER_RAW_DRY = 0;     // measure YOUR sensor in air
constexpr int WATER_RAW_WET = 3000;  // measure at the deepest calibration point
constexpr bool WATER_INVERTED = false;
```

Procedure:

1. Power the module from **3.3 V** if supported; otherwise use a divider so AO
   never exceeds 3.3 V.
2. Read `waterRaw` on Serial/JSON with the probe **dry**. Record it as
   `WATER_RAW_DRY`.
3. Immerse to the **100 %** mark (or the maximum level you will use). Record
   `WATER_RAW_WET`.
4. If the raw value **decreases** with depth, set `WATER_INVERTED = true`.
5. Recheck at 25/50/75 %; the sensor may be non-linear. The firmware's linear
   map is a prototype approximation. For a competition demo, choose a sensor
   with a reasonably linear output or apply a multi-point table in a future
   version.
6. Do not assume the Wokwi 0–4095 scale.

## 4. Rain module (FC-37 / YL-83)

The Wokwi rain potentiometer maps 0–4095 directly to 0–100 %. A physical FC-37
module typically has a **falling** AO voltage as it gets wet. The physical
defaults are:

```cpp
constexpr int RAIN_RAW_DRY = 4095;
constexpr int RAIN_RAW_WET = 1200;
```

Measure your module in dry air and fully wet, put the dry value in
`RAIN_RAW_DRY` and the wet value in `RAIN_RAW_WET` (either order works; the
firmware handles a reversed range). `RAIN_RAW_DRY == RAIN_RAW_WET` is invalid.

Labels: DRY ≤20 %, LIGHT ≤40 %, MODERATE ≤70 %, HEAVY >70 %. Rain is **context
only** and never raises the flood state by itself.

## 5. Ultrasonic geometry

The channel model is configurable:

- `CHANNEL_EMPTY_CM = 100.0` (distance from sensor to empty water surface)
- `CHANNEL_FULL_CM = 10.0` (distance at 100 %)
- `ULTRA_MIN_VALID_CM = 1.0`, `ULTRA_MAX_VALID_CM = 450.0`
- `ULTRA_TIMEOUT_MS = 60`, `ULTRA_SAMPLE_GAP_MS = 60`

`waterPct = (EMPTY − distance) / (EMPTY − FULL) × 100`, clamped 0–100.
`distance = duration × 0.0343 / 2` (cm, round-trip speed of sound).

Verified: 83 cm → 19 %, 64 cm → 40 %, 42 cm → 64 %, 28 cm → 80 %, 15 cm → 94 %.
A missing echo is a fault (`null`), not 0 cm. The 2.1 reader takes up to three
asynchronous samples and requires at least two valid ones; the median is used.

## 6. Ambient light (photoresistor module)

The Wokwi module's AO **falls** as illumination rises. At the default 500 lux
the raw ADC was **1001**. The firmware reports brightness as `100 − raw%` and
classifies:

| Raw ADC | Label |
|---:|---|
| ≤ `LDR_DAY_MAX_RAW` (1200) | DAYTIME |
| 1201–`LDR_LOW_MAX_RAW` (2600) | LOW LIGHT |
| > 2600 | NIGHTTIME |

Light is contextual only. For a different LDR module, measure at
10/100/500/1000 lux and adjust the two constants.

## 7. DHT11 / DHT22

- **Wokwi mode:** DHT22 on GPIO15, 5 s interval, valid range −40…80 °C and
  0–100 % RH. Verified 24.0 °C / 45 %.
- **Physical mode:** DHT11 on GPIO4 with a 10 kΩ pull-up to 3.3 V. DHT11
  resolution is 1 °C / 1 % RH and its range is 0–50 °C / 20–90 % RH; treat
  readings outside that as invalid.
- Failed reads keep the last good values but mark `dhtValid=false`; the health
  API shows FAULT/STALE and the last-good age. Events are rate-limited to one
  per 60 s.

## 8. RTC

DS1307 at 0x68. Wokwi initializes it to "now". The firmware initializes from
build time if the RTC is not running or the year is <2024. If the RTC is
absent, timestamps become `T+<seconds>s` and the API marks `rtc:"FAULT"`.

## 9. Thresholds (configuration section)

```
WATER_CAUTION 35, WATER_WARNING 55, WATER_DANGER 75, WATER_CRITICAL 90
WATER_HYSTERESIS 5, WATER_RECOVERY_LEVEL 30, RECOVERY_STABLE_MS 20000
RAPID_RISE_PERCENT 8, RAPID_RISE_WINDOW_MS 30000, RAPID_RISE_HOLD_MS 30000
SENSOR_MISMATCH_PERCENT 20, SENSOR_MISMATCH_MS 10000, SENSOR_AGREE_MS 10000
HEAVY_RAIN_PERCENT 70
```

The rapid-rise acceptance window is derived:
`RAPID_RISE_WINDOW_MS ± 5000 ms`. Changing the configured window changes the
behaviour; there is no separate hardcoded 25–35 s constant.

## 10. Physical calibration procedure

1. Fill the channel to 0/25/50/75/100 % marks; record the water raw and
   ultrasonic distance at each point.
2. Set `WATER_RAW_DRY`/`WATER_RAW_WET` (and `WATER_INVERTED` if needed).
3. Adjust `CHANNEL_EMPTY_CM`/`CHANNEL_FULL_CM` to the measured geometry.
4. Verify the 1 kΩ/2 kΩ ECHO divider with a multimeter (≤3.3 V at GPIO27).
5. Measure the LDR raw at known light levels and set the two thresholds.
6. Wet and dry the rain module; set `RAIN_RAW_DRY`/`RAIN_RAW_WET`.
7. Confirm the DHT11 at room temperature against a reference thermometer;
   confirm the RTC time.
8. Run the 32 scenarios in `TESTING.md` where hardware permits.
