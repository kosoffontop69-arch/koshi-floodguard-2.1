# THE HYDROALERT — Final Engineering Audit

Date: 2026-12-14. Baseline commit: `f1a11ff` (git tag
`pre-engineering-correction`). Workspace: `C:\Users\KRISH\koshi-floodguard-2`.
All work was performed in place in this single workspace; no project folder,
repository or Vercel project was duplicated.

## 1. Condition found before modification

### Local workspace / firmware
- `sketch.ino` was the Arduino Uno one-servo version with the correct pin map
  (D2/D3, D5–D11, A0/A1, LCD 0x27) and logic, but `readUltrasonic()` used
  `(duration + 29) / 58` in whole centimetres with `EMPTY_CM = 20`,
  `FULL_CM = 4`. At the model's 54.4 mm normal gap this reads 5 cm → 4 %,
  contradicting the model and docs.
- `diagram.json` had HC-SR04 `distance: "17"` (170 mm), which would be FAULT
  under any millimetre-accurate model calibration.
- `docs/HOW_IT_WORKS.md`, `docs/WIRING.md`, `README.md` and
  `website/index.html` all documented the obsolete centimetre constants.

### Blender master (`3d-design/THE_HYDROALERT.blend`)
- Actual contents: 518 objects, 501 meshes, 17 collections
  (BASE, RIVER, TERRAIN, ROAD, BRIDGE, ROAD_BARRIER, ELECTRONICS, SENSORS,
  LEDS, STREETLIGHTS, WIRING, SIGNAGE, LANDSCAPING, CAMERAS, LIGHTING,
  ANNOTATION, STATE), 62 materials, 9 cameras, 5 lights, frames 1–360 at
  24 fps, **no animation actions saved**.
- Ultrasonic sensor: HC-SR04 PCB Z 98.0–99.6; **transducer acoustic faces at
  Z 86.4** (not 98). Water surface at normal Z 44 (waves 41.8–44.7), danger
  plane 53.2 (crest ≈ 53.9). Documentation contradicted itself: 52 mm vs
  43/34 mm, 5 cm/3 cm constants.
- Electronics clearance: control-panel board bottom Z 61.1 vs 53.2 mm water →
  only **7.1–7.8 mm**; no splash barrier.
- **Misplaced hardware:** `cyl_z` was called with a panel Z coordinate passed
  as Y, so all Arduino/LCD standoffs and screws and LED-board screws were
  placed at Y 259–317 mm, floating outside the diorama (e.g.
  `Arduino_Standoff_-1_-1` at Y 259.7–266.4, Z 36–46).
- Presentation defects: LCD glass/backlight rendered dull opaque green;
  green/yellow/red `Lamp_White_Off`, `LED_Yellow_On`, `LED_Red_On`,
  `LED_Green_Off` materials were missing from the saved file; LED emission
  overexposed; barrier stripes yellow/black instead of red/white; sign read
  "THE HYDRO ALERT" with excessive gaps; missing labels; `Road_Centre_Dash_16`
  extended to X 306 mm beyond the 300 mm base; LDR cable geometry was buried
  in the terrain; two-shell sensor holder; no physical build checklist or
  audit docs.
- 12 renders existed (1600×1100) and `THE_HYDROALERT_full.glb` (10.7 MB).

### Parametric / STL
- `3d-design/forma/` contained only two PNG previews — **no parametric
  source files**.
- 10 STLs in `exports/assembly/`; all watertight (0 non-manifold edges) but
  `sensor_holders.stl` = 164 × 120 × 104 had **2 disconnected shells**;
  `barrier_mount.stl` had 2 zero-area sliver triangles (7 stored-normal
  slivers; watertight, positive volume).
- Sheet-goods reference STLs: base 600×400×12, river_basin 144×336×35,
  bridge 156×88×7, sign 570×96×6.

### Published services
- GitHub `kosoffontop69-arch/the-hydroalert` main = local `f1a11ff`.
- Vercel `https://koshi-floodguard.vercel.app` returned 200; GLB asset
  `assets/hydroalert-3d.glb` 200 (10,723,816 bytes); live HTML referenced the
  correct Wokwi ID `483388908063301633` and repo, but stale model numbers
  (354 mm, 29 mm, 52 mm, 10 STLs, EMPTY_CM).
- Wokwi project `483388908063301633` held the pre-correction sketch
  (`EMPTY_CM=20`, `distance: "17"`). Browser automation lacked CDP until Chrome
  was launched with `--remote-debugging-port=9222`; the user then signed in
  and the save succeeded.

## 2. Corrections implemented

### Firmware
- Millimetre-precision ultrasonic: `ULTRASONIC_MM_PER_US = 0.1715f`,
  `EMPTY_GAP_MM = 65.2f`, `FULL_GAP_MM = 31.4f`, `MIN_GAP_MM = 20.0f`,
  `MAX_GAP_MM = EMPTY_GAP_MM + 30.0f`; fractional probe/ultrasonic scaling;
  rounded `waterPercent` only for LCD/threshold comparison; all thresholds,
  fail-safe FAULT, higher-reading-wins, 5 s recovery, buzzer and streetlight
  logic preserved. `constexpr` used so `static_assert` compiles on AVR.
- Compiles on `arduino:avr:uno` via `arduino-cli`: 11,984 bytes flash (37 %),
  624 bytes RAM (30 %), no sketch warnings.

### Blender master (saved in place; backup tag + `.bak`)
- Control panel and sign raised **20 mm** (pivot Z 81, shelf 75–81, board
  bottom 81.1, sign 278–374, overall height **374 mm**). Added plywood riser
  55–75, navy front band, clear acrylic splash shield 572 wide Z 68–106.
- Rebuilt all misplaced standoffs/screws in correct panel-local positions.
- Water levels recalibrated to 32.0 / 41.8 / 48.9 mm (firmware 32 / 61 / 82 %);
  wave range ±0.7 mm. Water probe PCB raised to Z 76, prongs 24–76 (8 mm
  immersed at NORMAL).
- Materials fixed: LCD backlight/glass bright emissive yellow-green; all LED
  on/off and lamp materials present and tuned; water/grass/foliage brighter;
  barrier arm and stripes red/white; bridge edge lines added.
- Sign rebuilt: **THE HYDROALERT**, green subtitle pill, 4 blue wave
  ribbons, red warning triangle + "!". Labels added/enlarged (ARDUINO UNO,
  LCD DISPLAY 16x2, STATUS LEDS, BUZZER, GREEN–NORMAL, YELLOW–CAUTION,
  RED–DANGER/FAULT, ULTRASONIC SENSOR, WATER LEVEL SENSOR, LDR, AUTOMATIC
  STREETLIGHTS, ROAD SAFETY BARRIER).
- Landscape enriched (extra trees, bushes, flowers, grass); LDR cable
  rerouted along left bank; panel/bank wire tails extended to raised shelf;
  road dash trimmed; `HYDROALERT_CONFIG` custom properties updated.
- Final measured contents: **637 objects**, 17 collections (15 required +
  ANNOTATION + STATE), 62 materials, 9 cameras (incl. CAM_States), 5 lights;
  bounding box excluding feet/floor/hidden state texts = 600 × 400 × 374 mm.
- Raycasts from acoustic face: T1 gap 54.39 mm, T2 55.01 mm, centre 54.40 mm,
  first hit `Water_Surface` — unobstructed. Clearances: panel bottom 81.1 vs
  DANGER crest ≈49.6 = 31.5 mm; vs rim 55 = 26.1 mm; probe PCB 76 vs crest =
  26.4 mm; barrier min Z 88.8 vs road 62 = 26.8 mm.
- 12 renders regenerated at 1600×1100 (48 samples EEVEE); GLB re-exported
  uncompressed (10,994,976 bytes, 613 meshes, 62 materials, no Draco) and
  copied to `website/assets/hydroalert-3d.glb`; website model images refreshed.

### Forma / Sculta
- Two parametric sources authored: `ultrasonic_holder.sculta` → STL
  150×30×102, 15.75 cm³, WT=ok, NM=0, 1 shell; `water_probe_holder.sculta` →
  STL 84.4×30×76, 13.87 cm³, WT=ok, NM=0, 1 shell. Old two-shell
  `sensor_holders.stl` removed; total STL count 11 (7 printable + 4 sheet
  references); all 11 verified watertight, 0 non-manifold, 1 shell each.

### Documentation and website
- Rewrote `MODEL_DIMENSIONS.md`, `ASSEMBLY_GUIDE.md`, `3D_PRINTING_GUIDE.md`,
  `MATERIALS_AND_COST.md`, `COMPONENT_PLACEMENT.md`, `3d-design/README.md`;
  created `PHYSICAL_BUILD_CHECKLIST.md`, `forma/README.md`, this audit and
  `FINAL_CONSISTENCY_REPORT.md`; updated root README, `docs/WIRING.md`,
  `docs/HOW_IT_WORKS.md`, `docs/TESTING.md`, `website/index.html`.

### Wokwi
- Corrected `sketch.ino` and `diagram.json` (`distance: "5"`) were loaded into
  project `483388908063301633`, compiled and started (green NORMAL LED
  observed), saved after the user signed in, and verified by fetching the
  project page (`EMPTY_GAP_MM` present, `EMPTY_CM` absent, distance 5).
- Post-save full 7-state sweep not completed due headless browser clock
  throttling; documented as pending in `docs/TESTING.md`.

## 3. Explicitly NOT verified

- No physical parts printed or test-fitted; no water-tray leak test.
- No physical calibration of `EMPTY_GAP_MM` / `FULL_GAP_MM` or probe
  `WATER_DRY` / `WATER_FULL`; CAD-derived values only.
- No splash-shield water test.
- No demonstration MP4 rendered (no saved animation actions in master).
- Post-save Wokwi CAUTION/DANGER/FAULT/RECOVERY/STREETLIGHTS/RESTART rerun
  pending; physical hardware assembly not built.
