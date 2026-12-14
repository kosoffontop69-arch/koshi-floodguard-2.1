# COMPONENT PLACEMENT AND WIRING MAP

Coordinates are model millimetres, origin at the centre of the base footprint, Z = 0 at the
table, −Y toward the viewer.

## 1. Pin map (must match `sketch.ino`)

| Component | Arduino Uno pin | Wire colour in the model |
|---|---|---|
| Ultrasonic TRIG | D2 | white |
| Ultrasonic ECHO | D3 | green |
| Green LED (NORMAL) | D5 | white |
| Yellow LED (CAUTION) | D6 | yellow |
| Red LED (DANGER / FAULT) | D7 | red |
| Streetlight 1 | D8 | white |
| Streetlight 2 | D9 | white |
| Servo signal | D10 | orange |
| Buzzer | D11 | yellow |
| Water-level signal | A0 | green |
| LDR output | A1 | yellow |
| LCD SDA | A4 | blue |
| LCD SCL | A5 | yellow |
| 5 V | 5V | red |
| GND | GND (common) | black |

LCD I²C address: **0x27**. No other sensors exist in this build.

## 2. Power budget — read this before wiring

The SG90 draws ~700 mA when it stalls against the arm. The Uno's 5 V pin is fed from USB and
cannot supply that comfortably; the classic symptom is the LCD resetting the instant the
barrier moves.

- Feed the servo from a **separate 5 V 1 A supply**, with a common ground to the Uno.
- Or fit a **470 µF electrolytic** across 5 V/GND close to the servo connector.
- Never power the servo from the 3.3 V pin.

## 3. Panel layout (front face, X across, Z up)

```
 ┌──────────────────────────────────────────────────────────────┐
 │  ARDUINO UNO CONTROL PANEL                       (blue band)  │
 │                                                               │
 │  ┌──────────┐        ┌──────────┐      ┌─────────┐   (  )     │
 │  │  Arduino │        │   LCD    │      │  LEDs   │  buzzer    │
 │  │  Uno R3  │        │  16 × 2  │      │ G  Y  R │            │
 │  └──────────┘        └──────────┘      └─────────┘            │
 │      │                   │                  │         │       │
 │  ════╪═══════════════════╪══════════════════╪═════════╪═══    │ 4-wire bus @ Z 40
 │                                                               │
 │   [ Arduino Uno ]    [ LCD Display ]   [ Warning LEDs ]       │ legend row @ Z 16
 └──────────────────────────────────────────────────────────────┘
```

| Part | Centre X | Centre Z | Mounting |
|---|---|---|---|
| Arduino Uno R3 | −228 | 114 | 4 × M3, pattern 66.04 × 50.8 |
| LCD1602 | −58 | 114 | 4 × M3 in bezel |
| LED board | 95 | 114 | 4 × M3 |
| Buzzer | 222 | 116 | 2 pins + glue |
| Bus | — | 40 | 3 mm clips |

## 4. Off-panel positions

| Item | X | Y | Z | Faces |
|---|---|---|---|---|
| Servo shaft | −95 | 53 | 92 | vertical, arm sweeps 0°→90° |
| Ultrasonic | −18 | 70 | ~98 | straight down at the water |
| Water probe | 25 | −110 | 68 → 99 | vertical in the channel |
| Streetlight L | −215 | −70 | 55 → 225 | arm reaches +Y over the road |
| Streetlight R | 215 | −70 | 55 → 225 | arm reaches +Y over the road |
| LDR | −215 | −75 | 148 | away from its own lamp (−Y) |

## 5. Cable routing rules used in the model

1. **Nothing crosses the road on the surface.** The road spans the full 600 mm width, so a
   cable that ran left-to-right would have to be buried or taped over the asphalt.
2. Servo, ultrasonic and LDR leads are grouped into runs **along the rear bank** (Y > 40),
   where they can be stapled or clipped out of the servo's sweep.
3. The **water probe** lead enters a 10 mm groove cut in the foam under the road and emerges
   at the grommet next to the probe foot. It never appears on the road surface.
4. Panel drops meet a 4-wire bus at Z 40; the bus exits the panel's right edge and turns down
   to the deck. This keeps every wire out of the label row.
5. Leave service loops at the panel, the servo and both sensor feet — you will unplug them.

## 6. Things that must stay clear

| Zone | Why |
|---|---|
| Cone below HC-SR04 (−40…+4 X, 60…80 Y) | anything in it reads as water |
| Arm sweep radius 95 around (−95, 53) at Z 92 | the arm swings through it |
| 20 mm around the probe prongs | probes need free water, not a rock |
| Panel bottom edge | electronics must stay 7.8 mm above max water |
| LDR face | keep it out of the streetlight's cone, or dusk detection oscillates |

## 7. State table (firmware behaviour, not simulation)

| State | Water % | Green | Yellow | Red | Barrier | LCD line 2 |
|---|---|---|---|---|---|---|
| NORMAL | < 50 | on | off | off | open | `NORMAL \| OPEN` |
| CAUTION | 50–74 | off | on | off | open | `CAUTION \| OPEN` |
| DANGER | ≥ 75 | off | off | on | **closed** | `DANGER \| CLOSED` |
| FAULT | ultrasonic −1 | off | off | on | **closed** | `FAULT \| CLOSED` |

Re-opening requires **5 continuous seconds** at ≤ 65 % (`RECOVERY_MS`, `REOPEN_LEVEL`).
The 3D model's four status renders follow this table exactly.
