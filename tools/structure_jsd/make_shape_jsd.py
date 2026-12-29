#!/usr/bin/env python3
"""Make the footprint of a vehicle by its own shape instead of a rectangle (a
helicopter: a wide nose, wings and a thin tail; docs/ah-64d-apache-pipeline-plan.md).

PLAN.json comes from tools/blender/vehicle_plan.py: the model from above in cells
of a fifth of a tile with its lowest and highest point in each. Like
make_vehicle_jsd.py this writes 8 structures in the order OneCDirection() reads
them (structure i is world direction (i + 7) % 8: NW, N, NE, E, SE, S, SW, W). A
tile belongs to the vehicle when at least --share of it lies under the vehicle
(the base tile always); each of its 5 x 5 cells gets the height cubes the vehicle
fills there. A tile's four cubes are one storey, 50 pixels:

- where the vehicle's lowest point is less than --solid-under metres above the
  ground it is solid down to the ground: a body on its wheels is hit from any side;
- where all of it is above the storey (a tail boom) only the top cube is filled:
  one sees and shoots through under it;
- with --leave-over what hangs higher than that many metres is no part of it at all:
  one walks under the tail boom (docs/mi-26-halo-pipeline-plan.md, F1),
  nor what then has no hold on the rest (its skid).

The structure's head (armour, flags) comes from the original TNK2_ROT.JSD.

Usage: make_shape_jsd.py PLAN.json TNK2_ROT.JSD OUT.JSD [--share 0.3] [--solid-under 1.2] [--leave-over M] [--preview]
"""

import argparse
import json
import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_tank_jsd as tank  # noqa: E402

CUBES = 4                                    # height cubes of a tile
CUBE_PIXELS = 12.5                           # of a 50 pixel storey
PIXELS_PER_TILE = 20 * math.sqrt(1.5)        # a height of one tile's side on the screen


def cell_masks(plan, solid_under):
    """The plan's cells (forward, right) -> the bits of the cubes the vehicle fills."""
    pixels = PIXELS_PER_TILE / plan['tile_metres']      # of a metre of height
    out = {}
    for f, r, low, high in plan['cells']:
        first = 0 if low < solid_under else int(low * pixels / CUBE_PIXELS)
        last = math.ceil(high * pixels / CUBE_PIXELS) - 1
        first = min(first, CUBES - 1)
        last = max(first, min(last, CUBES - 1))
        out[f, r] = sum(1 << c for c in range(first, last + 1))
    return out


def joined(tiles):
    """Only the tiles that hang together with the base tile, corners count."""
    left = {(t['x'], t['y']) for t in tiles}
    seen, todo = set(), [(0, 0)]
    while todo:
        x, y = todo.pop()
        if (x, y) in left and (x, y) not in seen:
            seen.add((x, y))
            todo += [(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)]
    return [t for t in tiles if (t['x'], t['y']) in seen]


def build(plan, tnk2, share, solid_under, whole=True):
    masks = cell_masks(plan, solid_under)
    reach = max(max(abs(f), abs(r)) for f, r in masks) // 5 + 2
    head0 = tnk2[0]['head']
    body = b''
    footprints = []
    for i in range(8):
        direction = (i + 7) % 8
        fx, fy = tank.STEP[direction]
        unit = math.hypot(fx, fy)
        fx, fy = fx / unit, fy / unit
        rx, ry = -fy, fx                      # right of the front
        tiles = []
        for y in range(-reach, reach + 1):
            for x in range(-reach, reach + 1):
                shape = bytearray(25)
                for cx in range(5):
                    for cy in range(5):
                        px, py = x + (cx - 2) / 5, y + (cy - 2) / 5
                        f = math.floor((px * fx + py * fy + 0.5) * 5 + 1e-6)
                        r = math.floor((px * rx + py * ry + 0.5) * 5 + 1e-6)
                        shape[cx * 5 + cy] = masks.get((f, r), 0)
                base = (x, y) == (0, 0)
                if sum(1 for s in shape if s) < share * 25 and not base:
                    continue
                if base:                      # the full height: aimed at, and what holds the structure
                    shape = bytearray([(1 << CUBES) - 1] * 25)
                tiles.append({'x': x, 'y': y, 'shape': bytes(shape), 'flags': 0, 'hit': 0})
        if not whole:
            tiles = joined(tiles)
        tiles.sort(key=lambda t: (t['x'] != 0 or t['y'] != 0, t['y'], t['x']))   # base tile first
        if len(tiles) > 255:
            raise SystemExit(f'{len(tiles)} tiles, a structure has 255 at most')
        head = bytearray(head0)
        head[3] = len(tiles)
        struct.pack_into('<H', head, 8, i)
        body += bytes(head)
        for t in tiles:
            body += struct.pack('<hbb', t['x'] + t['y'] * tank.WORLD_COLS, t['x'], t['y'])
            body += t['shape'] + bytes([t['flags'], t['hit'], 0])
        footprints.append((direction, tiles))
    header = struct.pack('<4sHHHB3xH', b'J2SD', 8, 8, len(body), 0x02, 0)
    return header + body, footprints


def preview(footprints):
    """Each tile the cubes most of its filled cells have, in hexadecimal; B the base tile."""
    for direction, tiles in footprints:
        pos = {(t['x'], t['y']): t['shape'] for t in tiles}
        xs = [p[0] for p in pos]
        ys = [p[1] for p in pos]
        print(f'{tank.NAMES[direction]}: {len(tiles)} tiles')
        for y in range(min(ys), max(ys) + 1):
            row = ''
            for x in range(min(xs), max(xs) + 1):
                filled = [s for s in pos.get((x, y), b'') if s]
                row += 'B' if (x, y) == (0, 0) else f'{max(set(filled), key=filled.count):x}' if filled else '.'
            print('   ' + row)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('plan', help='PLAN.json of tools/blender/vehicle_plan.py')
    p.add_argument('tnk2', help='the original TNK2_ROT.JSD (the structure\'s head)')
    p.add_argument('out', help='the new JSD to write')
    p.add_argument('--share', type=float, default=0.3, help='the part of a tile under the vehicle that makes it the vehicle\'s')
    p.add_argument('--solid-under', type=float, default=1.2, help='metres above the ground below which a cell is solid down to it')
    p.add_argument('--leave-over', type=float, metavar='M', help='metres above the ground from which on a cell is left out')
    p.add_argument('--preview', action='store_true', help='print the 8 footprints')
    a = p.parse_args()
    with open(a.plan) as f:
        plan = json.load(f)
    if a.leave_over is not None:
        plan['cells'] = [c for c in plan['cells'] if c[2] <= a.leave_over]
    data, footprints = build(plan, tank.read_jsd(a.tnk2), a.share, a.solid_under, a.leave_over is None)
    with open(a.out, 'wb') as f:
        f.write(data)
    if a.preview:
        preview(footprints)
    print(f'{a.out}: {len(data)} bytes, {", ".join(str(len(t)) for _, t in footprints)} tiles')


if __name__ == '__main__':
    main()
