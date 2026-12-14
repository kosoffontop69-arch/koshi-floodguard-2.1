# Forma / Sculta parametric sources

These are the parametric mechanical sources for the two sensor holders. They
are written in the Sculta-Pipe language (millimetres, Z up) and were used to
export the replacement STLs:

| Source | Export | Size (mm) | Result |
|---|---|---|---|
| `ultrasonic_holder.sculta` | `../exports/assembly/ultrasonic_holder.stl` | 150 × 30 × 102 | WT=ok, 0 non-manifold edges, 1 shell |
| `water_probe_holder.sculta` | `../exports/assembly/water_probe_holder.stl` | 84.4 × 30 × 76 | WT=ok, 0 non-manifold edges, 1 shell |

Regenerate either STL with the Sculta MCP (`eval` with `out=[…]`) or CLI:

```bash
sculta eval --strict --unit mm --out ../exports/assembly/ultrasonic_holder.stl ultrasonic_holder.sculta
```

Notes:

- Both feet use four Ø3.4 mm holes on a 22 × 22 mm pattern for M3 screws.
- `ultrasonic_holder` has a 20.5 mm clear slot for the 45 × 20 mm HC-SR04 PCB;
  the module slides in from the open end. Test-fit before final printing.
- `water_probe_holder` has a 2.0 mm slot for a 1.6 mm sensor PCB and a Ø2.6 mm
  clamp-bolt hole. It replaces the old two-shell `sensor_holders.stl`, which
  has been removed.
- `parts_all.png` and `parts_mechanical.png` are earlier previews of the
  original ten-part set; they do not show the split holders.
- The remaining eight STLs (barrier_mount, barrier_arm, arduino_mount,
  lcd_mount, streetlights, sign, base, river_basin, bridge) are unchanged from
  the pre-correction exports and were verified watertight with one shell each.
