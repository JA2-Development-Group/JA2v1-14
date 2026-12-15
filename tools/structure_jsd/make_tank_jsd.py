#!/usr/bin/env python3
"""Make TNK3_ROT.JSD, the footprint of the player's tank that turns with its hull
(docs/tank-rotating-hull-plan.md, section 5 and stage 2).

The original TNK2_ROT.JSD has one footprint for all 8 directions (its hull never
turns). This file has 8 different ones, in the order OneCDirection() reads them:
structure i is world direction (i + 7) % 8, i.e. NW, N, NE, E, SE, S, SW, W.

- Straight directions: the 18 tiles (3 across, 6 along) of TNK2_ROT.JSD, centred
  across the base tile, FRONT tiles ahead of it and REAR behind; each tile keeps
  its TNK2 shape, turned with the hull.
- Diagonals: the same rectangle turned by 45 degrees; a tile belongs to it when its
  centre lies inside (MARGIN widens or narrows the test). Shapes: full height on
  the middle line, the sloped end shape at both ends, the hull's height elsewhere.

Usage: make_tank_jsd.py TNK2_ROT.JSD OUT.JSD [--preview]
"""

import argparse
import math
import struct

WORLD_COLS = 160
FRONT = 3          # tiles ahead of the base tile
REAR = 2           # tiles behind it
HALF_WIDTH = 1     # tiles to each side
MARGIN = 0.0       # diagonal test: how far past the rectangle a tile centre may lie

# world direction -> (dx, dy) of one step, as DirIncrementer
STEP = [(0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1)]
TILE_PASSABLE = 0x02


def read_jsd(path):
    data = open(path, 'rb').read()
    magic, n, n_stored, size, flags, n_locs = struct.unpack_from('<4sHHHB3xH', data, 0)
    if magic != b'J2SD' or flags & 0x01:
        raise SystemExit(f'{path}: not a plain structure file')
    off = 16
    structures = []
    for _ in range(n_stored):
        head = data[off:off + 16]
        n_tiles = head[3]
        off += 16
        tiles = []
        for _ in range(n_tiles):
            _, x, y = struct.unpack_from('<hbb', data, off)
            tiles.append({'x': x, 'y': y, 'shape': data[off + 4:off + 29],
                          'flags': data[off + 29], 'hit': data[off + 30]})
            off += 32
        structures.append({'head': head, 'tiles': tiles})
    return structures


def rotate_shape(shape, quarter_turns):
    """Turn a 5x5 profile (index x * 5 + y) by 90 degrees clockwise on the map
    (north -> east) as many times as given."""
    cells = list(shape)
    for _ in range(quarter_turns % 4):
        turned = [0] * 25
        for x in range(5):
            for y in range(5):
                # (x, y) around the centre (2, 2): (u, v) -> (-v, u)
                turned[(4 - y) * 5 + x] = cells[x * 5 + y]
        cells = turned
    return bytes(cells)


def tnk2_canonical(tnk2):
    """The TNK2 tiles by (across, along): across -1..1 (right +), along -REAR..FRONT
    (front +), for a hull facing north (front = y - 1, right = x + 1)."""
    tiles = tnk2[0]['tiles']
    xs = [t['x'] for t in tiles]
    ys = [t['y'] for t in tiles]
    cx = (min(xs) + max(xs)) // 2           # middle column
    y_front = min(ys)                        # north end
    out = {}
    for t in tiles:
        across = t['x'] - cx
        along = (y_front + FRONT) - t['y']
        out[(across, along)] = t
    if len(out) != 18 or set(a for a, _ in out) != {-1, 0, 1} or \
            set(f for _, f in out) != set(range(-REAR, FRONT + 1)):
        raise SystemExit('TNK2_ROT.JSD does not have the expected 3x6 tiles')
    return out


def straight_tiles(canon, direction):
    fx, fy = STEP[direction]
    rx, ry = -fy, fx                        # right of the front
    turns = direction // 2                  # N 0, E 1, S 2, W 3
    tiles = []
    for (across, along), t in canon.items():
        tiles.append({'x': across * rx + along * fx, 'y': across * ry + along * fy,
                      'shape': rotate_shape(t['shape'], turns), 'flags': 0, 'hit': t['hit']})
    return tiles


def diagonal_tiles(canon, direction):
    fx, fy = STEP[direction]
    s = math.sqrt(2)
    rx, ry = -fy, fx
    full = canon[(0, 0)]['shape']           # full height (turret)
    hull = canon[(1, 1)]['shape']           # hull height
    end = canon[(0, FRONT)]['shape']        # sloped end, as for a hull facing north
    tiles = []
    for y in range(-FRONT - 2, FRONT + 3):
        for x in range(-FRONT - 2, FRONT + 3):
            along = (x * fx + y * fy) / s
            across = (x * rx + y * ry) / s
            if not (-REAR - 0.5 - MARGIN <= along <= FRONT + 0.5 + MARGIN and
                    abs(across) <= HALF_WIDTH + 0.5 + MARGIN):
                continue
            if along > FRONT - 0.5:
                shape = rotate_shape(end, 0)
            elif along < -REAR + 0.5:
                shape = rotate_shape(end, 2)
            elif abs(across) < 0.75 and -0.5 <= along <= 1.5:
                shape = full
            else:
                shape = hull
            tiles.append({'x': x, 'y': y, 'shape': shape, 'flags': 0, 'hit': 0})
    return tiles


def build(tnk2):
    canon = tnk2_canonical(tnk2)
    head0 = tnk2[0]['head']
    body = b''
    footprints = []
    for i in range(8):
        direction = (i + 7) % 8
        tiles = straight_tiles(canon, direction) if direction % 2 == 0 else diagonal_tiles(canon, direction)
        tiles.sort(key=lambda t: (t['x'] != 0 or t['y'] != 0, t['y'], t['x']))   # base tile first
        if (tiles[0]['x'], tiles[0]['y']) != (0, 0):
            raise SystemExit('no base tile')
        head = bytearray(head0)
        head[3] = len(tiles)
        struct.pack_into('<H', head, 8, i)
        body += bytes(head)
        for t in tiles:
            body += struct.pack('<hbb', t['x'] + t['y'] * WORLD_COLS, t['x'], t['y'])
            body += t['shape'] + bytes([t['flags'], t['hit'], 0])
        footprints.append((direction, tiles))
    header = struct.pack('<4sHHHB3xH', b'J2SD', 8, 8, len(body), 0x02, 0)
    return header + body, footprints


NAMES = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW']


def preview(footprints):
    for direction, tiles in footprints:
        pos = {(t['x'], t['y']) for t in tiles}
        xs = [p[0] for p in pos]
        ys = [p[1] for p in pos]
        print(f'{NAMES[direction]}: {len(tiles)} tiles, x {min(xs)}..{max(xs)}, y {min(ys)}..{max(ys)}')
        fx, fy = STEP[direction]
        for y in range(min(ys), max(ys) + 1):
            row = ''
            for x in range(min(xs), max(xs) + 1):
                if (x, y) == (0, 0):
                    row += 'B'
                elif (x, y) in pos:
                    row += 'F' if (x * fx + y * fy) > (FRONT - 1) * max(abs(fx), abs(fy)) + (fx and fy) else '#'
                else:
                    row += '.'
            print('   ' + row)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('tnk2', help='the original TNK2_ROT.JSD')
    p.add_argument('out', help='the new JSD to write')
    p.add_argument('--preview', action='store_true', help='print the 8 footprints')
    a = p.parse_args()
    data, footprints = build(read_jsd(a.tnk2))
    open(a.out, 'wb').write(data)
    if a.preview:
        preview(footprints)
    print(f'{a.out}: {len(data)} bytes')


if __name__ == '__main__':
    main()
