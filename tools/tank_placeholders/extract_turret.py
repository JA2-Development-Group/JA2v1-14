#!/usr/bin/env python3
"""Cut the turret out of an original tank file whose hull stands still while the
turret turns in 32 directions (TANK_ROT.STI, TNK2_ROT.STI), for the two-layer
tank (docs/tank-hull-and-turret-layers-plan.md).

The hull is the same picture in every frame, so a pixel belongs to the hull when
it has the value it has in most frames (its mode); the turret is what differs:

- a pixel whose value differs from its mode is the turret (or its shadow);
- a pixel covered by the turret in most frames (its mode wins in few frames,
  --core-max) is the turret whenever it isn't transparent;
- holes inside the turret (a pixel that happens to equal the hull) are filled;
- only the parts touching the biggest one stay (no specks of the hull), the
  barrel's shadow on the ground (the shadow index) stays too.

All frames are written on one canvas (the union of the turret's pixels, or
--canvas W H X Y), the palette and frame data of the source file kept. The
turret is moved by --shift DX DY (screen pixels) if its ring isn't to sit where
it sits in the source.

Usage: extract_turret.py SOURCE.STI OUT.STI [--preview PNG] [--shift DX DY]
"""

import argparse
import os
import sys
from collections import Counter, deque

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from sti import STIFile  # noqa: E402

FRAMES = 32
BARREL_MIN = 15     # a cut off part touching the turret, this long (pixels) and at most
BARREL_WIDTH = 6    # this wide on average is the barrel
LONG_BARREL_MIN, LONG_BARREL_WIDTH = 30, 9   # over the hull it looks wider (its dark edge)
SHADOW = 254
T = -1      # transparent


def load_frames(sti):
    """Every frame on the union canvas: (x0, y0, w, h, [list of values])."""
    x0 = min(f.offset_x for f in sti.frames)
    y0 = min(f.offset_y for f in sti.frames)
    x1 = max(f.offset_x + f.width for f in sti.frames)
    y1 = max(f.offset_y + f.height for f in sti.frames)
    w, h = x1 - x0, y1 - y0
    frames = []
    for f in sti.frames:
        canvas = [T] * (w * h)
        px, mask = f.pixels, f.mask
        for y in range(f.height):
            row = (f.offset_y - y0 + y) * w + f.offset_x - x0
            for x in range(f.width):
                i = y * f.width + x
                if mask[i]:
                    canvas[row + x] = px[i]
        frames.append(canvas)
    return x0, y0, w, h, frames


def neighbours(i, w, h):
    x, y = i % w, i // w
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if (dx or dy) and 0 <= x + dx < w and 0 <= y + dy < h:
                yield i + dy * w + dx


def components(mask, w, h):
    seen = [False] * len(mask)
    parts = []
    for start, on in enumerate(mask):
        if not on or seen[start]:
            continue
        part, queue = [], deque([start])
        seen[start] = True
        while queue:
            i = queue.popleft()
            part.append(i)
            for n in neighbours(i, w, h):
                if mask[n] and not seen[n]:
                    seen[n] = True
                    queue.append(n)
        parts.append(part)
    return parts


def fill_holes(mask, values, w, h):
    """Opaque pixels not in the mask that can't reach the canvas' border without
    crossing the mask join it."""
    outside = [False] * len(mask)
    queue = deque()
    for i in range(len(mask)):
        x, y = i % w, i // w
        if (x in (0, w - 1) or y in (0, h - 1)) and not mask[i]:
            outside[i] = True
            queue.append(i)
    while queue:
        i = queue.popleft()
        x, y = i % w, i // w
        for n in (i - 1 if x > 0 else -1, i + 1 if x < w - 1 else -1, i - w, i + w):
            if 0 <= n < len(mask) and not mask[n] and not outside[n]:
                outside[n] = True
                queue.append(n)
    return [m or (not outside[i] and values[i] != T) for i, m in enumerate(mask)]


def erode(mask, w, h, r):
    for _ in range(r):
        mask = [m and all(mask[n] for n in neighbours(i, w, h)) for i, m in enumerate(mask)]
    return mask


def dilate_within(mask, limit, w, h, r):
    for _ in range(r):
        mask = [m or (limit[i] and any(mask[n] for n in neighbours(i, w, h))) for i, m in enumerate(mask)]
    return mask


def extract(frames, w, h, core_max, open_r):
    n = len(frames)
    modes, counts = [], []
    for i in range(w * h):
        value, count = Counter(f[i] for f in frames).most_common(1)[0]
        modes.append(value)
        counts.append(count)
    turrets = []
    for f in frames:
        mask = [v != T and (v != modes[i] or counts[i] <= core_max) for i, v in enumerate(f)]
        mask = fill_holes(mask, f, w, h)
        body = [m and f[i] != SHADOW for i, m in enumerate(mask)]
        core = erode(body, w, h, open_r)       # thin strands of the hull drop off
        parts = sorted(components(core, w, h), key=len, reverse=True)
        keep = [False] * len(mask)
        for i in (parts[0] if parts else []):
            keep[i] = True
        # grow back to the turret's own edge
        keep = dilate_within(keep, body, w, h, open_r)
        # the barrel (thin, so cut off too) comes back: a long straight part
        rest = [b and not keep[i] for i, b in enumerate(body)]
        for part in components(rest, w, h):
            xs = [i % w for i in part]
            ys = [i // w for i in part]
            length = max(max(xs) - min(xs), max(ys) - min(ys)) + 1
            touches = any(keep[n] for i in part for n in neighbours(i, w, h))
            width = len(part) / length
            if touches and ((length >= BARREL_MIN and width <= BARREL_WIDTH) or
                            (length >= LONG_BARREL_MIN and width <= LONG_BARREL_WIDTH)):
                for i in part:
                    keep[i] = True
        for i, m in enumerate(mask):
            if m and f[i] == SHADOW and modes[i] != SHADOW:
                keep[i] = True              # the barrel's shadow on the ground
        turrets.append([v if keep[i] else T for i, v in enumerate(f)])
    stable = sum(1 for c in counts if c > core_max) / len(counts)
    print(f'{n} frames {w}x{h}, {stable:.0%} pixels stable')
    return turrets


def extract_hull(frames, turrets, w, h):
    """The hull alone: each pixel's most common value over the frames in which
    the turret doesn't cover it; a pixel the turret covers in every frame (under
    its ring) is filled from its neighbours, layer by layer."""
    hull, holes = [], []
    for i in range(w * h):
        free = Counter(f[i] for f, t in zip(frames, turrets) if t[i] == T)
        if free:
            hull.append(free.most_common(1)[0][0])
        else:
            hull.append(T)
            holes.append(i)
    todo = set(holes)
    while todo:
        done = {}
        for i in todo:
            around = Counter(hull[n] for n in neighbours(i, w, h) if n not in todo and hull[n] not in (T, SHADOW))
            if around:
                done[i] = around.most_common(1)[0][0]
        if not done:
            break
        for i, v in done.items():
            hull[i] = v
        todo -= set(done)
    print(f'hull: {len(holes)} pixels under the turret filled from around')
    return hull


def bbox(turrets, w, h):
    xs, ys = [], []
    for t in turrets:
        for i, v in enumerate(t):
            if v != T:
                xs.append(i % w)
                ys.append(i // w)
    return min(xs), min(ys), max(xs) + 1, max(ys) + 1


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('source', help='TANK_ROT.STI or TNK2_ROT.STI (32 frames, the hull standing still)')
    p.add_argument('out', help='the turret STI to write')
    p.add_argument('--preview', help='a PNG of all frames, the turret over a grey copy of the source')
    p.add_argument('--shift', nargs=2, type=int, default=(0, 0), metavar=('DX', 'DY'))
    p.add_argument('--core-max', type=int, default=8,
                   help='a pixel whose mode wins in at most this many frames is the turret (default 8)')
    p.add_argument('--hull', help='also write the hull alone, one frame (as the source), to this STI')
    p.add_argument('--hull-preview', help='a PNG of the hull alone')
    p.add_argument('--open', type=int, default=2,
                   help='strands of the hull thinner than 2 x this many pixels are cut off (default 2)')
    a = p.parse_args()

    sti = STIFile.load(a.source)
    if len(sti.frames) != FRAMES:
        raise SystemExit(f'{a.source}: {len(sti.frames)} frames, expected {FRAMES}')
    x0, y0, w, h, frames = load_frames(sti)
    turrets = extract(frames, w, h, a.core_max, a.open)
    if a.hull:
        hull = extract_hull(frames, turrets, w, h)
        hx0, hy0, hx1, hy1 = bbox([hull], w, h)
        hw, hh = hx1 - hx0, hy1 - hy0
        if a.hull_preview:
            img = Image.new('RGBA', (hw, hh), (60, 90, 60, 255))
            pix = img.load()
            for y in range(hh):
                for x in range(hw):
                    v = hull[(hy0 + y) * w + hx0 + x]
                    if v != T:
                        pix[x, y] = (0, 255, 255, 255) if v == SHADOW else (*sti.palette[v][:3], 255)
            img.save(a.hull_preview)
        hs = STIFile.load(a.source)
        del hs.frames[1:]
        pixels = bytearray(hw * hh)
        mask = bytearray(hw * hh)
        for y in range(hh):
            for x in range(hw):
                v = hull[(hy0 + y) * w + hx0 + x]
                if v != T:
                    pixels[y * hw + x] = v
                    mask[y * hw + x] = 255
        hs.frames[0].offset_x, hs.frames[0].offset_y = x0 + hx0, y0 + hy0
        hs.frames[0].replace_pixels(bytes(pixels), bytes(mask), hw, hh)
        hs.save(a.hull)
        print(f'{a.hull}: the hull, {hw}x{hh}, offset {x0 + hx0}, {y0 + hy0}')
    bx0, by0, bx1, by1 = bbox(turrets, w, h)
    cw, ch = bx1 - bx0, by1 - by0
    ox, oy = x0 + bx0 + a.shift[0], y0 + by0 + a.shift[1]
    print(f'turret canvas {cw}x{ch}, offset {ox}, {oy}')

    if a.preview:
        sheet = Image.new('RGBA', (cw * 8, ch * 4 * 2), (60, 90, 60, 255))
        for k, (f, t) in enumerate(zip(frames, turrets)):
            for row, data in enumerate((f, t)):
                img = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
                pix = img.load()
                for y in range(ch):
                    for x in range(cw):
                        v = data[(by0 + y) * w + bx0 + x]
                        if v == T:
                            continue
                        c = (0, 255, 255) if v == SHADOW else sti.palette[v]
                        if row == 0 and t[(by0 + y) * w + bx0 + x] == T:
                            g = sum(c) // 6 + 40
                            c = (g, g, g)
                        pix[x, y] = (*c[:3], 255)
                sheet.alpha_composite(img, ((k % 8) * cw, ((k // 8) * 2 + row) * ch))
        sheet.save(a.preview)
        print(f'{a.preview}: the source (hull grey) over the turret alone, per frame')

    for f, t in zip(sti.frames, turrets):
        pixels = bytearray(cw * ch)
        mask = bytearray(cw * ch)
        for y in range(ch):
            for x in range(cw):
                v = t[(by0 + y) * w + bx0 + x]
                if v != T:
                    pixels[y * cw + x] = v
                    mask[y * cw + x] = 255
        f.offset_x, f.offset_y = ox, oy
        f.replace_pixels(bytes(pixels), bytes(mask), cw, ch)
    sti.save(a.out)
    print(f'{a.out}: {FRAMES} frames')


if __name__ == '__main__':
    main()
