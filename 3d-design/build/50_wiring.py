# 50_wiring.py - organised harness: panel bus + drops, bank runs, sensor leads
import bpy, math, os
from mathutils import Vector
exec(compile(open(r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\00_config.py').read(),
             '00_config.py', 'exec'))
S = 0.001
def mm(v): return v*S
DECK = 55.0
F = -6.0
R_WIRE = 1.05

piv = bpy.data.objects['ControlPanel_Pivot']

def pwire(name, pts, mat_name):
    ob = tube(name, pts, R_WIRE, MAT[mat_name], 'WIRING', seg=8)
    ob.parent = piv
    ob.matrix_parent_inverse.identity()
    return ob

def build_panel_harness():
    made = []
    # horizontal 4-wire bus on the panel face at z=52, below the label row
    colors = ['Wire_Red', 'Wire_Black', 'Wire_Yellow', 'Wire_White']
    for k, c in enumerate(colors):
        y = F - 11.0 - k*2.4
        made.append(pwire(f'Panel_Bus_{k}_{c}', [(-272, y, 40), (-140, y, 40), (0, y, 40),
                                                 (140, y, 40), (272, y, 40)], c))
    # drops: (name, x, z_top, colour index)
    drops = [
        ('LCD_VCC', -64, 96, 0), ('LCD_GND', -61, 96, 1),
        ('LCD_SDA', -58, 96, 2), ('LCD_SCL', -55, 96, 3),
        ('LED_Green_D5', 59, 87, 3), ('LED_Yellow_D6', 95, 87, 2), ('LED_Red_D7', 131, 87, 0),
        ('LED_GND', 70, 87, 1),
        ('Buzzer_D11', 219.5, 103, 2), ('Buzzer_GND', 224.5, 103, 1),
        ('Arduino_5V', -236, 87, 0), ('Arduino_GND', -233, 87, 1),
        ('Arduino_D10_Servo', -230, 87, 2), ('Arduino_D2_Trig', -227, 87, 3),
        ('Arduino_D3_Echo', -224, 87, 5), ('Arduino_A0_Water', -221, 87, 4),
        ('Arduino_A1_LDR', -218, 87, 2),
    ]
    cin = ['Wire_Red','Wire_Black','Wire_Yellow','Wire_White','Wire_Green','Wire_Orange']
    for nm, x, ztop, ci in drops:
        k = ci % 4
        yb = F - 11.0 - k*2.4
        yt = F - 16.0
        made.append(pwire(f'Panel_Drop_{nm}', [(x, yt, ztop), (x, yt, ztop-7),
                                                (x, yb, 44), (x, yb, 40)], cin[ci]))
    # right-edge downturn to the deck
    for k, c in enumerate(colors):
        y = F - 11.0 - k*2.4
        made.append(pwire(f'Panel_Bus_Turn_{k}', [(272, y, 40), (280, y, 34), (280, y, 8),
                                                   (268, y+2, 2)], c))
    print('panel harness wires:', len(made))
    return made

def build_bank_runs():
    made = []
    # --- left bank: servo (D10) + ultrasonic (D2/D3/5V/GND) along the rear bank only
    servo_cols = ['Wire_Orange', 'Wire_Red', 'Wire_Black']
    for i, c in enumerate(servo_cols):
        made.append(tube(f'Cable_Servo_{i}_{c}',
                         [(-129, 49.6+i*1.2, 63), (-136, 56+i*2, 57.5),
                          (-150, 90+i*2, 56.5), (-160, 150+i*2, 56.5),
                          (-176, 166+i*2, 58)], 1.05, MAT[c], 'WIRING', seg=8))
    # ultrasonic: sensor -> arm -> mast -> rear bank -> panel
    mx, my, ax = -120.0, 70.0, -18.0
    sz0 = 98.0
    ucols = ['Wire_Red', 'Wire_Black', 'Wire_Yellow', 'Wire_White']
    for i, c in enumerate(ucols):
        px = ax - 3.81 + i*2.54
        made.append(tube(f'Cable_Ultrasonic_{i}_{c}',
                         [(px, my+12, sz0+0.5), (px, my+7, 105+i*1.5),
                          (mx+8+i*2, my+1, 107+i*1.5), (mx+4+i*2, my-1, 96),
                          (mx+4+i*2, my+2, 62), (mx+6+i*2, my+10, 56.8),
                          (-150, 140+i*2, 56.6), (-176, 164+i*2, 58)],
                         1.05, MAT[c], 'WIRING', seg=8))
    # --- right bank: water probe (A0 / 5V / GND). Runs inside a groove under the road.
    wcols = ['Wire_Red', 'Wire_Black', 'Wire_Blue']
    for i, c in enumerate(wcols):
        made.append(tube(f'Cable_WaterProbe_{i}_{c}',
                         [(25+i*2, -110, 104), (30+i*2, -110, 92), (60+i*2, -112, 84),
                          (72+i*2, -114, 68), (78+i*2, -112, 57.5)],
                         1.05, MAT[c], 'WIRING', seg=8))
    # grommet where the probe cable enters the foam deck (groove continues under the road)
    made.append(box('Cable_Groove_Grommet', 74, 92, -120, -108, DECK-0.2, DECK+2.5,
                    MAT['Plastic_Dark'], 'WIRING', bevel=0.8))
    # --- LDR jumper: short stub at the panel, groove under the deck, up the pole
    lcols = ['Wire_Red', 'Wire_Black', 'Wire_Yellow']
    for i, c in enumerate(lcols):
        made.append(tube(f'Cable_LDR_{i}_{c}',
                         [(-282+i*2, F-1.5, 12), (-286+i*2, 168, 34),
                          (-287+i*2, 176, 55.5)], 0.9, MAT[c], 'WIRING', seg=8))
        made.append(tube(f'Cable_LDR_Pole_{i}_{c}',
                         [(-215+i*2, -73.5, 57.5), (-217+i*2, -75, 92),
                          (-219+i*2, -75.5, 128), (-223+i*2, -75.5, 136)],
                         0.9, MAT[c], 'WIRING', seg=8))
    made.append(box('Cable_LDR_Grommet', -296, -276, 164, 178, DECK-0.2, DECK+2.2,
                    MAT['Plastic_Dark'], 'WIRING', bevel=0.8))
    print('bank runs:', len(made))
    return made

w1 = build_panel_harness()
w2 = build_bank_runs()
print("WIRING OK")
