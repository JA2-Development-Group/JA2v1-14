"""Animate the rigged heavy minigunner: idle, walk, fire (stage 3 of
docs/heavy-gunner-character-analysis.md).

Input: the file of heavy_gunner_rig.py. Adds leg IK (foot targets and knee
poles, so the feet stay planted while the body moves) and a 'barrels' bone
that spins the barrel cluster, then keys three looping actions, one key per
game frame, in place (the game moves the soldier):

  HG_Idle   8 frames: slow breath, the gun sways a little;
  HG_Walk  12 frames: a heavy, short-step walk (two steps), the body bobs
            and sways, the gun follows the hips with a small lag;
  HG_Fire   8 frames: braced stance, the gun shakes with the recoil, the
            barrels turn 15 degrees a frame (120 degrees a loop: three
            barrels, so the loop is seamless).

  blender -b --python heavy_gunner_animate.py -- <rig.blend> <out.blend>
      [--step 0.5] [--lift 0.09] [--bob 0.025] [--spin 15]
"""
import bpy, sys, math
from mathutils import Vector, Matrix, Quaternion

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = argv[0], argv[1]
opt = dict(zip(argv[2::2], argv[3::2]))
STEP = float(opt.get('--step', 0.5))      # length of one step, metres
LIFT = float(opt.get('--lift', 0.09))     # foot lift in the swing
BOB = float(opt.get('--bob', 0.025))      # up and down of the body
SPIN = float(opt.get('--spin', 15))       # barrel turn per frame, degrees

bpy.ops.wm.open_mainfile(filepath=SRC)
scene = bpy.context.scene
arm = bpy.data.objects['HG_Rig']
barrels = bpy.data.objects['HG_Barrels']
gun = bpy.data.objects['HG_Gun']

# ---------------------------------------------------------------- extra bones
bpy.ops.object.select_all(action='DESELECT')
bpy.context.view_layer.objects.active = arm
arm.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
eb = arm.data.edit_bones
for s in ('L', 'R'):
    k = 1 if s == 'L' else -1
    f = eb.new(f'foot_ik.{s}')
    f.head, f.tail = eb[f'foot.{s}'].head.copy(), eb[f'foot.{s}'].tail.copy()
    p = eb.new(f'knee_pole.{s}')
    p.head = Vector((k * 0.19, -1.0, 0.55))
    p.tail = p.head + Vector((0, 0, 0.1))
b = eb.new('barrels')
b.head = eb['gun'].head.copy()
b.tail = eb['gun'].tail.copy()          # along the barrels: spin about the bone's Y
b.parent = eb['gun']
bpy.ops.object.mode_set(mode='OBJECT')
for n in ('foot_ik.L', 'foot_ik.R', 'knee_pole.L', 'knee_pole.R', 'barrels'):
    arm.data.bones[n].use_deform = False

mw = barrels.matrix_world.copy()
barrels.parent = arm
barrels.parent_type = 'BONE'
barrels.parent_bone = 'barrels'
bpy.context.view_layer.update()
barrels.matrix_world = mw

for s in ('L', 'R'):
    c = arm.pose.bones[f'shin.{s}'].constraints.new('IK')
    c.target, c.subtarget = arm, f'foot_ik.{s}'
    c.pole_target, c.pole_subtarget = arm, f'knee_pole.{s}'
    c.pole_angle = math.radians(-90)
    c.chain_count = 2
    r = arm.pose.bones[f'foot.{s}'].constraints.new('COPY_ROTATION')
    r.target, r.subtarget = arm, f'foot_ik.{s}'

P = arm.pose.bones
REST = {pb.name: pb.bone.matrix_local.copy() for pb in P}
KEYED = ['root', 'spine', 'chest', 'neck', 'head', 'gun', 'barrels',
         'foot_ik.L', 'foot_ik.R']


def reset():
    for pb in P:
        pb.rotation_mode = 'QUATERNION'
        pb.rotation_quaternion = (1, 0, 0, 0)
        pb.location = (0, 0, 0)
        pb.scale = (1, 1, 1)
    bpy.context.view_layer.update()


def turn(name, rot_euler_deg=(0, 0, 0), move=(0, 0, 0)):
    """Rotate a bone about its head (armature axes, degrees) and move it,
    on top of what its parents already do."""
    pb = P[name]
    head = pb.matrix.translation.copy()
    r = Matrix.Rotation(math.radians(rot_euler_deg[2]), 4, 'Z') @ \
        Matrix.Rotation(math.radians(rot_euler_deg[1]), 4, 'Y') @ \
        Matrix.Rotation(math.radians(rot_euler_deg[0]), 4, 'X')
    pb.matrix = Matrix.Translation(head + Vector(move)) @ r @ Matrix.Translation(-head) @ pb.matrix
    bpy.context.view_layer.update()


def foot(s, move):
    P[f'foot_ik.{s}'].matrix = Matrix.Translation(Vector(move)) @ REST[f'foot_ik.{s}']
    bpy.context.view_layer.update()


def spin(deg):
    P['barrels'].rotation_quaternion = Quaternion((0, 1, 0), math.radians(deg))
    bpy.context.view_layer.update()


def key(action, frame):
    for n in KEYED:
        P[n].keyframe_insert('location', frame=frame, group=n)
        P[n].keyframe_insert('rotation_quaternion', frame=frame, group=n)


def make(name, frames, pose):
    act = bpy.data.actions.new(name)
    act.use_fake_user = True
    arm.animation_data_create()
    arm.animation_data.action = act
    for f in range(frames):
        reset()
        pose(f / frames)
        key(act, f + 1)
    act.frame_range = (1, frames)
    print(f'{name}: {frames} frames')
    return act


def sin(t):
    return math.sin(2 * math.pi * t)


def cos(t):
    return math.cos(2 * math.pi * t)


# ---------------------------------------------------------------- idle
def idle(t):
    turn('root', move=(0, 0, -0.01 - 0.004 * (1 - cos(t)) / 2))
    turn('chest', (1.2 * sin(t), 0, 0))
    turn('head', (-0.8 * sin(t), 0, 0))
    turn('gun', (0.8 * sin(t + 0.15), 0, 0.6 * sin(t)), (0, 0, 0.004 * sin(t + 0.15)))


# ---------------------------------------------------------------- walk
# in place: a planted foot slides back under the body (the game moves the
# soldier forward), the other swings forward. Feet closer than the A-pose.
NARROW = 0.05   # each ankle this much nearer the middle while walking


def foot_path(p):
    """Foot offset (world Y: front -Y, and up) at phase p of its own cycle:
    stance 0-0.6 from front to back, swing 0.6-1 back to front."""
    if p < 0.6:
        q = p / 0.6
        return (STEP / 2 - STEP * q) * -1, 0.0
    q = (p - 0.6) / 0.4
    y = -STEP / 2 + STEP * (0.5 - 0.5 * math.cos(math.pi * q))
    return y * -1, LIFT * math.sin(math.pi * q)


def walk(t):
    # body lowest at the double support (feet apart), twice a cycle
    turn('root', (0, 2.0 * sin(t), 3.0 * sin(t)),
         (0.02 * sin(t), 0, -0.035 - BOB * (0.5 + 0.5 * cos(2 * t))))
    turn('spine', (2.5, 0, -2.0 * sin(t)))          # leans into the weight
    turn('chest', (0, 0, -1.5 * sin(t)))
    turn('head', (-2.0, 0, 2.5 * sin(t)))
    turn('gun', (1.0 * sin(2 * t + 0.1), 0, -2.5 * sin(t - 0.08)),
         (0, 0, 0.006 * cos(2 * t + 0.1)))
    for s, ph, k in (('L', 0.0, 1), ('R', 0.5, -1)):
        y, z = foot_path((t + ph) % 1)
        foot(s, (-k * NARROW, y, z))


# ---------------------------------------------------------------- fire
def fire(t):
    kick = 0.5 + 0.5 * cos(4 * t)                   # four kicks a loop
    turn('root', (0, 0, 0), (0, 0.004 * kick, -0.03))
    turn('spine', (3.0 - 0.6 * kick, 0, 0))         # leans into the gun
    turn('chest', (0, 0, 0.4 * sin(2 * t)))
    turn('gun', (0.3 - 1.0 * kick, 0.5 * sin(3 * t), 0.6 * sin(2 * t + 0.3)),   # muzzle climbs
         (0.003 * sin(3 * t + 0.2), 0.014 * kick, 0.004 * kick))
    spin(-SPIN * t * 8)
    for s in ('L', 'R'):
        foot(s, (0, 0, 0))


make('HG_Idle', 8, idle)
make('HG_Walk', 12, walk)
make('HG_Fire', 8, fire)
arm.animation_data.action = bpy.data.actions['HG_Idle']
reset()
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True)
print('saved', OUT)
