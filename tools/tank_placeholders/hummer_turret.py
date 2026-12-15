#!/usr/bin/env python3
"""Trial roof turret for the Hummer (docs/hummer-turret-plan.md, stage 1), until
the user's own art exists:

- <hull>_tur.sti: a small ring with a machine gun, 32 frames on one canvas,
  frame f = half direction (f + 28) % 32 as the tank's turret (frame 0 the
  gun towards north-west, then clockwise); the ring's middle on the frame's
  anchor, the palette of the hull file;
- <hull>_tur.offsets.json: per hull frame the roof's middle (from the anchor),
  where the game draws the turret: the middle of the body's highest pixels
  (the roof band), shadow pixels left out.

turret_flashes.py then makes the flashes and the muzzle points from the turret.

Usage: hummer_turret.py HUMMER2.STI OUT_DIR [--preview PNG]
"""

import argparse
import copy
import json
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from make_tank_placeholders import FRAMES, axes, convex_hull, half_direction, nearest  # noqa: E402
from sti import STIFile  # noqa: E402

SHADOW = 254
CANVAS = 64                   # square canvas, the anchor in its middle
TILE_X, TILE_Y = 20, 10
RING_R, RING_TOP = 0.42, 5    # ring radius (tiles), height (px)
SHIELD_FROM, SHIELD_TO, SHIELD_HALF, SHIELD_TOP = 0.15, 0.35, 0.32, 11
GUN_FROM, GUN_TO, GUN_Z, GUN_W = 0.1, 1.15, 8, 2
ROOF_BAND = 6                 # px below a column's top that count as roof
ROOF_HIGH = 12                # columns whose top is this close to the highest one

COLOURS = {
    'ring_side': (58, 60, 50),
    'ring_top': (96, 100, 84),
    'shield': (80, 84, 68),
    'gun': (34, 36, 32),
}


def screen(front, right, along, across, z):
    wx = along * front[0] + across * right[0]
    wy = along * front[1] + across * right[1]
    return (CANVAS / 2 + TILE_X * (wx - wy), CANVAS / 2 + TILE_Y * (wx + wy) - z)


def draw_turret(front, right, pal):
    img = Image.new('L', (CANVAS, CANVAS), 0)
    d = ImageDraw.Draw(img)
    ring = [(RING_R * math.cos(t), RING_R * math.sin(t)) for t in (k * math.pi / 12 for k in range(24))]
    low = [screen(front, right, a, c, 0) for a, c in ring]
    high = [screen(front, right, a, c, RING_TOP) for a, c in ring]
    d.polygon(convex_hull(low + high), fill=pal['ring_side'])
    d.polygon(high, fill=pal['ring_top'])
    corners = [(SHIELD_FROM, -SHIELD_HALF), (SHIELD_TO, -SHIELD_HALF), (SHIELD_TO, SHIELD_HALF), (SHIELD_FROM, SHIELD_HALF)]
    shield = [screen(front, right, a, c, z) for a, c in corners for z in (RING_TOP, SHIELD_TOP)]
    d.polygon(convex_hull(shield), fill=pal['shield'])
    d.line([screen(front, right, GUN_FROM, 0, GUN_Z), screen(front, right, GUN_TO, 0, GUN_Z)],
           fill=pal['gun'], width=GUN_W)
    return img


def roof_middle(frame):
    """The roof's middle of a hull frame, in the frame's pixels."""
    w = frame.width
    tops = {}
    for i, (c, m) in enumerate(zip(frame.pixels, frame.mask)):
        if m and c != SHADOW:
            x, y = i % w, i // w
            if x not in tops or y < tops[x]:
                tops[x] = y
    highest = min(tops.values())
    pts = []
    for i, (c, m) in enumerate(zip(frame.pixels, frame.mask)):
        if m and c != SHADOW:
            x, y = i % w, i // w
            if tops[x] <= highest + ROOF_HIGH and y <= tops[x] + ROOF_BAND:
                pts.append((x, y))
    return (sum(x for x, _ in pts) / len(pts), sum(y for _, y in pts) / len(pts))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('hull', help='the hull STI, e.g. HUMMER2.STI (32 frames)')
    p.add_argument('out_dir')
    p.add_argument('--preview', help='a PNG of the hull frames with the turret on the roof')
    a = p.parse_args()

    hull = STIFile.load(a.hull)
    if len(hull.frames) != FRAMES:
        raise SystemExit(f'{a.hull}: {len(hull.frames)} frames, expected {FRAMES}')
    pal = {k: nearest(hull.palette, v) for k, v in COLOURS.items()}

    tur = STIFile.load(a.hull)
    for f, frame in enumerate(tur.frames):
        front, right = axes(half_direction(f))
        pixels = draw_turret(front, right, pal).tobytes()
        frame.offset_x = frame.offset_y = -CANVAS // 2
        frame.replace_pixels(pixels, bytes(255 if q else 0 for q in pixels), CANVAS, CANVAS)

    offsets = []
    for frame in hull.frames:
        rx, ry = roof_middle(frame)
        offsets.append([round(rx) + frame.offset_x, round(ry) + frame.offset_y])

    name = os.path.splitext(os.path.basename(a.hull))[0].lower() + '_tur'
    os.makedirs(a.out_dir, exist_ok=True)
    path = os.path.join(a.out_dir, name + '.sti')
    tur.save(path)
    print(f'{path}: {FRAMES} frames {CANVAS}x{CANVAS}')
    off = os.path.join(a.out_dir, name + '.offsets.json')
    with open(off, 'w', newline='\n') as fh:
        json.dump({'offsets': offsets}, fh)
        fh.write('\n')
    print(f'{off}: the roof per hull frame')

    if a.preview:
        cell = 200
        sheet = Image.new('RGBA', (cell * 8, cell * 4), (60, 90, 60, 255))
        for k, frame in enumerate(hull.frames):
            cx, cy = (k % 8) * cell + cell // 2, (k // 8) * cell + cell * 2 // 3
            sheet.alpha_composite(hull.frame_rgba(k), (cx + frame.offset_x, cy + frame.offset_y))
            t = half_direction(k)                      # turret along the hull's direction
            tf = (t + 4) % FRAMES
            sheet.alpha_composite(tur.frame_rgba(tf), (cx + offsets[k][0] - CANVAS // 2, cy + offsets[k][1] - CANVAS // 2))
        sheet.save(a.preview)
        print(f'{a.preview}: the hull frames with the turret')


if __name__ == '__main__':
    main()
