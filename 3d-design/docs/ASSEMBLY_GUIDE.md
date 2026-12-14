# ASSEMBLY GUIDE — THE HYDROALERT physical build (corrected)

Build order keeps every later fastener reachable. Read `MODEL_DIMENSIONS.md`
first; all numbers are millimetres. **Nothing in this guide has been physically
built, printed or leak-tested yet** — see `PHYSICAL_BUILD_CHECKLIST.md`.

## Tools and fasteners

- Fine-tooth saw / craft knife and steel rule; drill with 3, 6 and 8 mm bits
- Hot-glue gun + PVA wood glue; small screwdrivers (PH0/PH1); pliers
- Soldering iron (only if shortening leads); multimeter

| Size | Use | Qty |
|---|---|---:|
| M3 × 10 | Arduino + LCD standoffs into panel | 8 |
| M3 × 12 + nut | panel riser/base, barrier bracket, feet | 12 |
| M2 × 6 | servo horn to barrier arm | 2 |
| M2 / M2.5 | sensor clamp bolts (optional) | 2 |
| 3 mm wood screw × 12 | panel shelf, basin stops | 10 |

## Step 1 — Base (600 × 400 × 12 plywood)

1. Cut the base to 600 × 400 mm; sand edges.
2. Cut the 140 × 330 channel opening (or recess the basin seat) so the
   removable acrylic tray drops in at x −70…+70, y −185…+145.
3. Drill four 6 mm foot holes at (±260, ±160); glue felt pads (they protrude
   3 mm below the plywood, as in the model).
4. Wrap or paint the front and side skirt navy (`#17479F`), Z 0 → 22.

## Step 2 — Terrain block (Z 12 → 55)

1. Cut 40 mm XPS (or two 18 mm MDF layers) into the four fields around the
   channel: left x −300…−72, right x 72…300, front strip y −200…−185, rear
   strip y 145…200.
2. Glue to the base; the four inner faces form the channel walls.
3. Line the channel faces with 2 mm acrylic or sealed waterproof liner so
   water cannot wick into the foam.
4. Skin the top with 3 mm board and paint grass green (`#4E9A3E`); add the
   darker soil bank strip along both channel edges.

## Step 3 — River basin (removable)

1. Bond or fold 2 mm acrylic into a tray; the model liner is 140 × 330 × 35
   (interior ≈136 × 326); the sheet reference STL `river_basin.stl` is
   144 × 336 × 35.
2. It must lift out for cleaning — add a folded lip/tab at the front and keep
   the surrounding deck clear.
3. **Leak-test the tray with water before installing any electronics.**
4. Do not rely on the foam or cardboard for waterproofing. The tray is the
   only water container. The river bed sits at Z 20–21.2 and the rim at 55.

## Step 4 — Road and fixed bridge

1. Road slabs: left x −300…−78, right x 78…300, y −40…40, 7 mm thick, top at
   Z 62.
2. Bridge deck: fixed 156 × 84 × 7 (`bridge.stl`, model deck y −42…42)
   resting on two abutments at x ±70…82. **The bridge does not move.**
3. Paint asphalt `#34373C`; add white centre dashes (22 long, 14 gap), yellow
   edge lines 3 mm wide — including across the bridge deck.
4. Bridge railing: 7 posts per side, 24 mm tall, inner edge at y = ±44.
5. Add the red/white `ROAD SAFETY BARRIER` label post on the front-left bank
   at (−125, −62), plate centre Z 82.

## Step 5 — Raised control panel (570 × 190 × 6, 20 mm raised)

1. Build the **riser plinth** under the panel shelf: 570 × 32 × 20 at
   y 166…198, Z 55 → 75 (painted plywood/MDF), with the navy front band at
   Z 58 → 72.
2. Mount the 586 × 36 shelf (base plate) on top at Z 75 → 81.
3. Fix the **clear acrylic splash shield** (1.2–2 mm, 572 wide, Z 68 → 106)
   at y ≈ 164.5, just in front of the riser. This keeps the panel bottom at
   Z 81.1 — **26 mm above the basin rim and 31 mm above the DANGER wave crest**.
   Route no exposed connectors below Z 75 in front of the riser.
4. Hinge the panel board back 6° from the pivot at Y 176, Z 81; three rear
   supports at x −250, 0, +250.
5. Mount left → right: **Arduino** (−228), **LCD** (−58), **LED board** (95),
   **buzzer** (222), all at local Z ≈ 114 (buzzer 116).
6. Arduino: use `arduino_mount.stl` with the true mounting pattern
   **66.04 × 50.8**, Ø3.2 clearance; standoffs go between the panel and PCB.
7. LCD: `lcd_mount.stl` is an 86 × 42 bezel with a 66 × 20 window; check your
   module's bezel width and the I²C backpack clearance before final assembly.
8. Print and stick the legend plates: **ARDUINO UNO, LCD DISPLAY 16x2,
   STATUS LEDS, BUZZER** along the bottom row, and **GREEN - NORMAL,
   YELLOW - CAUTION, RED - DANGER / FAULT** under the LEDs.

## Step 6 — Servo barrier (the only moving part, one servo)

1. Screw `barrier_mount.stl` to the deck at (−95, 53). Open-corner cradle:
   back wall + outer wall + top plate so the SG90 stays visible/replaceable.
2. Drop in the SG90, ears at the top; shaft exits the Ø6.3 bore.
3. Press the horn on; screw the printed `barrier_arm.stl` (110 × 18 × 8) to it
   with 2 × M2. Paint the arm red with white reflective stripes.
4. Set the arm so **0° = along the road (OPEN)** and **90° = across the road
   (CLOSED)**, matching `OPEN_ANGLE`/`CLOSED_ANGLE`. Re-seat the horn 90° if it
   sweeps the wrong way; do not edit the code to fix a mechanical offset.
5. Check by hand before powering: the arm clears the road by **26.8 mm** at
   Z 88.8 and must not touch the railing or labels anywhere in the 90° sweep.
   Feed the servo from a separate regulated 5 V ≥1 A supply with common GND.

## Step 7 — Sensors (two separate printed holders)

**Ultrasonic — `ultrasonic_holder.stl` (150 × 30 × 102, PETG/PLA):**
1. Screw the 30 × 30 foot at (−120, 70); the 86 mm arm carries the cradle to
   the sensor centre (−18, 70).
2. Slide the HC-SR04 PCB (45 × 20 mm) into the 20.5 mm cradle slot, open end
   first; the module faces **straight down** with acoustic face at Z 86.4.
   The transducers hang through the open bottom; nothing crosses the cone.
3. Test-fit the PCB first; ream or file the slot if your module is wider.
   Route its lead along the arm and down the mast to the rear bank.

**Water probe — `water_probe_holder.stl` (84.4 × 30 × 76, PETG/PLA):**
1. Screw the 30 × 30 foot at (60…74, −110). The 62 mm arm reaches the clamp
   at (25, −110).
2. Slide the sensor PCB vertically into the 2.0 mm clamp slot; tighten the
   Ø2.6 clamp-bolt hole with an M2.5 screw and nut. The PCB bottom sits at
   Z 76 and the prongs extend to Z 24, dipping **8 mm** into NORMAL water
   (Z 32) and staying 26 mm above DANGER water.
3. Adjust the clamp height so the connector stays dry, mark it with a pencil,
   and keep the lead entering the deck grommet at (74…92, −120…−108).
4. Only the plated probe prongs should touch water; keep the PCB and connector
   above the waterline.

## Step 8 — Streetlights and LDR

1. Print `streetlights.stl` **twice**; screw one at (−215, −70) and one at
   (215, −70).
2. Fit a white LED in each lamp head; add its 220 Ω resistor in series.
3. Mount the LDR (Z 148) on the **left** pole facing −Y, away from the lamp
   head, so its own lamp cannot cause dusk oscillation.
4. Add the `AUTOMATIC STREETLIGHTS` label on the left pole at Z 100.

## Step 9 — Sign

1. Print or laser-cut the 570 × 96 board; finish the artwork:
   **THE HYDROALERT** (blue/red), *Smart Flood Monitoring & Road Safety
   System*, blue wave motifs and the red warning triangle.
2. Mount at Z 278 → 374 on two Ø8 posts at x ±248, retained from behind.

## Step 10 — Wiring

Follow `COMPONENT_PLACEMENT.md`: red = 5 V, black = GND, yellow/white =
signals, blue = I²C.

1. Build the panel harness first (4-wire bus with drops). Keep it on the
   panel so it rises with the panel.
2. Servo and ultrasonic leads run along the rear bank and rise onto the
   raised shelf at the riser; they never cross the road.
3. Water-probe lead enters the 10 mm groove in the foam under the road and
   emerges at the grommet by the probe foot.
4. Route the LDR lead along the left bank from the shelf edge to the pole —
   not through the terrain.
5. Leave service loops at the shelf, servo and sensor feet; keep all
   connectors above Z 75 in front of the splash shield.

## Step 11 — First power-up and calibration

1. **Before connecting the Arduino**, leak-test the basin; check 5 V and GND
   with a multimeter; check no water is near connectors.
2. Upload `sketch.ino`; open Serial at 9600. You should see startup
   `HYDROALERT / Starting...`, then `Probe: …% | Ultrasonic: …% | Level: …% | Gate: CLOSED`.
3. Measure the real ultrasonic gaps with a ruler from the transducer face to
   dry bed and to the full/rim mark; set `EMPTY_GAP_MM` and `FULL_GAP_MM`
   (initial CAD values 65.2 / 31.4 — see `MODEL_DIMENSIONS.md` §9). Check
   CAUTION/DANGER readings at the water marks.
4. Dry-run the barrier: starts CLOSED, opens after 5 continuous safe seconds,
   closes on DANGER/FAULT. Confirm LED and buzzer patterns for all four states.
5. Confirm the LDR streetlights switch and hysteresis.

## What still needs physical verification

Nothing here has been physically built, printed, poured or water-tested.
Expect to adjust: SG90 pocket/ear tolerances (±0.5 mm), LCD bezel width,
acrylic fold allowance, print hole fit (ream Ø3.4/Ø2.4), ultrasonic cradle
slot and probe clamp slot, and the final ultrasonic `EMPTY_GAP_MM` /
`FULL_GAP_MM` values after ruler measurement.
