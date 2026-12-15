"""Render a vehicle of one layer (no turret) in the game's 32 directions with
Blender (docs/blender-render-settings.md), e.g. the chopper motorbike.

Run with Blender in the background, the vehicle's .blend as the file:

  blender -b chopper_male.blend -P tools/blender/render_vehicle_32.py -- \
      --out OUT_DIR --length 2.4 [--front -X] [--frames 0,8,16]

The .blend file is only read; nothing is saved. All its visible meshes are the
vehicle. Writes OUT_DIR/hull_00.png ... hull_31.png, RESOLUTION x RESOLUTION at
4 times the game's size, the world's origin (the middle of the meshes' bounding
box, on the ground) in the image's middle, and OUT_DIR/render.json, for
pack_frames.py --turret ''.

Camera, light, output and frame order are those of render_tank_32.py: frame
k: rotation Z = 45 - k * 11.25 degrees of a vehicle whose front points along
Blender's +Y (the game's north): frame 0 straight up on the screen, frame 4
the game's north, frame 8 straight right.

The size: --length is the vehicle's real length in metres along its front
axis (the bounding box), the model is scaled to it (1 Blender unit = 1 m =
one tile).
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
RESOLUTION = 1280
CAMERA_ROT = (60, 0, 45)               # degrees: 30 above the ground, 45 turned
CAMERA_DIST = 30.0

# the model's front axis -> its turn about Z that brings it to +Y
FRONTS = {'+Y': 0, '-X': -90, '-Y': 180, '+X': 90}


def args():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument('--out', required=True)
    p.add_argument('--length', type=float, required=True,
                   help='the vehicle\'s real length in metres (along its front axis)')
    p.add_argument('--front', choices=sorted(FRONTS), default='-X',
                   help='the axis the model\'s front points along (default -X)')
    p.add_argument('--frames', help='only these frames, e.g. 0,8,16')
    p.add_argument('--samples', type=int, default=32, help='EEVEE render samples')
    return p.parse_args(argv)


def main():
    a = args()
    os.makedirs(a.out, exist_ok=True)
    scene = bpy.context.scene
    meshes = [o for o in scene.objects if o.type == 'MESH' and not o.hide_render]
    if not meshes:
        raise SystemExit('no visible mesh')
    corners = [o.matrix_world @ mathutils.Vector(c) for o in meshes for c in o.bound_box]
    lo = [min(c[i] for c in corners) for i in range(3)]
    hi = [max(c[i] for c in corners) for i in range(3)]
    along = 0 if a.front in ('-X', '+X') else 1
    metres = a.length / (hi[along] - lo[along])

    # the vehicle: its middle on the origin, standing on z = 0, front along +Y
    pivot = bpy.data.objects.new('vehicle', None)
    scene.collection.objects.link(pivot)
    root = bpy.data.objects.new('vehicle_root', None)
    scene.collection.objects.link(root)
    root.parent = pivot
    root.rotation_euler = (0, 0, math.radians(FRONTS[a.front]))
    root.scale = (metres,) * 3
    middle = bpy.data.objects.new('vehicle_middle', None)
    scene.collection.objects.link(middle)
    middle.parent = root
    middle.location = (-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])
    # the meshes' own places stay, now in the middle's coordinates
    for o in scene.objects:
        if o.parent is None and o.type == 'MESH':
            o.parent = middle
            o.matrix_parent_inverse.identity()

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
    sun.rotation_euler = (math.radians(40), 0, math.radians(-90))
    world = scene.world or bpy.data.worlds.new('World')
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get('Background')
    if bg:
        bg.inputs[0].default_value = (0.35, 0.35, 0.35, 1)
        bg.inputs[1].default_value = 1.0
    else:
        world.color = (0.35, 0.35, 0.35)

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

    frames = range(32) if not a.frames else [int(f) for f in a.frames.split(',')]
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        r.filepath = os.path.join(a.out, f'hull_{k:02d}.png')
        bpy.ops.render.render(write_still=True)
        print('rendered', r.filepath, flush=True)

    info = {
        'metres_per_unit': metres,
        'size_m': [(hi[i] - lo[i]) * metres for i in range(3)],
        'px_per_m_game': PX_PER_M_GAME,
        'supersample': SUPERSAMPLE,
        'resolution': RESOLUTION,
        'anchor': [RESOLUTION // 2, RESOLUTION // 2],
    }
    with open(os.path.join(a.out, 'render.json'), 'w') as f:
        json.dump(info, f, indent=1)
    print('metres per unit', metres, 'size', info['size_m'])


main()
