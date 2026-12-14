# THE HYDROALERT - config, materials, primitive helpers
# Blender 5.3 | all build code works in MILLIMETRES via mm()
import bpy, bmesh, math, os
from mathutils import Vector, Matrix

S = 0.001  # mm -> metres (Blender/glTF native unit)
def mm(v): return v * S

# ----------------------------------------------------------------------------
# PARAMETERS  (mm)  - every one exposed as a custom property on HYDROALERT_CONFIG
# ----------------------------------------------------------------------------
P = dict(
    BASE_W=600.0, BASE_D=400.0, BASE_T=12.0,
    DECK_Z=35.0,                      # terrain / deck top height
    RIVER_W=140.0,                    # channel clear width
    RIVER_Y0=-185.0, RIVER_Y1=145.0,  # channel extent front->back
    RIVER_DEPTH=35.0,
    WATER_NORMAL=18.0, WATER_CAUTION=24.0, WATER_DANGER=31.0,
    ROAD_W=80.0, ROAD_Y=-40.0,
    ROAD_T=7.0,
    BRIDGE_X=78.0,
    PANEL_W=570.0, PANEL_H=215.0, PANEL_T=6.0,
    PANEL_Y=170.0, PANEL_TILT=6.0,
    SIGN_W=570.0, SIGN_H=110.0, SIGN_Z=258.0,
    SERVO_X=90.0, SERVO_Y=48.0,
    ARM_LEN=95.0, ARM_Z=60.0,
    OPEN_ANGLE=0.0, CLOSED_ANGLE=90.0,
    STREET_H=170.0,
)

ROAD_TOP = P['DECK_Z'] + P['ROAD_T']
ROAD_Y0, ROAD_Y1 = P['ROAD_Y'], P['ROAD_Y'] + P['ROAD_W']
RIV_X0, RIV_X1 = -P['RIVER_W']/2, P['RIVER_W']/2
RIV_Y0, RIV_Y1 = P['RIVER_Y0'], P['RIVER_Y1']

# ----------------------------------------------------------------------------
COLL_NAMES = ["BASE","RIVER","TERRAIN","ROAD","BRIDGE","ROAD_BARRIER","ELECTRONICS",
              "SENSORS","LEDS","STREETLIGHTS","WIRING","SIGNAGE","LANDSCAPING",
              "CAMERAS","LIGHTING","ANNOTATION","STATE"]

def reset_scene():
    MAT.clear()                      # datablocks die with the old file
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    sc.unit_settings.length_unit = 'MILLIMETERS'
    sc.unit_settings.scale_length = 1.0
    sc.render.engine = 'BLENDER_EEVEE'
    sc.render.resolution_x, sc.render.resolution_y = 1800, 1200
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = False
    sc.eevee.taa_render_samples = 64
    sc.eevee.use_raytracing = True
    sc.render.fps = 24
    sc.frame_start, sc.frame_end = 1, 360
    for n in COLL_NAMES:
        c = bpy.data.collections.new(n)
        sc.collection.children.link(c)
    return sc

def coll(name):
    return bpy.data.collections[name]

# ----------------------------------------------------------------------------
# MATERIALS
# ----------------------------------------------------------------------------
MAT = {m.name: m for m in bpy.data.materials}   # idempotent across re-execs

def mat(name, color, rough=0.55, metal=0.0, alpha=1.0, emit=None, emit_str=0.0,
        ior=1.45, transmission=0.0, spec=0.5):
    if name in MAT:
        m = MAT[name]
        try:
            m.name                       # validity check
            m.node_tree
            return m
        except (ReferenceError, AttributeError):
            MAT.pop(name, None)
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value = (*color, 1.0)
    bsdf.inputs['Roughness'].default_value = rough
    bsdf.inputs['Metallic'].default_value = metal
    if 'Alpha' in bsdf.inputs:
        bsdf.inputs['Alpha'].default_value = alpha
    if 'IOR' in bsdf.inputs:
        bsdf.inputs['IOR'].default_value = ior
    if 'Transmission Weight' in bsdf.inputs:
        bsdf.inputs['Transmission Weight'].default_value = transmission
    if 'Specular IOR Level' in bsdf.inputs:
        bsdf.inputs['Specular IOR Level'].default_value = spec
    if emit is not None:
        if 'Emission Color' in bsdf.inputs:
            bsdf.inputs['Emission Color'].default_value = (*emit, 1.0)
        if 'Emission Strength' in bsdf.inputs:
            bsdf.inputs['Emission Strength'].default_value = emit_str
    if alpha < 1.0 or transmission > 0:
        try: m.blend_method = 'BLEND'
        except Exception: pass
        m.use_backface_culling = False
    m.diffuse_color = (*color, alpha)
    MAT[name] = m
    return m

def hexc(h):
    """sRGB hex -> linear RGB (Blender node sockets expect linear)."""
    s = [int(h[i:i+2],16)/255.0 for i in (0,2,4)]
    return tuple(c/12.92 if c <= 0.04045 else ((c+0.055)/1.055)**2.4 for c in s)

def build_materials():
    mat('Plywood_Base',  hexc('B98A5A'), rough=0.82)
    mat('Plywood_Edge',  hexc('8E6540'), rough=0.88)
    mat('Deck_MDF',      hexc('7E7566'), rough=0.9)
    mat('Grass',         hexc('4F8B3B'), rough=0.95)
    mat('Grass_Edge',    hexc('3E6E2E'), rough=0.95)
    mat('Soil',          hexc('4A3A2C'), rough=1.0)
    mat('Concrete',      hexc('9E9B94'), rough=0.88)
    mat('Concrete_Dark', hexc('75736D'), rough=0.9)
    mat('Rock',          hexc('7C7B76'), rough=0.85)
    mat('Rock_Light',    hexc('98968F'), rough=0.8)
    mat('Water',         hexc('1C7FC5'), rough=0.08, alpha=0.74, transmission=0.18, ior=1.33)
    mat('Water_Deep',    hexc('0B5A96'), rough=0.15, alpha=0.92)
    mat('Acrylic_Liner', hexc('CFE0E6'), rough=0.12, alpha=0.14, transmission=0.5)
    mat('River_Bed',     hexc('5B5348'), rough=0.95)
    mat('Asphalt',       hexc('34373C'), rough=0.94)
    mat('Road_White',    hexc('E9E9E2'), rough=0.6)
    mat('Road_Yellow',   hexc('E3AF1C'), rough=0.6)
    mat('Railing_White', hexc('F1F1EC'), rough=0.45)
    mat('Steel',         hexc('B9BDC2'), rough=0.35, metal=0.85)
    mat('Barrier_Yellow',hexc('F2C012'), rough=0.4)
    mat('Barrier_Black', hexc('1C1C1E'), rough=0.5)
    mat('PCB_Teal',      hexc('0E8C93'), rough=0.45)
    mat('PCB_Blue',      hexc('1B5FA8'), rough=0.5)
    mat('Plastic_Black', hexc('17171A'), rough=0.45)
    mat('Plastic_Dark',  hexc('2A2C31'), rough=0.55)
    mat('Plastic_Grey',  hexc('8A8D93'), rough=0.5)
    mat('Metal_Gold',    hexc('C8A02A'), rough=0.3, metal=1.0)
    mat('Metal_Silver',  hexc('C6CBD1'), rough=0.28, metal=1.0)
    mat('Ceramic',       hexc('D9D9D2'), rough=0.55)
    mat('LCD_Glass',     hexc('2B5B2E'), rough=0.15)
    mat('LCD_Backlight', hexc('A8E05C'), rough=0.3, emit=hexc('9BE84A'), emit_str=2.2)
    mat('LCD_Text',      hexc('0B1A10'), rough=0.6)
    mat('Servo_Blue',    hexc('1B4FA6'), rough=0.4)
    mat('Horn_White',    hexc('E4E6E6'), rough=0.4)
    mat('Buzzer_Black',  hexc('222225'), rough=0.5)
    mat('Buzzer_Hole',   hexc('0A0A0C'), rough=0.9)
    mat('LDR_Face',      hexc('D8D2C4'), rough=0.6)
    mat('LED_Green_Off', hexc('1E4A22'), rough=0.25)
    mat('LED_Yellow_Off',hexc('5A4A16'), rough=0.25)
    mat('LED_Red_Off',   hexc('4A1717'), rough=0.25)
    mat('LED_Green_On',  hexc('3BFF6B'), rough=0.2, emit=hexc('22FF5A'), emit_str=9.0)
    mat('LED_Yellow_On', hexc('FFD81E'), rough=0.2, emit=hexc('FFC400'), emit_str=9.0)
    mat('LED_Red_On',    hexc('FF3322'), rough=0.2, emit=hexc('FF1500'), emit_str=9.0)
    mat('Lamp_White_On', hexc('FFF6D8'), rough=0.2, emit=hexc('FFEFC0'), emit_str=14.0)
    mat('Lamp_White_Off',hexc('C9C4B4'), rough=0.3)
    mat('Wire_Red',    hexc('C41E1E'), rough=0.5)
    mat('Wire_Black',  hexc('141414'), rough=0.5)
    mat('Wire_Yellow', hexc('E8C21C'), rough=0.5)
    mat('Wire_White',  hexc('EDEDE8'), rough=0.5)
    mat('Wire_Green',  hexc('1E9E4A'), rough=0.5)
    mat('Wire_Orange', hexc('E2661B'), rough=0.5)
    mat('Wire_Blue',   hexc('1C4FA8'), rough=0.5)
    mat('HeatShrink',  hexc('101012'), rough=0.7)
    mat('Sign_White',   hexc('F6F6F1'), rough=0.35)
    mat('Sign_Blue',    hexc('17479F'), rough=0.4)
    mat('Sign_Red',     hexc('CE2027'), rough=0.4)
    mat('Sign_Navy',    hexc('0E2F6B'), rough=0.4)
    mat('Label_Plate',  hexc('F2F2EE'), rough=0.45)
    mat('Label_Ink',    hexc('1A1A1C'), rough=0.6)
    mat('Foliage',      hexc('2E7D32'), rough=0.85)
    mat('Foliage_Light',hexc('4B9E3F'), rough=0.85)
    mat('Trunk',        hexc('6B4B33'), rough=0.9)
    mat('Flower_Pink',  hexc('D85A9A'), rough=0.7)
    mat('Flower_Yellow',hexc('E8C820'), rough=0.7)
    mat('Fence_White',  hexc('EFEFEA'), rough=0.5)
    mat('Annotation',   hexc('101010'), rough=0.8)
    mat('Annotation_Red', hexc('D01F1F'), rough=0.8)

# ----------------------------------------------------------------------------
# PRIMITIVES (mm)
# ----------------------------------------------------------------------------
def _new_obj(name, me, c):
    ob = bpy.data.objects.new(name, me)
    coll(c).objects.link(ob)
    return ob

def box(name, x0, x1, y0, y1, z0, z1, material, c, bevel=0.0, bevel_seg=2):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    cx, cy, cz = (x0+x1)/2, (y0+y1)/2, (z0+z1)/2
    sx, sy, sz = abs(x1-x0), abs(y1-y0), abs(z1-z0)
    for v in bm.verts:
        v.co.x = v.co.x*sx*S + cx*S
        v.co.y = v.co.y*sy*S + cy*S
        v.co.z = v.co.z*sz*S + cz*S
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    ob = _new_obj(name, me, c)
    ob.data.materials.append(material)
    if bevel > 0:
        md = ob.modifiers.new('Bevel', 'BEVEL')
        md.width = bevel*S; md.segments = bevel_seg; md.limit_method = 'ANGLE'
        md.angle_limit = math.radians(35)
    return ob

def cyl_z(name, cx, cy, z0, z1, r, material, c, seg=28):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=seg,
                          radius1=mm(r), radius2=mm(r), depth=mm(abs(z1-z0)))
    bmesh.ops.translate(bm, verts=bm.verts, vec=(mm(cx), mm(cy), mm((z0+z1)/2)))
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = _new_obj(name, me, c); ob.data.materials.append(material)
    return ob

def cyl_axis(name, p0, p1, r, material, c, seg=16, r1=None, cap=True):
    p0 = Vector((mm(p0[0]), mm(p0[1]), mm(p0[2])))
    p1 = Vector((mm(p1[0]), mm(p1[1]), mm(p1[2])))
    d = p1 - p0; L = d.length
    if L < 1e-6: L = 1e-6
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=cap, cap_tris=False, segments=seg,
                          radius1=mm(r), radius2=mm(r if r1 is None else r1), depth=L)
    rot = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=rot, verts=bm.verts)
    bmesh.ops.translate(bm, verts=bm.verts, vec=(p0+p1)/2)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = _new_obj(name, me, c); ob.data.materials.append(material)
    return ob

def tube(name, pts, r, material, c, seg=10):
    cu = bpy.data.curves.new(name+'_c', 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = mm(r); cu.bevel_resolution = 2
    cu.use_fill_caps = True
    sp = cu.splines.new('NURBS')
    sp.points.add(len(pts)-1)
    for i, p in enumerate(pts):
        sp.points[i].co = (mm(p[0]), mm(p[1]), mm(p[2]), 1.0)
    sp.use_endpoint_u = True
    sp.order_u = 4
    ob = bpy.data.objects.new(name, cu)
    coll(c).objects.link(ob); ob.data.materials.append(material)
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    nob = bpy.data.objects.new(name, me)
    coll(c).objects.link(nob)
    nob.data.materials.clear(); nob.data.materials.append(material)
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.curves.remove(cu)
    return nob

def sphere(name, cx, cy, cz, r, material, c, seg=20, scale=(1,1,1)):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=max(6,seg//2), radius=mm(r))
    for v in bm.verts:
        v.co.x *= scale[0]; v.co.y *= scale[1]; v.co.z *= scale[2]
    bmesh.ops.translate(bm, verts=bm.verts, vec=(mm(cx), mm(cy), mm(cz)))
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = _new_obj(name, me, c); ob.data.materials.append(material)
    return ob

def ico(name, cx, cy, cz, r, material, c, subdiv=2, jitter=0.0, seed=0, scale=(1,1,1)):
    import random
    rnd = random.Random(seed)
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=subdiv, radius=mm(r))
    for v in bm.verts:
        if jitter:
            v.co *= (1.0 + rnd.uniform(-jitter, jitter))
        v.co.x *= scale[0]; v.co.y *= scale[1]; v.co.z *= scale[2]
    bmesh.ops.translate(bm, verts=bm.verts, vec=(mm(cx), mm(cy), mm(cz)))
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = _new_obj(name, me, c); ob.data.materials.append(material)
    return ob

# ----------------------------------------------------------------------------
# TEXT -> MESH
# ----------------------------------------------------------------------------
FONTS = {}
def _font(bold=False):
    key = 'bold' if bold else 'reg'
    if key in FONTS: return FONTS[key]
    cand = ['C:/Windows/Fonts/consolab.ttf' if bold else 'C:/Windows/Fonts/consola.ttf',
            'C:/Windows/Fonts/arialbd.ttf' if bold else 'C:/Windows/Fonts/arial.ttf']
    f = None
    for p in cand:
        if os.path.exists(p):
            try:
                f = bpy.data.fonts.load(p); break
            except Exception:
                pass
    FONTS[key] = f
    return f

def text3d(name, body, h_mm, material, c, loc, rot=(math.radians(90),0,0),
           align='LEFT', extrude=0.9, bold=False, spacing=1.0):
    cu = bpy.data.curves.new(name+'_c', 'FONT')
    cu.body = body
    cu.size = mm(h_mm)
    cu.align_x = align
    cu.align_y = 'CENTER'
    cu.extrude = mm(extrude)
    cu.space_character = spacing
    f = _font(bold)
    if f: cu.font = f
    ob = bpy.data.objects.new(name, cu)
    coll(c).objects.link(ob)
    ob.location = (mm(loc[0]), mm(loc[1]), mm(loc[2]))
    ob.rotation_euler = rot
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    nob = bpy.data.objects.new(name, me)
    coll(c).objects.link(nob)
    nob.location = ob.location; nob.rotation_euler = ob.rotation_euler
    nob.data.materials.clear(); nob.data.materials.append(material)
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.curves.remove(cu)
    return nob, nob.dimensions.x / S, nob.dimensions.z / S

def label_plate(name, text, cx, cy, cz, w, h, c='SIGNAGE', face=-1,
                plate_mat=None, ink_mat=None, txt_h=None, fringe=4.0, thick=1.2, parent=None):
    plate_mat = plate_mat or MAT['Label_Plate']
    ink_mat = ink_mat or MAT['Label_Ink']
    y0, y1 = (cy-thick, cy) if face < 0 else (cy, cy+thick)
    plate = box(name+'_plate', cx-w/2, cx+w/2, y0, y1, cz-h/2, cz+h/2, plate_mat, c, bevel=0.7)
    th = txt_h or min(h*0.50, 7.0)
    ty = cy - thick - 0.8 if face < 0 else cy + thick + 0.8
    rot = (math.radians(90),0,0) if face < 0 else (math.radians(-90),0,0)
    tob, tw, tht = text3d(name+'_text', text, th, ink_mat, c, (cx, ty, cz), rot=rot,
                          align='CENTER', extrude=0.35, bold=True)
    if tw > w - 2*fringe:
        tob.scale = ((w-2*fringe)/tw,)*3
    if parent is not None:
        for o in (plate, tob):
            o.parent = parent
            o.matrix_parent_inverse.identity()
    return plate, tob

def set_input(material, key, value):
    b = material.node_tree.nodes.get('Principled BSDF')
    if key in b.inputs: b.inputs[key].default_value = value

CONFIG_OB = None
def make_config_object():
    global CONFIG_OB
    ob = bpy.data.objects.new('HYDROALERT_CONFIG', None)
    bpy.context.scene.collection.objects.link(ob)
    ob.empty_display_type = 'PLAIN_AXES'
    for k, v in P.items():
        ob[k] = float(v)
    ob['UNITS'] = 'millimetres'
    ob['LCD_I2C_ADDR'] = '0x27'
    CONFIG_OB = ob
    return ob

print("CONFIG OK  Blender", bpy.app.version_string)
