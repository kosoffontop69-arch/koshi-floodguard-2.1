# 10_structure.py - BASE / TERRAIN / RIVER / ROAD / BRIDGE / BARRIER
import bpy, bmesh, math, os
exec(compile(open(os.path.join(os.path.dirname(os.path.abspath(__file__)) if '__file__' in dir() else '.', '00_config.py')).read()
             if False else open(r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\00_config.py').read(),
             '00_config.py', 'exec'))

# ---- refined parameters (override config where the 400 mm depth forces it) ----
P.update(dict(DECK_Z=55.0, RIVER_Y0=-185.0, RIVER_Y1=145.0, RIVER_DEPTH=35.0,
              RIVER_FLOOR=20.0,
              WATER_NORMAL=44.0, WATER_CAUTION=49.0, WATER_DANGER=53.2,
              SERVO_X=-95.0, SERVO_Y=53.0, ARM_Z=92.0, ARM_LEN=95.0,
              SIGN_Z=278.0, SIGN_H=96.0))
DECK = P['DECK_Z']; BASE_Z = P['BASE_T']; BASE_W = P['BASE_W']; BASE_D = P['BASE_D']
RX0, RX1 = -P['RIVER_W']/2, P['RIVER_W']/2          # -70..70
RY0, RY1 = P['RIVER_Y0'], P['RIVER_Y1']              # -185..145
WALL = 2.0
TX0, TX1 = RX0 - WALL, RX1 + WALL                    # terrain faces the channel
ROAD_TOP = DECK + P['ROAD_T']                        # 62
ROAD_Y0, ROAD_Y1 = P['ROAD_Y'], P['ROAD_Y'] + P['ROAD_W']   # -40..40
BX = P['BRIDGE_X']                                    # 78

log = []
def note(s): log.append(s); print(s)

def build_base():
    box('Base_Plywood_600x400x12', -BASE_W/2, BASE_W/2, -BASE_D/2, BASE_D/2,
        0, BASE_Z, MAT['Plywood_Base'], 'BASE', bevel=1.5)
    # printable/wooden skirt band on the front + sides (presentation edge)
    box('Base_Skirt_Front', -BASE_W/2, BASE_W/2, -BASE_D/2-1.6, -BASE_D/2,
        0, 22, MAT['Sign_Navy'], 'BASE', bevel=1.0)
    for s, nm in ((-1,'Left'), (1,'Right')):
        box(f'Base_Skirt_{nm}', s*BASE_W/2, s*(BASE_W/2+1.6), -BASE_D/2, BASE_D/2,
            0, 22, MAT['Sign_Navy'], 'BASE', bevel=1.0)
    # felt feet
    for sx in (-1,1):
        for sy in (-1,1):
            cyl_z(f'Foot_{sx}_{sy}', sx*(BASE_W/2-40), sy*(BASE_D/2-40), -3, 0, 12,
                  MAT['Plastic_Black'], 'BASE', seg=16)
    note('base slab + skirt + 4 feet')

def build_terrain():
    z0, z1 = BASE_Z, DECK
    box('Terrain_Left_Field', -BASE_W/2, TX0, -BASE_D/2, BASE_D/2, z0, z1, MAT['Grass'], 'TERRAIN')
    box('Terrain_Right_Field', TX1, BASE_W/2, -BASE_D/2, BASE_D/2, z0, z1, MAT['Grass'], 'TERRAIN')
    box('Terrain_Front_Strip', TX0, TX1, -BASE_D/2, RY0, z0, z1, MAT['Grass'], 'TERRAIN')
    box('Terrain_Rear_Strip', TX0, TX1, RY1, BASE_D/2, z0, z1, MAT['Grass'], 'TERRAIN')
    # darker soil band along the water's edge (top 3 mm) - reads as riverbank
    box('Bank_Edge_Left', TX0, TX0+9, RY0, RY1, z1-3, z1+0.4, MAT['Soil'], 'TERRAIN')
    box('Bank_Edge_Right', TX1-9, TX1, RY0, RY1, z1-3, z1+0.4, MAT['Soil'], 'TERRAIN')
    # channel walls (liner faces)
    box('Channel_Wall_Left', RX0-WALL, RX0, RY0, RY1, BASE_Z, z1, MAT['Concrete_Dark'], 'RIVER', bevel=0.6)
    box('Channel_Wall_Right', RX1, RX1+WALL, RY0, RY1, BASE_Z, z1, MAT['Concrete_Dark'], 'RIVER', bevel=0.6)
    box('Channel_Wall_Front', RX0, RX1, RY0-WALL, RY0, BASE_Z, z1, MAT['Concrete_Dark'], 'RIVER', bevel=0.6)
    box('Channel_Wall_Rear', RX0, RX1, RY1, RY1+WALL, BASE_Z, z1, MAT['Concrete_Dark'], 'RIVER', bevel=0.6)
    note('terrain 4 fields, 4 concrete channel walls')

def build_river():
    # removable acrylic liner tray, seated on a foam packer inside the deck void
    t = 2.0
    RF = P['RIVER_FLOOR']
    box('River_Basin_Foam_Packer', RX0, RX1, RY0, RY1, BASE_Z, RF-t,
        MAT['Deck_MDF'], 'RIVER')
    box('River_Basin_Liner_Floor', RX0, RX1, RY0, RY1, RF-t, RF,
        MAT['Acrylic_Liner'], 'RIVER')
    box('River_Basin_Liner_Left', RX0, RX0+t, RY0, RY1, RF, DECK,
        MAT['Acrylic_Liner'], 'RIVER')
    box('River_Basin_Liner_Right', RX1-t, RX1, RY0, RY1, RF, DECK,
        MAT['Acrylic_Liner'], 'RIVER')
    box('River_Basin_Liner_Front', RX0, RX1, RY0, RY0+t, RF, DECK,
        MAT['Acrylic_Liner'], 'RIVER')
    box('River_Basin_Liner_Rear', RX0, RX1, RY1-t, RY1, RF, DECK,
        MAT['Acrylic_Liner'], 'RIVER')
    # liner lip overlapping the deck
    for nm,(x0,x1,y0,y1) in {'L':(RX0-3,RX0,RY0,RY1),'R':(RX1,RX1+3,RY0,RY1),
                             'F':(RX0,RX1,RY0-3,RY0),'B':(RX0,RX1,RY1,RY1+3)}.items():
        box(f'River_Liner_Lip_{nm}', x0,x1,y0,y1, DECK-1.2, DECK+1.2,
            MAT['Acrylic_Liner'], 'RIVER')
    # bed detail
    box('River_Bed_Silt', RX0+t, RX1-t, RY0+t, RY1-t, RF, RF+1.2,
        MAT['River_Bed'], 'RIVER')
    # WATER SURFACE (wavy grid, solidified) - animated later
    me = bpy.data.meshes.new('Water_Surface')
    bm = bmesh.new()
    nx, ny = 56, 120
    verts = {}
    for i in range(nx+1):
        for j in range(ny+1):
            x = RX0+t+0.5 + (RX1-RX0-2*t-1.0)*i/nx
            y = RY0+t+0.5 + (RY1-RY0-2*t-1.0)*j/ny
            w = (math.sin(y*0.16 + x*0.05)*0.35 + math.sin(y*0.07 - x*0.13)*0.22
                 + math.sin(x*0.3)*0.12)
            verts[(i,j)] = bm.verts.new((x*S, y*S, (P['WATER_NORMAL']+w)*S))
    for i in range(nx):
        for j in range(ny):
            bm.faces.new((verts[(i,j)], verts[(i+1,j)], verts[(i+1,j+1)], verts[(i,j+1)]))
    bm.to_mesh(me); bm.free()
    w = bpy.data.objects.new('Water_Surface', me)
    coll('RIVER').objects.link(w)
    w.data.materials.append(MAT['Water'])
    md = w.modifiers.new('Solidify', 'SOLIDIFY'); md.thickness = 0.0015; md.offset = -1
    # deeper water body under the surface (gives visible depth)
    box('Water_Body', RX0+t, RX1-t, RY0+t, RY1-t, RF+1.2, P['WATER_NORMAL']-0.8,
        MAT['Water_Deep'], 'RIVER')
    note('acrylic liner tray + wavy water surface + deep water body')

def build_road():
    z0, z1 = DECK, ROAD_TOP
    box('Road_Approach_Left', -BASE_W/2, -BX, ROAD_Y0, ROAD_Y1, z0, z1, MAT['Asphalt'], 'ROAD')
    box('Road_Approach_Right', BX, BASE_W/2, ROAD_Y0, ROAD_Y1, z0, z1, MAT['Asphalt'], 'ROAD')
    # kerb strips
    for y, nm in ((ROAD_Y0-3.0,'Front'), (ROAD_Y1,'Rear')):
        box(f'Road_Kerb_{nm}_L', -BASE_W/2, -BX, y, y+3.0, z0, z1+1.0, MAT['Concrete'], 'ROAD', bevel=0.6)
        box(f'Road_Kerb_{nm}_R', BX, BASE_W/2, y, y+3.0, z0, z1+1.0, MAT['Concrete'], 'ROAD', bevel=0.6)
    # yellow edge lines
    for y in (ROAD_Y0+2.2, ROAD_Y1-5.2):
        box('Road_Edge_Line_Yellow', -BASE_W/2+2, -BX-2, y, y+3.0, z1, z1+0.6, MAT['Road_Yellow'], 'ROAD')
        box('Road_Edge_Line_Yellow', BX+2, BASE_W/2-2, y, y+3.0, z1, z1+0.6, MAT['Road_Yellow'], 'ROAD')
    # dashed white centre line
    x = -BASE_W/2 + 8; k = 0
    while x < BASE_W/2 - 10:
        box(f'Road_Centre_Dash_{k:02d}', x, x+22, -1.6, 1.6, z1, z1+0.6, MAT['Road_White'], 'ROAD')
        x += 36; k += 1
    note(f'road approaches, kerbs, yellow edges, {k} centre dashes')

def build_bridge():
    z0, z1 = DECK, ROAD_TOP
    box('Bridge_Deck', -BX, BX, ROAD_Y0-2, ROAD_Y1+2, z0, z1, MAT['Asphalt'], 'BRIDGE', bevel=0.8)
    for s, nm in ((-1,'Front'), (1,'Rear')):
        y0 = (ROAD_Y0-4) if s < 0 else (ROAD_Y1+2)
        box(f'Bridge_Fascia_{nm}', -BX, BX, y0, y0+2.0, z0-6, z1, MAT['Concrete'], 'BRIDGE', bevel=0.8)
    # abutments outside the water channel
    for s, nm in ((-1,'Left'), (1,'Right')):
        x0 = RX0-12 if s < 0 else RX1
        box(f'Bridge_Abutment_{nm}', x0, x0+12, ROAD_Y0-6, ROAD_Y1+6, BASE_Z, z0,
            MAT['Concrete'], 'BRIDGE', bevel=1.0)
        # stone-block detailing
        for i in range(4):
            zz = BASE_Z + 3 + i*10.5
            box(f'Bridge_Abutment_{nm}_Course{i}', x0-0.8, x0+12.8, ROAD_Y0-6.8, ROAD_Y1+6.8,
                zz-0.8, zz, MAT['Concrete_Dark'], 'BRIDGE')
    # railings both sides of the bridge
    for s, nm in ((-1,'Front'), (1,'Rear')):
        yy = ROAD_Y0-5.0 if s < 0 else ROAD_Y1+5.0
        n = 7
        for i in range(n):
            x = -BX + i*(2*BX)/(n-1)
            box(f'Bridge_Rail_Post_{nm}_{i}', x-1.6, x+1.6, yy-1.6, yy+1.6, z1, z1+24,
                MAT['Railing_White'], 'BRIDGE', bevel=0.5)
        box(f'Bridge_Rail_Top_{nm}', -BX-2, BX+2, yy-1.4, yy+1.4, z1+21, z1+24,
            MAT['Railing_White'], 'BRIDGE', bevel=0.6)
        box(f'Bridge_Rail_Mid_{nm}', -BX-2, BX+2, yy-1.0, yy+1.0, z1+11, z1+13,
            MAT['Railing_White'], 'BRIDGE', bevel=0.4)
    note('bridge deck, fascia beams, abutments, 2x7 post railings')

def build_barrier():
    sx, sy = P['SERVO_X'], P['SERVO_Y']          # -95, 53
    z0 = DECK
    hx0, hx1 = sx-19, sx+19
    hy0, hy1 = 41.0, 79.0
    # printed base plate screwed to the deck
    box('Barrier_Bracket_BasePlate', hx0-4, hx1+4, hy0-4, hy1+4, z0, z0+3,
        MAT['Plastic_Dark'], 'ROAD_BARRIER', bevel=1.2)
    for sx2 in (-1, 1):
        for sy2 in (-1, 1):
            cyl_z(f'Barrier_Base_Screw_{sx2}_{sy2}', sx+sx2*21, sy+sy2*15, z0+3, z0+4.2, 1.6,
                  MAT['Metal_Silver'], 'ROAD_BARRIER', seg=10)
    # open-corner bracket: only the rear + outer walls and the top, so the SG90 is visible
    box('Barrier_Housing_BackWall', hx0, hx1, hy1-4, hy1, z0+3, z0+29,
        MAT['Plastic_Dark'], 'ROAD_BARRIER', bevel=1.0)
    box('Barrier_Housing_SideWall', hx1-4, hx1, hy0, hy1, z0+3, z0+29,
        MAT['Plastic_Dark'], 'ROAD_BARRIER', bevel=1.0)
    box('Barrier_Housing_TopPlate', hx0, hx1, hy0, hy1, z0+29, z0+31,
        MAT['Plastic_Black'], 'ROAD_BARRIER', bevel=1.2)
    # bearing boss + output shaft through the top plate
    cyl_z('Barrier_Shaft_Bearing', sx, sy, z0+31, z0+34.5, 7.0, MAT['Plastic_Grey'],
          'ROAD_BARRIER', seg=24)
    cyl_z('Barrier_Output_Shaft', sx, sy, z0+31, z0+37.0, 2.6, MAT['Metal_Silver'],
          'ROAD_BARRIER', seg=16)
    # servo horn (2-arm) + screws
    box('Servo_Horn', sx-11, sx+11, sy-2.2, sy+2.2, z0+34.0, z0+36.0,
        MAT['Horn_White'], 'ROAD_BARRIER', bevel=0.6)
    cyl_z('Servo_Horn_Hub', sx, sy, z0+34.0, z0+36.6, 5.0, MAT['Horn_White'],
          'ROAD_BARRIER', seg=20)
    for s in (-1, 1):
        cyl_z(f'Servo_Horn_Screw_{s}', sx+s*8.5, sy, z0+36.0, z0+37.2, 1.4,
              MAT['Metal_Silver'], 'ROAD_BARRIER', seg=12)
    # ---- barrier arm: pivots about Z at (sx, sy); 0 deg = open (-X), 90 = closed (-Y)
    arm_z = P['ARM_Z']
    piv = bpy.data.objects.new('Barrier_Pivot', None)
    coll('ROAD_BARRIER').objects.link(piv)
    piv.location = (mm(sx), mm(sy), mm(arm_z))
    piv.empty_display_type = 'ARROWS'; piv.empty_display_size = 0.02
    L = P['ARM_LEN']
    # arm parts are built in the PIVOT's local space so the 0/90 deg rotation is exact
    parts = []
    parts.append(box('Barrier_Arm', -L, -2, -3, 3, -3, 3,
                     MAT['Barrier_Yellow'], 'ROAD_BARRIER', bevel=0.8))
    for i in range(5):
        xa = -14 - i*17
        parts.append(box(f'Barrier_Stripe_{i}', xa-6, xa, -3.15, 3.15,
                         -3.15, 3.15, MAT['Barrier_Black'], 'ROAD_BARRIER'))
    # root bracket + counterweight live on the far side of the shaft
    parts.append(box('Barrier_Root_Bracket', -4, 4, -5, 5, -4, 4,
                     MAT['Plastic_Black'], 'ROAD_BARRIER', bevel=0.8))
    parts.append(box('Barrier_Counterweight', 4, 20, -6, 6, -6, 4,
                     MAT['Plastic_Black'], 'ROAD_BARRIER', bevel=1.2))
    parts.append(cyl_z('Barrier_Tip_Cap', -L, 0, -2, 2, 3.2,
                       MAT['Barrier_Black'], 'ROAD_BARRIER', seg=16))
    parts.append(box('Barrier_Tip_Lamp', -L-1, -L+5, -2, 2, -1.5, 1.5,
                     MAT['LED_Red_Off'], 'ROAD_BARRIER'))
    for o in parts:
        o.parent = piv
        o.matrix_parent_inverse.identity()
    # set OPEN pose (firmware OPEN_ANGLE = 0) then keyframe later
    piv.rotation_mode = 'XYZ'
    piv.rotation_euler.z = math.radians(P['OPEN_ANGLE'])
    note('servo barrier: housing, bearing, horn, arm, 5 stripes, counterweight, tip lamp')
    return piv

if __name__ == '__main__' or True:
    reset_scene()
    build_materials()
    build_base(); build_terrain(); build_river(); build_road(); build_bridge()
    build_barrier()
    make_config_object()
    bpy.context.scene['BUILD'] = 'structure'
    out = r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\_stage1.blend'
    bpy.ops.wm.save_as_mainfile(filepath=out)
    note('SAVED ' + out)
    note('objects=' + str(len(bpy.data.objects)))
