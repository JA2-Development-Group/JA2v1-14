#!/usr/bin/env python3
"""Pack an aeroplane's films rendered by render_tank_32.py --film into the game's files
(docs/su-24m-fencer-pipeline-plan.md, stage B3).

Usage: pack_film.py RENDER_DIR OUT_DIR --name su24_swp --directions 4,12,20,28 --scale 13/10
           --palette-from HULL.png --match-colours PICTURE --frames-from RENDER_DIR [--max-width 1240]
           [--keep base,part,wpn]
       pack_film.py RENDER_DIR OUT_DIR --name su24_swp --directions ... --scale 13/10 --shadow | --lights | --jet

From RENDER_DIR (base_KK.png, part_KK_SSS.png, wpn_KK_SSS_P.png, their corners in the whole
picture in render.json) writes, a frame's number being direction x steps + step:

  <name>_hul  the vehicle without its moving parts, one frame a direction (not if all of it moves)
  <name>_prt  the moving parts, drawn over it
  <name>_wpn  the weapons, frame x weapons + weapon, drawn last; any order, any of them left out
              (framesPerDirection is the number of steps: the game takes at most 255)

with --shadow <name>_hsh, _psh, _wsh: what each of them darkens. _psh is what the parts add
to _hsh, _wsh what a weapon adds to both and to the weapons before it, so that nothing is
darkened twice (a sliver of shadow is missing where a weapon before it has gone).
With --lights <name>_lgt: the lamps' glow, with --jet <name>: the engines' flames, in full colour.

Colours, palette, edges as pack_helicopter.py's: a film begins with the picture the vehicle
standing still ended with.
"""

import argparse
import json
import math
import os
import sys
from concurrent.futures import ProcessPoolExecutor

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
import pack_frames  # noqa: E402

SHADOW_INDEX = 254
SHEET_PIXELS = 1 << 26
JOB = {}


def small(name, side=None):
    """The render scaled down as if it were still the whole picture; with a side only
    the weapon on that side of the pair. -> (RGBA image, offset x, offset y) or None"""
    path = os.path.join(JOB['dir'], name + '.png')
    x0, y0, w, h = JOB['corners'][name]
    im = Image.open(path).convert('RGBA')
    if im.size != (w, h):
        raise SystemExit(f'{path}: {im.size}, expected {(w, h)}')
    box = im.getchannel('A').getbbox()
    if box is None:
        return None
    if box[0] == 0 or box[1] == 0 or box[2] == w or box[3] == h:
        raise SystemExit(f'{path} touches the edge of its rectangle')
    if side is not None:
        cx, cy, dx, dy, left = JOB['cuts'][name]
        n = math.hypot(dx, dy)
        dx, dy, far = dx / n, dy / n, 9000
        s = left * side
        ax, ay = cx - x0, cy - y0
        half = Image.new('L', im.size, 0)
        # the half plane on the side where the cross product has the sign s: (-dy, dx) points there
        ImageDraw.Draw(half).polygon([(ax - dx * far, ay - dy * far), (ax + dx * far, ay + dy * far),
                                      (ax + dx * far - dy * far * s, ay + dy * far + dx * far * s),
                                      (ax - dx * far - dy * far * s, ay - dy * far + dx * far * s)], fill=255)
        im.paste((0, 0, 0, 0), (0, 0), Image.eval(half, lambda v: 255 - v))
        if im.getchannel('A').getbbox() is None:
            return None
    ss = JOB['ss']
    # whole pixels of the small picture round the rectangle, with room for the filter
    left_, top = math.floor(x0 / ss) - 4, math.floor(y0 / ss) - 4
    right, bottom = math.ceil((x0 + w) / ss) + 4, math.ceil((y0 + h) / ss) + 4
    px, py = math.floor(left_ * ss), math.floor(top * ss)
    pad = Image.new('RGBA', (math.ceil(right * ss) - px + 1, math.ceil(bottom * ss) - py + 1), (0, 0, 0, 0))
    pad.paste(im, (x0 - px, y0 - py))
    out = pad.convert('RGBa').resize((right - left_, bottom - top), Image.LANCZOS,
                                     box=(left_ * ss - px, top * ss - py, right * ss - px, bottom * ss - py))
    ax, ay = JOB['anchor']
    return out.convert('RGBA'), left_ - round(ax / ss), top - round(ay / ss)


def solid(got):
    """Cut at half alpha and cropped."""
    if got is None:
        return None
    im, ox, oy = got
    mask = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
    box = mask.getbbox()
    if box is None:
        return None
    im.putalpha(mask)
    return im.crop(box), ox + box[0], oy + box[1]


def picture(args):
    """One frame: colour pictures as raw RGBA, their colours graded by the caller."""
    name, side, soft = args
    got = small(name, side)
    if soft:
        if got is None:
            return None
        im, ox, oy = got
        box = im.getchannel('A').getbbox()
        return (im.crop(box), ox + box[0], oy + box[1]) if box else None
    return solid(got)


def begin(job):
    JOB.update(job)


def rows_of(frames):
    """As many frames a row as keep the sheet under the limits of its width."""
    widest = 16000
    rows, row, width = [], [], 0
    for f in frames:
        if row and width + f[0].width > widest:
            rows.append(row)
            row, width = [], 0
        row.append(f)
        width += f[0].width
    return rows + [row]


def write(frames, per_direction, out_dir, name, mode, flat=None, max_width=1240):
    empty = Image.new(mode, (1, 1), 0 if mode == 'P' else (0, 0, 0, 0))
    frames = [f or (empty, 0, 0) for f in frames]
    # the same picture again (a weapon the moving part never covers) takes its place in the sheet once
    place, unique, seen = [], [], {}
    for f in frames:
        key = (f[0].size, f[0].tobytes())
        if key not in seen:
            seen[key] = len(unique)
            unique.append(f)
        place.append(seen[key])
    rows = rows_of(unique)
    width, height = max(sum(f[0].width for f in r) for r in rows), sum(max(f[0].height for f in r) for r in rows)
    if width * height > SHEET_PIXELS or height > 65535:
        raise SystemExit(f'{name}: a sheet of {width}x{height} is too large for the game')
    sheet = Image.new(mode, (width, height), 0 if mode == 'P' else (0, 0, 0, 0))
    if mode == 'P':
        sheet.putpalette(flat or [0, 0, 0] * 256)
    at, y = [], 0
    for r in rows:
        x = 0
        for f in r:
            sheet.paste(f[0], (x, y))
            at.append((x, y))
            x += f[0].width
        y += max(f[0].height for f in r)
    rects = [{'x': at[p][0], 'y': at[p][1], 'w': f[0].width, 'h': f[0].height, 'offsetX': f[1], 'offsetY': f[2]}
             for f, p in zip(frames, place)]
    sheet.save(os.path.join(out_dir, name + '.png'), **({'transparency': 0} if mode == 'P' else {}))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': per_direction}, 'frames': rects}, f, separators=(',', ':'))
    widest = max(r['w'] for r in rects)
    print(f'{name}.png: {len(frames)} frames ({per_direction} a direction), {len(unique)} different, widest {widest} px, sheet {width}x{height}', flush=True)
    if widest > max_width:
        raise SystemExit(f'{name}: a frame is wider than {max_width} px')


def without(f, darks):
    """The shadow f less what is dark already."""
    if f is None:
        return None
    m, ox, oy = f
    m = m.copy()
    for d in darks:
        if d:
            m.paste(0, (d[1] - ox, d[2] - oy, d[1] - ox + d[0].width, d[2] - oy + d[0].height), d[0])
    box = m.getbbox()
    return (m.crop(box), ox + box[0], oy + box[1]) if box else None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--name', required=True)
    p.add_argument('--directions', required=True, help="the hull's frames in it, e.g. 4,12,20,28")
    p.add_argument('--steps', help='only these (a test render)')
    p.add_argument('--scale', default='1')
    p.add_argument('--shadow', action='store_true')
    p.add_argument('--lights', action='store_true')
    p.add_argument('--jet', action='store_true')
    p.add_argument('--palette-from')
    p.add_argument('--match-colours', metavar='PICTURE')
    p.add_argument('--frames-from', metavar='RENDER_DIR')
    p.add_argument('--saturation', type=float, default=1.6)
    p.add_argument('--max-width', type=int, default=1240)
    p.add_argument('--jobs', type=int, default=3)
    a = p.parse_args()
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    film = info['film']
    os.makedirs(a.out_dir, exist_ok=True)
    job = {'dir': a.render_dir, 'corners': film['corners'], 'cuts': film['cuts'],
           'ss': info['supersample'] / scale, 'anchor': info['anchor']}
    ks = [int(v) for v in a.directions.split(',')]
    steps = [int(v) for v in a.steps.split(',')] if a.steps else list(range(film['steps']))
    each = [(k, s) for k in ks for s in steps]
    n = len(steps)
    have = film['corners']
    with ProcessPoolExecutor(a.jobs, initializer=begin, initargs=(job,)) as pool:
        def read(names, soft=False):
            return list(pool.map(picture, [(name, side, soft) for name, side in names], chunksize=8))
        if a.lights or a.jet:
            write(read([(f"{'jet' if a.jet else 'lgt'}_{k:02d}_{s:03d}", None) for k, s in each], True), n, a.out_dir, a.name + ('' if a.jet else '_lgt'), 'RGBA')
            return
        base = read([(f'base_{k:02d}', None) for k in ks]) if film['base'] and f'base_{ks[0]:02d}' in have else None
        part = read([(f'part_{k:02d}_{s:03d}', None) for k, s in each]) if f'part_{ks[0]:02d}_{steps[0]:03d}' in have else None
        w = film['weapons'] if f'wpn_{ks[0]:02d}_{steps[0]:03d}_0' in have else 0
        wpn = read([(f'wpn_{k:02d}_{s:03d}_{i // 2}', -1 if i % 2 else 1) for k, s in each for i in range(w)])
    if a.shadow:
        def alpha(fs):
            return [(f[0].getchannel('A'), f[1], f[2]) if f else None for f in fs]

        def index(fs):
            out = []
            for f in fs:
                if f is None:
                    out.append(None)
                    continue
                im = Image.new('P', f[0].size, 0)
                im.paste(SHADOW_INDEX, (0, 0) + f[0].size, f[0])
                out.append((im, f[1], f[2]))
            return out
        base = alpha(base) if base else [None] * len(ks)
        part = alpha(part)
        wpn = alpha(wpn)
        for j in range(len(each)):
            b = base[j // n]
            for i in range(w):
                wpn[j * w + i] = without(wpn[j * w + i], [b, part[j]] + wpn[j * w:j * w + i])
            part[j] = without(part[j], [b])
        if any(base):
            write(index(base), 1, a.out_dir, a.name + '_hsh', 'P')
        write(index(part), n, a.out_dir, a.name + '_psh', 'P')
        if w:
            write(index(wpn), n, a.out_dir, a.name + '_wsh', 'P')
        return
    ref = Image.open(a.palette_from)
    flat = ref.getpalette()[:768]
    pal = [tuple(flat[i:i + 3]) for i in range(0, 768, 3)]
    with open(os.path.join(a.frames_from, 'render.json')) as f:
        finfo = json.load(f)
    pack_frames.SCALE = scale
    grade = pack_frames.matching_grade([pack_frames.load_frames(a.frames_from, 'hull', finfo)], a.match_colours, a.saturation, 1.0, None)
    indices = {}

    def index(c):
        if c not in indices:
            r, g, b = grade(*c)
            indices[c] = min(range(1, 254), key=lambda i: (pal[i][0] - r) ** 2 + (pal[i][1] - g) ** 2 + (pal[i][2] - b) ** 2)
        return indices[c]

    def coloured(fs):
        out = []
        for f in fs:
            if f is None:
                out.append(None)
                continue
            im = Image.new('P', f[0].size, 0)
            im.putdata([index(q[:3]) if q[3] else 0 for q in f[0].getdata()])
            out.append((im, f[1], f[2]))
        return out
    if base:
        write(coloured(base), 1, a.out_dir, a.name + '_hul', 'P', flat, a.max_width)
    if part:
        write(coloured(part), n, a.out_dir, a.name + '_prt', 'P', flat, a.max_width)
    if w:
        write(coloured(wpn), n, a.out_dir, a.name + '_wpn', 'P', flat, a.max_width)


if __name__ == '__main__':
    main()
