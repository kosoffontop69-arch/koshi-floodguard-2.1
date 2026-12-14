# THE HYDROALERT — Final Cross-Project Consistency Report

Date: 2026-12-14. Canonical workspace: `C:\Users\KRISH\koshi-floodguard-2`.
Each row was checked against the actual files and, where applicable, the live
services after correction.

| Item | Source of truth | Must match | Result |
|---|---|---|---|
| Firmware | `sketch.ino` | GitHub `sketch.ino`; Wokwi sketch | Local canonical; GitHub pushed; Wokwi online saved & fetched (`EMPTY_GAP_MM` present, `EMPTY_CM` absent) — **MATCH** |
| Electronics pin map | `sketch.ino` D2/D3, D5–D11, A0/A1, LCD 0x27 | `diagram.json`, `docs/WIRING.md`, `COMPONENT_PLACEMENT.md`, Blender wiring/labels | **MATCH** |
| Hardware BOM | Arduino Uno only | README, COMPONENTS.md, website, 3D model | **MATCH** — no ESP32/Wi-Fi/MQTT/rain/DHT/RTC/SD |
| Servo | one servo, D10, 0°/90° | firmware, Wokwi, Blender `Barrier_Pivot`, docs | **MATCH** — one servo in every source |
| Bridge | fixed | firmware/model/docs/site (no moving bridge) | **MATCH** |
| Water thresholds | CAUTION 50 %, DANGER 75 %, REOPEN 65 %, 5 s | firmware, website threshold explorer, docs, renders | **MATCH** |
| Ultrasonic calibration | acoustic face Z 86.4; `EMPTY_GAP_MM 65.2`, `FULL_GAP_MM 31.4`; 0.1715 mm/µs | firmware, `MODEL_DIMENSIONS.md`, `WIRING.md`, website, model water levels 32.0/41.8/48.9 → 32/61/82 % | **MATCH** |
| LEDs | NORMAL green / CAUTION yellow / DANGER+FAULT red | firmware, Wokwi labels, Blender state materials, 4 renders | **MATCH** |
| LCD | `Water: %3d%%` / `STATE \| OPEN/CLOSED`; FAULT line 1 `Ultrasonic fault` | firmware, Wokwi, Blender LCD states, state renders | **MATCH** |
| Barrier movement | OPEN 0°, CLOSED 90° | firmware, Blender `Barrier_Pivot` states, renders | **MATCH** |
| Wokwi link | `https://wokwi.com/projects/483388908063301633` | README, website, docs | **MATCH** — old two-servo ID `483382377614205953` is not referenced |
| Blender ↔ GLB | `3d-design/THE_HYDROALERT.blend` | `exports/THE_HYDROALERT_full.glb`, `website/assets/hydroalert-3d.glb` | **MATCH** — both 10,994,976 bytes, uncompressed (no Draco), 613 meshes/62 materials; website asset overwritten from export |
| STL files ↔ sources | `forma/*.sculta` + pre-existing exports | `exports/assembly/` (11 files) | **MATCH** — old 2-shell `sensor_holders.stl` deleted; new holders 1 shell each; all 11 watertight, 0 non-manifold |
| Docs ↔ model | measured geometry | MODEL_DIMENSIONS, ASSEMBLY_GUIDE, 3D_PRINTING_GUIDE, MATERIALS_AND_COST, COMPONENT_PLACEMENT, README, website | **MATCH** — 374 mm height, 26.8 mm barrier clearance, 54.4/37.5/65.2/31.4 mm gaps, 11 STLs, 26.1/31.5 mm panel clearances |
| Wokwi demo states | firmware | online Wokwi run | **PARTIAL** — corrected project saved, compiled and started (green NORMAL LED observed); full post-save 7-state rerun not completed due headless browser throttling (documented in `docs/TESTING.md`) |
| Rendering | master model | 12 PNG renders 1600×1100 | **MATCH** — all regenerated from corrected master |
| Demonstration MP4 | optional | file exists/plays | **NOT PRODUCED** — no saved animation actions; not claimed |
| Physical build | CAD | printed/fitted/leak-tested/calibrated | **NOT VERIFIED** — all checklist items unchecked; CAD-derived constants only |
| GitHub | `kosoffontop69-arch/the-hydroalert` | pushed commit | **UPDATED** — `1fb1025` pushed to `main` (+ follow-up viewer-framing commit); raw files return 200 for audit, report, checklist, Sculta source, STL, `.blend` and GLB |
| Vercel | `https://koshi-floodguard.vercel.app` | serves corrected website + GLB | **LIVE** — production HTML shows 374 mm, 26.1/26.8 mm, 54.4 mm, 11 STLs, `EMPTY_GAP_MM`; `assets/hydroalert-3d.glb` 200 with Content-Length 10,994,976; desktop canvas 1158×723 loaded; mobile 390 px viewport scrollWidth 390 (no horizontal overflow), canvas 724×542 loaded |

## Unresolved / pending items

1. Post-save Wokwi state sweep (CAUTION/DANGER/FAULT/RECOVERY/STREETLIGHTS/
   RESTART) to be re-run manually in the editor or on hardware.
2. Physical print fit, water-tray leak test, splash test and ruler calibration
   (all items in `3d-design/docs/PHYSICAL_BUILD_CHECKLIST.md`).
3. Optional demonstration MP4 not rendered.

## Note on build scripts

`3d-design/build/60_states.py`, `70_render.py`, `forma/*.sculta` and the saved
`.blend` (`HYDROALERT_CONFIG`) are updated. Other historical build scripts
(`00_config.py`–`50_wiring.py`) remain reference generators for the original
scene layout; rebuilding from them would require applying the same panel raise,
standoff, sign, material and calibration corrections recorded in this audit.
The `.blend` master and exported GLB/STLs are authoritative.
