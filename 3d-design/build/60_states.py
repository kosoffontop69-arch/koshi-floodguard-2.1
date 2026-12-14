# 60_states.py - firmware-faithful system states, water level, barrier pose, animation
import bpy, math, os
exec(compile(open(r'C:\Users\KRISH\koshi-floodguard-2\3d-design\build\00_config.py').read(),
             '00_config.py', 'exec'))
DECK = 55.0
WATER_NORMAL = 32.0
WB_Z0, WB_Z1 = 21.2, 31.2          # Water_Body original extents (after recalibration)

# Water levels (mm above table) map linearly across the basin:
#   0 % = dry riverbed Z 21.2  -> acoustic-face gap 65.2 mm
#   100 % = basin rim Z 55.0   -> acoustic-face gap 31.4 mm
STATES = {
    'NORMAL':  dict(level=32.0, green=True,  yellow=False, red=False, closed=False, street=True),
    'CAUTION': dict(level=41.8, green=False, yellow=True,  red=False, closed=False, street=True),
    'DANGER':  dict(level=48.9, green=False, yellow=False, red=True,  closed=True,  street=True),
    'FAULT':   dict(level=36.0, green=False, yellow=False, red=True,  closed=True,  street=True),
}

def lcd_objects(state):
    return [o for o in bpy.data.collections['STATE'].objects if o.get('state') == state]

def set_lcd(state):
    for st in STATES:
        for o in lcd_objects(st):
            on = (st == state)
            o.hide_render = not on
            o.hide_viewport = not on

def set_water(level):
    surf = bpy.data.objects['Water_Surface']
    surf.location.z = mm(level - WATER_NORMAL)
    body = bpy.data.objects['Water_Body']
    top = level - 0.8
    s = max(0.02, (top - WB_Z0) / (WB_Z1 - WB_Z0))
    body.scale.z = s
    body.location.z = mm(WB_Z0) * (1.0 - s)

def set_leds(g, y, r):
    spec = {'NORMAL': ('Green', g), 'CAUTION': ('Yellow', y), 'DANGER': ('Red', r)}
    for role, (col, on) in spec.items():
        ob = bpy.data.objects.get(f'LED_{col}_Lens')
        if not ob:
            continue
        m = MAT[f'LED_{col}_On'] if on else MAT[f'LED_{col}_Off']
        ob.data.materials.clear()
        ob.data.materials.append(m)

def set_barrier(closed):
    piv = bpy.data.objects['Barrier_Pivot']
    piv.rotation_mode = 'XYZ'
    piv.rotation_euler.z = math.radians(90.0 if closed else 0.0)

def set_streetlights(on):
    m = MAT['Lamp_White_On'] if on else MAT['Lamp_White_Off']
    for o in bpy.data.collections['STREETLIGHTS'].objects:
        if o.get('role') == 'street':
            o.data.materials.clear()
            o.data.materials.append(m)

def apply_state(state):
    s = STATES[state]
    set_lcd(state)
    set_water(s['level'])
    set_leds(s['green'], s['yellow'], s['red'])
    set_barrier(s['closed'])
    set_streetlights(s['street'])
    bpy.context.scene['CURRENT_STATE'] = state
    return s

# ---------------------------------------------------------------- animation
def build_animation(fps=24):
    """Visual explanation only - NOT an Arduino simulation."""
    sc = bpy.context.scene
    sc.render.fps = fps
    piv = bpy.data.objects['Barrier_Pivot']
    surf = bpy.data.objects['Water_Surface']
    body = bpy.data.objects['Water_Body']
    for ob in (piv, surf, body):
        ob.animation_data_clear()

    def key_water(f, level):
        surf.location.z = mm(level - WATER_NORMAL)
        surf.keyframe_insert('location', frame=f)
        top = level - 0.8
        s = max(0.02, (top - WB_Z0) / (WB_Z1 - WB_Z0))
        body.scale.z = s
        body.location.z = mm(WB_Z0) * (1.0 - s)
        body.keyframe_insert('scale', frame=f)
        body.keyframe_insert('location', frame=f)

    def key_gate(f, closed):
        piv.rotation_euler.z = math.radians(90.0 if closed else 0.0)
        piv.keyframe_insert('rotation_euler', index=2, frame=f)

    # 1-72 normal, 73-168 rise to danger, 169-228 closed hold,
    # 229-300 fall, 301-336 recovery delay, 337-360 reopen
    key_water(1, 32.0);   key_gate(1, False)
    key_water(72, 32.0)
    key_water(110, 39.5); key_water(168, 48.9)
    key_gate(170, False); key_gate(184, True)
    key_water(228, 48.9)
    key_water(270, 40.5); key_water(300, 31.5)
    key_gate(336, True);  key_gate(352, False)
    key_water(360, 32.0)

    # LCD state changes (constant interpolation)
    for f, st in ((1,'NORMAL'), (96,'CAUTION'), (168,'DANGER'), (300,'CAUTION'), (348,'NORMAL')):
        for s2 in STATES:
            for o in lcd_objects(s2):
                o.hide_render = (s2 != st)
                o.keyframe_insert('hide_render', frame=f)
    # LED switching
    for f, (g, y, r) in ((1,(True,False,False)), (96,(False,True,False)),
                         (168,(False,False,True)), (300,(False,True,False)),
                         (348,(True,False,False))):
        set_leds(g, y, r)
        for col, on in (('Green', g), ('Yellow', y), ('Red', r)):
            ob = bpy.data.objects.get(f'LED_{col}_Lens')
            if ob:
                ob.data.materials[0] = MAT[f'LED_{col}_On'] if on else MAT[f'LED_{col}_Off']
                ob.keyframe_insert('hide_render', frame=f)   # keep channel alive

    for ob in (surf, body, piv):
        if ob.animation_data and ob.animation_data.action:
            for fc in ob.animation_data.action.fcurves:
                for kp in fc.keyframe_points:
                    kp.interpolation = 'BEZIER'
    sc.frame_start, sc.frame_end = 1, 360
    return True

if __name__ == '__main__':
    apply_state('NORMAL')
    print('state applied')
