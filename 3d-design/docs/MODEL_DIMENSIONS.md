# THE HYDROALERT — Model Dimensions

All dimensions in **millimetres**. Source of truth: `THE_HYDROALERT.blend`.
Every parameter is also a custom property on the `HYDROALERT_CONFIG` empty inside the .blend.

## 1. Overall envelope (measured)

| Item | Value |
|---|---|
| Base footprint | 600 × 400 |
| Base slab thickness | 12 (plywood) |
| Deck / terrain top height | 55 above table |
| Overall height (incl. sign) | **354** |
| Overall bounding box | 600 × 400 × 354 |

Verified with a bounds pass over 498 objects: `min (-0.300, -0.200, 0.000) → max (0.300, 0.200, 0.354)` in metres.

## 2. Construction stack

| Layer | Z range | Material |
|---|---|---|
| Base slab | 0 → 12 | 12 mm plywood |
| Terrain block | 12 → 55 | 40 mm XPS/MDF + 3 mm skin |
| Road surface | 55 → 62 | 7 mm painted MDF / foam board |
| River basin floor | 20 → 22 | 2 mm acrylic liner |
| Water surface (normal) | 44 | — |

## 3. River channel

| Item | Value |
|---|---|
| Clear width (X) | 140 (x −70 … +70) |
| Length (Y) | **330** (y −185 … +145) |
| Basin depth (deck to floor) | 35 |
| Water depth at NORMAL | 24 |
| Water at CAUTION | 49 |
| Water at DANGER | 53.2 |
| Liner | 2 mm acrylic tray, removable |

> **Deviation from the brief, stated openly:** the brief suggested a 450–500 mm river. A 450 mm channel cannot fit inside a 400 mm base that must *also* carry a 30 mm rear control-panel deck and a front margin. The reference photo itself shows roughly 340 mm of river in the same 400 mm base. The channel is therefore 330 mm and `RIVER_Y0/RIVER_Y1` are exposed as parameters if you enlarge the base. Nothing was fudged to make a number look bigger.

## 4. Road and bridge

| Item | Value |
|---|---|
| Road width (Y) | 80 (y −40 … +40) |
| Road surface | Z = 62 |
| Bridge span (X) | ±78 (156 total) |
| Bridge deck depth (Y) | 88 |
| Railing height above deck | 24 |
| Barrier arm length | 95 |
| Barrier arm height | Z = 92 |
| Barrier arm clearance above road | 29 (measured, closest surface) |
| Barrier OPEN / CLOSED | 0° / 90° — matches firmware |

## 5. Control panel

| Item | Value |
|---|---|
| Board | 570 × 190 × 6 |
| Rear tilt | 6° |
| Front face plane | Y = 170 (at the bottom) |
| Board bottom | Z = 61 (on a 6 mm base plate) |
| Panel top | Z ≈ 250 |
| Sign | 570 × 96 × 6, Z 258 → 354 |
| Sign posts | Ø8 at x = ±248 |

## 6. Component positions (panel-local X, Z)

| Component | X | Z | Size |
|---|---|---|---|
| Arduino Uno R3 | −228 | 114 | 68.58 × 53.34 |
| LCD1602 | −58 | 114 | 80 × 36 |
| LED board | 95 | 114 | 110 × 54 |
| Buzzer | 222 | 116 | Ø30 |
| Legend label row | — | 16 | — |

## 7. External sensors and actuators

| Item | Position (X, Y) | Height |
|---|---|---|
| Servo housing | (−95, 53) | base 55, shaft 92 |
| Ultrasonic mast | (−120, 70) | deck → 104 |
| HC-SR04 head | (−18, 70) | Z ≈ 98, facing down |
| Water probe | (25, −110) | PCB 68 → 99, prongs 30 → 68 |
| Streetlight left | (−215, −70) | base 55 → 225 |
| Streetlight right | (215, −70) | base 55 → 225 |
| LDR | (−215, −75) | Z = 148 on the left pole |

## 8. Measured clearances

| Check | Result |
|---|---|
| Ultrasonic face → water (normal) | **52 mm**, first ray hit = `Water_Surface`, nothing in the path |
| Barrier arm → road surface | **29 mm** minimum, no intersection |
| Water-probe prongs below water | 14 mm immersed at NORMAL |
| Electronics above max water | panel bottom 61 vs water 53.2 → **7.8 mm** |
| Servo horn → arm root | seated on the horn, 2 × M2 |

## 9. Firmware calibration note (important)

The firmware ships with `EMPTY_CM = 20`, `FULL_CM = 4`. On this scale model the sensor sits
~87 mm above the basin floor, so the real air gap is **43 mm at NORMAL** and **34 mm at DANGER**.
A 20 cm calibration range will make the sensor read "empty" forever. Change to:

```cpp
const int EMPTY_CM = 5, FULL_CM = 3;   // starting point - calibrate on the bench
```

Measure the true gap with a ruler, set `EMPTY_CM` to it in whole centimetres, then set
`FULL_CM` to the gap at your chosen DANGER level. Keep `EMPTY_CM != FULL_CM` (the firmware
has a `static_assert`). The water-probe side is unaffected: it reads the analogue trace
directly and only needs `WATER_DRY` / `WATER_FULL` calibrated against wet vs dry.
