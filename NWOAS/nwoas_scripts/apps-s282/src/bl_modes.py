# bl_modes.py: Blender on the Mac mini - viewport shading modes, EEVEE and Cycles CPU renders, timings.  Prints NWBL lines.
import bpy, gpu, time, os, traceback
OUT = r'C:\NWOAS\apps\bl' + ('5' if bpy.app.version[0] >= 5 else '')
os.makedirs(OUT, exist_ok=True)
steps = []
def log(*a):
    print('NWBL', *a, flush=True)
def view3d():
    for w in bpy.context.window_manager.windows:
        for a in w.screen.areas:
            if a.type == 'VIEW_3D':
                return w, a
    return None, None
def shot(name):
    try:
        bpy.ops.screen.screenshot(filepath=os.path.join(OUT, name + '.png'))
        log('shot', name, 'ok')
    except Exception as e:
        log('shot', name, 'FAIL', e)
def set_mode(m):
    w, a = view3d()
    a.spaces[0].shading.type = m
    for r in a.regions:
        r.tag_redraw()
    log('mode', m)
def render(engine, name, samples):
    try:
        s = bpy.context.scene
        try: s.render.engine = engine
        except TypeError: s.render.engine = 'BLENDER_EEVEE'
        s.render.resolution_x, s.render.resolution_y = 960, 540
        if engine == 'CYCLES':
            s.cycles.device = 'CPU'; s.cycles.samples = samples
        s.render.filepath = os.path.join(OUT, name + '.png')
        t = time.time(); bpy.ops.render.render(write_still=True)
        log('render', engine, 'ok', 'seconds=%.1f' % (time.time() - t), 'file=%d' % os.path.getsize(s.render.filepath))
    except Exception as e:
        log('render', engine, 'FAIL', repr(e)); traceback.print_exc()
plan = [lambda: (log('backend', gpu.platform.backend_type_get(), '|', gpu.platform.renderer_get(), '|', gpu.platform.version_get()), bpy.ops.wm.splash() if False else None),
        lambda: set_mode('SOLID'), lambda: shot('solid'),
        lambda: set_mode('WIREFRAME'), lambda: shot('wire'),
        lambda: set_mode('MATERIAL'), lambda: shot('material'),
        lambda: set_mode('RENDERED'), lambda: shot('rendered'),
        lambda: set_mode('SOLID'),
        lambda: render('BLENDER_WORKBENCH', 'r-workbench', 0),
        lambda: render('BLENDER_EEVEE_NEXT', 'r-eevee', 0),
        lambda: render('CYCLES', 'r-cycles', 16),
        lambda: (log('done'), bpy.ops.wm.quit_blender())]
i = [0]
def tick():
    try:
        plan[i[0]]()
    except Exception as e:
        log('step', i[0], 'FAIL', repr(e)); traceback.print_exc()
    i[0] += 1
    return 4.0 if i[0] < len(plan) else None
bpy.app.timers.register(tick, first_interval=8.0)
