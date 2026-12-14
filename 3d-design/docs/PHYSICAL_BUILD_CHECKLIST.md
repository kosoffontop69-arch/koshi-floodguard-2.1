# PHYSICAL BUILD READINESS CHECKLIST — THE HYDROALERT

Status key: `[ ]` not yet verified. **No item below has been physically
verified yet** — all boxes are intentionally unchecked. CAD measurements and
Wokwi/Arduino compilation are recorded in `MODEL_DIMENSIONS.md` and
`docs/FINAL_ENGINEERING_AUDIT.md`; they are not a substitute for these checks.

## Before fabrication

- [ ] Confirm plywood is 600 × 400 × 12 mm and flat.
- [ ] Confirm acrylic sheet is 2 mm for the removable basin tray (outer
      140 × 330 × 35 CAD; `river_basin.stl` 144 × 336 × 35) and 1.5–2 mm for
      the splash shield.
- [ ] Confirm servo model (SG90 or MG90S) and measure case + ear + horn.
- [ ] Measure the LCD1602 module bezel and I²C backpack depth.
- [ ] Measure the Uno mounting-hole centres (verify against 66.04 × 50.8 mm).
- [ ] Confirm HC-SR04 PCB size (≈45 × 20 mm), transducer diameter and header
      position.
- [ ] Confirm water-level sensor PCB thickness/width and prong length.
- [ ] Verify every STL scale in the slicer is 100 % / millimetres (base
      should read 600 mm wide).

## After printing

- [ ] Test M3 screw holes (Ø3.4 nominal) with real screws.
- [ ] Fit SG90 into `barrier_mount.stl`; check shaft exits Ø6.3 bore and horn
      seats flat.
- [ ] Fit horn + `barrier_arm.stl` with 2 × M2; check 0°/90° positions and
      90° sweep clearance to rails/trees/labels.
- [ ] Fit Arduino on `arduino_mount.stl` (four holes aligned).
- [ ] Fit LCD in `lcd_mount.stl`; confirm screen window and backpack clear.
- [ ] Slide HC-SR04 into `ultrasonic_holder.stl`; test-fit, ream slot if tight.
- [ ] Slide water sensor PCB into `water_probe_holder.stl`; tighten clamp bolt;
      confirm prong immersion at NORMAL water mark.
- [ ] Check LED bezel/LED mounts and streetlight LED head mounts (2×).
- [ ] Check printed labels/sign legibility from the front viewing angle.

## Before electronics installation

- [ ] Water-tray leak test completed (fill, wait, inspect seams/underside).
- [ ] Tray is removable for cleaning and sits below/level with the deck.
- [ ] Cable groove under the road and grommets are clear; no wire crosses the
      asphalt surface.
- [ ] Splash separation: panel bottom ≥ 25 mm above basin rim (CAD 26.1 mm)
      and splash shield fitted/checked; no exposed connectors below Z 75.
- [ ] Servo supply (5 V ≥1 A) wired with common ground and 470–1000 µF cap;
      no back-feed to Uno 5V pin while USB connected.
- [ ] Every LED has its own 220 Ω series resistor.
- [ ] Barrier sweep clear by hand across 0°–90°.

## Before competition

- [ ] Ultrasonic calibration verified with ruler on the physical build:
      `EMPTY_GAP_MM` and `FULL_GAP_MM` updated in `sketch.ino`.
- [ ] Water-level probe calibrated: `WATER_DRY` and `WATER_FULL`.
- [ ] Test all four states: NORMAL (green/open/silent), CAUTION
      (yellow/open/1 kHz beep), DANGER (red/closed/2 kHz continuous), FAULT
      (red/closed/1.5 kHz beep + "Ultrasonic fault").
- [ ] Test automatic streetlights ON/OFF and dusk hysteresis (hand over LDR).
- [ ] Test five-second continuous safe recovery before barrier reopens.
- [ ] Check buzzer audibility with a passive piezo.
- [ ] Run a full demonstration: boot closed → safe → open → flood → close →
      recede → 5 s recovery → reopen; refill/empty tray as needed.
- [ ] Check LCD contrast/backlight and label visibility under hall lighting.
- [ ] Record a dated test result in `docs/TESTING.md`.

## Not yet verified (explicit)

- Servo pocket/ear/horn fit: **not test-fitted**.
- All STL print tolerances and screw holes: **not test-printed**.
- Water-tray leak tightness: **not leak-tested**.
- Ultrasonic and water-probe calibration constants: **CAD-derived only, not
  physically calibrated**.
- Splash shield effectiveness: **design only, not water-tested**.
- Full physical electronics assembly: **not built**.
