#!/usr/bin/env python3
"""A trial hull in 32 directions from one picture of it (the hull cut out of
TNK2_ROT.STI by extract_turret.py --hull), for the two-layer tank
(docs/tank-hull-and-turret-layers-plan.md).

The hull is taken as a box (BOX: centre, half width across x, half length along
y, height, in tiles and pixels, measured off the picture); the picture is
projected onto the box as a texture:

- the top, the east side and the south end are seen in the picture;
- the west side is the east side mirrored (the hull is symmetric), the north end
  the south end mirrored (an approximation: front and rear differ).

Each of the 32 frames turns the box around the anchor (the soldier's position,
also the turret's axis) and draws it by casting a ray per pixel in the game's
projection (one tile = 20 px across and 10 px down, heights in pixels); the hit
face's point is looked up in the picture. Where the picture has nothing (the box
is bigger than the real hull there) the pixel stays empty, so the outline keeps
the hull's shape. The shadow is the box's, cast on the ground in a fixed light
(LIGHT, the shift on the ground per pixel of height).

Frame f shows half direction (f + 28) % 32 (frame 0 north-west, then clockwise);
the hull in the picture faces SOURCE_FRONT (half directions).

Usage: hull_3d.py HULL.STI TEMPLATE.STI OUT.STI [--preview PNG]
TEMPLATE: a 32 frame STI with the palette (TNK2_ROT.STI).
"""

import argparse
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from sti import STIFile  # noqa: E402

FRAMES = 32
SHADOW = 254
T = -1

BOX = dict(cx=0.16, cy=0.16, a=1.37, b=2.9, h=25.0)     # measured off TNK2's hull
LIGHT = (0.019, 0.049)                                   # ground shift per pixel of height
SOURCE_FRONT = 0                                         # north
CANVAS = (-170, -130, 340, 250)                          # x, y, w, h around the anchor
SHADOW_STEPS = 12


def load_hull(path):
    f = STIFile.load(path).frames[0]
    pic = {}
    for y in range(f.height):
        for x in range(f.width):
            i = y * f.width + x
            if f.mask[i] and f.pixels[i] != SHADOW:
                pic[(x + f.offset_x, y + f.offset_y)] = f.pixels[i]
    return pic


def project(x, y, z):
    return 20 * (x - y), 10 * (x + y) - z


def sample(pic, x, y, z):
    sx, sy = project(x, y, z)
    return pic.get((int(math.floor(sx + 0.5)), int(math.floor(sy + 0.5))), T)


def render(pic, angle):
    """One frame: the hull turned by angle (radians, clockwise on the map)."""
    cx, cy, a, b, h = BOX['cx'], BOX['cy'], BOX['a'], BOX['b'], BOX['h']
    c, s = math.cos(angle), math.sin(angle)
    x0, y0, w, hh = CANVAS
    out = [T] * (w * hh)

    def to_source(x, y):          # target world -> source world (turn back)
        return x * c + y * s, -x * s + y * c

    def in_footprint(x, y):
        u, v = to_source(x, y)
        return abs(u - cx) <= a and abs(v - cy) <= b

    for py in range(hh):
        sy = y0 + py
        for px in range(w):
            sx = x0 + px
            uu = sx / 20.0
            # the ray: z free; x = (uu + (sy + z)/10)/2, y = ((sy + z)/10 - uu)/2,
            # in the source frame linear in z: p0 + z * d
            bx, by = (uu + sy / 10.0) / 2, (sy / 10.0 - uu) / 2
            p0 = to_source(bx, by)
            d = to_source(0.05, 0.05)
            lo, hi, face_hi = 0.0, h, 'top'
            ok = True
            for k, (centre, half, name_neg, name_pos) in enumerate(
                    ((cx, a, 'west', 'east'), (cy, b, 'north', 'south'))):
                p, dz = p0[k], d[k]
                if abs(dz) < 1e-12:
                    if abs(p - centre) > half:
                        ok = False
                    continue
                z1 = (centre - half - p) / dz
                z2 = (centre + half - p) / dz
                n1, n2 = name_neg, name_pos
                if z1 > z2:
                    z1, z2, n1, n2 = z2, z1, n2, n1
                lo = max(lo, z1)
                if z2 < hi:
                    hi, face_hi = z2, n2
            value = T
            if ok and lo <= hi:
                z = hi
                x, y = p0[0] + d[0] * z, p0[1] + d[1] * z
                if face_hi == 'west':
                    x = 2 * cx - x
                elif face_hi == 'north':
                    y = 2 * cy - y
                value = sample(pic, x, y, z)
            if value == T:
                # the ground: in the box's shadow?
                gx, gy = bx, by       # z = 0
                for step in range(SHADOW_STEPS + 1):
                    zz = h * step / SHADOW_STEPS
                    if in_footprint(gx - LIGHT[0] * zz, gy - LIGHT[1] * zz):
                        value = SHADOW
                        break
            out[py * w + px] = value
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('hull', help='the hull alone, one frame (extract_turret.py --hull)')
    p.add_argument('template', help='a 32 frame STI with the palette (TNK2_ROT.STI)')
    p.add_argument('out')
    p.add_argument('--preview', help='a PNG of 8 directions (every 4th frame)')
    a = p.parse_args()

    pic = load_hull(a.hull)
    sti = STIFile.load(a.template)
    if len(sti.frames) != FRAMES:
        raise SystemExit(f'{a.template}: {len(sti.frames)} frames, expected {FRAMES}')
    x0, y0, w, h = CANVAS
    frames = []
    for i in range(FRAMES):
        half = (i + 28) % FRAMES
        frames.append(render(pic, math.radians((half - SOURCE_FRONT) * 360.0 / FRAMES)))
        print(f'frame {i} done', end='\r')
    # one canvas: the union of all frames
    used = [i for fr in frames for i, v in enumerate(fr) if v != T]
    bx0 = min(i % w for i in used)
    bx1 = max(i % w for i in used) + 1
    by0 = min(i // w for i in used)
    by1 = max(i // w for i in used) + 1
    cw, ch = bx1 - bx0, by1 - by0
    for frame, data in zip(sti.frames, frames):
        pixels = bytearray(cw * ch)
        mask = bytearray(cw * ch)
        for yy in range(ch):
            for xx in range(cw):
                v = data[(by0 + yy) * w + bx0 + xx]
                if v != T:
                    pixels[yy * cw + xx] = v
                    mask[yy * cw + xx] = 255
        frame.offset_x, frame.offset_y = x0 + bx0, y0 + by0
        frame.replace_pixels(bytes(pixels), bytes(mask), cw, ch)
    sti.save(a.out)
    print(f'{a.out}: {FRAMES} frames {cw}x{ch}, offset {x0 + bx0}, {y0 + by0}')

    if a.preview:
        sheet = Image.new('RGBA', (cw * 4, ch * 2), (60, 90, 60, 255))
        for k in range(8):
            img = sti.frame_rgba(k * 4)
            sheet.alpha_composite(img, ((k % 4) * cw, (k // 4) * ch))
        sheet.save(a.preview)
        print(f'{a.preview}: frames 0, 4, ... 28')


if __name__ == '__main__':
    main()
