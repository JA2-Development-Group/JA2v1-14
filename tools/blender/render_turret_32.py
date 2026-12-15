"""Render a vehicle's roof turret alone in the game's 32 directions with
Blender (docs/blender-render-settings.md), e.g. the Hummer's machine gun
turret (docs/hummer-turret-plan.md).

Run with Blender in the background, the turret's .blend as the file:

  blender -b turret_hummer_blender.blend -P tools/blender/render_turret_32.py -- \
      --out OUT_DIR [--metres-per-unit 1.1] [--front -X] [--frames 0,8,16]
      [--mask-part 2]

The .blend file is only read; nothing is saved. The turret's axis is found by
itself: the middle of a circle fitted to the mesh's lowest vertices (its
bottom ring). The turret turns about that axis, its lowest point on z = 0,
so in every frame the ring's middle on its bottom lies on the anchor, the
image's middle (as the game's turret frames: the roof's place per hull frame
comes from <turret>.offsets.json).

With --mask-part K the mesh is split into its loose parts and the K-th
largest (by vertices; 2 in the Hummer turret: the machine gun with its mount
and ammunition box) is also rendered as a mask, mask_00.png ... mask_31.png:
that part white, the rest hiding it where it stands in front (pack_frames.py
--black-mask then colours it in blacks).

Writes OUT_DIR/turret_00.png ... turret_31.png, RESOLUTION x RESOLUTION at
4 times the game's size, and OUT_DIR/render.json (scale, axis, anchor).
Frame k: rotation Z = 45 - k * 11.25 degrees, the gun along Blender's +Y in
frame 4 (the game's north); frame 0 straight up on the screen.
"""

import argparse
import json
import math
import os
import sys

import bpy
import mathutils
import numpy as np

PX_PER_M_GAME = 40 / math.sqrt(2)      # 28.28 px per metre across the screen
SUPERSAMPLE = 4
PX_PER_M = PX_PER_M_GAME * SUPERSAMPLE  # 113.14
RESOLUTION = 640
CAMERA_ROT = (60, 0, 45)
CAMERA_DIST = 30.0
FRONTS = {'-X': 90, '+X': -90, '+Y': 0, '-Y': 180}  # the front's angle from +Y


def args():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument('--out', required=True)
    p.add_argument('--metres-per-unit', type=float, default=1.1,
                   help='the model\'s scale (1.1: the Hummer turret\'s shield 1.46 m wide)')
    p.add_argument('--front', choices=sorted(FRONTS), default='-X', help='where the gun points in the model')
    p.add_argument('--bottom', type=float, default=0.01,
                   help='height of the slice above the lowest point whose vertices form the ring')
    p.add_argument('--frames', help='only these frames, e.g. 0,8,16')
    p.add_argument('--samples', type=int, default=32)
    p.add_argument('--mask-part', type=int, metavar='K',
                   help='also render mask_KK.png of the K-th largest loose part (1 = largest)')
    return p.parse_args(argv)


def ring_axis(obj, slice_height):
    """The middle of a circle fitted to the lowest vertices (model units)."""
    co = np.empty(len(obj.data.vertices) * 3)
    obj.data.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    zmin = co[:, 2].min()
    p = co[co[:, 2] < zmin + slice_height]

    def fit(q):
        a = np.c_[2 * q[:, 0], 2 * q[:, 1], np.ones(len(q))]
        b = (q[:, :2] ** 2).sum(1)
        cx, cy, c = np.linalg.lstsq(a, b, rcond=None)[0]
        r = math.sqrt(c + cx * cx + cy * cy)
        return cx, cy, r, np.abs(np.hypot(q[:, 0] - cx, q[:, 1] - cy) - r)

    for _ in range(4):  # drop what is not on the circle
        cx, cy, r, res = fit(p)
        p = p[res < np.percentile(res, 70)]
    cx, cy, r, res = fit(p)
    return float(cx), float(cy), float(r), float(zmin), float(res.mean())


def main():
    a = args()
    os.makedirs(a.out, exist_ok=True)
    scene = bpy.context.scene
    obj = [o for o in scene.objects if o.type == 'MESH'][0]
    cx, cy, r, zmin, res = ring_axis(obj, a.bottom)
    print(f'axis ({cx:.4f}, {cy:.4f}), ring r {r:.4f} (fit {res:.4f}), bottom z {zmin:.4f}')

    pivot = bpy.data.objects.new('turret_pivot', None)
    scene.collection.objects.link(pivot)
    root = bpy.data.objects.new('turret_root', None)
    scene.collection.objects.link(root)
    root.parent = pivot
    root.rotation_euler = (0, 0, math.radians(-FRONTS[a.front]))
    root.scale = (a.metres_per_unit,) * 3
    obj.parent = root
    obj.location = (-cx, -cy, -zmin)

    cam = bpy.data.objects.new('game_camera', bpy.data.cameras.new('game_camera'))
    scene.collection.objects.link(cam)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = RESOLUTION / PX_PER_M
    cam.data.clip_start, cam.data.clip_end = 0.1, 100
    rot = [math.radians(v) for v in CAMERA_ROT]
    cam.rotation_euler = rot
    cam.location = (mathutils.Euler(rot).to_matrix() @ mathutils.Vector((0, 0, 1))) * CAMERA_DIST
    scene.camera = cam

    for o in list(scene.objects):
        if o.type == 'LIGHT':
            o.hide_render = True
    sun = bpy.data.objects.new('game_sun', bpy.data.lights.new('game_sun', 'SUN'))
    scene.collection.objects.link(sun)
    sun.data.energy = 4.0
    sun.data.angle = math.radians(5)
    sun.rotation_euler = (math.radians(40), 0, math.radians(-90))  # from the west, 50 above
    world = scene.world or bpy.data.worlds.new('World')
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get('Background')
    if bg:
        bg.inputs[0].default_value = (0.35, 0.35, 0.35, 1)
        bg.inputs[1].default_value = 1.0

    rd = scene.render
    rd.engine = 'BLENDER_EEVEE'
    try:
        scene.eevee.taa_render_samples = a.samples
    except AttributeError:
        pass
    rd.resolution_x = rd.resolution_y = RESOLUTION
    rd.resolution_percentage = 100
    rd.film_transparent = True
    rd.use_motion_blur = False
    rd.image_settings.file_format = 'PNG'
    rd.image_settings.color_mode = 'RGBA'
    rd.image_settings.color_depth = '8'
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.look = 'None'
    scene.view_settings.exposure = 0
    scene.view_settings.gamma = 1

    frames = range(32) if not a.frames else [int(f) for f in a.frames.split(',')]
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        rd.filepath = os.path.join(a.out, f'turret_{k:02d}.png')
        bpy.ops.render.render(write_still=True)
        print('rendered', rd.filepath, flush=True)

    if a.mask_part:
        # split into loose parts; the chosen one emits white, the others hold
        # it out (alpha 0 where they stand in front)
        bpy.context.view_layer.objects.active = obj
        for o in scene.objects:
            o.select_set(o is obj)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.mesh.separate(type='LOOSE')
        bpy.ops.object.mode_set(mode='OBJECT')
        parts = sorted((o for o in scene.objects if o.type == 'MESH'), key=lambda o: -len(o.data.vertices))
        if a.mask_part > len(parts):
            raise SystemExit(f'only {len(parts)} loose parts')
        white = bpy.data.materials.new('mask_white')
        white.use_nodes = True
        nt = white.node_tree
        nt.nodes.clear()
        em = nt.nodes.new('ShaderNodeEmission')
        em.inputs[0].default_value = (1, 1, 1, 1)
        nt.links.new(em.outputs[0], nt.nodes.new('ShaderNodeOutputMaterial').inputs[0])
        hold = bpy.data.materials.new('mask_holdout')
        hold.use_nodes = True
        nt = hold.node_tree
        nt.nodes.clear()
        nt.links.new(nt.nodes.new('ShaderNodeHoldout').outputs[0], nt.nodes.new('ShaderNodeOutputMaterial').inputs[0])
        for i, o in enumerate(parts):
            o.data.materials.clear()
            o.data.materials.append(white if i == a.mask_part - 1 else hold)
            for poly in o.data.polygons:
                poly.material_index = 0
        print('mask part', a.mask_part, 'of', len(parts), 'with', len(parts[a.mask_part - 1].data.vertices), 'vertices')
        for k in frames:
            pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
            rd.filepath = os.path.join(a.out, f'mask_{k:02d}.png')
            bpy.ops.render.render(write_still=True)
            print('rendered', rd.filepath, flush=True)

    with open(os.path.join(a.out, 'render.json'), 'w') as f:
        json.dump({'metres_per_unit': a.metres_per_unit, 'axis': [cx, cy], 'ring_r': r,
                   'px_per_m_game': PX_PER_M_GAME, 'supersample': SUPERSAMPLE,
                   'resolution': RESOLUTION, 'anchor': [RESOLUTION // 2, RESOLUTION // 2]},
                  f, indent=1)


main()
