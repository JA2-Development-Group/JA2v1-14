#!/usr/bin/env python3
"""Move every tile of a structure (JSD) file by whole tiles on the map.

Made for TNKPL_NS.JSD, the north-south hull of the classic player's tank
(docs/tank-two-axis-driving-plan.md): TNK2_ROT.JSD covers x 0..2, y -2..3
around the base tile, off-centre against its picture; moved one tile west
(--dx -1) it covers x -1..1, y -2..3 and turns into TNK_SHT.JSD's footprint
(x -3..2, y -1..1, the east-west hull) by a quarter turn about the base tile.

Each structure keeps its tiles, shapes and flags; the tile now on the base
tile is put first, as the game expects. The file must contain the base tile
after the move.

Usage: shift_jsd.py IN.JSD OUT.JSD --dx N --dy N [--preview]
"""

import argparse
import struct

WORLD_COLS = 160


def shift(data, dx, dy):
    magic, n, n_stored, size, flags, n_locs = struct.unpack_from('<4sHHHB3xH', data, 0)
    if magic != b'J2SD' or flags & 0x01:
        raise SystemExit('not a plain (uncompressed) structure file')
    out = bytearray(data[:16])
    off = 16
    footprints = []
    for _ in range(n_stored):
        head = data[off:off + 16]
        n_tiles = head[3]
        off += 16
        tiles = []
        for _ in range(n_tiles):
            rec = bytearray(data[off:off + 32])
            _, x, y = struct.unpack_from('<hbb', rec, 0)
            x += dx
            y += dy
            struct.pack_into('<hbb', rec, 0, x + y * WORLD_COLS, x, y)
            tiles.append((x, y, bytes(rec)))
            off += 32
        base = [t for t in tiles if (t[0], t[1]) == (0, 0)]
        if not base:
            raise SystemExit('no tile on the base tile after the move')
        tiles = base + [t for t in tiles if (t[0], t[1]) != (0, 0)]
        out += head
        for t in tiles:
            out += t[2]
        footprints.append([(t[0], t[1]) for t in tiles])
    out += data[off:]   # anything after the structures (none in the tank files)
    return bytes(out), footprints


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('src', help='the JSD to read')
    p.add_argument('out', help='the JSD to write')
    p.add_argument('--dx', type=int, default=0, help='tiles east (+) or west (-)')
    p.add_argument('--dy', type=int, default=0, help='tiles south (+) or north (-)')
    p.add_argument('--preview', action='store_true', help='print the first footprint')
    a = p.parse_args()
    data, footprints = shift(open(a.src, 'rb').read(), a.dx, a.dy)
    open(a.out, 'wb').write(data)
    if a.preview:
        pos = set(footprints[0])
        xs = [q[0] for q in pos]
        ys = [q[1] for q in pos]
        print(f'{len(pos)} tiles, x {min(xs)}..{max(xs)}, y {min(ys)}..{max(ys)} (B base tile)')
        for y in range(min(ys), max(ys) + 1):
            print('   ' + ''.join('B' if (x, y) == (0, 0) else '#' if (x, y) in pos else '.'
                                  for x in range(min(xs), max(xs) + 1)))
    print(f'{a.out}: {len(data)} bytes')


if __name__ == '__main__':
    main()
