# THE HYDROALERT — 3D Model & Physical Construction

A complete, editable 3D model of the HydroAlert exhibition prototype: a 600 × 400 mm
table-top flood-monitoring diorama with a river, a fixed road bridge, one servo-driven
barrier arm, and a rear control panel carrying the real Arduino Uno electronics.

![Isometric](renders/isometric.png)

## What is in here

```
3d-design/
├── THE_HYDROALERT.blend        editable master scene (517 objects, 15 collections)
├── exports/
│   ├── THE_HYDROALERT_full.glb full assembled model with materials (12.5 MB)
│   └── assembly/               10 watertight STL files, millimetres
├── renders/                    12 PNG renders (8 required views + 4 status states)
├── docs/
│   ├── MODEL_DIMENSIONS.md     every dimension + measured clearances
│   ├── ASSEMBLY_GUIDE.md       step-by-step physical build
│   ├── 3D_PRINTING_GUIDE.md    orientation, tolerances, estimated masses
│   ├── MATERIALS_AND_COST.md   bill of materials (no invented prices)
│   └── COMPONENT_PLACEMENT.md  pin map, wiring rules, state table
├── forma/                      preview renders of the printable part set
└── build/                      the parametric sources (re-run to rebuild)
```

## How it was made

| Layer | Tool |
|---|---|
| Printable mechanical parts (6) + sheet-goods reference STLs (4) | **Forma / Sculta** — true-mm solids, every part watertight at export |
| Display model (structure, landscape, electronics, wiring, lighting, cameras) | **Blender 5.3** via two Blender MCP servers |
| Assembly verification | Blender `measure` (bounds, raycast, surface distance) |

The printable parts are authored as **real solids**, not display meshes: an M3 hole is Ø3.4,
the Arduino pattern is the true 66.04 × 50.8, and the SG90 shaft bore is Ø6.3.

## Verification performed

| Check | Result |
|---|---|
| Overall envelope | 600 × 400 × 354 mm — measured |
| STL watertightness | 10/10 `WT=ok`, **0 non-manifold edges** |
| Ultrasonic line of sight | ray from the sensor hits `Water_Surface` first, 52 mm — **unobstructed** |
| Barrier arm vs road | 29 mm minimum surface gap — **no collision** |
| Electronics vs max water | 7.8 mm clear at DANGER |
| LCD / LED / barrier states | driven from the firmware's own thresholds |

## Renders

| File | Shows |
|---|---|
| `renders/front.png` | complete front elevation |
| `renders/isometric.png` | hero three-quarter view |
| `renders/electronics.png` | Arduino, LCD, LEDs, buzzer close-up |
| `renders/river_sensors.png` | ultrasonic + water probe in the channel |
| `renders/barrier.png` | servo, horn, arm, road |
| `renders/top.png` | layout plan |
| `renders/exploded.png` | module separation |
| `renders/technical.png` | dimensioned sheet |
| `renders/{normal,caution,danger,fault}.png` | the four firmware states |

## Honest status

- **Nothing has been physically printed or test-fitted.** Tolerances are nominal; see the
  "what still needs physical fitting" section of `ASSEMBLY_GUIDE.md`.
- `sensor_holders.stl` is watertight but reports **two shells** — the 2.4 mm sprue did not
  fuse the two brackets. Print them as two pieces, or thicken the sprue to 4 mm.
- The brief asked for a 450–500 mm river. It does not fit in a 400 mm base with a rear panel
  deck; the channel is 330 mm (the reference photo is ~340 mm). `RIVER_Y0/Y1` are parameters.
- The optional demonstration animation was **not rendered**. The scene contains keyframed
  water level, barrier rotation and LCD/LED state changes (frames 1–360 at 24 fps), but no
  MP4 was encoded.
- The LCD text follows the **firmware**, not the reference photo:
  `Water:  82%` / `DANGER | CLOSED` (the photo's `WATER: 82% / STATUS: DANGER` was hand-made).
- A 12.5 MB GLB is large for Git. If the repository grows, move `exports/*.glb` and the
  `.blend` to Git LFS or a release asset rather than committing new copies each revision.

## Rebuilding

The scene is fully parametric. Open `THE_HYDROALERT.blend` and edit `HYDROALERT_CONFIG`
(custom properties such as `BASE_W`, `RIVER_W`, `PANEL_H`, `ARM_LEN`), or re-run the
modules in `build/` in numeric order. The printable parts are stored as the exported STLs in
`assembly/`, which are the authoritative output.

## Firmware

`../sketch.ino` — unchanged. One servo (`OPEN_ANGLE 0`, `CLOSED_ANGLE 90`), pins D2–D11 and
A0/A1 exactly as the model's wiring shows. See `docs/COMPONENT_PLACEMENT.md` for the map.
