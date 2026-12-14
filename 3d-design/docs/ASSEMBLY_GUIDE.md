# ASSEMBLY GUIDE — THE HYDROALERT physical build

Build order is chosen so every later step can still reach its fasteners. Read
`MODEL_DIMENSIONS.md` first; all numbers are millimetres.

## Tools

- Fine-tooth saw / craft knife and steel rule
- Drill with 3 mm and 6 mm bits
- Hot-glue gun + PVA wood glue
- Small screwdrivers (PH0/PH1), needle-nose pliers
- Soldering iron (only if you shorten sensor leads)
- Multimeter

## Fasteners

| Size | Use | Qty |
|---|---|---|
| M3 × 10 | Arduino + LCD standoffs into printed mounts | 8 |
| M3 × 12 + nut | barrier bracket to deck, sign posts | 8 |
| M2 × 6 | servo horn to barrier arm | 2 |
| M3 washer | under all wood screws | 16 |
| 3 mm wood screw × 12 | panel base plate, basins | 10 |

## Step 1 — Base (600 × 400 × 12 plywood)

1. Cut `base.stl` profile (or mark it directly) on 12 mm plywood.
2. Rout or chisel the **4 mm locating recess** for the basin: 148 × 338 at (0, −20).
3. Drill the four 6 mm foot holes at (±260, ±160); glue felt pads.
4. Paint or vinyl-wrap the front and side skirt navy (#17479F). The model wraps Z 0 → 22.

## Step 2 — Terrain block (Z 12 → 55)

1. Cut 40 mm XPS (or two 18 mm MDF layers) into the four fields that surround the channel:
   left `x −300…−72`, right `x 72…300`, front strip `y −200…−185`, rear strip `y 145…200`.
2. Glue to the base. The inner faces of these four pieces **are** the channel walls.
3. Line the four channel faces with 2 mm acrylic or waterproof card (the model's
   `Channel_Wall_*` objects) so water cannot wick into the foam.
4. Skin the top with 3 mm MDF/foam board; paint grass green.

## Step 3 — River basin (removable)

1. Fold/bond 2 mm acrylic into a tray: outer **144 × 336 × 35**, walls 2 mm.
2. It drops into the recess and stands ~1 mm proud. Add a folded lip so it can be lifted out.
3. Fill with water tinted with a drop of blue food colouring or use clear water over a
   painted bed. Do **not** rely on the foam deck to be waterproof — the tray is the seal.

## Step 4 — Road and bridge

1. Road slabs: left `x −300…−78`, right `x 78…300`, both `y −40…40`, 7 mm thick, top at Z 62.
2. Bridge deck: 156 × 88 × 7 (`bridge.stl`), resting on two abutments at `x ±70…82`.
3. Paint asphalt #34373C; add white dashes (22 long, 14 gap) and yellow edge lines 3 mm wide.
4. Railing: 7 posts per side at 26 mm pitch, 24 mm tall, two rails. Keep the inner edge at
   `y = ±44` so it never enters the ultrasonic cone.

## Step 5 — Control panel (570 × 190 × 6)

1. Cut the board; hinge it back **6°** on a 6 mm base plate at `y ≈ 170`.
2. Three rear supports at `x −250, 0, +250` (printed or 12 mm ply strips).
3. Mount in this order, left → right: **Arduino** (−228), **LCD** (−58), **LED board** (95),
   **buzzer** (222). All at Z ≈ 114 except the buzzer at 116.
4. Arduino: use `arduino_mount.stl` — its holes are the real Uno pattern, **66.04 × 50.8**,
   Ø3.2. Do not drill by eye.
5. LCD: `lcd_mount.stl` is a 86 × 42 bezel with a 66 × 20 window; the module sits behind it.
6. Print and stick the legend plates (white card, 15 mm tall) on the bottom row at Z 16.

## Step 6 — Servo barrier (the only moving part)

1. Screw `barrier_mount.stl` to the deck at (−95, 53). It is an open-corner cradle:
   back wall + outer wall + top plate, so the blue SG90 stays visible and replaceable.
2. Drop the SG90 in, ears at the top. Output shaft exits the Ø6.3 top bore.
3. Press the horn on, then screw the printed `barrier_arm.stl` to the horn with 2 × M2.
4. Set the arm so that **0° = along the road (open)** and **90° = across the road (closed)**,
   matching `OPEN_ANGLE`/`CLOSED_ANGLE` in the firmware. If it sweeps the wrong way,
   re-seat the horn 90° round rather than editing the code.
5. Check by hand before powering: the arm must clear the road by ~29 mm and must not touch
   the railing at any angle.

## Step 7 — Sensors

**Ultrasonic** — `sensor_holders.stl`, mast half:
1. Screw the foot at (−120, 70); the 100 mm mast carries a 70 mm cantilever.
2. The HC-SR04 screws to the cradle **facing straight down** at (−18, 70), Z ≈ 98.
3. Sight down the cone: it must see open water. Nothing — rail, tree or label — may cross it.

**Water probe** — `sensor_holders.stl`, bracket half:
1. Screw the foot at (67, −110). The reach holds the module at (25, −110).
2. Position the PCB so the **prongs dip ~14 mm** into the water at NORMAL and the connector
   stays above the waterline at DANGER (max water Z 53.2).
3. Slide the clamp to calibrate, then mark the height with a pencil.

## Step 8 — Streetlights and LDR

1. Print `streetlights.stl` **twice**; screw one at (−215, −70) and one at (215, −70).
2. Feed a 3 mm white LED into each lamp head and glue the hood on.
3. Mount the LDR at Z 148 on the **left** pole, facing **away** from the lamp head (−Y).
   Keeping it out of its own lamp's cone is what stops the lights oscillating at dusk.

## Step 9 — Sign

1. Print or laser-cut the 570 × 96 board; vinyl the artwork.
2. Two Ø8 posts at x ±248 drop into the panel top; retain from behind with M3.

## Step 10 — Wiring

Follow the colour convention in `COMPONENT_PLACEMENT.md`:
red = 5 V, black = GND, yellow/white = signals, blue = I²C.

1. Build the panel harness first: a 4-wire bus at Z 40, with drops to each component.
2. Sensor and servo leads run **along the rear bank** (Y > 40) — they never cross the road.
3. The water-probe lead runs in a 10 mm groove cut in the foam under the road and emerges
   at the grommet by the probe foot. One continuous groove, one cable, no surface crossing.
4. Leave a 150 mm service loop at every connector so the panel can be laid flat for repair.

## Step 11 — First power-up

1. **Before** connecting the Arduino, check 5 V and GND with a multimeter at the breadboard.
2. Upload `sketch.ino`, open Serial at 9600. You should see `Probe: …% | Ultrasonic: …% | Gate: CLOSED`.
3. Set `EMPTY_CM`/`FULL_CM` as described in `MODEL_DIMENSIONS.md` §9.
4. Dry-run the barrier: it must start CLOSED (firmware does this in `setup()`), open only
   after 5 continuous safe seconds, and close on DANGER/FAULT.

## What still needs physical fitting

Nothing here has been physically built or test-fitted. Expect to adjust:
- **Servo pocket depth** — SG90 clone cases vary by up to 0.5 mm.
- **LCD window** — if your module's bezel is wider than 80 mm, widen to 88 before printing.
- **Basin tray** — folded acrylic springs back; measure your fold allowance first.
- **Print tolerances** — every hole is nominal (Ø3.4 for M3). Drill or ream as needed.
- **Sensor holder sprue** — the model reports two shells on this part; the sprue may need to
  be thickened to 4 mm after a test print before the two brackets come out as one piece.
