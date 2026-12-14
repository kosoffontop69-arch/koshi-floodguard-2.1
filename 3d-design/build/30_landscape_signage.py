# 30_landscape_signage.py - sign, trees, bushes, flowers, rocks, fences, grass
import bpy, bmesh, math, os, random
from mathutils import Vector
exec(compile(open(r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\00_config.py').read(),
             '00_config.py', 'exec'))
S = 0.001
def mm(v): return v*S
DECK = 55.0
PIVOT_Z = 61.0
PANEL_TOP = PIVOT_Z + 190.0 * math.cos(math.radians(6))   # 249.9
PANEL_TOP_Y = 176.0 + 190.0 * math.sin(math.radians(6))    # 195.9

# keep-out zones (x0,x1,y0,y1) - nothing decorative may enter these
KEEP_OUT = [
    (-70, 70, -185, 145),        # river
    (-300, 300, -46, 46),        # road
    (-116, -77, 38, 81),         # servo housing
    (-190, -95, 48, 60),         # barrier arm open sweep
    (-78, 78, -46, 46),          # bridge + railings
    (-180, -60, 60, 80),         # ultrasonic mast base
    (12, 40, -122, -98),         # water probe
    (-290, 290, 160, 200),       # panel + access
    (-240, -190, -95, -45),      # left streetlight
    (190, 240, -95, -45),        # right streetlight
]
def free(x, y, m=0.0):
    for x0,x1,y0,y1 in KEEP_OUT:
        if x0-m <= x <= x1+m and y0-m <= y <= y1+m:
            return False
    return True

def build_sign():
    parts = []
    bw, bh, bt = 570.0, 96.0, 6.0
    z0 = 258.0
    y0 = 184.0
    parts.append(box('Sign_Board', -bw/2, bw/2, y0, y0+bt, z0, z0+bh,
                     MAT['Sign_White'], 'SIGNAGE', bevel=3.0))
    parts.append(box('Sign_Accent_Bar', -bw/2+10, bw/2-10, y0-0.6, y0, z0+8, z0+11,
                     MAT['Sign_Blue'], 'SIGNAGE'))
    # mounting posts down to the panel top
    for sx in (-248, 248):
        parts.append(cyl_axis(f'Sign_Post_{sx}', (sx, y0+3, z0), (sx, y0+3, PANEL_TOP-2),
                              4.0, MAT['Plastic_Black'], 'SIGNAGE', seg=14))
        parts.append(cyl_z(f'Sign_Post_Foot_{sx}', sx, y0+3, PANEL_TOP-4, PANEL_TOP,
                           7.0, MAT['Plastic_Black'], 'SIGNAGE', seg=16))
    # title: THE HYDROALERT  (blue + red, measured and centred)
    segs = [('THE', MAT['Sign_Navy'], 36.0), ('HYDRO', MAT['Sign_Blue'], 36.0),
            ('ALERT', MAT['Sign_Red'], 36.0)]
    made = []
    gap = 16.0
    total = -gap
    for txt, m, hsize in segs:
        t, w, h = text3d('Sign_Title_'+txt.strip(), txt, hsize, m, 'SIGNAGE',
                         (0, y0-1.4, z0+62), align='LEFT', extrude=1.2, bold=True)
        made.append((t, w)); total += w + gap
    x = -total/2
    for t, w in made:
        t.location.x = mm(x); x += w + gap
    t, w, h = text3d('Sign_Subtitle', 'Smart Flood Monitoring & Road Safety System',
                     11.0, MAT['Sign_Navy'], 'SIGNAGE', (0, y0-1.4, z0+26),
                     align='CENTER', extrude=0.5, bold=True)
    if w > bw-40: t.scale = ((bw-40)/w,)*3
    # warning triangle glyph at the right end
    tx, tz = 246.0, z0+62
    parts.append(box('Sign_Icon_Base', tx-15, tx+15, y0-1.2, y0-0.4, tz-14, tz+14,
                     MAT['Sign_Red'], 'SIGNAGE'))
    t2, w2, h2 = text3d('Sign_Icon_Glyph', '!', 22.0, MAT['Sign_White'], 'SIGNAGE',
                        (tx, y0-1.8, tz), align='CENTER', extrude=0.4, bold=True)
    # wave motif at the left end (three blue arcs)
    for i, dy in enumerate((0, 7, 13)):
        parts.append(tube(f'Sign_Wave_{i}',
                          [(-274+k*7, y0-1.6, z0+34+dy+4*math.sin(k*0.8)) for k in range(8)],
                          1.8, MAT['Sign_Blue'], 'SIGNAGE', seg=6))
    return parts

def build_tree(name, x, y, scale=1.0, seed=0):
    parts = []
    rnd = random.Random(seed)
    h = 62.0*scale
    parts.append(cyl_axis(name+'_Trunk', (x, y, DECK), (x, y, DECK+h*0.55), 3.2*scale,
                          MAT['Trunk'], 'LANDSCAPING', seg=12, r1=2.2*scale))
    parts.append(cyl_axis(name+'_Trunk_Top', (x, y, DECK+h*0.5), (x+2*scale, y, DECK+h*0.75),
                          2.2*scale, MAT['Trunk'], 'LANDSCAPING', seg=8, r1=1.4*scale))
    for i, (dx, dy, dz, r) in enumerate(((0,0,0.78,18),(9,4,0.62,13),(-8,5,0.66,12))):
        parts.append(ico(f'{name}_Canopy_{i}', x+dx*scale, y+dy*scale, DECK+h*dz,
                         r*scale, MAT['Foliage'] if i % 2 else MAT['Foliage_Light'],
                         'LANDSCAPING', subdiv=1, jitter=0.16, seed=seed+i))
    return parts

def build_bush(name, x, y, r=8.0, seed=0):
    return [ico(name, x, y, DECK+r*0.55, r, MAT['Foliage'], 'LANDSCAPING',
                subdiv=1, jitter=0.2, seed=seed)]

def build_rock(name, x, y, r=9.0, seed=0):
    return [ico(name, x, y, DECK+r*0.35, r, MAT['Rock'] if seed % 2 else MAT['Rock_Light'],
                'LANDSCAPING', subdiv=1, jitter=0.28, seed=seed, scale=(1,1,0.62))]

def build_flower(name, x, y, seed=0):
    rnd = random.Random(seed)
    parts = [cyl_axis(name+'_Stem', (x, y, DECK), (x, y, DECK+7), 0.6,
                      MAT['Foliage'], 'LANDSCAPING', seg=6)]
    parts.append(ico(name+'_Head', x, y, DECK+8, 2.4,
                     MAT['Flower_Pink'] if seed % 2 else MAT['Flower_Yellow'],
                     'LANDSCAPING', subdiv=1, jitter=0.12, seed=seed))
    return parts

def build_fence(name, x0, x1, y, z=DECK):
    parts = []
    n = max(3, int(abs(x1-x0)/26)+1)
    for i in range(n):
        x = x0 + (x1-x0)*i/(n-1)
        parts.append(box(f'{name}_Post_{i}', x-1.8, x+1.8, y-1.8, y+1.8, z, z+17,
                         MAT['Fence_White'], 'LANDSCAPING', bevel=0.5))
    parts.append(box(name+'_Rail_Top', min(x0,x1), max(x0,x1), y-1.2, y+1.2, z+14, z+17,
                     MAT['Fence_White'], 'LANDSCAPING', bevel=0.5))
    parts.append(box(name+'_Rail_Mid', min(x0,x1), max(x0,x1), y-1.0, y+1.0, z+7, z+9,
                     MAT['Fence_White'], 'LANDSCAPING', bevel=0.4))
    return parts

def build_landscape():
    made = []
    # trees
    trees = [(-258,-155,1.05),(-150,-168,0.9),(-268,72,1.0),
             (262,-150,1.05),(152,-172,0.85),(268,78,0.95),
             (-108,182,0.8)]
    for i,(x,y,sc) in enumerate(trees):
        if free(x,y,12): made += build_tree(f'Tree_{i:02d}', x, y, sc, seed=i*7)
    # bushes
    bushes = [(-92,-120,9),(-96,80,8),(96,110,9),(-88,-150,7),(90,-140,8),
              (-230,-40,10),(238,-35,9),(-180,120,8),(185,125,8)]
    for i,(x,y,r) in enumerate(bushes):
        if free(x,y,4): made += build_bush(f'Bush_{i:02d}', x, y, r, seed=i*11)
    # rocks along both banks
    for i, y in enumerate(range(-170, 140, 22)):
        for s in (-1, 1):
            x = s*(78 + (i*7 % 13))
            if free(x, y, 2):
                made += build_rock(f'Rock_{s}_{i:02d}', x, y, 6+ (i*3 % 5), seed=i*5+s)
    # flowers
    fl = [(-120,-150),(-135,-140),(120,-145),(135,-135),(-200,-160),(205,-160),
          (-250,20),(-245,35),(250,25),(240,40)]
    for i,(x,y) in enumerate(fl):
        if free(x,y,3): made += build_flower(f'Flower_{i:02d}', x, y, seed=i)
    # fences along the road (front full, rear only where clear)
    made += build_fence('Fence_Front_Left', -296, -84, -47.0)
    made += build_fence('Fence_Front_Right', 84, 296, -47.0)
    made += build_fence('Fence_Rear_Right', 84, 296, 47.0)
    made += build_fence('Fence_Rear_Left', -296, -196, 47.0)
    # grass tufts, seeded scatter with keep-out test
    rnd = random.Random(2026)
    n = 0
    for i in range(90):
        x = rnd.uniform(-292, 292); y = rnd.uniform(-192, 156)
        if not free(x, y, 6): continue
        r = rnd.uniform(1.6, 3.2)
        made.append(cyl_axis(f'GrassTuft_{n:03d}', (x, y, DECK), (x+rnd.uniform(-2,2), y+rnd.uniform(-2,2), DECK+rnd.uniform(4,9)),
                             r, MAT['Grass_Edge'], 'LANDSCAPING', seg=6, r1=0.3))
        n += 1
    print("LANDSCAPE tufts:", n, "objects:", len(made))
    return made

sign = build_sign()
land = build_landscape()
print("SIGNAGE OK")
