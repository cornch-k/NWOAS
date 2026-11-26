# bl_shadow.py: small scenes (ground + cube + one light) rendered with EEVEE and Cycles-CPU, one pair per light type.
import bpy, os, math, time, traceback
OUT = r'C:\NWOAS\apps\bl3'
os.makedirs(OUT, exist_ok=True)
def log(*a): print('NWBL', *a, flush=True)
def scene(kind):
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
    bpy.ops.mesh.primitive_plane_add(size=12)
    bpy.ops.mesh.primitive_cube_add(size=2, location=(0, 0, 1.2))
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.8, location=(2.5, 1.0, 0.8)); bpy.ops.object.shade_smooth()
    if kind == 'SUN':
        bpy.ops.object.light_add(type='SUN', location=(4, -4, 8)); l = bpy.context.object; l.data.energy = 4.0; l.rotation_euler = (math.radians(50), 0, math.radians(30))
    elif kind == 'POINT':
        bpy.ops.object.light_add(type='POINT', location=(3, -3, 5)); bpy.context.object.data.energy = 1500
    elif kind == 'SPOT':
        bpy.ops.object.light_add(type='SPOT', location=(4, -4, 6)); l = bpy.context.object; l.data.energy = 3000; l.rotation_euler = (math.radians(50), 0, math.radians(45))
    else:
        bpy.ops.object.light_add(type='AREA', location=(3, -3, 5)); l = bpy.context.object; l.data.energy = 1500; l.data.size = 2; l.rotation_euler = (math.radians(40), 0, math.radians(45))
    bpy.ops.object.camera_add(location=(9, -9, 7), rotation=(math.radians(60), 0, math.radians(45))); bpy.context.scene.camera = bpy.context.object
    w = bpy.context.scene.world or bpy.data.worlds.new('w'); bpy.context.scene.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (0.05, 0.05, 0.05, 1)
def render(engine, name):
    s = bpy.context.scene
    try: s.render.engine = engine
    except TypeError: s.render.engine = 'BLENDER_EEVEE'
    s.render.resolution_x, s.render.resolution_y = 640, 360
    if engine == 'CYCLES': s.cycles.device = 'CPU'; s.cycles.samples = 24
    s.render.filepath = os.path.join(OUT, name + '.png'); t = time.time(); bpy.ops.render.render(write_still=True)
    log('render', name, 'ok seconds=%.1f' % (time.time() - t))
kinds = ['SUN', 'POINT', 'SPOT', 'AREA']
plan = []
for k in kinds:
    plan += [(lambda k=k: scene(k)), (lambda k=k: render('BLENDER_EEVEE_NEXT', k.lower() + '-eevee')), (lambda k=k: render('CYCLES', k.lower() + '-cycles'))]
plan += [lambda: (log('done'), bpy.ops.wm.quit_blender())]
i = [0]
def tick():
    try: plan[i[0]]()
    except Exception as e: log('step', i[0], 'FAIL', repr(e)); traceback.print_exc()
    i[0] += 1
    return 2.0 if i[0] < len(plan) else None
bpy.app.timers.register(tick, first_interval=6.0)
