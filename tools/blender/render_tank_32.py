"""Render a tank's hull and turret in the game's 32 directions with Blender
(docs/blender-render-settings.md).

Run with Blender in the background, the hull's .blend as the file:

  blender -b Tank_Hull.blend -P tools/blender/render_tank_32.py -- \
      --turret Tank_Turret.blend --out OUT_DIR [--model parts|entire] [--muzzle-reach 4.7]
      [--only hull|turret] [--frames 0,8,16] [--shadow [--shadow-vector -9,1]]

The .blend files are only read; nothing is saved. Writes OUT_DIR/hull_00.png ...
hull_31.png (the hull alone) and OUT_DIR/turret_00.png ... turret_31.png (the
turret alone, its axis on the world's origin at the height where it sits on the
hull), all RESOLUTION x RESOLUTION at 4 times the game's size, the world's
origin (the vehicle's middle on the ground) in the image's middle, and
OUT_DIR/render.json: the scale, and the turret's offset per hull frame in game
pixels (the turret ring's place on the hull, for <turret>.offsets.json).

With --shadow (docs/vehicle-code-shadow-plan.md, S1 D) it renders the shadows
instead: OUT_DIR/hull_shd_00.png ... and turret_shd_00.png ..., each part's
shadow alone on a shadow-catcher ground (Cycles), the part itself invisible,
the same size and anchor as the colour frames; the alpha is the shadow. The
turret's shadow is rendered with the turret over the origin, as its colour
frames: the game draws it at the turret's offset (a flat ground and a sun's
parallel light move a shadow as the ground point under the turret moves).
The sun: --shadow-vector SX,SY, the screen pixels (at the game's size) that
the shadow of a point moves on the ground per metre of the point's height;
the default -9,1 was measured on the mercs' shadows (S_R_STD.STI: a 1.6 m
merc's head's shadow about 15 px left, 2 px down).

Frame k: rotation Z = 45 - k * 11.25 degrees of a vehicle whose front points
along Blender's +Y (the game's north): frame 0 straight up on the screen,
frame 4 the game's north, frame 8 straight right.

The model's own values (MODELS below) were measured in the .blend files:
- parts: Tank_Hull.blend and Tank_Turret.blend (2026-12-10), two models made
  apart: both normalised to about 1.9 units long, the hull's front -X, the
  turret's barrel along -X, the turret scaled onto the hull's ring;
- entire: tank_hull_from_entire.blend and tank_turret_from_entire.blend, one
  model (entire_tank.blend) cut in two in the same coordinates (2026-12-10):
  the ring's middle is the empty circle in the hull's deck (r 0.23), the
  turret stays at its own height and size;
- realistic: tank_realistic_hull.blend and tank_realistic_turret.blend, one
  model (tank_realistic.blend) cut in two the same way (2026-12-11).
"""

import argparse
import json
import math
import os
import sys

import bpy
import mathutils

# --- the game's projection (docs/blender-render-settings.md) ---------------
PX_PER_M_GAME = 40 / math.sqrt(2)      # 28.28 px per metre across the screen
SUPERSAMPLE = 4                        # rendered 4 times larger
PX_PER_M = PX_PER_M_GAME * SUPERSAMPLE  # 113.14
RESOLUTION = 1280                      # the turret's barrel reaches about 570 px
CAMERA_ROT = (60, 0, 45)               # degrees: 30 above the ground, 45 turned
CAMERA_DIST = 30.0

# --- the models (units of the .blend files) --------------------------------
MODELS = {
    'parts': {
        # the hull's front: -X; its turret ring's middle and the ring's top
        'hull_front_deg': 90,          # rotation that turns -X to +Y is -90; front angle of -X is 90
        'hull_middle': (0.0, 0.0),     # the vehicle's middle (the mesh's origin)
        'hull_ring': (0.087, 0.001),   # ring middle (fitted to the ring's inner edge, r 0.266)
        'hull_ring_top': 0.256,        # top of the ring's rim (z)
        # the turret: barrel along -X; axis = middle of its bottom ring (r 0.328)
        'turret_front_deg': 90,
        'turret_axis': (0.4775, 0.0012),
        'turret_barrel_tip_x': -0.951,
        # the turret's ring outer radius on the hull's rim, about 0.30 hull units:
        # turret units -> hull units
        'turret_to_hull': 0.30 / 0.328,
    },
    'entire': {
        'hull_front_deg': 90,
        'hull_middle': (0.1725, 0.0),  # the hull's bounding box: x -0.606..0.951
        'hull_ring': (0.1612, -0.0020),  # the empty circle in the deck, r 0.230
        'hull_ring_top': None,         # the turret sits at its own height (its lowest z)
        'turret_front_deg': 90,
        'turret_axis': (0.1612, -0.0020),  # the same coordinates as the hull
        'turret_barrel_tip_x': -0.952,
        'turret_to_hull': 1.0,
        # the roof machine gun's muzzle (its front-most vertex, left of the roof)
        'mg_tip': (-0.0749, -0.1513, 0.3087),
    },
    'realistic': {
        # tank_realistic.blend (2026-12-11) cut the same way
        # (E:/ToBeMerged/Anims/VEHICLES/tank_realistic/split_script_used.py):
        # the turret is above the deck (z 0.012) within 0.42 of its axis, in
        # front of x -0.2 only the gun
        'hull_front_deg': 90,
        'hull_middle': (0.2224, 0.0),  # the hull's bounding box: x -0.506..0.951
        'hull_ring': (0.172, 0.0),     # the rear arc of the deck's (egg-shaped) hole, r 0.278
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.172, 0.0),
        'turret_barrel_tip_x': -0.952,
        'turret_to_hull': 1.0,
        # the roof (anti-aircraft) machine gun's muzzle
        'mg_tip': (-0.0740, 0.1064, 0.2537),
    },
}


def args():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument('--turret', required=True, help='the turret .blend')
    p.add_argument('--out', required=True)
    p.add_argument('--model', choices=sorted(MODELS), default='parts',
                   help="the model's measured values (MODELS): parts = Tank_Hull/Tank_Turret, "
                        'entire = the halves of entire_tank.blend, realistic = of tank_realistic.blend')
    p.add_argument('--muzzle-reach', type=float, default=4.7,
                   help='metres from the vehicle middle to the muzzle, turret forward '
                        '(4.7 as the classic tank, TANK_MUZZLE_REACH 47)')
    p.add_argument('--only', choices=('hull', 'turret'))
    p.add_argument('--frames', help='only these frames, e.g. 0,8,16')
    p.add_argument('--samples', type=int, default=32, help='EEVEE render samples')
    p.add_argument('--shadow', action='store_true',
                   help='render the parts\' shadows (hull_shd_KK.png, turret_shd_KK.png) instead')
    p.add_argument('--shadow-vector', default='-9,1', metavar='SX,SY',
                   help='screen pixels a shadow moves per metre of height (default -9,1: the mercs\' light)')
    return p.parse_args(argv)


def mesh_objects(scene):
    return [o for o in scene.objects if o.type == 'MESH']


def bounds_z(obj):
    zs = [(obj.matrix_world @ mathutils.Vector(c)).z for c in obj.bound_box]
    return min(zs), max(zs)


def sun_towards(shadow_vector):
    """The direction to the sun (world, +Y north) from the shadow's screen
    move per metre of height: sx = 20 (X + Y), sy = 10 (X - Y) as the turret
    offsets below; a point at height 1 casts its shadow at (X, Y) on the ground,
    the sun lies the other way, 1 up."""
    sx, sy = (float(v) for v in shadow_vector.split(','))
    x = (sx / 20 + sy / 10) / 2
    y = (sx / 20 - sy / 10) / 2
    return mathutils.Vector((-x, -y, 1.0)).normalized()


def setup_shadow_pass(scene, a, parts):
    """Cycles, a shadow catcher on the ground, the parts invisible to the
    camera but casting shadows, a hard sun (S7)."""
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.use_denoising = False
    plane = bpy.data.objects.new('shadow_ground', bpy.data.meshes.new('shadow_ground'))
    size = 40.0
    plane.data.from_pydata([(-size, -size, 0), (size, -size, 0), (size, size, 0), (-size, size, 0)],
                           [], [(0, 1, 2, 3)])
    scene.collection.objects.link(plane)
    plane.is_shadow_catcher = True
    for o in parts:
        o.visible_camera = False
        o.visible_diffuse = o.visible_glossy = o.visible_transmission = False
        o.visible_volume_scatter = False
        o.visible_shadow = True
    for o in list(scene.objects):
        if o.type == 'LIGHT':
            o.hide_render = True
    # no light from the world: it would catch soft shadows under the parts
    bg = scene.world.node_tree.nodes.get('Background') if scene.world else None
    if bg:
        bg.inputs[1].default_value = 0.0
    sun = bpy.data.objects.new('shadow_sun', bpy.data.lights.new('shadow_sun', 'SUN'))
    scene.collection.objects.link(sun)
    sun.data.energy = 4.0
    sun.data.angle = 0.0
    sun.rotation_euler = sun_towards(a.shadow_vector).to_track_quat('Z', 'Y').to_euler()


def main():
    a = args()
    os.makedirs(a.out, exist_ok=True)
    scene = bpy.context.scene
    m = MODELS[a.model]
    mid_x, mid_y = m['hull_middle']

    # metres per unit: the muzzle at --muzzle-reach from the middle, turret forward
    barrel = (m['turret_axis'][0] - m['turret_barrel_tip_x']) * m['turret_to_hull']
    ring_back = m['hull_ring'][0] - mid_x  # the ring lies this far behind the middle (front -X)
    metres = a.muzzle_reach / (barrel - ring_back)

    # the hull: its middle on the origin, standing on z = 0, front along +Y
    hull = mesh_objects(scene)[0]
    hull_zmin, _ = bounds_z(hull)
    pivot = bpy.data.objects.new('vehicle', None)
    scene.collection.objects.link(pivot)
    hull_root = bpy.data.objects.new('hull_root', None)
    scene.collection.objects.link(hull_root)
    hull_root.parent = pivot
    hull_root.rotation_euler = (0, 0, math.radians(-m['hull_front_deg']))
    hull_root.scale = (metres,) * 3
    hull.parent = hull_root
    hull.location = (-mid_x, -mid_y, -hull_zmin)

    # the turret, appended from its file: axis on the origin, on the ring's top
    with bpy.data.libraries.load(a.turret, link=False) as (src, dst):
        dst.objects = list(src.objects)
    turret = None
    for o in dst.objects:
        if o is not None and o.type == 'MESH':
            scene.collection.objects.link(o)
            turret = o
    if turret is None:
        raise SystemExit('no mesh in ' + a.turret)
    tz, _ = bounds_z(turret)
    turret_pivot = bpy.data.objects.new('turret_pivot', None)
    scene.collection.objects.link(turret_pivot)
    turret_root = bpy.data.objects.new('turret_root', None)
    scene.collection.objects.link(turret_root)
    turret_root.parent = turret_pivot
    turret_root.rotation_euler = (0, 0, math.radians(-m['turret_front_deg']))
    s = metres * m['turret_to_hull']
    turret_root.scale = (s,) * 3
    turret.parent = turret_root
    turret.location = (-m['turret_axis'][0], -m['turret_axis'][1], -tz)
    ring_top = tz if m['hull_ring_top'] is None else m['hull_ring_top']
    turret_height = (ring_top - hull_zmin) * metres
    turret_pivot.location = (0, 0, turret_height)

    # camera: orthographic, 30 degrees above the ground, turned 45
    cam = bpy.data.objects.new('game_camera', bpy.data.cameras.new('game_camera'))
    scene.collection.objects.link(cam)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = RESOLUTION / PX_PER_M
    cam.data.clip_start, cam.data.clip_end = 0.1, 100
    rot = [math.radians(v) for v in CAMERA_ROT]
    cam.rotation_euler = rot
    view = mathutils.Euler(rot).to_matrix() @ mathutils.Vector((0, 0, 1))
    cam.location = view * CAMERA_DIST
    scene.camera = cam

    # light of the world (the game's light from the upper left: from the west)
    for o in list(scene.objects):
        if o.type == 'LIGHT':
            o.hide_render = True
    sun = bpy.data.objects.new('game_sun', bpy.data.lights.new('game_sun', 'SUN'))
    scene.collection.objects.link(sun)
    sun.data.energy = 4.0
    sun.data.angle = math.radians(5)
    sun.rotation_euler = (math.radians(40), 0, math.radians(-90))  # shines east: from the west, 50 above
    world = scene.world or bpy.data.worlds.new('World')
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get('Background')
    if bg:
        bg.inputs[0].default_value = (0.35, 0.35, 0.35, 1)
        bg.inputs[1].default_value = 1.0

    # render output
    r = scene.render
    r.engine = 'BLENDER_EEVEE'
    try:
        scene.eevee.taa_render_samples = a.samples
    except AttributeError:
        pass
    r.resolution_x = r.resolution_y = RESOLUTION
    r.resolution_percentage = 100
    r.film_transparent = True
    r.use_motion_blur = False
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA'
    r.image_settings.color_depth = '8'
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.look = 'None'
    scene.view_settings.exposure = 0
    scene.view_settings.gamma = 1

    if a.shadow:
        setup_shadow_pass(scene, a, [hull, turret])
    frames = range(32) if not a.frames else [int(f) for f in a.frames.split(',')]
    for part in ('hull', 'turret'):
        if a.only and a.only != part:
            continue
        hull.hide_render = part != 'hull'
        turret.hide_render = part != 'turret'
        for k in frames:
            z = math.radians(45 - k * 11.25)
            (pivot if part == 'hull' else turret_pivot).rotation_euler = (0, 0, z)
            name = f'{part}_shd_{k:02d}.png' if a.shadow else f'{part}_{k:02d}.png'
            r.filepath = os.path.join(a.out, name)
            bpy.ops.render.render(write_still=True)
            print('rendered', r.filepath, flush=True)

    # the turret's place per hull frame, in game pixels: the ring's middle
    # (in front-+Y vehicle coordinates) turned with the hull
    fx, fy = m['hull_ring'][0] - mid_x, m['hull_ring'][1] - mid_y
    a0 = math.radians(-m['hull_front_deg'])
    vx = (fx * math.cos(a0) - fy * math.sin(a0)) * metres
    vy = (fx * math.sin(a0) + fy * math.cos(a0)) * metres
    offsets = []
    for k in range(32):
        z = math.radians(45 - k * 11.25)
        X = vx * math.cos(z) - vy * math.sin(z)
        Y = vx * math.sin(z) + vy * math.cos(z)
        # game x = 10 X (east), game y = -10 Y (10 units a metre, a tile):
        # sx = 2 (x - y) = 20 (X + Y), sy = x + y = 10 (X - Y)
        sx = (X + Y) * 20
        sy = (X - Y) * 10
        offsets.append([round(sx), round(sy)])
    # the roof machine gun's muzzle per turret frame, in game pixels from the
    # anchor (for turret_flashes.py --mg-points): as the turret is rendered
    mg = []
    if m.get('mg_tip'):
        tx, ty, tz_tip = m['mg_tip']
        a1 = math.radians(-m['turret_front_deg'])
        px = (tx - m['turret_axis'][0]) * s
        py = (ty - m['turret_axis'][1]) * s
        pz = (tz_tip - tz) * s + turret_height
        px, py = px * math.cos(a1) - py * math.sin(a1), px * math.sin(a1) + py * math.cos(a1)
        height_px = PX_PER_M_GAME * math.cos(math.radians(90 - CAMERA_ROT[0]))  # 24.49 px a metre up
        for k in range(32):
            z = math.radians(45 - k * 11.25)
            X = px * math.cos(z) - py * math.sin(z)
            Y = px * math.sin(z) + py * math.cos(z)
            mg.append([round((X + Y) * 20), round((X - Y) * 10 - pz * height_px)])
    info = {
        'metres_per_unit': metres,
        'turret_scale': s,
        'turret_height_m': turret_height,
        'px_per_m_game': PX_PER_M_GAME,
        'supersample': SUPERSAMPLE,
        'resolution': RESOLUTION,
        'anchor': [RESOLUTION // 2, RESOLUTION // 2],
        'turret_offsets': offsets,
        'mg_muzzle': mg,
    }
    if a.shadow:
        info['shadow_vector'] = [float(v) for v in a.shadow_vector.split(',')]
    with open(os.path.join(a.out, 'render.json'), 'w') as f:
        json.dump(info, f, indent=1)
    print('metres per unit', metres, 'turret height', turret_height)


main()
