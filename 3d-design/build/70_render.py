# 70_render.py - final render set, exploded view, technical sheet
import bpy, os, math, importlib.util
from mathutils import Vector
base = r'C:\Users\KRISH\koshi-floodguard-2\3d-design'
spec = importlib.util.spec_from_file_location('st', os.path.join(base, 'build', '60_states.py'))
st = importlib.util.module_from_spec(spec); spec.loader.exec_module(st)

OUT = os.path.join(base, 'renders')
os.makedirs(OUT, exist_ok=True)
SC = bpy.context.scene

def setup(samples=64, res=(1600, 1100)):
    SC.render.engine = 'BLENDER_EEVEE'
    SC.render.resolution_x, SC.render.resolution_y = res
    SC.render.resolution_percentage = 100
    SC.eevee.taa_render_samples = samples
    SC.render.image_settings.file_format = 'PNG'
    SC.view_settings.view_transform = 'AgX'
    SC.view_settings.look = 'AgX - Medium High Contrast'
    SC.view_settings.exposure = -0.15

def shot(name, cam, state='NORMAL', samples=64):
    st.apply_state(state)
    SC.camera = bpy.data.objects[cam]
    SC.render.filepath = os.path.join(OUT, name + '.png')
    bpy.ops.render.render(write_still=True)
    return round(os.path.getsize(SC.render.filepath)/1024)

def make_state_cam():
    if 'CAM_States' in bpy.data.objects:
        return
    d = bpy.data.cameras.new('CAM_States'); d.lens = 72
    d.clip_start = 0.03; d.clip_end = 50
    ob = bpy.data.objects.new('CAM_States', d)
    bpy.data.collections['CAMERAS'].objects.link(ob)
    ob.location = (0.0, -0.62, 0.20)
    t = Vector((0.0, 0.176, 0.165)) - ob.location
    ob.rotation_euler = t.to_track_quat('-Z','Y').to_euler()

def exploded(on=True):
    groups = {
        'panel': (['ELECTRONICS','SIGNAGE','WIRING','LEDS','STATE'], (0, 40, 120)),
        'bridge': (['BRIDGE'], (0, 0, 95)),
        'mech': (['SENSORS','STREETLIGHTS','ROAD_BARRIER'], (0, 0, 55)),
    }
    for name, (cols, d) in groups.items():
        for c in cols:
            for o in bpy.data.collections[c].objects:
                if o.parent is not None: continue
                key = '_ex_'+o.name
                if on:
                    if key not in o:
                        o[key] = (o.location.x, o.location.y, o.location.z)
                        o.location.x += d[0]*0.001
                        o.location.y += d[1]*0.001
                        o.location.z += d[2]*0.001
                else:
                    if key in o:
                        x, y, z = o[key]
                        o.location = (x, y, z)
                        del o[key]

def technical(on=True):
    coll = bpy.data.collections['ANNOTATION']
    for o in list(coll.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    if not on:
        return
    cfg = {}
    exec(compile(open(os.path.join(base,'build','00_config.py')).read(), '00_config.py','exec'), cfg)
    tube = cfg['tube']; text3d = cfg['text3d']; box = cfg['box']; MAT = cfg['MAT']
    M = MAT['Annotation']; R = MAT['Annotation_Red']
    def dim(name, p0, p1, label, txtloc, rot=(math.radians(90),0,0)):
        tube(name+'_line', [p0, p1], 1.3, M, 'ANNOTATION', seg=6)
        text3d(name+'_txt', label, 17.0, R, 'ANNOTATION', txtloc, rot=rot,
               align='CENTER', extrude=0.6, bold=True)
    dim('Dim_W', (-300, -232, 0), (300, -232, 0), '600 mm', (0, -240, 20))
    dim('Dim_D', (312, -200, 0), (312, 200, 0), '400 mm', (338, 0, 20))
    dim('Dim_H', (330, 0, 0), (330, 0, 354), '354 mm', (356, 0, 182))
    for nm, (x, y, z) in {'tw1':(-300,-232,0),'tw2':(300,-232,0),'td1':(312,-200,0),
                          'td2':(312,200,0),'th1':(330,0,0),'th2':(330,0,354)}.items():
        box('Dim_tick_'+nm, x-4, x+4, y-4, y+4, z-4, z+4, R, 'ANNOTATION')

def run(names):
    setup()
    make_state_cam()
    res = {}
    for n in names:
        if n == 'front': res[n] = shot('front', 'CAM_Front', 'NORMAL')
        elif n == 'isometric': res[n] = shot('isometric', 'CAM_Isometric', 'NORMAL')
        elif n == 'electronics': res[n] = shot('electronics', 'CAM_Electronics', 'DANGER')
        elif n == 'river_sensors': res[n] = shot('river_sensors', 'CAM_RiverSensors', 'DANGER')
        elif n == 'barrier': res[n] = shot('barrier', 'CAM_Barrier', 'DANGER')
        elif n == 'top': res[n] = shot('top', 'CAM_Top', 'NORMAL')
        elif n == 'exploded':
            exploded(True); res[n] = shot('exploded', 'CAM_Exploded', 'NORMAL'); exploded(False)
        elif n == 'technical':
            technical(True); res[n] = shot('technical', 'CAM_Technical', 'NORMAL'); technical(False)
        elif n in ('normal','caution','danger','fault'):
            res[n] = shot(n, 'CAM_States', n.upper())
    return res
