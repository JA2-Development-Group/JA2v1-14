#!/usr/bin/env python3
"""Placeholder graphics for the player's tank drawn as two layers
(docs/tank-hull-and-turret-layers-plan.md, stage 1): a hull without a turret and
a turret with its barrel, 32 directions each, so the code stages need no final art.

- tnk3_rot.sti: the hull, a box 6 tiles long and 3 wide, with a red strip at the
  front; 3 tiles of it ahead of the point of rotation and 2 behind, as the
  footprint TNK3_ROT.JSD (tools/structure_jsd).
- tnk3_tur.sti: the turret, a box on the point of rotation with a barrel, drawn
  at the height of the hull's top (it lies on the hull in the game).
- tnk3_tur.offsets.json: the turret's offset per hull frame, all [0, 0] (T2).
- tnk3_tur_fla.sti: the cannon's muzzle flash at the barrel's end, 32 x 4 frames
  (stage 5, T5); tnk3_tur_mgf.sti: the machine gun's, 32 x 2 frames, at the
  turret's front right; tnk3_tur.muzzle.json: the machine gun's muzzle point per
  turret frame (where its bullets start).

Both files: 32 frames on the same canvas (T3), frame f = half direction
(f + 28) % 32 (frame 0 north-west, then clockwise in 11.25 degree steps), the
palette and the frame data of TNK2_ROT.STI, which they are made from.

Usage: make_tank_placeholders.py TNK2_ROT.STI OUT_DIR
"""

import argparse
import copy
import json
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from sti import STIFile  # noqa: E402

FRAMES = 32
CANVAS_X, CANVAS_Y = -120, -90        # frame offset (the canvas' top left from the anchor)
CANVAS_W, CANVAS_H = 240, 160
GROUND_X, GROUND_Y = -6, 0            # the point of rotation on the ground, from the anchor
TILE_X, TILE_Y = 20, 10               # screen step of one tile along x / y

HULL_FRONT, HULL_REAR, HULL_HALF = 3.35, 2.35, 1.35     # tiles from the point of rotation
HULL_TOP = 16                                            # pixels
FRONT_STRIP = 0.35                                       # tiles
TURRET_HALF, TURRET_TOP = 0.8, 30
BARREL_FROM, BARREL_TO, BARREL_Z, BARREL_W = 0.7, 3.2, 24, 4
CANNON_FLASH = [5, 10, 8, 4]                             # radius per frame, pixels
MG_ALONG, MG_ACROSS, MG_Z = 0.9, 0.45, 22                # the machine gun's muzzle
MG_FLASH = [4, 3]

COLOURS = {                     # wanted RGB, the nearest palette entry is used
    'hull_side': (64, 70, 54),
    'hull_top': (104, 112, 88),
    'front': (150, 52, 36),
    'turret_side': (84, 90, 72),
    'turret_top': (130, 138, 112),
    'barrel': (40, 42, 36),
    'flash_outer': (240, 140, 30),
    'flash_inner': (255, 240, 170),
}


def half_direction(frame):
    return (frame + 28) % FRAMES


def axes(half_dir):
    a = math.radians(half_dir * 360.0 / FRAMES)
    front = (math.sin(a), -math.cos(a))          # world x, y (north = y - 1)
    right = (math.cos(a), math.sin(a))
    return front, right


def screen(front, right, along, across, z):
    wx = along * front[0] + across * right[0]
    wy = along * front[1] + across * right[1]
    return (GROUND_X - CANVAS_X + TILE_X * (wx - wy),
            GROUND_Y - CANVAS_Y + TILE_Y * (wx + wy) - z)


def convex_hull(points):
    pts = sorted(set(points))
    if len(pts) < 3:
        return pts

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def box(draw, front, right, f0, f1, half, z0, z1, side, top):
    """A box from along f0 to f1, across -half..half, height z0..z1."""
    corners = [(f0, -half), (f1, -half), (f1, half), (f0, half)]
    pts = [screen(front, right, a, c, z) for a, c in corners for z in (z0, z1)]
    draw.polygon(convex_hull(pts), fill=side)
    draw.polygon([screen(front, right, a, c, z1) for a, c in corners], fill=top)


def draw_hull(front, right, pal):
    img = Image.new('L', (CANVAS_W, CANVAS_H), 0)
    d = ImageDraw.Draw(img)
    box(d, front, right, -HULL_REAR, HULL_FRONT, HULL_HALF, 0, HULL_TOP, pal['hull_side'], pal['hull_top'])
    strip = [(HULL_FRONT - FRONT_STRIP, -HULL_HALF), (HULL_FRONT, -HULL_HALF),
             (HULL_FRONT, HULL_HALF), (HULL_FRONT - FRONT_STRIP, HULL_HALF)]
    d.polygon([screen(front, right, a, c, HULL_TOP) for a, c in strip], fill=pal['front'])
    return img


def draw_turret(front, right, pal):
    img = Image.new('L', (CANVAS_W, CANVAS_H), 0)
    d = ImageDraw.Draw(img)
    start = screen(front, right, BARREL_FROM, 0, BARREL_Z)
    end = screen(front, right, BARREL_TO, 0, BARREL_Z)

    def barrel():
        d.line([start, end], fill=pal['barrel'], width=BARREL_W)
    behind = end[1] < start[1]          # pointing away from the viewer
    if behind:
        barrel()
    box(d, front, right, -TURRET_HALF, TURRET_HALF, TURRET_HALF, HULL_TOP, TURRET_TOP,
        pal['turret_side'], pal['turret_top'])
    if not behind:
        barrel()
    return img


def draw_flash(centre, radius, pal):
    img = Image.new('L', (CANVAS_W, CANVAS_H), 0)
    d = ImageDraw.Draw(img)
    x, y = centre
    d.ellipse([x - radius, y - radius * 0.75, x + radius, y + radius * 0.75], fill=pal['flash_outer'])
    r = max(1, radius // 2)
    d.ellipse([x - r, y - r * 0.75, x + r, y + r * 0.75], fill=pal['flash_inner'])
    return img


def cannon_flash(front, right, pal, step):
    return draw_flash(screen(front, right, BARREL_TO + 0.2, 0, BARREL_Z), CANNON_FLASH[step], pal)


def mg_muzzle(front, right):
    return screen(front, right, MG_ALONG, MG_ACROSS, MG_Z)


def mg_flash(front, right, pal, step):
    return draw_flash(mg_muzzle(front, right), MG_FLASH[step], pal)


def nearest(palette, rgb):
    best, best_d = 1, None
    for i, c in enumerate(palette):
        if i in (0, 254, 255):          # transparent, shadow, unused
            continue
        dist = sum((a - b) ** 2 for a, b in zip(c, rgb))
        if best_d is None or dist < best_d:
            best, best_d = i, dist
    return best


def make(template, draw_frame, out_path, per_dir=1):
    """draw_frame(front, right, pal, step); per_dir frames per direction,
    direction after direction."""
    sti = STIFile.load(template)
    if len(sti.frames) != FRAMES:
        raise SystemExit(f'{template}: {len(sti.frames)} frames, expected {FRAMES}')
    pal = {k: nearest(sti.palette, v) for k, v in COLOURS.items()}
    while len(sti.frames) < FRAMES * per_dir:
        sti.frames.append(copy.deepcopy(sti.frames[0]))
    for i, frame in enumerate(sti.frames):
        front, right = axes(half_direction(i // per_dir))
        pixels = draw_frame(front, right, pal, i % per_dir).tobytes()
        mask = bytes(255 if p else 0 for p in pixels)
        frame.offset_x, frame.offset_y = CANVAS_X, CANVAS_Y
        frame.replace_pixels(pixels, mask, CANVAS_W, CANVAS_H)
    sti.save(out_path)
    print(f'{out_path}: {FRAMES} x {per_dir} frames {CANVAS_W}x{CANVAS_H}')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('template', help='TNK2_ROT.STI (palette and frame data)')
    p.add_argument('out_dir')
    a = p.parse_args()
    os.makedirs(a.out_dir, exist_ok=True)
    make(a.template, lambda f, r, p, s: draw_hull(f, r, p), os.path.join(a.out_dir, 'tnk3_rot.sti'))
    make(a.template, lambda f, r, p, s: draw_turret(f, r, p), os.path.join(a.out_dir, 'tnk3_tur.sti'))
    make(a.template, cannon_flash, os.path.join(a.out_dir, 'tnk3_tur_fla.sti'), len(CANNON_FLASH))
    make(a.template, mg_flash, os.path.join(a.out_dir, 'tnk3_tur_mgf.sti'), len(MG_FLASH))
    muzzle = os.path.join(a.out_dir, 'tnk3_tur.muzzle.json')
    points = []
    for i in range(FRAMES):
        x, y = mg_muzzle(*axes(half_direction(i)))
        points.append([round(x) + CANVAS_X, round(y) + CANVAS_Y])
    with open(muzzle, 'w', newline='\n') as f:
        json.dump({'framesPerDirection': 1, 'muzzle': points}, f)
        f.write('\n')
    print(f'{muzzle}: {FRAMES} machine gun muzzle points')
    offsets = os.path.join(a.out_dir, 'tnk3_tur.offsets.json')
    with open(offsets, 'w', newline='\n') as f:
        json.dump({'offsets': [[0, 0]] * FRAMES}, f)
        f.write('\n')
    print(f'{offsets}: {FRAMES} x [0, 0]')


if __name__ == '__main__':
    main()
