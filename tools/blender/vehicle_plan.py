# The vehicle seen from above on the tactical map's grid, for a footprint of its
# own shape (tools/structure_jsd/make_shape_jsd.py; docs/ah-64d-apache-pipeline-plan.md):
#   blender -b HULL.blend -P vehicle_plan.py -- --render-json RENDER/render.json
#           --middle X,Y --front-deg DEG --scale 13/10 [--skip main_rotor,...] --out PLAN.json
# Every mesh that renders, but for the --skip ones (names beginning so), is looked
# at in cells of a fifth of a tile, the tiles' 5 x 5 profile in a structure file.
# PLAN.json: "cells" [forward, right, lowest, highest], the cell's numbers counted
# from the corner of the base tile (0-4 lie on it) and its lowest and highest point
# in the game's metres above the ground under the wheels (objects wheel_*, else the
# lowest point of all); "tile_metres" a tile's side in those metres (1 / --scale).
# The other options as vehicle_points.py's.
import argparse
import json
import math
import sys

import bpy
import numpy as np


def args():
    p = argparse.ArgumentParser()
    p.add_argument('--render-json', required=True)
    p.add_argument('--middle', required=True, help='X,Y: the hull middle in model units')
    p.add_argument('--front-deg', type=float, required=True)
    p.add_argument('--scale', default='1')
    p.add_argument('--skip', default='', help='NAME,...: objects left out')
    p.add_argument('--out', required=True)
    return p.parse_args(sys.argv[sys.argv.index('--') + 1:])


def corners(o):
    """The corners of the object's triangles in the world, n x 3 x 3."""
    me = o.data
    me.calc_loop_triangles()
    v = np.empty(len(me.vertices) * 3, np.float32)
    me.vertices.foreach_get('co', v)
    v = v.reshape(-1, 3)
    m = np.array(o.matrix_world)
    v = v @ m[:3, :3].T + m[:3, 3]
    t = np.empty(len(me.loop_triangles) * 3, np.int32)
    me.loop_triangles.foreach_get('vertices', t)
    return v[t.reshape(-1, 3)]


def points(tri, step):
    """Points of the triangles no further than step from each other."""
    out = [tri.reshape(-1, 3)]
    longest = np.max([np.linalg.norm(tri[:, i] - tri[:, (i + 1) % 3], axis=1) for i in range(3)], axis=0)
    n = np.ceil(longest / step).astype(int)
    for k in np.unique(n[n > 1]):
        k = min(int(k), 400)
        some = tri[np.minimum(n, 400) == k]
        i, j = (g.ravel() for g in np.meshgrid(np.arange(k + 1), np.arange(k + 1)))
        ok = i + j <= k
        w = np.stack((i[ok], j[ok], k - i[ok] - j[ok]), 1) / k
        out.append(np.einsum('wc,tcx->twx', w, some).reshape(-1, 3))
    return np.concatenate(out)


def main():
    a = args()
    with open(a.render_json) as f:
        metres = json.load(f)['metres_per_unit']
    num, _, den = a.scale.partition('/')
    tile = float(den or 1) / float(num)            # one tile in the game's metres
    mx, my = (float(v) for v in a.middle.split(','))
    skip = tuple(n for n in a.skip.split(',') if n)
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH' and not o.hide_render
              and not (skip and o.name.startswith(skip))]
    tris = {o.name: corners(o) for o in meshes}
    feet = [t for n, t in tris.items() if n.startswith('wheel_')] or list(tris.values())
    ground = min(t[:, :, 2].min() for t in feet)
    p = np.concatenate([points(t, tile / 5 / metres / 2) for t in tris.values()])
    t = math.radians(a.front_deg)
    fwd = (-math.sin(t), math.cos(t))              # 90 -> -X, 0 -> +Y
    right = (fwd[1], -fwd[0])
    dx, dy, up = p[:, 0] - mx, p[:, 1] - my, (p[:, 2] - ground) * metres
    f = np.floor(((dx * fwd[0] + dy * fwd[1]) * metres / tile + 0.5) * 5).astype(int)
    r = np.floor(((dx * right[0] + dy * right[1]) * metres / tile + 0.5) * 5).astype(int)
    f0, r0 = f.min(), r.min()
    shape = (f.max() - f0 + 1, r.max() - r0 + 1)
    low = np.full(shape, np.inf)
    high = np.full(shape, -np.inf)
    np.minimum.at(low, (f - f0, r - r0), up)
    np.maximum.at(high, (f - f0, r - r0), up)
    cells = [[int(i + f0), int(j + r0), round(float(low[i, j]), 2), round(float(high[i, j]), 2)]
             for i, j in zip(*np.nonzero(np.isfinite(low)))]
    with open(a.out, 'w') as o:
        json.dump({'tile_metres': tile, 'cells': cells}, o)
    print(f'PLAN {len(cells)} cells, forward {f0 / 5:.1f}..{(f.max() + 1) / 5:.1f}, right {r0 / 5:.1f}..{(r.max() + 1) / 5:.1f} tiles, '
          f'up to {up.max():.2f} m, of {", ".join(sorted(tris))}')


main()
