# bl_heavy.py: a heavier procedural scene (materials, sun shadows, sky, ~400k faces), EEVEE vs Cycles-CPU stills, viewport fps.
import bpy, gpu, time, os, math, random, traceback
OUT = r'C:\NWOAS\apps\bl2'
os.makedirs(OUT, exist_ok=True)
def log(*a): print('NWBL', *a, flush=True)
def mat(name, color, metallic=0.0, rough=0.5, emit=0.0, trans=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color, 1); b.inputs['Metallic'].default_value = metallic; b.inputs['Roughness'].default_value = rough
    if emit: b.inputs['Emission Color'].default_value = (*color, 1); b.inputs['Emission Strength'].default_value = emit
    if trans: b.inputs['Transmission Weight'].default_value = trans
    return m
def build():
    random.seed(7)
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
    bpy.ops.mesh.primitive_plane_add(size=40); g = bpy.context.object; g.data.materials.append(mat('ground', (0.35, 0.35, 0.38), 0, 0.8))
    mats = [mat('red', (0.8, 0.1, 0.1)), mat('gold', (1.0, 0.76, 0.33), 1.0, 0.2), mat('blue', (0.1, 0.2, 0.9), 0, 0.1), mat('glass', (1, 1, 1), 0, 0.02, 0, 1.0), mat('lamp', (0.2, 1.0, 0.3), 0, 0.5, 6.0)]
    faces = 0
    for i in range(36):
        x, y = (i % 6 - 2.5) * 3.0, (i // 6 - 2.5) * 3.0
        k = i % 3
        if k == 0: bpy.ops.mesh.primitive_uv_sphere_add(segments=64, ring_count=32, radius=1.0, location=(x, y, 1.0))
        elif k == 1: bpy.ops.mesh.primitive_torus_add(major_segments=96, minor_segments=48, location=(x, y, 0.6))
        else: bpy.ops.mesh.primitive_monkey_add(size=1.6, location=(x, y, 1.0))
        o = bpy.context.object; o.data.materials.append(mats[i % len(mats)])
        md = o.modifiers.new('sub', 'SUBSURF'); md.levels = 2; md.render_levels = 2
        bpy.ops.object.shade_smooth()
        o.rotation_euler = (0, 0, random.random() * 6.28)
        o.keyframe_insert('rotation_euler', frame=1); o.rotation_euler = (0, 0, o.rotation_euler[2] + 6.28); o.keyframe_insert('rotation_euler', frame=120)
    bpy.ops.object.light_add(type='SUN', location=(5, -5, 10)); s = bpy.context.object; s.data.energy = 4.0; s.rotation_euler = (math.radians(50), 0, math.radians(30))
    bpy.ops.object.camera_add(location=(14, -14, 10), rotation=(math.radians(60), 0, math.radians(45))); bpy.context.scene.camera = bpy.context.object
    w = bpy.context.scene.world or bpy.data.worlds.new('w'); bpy.context.scene.world = w; w.use_nodes = True
    nt = w.node_tree; sky = nt.nodes.new('ShaderNodeTexSky'); nt.links.new(sky.outputs[0], nt.nodes['Background'].inputs[0])
    dg = bpy.context.evaluated_depsgraph_get()
    for o in bpy.context.scene.objects:
        if o.type == 'MESH': faces += len(o.evaluated_get(dg).data.polygons)
    log('scene objects=%d evaluated_faces=%d' % (len(bpy.context.scene.objects), faces))
def view3d():
    for w in bpy.context.window_manager.windows:
        for a in w.screen.areas:
            if a.type == 'VIEW_3D': return w, a
def shot(name):
    try: bpy.ops.screen.screenshot(filepath=os.path.join(OUT, name + '.png')); log('shot', name, 'ok')
    except Exception as e: log('shot', name, 'FAIL', e)
def mode(m):
    w, a = view3d(); a.spaces[0].shading.type = m; a.spaces[0].region_3d.view_perspective = 'CAMERA'; log('mode', m)
def render(engine, name, samples):
    try:
        s = bpy.context.scene; s.render.engine = engine; s.render.resolution_x, s.render.resolution_y = 960, 540
        if engine == 'CYCLES': s.cycles.device = 'CPU'; s.cycles.samples = samples
        s.render.filepath = os.path.join(OUT, name + '.png'); t = time.time(); bpy.ops.render.render(write_still=True)
        log('render', engine, 'ok seconds=%.1f file=%d' % (time.time() - t, os.path.getsize(s.render.filepath)))
    except Exception as e: log('render', engine, 'FAIL', repr(e)); traceback.print_exc()
fr = {'n': 0, 't': 0.0}
def on_frame(scene, dg=None): fr['n'] += 1
def play_start(m):
    mode(m); fr['n'] = 0; fr['t'] = time.time(); bpy.context.scene.frame_end = 100000
    w, a = view3d()
    with bpy.context.temp_override(window=w, area=a): bpy.ops.screen.animation_play()
def play_stop(m):
    dt = time.time() - fr['t']; w, a = view3d()
    with bpy.context.temp_override(window=w, area=a): bpy.ops.screen.animation_cancel(restore_frame=False)
    log('viewport fps mode=%s frames=%d seconds=%.1f fps=%.1f' % (m, fr['n'], dt, fr['n'] / dt))
bpy.app.handlers.frame_change_post.append(on_frame)
plan = [(lambda: log('backend', gpu.platform.renderer_get(), '|', gpu.platform.version_get()), 2), (build, 6),
        (lambda: play_start('SOLID'), 20), (lambda: play_stop('SOLID'), 2), (lambda: shot('solid'), 3),
        (lambda: play_start('MATERIAL'), 30), (lambda: play_stop('MATERIAL'), 2), (lambda: shot('material'), 3),
        (lambda: play_start('RENDERED'), 30), (lambda: play_stop('RENDERED'), 2), (lambda: shot('rendered'), 3),
        (lambda: mode('SOLID'), 3), (lambda: render('BLENDER_EEVEE_NEXT', 'r-eevee', 0), 4), (lambda: render('CYCLES', 'r-cycles', 32), 4),
        (lambda: (log('done'), bpy.ops.wm.quit_blender()), 1)]
i = [0]
def tick():
    f, wait = plan[i[0]]
    try: f()
    except Exception as e: log('step', i[0], 'FAIL', repr(e)); traceback.print_exc()
    i[0] += 1
    return float(wait) if i[0] < len(plan) else None
bpy.app.timers.register(tick, first_interval=8.0)
