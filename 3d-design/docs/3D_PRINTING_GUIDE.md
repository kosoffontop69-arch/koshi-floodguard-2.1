# 3D PRINTING GUIDE — THE HYDROALERT (corrected)

All printable parts were authored in **Forma/Sculta** in true millimetres and
exported as STL. The two sensor holders were re-authored from parametric
Sculta sources (`3d-design/forma/*.sculta`) and verified `WT=ok` (watertight)
with **0 non-manifold edges** and **1 shell** each. The other eight STLs are
unchanged pre-correction exports, also watertight with one shell each.

## Files

`exports/assembly/` — **11 STL files**, model units = mm, Z up.

| File | Size (mm) | Solid volume (cm³) | Est. printed mass* | Print? |
|---|---|---:|---|---|
| `barrier_mount.stl` | 46 × 46 × 34 | 16.9 | ~7 g | **yes** |
| `barrier_arm.stl` | 110 × 18 × 8 | 5.4 | ~2 g | **yes** |
| `arduino_mount.stl` | 76 × 61 × 13 | 19.2 | ~8 g | **yes** |
| `lcd_mount.stl` | 86 × 42 × 6 | 13.5 | ~6 g | **yes** |
| `ultrasonic_holder.stl` (new) | 150 × 30 × 102 | 15.8 | ~7 g | **yes** |
| `water_probe_holder.stl` (new) | 84.4 × 30 × 76 | 13.9 | ~6 g | **yes** |
| `streetlights.stl` | 44 × 83 × 185 | 21.3 | ~9 g × 2 | **yes** |
| `sign.stl` | 570 × 96 × 6 | 327.6 | — | no — laser/CNC/foam board |
| `base.stl` | 600 × 400 × 12 | 2575.4 | — | no — plywood |
| `river_basin.stl` | 144 × 336 × 35 | 159.6 | — | no — folded acrylic |
| `bridge.stl` | 156 × 88 × 7 | 96.1 | — | no — MDF/foam |

\* Estimate only: solid volume × ≈35 % for 3 walls + 20 % infill in PLA
(1.24 g/cm³). Total printed ≈ **55 g** plus supports. Your slicer estimate is
authoritative.

The old `sensor_holders.stl` (two disconnected shells) was removed; it is
replaced by the two separately named holder files above.

## Printer settings

| Setting | Value | Why |
|---|---|---|
| Nozzle | 0.4 mm | 0.6 also fine |
| Layer | 0.2 mm | 0.12 for `lcd_mount` if window edges look ragged |
| Walls | 3 perimeters | screw holes take load |
| Infill | 20 % gyroid | cosmetic; 40 % for `barrier_arm` |
| Material | PLA or PETG | PETG for holders / barrier mount if damp |
| Supports | see below | |
| Brim | 5 mm on `streetlights`, `ultrasonic_holder` | tall/thin |

## Orientation and supports

- **barrier_mount** — base plate down, open corner facing +X/+Y. No supports
  needed for the 34 mm top-plate bridge.
- **barrier_arm** — lay flat on its 8 mm edge/face. Zero supports; strongest
  bending orientation.
- **arduino_mount** — plate down, bosses up. No supports.
- **lcd_mount** — flat on the large face. 20 mm window bridge, no supports.
- **ultrasonic_holder** — foot down, mast upright. The 86 mm cantilever arm
  and cradle need a support under the arm (tree/organic support recommended).
  Check the 20.5 mm PCB slot and Ø3.4 foot holes after printing.
- **water_probe_holder** — foot down, post upright. Support under the 62 mm
  arm and clamp jaws. Check the 2.0 mm PCB slot, Ø2.6 bolt hole and Ø3.4
  foot holes; test-fit the real sensor PCB — ream/file if needed.
- **streetlights** — standing up, base down, 5 mm brim; small support under
  the curved arm/lamp head overhang. Print two.

## Tolerances (nominal — none has been test-fitted)

| Feature | Nominal | Note |
|---|---|---|
| M3 clearance | Ø3.4 | 0.2 mm slip fit |
| M2 clearance | Ø2.4 | horn screws |
| SG90 shaft bore | Ø6.3 | clones vary |
| Arduino holes | Ø3.2 @ 66.04 × 50.8 | matches board pattern in the brief |
| LCD holes | Ø3.4 @ 73 × 31 | matches the 80 × 36 module |
| Sensor PCB slots | 20.5 mm / 2.0 mm | test-fit and ream |
| Press/slot fit | +0.3 | everywhere two printed parts meet |

## Post-processing

1. Ream screw holes with the matching drill bit by hand (3.2 / 2.2 mm).
2. Test-fit the servo, HC-SR04, water module, LCD backpack and Uno before
   glue or final paint.
3. Chamfer the barrier arm root so the horn seats flat.
4. Two coats of primer on `sign.stl` before vinyl if printed rather than
   foam-board mounted.

## Known minor geometry notes

- `barrier_mount.stl` contains 2 zero-area sliver triangles and 7 slivers
  whose stored facet normal disagrees with the tiny geometric normal; it is
  watertight (0 non-manifold edges, positive signed volume 16,885 mm³) and
  slicers ignore zero-area facets.
- No STL is supplied for the panel riser, splash shield or sign vinyl; cut
  those from sheet stock per `ASSEMBLY_GUIDE.md`.
