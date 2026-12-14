# MATERIALS AND COST — THE HYDROALERT

**No prices are listed.** This document was produced without access to a verified local
supplier, and inventing market prices would be worse than leaving them out. Fill in the
"unit cost" column from your own quote; quantities and specifications below are real.

## Structure and scenery

| Item | Qty | Purpose | Fabrication | Buy / reuse |
|---|---|---|---|---|
| Plywood 600 × 400 × 12 | 1 | base slab | cut + sand edges | buy (1 sheet offcut) |
| XPS foam 40 mm (or 2 × 18 mm MDF) | ~0.3 m² | terrain block, channel walls | cut 4 fields | buy |
| MDF/foam board 3 mm | ~0.3 m² | grass skin, road base | cut + paint | buy |
| Acrylic 2 mm | ~0.15 m² | river basin tray, channel lining | score + fold or bond | buy |
| Clear acrylic 3 mm | 0.05 m² | LCD window if you don't print the bezel | laser/cut | buy |
| Vinyl or photo paper A3 | 1 | sign face, panel legends | print + laminate | buy |
| Spray/acrylic paint | 5 colours | grass, asphalt, navy, white, yellow | rattle can | buy |
| Felt pads Ø24 | 4 | feet, protects the table | glue | buy |
| Hot glue + PVA | 1 each | assembly | — | buy |
| Matchsticks / toothpicks | ~20 | tree trunks if not printed | — | reuse |

## Printed parts

| Item | Qty | Material | Purpose |
|---|---|---|---|
| `barrier_mount.stl` | 1 | PLA/PETG | SG90 cradle beside the road |
| `barrier_arm.stl` | 1 | PLA | 95 mm swing arm + counterweight |
| `arduino_mount.stl` | 1 | PLA | panel standoffs, real Uno hole pattern |
| `lcd_mount.stl` | 1 | PLA | 86 × 42 bezel, 66 × 20 window |
| `sensor_holders.stl` | 1 | PETG | ultrasonic mast + water-probe bracket |
| `streetlights.stl` | 2 | PLA | pole, curved arm, lamp head |

Estimated filament: **≈ 58 g total** (+ supports). One 1 kg spool covers this project many times over.

## Electronics — all reused from the working prototype

| Item | Qty | Purpose | Notes |
|---|---|---|---|
| Arduino Uno R3 | 1 | controller | **reuse** |
| LCD1602 + I²C backpack (0x27) | 1 | status display | **reuse** |
| HC-SR04 ultrasonic | 1 | water distance | **reuse** |
| Water-level sensor module | 1 | analogue probe A0 | **reuse** |
| SG90 servo | 1 | barrier | **reuse** — the only servo |
| Piezo buzzer | 1 | audible warning | **reuse** |
| 5 mm LED green / yellow / red | 1 each | status | **reuse** |
| 5 mm white LED | 2 | streetlights | **reuse** |
| LDR module | 1 | dusk detection | **reuse** |
| Resistor 330 Ω | 3 | LED current limit | buy (pennies) |
| Resistor 220 Ω | 2 | streetlight LEDs | buy |
| Breadboard 400 pt | 1 | distribution | **reuse** |
| Jumper wires | ~30 | wiring | **reuse** |
| USB cable / 5 V 1 A supply | 1 | power | **reuse** |
| 470 µF electrolytic | 1 | servo brown-out buffer | buy, optional but recommended |

## Cost driver notes

- The largest cost is **plywood + foam + acrylic sheet**, not electronics — every electronic
  part is already owned.
- The design deliberately avoids a second servo, an ESP32, Wi-Fi, RTC, SD card, rain sensor
  or battery. Each would add cost and none is used by the firmware.
- Printing is ~58 g, so the incremental material cost of the plastic is negligible against
  the sheet goods.

## Where to save money

1. Use **recycled cardboard** for the terrain block instead of XPS — paint both faces to stop
   it softening, and keep the acrylic tray as the only water contact.
2. The **sign** can be printed on A3 photo paper and glued to 3 mm foam board instead of
   laser-cut acrylic or a printed plate.
3. The **trees** are low-poly icospheres in the model; real moss/dried flowers from a craft
   shop often look better than printed ones and cost less.
4. Skip the printed `lcd_mount` and cut the 66 × 20 window directly in the panel board.

## Fill in

| Item | Supplier | Unit cost | Qty | Line total |
|---|---|---|---|---|
| | | | | |
| | | | | |
| **Total** | | | | |
