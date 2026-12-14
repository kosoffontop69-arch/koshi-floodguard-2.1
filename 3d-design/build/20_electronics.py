# 20_electronics.py - panel, Arduino Uno R3, LCD1602+I2C, HC-SR04, water probe,
#                     SG90, LDR, LEDs, buzzer, streetlights, wiring
import bpy, bmesh, math, os
from mathutils import Vector
exec(compile(open(r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\00_config.py').read(),
             '00_config.py', 'exec'))
S = 0.001
def mm(v): return v*S
DECK = 55.0
PANEL_Y, PANEL_T = 170.0, 6.0
PANEL_W, PANEL_H = 570.0, 190.0
TILT = math.radians(-6.0)
PIVOT_Y, PIVOT_Z = PANEL_Y + PANEL_T, DECK + 6.0
F = -PANEL_T                      # panel front plane (local y)

def attach(objs, parent):
    for o in objs:
        o.parent = parent
        o.matrix_parent_inverse.identity()
    return objs

def build_panel_pivot():
    piv = bpy.data.objects.new('ControlPanel_Pivot', None)
    coll('ELECTRONICS').objects.link(piv)
    piv.location = (0, mm(PIVOT_Y), mm(PIVOT_Z))
    piv.rotation_euler = (TILT, 0, 0)
    piv.empty_display_type = 'PLAIN_AXES'; piv.empty_display_size = 0.04
    return piv

def build_panel(piv):
    parts = []
    parts.append(box('ControlPanel_Board', -PANEL_W/2, PANEL_W/2, F, 0, 0, PANEL_H,
                     MAT['Sign_White'], 'ELECTRONICS', bevel=1.2))
    parts.append(box('ControlPanel_BaseBand', -PANEL_W/2, PANEL_W/2, F-0.4, F, 164, 190,
                     MAT['Sign_Blue'], 'ELECTRONICS'))
    # tilted rear supports, built in panel-local space so they follow the 6 deg tilt
    for sx in (-250, 0, 250):
        parts.append(box(f'ControlPanel_Support_{sx}', sx-12, sx+12, 0, 4, -6, 176,
                         MAT['Plywood_Edge'], 'ELECTRONICS', bevel=0.6))
    attach(parts, piv)
    box('ControlPanel_BasePlate', -PANEL_W/2-8, PANEL_W/2+8, PANEL_Y-6, PANEL_Y+30,
        DECK, DECK+6, MAT['Plywood_Edge'], 'ELECTRONICS', bevel=1.0)
    t, w, h = text3d('Panel_Title', 'ARDUINO  UNO   CONTROL   PANEL', 8.0,
                     MAT['Label_Plate'], 'ELECTRONICS', (0, F-0.8, 177),
                     align='CENTER', extrude=0.35, bold=True)
    attach([t], piv)
    return piv

# ---------------------------------------------------------------- ARDUINO UNO R3
def build_arduino(piv, cx=-228.0, cz=114.0, standoff=9.0):
    W, H = 68.58, 53.34
    x0, x1 = cx-W/2, cx+W/2
    z0, z1 = cz-H/2, cz+H/2
    yb0 = F-standoff-1.6
    yb1 = F-standoff
    parts = []
    parts.append(box('Arduino_Uno_R3_PCB', x0, x1, yb0, yb1, z0, z1,
                     MAT['PCB_Teal'], 'ELECTRONICS', bevel=0.5))
    for sx in (-1, 1):
        for sz in (-1, 1):
            px, pz = cx+sx*33.02, cz+sz*25.4
            parts.append(cyl_z(f'Arduino_Standoff_{sx}_{sz}', px, pz, F-standoff, F, 2.9,
                               MAT['Plastic_Grey'], 'ELECTRONICS', seg=12))
            parts.append(cyl_z(f'Arduino_Screw_{sx}_{sz}', px, pz, yb1, yb1+0.5, 1.6,
                               MAT['Metal_Silver'], 'ELECTRONICS', seg=10))
    for nm, zz, n in (('Digital', z1-4.5, 10), ('Power_Analog', z0+4.5, 8)):
        parts.append(box(f'Arduino_Header_{nm}', x0+6, x1-6, yb0-2.5, yb0, zz-2.5, zz+2.5,
                         MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.3))
        for i in range(n):
            px = x0 + 9 + i*2.54
            parts.append(box(f'Arduino_Pin_{nm}_{i}', px-0.64, px+0.64, yb0-3.4, yb0-2.5,
                             zz-0.64, zz+0.64, MAT['Metal_Gold'], 'ELECTRONICS'))
    parts.append(box('Arduino_ATmega328P', cx-17.75, cx+17.75, yb0-4.2, yb0, z0+14, z0+28,
                     MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.6))
    parts.append(box('Arduino_USB_B_Connector', x0-0.2, x0+13, yb0-7.5, yb0, z1-21, z1-5,
                     MAT['Metal_Silver'], 'ELECTRONICS', bevel=0.8))
    parts.append(box('Arduino_DC_Barrel_Jack', x0-0.2, x0+12, yb0-8.5, yb0, z0+6, z0+20,
                     MAT['Plastic_Black'], 'ELECTRONICS', bevel=1.0))
    parts.append(box('Arduino_USB_Shell', x0-0.2, x0+13.2, yb0-7.7, yb0-7.0, z1-21, z1-5,
                     MAT['Plastic_Grey'], 'ELECTRONICS'))
    parts.append(box('Arduino_Reset_Button', x1-17, x1-11, yb0-3.2, yb0, z1-30, z1-24,
                     MAT['Ceramic'], 'ELECTRONICS', bevel=0.6))
    parts.append(box('Arduino_Crystal_16MHz', cx+2, cx+13, yb0-4.2, yb0, z0+6, z0+10.5,
                     MAT['Metal_Silver'], 'ELECTRONICS', bevel=1.0))
    parts.append(box('Arduino_ICSP_Header', cx+21, cx+29, yb0-2.6, yb0, z0+8, z0+14,
                     MAT['Plastic_Black'], 'ELECTRONICS'))
    for nm, txt, px, pz, hh in (('Silk_Digital', 'DIGITAL (PWM~)', cx-2, z1-12, 2.4),
                                ('Silk_Analog', 'ANALOG IN', cx-9, z0+11.5, 2.4),
                                ('Silk_Logo', 'ARDUINO UNO', cx+9, cz-3, 3.8)):
        t, w, hh2 = text3d('Arduino_'+nm, txt, hh, MAT['Label_Plate'], 'ELECTRONICS',
                           (px, yb0-0.2, pz), align='CENTER', extrude=0.05, bold=True)
        parts.append(t)
    attach(parts, piv)
    return parts

# ---------------------------------------------------------------- LCD 1602 + I2C
LCD_STATES = {
    'NORMAL':  ('Water:  32%', 'NORMAL | OPEN'),
    'CAUTION': ('Water:  61%', 'CAUTION | OPEN'),
    'DANGER':  ('Water:  82%', 'DANGER | CLOSED'),
    'FAULT':   ('Ultrasonic fault', 'FAULT | CLOSED'),
}
LCD_OBJS = {}
def build_lcd(piv, cx=-58.0, cz=114.0):
    W, H = 80.0, 36.0
    x0, x1 = cx-W/2, cx+W/2
    z0, z1 = cz-H/2, cz+H/2
    y_pcb0, y_pcb1 = F-7.6, F-6.0
    parts = []
    parts.append(box('LCD1602_PCB', x0, x1, y_pcb0, y_pcb1, z0, z1,
                     MAT['PCB_Blue'], 'ELECTRONICS', bevel=0.5))
    for sx in (-1,1):
        for sz in (-1,1):
            px, pz = cx+sx*36.5, cz+sz*15.5
            parts.append(cyl_z(f'LCD_Standoff_{sx}_{sz}', px, pz, F-1.6, F, 3.2,
                               MAT['Metal_Silver'], 'ELECTRONICS', seg=12))
            parts.append(cyl_z(f'LCD_Screw_{sx}_{sz}', px, pz, y_pcb1, y_pcb1+0.5, 1.7,
                               MAT['Metal_Silver'], 'ELECTRONICS', seg=10))
    by0, by1 = y_pcb0-1.8, y_pcb0
    parts.append(box('LCD_Bezel_Top',  x0+2, x1-2, by0, by1, cz+9, cz+13, MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.5))
    parts.append(box('LCD_Bezel_Bot',  x0+2, x1-2, by0, by1, cz-13, cz-9, MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.5))
    parts.append(box('LCD_Bezel_Left', x0+2, x0+8, by0, by1, cz-13, cz+13, MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.5))
    parts.append(box('LCD_Bezel_Right',x1-8, x1-2, by0, by1, cz-13, cz+13, MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.5))
    parts.append(box('LCD_Backlight', x0+8, x1-8, by0-0.6, by0, cz-9, cz+9,
                     MAT['LCD_Backlight'], 'ELECTRONICS'))
    parts.append(box('LCD_Glass', x0+8, x1-8, by0-1.0, by0-0.6, cz-9, cz+9,
                     MAT['LCD_Glass'], 'ELECTRONICS'))
    parts.append(box('LCD_I2C_Backpack', cx-21, cx+21, y_pcb1, y_pcb1+1.6, cz-10, cz+10,
                     MAT['PCB_Blue'], 'ELECTRONICS', bevel=0.4))
    parts.append(box('LCD_I2C_PCF8574', cx-8, cx+8, y_pcb1+1.6, y_pcb1+2.4, cz-4, cz+4,
                     MAT['Plastic_Black'], 'ELECTRONICS'))
    parts.append(box('LCD_I2C_Header', cx-5.2, cx+5.2, y_pcb1+1.6, y_pcb1+4.2, cz-9.8, cz-6.4,
                     MAT['Plastic_Black'], 'ELECTRONICS'))
    parts.append(cyl_axis('LCD_I2C_Trimpot', (cx+15, y_pcb1+1.6, cz), (cx+15, y_pcb1+3.4, cz),
                          2.4, MAT['Wire_Blue'], 'ELECTRONICS', seg=14))
    attach(parts, piv)
    ty = by0-1.1
    for state, (l1, l2) in LCD_STATES.items():
        objs = []
        for i, (txt, zz) in enumerate(((l1, cz+4.6), (l2, cz-4.6))):
            t, w, hh = text3d(f'LCD_Text_{state}_L{i+1}', txt, 5.2, MAT['LCD_Text'],
                              'STATE', (0, ty, zz), align='LEFT', extrude=0.12, bold=True,
                              spacing=0.99)
            t.location.x = mm(cx-31.5)
            objs.append(t)
        attach(objs, piv)
        for o in objs:
            o['state'] = state
        LCD_OBJS[state] = objs
    return parts

# ---------------------------------------------------------------- WARNING LEDs
LED_OBJS = {}
def build_leds(piv, cx=95.0, cz=114.0):
    W, H = 110.0, 54.0
    x0, x1 = cx-W/2, cx+W/2
    z0, z1 = cz-H/2, cz+H/2
    parts = []
    parts.append(box('LED_Panel_Board', x0, x1, F-4.0, F-2.4, z0, z1,
                     MAT['PCB_Blue'], 'ELECTRONICS', bevel=0.6))
    for sx in (-1,1):
        for sz in (-1,1):
            parts.append(cyl_z(f'LED_Board_Screw_{sx}_{sz}', cx+sx*48, cz+sz*22,
                               F-4.0, F-2.6, 1.6, MAT['Metal_Silver'], 'ELECTRONICS', seg=10))
    spec = [('Green','NORMAL',-36, 'LED_Green_On'),
            ('Yellow','CAUTION',0, 'LED_Yellow_On'),
            ('Red','DANGER',36, 'LED_Red_On')]
    for col, role, dx, on_mat in spec:
        bx = cx+dx
        parts.append(box(f'LED_{col}_Bezel', bx-9, bx+9, F-5.4, F-4.0,
                         cz+4, cz+22, MAT['Plastic_Black'], 'ELECTRONICS', bevel=0.8))
        parts.append(cyl_axis(f'LED_{col}_Ferrule', (bx, F-5.4, cz+13), (bx, F-6.6, cz+13),
                              4.6, MAT['Metal_Silver'], 'ELECTRONICS', seg=20))
        ob = cyl_axis(f'LED_{col}_Lens', (bx, F-6.2, cz+13), (bx, F-8.6, cz+13),
                      2.6, MAT[on_mat], 'LEDS', seg=20)
        ob['role'] = role
        LED_OBJS[role] = ob
        parts.append(ob)
        parts.append(cyl_axis(f'LED_{col}_Resistor', (bx-1.9, F-4.3, cz-12), (bx-1.9, F-4.3, cz-3),
                              1.5, MAT['Ceramic'], 'ELECTRONICS', seg=10))
        label_plate(f'LED_Label_{col}', f'{col.upper()}', bx, F-0.6, cz-9, 32, 9,
                    c='SIGNAGE', txt_h=3.6, thick=0.8, parent=piv)
        label_plate(f'LED_Label_{col}_Role', role, bx, F-0.6, cz-17, 32, 7,
                    c='SIGNAGE', txt_h=2.8, thick=0.8, parent=piv)
    attach(parts, piv)
    t, w, h = text3d('LED_Board_Title', 'WARNING  LEDS', 5.0, MAT['Label_Plate'],
                     'ELECTRONICS', (cx, F-2.2, z1-4.5), align='CENTER',
                     extrude=0.05, bold=True)
    attach([t], piv)
    return parts

# ---------------------------------------------------------------- BUZZER
def build_buzzer(piv, cx=222.0, cz=116.0):
    parts = []
    parts.append(cyl_axis('Buzzer_Body', (cx, F, cz), (cx, F-11, cz), 15.0,
                          MAT['Buzzer_Black'], 'ELECTRONICS', seg=32))
    parts.append(cyl_axis('Buzzer_Face', (cx, F-11, cz), (cx, F-11.9, cz), 13.0,
                          MAT['Buzzer_Hole'], 'ELECTRONICS', seg=32))
    parts.append(cyl_axis('Buzzer_Opening', (cx, F-11.9, cz), (cx, F-12.2, cz), 3.6,
                          MAT['Buzzer_Hole'], 'ELECTRONICS', seg=20))
    for sx in (-2.54, 2.54):
        parts.append(cyl_axis(f'Buzzer_Pin_{sx}', (cx+sx, F, cz-13),
                              (cx+sx, F-1.8, cz-13), 0.5, MAT['Metal_Gold'],
                              'ELECTRONICS', seg=8))
    label_plate('Buzzer_Label', 'BUZZER', cx, F-0.6, cz-26, 60, 12, txt_h=4.4, parent=piv)
    attach(parts, piv)
    return parts

# ---------------------------------------------------------------- LDR MODULE
def build_ldr(pole_x=-215.0, pole_y=-70.0, mz=148.0):
    parts = []
    yp0, yp1 = pole_y-6.6, pole_y-5.1          # in front of the 4.2 mm pole
    parts.append(box('LDR_Module_PCB', pole_x-16, pole_x+16, yp0, yp1, mz-9, mz+9,
                     MAT['PCB_Blue'], 'SENSORS', bevel=0.4))
    parts.append(cyl_axis('LDR_PhotoCell', (pole_x, yp0, mz), (pole_x, yp0-2.4, mz),
                          2.8, MAT['LDR_Face'], 'SENSORS', seg=20))
    parts.append(cyl_axis('LDR_PhotoCell_Face', (pole_x, yp0-2.4, mz), (pole_x, yp0-2.8, mz),
                          2.0, MAT['Ceramic'], 'SENSORS', seg=16))
    parts.append(cyl_axis('LDR_Resistor', (pole_x+7, yp0-0.8, mz-5), (pole_x+7, yp0-0.8, mz+5),
                          1.4, MAT['Ceramic'], 'SENSORS', seg=10))
    parts.append(box('LDR_Header', pole_x-6, pole_x+6, yp1, yp1+1.8, mz-14, mz-9,
                     MAT['Plastic_Black'], 'SENSORS'))
    parts.append(box('LDR_Pole_Clamp', pole_x-4, pole_x+8, yp1, pole_y+6, mz-13, mz-7,
                     MAT['Plastic_Dark'], 'SENSORS', bevel=0.6))
    label_plate('LDR_Label', 'LDR (Light Sensor)', pole_x, yp0-1.0, mz-20, 62, 11, txt_h=3.6)
    parts.append(cyl_axis('LDR_Label_Bracket', (pole_x, pole_y-3.0, mz-13),
                          (pole_x, yp0-1.0, mz-15.5), 1.0, MAT['Plastic_Dark'],
                          'SENSORS', seg=8))
    return parts

# ---------------------------------------------------------------- STREETLIGHTS
def build_streetlight(side):
    x = -215.0 if side == 'Left' else 215.0
    y = -70.0
    z0 = DECK
    top = z0 + 170.0
    nm = f'Streetlight_{side}'
    parts = []
    parts.append(cyl_z(nm+'_Base', x, y, z0, z0+6, 22, MAT['Concrete_Dark'], 'STREETLIGHTS', seg=24))
    parts.append(cyl_z(nm+'_BaseCap', x, y, z0+6, z0+10, 15, MAT['Plastic_Black'], 'STREETLIGHTS', seg=20))
    parts.append(cyl_axis(nm+'_Pole', (x, y, z0+8), (x, y, top), 4.2, MAT['Plastic_Black'],
                          'STREETLIGHTS', seg=16, r1=3.2))
    arm_pts = [(x, y, top-6), (x, y+16, top+5), (x, y+36, top+11), (x, y+52, top+9)]
    parts.append(tube(nm+'_Arm', arm_pts, 3.2, MAT['Plastic_Black'], 'STREETLIGHTS', seg=8))
    hy = y+52
    parts.append(box(nm+'_LampHousing', x-11, x+11, hy-9, hy+9, top+5, top+14,
                     MAT['Plastic_Black'], 'STREETLIGHTS', bevel=1.6))
    parts.append(box(nm+'_Lamp_Hood', x-12, x+12, hy-10, hy+10, top+14, top+17,
                     MAT['Plastic_Dark'], 'STREETLIGHTS', bevel=1.2))
    lamp = box(nm+'_LED_Panel', x-8, x+8, hy-7, hy+7, top+3.2, top+5.0,
               MAT['Lamp_White_On'], 'STREETLIGHTS')
    lamp['role'] = 'street'
    parts.append(lamp)
    parts.append(tube(nm+'_Cable', [(x+5, y, z0+12), (x+13, y, z0+3), (x+42, y, z0+1.5)],
                      1.1, MAT['Wire_Black'], 'STREETLIGHTS', seg=6))
    return parts, lamp

# ---------------------------------------------------------------- HC-SR04
def build_ultrasonic():
    parts = []
    mx, my = -120.0, 70.0
    z0 = DECK
    mast_top = 104.0
    parts.append(cyl_z('Ultrasonic_Mast_Base', mx, my, z0, z0+5, 16, MAT['Concrete_Dark'],
                       'SENSORS', seg=20))
    parts.append(cyl_axis('Ultrasonic_Mast', (mx, my, z0+4), (mx, my, mast_top), 3.0,
                          MAT['Plastic_Grey'], 'SENSORS', seg=14))
    ax = -18.0
    parts.append(tube('Ultrasonic_Arm', [(mx, my, mast_top-2), (mx+30, my, mast_top+2),
                                        (ax+10, my, mast_top+2), (ax+2, my, mast_top)],
                      2.6, MAT['Plastic_Grey'], 'SENSORS', seg=8))
    sz0 = mast_top-6.0
    parts.append(box('HC_SR04_PCB', ax-22.5, ax+22.5, my-10, my+10, sz0, sz0+1.6,
                     MAT['PCB_Blue'], 'SENSORS', bevel=0.4))
    for s, nm in ((-1,'T1'), (1,'T2')):
        parts.append(cyl_z(f'HC_SR04_Transducer_{nm}', ax+s*13, my, sz0-11, sz0,
                           8.0, MAT['Metal_Silver'], 'SENSORS', seg=28))
        parts.append(cyl_z(f'HC_SR04_Transducer_{nm}_Face', ax+s*13, my, sz0-11.6, sz0-11,
                           6.4, MAT['Plastic_Black'], 'SENSORS', seg=28))
    parts.append(box('HC_SR04_Crystal', ax-4, ax+4, my-3, my+3, sz0+1.6, sz0+2.8,
                     MAT['Ceramic'], 'SENSORS'))
    for i, lbl in enumerate(('VCC','TRIG','ECHO','GND')):
        px = ax-3.81+i*2.54
        parts.append(box(f'HC_SR04_Pin_{lbl}', px-0.64, px+0.64, my+10, my+13, sz0, sz0+1.6,
                         MAT['Metal_Gold'], 'SENSORS'))
    parts.append(box('HC_SR04_Mount_Clamp', ax-6, ax+6, my-12, my+12, sz0+1.6, sz0+5,
                     MAT['Plastic_Dark'], 'SENSORS', bevel=0.8))
    label_plate('Ultrasonic_Label', 'Ultrasonic Sensor', mx, my-6.0, 118, 96, 12, txt_h=3.8)
    parts.append(box('Ultrasonic_Label_Bracket', mx-1, mx+1, my-6.0, my-2.6, 104, 112,
                     MAT['Plastic_Dark'], 'SENSORS'))
    return parts

# ---------------------------------------------------------------- WATER LEVEL PROBE
def build_water_probe():
    parts = []
    px, py = 25.0, -110.0
    board_z = 68.0
    parts.append(box('WaterProbe_Bracket_Plate', 60, 74, py-14, py+14, DECK, DECK+4,
                     MAT['Plastic_Dark'], 'SENSORS', bevel=0.8))
    parts.append(cyl_axis('WaterProbe_Bracket_Arm', (67, py, DECK+4), (67, py, DECK+20),
                          2.6, MAT['Plastic_Grey'], 'SENSORS', seg=12))
    parts.append(tube('WaterProbe_Bracket_Reach', [(67, py, DECK+20), (px+18, py, board_z+4),
                                                  (px+7, py, board_z+2)], 2.8,
                      MAT['Plastic_Grey'], 'SENSORS', seg=8))
    parts.append(box('Water_Level_Probe_PCB', px-9, px+9, py-2, py+2, board_z, board_z+31,
                     MAT['PCB_Blue'], 'SENSORS', bevel=0.4))
    parts.append(box('WaterProbe_Comparator', px-4, px+4, py-3.0, py-2.0, board_z+18, board_z+24,
                     MAT['Plastic_Black'], 'SENSORS'))
    parts.append(cyl_axis('WaterProbe_Trimpot', (px, py-3.0, board_z+11), (px, py-4.6, board_z+11),
                          2.6, MAT['Wire_Blue'], 'SENSORS', seg=14))
    parts.append(cyl_axis('WaterProbe_Header', (px, py, board_z+31), (px, py, board_z+36),
                          1.6, MAT['Plastic_Black'], 'SENSORS', seg=10))
    for s in (-1, 1):
        parts.append(box(f'WaterProbe_Prong_{s}', px+s*5-1.6, px+s*5+1.6, py-1.2, py+1.2,
                         30, board_z, MAT['Metal_Silver'], 'SENSORS'))
        for zz in range(32, 66, 6):
            parts.append(box(f'WaterProbe_Trace_{s}_{zz}', px+s*5-1.2, px+s*5+1.2,
                             py-1.4, py-1.2, zz, zz+3.4, MAT['Metal_Gold'], 'SENSORS'))
    return parts

# ---------------------------------------------------------------- SERVO
def build_servo():
    parts = []
    sx, sy = -95.0, 53.0
    z0 = DECK + 4
    body_h = 22.8
    parts.append(box('Servo_SG90_Case', sx-11.4, sx+11.4, sy-6.1, sy+6.1, z0, z0+body_h,
                     MAT['Servo_Blue'], 'ROAD_BARRIER', bevel=1.2))
    parts.append(box('Servo_SG90_TopCap', sx-11.4, sx+11.4, sy-6.1, sy+6.1,
                     z0+body_h, z0+body_h+1.6, MAT['Servo_Blue'], 'ROAD_BARRIER', bevel=0.8))
    for s in (-1, 1):
        parts.append(box(f'Servo_SG90_Ear_{s}', sx+s*11.4-1.2, sx+s*11.4+5.2, sy-4.0, sy+4.0,
                         z0+body_h-6, z0+body_h, MAT['Servo_Blue'], 'ROAD_BARRIER', bevel=0.6))
    parts.append(cyl_z('Servo_SG90_Shaft', sx, sy, z0+body_h+1.6, z0+28.0, 2.4,
                       MAT['Horn_White'], 'ROAD_BARRIER', seg=16))
    for i, col in enumerate(('Wire_Orange','Wire_Red','Wire_Black')):
        parts.append(cyl_axis(f'Servo_SG90_Lead_{i}',
                              (sx-11, sy-1.2+i*1.2, z0+9.2),
                              (sx-34, sy-3.4+i*1.2, z0+4.0), 0.35,
                              MAT[col], 'WIRING', seg=6))
    return parts

def build_all():
    piv = build_panel_pivot()
    build_panel(piv)
    build_arduino(piv)
    build_lcd(piv)
    build_leds(piv)
    build_buzzer(piv)
    for fn in (build_ldr, build_ultrasonic, build_water_probe, build_servo):
        fn()
    for s in ('Left','Right'):
        build_streetlight(s)
    # panel captions
    label_plate('Arduino_Label', 'Arduino Uno', -228, F-0.6, 16, 96, 15, txt_h=5.0, parent=piv)
    label_plate('LCD_Label', 'LCD Display 16x2', -58, F-0.6, 16, 96, 15, txt_h=4.6, parent=piv)
    label_plate('LED_Label_Group', 'Warning LEDs   Green / Yellow / Red', 95, F-0.6, 16,
                150, 15, txt_h=4.2, parent=piv)
    print("ELECTRONICS OK, objects:", len(bpy.data.objects))
    return piv

piv = build_all()
