# MATERIALS AND COST — THE HYDROALERT (corrected)

**No prices are listed.** Inventing local market prices would be worse than
leaving them out. Fill in the "unit cost" column from your own quote;
quantities and specifications below are real.

## Structure and scenery

| Item | Qty | Purpose | Fabrication | Buy / reuse |
|---|---|---|---|---|
| Plywood 600 × 400 × 12 | 1 | base slab | cut + sand edges | buy (offcut) |
| Plywood/MDF offcut 570 × 32 × 20 | 1 | panel riser plinth | cut + paint | buy/scrap |
| Clear acrylic 1.5–2 mm, 572 × 40 | 1 | lower splash shield | cut, clamp to riser | buy (offcut) |
| XPS foam 40 mm (or 2 × 18 mm MDF) | ~0.3 m² | terrain block, channel walls | cut 4 fields | buy |
| MDF/foam board 3 mm | ~0.3 m² | grass skin, road base | cut + paint | buy |
| Acrylic 2 mm | ~0.15 m² | river basin tray, channel lining | score + fold or bond | buy |
| Vinyl or photo paper A3 | 1 | sign face, panel legends, labels | print + laminate | buy |
| Spray/acrylic paint | 5 colours | grass, asphalt, navy, white, yellow | rattle can | buy |
| Felt pads Ø24 | 4 | feet, protect table | glue | buy |
| Hot glue + PVA | 1 each | assembly | — | buy |
| Craft trees/bushes/flowers/rocks | as needed | landscaping | reuse/scatter | craft shop |

Do **not** 3D-print the 600 × 400 base. Do **not** use unsealed cardboard as
the river basin — the removable acrylic tray provides containment.

## Printed parts (7 printable STL files)

| Item | Qty | Material | Purpose |
|---|---|---|---|
| `barrier_mount.stl` | 1 | PLA/PETG | SG90 cradle beside the road |
| `barrier_arm.stl` | 1 | PLA | 95 mm reach swing arm + counterweight (paint red/white) |
| `arduino_mount.stl` | 1 | PLA | panel standoffs, Uno hole pattern |
| `lcd_mount.stl` | 1 | PLA | 86 × 42 bezel, 66 × 20 window |
| `ultrasonic_holder.stl` | 1 | PETG/PLA | mast + 86 mm arm + HC-SR04 cradle |
| `water_probe_holder.stl` | 1 | PETG/PLA | post + reach arm + clamp for water sensor PCB |
| `streetlights.stl` | 2 | PLA | pole, curved arm, lamp head |

Sheet-goods reference STLs (not printed): `base.stl`, `river_basin.stl`,
`bridge.stl`, `sign.stl`. **Total = 11 STL files.**

Estimated filament: **≈ 55 g total** (+ supports). One 1 kg spool covers this
project many times over. The parametric sources for the two new holders are
in `3d-design/forma/`.

## Electronics — all reused from the working prototype

| Item | Qty | Purpose | Notes |
|---|---|---|---|
| Arduino Uno R3 | 1 | controller | **reuse** |
| LCD1602 + I²C backpack (0x27) | 1 | status display | **reuse** |
| HC-SR04 ultrasonic | 1 | water distance | **reuse** |
| Water-level sensor module | 1 | analogue probe A0 | **reuse** |
| SG90 / MG90S servo | 1 | barrier | **reuse** — the only servo |
| Passive piezo buzzer | 1 | audible warning | **reuse** |
| 5 mm LED green / yellow / red | 1 each | status | **reuse** |
| 5 mm white LED | 2 | streetlights | **reuse** |
| LDR module | 1 | dusk detection | **reuse** |
| Resistor 220 Ω | 5+ | one per LED (3 status + 2 streetlights) | buy (pennies) |
| Breadboard 400 pt | 1 | distribution | **reuse** |
| Jumper wires | ~30 | wiring | **reuse** |
| USB cable | 1 | Uno power/programming | **reuse** |
| Regulated 5 V ≥1 A supply | 1 | separate servo power | **buy/reuse** |
| 470–1000 µF electrolytic | 1 | servo brown-out buffer | buy, recommended |

## Cost driver notes

- The largest cost is **plywood + foam + acrylic sheet**, not electronics —
  every electronic part is already owned.
- The design deliberately avoids a second servo, an ESP32, Wi-Fi, RTC, SD
  card, rain sensor or battery. Each would add cost and none is used by the
  firmware.
- The servo supply and capacitor are an electrical reliability requirement,
  not a decorative extra: a loaded SG90 can draw ~0.7 A and brown out the Uno.

## Where to save money

1. Use **recycled cardboard** for the terrain block instead of XPS — paint
   both faces to stop it softening, and keep the acrylic tray as the only
   water contact.
2. The **sign** can be printed on A3 photo paper and glued to 3 mm foam board
   instead of laser-cut acrylic.
3. Real craft moss/flowers often look better than printed ones and cost less.
4. Skip the printed `lcd_mount` and cut the 66 × 20 window directly in the
   panel board.

## Fill in

| Item | Supplier | Unit cost | Qty | Line total |
|---|---|---|---|---|
| | | | | |
| | | | | |
| **Total** | | | | |
