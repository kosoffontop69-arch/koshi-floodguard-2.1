# 40_cameras_lights.py - studio lighting + the 8 required cameras
import bpy, math, os
from mathutils import Vector
exec(compile(open(r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\00_config.py').read(),
             '00_config.py', 'exec'))
S = 0.001
def mm(v): return v*S

def look_at(ob, target):
    ob.rotation_euler = (Vector(target) - ob.location).to_track_quat('-Z','Y').to_euler()

def setup_world():
    sc = bpy.context.scene
    w = bpy.data.worlds.new('HydroAlert_World')
    sc.world = w; w.use_nodes = True
    nt = w.node_tree; nodes = nt.nodes; links = nt.links
    for n in list(nodes):
        nodes.remove(n)
    out = nodes.new('ShaderNodeOutputWorld')
    bg = nodes.new('ShaderNodeBackground')
    grad = nodes.new('ShaderNodeTexGradient'); grad.gradient_type = 'LINEAR'
    mapping = nodes.new('ShaderNodeMapping')
    tex = nodes.new('ShaderNodeTexCoord')
    ramp = nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.25
    ramp.color_ramp.elements[0].color = (0.62, 0.65, 0.68, 1)
    ramp.color_ramp.elements[1].position = 0.85
    ramp.color_ramp.elements[1].color = (0.86, 0.88, 0.90, 1)
    mapping.inputs['Rotation'].default_value = (math.radians(90), 0, 0)
    links.new(tex.outputs['Generated'], mapping.inputs['Vector'])
    links.new(mapping.outputs['Vector'], grad.inputs['Vector'])
    links.new(grad.outputs['Color'], ramp.inputs['Fac'])
    links.new(ramp.outputs['Color'], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = 0.28
    links.new(bg.outputs['Background'], out.inputs['Surface'])
    return w

def add_light(name, kind, loc, energy, size=0.8, rot_target=(0, 40, 100), color=(1,1,1)):
    sc = bpy.context.scene
    d = bpy.data.lights.new(name, kind)
    d.energy = energy
    d.color = color
    if kind == 'AREA':
        d.shape = 'RECTANGLE'; d.size = size; d.size_y = size*0.7
    if kind == 'SUN':
        d.angle = math.radians(10)
    ob = bpy.data.objects.new(name, d)
    coll('LIGHTING').objects.link(ob)
    ob.location = (mm(loc[0]), mm(loc[1]), mm(loc[2]))
    look_at(ob, (mm(rot_target[0]), mm(rot_target[1]), mm(rot_target[2])))
    return ob

def setup_lights():
    for o in list(coll('LIGHTING').objects):
        bpy.data.objects.remove(o, do_unlink=True)
    add_light('Key_Area', 'AREA', (-430, -560, 620), 14, size=1.4)
    add_light('Fill_Area', 'AREA', (620, -330, 430), 5, size=1.6)
    add_light('Rim_Area', 'AREA', (120, 760, 560), 8, size=1.2)
    add_light('Top_Area', 'AREA', (0, -40, 900), 6, size=1.8)
    sun = add_light('Sun_Soft', 'SUN', (-300, -500, 900), 0.55, size=1)
    sun.rotation_euler = (math.radians(48), 0, math.radians(-38))
    # presentation floor (not part of the model - render only)
    from bpy_extras.object_utils import world_to_camera_view
    floor = box('Render_Floor', -2600, 2600, -2600, 2600, -6, 0,
                mat('Studio_Floor', hexc('E8E9EA'), rough=0.75), 'LIGHTING')
    floor["_render_only"] = True
    return floor

def add_camera(name, loc, target, lens=55.0, ortho=None):
    d = bpy.data.cameras.new(name)
    d.lens = lens
    d.clip_start = 0.03; d.clip_end = 50.0
    if ortho:
        d.type = 'ORTHO'; d.ortho_scale = ortho
    ob = bpy.data.objects.new(name, d)
    coll('CAMERAS').objects.link(ob)
    ob.location = (mm(loc[0]), mm(loc[1]), mm(loc[2]))
    look_at(ob, (mm(target[0]), mm(target[1]), mm(target[2])))
    return ob

def setup_cameras():
    for o in list(coll('CAMERAS').objects):
        bpy.data.objects.remove(o, do_unlink=True)
    cams = {}
    cams['CAM_Front']       = add_camera('CAM_Front', (0, -1560, 330), (0, 60, 175), 58)
    cams['CAM_Isometric']   = add_camera('CAM_Isometric', (-930, -1180, 800), (0, 40, 150), 55)
    cams['CAM_Electronics'] = add_camera('CAM_Electronics', (60, -430, 250), (-60, 180, 140), 65)
    cams['CAM_RiverSensors']= add_camera('CAM_RiverSensors', (150, -390, 210), (-5, -10, 55), 50)
    cams['CAM_Barrier']     = add_camera('CAM_Barrier', (-215, -150, 150), (-95, 40, 72), 68)
    cams['CAM_Top']         = add_camera('CAM_Top', (0, 40, 1450), (0, 40, 0), 50)
    cams['CAM_Exploded']    = add_camera('CAM_Exploded', (-1080, -1250, 900), (0, 30, 170), 52)
    cams['CAM_Technical']   = add_camera('CAM_Technical', (0, -1750, 330), (0, 50, 190), 55)
    return cams

def setup_render(engine='BLENDER_EEVEE', samples=64, res=(1800,1200)):
    sc = bpy.context.scene
    sc.render.engine = engine
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.eevee.taa_render_samples = samples
    sc.eevee.use_raytracing = True
    try:
        sc.eevee.ray_tracing_options.resolution_scale = '1'
    except Exception: pass
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGB'
    for vt in ('AgX','Filmic','Standard'):
        try:
            sc.view_settings.view_transform = vt; break
        except Exception: continue
    try:
        sc.view_settings.look = 'AgX - Medium High Contrast'
    except Exception:
        try: sc.view_settings.look = 'AgX - Base Contrast'
        except Exception: pass
    sc.view_settings.exposure = -0.15
    return sc

if __name__ == '__main__':
    setup_world(); setup_lights(); setup_cameras(); setup_render()
    print("CAMERAS:", [o.name for o in coll('CAMERAS').objects])
