#!/usr/bin/env python3
"""Pack an elevating gun and its travel lock rendered by render_tank_32.py --gun
and --lock into the game's files (docs/m109a6-paladin-pipeline-plan.md, B4).

Usage: pack_gun.py OUT_DIR --palette-from HULL.png [--grade ja2] [--scale 13/10]
           [--match-colours PICTURE --frames-from RENDER_DIR [--saturation 1.0] [--brightness 1.0]]   as pack_gear.py's
           [--turret-render DIR --turret m109_tur]      the turret without its gun (--no-gun)
           [--gun-render DIR --gun m109_gun]            32 directions x the elevations
           [--gun-shadow DIR --gun m109_gun]            the gun's shadow, the same frames
           [--gun-recoil DIR --gun m109_gun]            <gun>_rcl: 32 directions x elevations x recoil frames
           [--gun-flash DIR --gun m109_gun]             <gun>_fla_EE, a full colour sheet an elevation (EE degrees): 32 x flash frames
           [--lock-render DIR --lock m109_rot]          <hull>_lck: 32 directions x the phases

All in the palette of the installed hull (the hull, turret and gun share one
shade table), graded as it was packed; scaled, cut and cropped as pack_gear.py
does. A row of the sheet is one direction. Also <gun>.muzzle.json: the muzzle in
the packed pictures' pixels, 32 x the elevations, from the turret's anchor, and
the elevations' degrees; with --gun-recoil "recoilElevations", the ones <gun>_rcl
has (its frames: direction, elevation, recoil frame), whose json has the frames'
durations. A shadow pixel is index 254, the game's shadow.
"""

import argparse
import json
import os
import sys
from concurrent.futures import ProcessPoolExecutor

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import pack_frames  # noqa: E402
import pack_fire  # noqa: E402
import pack_gear  # noqa: E402

FRAMES = 32


MAX_PIXELS = 1 << 26     # the game refuses a bigger sheet (src/sgp/PNG.cc)


def write_rows(frames, per_dir, out_dir, name, palette, durations=None):
    """The frames in rows of one direction each; a sheet too big for the game
    that way in rows by height instead (the json knows each frame's place)."""
    rows = [frames[k * per_dir:(k + 1) * per_dir] for k in range(FRAMES)]
    width = max(sum(im.width for im, _, _ in row) for row in rows)
    height = sum(max(im.height for im, _, _ in row) for row in rows)
    places, y = [], 0
    for row in rows:
        x = 0
        for im, _, _ in row:
            places.append((x, y))
            x += im.width
        y += max(im.height for im, _, _ in row)
    if width * height > MAX_PIXELS:
        width, x, y, tall = 8000, 0, 0, 0
        for i in sorted(range(len(frames)), key=lambda i: -frames[i][0].height):
            im = frames[i][0]
            if x + im.width > width:
                x, y, tall = 0, y + tall, 0
            places[i] = (x, y)
            x, tall = x + im.width, max(tall, im.height)
        height = y + tall
        if width * height > MAX_PIXELS:
            raise SystemExit(f'{name}.png: {width}x{height} is more than the game loads')
    if palette:
        sheet = Image.new('P', (width, height), 0)
        sheet.putpalette(palette)
    else:                                  # full colour with its soft alpha
        sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    rects = []
    for (im, ox, oy), (x, y) in zip(frames, places):
        sheet.paste(im, (x, y))
        rects.append({'x': x, 'y': y, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
    for i, ms in enumerate(durations or []):
        rects[i]['duration'] = ms
    sheet.save(os.path.join(out_dir, name + '.png'), **({'transparency': 0} if palette else {}))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': per_dir}, 'frames': rects}, f, indent=1)
    empty = sum(1 for im, _, _ in frames if im.size == (1, 1))
    widest, tallest = max(im.width for im, _, _ in frames), max(im.height for im, _, _ in frames)
    print(f'{name}.png: {len(frames)} frames ({per_dir} a direction, {empty} empty), widest {widest}, '
          f'tallest {tallest} px, sheet {width}x{height}')
    if widest > 600:
        raise SystemExit("a frame is wider than 600 px (the game's z-strips)")


def flash_frame(path, ss, anchor):
    """A flash frame in full colour, cropped; faded out: one transparent pixel."""
    im = pack_fire.scaled(path, ss)
    box = im.getchannel('A').point(lambda v: 255 if v >= 8 else 0).getbbox()
    if box is None:
        return Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0
    return pack_fire.offset_frame(im, box, anchor, ss)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('out_dir')
    p.add_argument('--palette-from', required=True, help='the installed hull PNG (palettised)')
    p.add_argument('--grade', default='ja2', help="the hull's grade (pack_frames.GRADE), 'none' for none")
    p.add_argument('--scale', default='1')
    p.add_argument('--match-colours', metavar='PICTURE', help="the hull's pack_frames.py --match-colours picture (then no --grade)")
    p.add_argument('--frames-from', metavar='RENDER_DIR', help="with --match-colours: pack_frames.py's RENDER_DIR")
    p.add_argument('--saturation', type=float, default=1.6, help='with --match-colours: as pack_frames.py')
    p.add_argument('--highlights', type=int, metavar='K', help='with --match-colours: as pack_frames.py')
    p.add_argument('--brightness', type=float, default=1.0, help="as the hull's pack_frames.py --brightness")
    p.add_argument('--turret-render')
    p.add_argument('--turret')
    p.add_argument('--gun-render')
    p.add_argument('--gun-shadow')
    p.add_argument('--gun-recoil')
    p.add_argument('--gun-flash')
    p.add_argument('--gun')
    p.add_argument('--lock-render')
    p.add_argument('--lock', help="the hull's name: <hull>_lck")
    a = p.parse_args()
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    os.makedirs(a.out_dir, exist_ok=True)
    ref = Image.open(a.palette_from)
    if ref.mode != 'P':
        raise SystemExit(f'{a.palette_from} is not palettised')
    flat = ref.getpalette()[:768]
    pal = [tuple(flat[i:i + 3]) for i in range(0, 768, 3)]
    grade = None if a.grade == 'none' or a.match_colours else pack_frames.GRADE[a.grade]
    matched = None
    if a.match_colours:
        if not a.frames_from:
            raise SystemExit('--match-colours needs --frames-from')
        with open(os.path.join(a.frames_from, 'render.json')) as f:
            finfo = json.load(f)
        pack_frames.SCALE = scale
        parts = [pack_frames.load_frames(a.frames_from, part, finfo) for part in ('hull', 'turret')]
        matched = pack_frames.matching_grade(parts, a.match_colours, a.saturation, highlights=a.highlights)
    cache = {}

    def index(r, g, b):
        c = matched(r, g, b) if matched else pack_frames.graded(r, g, b, grade) if grade else (r, g, b)
        if a.brightness != 1:
            c = tuple(min(255, v * a.brightness) for v in c)
        if c not in cache:
            cache[c] = min(range(1, 254), key=lambda i: sum((pal[i][j] - c[j]) ** 2 for j in range(3)))
        return cache[c]

    def info_of(d):
        with open(os.path.join(d, 'render.json')) as f:
            return json.load(f)

    def load(d, name, info, shadow=False):
        return indexed(pack_gear.frame(os.path.join(d, name + '.png'), info['supersample'] / scale, info['anchor']), shadow)

    def indexed(cut, shadow=False):
        im, ox, oy = cut
        idx = Image.new('P', im.size, 0)
        idx.putdata([(254 if shadow else index(r, g, b)) if al else 0 for r, g, b, al in im.get_flattened_data()])
        return idx, ox, oy

    if a.turret_render:
        info = info_of(a.turret_render)
        pack_frames.FRAMES = FRAMES
        pack_frames.write_sheet([load(a.turret_render, f'turret_{k:02d}', info) for k in range(FRAMES)],
                                a.out_dir, a.turret, pal)
    if a.gun_render:
        info = info_of(a.gun_render)
        n = len(info['gun_elevations'])
        write_rows([load(a.gun_render, f'gun_{k:02d}_{e:02d}', info) for k in range(FRAMES) for e in range(n)],
                   n, a.out_dir, a.gun, flat)
        with open(os.path.join(a.out_dir, a.gun + '.muzzle.json'), 'w') as f:
            json.dump({'framesPerDirection': n, 'elevations': info['gun_elevations'],
                       'muzzle': [[round(v * scale) for v in q] for row in info['gun_muzzle'] for q in row]}, f)
    if a.gun_shadow:
        info = info_of(a.gun_shadow)
        n = len(info['gun_elevations'])
        write_rows([load(a.gun_shadow, f'gun_shd_{k:02d}_{e:02d}', info, True) for k in range(FRAMES) for e in range(n)],
                   n, a.out_dir, a.gun + '_shd', [0] * 768)
    if a.gun_recoil:
        info = info_of(a.gun_recoil)
        ms = info['gun_recoil_ms']
        n = len(info['gun_elevations'])
        paths = [os.path.join(a.gun_recoil, f'grc_{k:02d}_{e:02d}_{f:02d}.png')
                 for k in range(FRAMES) for e in range(n) for f in range(len(ms))]
        with ProcessPoolExecutor(4) as pool:   # thousands of big pictures
            cut = pool.map(pack_gear.frame, paths, [info['supersample'] / scale] * len(paths),
                           [info['anchor']] * len(paths), chunksize=16)
            frames = [indexed(c) for c in cut]
        write_rows(frames,
                   n * len(ms), a.out_dir, a.gun + '_rcl', flat, ms * (n * FRAMES))
        path = os.path.join(a.out_dir, a.gun + '.muzzle.json')
        with open(path) as f:
            points = json.load(f)
        points['recoilElevations'] = info['gun_elevations']
        with open(path, 'w') as f:
            json.dump(points, f)
    if a.gun_flash:
        info = info_of(a.gun_flash)
        ms = info['gun_flash_ms']
        with ProcessPoolExecutor(4) as pool:
            # a sheet an elevation: the game keeps only the ones it needs
            for e, deg in enumerate(info['gun_elevations']):
                paths = [os.path.join(a.gun_flash, f'fla_{k:02d}_{e:02d}_{f:02d}.png')
                         for k in range(FRAMES) for f in range(len(ms))]
                frames = list(pool.map(flash_frame, paths, [info['supersample'] / scale] * len(paths),
                                       [info['anchor']] * len(paths), chunksize=16))
                write_rows(frames, len(ms), a.out_dir, f'{a.gun}_fla_{int(deg):02d}', None, ms * FRAMES)
    if a.lock_render:
        info = info_of(a.lock_render)
        n = info['lock_phases']
        write_rows([load(a.lock_render, f'lck_{k:02d}_{q:02d}', info) for k in range(FRAMES) for q in range(n)],
                   n, a.out_dir, a.lock + '_lck', flat)


if __name__ == '__main__':
    main()
