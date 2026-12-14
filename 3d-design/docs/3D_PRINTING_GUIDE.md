# 3D PRINTING GUIDE — THE HYDROALERT

All printable parts were authored in **Forma/Sculta** in true millimetres and exported as
watertight STL. Every part below passed `WT=ok` (watertight) with **0 non-manifold edges** at
export time — verified by the modeller, not assumed.

## Files

`exports/assembly/` — 10 STL files, model units = mm, Z up.

| File | Size (mm) | Solid volume (cm³) | Est. printed mass* | Print? |
|---|---|---|---|---|
| `barrier_mount.stl` | 46 × 46 × 34 | 16.9 | ~7 g | **yes** |
| `barrier_arm.stl` | 110 × 18 × 8 | 5.4 | ~2 g | **yes** |
| `arduino_mount.stl` | 76 × 61 × 13 | 19.2 | ~8 g | **yes** |
| `lcd_mount.stl` | 86 × 42 × 6 | 13.5 | ~6 g | **yes** |
| `sensor_holders.stl` | 164 × 120 × 104 | 36.4 | ~16 g | **yes** |
| `streetlights.stl` | 44 × 83 × 185 | 21.3 | ~9 g ×2 | **yes** |
| `sign.stl` | 570 × 96 × 6 | 327.6 | — | no — laser/CNC |
| `base.stl` | 600 × 400 × 12 | 2575.4 | — | no — plywood |
| `river_basin.stl` | 144 × 336 × 35 | 159.6 | — | no — folded acrylic |
| `bridge.stl` | 156 × 88 × 7 | 96.1 | — | no — MDF/foam |

\* Estimate only: solid-volume mass × ≈35 % for 3 walls + 20 % infill in PLA (1.24 g/cm³).
Your slicer's own estimate is authoritative. Total printed ≈ **58 g** plus supports.

## Printer settings

| Setting | Value | Why |
|---|---|---|
| Nozzle | 0.4 mm | 0.6 also fine; 0.4 gives crisper 1.6 mm holes |
| Layer | 0.2 mm | 0.12 for `lcd_mount` if the window edges look ragged |
| Walls | 3 perimeters | the brackets take load at the screw holes |
| Infill | 20 % gyroid | cosmetic parts; go 40 % for `barrier_arm` |
| Material | PLA or PETG | PETG for `barrier_mount` if it lives outdoors |
| Supports | see below | |
| Brim | 5 mm on `streetlights` | tall, thin, tips over easily |

## Orientation and supports

- **barrier_mount** — base plate down, open corner facing +X/+Y. No supports needed: the top
  plate bridges 34 mm, which a 0.4 nozzle will do in one span.
- **barrier_arm** — lay it flat on its 6 mm face. Zero supports. This is also the strongest
  orientation for a bending arm.
- **arduino_mount** — plate down, bosses up. No supports.
- **lcd_mount** — flat on the large face. The window bridges 20 mm; no supports.
- **sensor_holders** — print **as exported, upright**. The 70 mm cantilever needs a support
  under the arm; the 100 mm mast prints clean. The two brackets are joined by a 2.4 mm sprue
  so they come off the bed together.
- **streetlights** — **standing up**, base down, with a brim. The curved arm and lamp head
  need a small support under the overhang. Print two.

## Tolerances (change these to match your printer, then re-export)

| Feature | Nominal | Note |
|---|---|---|
| M3 clearance | Ø3.4 | 0.2 mm slip fit |
| M2 clearance | Ø2.4 | horn screws |
| SG90 shaft bore | Ø6.3 | measured; clones vary |
| Arduino holes | Ø3.2 @ 66.04 × 50.8 | the real Uno pattern |
| LCD holes | Ø3.4 @ 73 × 31 | matches the 80 × 36 module |
| Press/slot fit | +0.3 | everywhere two printed parts meet |

These are **nominal**, chosen for a well-tuned FDM printer. None has been test-fitted. If a
part is tight, scale only that axis by 0.3 % in the slicer rather than re-modelling.

## Post-processing

1. Ream every screw hole with the matching drill bit by hand (3.2 / 2.2 mm).
2. Chamfer the barrier arm's root so the horn seats flat.
3. Two coats of primer on `sign.stl` before vinyl if you print it instead of laser-cutting.

## Honest limitation

The modeller reports `sensor_holders` as **2 disconnected shells** — the 2.4 mm sprue did not
fuse the two brackets in the solid. The part is still watertight and printable, but treat the
two brackets as separate pieces on the bed, or thicken the sprue to 4 mm and re-export.
