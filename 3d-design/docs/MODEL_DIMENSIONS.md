# THE HYDROALERT — Model Dimensions (corrected)

All dimensions in **millimetres**. Source of truth: `THE_HYDROALERT.blend`
(Blender 5.3, scene units metric / millimetres). Key values are also custom
properties on the `HYDROALERT_CONFIG` empty inside the .blend.

Every number below was re-measured from the corrected scene on 2026-12-14.
Values marked *nominal* are CAD geometry; none has been checked against a
physically printed or poured part.

## 1. Overall envelope (measured)

| Item | Value |
|---|---|
| Base footprint | 600 × 400 (skirt adds 1.6 mm on front/left/right) |
| Base slab | 600 × 400 × 12 plywood |
| Deck / terrain top | Z = 55 |
| Control-panel shelf (base plate) | Z = 75 → 81, 586 × 36 |
| Panel bottom edge | Z = 81.1 |
| Panel top | Z ≈ 270.5 |
| Sign board | 570 × 96 × 6, Z = 278 → 374 |
| Overall height above table | **374** |
| Overall bounding box (excl. feet, floor, hidden state texts) | 600 × 400 × 374 |
| Felt feet | Ø24, protrude 3 mm below Z = 0 |

## 2. Construction stack

| Layer | Z range | Material |
|---|---|---|
| Base slab | 0 → 12 | 12 mm plywood |
| Terrain block | 12 → 55 | 40 mm XPS / MDF + skin |
| Road surface | 55 → 62 | 7 mm painted MDF / foam board |
| Basin foam packer | 12 → 18 | XPS |
| Basin acrylic liner floor | 18 → 20 | 2 mm acrylic (removable tray) |
| River bed silt | 20 → 21.2 | painted bed / liner base |
| Water surface — NORMAL | 32.0 | wavy mesh, range 31.3 → 32.7 |
| Water surface — CAUTION | 41.8 | nominal plane |
| Water surface — DANGER | 48.9 | wavy crest up to ≈ 49.6 |
| Basin rim / maximum containable water | 55.0 | deck level |

## 3. River channel and basin

| Item | Value |
|---|---|
| Channel clear width (X) | 140 (x −70 … +70) |
| Channel length (Y) | 330 (y −185 … +145) |
| Model liner footprint | 140 × 330; interior clear ≈ 136 × 326 |
| STL tray reference `river_basin.stl` | 144 × 336 × 35 outer envelope |
| Basin depth (deck to liner floor top) | 35 (55 − 20) |
| Liner | 2 mm acrylic, removable; no sealed cardboard |

The 330 mm channel is retained: a 450–500 mm channel cannot fit inside the
400 mm base together with the rear control-panel deck. `RIVER_Y0/RIVER_Y1`
remain exposed as parameters if the base is enlarged.

## 4. Road, fixed bridge and single barrier

| Item | Value |
|---|---|
| Road width (Y) | 80 (y −40 … +40), surface Z = 62 |
| Bridge deck | fixed; 156 × 84 × 7 (x ±78), no moving parts |
| Bridge railings | 7 posts per side, top rail 24 above deck |
| Servo | 1 × SG90/MG90S, shaft at (−95, 53, 92) |
| Barrier arm reach from pivot | 95; arm body 93 + root bracket, bbox 110 × 18 × 8 |
| Arm Z range (with stripes) | 88.8 → 95.2 |
| Arm clearance above road | **26.8** minimum (62 → 88.8) |
| Barrier OPEN / CLOSED | 0° (along road) / 90° (across road) |
| Barrier stripe colours | red / white |

## 5. Control panel (raised 20 mm for splash clearance)

| Item | Value |
|---|---|
| Board | 570 × 190 × 6, tilted back 6° |
| Panel pivot | Y = 176, Z = 81 |
| Front face plane | Y ≈ 170 at the bottom |
| Riser plinth | 570 × 32 × 20 (Z 55 → 75), front navy band 58 → 72 |
| Clear splash shield | 1.2 mm acrylic, 572 wide, Z 68 → 106, at Y 164.2 → 165.4 |
| Board bottom | Z = 81.1 |
| Panel top | Z ≈ 270.5 |
| Sign | 570 × 96 × 6, Z 278 → 374 |
| Sign posts | Ø8 at x = ±248, from panel top to sign |

## 6. Component positions (panel-local X, Z; world Z in brackets)

| Component | X | Local Z | World Z range |
|---|---|---|---|
| Arduino Uno R3 | −228 | 114 | 169.5 → 222.6 |
| LCD1602 + I²C | −58 | 114 | 177.8 → 213.6 |
| Status-LED board | 95 | 114 | 168.5 → 222.2 |
| Buzzer | 222 | 116 | 182.1 → 213.1 |
| Legend row (printed labels) | — | 16 | ≈ 90 → 106 |

Electronic components remain 168–223 mm above the table (far above max water).
The lowest *panel* hardware is the board bottom at Z 81.1.

## 7. External sensors and actuators

| Item | Position (X, Y) | Height / Z |
|---|---|---|
| Servo housing | (−95, 53) | base 55 → top 86; horn 89 → 91 |
| Ultrasonic mast base | (−120, 70) | 55 → 60; mast to 104; arm to sensor |
| HC-SR04 PCB | (−18, 70) | Z 98.0 → 99.6, facing straight down |
| HC-SR04 **acoustic face** (transducer bottoms) | x = −31 and −5, y = 70 | **Z = 86.4** (transducer bodies 87 → 98) |
| Water-level probe PCB | (25, −110) | Z 76 → 107; header to 112 |
| Water-probe prongs | (25 ± 5, −110) | Z 24 → 76 (44 mm long) |
| Streetlight left / right | (−215, −70) / (215, −70) | base 55 → top 225; lamp panel 228 → 230 |
| LDR module | (−215, −75) | Z 148 on left pole, facing −Y |

## 8. Measured clearances and calibration geometry

| Check | Result |
|---|---|
| Acoustic face Z | **86.4** |
| Raycast T1 (−31, 70) → first hit | `Water_Surface` at Z 32.01 → gap **54.39** |
| Raycast T2 (−5, 70) → first hit | `Water_Surface` at Z 31.39 → gap **55.01** |
| Raycast sensor centre (−18, 70) | `Water_Surface` at Z 32.00 → gap **54.40** |
| Nominal NORMAL gap | **54.4** (wave ±0.7) |
| Nominal CAUTION gap (Z 41.8) | **44.6** |
| Nominal DANGER gap (Z 48.9) | **37.5** |
| Dry riverbed gap (Z 21.2) | **65.2** = `EMPTY_GAP_MM` |
| Basin rim gap (Z 55.0) | **31.4** = `FULL_GAP_MM` |
| Ultrasonic line of sight | unobstructed; nothing between transducers and water |
| Panel bottom vs DANGER crest (≈49.6) | **31.5** vertical |
| Panel bottom vs basin rim (55.0) | **26.1** vertical |
| Panel front vs rear river edge | ≈25 horizontal + clear splash shield |
| Probe PCB bottom vs DANGER crest (≈49.6) | **26.4**; vs rim 55 → 21.0 |
| Probe prongs immersed at NORMAL (Z 32) | **8.0** (prong bottoms at 24) |
| Barrier arm vs road surface | **26.8** minimum, no collision in sweep |

## 9. Ultrasonic calibration (firmware source of truth)

The firmware now works in **millimetres with fractional precision**:

```cpp
constexpr float ULTRASONIC_MM_PER_US = 0.1715f; // 343 m/s round trip
constexpr float EMPTY_GAP_MM = 65.2f;  // acoustic face -> dry bed  =   0 %
constexpr float FULL_GAP_MM  = 31.4f;  // acoustic face -> basin rim = 100 %
constexpr float MIN_GAP_MM   = 20.0f;  // HC-SR04 minimum range
constexpr float MAX_GAP_MM   = EMPTY_GAP_MM + 30.0f; // 95.2 mm
```

`gap_mm = echo_duration_us × 0.1715`;
`percent = (EMPTY_GAP_MM − gap_mm) × 100 / (EMPTY_GAP_MM − FULL_GAP_MM)`.

The model's state levels map to 32 % / 61 % / 82 % with this calibration:

| State | Water Z | Acoustic gap | Firmware % |
|---|---:|---:|---:|
| NORMAL | 32.0 | 54.4 | 32 % |
| CAUTION | 41.8 | 44.6 | 61 % |
| DANGER | 48.9 | 37.5 | 82 % |
| Full/rim | 55.0 | 31.4 | 100 % |
| Dry bed | 21.2 | 65.2 | 0 % |

Thresholds are unchanged: CAUTION ≥ 50 %, DANGER ≥ 75 %, barrier reopens at
≤ 65 % after 5 continuous seconds; an echo below 20 mm or above 95.2 mm (or no
echo) is FAULT.

### Calibration procedure on the physical build

1. Measure from the **bottom face of the HC-SR04 transducers** (not the PCB
   centre) straight down to the dry riverbed surface. Enter that value as
   `EMPTY_GAP_MM`.
2. Fill the tray to the chosen 100 % (full/rim) level and measure the same
   gap with a ruler. Enter it as `FULL_GAP_MM`. Alternatively choose the
   DANGER water surface as `FULL_GAP_MM` if you want 100 % at the flood mark.
3. Confirm `EMPTY_GAP_MM > FULL_GAP_MM` and `FULL_GAP_MM ≥ 20`.
4. Open the Serial Monitor at 9600 baud, hold the water at NORMAL, CAUTION and
   DANGER marks, and compare the printed `Ultrasonic:` percentage with the
   ruler. Adjust both constants until the three states fall in the intended
   bands.
5. Calibrate the analog probe separately with `WATER_DRY` and `WATER_FULL`.

### Calibration limitations

- These constants are derived from CAD geometry; they are **not** a tested
  physical calibration. Print shrinkage, foam thickness, basin rim tolerance
  and ruler error each shift the true gap by roughly ±1–2 mm.
- The water surface is rippled (±0.7 mm in the model) and a real meniscus or
  splash adds noise. The firmware does not average multiple ultrasonic
  samples; expect a few percent of jitter near thresholds.
- Wokwi's HC-SR04 distance slider is in whole centimetres, so simulation
  states are coarse (5 cm ≈ 45 % NORMAL; 3 cm ≈ 100 % DANGER; > 9.5 cm FAULT).
  Use the water-level potentiometer for exact CAUTION/DANGER points.
- Keep the transducer cone clear of labels, fences, rocks and splashes.
