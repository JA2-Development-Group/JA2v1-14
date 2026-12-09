#!/usr/bin/env python3
"""Muzzle flashes and the machine gun's muzzle points for a finished turret file
(docs/tank-hull-and-turret-layers-plan.md, stage 5), e.g. the turret cut out of
TNK2_ROT.STI by extract_turret.py.

For each of the 32 frames the barrel's end is found: the turret's pixel (not a
shadow) farthest in the frame's direction on the screen. Written next to the
turret, on its canvas and with its palette:

- <name>_fla.sti: the cannon's flash just past the barrel's end, 32 x 4 frames
  (the turret's canvas, MARGIN pixels wider each side: a flash may reach past it);
- <name>_mgf.sti: the machine gun's flash, 32 x 2 frames, at MG_ALONG of the way
  from the turret's middle to the barrel's end, MG_SIDE pixels to its right;
- <name>.muzzle.json: that machine gun point per frame, from the anchor.

With --mg-at-end the turret is a machine gun's alone (the Hummer's roof gun,
docs/hummer-turret-plan.md): its flash and muzzle point sit MG_END_PAST
pixels past the barrel's end, and no cannon flash is written.

With --hull the file is a whole classic tank, the hull with the turret on it
(TNK2_ROT.STI, TANK_ROT.STI: the hull stays, the turret turns from frame to
frame, docs/tank-firing-while-moving-plan.md, K2): the frames may be cropped
to their own canvases, so they are put on one canvas (the union), and only the
pixels that differ from the frames' common picture (the hull) count as the
turret.

Usage: turret_flashes.py TURRET.STI OUT_DIR [--mg-at-end] [--hull] [--preview PNG]
"""

import argparse
import copy
import json
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from make_tank_placeholders import (CANNON_FLASH, COLOURS, FRAMES, MG_FLASH, axes,  # noqa: E402
                                    half_direction, nearest)
from sti import STIFile  # noqa: E402

from PIL import ImageDraw  # noqa: E402

SHADOW = 254
FLASH_PAST = 4       # pixels past the barrel's end
MG_ALONG = 0.45
MG_SIDE = 5
MG_END_PAST = 2      # --mg-at-end: pixels past the barrel's end
MARGIN = 12          # the flashes' canvas is the turret's, this much wider each side


def screen_dir(frame):
    front, _ = axes(half_direction(frame))
    dx, dy = 20 * (front[0] - front[1]), 10 * (front[0] + front[1])
    n = math.hypot(dx, dy)
    return dx / n, dy / n


def points(px, mask, w, common=None):
    """The turret's pixels and its middle in canvas pixels of the frame (with
    common, the hull's picture: only the pixels that differ from it)."""
    body = [(i % w, i // w) for i in range(len(px))
            if mask[i] and px[i] != SHADOW and (common is None or common[i] != px[i])]
    xs = sorted(x for x, _ in body)
    ys = sorted(y for _, y in body)
    return body, (xs[len(xs) // 2], ys[len(ys) // 2])


def union_canvas(frames):
    """The frames on one canvas: (width, height, offset x, offset y, [(pixels,
    mask)]), pixels with index 0 where a frame has none."""
    ox = min(f.offset_x for f in frames)
    oy = min(f.offset_y for f in frames)
    w = max(f.offset_x + f.width for f in frames) - ox
    h = max(f.offset_y + f.height for f in frames) - oy
    out = []
    for f in frames:
        px, mask = bytearray(w * h), bytearray(w * h)
        x0, y0 = f.offset_x - ox, f.offset_y - oy
        for y in range(f.height):
            row = (y0 + y) * w + x0
            px[row:row + f.width] = f.pixels[y * f.width:(y + 1) * f.width]
            mask[row:row + f.width] = f.mask[y * f.width:(y + 1) * f.width]
        out.append((px, mask))
    return w, h, ox, oy, out


def common_picture(canvases):
    """Per canvas pixel the value most frames have (-1 transparent)."""
    from collections import Counter
    n = len(canvases[0][0])
    common = [0] * n
    for i in range(n):
        c = Counter(px[i] if mask[i] else -1 for px, mask in canvases)
        common[i] = c.most_common(1)[0][0]
    return common


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('turret', help='the turret STI (32 frames on one canvas)')
    p.add_argument('out_dir')
    p.add_argument('--mg-at-end', action='store_true',
                   help='the machine gun is the barrel: its flash at the barrel end, no cannon flash')
    p.add_argument('--hull', action='store_true',
                   help='a whole classic tank (hull and turret): frames on one canvas, the turret is what differs')
    p.add_argument('--preview', help='a PNG of the turret with both flashes per frame')
    a = p.parse_args()

    tur = STIFile.load(a.turret)
    if len(tur.frames) != FRAMES:
        raise SystemExit(f'{a.turret}: {len(tur.frames)} frames, expected {FRAMES}')
    sizes = {(f.width, f.height, f.offset_x, f.offset_y) for f in tur.frames}
    if len(sizes) != 1 and not a.hull:
        raise SystemExit(f'{a.turret}: the frames are not on one canvas')
    w, h, ox, oy, canvases = union_canvas(tur.frames)
    common = common_picture(canvases) if a.hull else None
    pal = {k: nearest(tur.palette, v) for k, v in COLOURS.items()}

    ends, mgs = [], []
    for i, (px, mask) in enumerate(canvases):
        body, mid = points(px, mask, w, common)
        dx, dy = screen_dir(i)
        end = max(body, key=lambda q: q[0] * dx + q[1] * dy)
        ends.append((end[0] + dx * FLASH_PAST, end[1] + dy * FLASH_PAST))
        if a.mg_at_end:
            mgs.append((end[0] + dx * MG_END_PAST, end[1] + dy * MG_END_PAST))
            continue
        # right of the barrel on the screen: (-dy, dx)
        mgs.append((mid[0] + MG_ALONG * (end[0] - mid[0]) - dy * MG_SIDE,
                    mid[1] + MG_ALONG * (end[1] - mid[1]) + dx * MG_SIDE))

    fw, fh = w + 2 * MARGIN, h + 2 * MARGIN

    def flash(centre, radius):
        img = Image.new('L', (fw, fh), 0)
        d = ImageDraw.Draw(img)
        x, y = centre[0] + MARGIN, centre[1] + MARGIN
        d.ellipse([x - radius, y - radius * 0.75, x + radius, y + radius * 0.75], fill=pal['flash_outer'])
        r = max(1, radius // 2)
        d.ellipse([x - r, y - r * 0.75, x + r, y + r * 0.75], fill=pal['flash_inner'])
        return img

    name = os.path.splitext(os.path.basename(a.turret))[0]
    os.makedirs(a.out_dir, exist_ok=True)
    out = {}
    kinds = [('_fla', ends, CANNON_FLASH), ('_mgf', mgs, MG_FLASH)]
    if a.mg_at_end:
        kinds = kinds[1:]
    for suffix, where, radii in kinds:
        sti = STIFile.load(a.turret)
        while len(sti.frames) < FRAMES * len(radii):
            sti.frames.append(copy.deepcopy(sti.frames[0]))
        for k, frame in enumerate(sti.frames):
            pixels = flash(where[k // len(radii)], radii[k % len(radii)]).tobytes()
            frame.offset_x, frame.offset_y = ox - MARGIN, oy - MARGIN
            frame.replace_pixels(pixels, bytes(255 if q else 0 for q in pixels), fw, fh)
        path = os.path.join(a.out_dir, name + suffix + '.sti')
        sti.save(path)
        out[suffix] = sti
        print(f'{path}: {FRAMES} x {len(radii)} frames {fw}x{fh}')

    muzzle = os.path.join(a.out_dir, name + '.muzzle.json')
    with open(muzzle, 'w', newline='\n') as f:
        json.dump({'framesPerDirection': 1,
                   'muzzle': [[round(x) + ox, round(y) + oy] for x, y in mgs]}, f)
        f.write('\n')
    print(f'{muzzle}: {FRAMES} machine gun muzzle points')

    if a.preview:
        sheet = Image.new('RGBA', (fw * 8, fh * 4), (60, 90, 60, 255))
        for i in range(FRAMES):
            img = Image.new('RGBA', (fw, fh), (0, 0, 0, 0))
            f = tur.frames[i]
            img.alpha_composite(tur.frame_rgba(i), (MARGIN + f.offset_x - ox, MARGIN + f.offset_y - oy))
            if '_fla' in out:
                img.alpha_composite(out['_fla'].frame_rgba(i * len(CANNON_FLASH) + 1))
            img.alpha_composite(out['_mgf'].frame_rgba(i * len(MG_FLASH)))
            sheet.alpha_composite(img, ((i % 8) * fw, (i // 8) * fh))
        sheet.save(a.preview)
        print(f'{a.preview}: the turret with both flashes')


if __name__ == '__main__':
    main()
