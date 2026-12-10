#!/usr/bin/env python3
"""Make the footprint of a vehicle that turns while driving, as a rectangle of
tiles around its base tile (e.g. CHOP_ROT.JSD, the chopper motorbike: 1 tile
ahead, 1 behind, none to the sides).

Like make_tank_jsd.py: 8 structures in the order OneCDirection() reads them
(structure i is world direction (i + 7) % 8: NW, N, NE, E, SE, S, SW, W);
straight directions take the tiles of the rectangle, diagonals the tiles whose
centre lies inside the rectangle turned by 45 degrees. The tiles' 5x5 shapes
come from the original TNK2_ROT.JSD: the base tile the full height (the
turret's, here the rider), the others the hull's height, the ends the sloped
end shape.

Usage: make_vehicle_jsd.py TNK2_ROT.JSD OUT.JSD --front 1 --rear 1 --half-width 0 [--preview]
"""

import argparse
import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_tank_jsd as tank  # noqa: E402


def build(tnk2, front, rear, half_width):
    canon = tank.tnk2_canonical(tnk2)
    full = canon[(0, 0)]['shape']
    hull = canon[(1, 1)]['shape']
    end = canon[(0, tank.FRONT)]['shape']   # sloped end, for a vehicle facing north
    head0 = tnk2[0]['head']
    s = math.sqrt(2)
    reach = front + rear + half_width + 2
    body = b''
    footprints = []
    for i in range(8):
        direction = (i + 7) % 8
        fx, fy = tank.STEP[direction]
        rx, ry = -fy, fx
        unit = s if direction % 2 else 1
        turns = direction // 2
        tiles = []
        for y in range(-reach, reach + 1):
            for x in range(-reach, reach + 1):
                along = (x * fx + y * fy) / unit
                across = (x * rx + y * ry) / unit
                if not (-rear - 0.5 <= along <= front + 0.5 and abs(across) <= half_width + 0.5):
                    continue
                if (x, y) == (0, 0):
                    shape = full
                elif along > front - 0.5:
                    shape = tank.rotate_shape(end, turns)
                elif along < -rear + 0.5:
                    shape = tank.rotate_shape(end, turns + 2)
                else:
                    shape = hull
                tiles.append({'x': x, 'y': y, 'shape': shape, 'flags': 0, 'hit': 0})
        tiles.sort(key=lambda t: (t['x'] != 0 or t['y'] != 0, t['y'], t['x']))   # base tile first
        if (tiles[0]['x'], tiles[0]['y']) != (0, 0):
            raise SystemExit('no base tile')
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
    for direction, tiles in footprints:
        pos = {(t['x'], t['y']) for t in tiles}
        xs = [p[0] for p in pos]
        ys = [p[1] for p in pos]
        print(f'{tank.NAMES[direction]}: {len(tiles)} tiles')
        for y in range(min(ys), max(ys) + 1):
            print('   ' + ''.join('B' if (x, y) == (0, 0) else '#' if (x, y) in pos else '.'
                                  for x in range(min(xs), max(xs) + 1)))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('tnk2', help='the original TNK2_ROT.JSD (the tiles\' shapes)')
    p.add_argument('out', help='the new JSD to write')
    p.add_argument('--front', type=int, required=True, help='tiles ahead of the base tile')
    p.add_argument('--rear', type=int, required=True, help='tiles behind it')
    p.add_argument('--half-width', type=int, required=True, help='tiles to each side')
    p.add_argument('--preview', action='store_true', help='print the 8 footprints')
    a = p.parse_args()
    data, footprints = build(tank.read_jsd(a.tnk2), a.front, a.rear, a.half_width)
    open(a.out, 'wb').write(data)
    if a.preview:
        preview(footprints)
    print(f'{a.out}: {len(data)} bytes')


if __name__ == '__main__':
    main()
