#!/usr/bin/env python3
"""Trial recoil frames of a turret's barrel (docs/tank-recoil-plan.md, stage 2):
<name>_rcl.sti next to the turret <name>.sti, until the user's own art exists.

For each of the 32 turret frames the barrel is found from its end (as in
turret_flashes.py, the turret's pixel farthest along the frame's screen
direction): the turret's pixels (not shadow) at most BARREL_HALF pixels from
the line through the end, back to BARREL_FROM of the way from the turret's
middle to the end. In the recoil frames these pixels
are moved back towards the turret by SHIFTS pixels (one frame each), the
place they leave becomes transparent. Same canvas, palette and offsets as the
turret; 32 directions x len(SHIFTS) frames, a direction's frames together.
The game draws them instead of the turret after a cannon shot, each frame
40 ms (or the durations of a PNG next to it), then the turret again.

Usage: turret_recoil.py TURRET.STI OUT_DIR [--preview PNG]
"""

import argparse
import copy
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from make_tank_placeholders import FRAMES  # noqa: E402
from sti import STIFile  # noqa: E402
from turret_flashes import SHADOW, points, screen_dir  # noqa: E402

SHIFTS = (4, 3, 2, 1)   # pixels back per frame: snaps back, then returns
BARREL_FROM = 0.5       # the barrel starts this far from the middle to the end
BARREL_HALF = 2.5       # pixels each side of the barrel's line


def barrel(frame, i):
    """The barrel's pixels (x, y) of turret frame i: on the line through the
    barrel's end (the farthest pixel along the screen direction), back to
    BARREL_FROM of the way from the turret's middle."""
    body, mid = points(frame)
    dx, dy = screen_dir(i)
    end = max(body, key=lambda q: q[0] * dx + q[1] * dy)
    reach = (end[0] - mid[0]) * dx + (end[1] - mid[1]) * dy
    out = []
    for x, y in body:
        back = (end[0] - x) * dx + (end[1] - y) * dy           # from the end back
        side = -(x - end[0]) * dy + (y - end[1]) * dx
        if back <= (1 - BARREL_FROM) * reach and abs(side) <= BARREL_HALF:
            out.append((x, y))
    return out


def recoiled(frame, i, shift):
    """(pixels, mask) of turret frame i with the barrel moved back by shift."""
    w, h = frame.width, frame.height
    px, mask = list(frame.pixels), list(frame.mask)
    pipe = barrel(frame, i)
    dx, dy = screen_dir(i)
    colours = {(x, y): px[y * w + x] for x, y in pipe}
    for x, y in pipe:
        mask[y * w + x] = 0
        px[y * w + x] = 0
    for (x, y), c in colours.items():
        nx, ny = round(x - dx * shift), round(y - dy * shift)
        if 0 <= nx < w and 0 <= ny < h:
            px[ny * w + nx] = c
            mask[ny * w + nx] = 255
    return bytes(px), bytes(mask)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('turret', help='the turret STI (32 frames on one canvas)')
    p.add_argument('out_dir')
    p.add_argument('--preview', help='a PNG: per direction the turret, then the recoil frames')
    a = p.parse_args()

    tur = STIFile.load(a.turret)
    if len(tur.frames) != FRAMES:
        raise SystemExit(f'{a.turret}: {len(tur.frames)} frames, expected {FRAMES}')
    if len({(f.width, f.height, f.offset_x, f.offset_y) for f in tur.frames}) != 1:
        raise SystemExit(f'{a.turret}: the frames are not on one canvas')

    out = STIFile.load(a.turret)
    out.frames = [copy.deepcopy(tur.frames[i]) for i in range(FRAMES) for _ in SHIFTS]
    for k, frame in enumerate(out.frames):
        i, j = divmod(k, len(SHIFTS))
        pixels, mask = recoiled(tur.frames[i], i, SHIFTS[j])
        frame.replace_pixels(pixels, mask, frame.width, frame.height)

    name = os.path.splitext(os.path.basename(a.turret))[0]
    os.makedirs(a.out_dir, exist_ok=True)
    path = os.path.join(a.out_dir, name + '_rcl.sti')
    out.save(path)
    print(f'{path}: {FRAMES} x {len(SHIFTS)} frames')

    if a.preview:
        f0 = tur.frames[0]
        cw, ch = f0.width, f0.height
        n = 1 + len(SHIFTS)
        sheet = Image.new('RGBA', (cw * n * 4, ch * 8), (60, 90, 60, 255))
        for i in range(FRAMES):
            x0, y0 = (i % 4) * cw * n, (i // 4) * ch
            sheet.alpha_composite(tur.frame_rgba(i), (x0, y0))
            for j in range(len(SHIFTS)):
                sheet.alpha_composite(out.frame_rgba(i * len(SHIFTS) + j), (x0 + cw * (j + 1), y0))
        sheet.save(a.preview)
        print(f'{a.preview}: per direction the turret and its recoil frames')


if __name__ == '__main__':
    main()
