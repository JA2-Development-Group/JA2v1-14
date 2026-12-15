"""Rig the heavy minigunner (stage 3 of docs/heavy-gunner-character-analysis.md).

Input: the work file of heavy_gunner_prepare.py. Output: one file with

  HG_Rig       armature: root, spine, chest, neck, head; clavicle, upper_arm,
               forearm, hand, thigh, shin, foot (.L at +X = the soldier's left,
               .R at -X); gun (carries the minigun, child of root); ik.L/ik.R
               (hand targets on the gun's grips, children of gun);
               pole.L/pole.R (elbow directions, children of root);
  HG_Body      skinned to HG_Rig (automatic weights);
  HG_Backpack  child of the chest bone;
  HG_Gun       child of the gun bone (HG_Barrels stays its child: it spins);
  HG_Belt      ammunition belt: a curve hooked to the backpack's exit, a point
               beside the right hip (child of root) and the gun's feed.

The arms reach the grips by IK (forearm, chain 2) and the hands copy the
target bones' rotation, so whatever the gun bone does the hands stay on it.

  blender -b --python heavy_gunner_rig.py -- <prep.blend> <out.blend>
      [--grip X,Y,Z]  where the right hand holds the rear grip (metres)
"""
import bpy, sys, math
import numpy as np
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = argv[0], argv[1]
opt = dict(zip(argv[2::2], argv[3::2]))
GRIP_R = Vector([float(c) for c in opt.get('--grip', '-0.06,-0.24,1.20').split(',')])

bpy.ops.wm.open_mainfile(filepath=SRC)
scene = bpy.context.scene
body = bpy.data.objects['HG_Body']
pack = bpy.data.objects['HG_Backpack']
gun = bpy.data.objects['HG_Gun']

# joints measured on HG_Body (2.0 m, front -Y, the soldier's left +X)
J = {
    'pelvis': (0, 0.02, 1.00), 'spine': (0, 0.02, 1.15), 'chest': (0, 0.02, 1.35),
    'neck': (0, 0.03, 1.64), 'head': (0, 0.01, 1.74), 'head_top': (0, 0.01, 2.00),
}
for s, k in (('L', 1), ('R', -1)):
    J.update({
        f'clav.{s}': (k * 0.06, 0.03, 1.56), f'shoulder.{s}': (k * 0.31, 0.05, 1.50),
        f'elbow.{s}': (k * 0.43, 0.06, 1.26), f'wrist.{s}': (k * 0.49, -0.02, 1.06),
        f'hand_tip.{s}': (k * 0.50, -0.04, 0.92),
        f'hip.{s}': (k * 0.14, 0.02, 0.97), f'knee.{s}': (k * 0.18, 0.03, 0.54),
        f'ankle.{s}': (k * 0.23, 0.05, 0.13), f'toe.{s}': (k * 0.26, -0.17, 0.03),
    })
BONES = [  # name, head, tail, parent
    ('root', 'pelvis', 'spine', None),
    ('spine', 'spine', 'chest', 'root'),
    ('chest', 'chest', 'neck', 'spine'),
    ('neck', 'neck', 'head', 'chest'),
    ('head', 'head', 'head_top', 'neck'),
]
for s in ('L', 'R'):
    BONES += [
        (f'clavicle.{s}', f'clav.{s}', f'shoulder.{s}', 'chest'),
        (f'upper_arm.{s}', f'shoulder.{s}', f'elbow.{s}', f'clavicle.{s}'),
        (f'forearm.{s}', f'elbow.{s}', f'wrist.{s}', f'upper_arm.{s}'),
        (f'hand.{s}', f'wrist.{s}', f'hand_tip.{s}', f'forearm.{s}'),
        (f'thigh.{s}', f'hip.{s}', f'knee.{s}', 'root'),
        (f'shin.{s}', f'knee.{s}', f'ankle.{s}', f'thigh.{s}'),
        (f'foot.{s}', f'ankle.{s}', f'toe.{s}', f'shin.{s}'),
    ]

# ---------------------------------------------------------------- gun place
# gun local frame (heavy_gunner_prepare.py): origin on the spin axis at the
# receiver plate, barrels -Y. The right hand holds the rear pistol grip; the
# left hand the top frame a hand's width in front of it (the generated arms
# are short: a hold at the front loop is out of the left arm's reach).
empties = {o.name: o for o in bpy.data.objects if o.type == 'EMPTY'}
grip_r_local = empties['grip_R'].location.copy()
gv = np.zeros(len(gun.data.vertices) * 3)
gun.data.vertices.foreach_get('co', gv)
gv = gv.reshape(-1, 3)
y_l = grip_r_local.y - 0.13
band = gv[(np.abs(gv[:, 1] - y_l) < 0.012) & (np.abs(gv[:, 0]) < 0.06)]
grip_l_local = Vector((0, y_l, band[:, 2].max()))
empties['grip_L'].location = grip_l_local
gun.parent = None
gun.matrix_world = Matrix.Translation(GRIP_R - grip_r_local)
bpy.context.view_layer.update()
grip_r_w = gun.matrix_world @ grip_r_local
grip_l_w = gun.matrix_world @ grip_l_local
print('gun origin', tuple(round(c, 3) for c in gun.location),
      'grip_R', tuple(round(c, 3) for c in grip_r_w), 'grip_L', tuple(round(c, 3) for c in grip_l_w))

# ---------------------------------------------------------------- armature
arm_data = bpy.data.armatures.new('HG_Rig')
arm = bpy.data.objects.new('HG_Rig', arm_data)
scene.collection.objects.link(arm)
arm.show_in_front = True
bpy.ops.object.select_all(action='DESELECT')
bpy.context.view_layer.objects.active = arm
arm.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
eb = arm_data.edit_bones
for name, h, t, parent in BONES:
    b = eb.new(name)
    b.head, b.tail = Vector(J[h]), Vector(J[t])
    b.roll = 0
    if parent:
        b.parent = eb[parent]
deform = {n for n, *_ in BONES}
b = eb.new('gun')
b.head = gun.location.copy()
b.tail = gun.location + Vector((0, -0.25, 0))
b.parent = eb['root']
HAND = 0.07  # wrist to the middle of the palm
for s, grip in (('L', grip_l_w), ('R', grip_r_w)):
    sh = Vector(J[f'shoulder.{s}'])
    d = (grip - sh).normalized()
    t = eb.new(f'ik.{s}')
    t.head = grip - d * HAND
    t.tail = grip - d * HAND + d * 0.14
    t.parent = eb['gun']
    p = eb.new(f'pole.{s}')
    k = 1 if s == 'L' else -1
    p.head = Vector((k * 0.75, 0.45, 1.25))
    p.tail = p.head + Vector((0, 0, 0.1))
    p.parent = eb['root']
bpy.ops.object.mode_set(mode='OBJECT')
for b in arm_data.bones:
    b.use_deform = b.name in deform

# ---------------------------------------------------------------- skin
bpy.ops.object.select_all(action='DESELECT')
body.select_set(True)
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.parent_set(type='ARMATURE_AUTO')
empty_w = sum(1 for v in body.data.vertices if not any(g.weight > 0.001 for g in v.groups))
print('vertex groups', len(body.vertex_groups), 'unweighted verts', empty_w, 'of', len(body.data.vertices))


def bone_parent(obj, bone):
    mw = obj.matrix_world.copy()
    obj.parent = arm
    obj.parent_type = 'BONE'
    obj.parent_bone = bone
    bpy.context.view_layer.update()
    obj.matrix_world = mw


bone_parent(pack, 'chest')
bone_parent(gun, 'gun')

# ---------------------------------------------------------------- IK
for s in ('L', 'R'):
    pb = arm.pose.bones[f'forearm.{s}']
    c = pb.constraints.new('IK')
    c.target, c.subtarget = arm, f'ik.{s}'
    c.pole_target, c.pole_subtarget = arm, f'pole.{s}'
    c.pole_angle = math.radians(-90)
    c.chain_count = 2
    h = arm.pose.bones[f'hand.{s}'].constraints.new('COPY_ROTATION')
    h.target, h.subtarget = arm, f'ik.{s}'

# ---------------------------------------------------------------- belt
bpy.context.view_layer.update()
belt_out = empties['belt_out'].matrix_world.translation.copy()
feed = empties['feed'].matrix_world.translation.copy()
mid = Vector((min(belt_out.x, feed.x) - 0.06, (belt_out.y + feed.y) / 2, min(belt_out.z, feed.z) - 0.12))
mid_e = bpy.data.objects.new('belt_mid', None)
mid_e.empty_display_size = 0.03
scene.collection.objects.link(mid_e)
mid_e.location = mid
bone_parent(mid_e, 'root')

prof = bpy.data.curves.new('HG_BeltProfile', 'CURVE')
prof.dimensions = '2D'
sp = prof.splines.new('POLY')
sp.points.add(3)
for i, (x, y) in enumerate(((-0.028, -0.008), (0.028, -0.008), (0.028, 0.008), (-0.028, 0.008))):
    sp.points[i].co = (x, y, 0, 1)
sp.use_cyclic_u = True
prof_o = bpy.data.objects.new('HG_BeltProfile', prof)
scene.collection.objects.link(prof_o)
prof_o.hide_render = True
prof_o.hide_viewport = True

cu = bpy.data.curves.new('HG_Belt', 'CURVE')
cu.dimensions = '3D'
cu.bevel_mode = 'OBJECT'
cu.bevel_object = prof_o
cu.use_fill_caps = True
sp = cu.splines.new('BEZIER')
sp.bezier_points.add(2)
for bp, co in zip(sp.bezier_points, (belt_out, mid, feed)):
    bp.co = co
    bp.handle_left_type = bp.handle_right_type = 'AUTO'
belt = bpy.data.objects.new('HG_Belt', cu)
scene.collection.objects.link(belt)
bmat = bpy.data.materials.new('HG_Belt_mat')
bmat.use_nodes = True
nt = bmat.node_tree
pr = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None) or nt.nodes.new('ShaderNodeBsdfPrincipled')
out = next((n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'), None) or nt.nodes.new('ShaderNodeOutputMaterial')
if not out.inputs['Surface'].is_linked:
    nt.links.new(pr.outputs['BSDF'], out.inputs['Surface'])
pr.inputs['Base Color'].default_value = (0.09, 0.06, 0.02, 1)   # brass rounds in dark links (linear)
pr.inputs['Metallic'].default_value = 0.8
pr.inputs['Roughness'].default_value = 0.5
cu.materials.append(bmat)
for i, target in enumerate((empties['belt_out'], mid_e, empties['feed'])):
    h = belt.modifiers.new(f'hook{i}', 'HOOK')
    h.object = target
    h.vertex_indices_set([i * 3, i * 3 + 1, i * 3 + 2])   # the point and both handles
    h.center = target.matrix_world.translation
    h.matrix_inverse = target.matrix_world.inverted()

bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True)
print('saved', OUT)
