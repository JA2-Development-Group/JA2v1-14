"""Render the heavy minigunner's animations in the game's camera
(stage 4 of docs/heavy-gunner-character-analysis.md).

Input: the file of heavy_gunner_animate.py. Renders once, big enough for the
largest size to be tried (heavy_gunner_pack.py scales it down to 1.3-2.0
times a big male): per action, direction and frame

  c_<act>_<d>_<ff>.png   colour (EEVEE, transparent), without the flash
  f_<act>_<d>_<ff>.png   the muzzle flash alone, the soldier as holdout (fire)
  s_<act>_<d>_<ff>.png   shadow: every part flattened on the ground along the
                         light, flat black (Workbench)
  meta.json              pixels per metre, the anchor (the ground point under
                         the soldier) and the muzzle pixel of every frame

The camera is the merc pipeline's (prone throw): ortho, rotation (60, 0, 45);
direction d turns the soldier by 180 - 45 d degrees.

  blender -b <anim.blend> --python heavy_gunner_render.py -- <out dir>
      [--max-scale 2.0] [--actions HG_Idle,HG_Walk,HG_Fire] [--dirs 0,1,...]
      [--frames 1,2] [--size 800]
"""
import bpy, sys, os, math, json
import numpy as np
from mathutils import Vector, Matrix, Euler
from bpy_extras.object_utils import world_to_camera_view

argv = sys.argv[sys.argv.index('--') + 1:]
OUT = argv[0]
opt = dict(zip(argv[1::2], argv[2::2]))
MAX_SCALE = float(opt.get('--max-scale', 2.0))
ACTIONS = opt.get('--actions', 'HG_Idle,HG_Walk,HG_Fire').split(',')
DIRS = [int(x) for x in opt.get('--dirs', '0,1,2,3,4,5,6,7').split(',')]
ONLY_FRAMES = [int(x) for x in opt['--frames'].split(',')] if '--frames' in opt else None
SIZE = int(opt.get('--size', 800))
os.makedirs(OUT, exist_ok=True)

# render density only (heavy_gunner_pack.py measures the big male itself and
# decides the sizes): a big male about 59 game pixels tall, the soldier 2.0 m,
# seen from 30 degrees above (height * sin 60), 4 times the biggest size, so
# every size is scaled down
BIG_MALE_PX = 59.0
HEIGHT_M = 2.0
PX_PER_M_1 = BIG_MALE_PX / (HEIGHT_M * math.sin(math.radians(60)))   # at 1.0 times
PX_PER_M = 4 * MAX_SCALE * PX_PER_M_1
SUN = float(opt.get('--sun', 4.0))
AMBIENT = float(opt.get('--ambient', 0.5))
ANCHOR_FROM_TOP = 0.78        # the anchor's place in the picture, from the top
# shadow along the ground per metre of height, fitted to big male's standing
# shadows (M_R_STD.STI: to the left and a little down, about 0.45 of the
# figure's height long)
SHADOW_DIR = Vector((-0.062, -0.478, -1.0)).normalized()
ANCHOR_FROM_LEFT = 0.55

scene = bpy.context.scene
arm = bpy.data.objects['HG_Rig']
arm.hide_render = True
parts = [bpy.data.objects[n] for n in ('HG_Body', 'HG_Backpack', 'HG_Gun', 'HG_Barrels', 'HG_Belt')]
muzzle = bpy.data.objects['muzzle']

# ---------------------------------------------------------------- camera, light
GAME_ROT = Euler([math.radians(v) for v in (60, 0, 45)])
cam = bpy.data.objects.new('game_cam', bpy.data.cameras.new('game_cam'))
scene.collection.objects.link(cam)
cam.data.type = 'ORTHO'
cam.rotation_euler = GAME_ROT
cam.location = (GAME_ROT.to_matrix() @ Vector((0, 0, 1))) * 30
cam.data.ortho_scale = SIZE / PX_PER_M
cam.data.shift_y = ANCHOR_FROM_TOP - 0.5
cam.data.shift_x = 0.5 - ANCHOR_FROM_LEFT
cam.data.clip_end = 100
scene.camera = cam
sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))
scene.collection.objects.link(sun)
sun.data.energy = SUN
sun.rotation_euler = [math.radians(v) for v in (40, 0, -90)]
w = bpy.data.worlds.new('W')
scene.world = w
w.color = (AMBIENT,) * 3
w.use_nodes = True
for n in w.node_tree.nodes:
    if n.type == 'BACKGROUND':
        n.inputs['Color'].default_value = (AMBIENT, AMBIENT, AMBIENT, 1)
        n.inputs['Strength'].default_value = 1.0
r = scene.render
r.resolution_x = r.resolution_y = SIZE
r.film_transparent = True
scene.view_settings.view_transform = 'Standard'
try:
    scene.eevee.taa_render_samples = 32
except AttributeError:
    pass
shading = scene.display.shading


def pixel(co):
    v = world_to_camera_view(scene, cam, Vector(co))
    return [v.x * SIZE, (1 - v.y) * SIZE]


# ---------------------------------------------------------------- muzzle flash
def flash_mesh():
    """A star of long thin cones along the barrels (-Y of the muzzle empty)
    and a round core; emission, no shadow."""
    import bmesh
    bm = bmesh.new()
    to_front = Matrix.Rotation(math.radians(90), 4, 'X')        # cone +Z -> -Y
    for length, rad, axis, ang in ((0.42, 0.07, 'Z', 0), (0.22, 0.05, 'Z', 40), (0.22, 0.05, 'Z', -40),
                                   (0.2, 0.045, 'X', 40), (0.2, 0.045, 'X', -40)):
        m = Matrix.Rotation(math.radians(ang), 4, axis) @ Matrix.Translation((0, -length / 2, 0)) @ to_front
        # wide at the muzzle (-Z end of the cone), a point at the far end
        bmesh.ops.create_cone(bm, cap_ends=True, segments=10, radius1=rad, radius2=0.0,
                              depth=length, matrix=m)
    bmesh.ops.create_icosphere(bm, subdivisions=2, radius=0.07)
    me = bpy.data.meshes.new('HG_Flash')
    bm.to_mesh(me)
    bm.free()
    mat = bpy.data.materials.new('HG_Flash_mat')
    mat.use_nodes = True
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (1.0, 0.55, 0.15, 1)
    em.inputs['Strength'].default_value = 1.6
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(em.outputs['Emission'], out.inputs['Surface'])
    me.materials.append(mat)
    o = bpy.data.objects.new('HG_Flash', me)
    scene.collection.objects.link(o)
    o.parent = muzzle
    return o


flash = flash_mesh()
flash.hide_render = True


def set_flash(action, f):
    """On the fire loop's kicks (even frames), a different size and turn each."""
    on = action == 'HG_Fire' and f % 2 == 1
    if on:
        k = (f // 2) % 4
        s = (1.0, 0.8, 1.15, 0.9)[k]
        flash.scale = (s, s * (0.9 + 0.1 * k), s)
        flash.rotation_euler = (0, math.radians(37 * f), 0)
    return on


# ---------------------------------------------------------------- shadow
shadow_obj = None


def make_shadow():
    global shadow_obj
    dg = bpy.context.evaluated_depsgraph_get()
    vs, fs = [], []
    base = 0
    for o in parts:
        m = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
        m.transform(o.matrix_world)
        co = np.empty(len(m.vertices) * 3, np.float32)
        m.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3)
        t = co[:, 2] / -SHADOW_DIR.z
        co = co + t[:, None] * np.array(SHADOW_DIR)
        co[:, 2] = 0.001
        vs.append(co)
        for p in m.polygons:
            fs.append([i + base for i in p.vertices])
        base += len(co)
        bpy.data.meshes.remove(m)
    me = bpy.data.meshes.new('HG_Shadow')
    me.from_pydata(np.concatenate(vs).tolist(), [], fs)
    if shadow_obj is None:
        shadow_obj = bpy.data.objects.new('HG_Shadow', me)
        scene.collection.objects.link(shadow_obj)
    else:
        old = shadow_obj.data
        shadow_obj.data = me
        bpy.data.meshes.remove(old)


def render(path, kind):
    if kind in ('c', 'f'):
        r.engine = 'BLENDER_EEVEE'
        for o in parts:
            o.hide_render = False
            o.is_holdout = kind == 'f'
        flash.hide_render = kind != 'f'
        if shadow_obj:
            shadow_obj.hide_render = True
    else:
        r.engine = 'BLENDER_WORKBENCH'
        scene.display.render_aa = 'OFF'
        shading.light = 'FLAT'
        shading.color_type = 'SINGLE'
        shading.single_color = (0, 0, 0)
        for o in parts:
            o.hide_render = True
            o.is_holdout = False
        flash.hide_render = True
        shadow_obj.hide_render = False
    r.filepath = path
    bpy.ops.render.render(write_still=True)


# ---------------------------------------------------------------- render
meta = {'size': SIZE, 'pxPerMetre': PX_PER_M, 'pxPerMetreAt1': PX_PER_M_1,
        'maxScale': MAX_SCALE, 'anchor': pixel((0, 0, 0)), 'actions': {}}
for name in ACTIONS:
    act = bpy.data.actions[name]
    arm.animation_data.action = act
    n = int(act.frame_range[1])
    frames = ONLY_FRAMES or list(range(1, n + 1))
    meta['actions'][name] = {'frames': n, 'muzzle': {}}
    for d in DIRS:
        arm.rotation_euler = (0, 0, math.radians(180 - 45 * d))
        pts = []
        for f in frames:
            scene.frame_set(f)
            bpy.context.view_layer.update()
            pts.append(pixel(muzzle.matrix_world.translation))
            tag = f'{name}_{d}_{f:02d}'
            render(os.path.join(OUT, f'c_{tag}.png'), 'c')
            if set_flash(name, f):
                bpy.context.view_layer.update()
                render(os.path.join(OUT, f'f_{tag}.png'), 'f')
            make_shadow()
            render(os.path.join(OUT, f's_{tag}.png'), 's')
        meta['actions'][name]['muzzle'][str(d)] = pts
        print(name, 'direction', d, flush=True)
with open(os.path.join(OUT, 'meta.json'), 'w', encoding='utf-8') as fh:
    json.dump(meta, fh, indent=1)
print('done', OUT)
