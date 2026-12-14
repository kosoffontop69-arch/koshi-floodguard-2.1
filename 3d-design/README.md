# THE HYDROALERT — 3D Model & Physical Construction (corrected)

A complete, editable 3D model of the HydroAlert exhibition prototype: a 600 × 400 mm
table-top flood-monitoring diorama with a river, a **fixed** road bridge, **one**
servo-driven red/white barrier arm, and a rear control panel raised 20 mm above a
splash shield, carrying the real Arduino Uno electronics.

![Isometric](renders/isometric.png)

## What is in here

```
3d-design/
├── THE_HYDROALERT.blend        editable master (637 objects, 17 collections incl. STATE/ANNOTATION)
├── exports/
│   ├── THE_HYDROALERT_full.glb full assembled model, uncompressed glTF (≈11.0 MB)
│   └── assembly/               11 watertight STL files, millimetres
├── renders/                    12 PNG renders at 1600×1100
├── docs/
│   ├── MODEL_DIMENSIONS.md     measured dimensions, calibration geometry, clearances
│   ├── ASSEMBLY_GUIDE.md       step-by-step physical build (corrected)
│   ├── 3D_PRINTING_GUIDE.md    orientation, tolerances, estimated masses
│   ├── MATERIALS_AND_COST.md   bill of materials (no invented prices)
│   ├── COMPONENT_PLACEMENT.md  pin map, labels, clearance zones, state table
│   └── PHYSICAL_BUILD_CHECKLIST.md  what to verify before/after fabrication
├── forma/
│   ├── ultrasonic_holder.sculta   parametric source → ultrasonic_holder.stl
│   ├── water_probe_holder.sculta parametric source → water_probe_holder.stl
│   └── README.md
├── build/                      Blender Python build scripts (reference)
└── ...
```

## Key corrected values

| Check | Result |
|---|---|
| Overall envelope | **600 × 400 × 374 mm** — measured |
| Base / deck / road top | Z 0–12 / 55 / 62 |
| Water levels (NORMAL / CAUTION / DANGER) | Z 32.0 / 41.8 / 48.9 (crest ≈ 49.6) |
| Basin rim (max containable water) | Z 55.0 |
| HC-SR04 acoustic face | Z **86.4** (not the PCB at 98–99.6) |
| Ultrasonic raycast gaps | NORMAL **54.4**, CAUTION **44.6**, DANGER **37.5**, dry bed **65.2**, rim **31.4** — line of sight unobstructed |
| Firmware calibration | `EMPTY_GAP_MM = 65.2`, `FULL_GAP_MM = 31.4`, `0.1715 mm/µs` |
| Control panel | raised **20 mm**; board bottom Z **81.1**; clear splash shield Z 68–106 |
| Electronics vs water | **31.5 mm** above DANGER crest, **26.1 mm** above rim (plus shield) |
| Water probe | PCB Z 76; prongs Z 24–76 (8.0 mm immersed at NORMAL) |
| Servo barrier | one servo; pivot (−95, 53, 92); arm 0°/90°; **26.8 mm** road clearance |
| STL exports | **11 files**: 7 printable + 4 sheet-goods references; all watertight, 0 non-manifold edges, **1 shell each** |
| GLB | 613 meshes, 62 materials, uncompressed, verifies in re-import |

## What changed from the first model revision

- Panel and sign raised 20 mm; riser plinth + clear acrylic splash shield added.
- Misplaced Arduino/LCD/LED standoffs and screws (a `cyl_z` argument bug put them
  behind/outside the diorama) rebuilt in correct panel-local positions.
- Water levels recalibrated so the firmware's 50 %/75 % thresholds map to the
  model's NORMAL/CAUTION/DANGER states (32/61/82 %).
- LCD backlight brightened and LED/lamp emission tuned; barrier arm changed to
  red/white stripes; sign rebuilt to read **THE HYDROALERT** with blue wave
  motifs, subtitle pill and warning triangle; labels enlarged and completed.
- More trees/bushes/flowers/grass; bridge edge lines; LDR cable rerouted along
  the left bank instead of buried; road dash 16 trimmed inside the base edge.
- `sensor_holders.stl` (2 disconnected shells) removed; replaced by
  `ultrasonic_holder.stl` and `water_probe_holder.stl` from Sculta sources.
- All 12 renders regenerated; GLB re-exported uncompressed and copied to the
  website asset path.

## Honest status

- **Nothing has been physically printed, test-fitted, poured or leak-tested.**
  Tolerances and calibration constants are CAD-derived; see
  `docs/PHYSICAL_BUILD_CHECKLIST.md` and `docs/MODEL_DIMENSIONS.md` §9.
- The optional demonstration MP4 was **not** rendered. The master has no active
  animation keyframes saved (the animation generator remains in
  `build/60_states.py`; frames 1–360 at 24 fps are reserved). Only the 12 still
  renders exist.
- The Wokwi online project `483388908063301633` still contains the
  pre-correction sketch: this machine's Chrome profile is not signed in to
  Wokwi, so the corrected `sketch.ino`/`diagram.json` were only loaded and
  compiled in an unsaved editor session. See `../docs/FINAL_CONSISTENCY_REPORT.md`.
- Rebuilding from `build/` scripts is a reference workflow; the saved `.blend`
  and `HYDROALERT_CONFIG` custom properties are authoritative. Several script
  parameters were updated to match, but the master file contains additional
  refinements applied directly.

## Firmware

`../sketch.ino` — Arduino Uno, one servo (`OPEN_ANGLE 0`, `CLOSED_ANGLE 90`),
pins D2–D11 and A0/A1 exactly as the model wiring shows, millimetre-precision
ultrasonic calibration. See `docs/COMPONENT_PLACEMENT.md` and
`../docs/WIRING.md`.
