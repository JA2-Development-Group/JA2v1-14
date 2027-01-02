#!/usr/bin/env python3
"""The classic tank's lamps' glow (docs/classic-tank-effects-plan.md, stage 2):
<name>_lgt.png + .png.json for the one-piece pictures TNK2_ROT.STI and
TANK_ROT.STI, drawn by the game unshaded over the picture while the headlights
burn (SHIFT+H), as the M1A2's <hull>_lgt (docs/m1a2-abrams-pipeline-plan.md G4.2).

The hull lies still in a file (only the turret turns from frame to frame), so
each lamp is at one screen place in all 32 frames: vehicles.json tank 2
"lampPoints" placed at the file's hull front (TNK2_ROT north, TANK_ROT west)
with 10 world units a metre (screen x = 2 (dx - dy), y = dx + dy - up x 24.49).
A lamp the turret or the barrel covers in a frame (fewer than 15 of the 25
pixels around it as most frames have them: the renders are noisy) gets no glow
in that frame; a frame
with no lamp in sight is one transparent pixel at the anchor. A lamp just off
the hull's edge (the two pictures' centres differ by a few pixels) is moved
onto the hull.

Usage: classic_lamp_glow.py VEHICLES_DIR OUT_DIR [--radius 5] [--preview PNG]

VEHICLES_DIR holds TNK2_ROT.STI and TANK_ROT.STI (e.g. K:/JA2v1-14_Data/UNSLF/Anims/VEHICLES).
"""

import argparse
import json
import math
import os
import sys
from collections import Counter

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'weapon_redraw'))
from ja2sprite import read_sti  # noqa: E402

FRAMES = 32
# vehicles.json tank 2 "lampPoints": [forward, right, up] metres
LAMPS = ((2.45, -1.5, 0.9), (2.45, 1.5, 0.9))
UNITS_PER_METRE = 10
PIXELS_PER_METRE_UP = 24.4949
SHADOW = 254           # the pictures' shadow index
COLOUR = (255, 246, 214)


def lamp_screen(name, forward, right, up):
    """A hull point's screen offset from the anchor in the file's hull."""
    if name == 'TNK2_ROT':  # front north (-y), right east (+x)
        dx, dy = right * UNITS_PER_METRE, -forward * UNITS_PER_METRE
    else:                   # TANK_ROT: front west (-x), right north (-y)
        dx, dy = -forward * UNITS_PER_METRE, -right * UNITS_PER_METRE
    return 2 * (dx - dy), dx + dy - up * PIXELS_PER_METRE_UP


def pixel(f, sx, sy):
    """The frame's palette index at a screen offset from the anchor (0 outside)."""
    x, y = int(round(sx - f.ox)), int(round(sy - f.oy))
    return f.px[y][x] if 0 <= x < f.w and 0 <= y < f.h else 0


AROUND = [(i, j) for j in range(-2, 3) for i in range(-2, 3)]
SAME_AT_LEAST = 15     # of the 25 pixels around a lamp (the renders are noisy)


def patch(f, sx, sy):
    return [pixel(f, sx + i, sy + j) for i, j in AROUND]


def usual_patch(frames, sx, sy):
    """Each pixel around a lamp as most frames have it."""
    return [Counter(pixel(f, sx + i, sy + j) for f in frames).most_common(1)[0][0] for i, j in AROUND]


def uncovered(f, sx, sy, usual):
    same = sum(a == b for a, b in zip(patch(f, sx, sy), usual))
    return same >= SAME_AT_LEAST and pixel(f, sx, sy) not in (0, SHADOW)


def snap(frames, sx, sy, reach=8):
    """A lamp the measured point puts just off the hull's edge (the two
    pictures' centres differ by a few pixels) moves to the nearest place on
    the hull (most of the 25 pixels around it hull in most frames)."""
    def on_hull(x, y):
        return sum(v not in (0, SHADOW) for v in usual_patch(frames, x, y)) >= 20
    if on_hull(sx, sy):
        return sx, sy
    near = sorted(((i * i + j * j, i, j) for j in range(-reach, reach + 1) for i in range(-reach, reach + 1)))
    for _, i, j in near:
        if on_hull(sx + i, sy + j):
            return sx + i, sy + j
    return sx, sy


def glow(radius):
    """A soft round glow: a solid core, the alpha falling off to the rim."""
    size = 2 * radius + 1
    im = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    for y in range(size):
        for x in range(size):
            d = math.hypot(x - radius, y - radius) / radius
            if d <= 1:
                a = 255 if d <= 0.3 else int(255 * (1 - (d - 0.3) / 0.7) ** 2)
                if a:
                    im.putpixel((x, y), COLOUR + (a,))
    return im


def make(name, frames, radius):
    places = [snap(frames, *lamp_screen(name, *p)) for p in LAMPS]
    # a lamp's look when nothing covers it: the most common pixels around it
    usual = [usual_patch(frames, sx, sy) for sx, sy in places]
    g = glow(radius)
    out = []
    shown = []
    for f in frames:
        lit = [(sx, sy) for (sx, sy), u in zip(places, usual) if uncovered(f, sx, sy, u)]
        shown.append(len(lit))
        if not lit:
            out.append((Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0))
            continue
        left = int(math.floor(min(sx for sx, _ in lit))) - radius
        top = int(math.floor(min(sy for _, sy in lit))) - radius
        right = int(math.ceil(max(sx for sx, _ in lit))) + radius + 1
        bottom = int(math.ceil(max(sy for _, sy in lit))) + radius + 1
        im = Image.new('RGBA', (right - left, bottom - top), (0, 0, 0, 0))
        for sx, sy in lit:
            im.alpha_composite(g, (int(round(sx)) - radius - left, int(round(sy)) - radius - top))
        out.append((im, left, top))
    print(f'{name}: lamps at {[(round(x), round(y)) for x, y in places]}, lit per frame {shown}')
    return out


def write_sheet(frames, out_dir, name):
    width = sum(im.width for im, _, _ in frames)
    height = max(im.height for im, _, _ in frames)
    sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    rects = []
    x = 0
    for im, ox, oy in frames:
        sheet.paste(im, (x, 0))
        rects.append({'x': x, 'y': 0, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
        x += im.width
    sheet.save(os.path.join(out_dir, name + '.png'))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as fh:
        json.dump({'animation': {'framesPerDirection': 1}, 'frames': rects}, fh, indent=1)
    print(f'{name}.png: {len(frames)} frames, sheet {width}x{height}')


def to_rgba(pal, f):
    im = Image.new('RGBA', (f.w, f.h), (0, 0, 0, 0))
    for y in range(f.h):
        for x in range(f.w):
            v = f.px[y][x]
            if v:
                im.putpixel((x, y), (60, 90, 90, 255) if v == SHADOW else pal[v] + (255,))
    return im


def preview(path, sets, picks=(0, 4, 12, 20, 28)):
    """The pictures darkened as at night with the glow over them, x3."""
    cells = []
    for name, pal, frames, lights in sets:
        for k in picks:
            f = frames[k]
            pic = to_rgba(pal, f)
            r, gch, b, a = pic.split()
            dark = Image.merge('RGBA', (r.point(lambda v: v // 3), gch.point(lambda v: v // 3),
                                        b.point(lambda v: v // 3), a))
            im, ox, oy = lights[k]
            left, top = min(f.ox, ox), min(f.oy, oy)
            w = max(f.ox + f.w, ox + im.width) - left
            h = max(f.oy + f.h, oy + im.height) - top
            cell = Image.new('RGBA', (w, h), (25, 30, 25, 255))
            cell.alpha_composite(dark, (f.ox - left, f.oy - top))
            cell.alpha_composite(im, (ox - left, oy - top))
            cells.append(cell.convert('RGB'))
    cw = max(c.width for c in cells)
    ch = max(c.height for c in cells)
    cols = len(picks)
    rows = (len(cells) + cols - 1) // cols
    sheet = Image.new('RGB', (cw * cols, ch * rows), (25, 30, 25))
    for i, c in enumerate(cells):
        sheet.paste(c, ((i % cols) * cw, (i // cols) * ch))
    sheet = sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST)
    sheet.save(path)
    print('preview', path)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('vehicles_dir')
    p.add_argument('out_dir')
    p.add_argument('--radius', type=int, default=5)
    p.add_argument('--preview')
    a = p.parse_args()
    os.makedirs(a.out_dir, exist_ok=True)
    sets = []
    for name in ('TNK2_ROT', 'TANK_ROT'):
        with open(os.path.join(a.vehicles_dir, name + '.STI'), 'rb') as fh:
            pal, frames = read_sti(fh.read())
        if len(frames) != FRAMES:
            raise SystemExit(f'{name}: {len(frames)} frames, expected {FRAMES}')
        lights = make(name, frames, a.radius)
        write_sheet(lights, a.out_dir, name.lower() + '_lgt')
        sets.append((name, pal, frames, lights))
    if a.preview:
        preview(a.preview, sets)


if __name__ == '__main__':
    main()
