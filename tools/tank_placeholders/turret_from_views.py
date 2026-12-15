#!/usr/bin/env python3
"""A turret file for the game from rendered views (docs/tank-hull-and-turret-layers-plan.md):
the user's pictures of a turret in 8 (or 32) directions become a full colour
<name>.png with its <name>.png.json (docs/png-images.md), 32 frames, which the
game loads instead of <name>.sti.

Views: VIEWS_DIR/1.png ... N.png, N = 8 or 32, clockwise, 1.png the barrel
towards the game's north (up and right on the screen), as the turret frames
from frame 4 on: view k shows turret frame (4 + (k - 1) * 32 / N) % 32. With 8
views each one stands for 4 frames (the turret turns in 45 degree steps).

Each view is scaled (--scale, and --view-scale K=F for one view), its alpha
cut at 128 (no half transparent edges: black ones would be taken for shadow),
and placed so that its ring's middle lies on the same point of the anchor in
every frame: the point of the reference turret (--ref, the turret STI the new
one replaces, its frames' ring middles averaged). The ring's middle of a
picture: the body without thin parts (barrel, rails, aerials: an opening of
the alpha by OPEN px), its left/right middle, BODY_RING of its width above its
bottom (a circle of width D is D / 2 high on the screen, its middle D / 4
above its lowest point).

--sti also writes <name>.sti, the frames on one canvas in the palette of --ref,
for the tools that read STI (turret_flashes.py, turret_recoil.py): only for
finding the barrel's end; the game draws the PNG.

Usage: turret_from_views.py VIEWS_DIR REF_TURRET.STI OUT_DIR [--name tnk3_tur]
       [--scale 0.7] [--view-scale 2=1.53] [--sti] [--preview PNG]
"""

import argparse
import json
import os
import sys

from PIL import Image, ImageFilter

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from make_tank_placeholders import FRAMES, nearest  # noqa: E402
from sti import STIFile  # noqa: E402

SHADOW = 254
OPEN = 9          # px, the opening's window (odd): thinner parts drop out
BODY_RING = 0.25  # the ring's middle above the body's bottom, of its width


def ring_middle(alpha):
    """(x, y) of the ring's middle in an 'L' alpha image (0 / 255)."""
    body = alpha.filter(ImageFilter.MinFilter(OPEN)).filter(ImageFilter.MaxFilter(OPEN))
    box = body.getbbox() or alpha.getbbox()
    left, _, right, bottom = box
    return (left + right) / 2, bottom - BODY_RING * (right - left)


def sti_alpha(frame):
    m = bytes(255 if (k and p != SHADOW) else 0 for p, k in zip(frame.pixels, frame.mask))
    return Image.frombytes('L', (frame.width, frame.height), m)


def split_sheet(im, cols, rows):
    """The pictures of a cols x rows sheet: each cell's shapes (8-connected
    opaque pixels, alpha >= 128), a barrel reaching into the next cell kept
    with its turret. A big shape belongs to the cell of its middle, a small
    one (a rail, an aerial cut off by the opening) to the nearest big one.
    Returns per cell (in reading order) the RGBA crop of its shapes and the
    crop's top left in the cell's own pixels (floats: the cells needn't be
    whole pixels wide)."""
    w, h = im.size
    alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0).tobytes()
    label = [0] * (w * h)
    comps = []   # (pixels, bbox)
    for start in range(w * h):
        if not alpha[start] or label[start]:
            continue
        n = len(comps) + 1
        label[start] = n
        stack, pix = [start], []
        while stack:
            i = stack.pop()
            pix.append(i)
            x, y = i % w, i // w
            for dy in (-1, 0, 1):
                yy = y + dy
                if yy < 0 or yy >= h:
                    continue
                for dx in (-1, 0, 1):
                    xx = x + dx
                    if 0 <= xx < w:
                        j = yy * w + xx
                        if alpha[j] and not label[j]:
                            label[j] = n
                            stack.append(j)
        xs = [i % w for i in pix]
        ys = [i // w for i in pix]
        comps.append((pix, (min(xs), min(ys), max(xs) + 1, max(ys) + 1)))
    cw, ch = w / cols, h / rows
    big = max(len(c[0]) for c in comps) * 0.1
    owner = {}
    bodies = [k for k, c in enumerate(comps) if len(c[0]) >= big]
    for k in bodies:
        x0, y0, x1, y1 = comps[k][1]
        owner[k] = min(cols - 1, int((x0 + x1) / 2 / cw)) + cols * min(rows - 1, int((y0 + y1) / 2 / ch))
    for k, (pix, (x0, y0, x1, y1)) in enumerate(comps):
        if k in owner:
            continue
        mx, my = (x0 + x1) / 2, (y0 + y1) / 2

        def dist(b):
            bx0, by0, bx1, by1 = comps[b][1]
            return max(bx0 - mx, 0, mx - bx1) ** 2 + max(by0 - my, 0, my - by1) ** 2
        owner[k] = owner[min(bodies, key=dist)]
    if sorted(set(owner[k] for k in bodies)) != list(range(cols * rows)):
        raise SystemExit(f'the sheet has {len(bodies)} turrets, not one in each of {cols} x {rows} cells')
    src = im.load()
    out = []
    for cell in range(cols * rows):
        mine = [k for k in owner if owner[k] == cell]
        x0 = min(comps[k][1][0] for k in mine)
        y0 = min(comps[k][1][1] for k in mine)
        x1 = max(comps[k][1][2] for k in mine)
        y1 = max(comps[k][1][3] for k in mine)
        pic = Image.new('RGBA', (x1 - x0, y1 - y0), (0, 0, 0, 0))
        dst = pic.load()
        for k in mine:
            for i in comps[k][0]:
                x, y = i % w, i // w
                r, g, b, _ = src[x, y]
                dst[x - x0, y - y0] = (r, g, b, 255)
        out.append((pic, x0 - (cell % cols) * cw, y0 - (cell // cols) * ch))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('views', help='the directory with 1.png ... 8.png (or 32), or a sheet PNG (--grid)')
    p.add_argument('ref', help='the turret STI it replaces (its ring middle is kept)')
    p.add_argument('out_dir')
    p.add_argument('--name', default='tnk3_tur')
    p.add_argument('--scale', type=float, default=1.0)
    p.add_argument('--view-scale', action='append', default=[], metavar='K=F',
                   help='an extra scale for view K (repeatable)')
    p.add_argument('--grid', metavar='CxR', help='views is one sheet of C x R cells (8x4: 32 views)')
    p.add_argument('--grid-first', type=int, default=4, metavar='F',
                   help='the turret frame of the sheet\'s first cell (0 barrel up, 16 down, clockwise)')
    p.add_argument('--grid-ccw', action='store_true', help='the sheet turns anticlockwise cell by cell')
    p.add_argument('--pivot', choices=('each', 'same'), default=None,
                   help='the ring middle measured in each picture, or the same point of every cell '
                        '(their median; the default for a sheet: a fixed camera keeps the axis in place)')
    p.add_argument('--sti', action='store_true', help='also write <name>.sti for the flash tools')
    p.add_argument('--preview', help='a PNG of the 32 frames around the anchor')
    a = p.parse_args()

    pictures = []   # per view (1.png first): (RGBA, its top left in its cell)
    if a.grid:
        cols, rows = (int(v) for v in a.grid.lower().split('x'))
        cells = split_sheet(Image.open(a.views).convert('RGBA'), cols, rows)
        n = len(cells)
        if n not in (8, 32):
            raise SystemExit(f'{a.grid}: {n} cells, expected 8 or 32')
        step = FRAMES // n
        by_view = {}
        for i, cell in enumerate(cells):
            frame = (a.grid_first + (-i if a.grid_ccw else i) * step) % FRAMES
            by_view[(frame - 4) % FRAMES // step] = cell
        pictures = [by_view[k] for k in range(n)]
    else:
        names = sorted((f for f in os.listdir(a.views) if f.lower().endswith('.png') and f[:-4].isdigit()),
                       key=lambda f: int(f[:-4]))
        n = len(names)
        if n not in (8, 32) or [int(f[:-4]) for f in names] != list(range(1, n + 1)):
            raise SystemExit(f'{a.views}: expected 1.png ... 8.png or ... 32.png, found {names}')
        pictures = [(Image.open(os.path.join(a.views, f)).convert('RGBA'), 0.0, 0.0) for f in names]
    same_pivot = (a.pivot or ('same' if a.grid else 'each')) == 'same'
    extra = {}
    for v in a.view_scale:
        k, f = v.split('=')
        extra[int(k)] = float(f)

    ref = STIFile.load(a.ref)
    if len(ref.frames) != FRAMES:
        raise SystemExit(f'{a.ref}: {len(ref.frames)} frames, expected {FRAMES}')
    mids = []
    for fr in ref.frames:
        x, y = ring_middle(sti_alpha(fr))
        mids.append((x + fr.offset_x, y + fr.offset_y))
    px = sum(x for x, _ in mids) / FRAMES
    py = sum(y for _, y in mids) / FRAMES
    print(f'{a.ref}: ring middle {px:.1f}, {py:.1f} from the anchor')

    scaled = []   # (image, its top left in its cell, ring middle in the image)
    for k, (im, cx, cy) in enumerate(pictures, 1):
        s = a.scale * extra.get(k, 1.0)
        if s != 1.0:
            im = im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)
        alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
        im.putalpha(alpha)
        box = alpha.getbbox()
        im = im.crop(box)
        cx, cy = cx * s + box[0], cy * s + box[1]
        scaled.append((im, cx, cy, ring_middle(im.getchannel('A'))))
    if same_pivot:
        xs = sorted(cx + rx for _, cx, _, (rx, _) in scaled)
        ys = sorted(cy + ry for _, _, cy, (_, ry) in scaled)
        mx, my = xs[len(xs) // 2], ys[len(ys) // 2]
        print(f'ring middle in the cells: x {xs[0]:.1f} .. {xs[-1]:.1f}, y {ys[0]:.1f} .. {ys[-1]:.1f}, '
              f'the median {mx:.1f}, {my:.1f} used for all')
        scaled = [(im, cx, cy, (mx - cx, my - cy)) for im, cx, cy, _ in scaled]
    views = [(im, round(px - rx), round(py - ry)) for im, _, _, (rx, ry) in scaled]

    # the sheet: the views side by side, the frames point at them
    sheet = Image.new('RGBA', (sum(v[0].width for v in views), max(v[0].height for v in views)), (0, 0, 0, 0))
    rects, x = [], 0
    for im, ox, oy in views:
        sheet.alpha_composite(im, (x, 0))
        rects.append({'x': x, 'y': 0, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
        x += im.width
    step = FRAMES // n
    frames = []
    for f in range(FRAMES):
        # frame 4 is view 1; with 8 views each one from 2 frames before it to
        # 1 after (frames 2-5 view 1, 6-9 view 2 ...)
        k = (((f - 4) % FRAMES + step // 2) // step) % n
        frames.append(dict(rects[k]))

    os.makedirs(a.out_dir, exist_ok=True)
    png = os.path.join(a.out_dir, a.name + '.png')
    sheet.save(png)
    with open(png + '.json', 'w', newline='\n') as fh:
        # one frame per direction (the game's animation loader needs it)
        json.dump({'animation': {'framesPerDirection': 1}, 'frames': frames}, fh, indent=1)
        fh.write('\n')
    print(f'{png}: {n} views, {FRAMES} frames, scale {a.scale}')

    if a.sti or a.preview:
        left = min(r['offsetX'] for r in rects)
        top = min(r['offsetY'] for r in rects)
        w = max(r['offsetX'] + r['w'] for r in rects) - left
        h = max(r['offsetY'] + r['h'] for r in rects) - top
        canvases = []
        for fr in frames:
            c = Image.new('RGBA', (w, h), (0, 0, 0, 0))
            c.alpha_composite(sheet.crop((fr['x'], 0, fr['x'] + fr['w'], fr['h'])),
                              (fr['offsetX'] - left, fr['offsetY'] - top))
            canvases.append(c)

    if a.sti:
        sti = STIFile.load(a.ref)
        cache = {}
        for fr, c in zip(sti.frames, canvases):
            pixels, mask = bytearray(w * h), bytearray(w * h)
            for i, (r, g, b, al) in enumerate(c.getdata()):
                if al:
                    key = (r, g, b)
                    if key not in cache:
                        cache[key] = nearest(sti.palette, key)
                    pixels[i], mask[i] = cache[key], 255
            fr.offset_x, fr.offset_y = left, top
            fr.replace_pixels(bytes(pixels), bytes(mask), w, h)
        path = os.path.join(a.out_dir, a.name + '.sti')
        sti.save(path)
        print(f'{path}: the same frames in the palette of {os.path.basename(a.ref)} (for the flash tools)')

    if a.preview:
        sheet2 = Image.new('RGBA', (w * 8, h * 4), (60, 90, 60, 255))
        for f, c in enumerate(canvases):
            sheet2.alpha_composite(c, ((f % 8) * w, (f // 8) * h))
        sheet2.save(a.preview)
        print(f'{a.preview}: the 32 frames')


if __name__ == '__main__':
    main()
