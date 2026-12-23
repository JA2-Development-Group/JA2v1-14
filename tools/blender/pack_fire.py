#!/usr/bin/env python3
"""Pack the cannon shot rendered by render_tank_32.py --fire into the game's
files (docs/m1a2-abrams-pipeline-plan.md, stage B4).

Usage: pack_fire.py RENDER_DIR OUT_DIR --turret tnk4_tur --palette-from TURRET.png
                    [--grade ja2 | --match-colours PICTURE --frames-from RENDER_DIR
                     [--saturation 1.0]] [--scale 3/2] [--preview GIF]
With --match-colours (a turret packed by pack_frames.py --match-colours, the
T-90) the recoil frames get the same grade: worked out again from the hull and
turret frames of --frames-from (pack_frames.py's RENDER_DIR) and PICTURE.

From RENDER_DIR (rcl_KK_FF.png, fla_KK_FF.png, render.json, fire.json):
- <turret>_rcl.png + .png.json: the turret with the gun recoiling, 32
  directions x the recoil frames, in the palette of the installed turret
  (--palette-from, graded as it was packed: --grade), each frame cropped with
  its offset from the anchor and its duration (fire.json recoil_ms); the game
  draws it instead of the turret after a cannon shot (docs/tank-recoil-plan.md);
- <turret>_fla.png + .png.json: the muzzle flash, full colour with its soft
  alpha, 32 directions x the flash frames with their durations (fire.json
  flash_ms), drawn over the turret (docs/tank-flash-frame-durations-plan.md).

With --mg (render_tank_32.py --mg-fire: mgf_KK_FF.png, mg.json) only
<turret>_mgf.png + .png.json: the roof machine gun's flash, full colour with
its soft alpha, 32 directions x its frames with their durations (mg.json
mg_flash_ms); it wins over <turret>_mgf.sti. No --palette-from needed.
"""

import argparse
import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import pack_frames  # noqa: E402

FRAMES = 32


def scaled(path, ss):
    im = Image.open(path).convert('RGBA')
    box = im.getchannel('A').getbbox()
    if box and (box[0] == 0 or box[1] == 0 or box[2] == im.width or box[3] == im.height):
        # cut by the render's frame (a flash ahead of a long barrel)
        raise SystemExit(f'{path} touches the frame edge: render again with a bigger '
                         f'render_tank_32.py --resolution')
    im = im.convert('RGBa')   # premultiplied: no dark fringes
    im = im.resize((round(im.width / ss), round(im.height / ss)), Image.LANCZOS)
    return im.convert('RGBA')


def offset_frame(im, box, anchor, ss):
    ax, ay = anchor
    return im.crop(box), box[0] - round(ax / ss), box[1] - round(ay / ss)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--turret', required=True, help='the turret file name, e.g. tnk4_tur')
    p.add_argument('--palette-from', help='the installed turret PNG (palettised); not with --mg')
    p.add_argument('--mg', action='store_true', help="pack the roof machine gun's flash (mgf_KK_FF.png) only")
    p.add_argument('--grade', default='ja2', help="the turret's grade (pack_frames.GRADE), 'none' for none")
    p.add_argument('--scale', default='1')
    p.add_argument('--match-colours', metavar='PICTURE', help="the turret's pack_frames.py --match-colours picture")
    p.add_argument('--frames-from', metavar='RENDER_DIR', help="with --match-colours: pack_frames.py's RENDER_DIR")
    p.add_argument('--saturation', type=float, default=1.6, help='with --match-colours: as pack_frames.py')
    p.add_argument('--match-contrast', type=float, default=1.0, help='with --match-colours: as pack_frames.py')
    p.add_argument('--highlights', type=int, metavar='K', help='with --match-colours: as pack_frames.py')
    p.add_argument('--brightness', type=float, default=1.0, help="as the turret's pack_frames.py --brightness")
    p.add_argument('--recoil-only', action='store_true', help='pack the recoil only, not the flash')
    p.add_argument('--preview', help='an animated GIF of a few directions (turret + flash)')
    a = p.parse_args()
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    os.makedirs(a.out_dir, exist_ok=True)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    ss = info['supersample'] / scale
    anchor = info['anchor']
    if a.mg:
        pack_mg(a, ss, anchor)
        return
    if not a.palette_from:
        raise SystemExit('--palette-from is needed (but for --mg)')
    with open(os.path.join(a.render_dir, 'fire.json')) as f:
        fire = json.load(f)
    n_rcl, n_fla = len(fire['recoil_ms']), len(fire['flash_ms'])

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
        matched = pack_frames.matching_grade(parts, a.match_colours, a.saturation, a.match_contrast, a.highlights)
    cache = {}

    def index(r, g, b):
        c = matched(r, g, b) if matched else pack_frames.graded(r, g, b, grade) if grade else (r, g, b)
        if a.brightness != 1:
            c = tuple(min(255, v * a.brightness) for v in c)
        if c not in cache:
            cache[c] = min(range(1, 254), key=lambda i: (pal[i][0] - c[0]) ** 2 +
                           (pal[i][1] - c[1]) ** 2 + (pal[i][2] - c[2]) ** 2)
        return cache[c]

    # the gun recoiling: palettised as the turret, alpha cut at 128
    rcl, rcl_rgba, durations = [], [], []
    for k in range(FRAMES):
        for f in range(n_rcl):
            im = scaled(os.path.join(a.render_dir, f'rcl_{k:02d}_{f:02d}.png'), ss)
            alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
            im.putalpha(alpha)
            fr = offset_frame(im, alpha.getbbox(), anchor, ss)
            idx = Image.new('P', fr[0].size, 0)
            idx.putdata([index(r, g, b) if al else 0 for r, g, b, al in fr[0].getdata()])
            rcl.append((idx, fr[1], fr[2]))
            durations.append(fire['recoil_ms'][f])
    rects = write_sheet(rcl, a.out_dir, a.turret + '_rcl', n_rcl, durations, pal)
    rcl_rgba = pack_frames.as_rgba(rcl, pal)
    print(f'{a.turret}_rcl.png: {len(rcl)} frames ({n_rcl} a direction), widest {max(r["w"] for r in rects)} px')

    if a.recoil_only:
        return

    # the flash: full colour, its soft alpha kept
    fla, durations = [], []
    for k in range(FRAMES):
        for f in range(n_fla):
            im = scaled(os.path.join(a.render_dir, f'fla_{k:02d}_{f:02d}.png'), ss)
            box = im.getchannel('A').point(lambda v: 255 if v >= 8 else 0).getbbox()
            if box is None:   # faded out: one transparent pixel at the anchor
                fla.append((Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0))
            else:
                fla.append(offset_frame(im, box, anchor, ss))
            durations.append(fire['flash_ms'][f])
    rects = write_sheet(fla, a.out_dir, a.turret + '_fla', n_fla, durations)
    print(f'{a.turret}_fla.png: {len(fla)} frames ({n_fla} a direction), widest {max(r["w"] for r in rects)} px')

    if a.preview:
        preview(rcl_rgba, fla, n_rcl, n_fla, fire, a.preview)


def flash_frames(render_dir, prefix, n, ss, anchor):
    """32 directions x n flash frames, full colour with their soft alpha"""
    out = []
    for k in range(FRAMES):
        for f in range(n):
            im = scaled(os.path.join(render_dir, f'{prefix}_{k:02d}_{f:02d}.png'), ss)
            box = im.getchannel('A').point(lambda v: 255 if v >= 8 else 0).getbbox()
            if box is None:   # faded out: one transparent pixel at the anchor
                out.append((Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0))
            else:
                out.append(offset_frame(im, box, anchor, ss))
    return out


def pack_mg(a, ss, anchor):
    with open(os.path.join(a.render_dir, 'mg.json')) as f:
        ms = json.load(f)['mg_flash_ms']
    frames = flash_frames(a.render_dir, 'mgf', len(ms), ss, anchor)
    rects = write_sheet(frames, a.out_dir, a.turret + '_mgf', len(ms), ms * FRAMES)
    print(f'{a.turret}_mgf.png: {len(frames)} frames ({len(ms)} a direction), widest {max(r["w"] for r in rects)} px')


def write_sheet(frames, out_dir, name, per_dir, durations, pal=None):
    width = sum(im.width for im, _, _ in frames)
    height = max(im.height for im, _, _ in frames)
    if pal:
        sheet = Image.new('P', (width, height), 0)
        sheet.putpalette([v for c in pal for v in c])
    else:
        sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    rects, x = [], 0
    for (im, ox, oy), ms in zip(frames, durations):
        sheet.paste(im, (x, 0))
        rects.append({'x': x, 'y': 0, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy, 'duration': ms})
        x += im.width
    if pal:
        sheet.save(os.path.join(out_dir, name + '.png'), transparency=0)
    else:
        sheet.save(os.path.join(out_dir, name + '.png'))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': per_dir}, 'frames': rects}, f, indent=1)
    return rects


def preview(rcl, fla, n_rcl, n_fla, fire, path, dirs=(0, 4, 12, 20, 28)):
    """The shot's timeline at the game's size x2 for a few directions side
    by side; 10 ms ticks, then a pause."""
    def at(times, ms):
        t = 0
        for i, d in enumerate(times):
            t += d
            if ms < t:
                return i
        return None
    total = max(sum(fire['recoil_ms']), sum(fire['flash_ms']))
    cells = []
    for k in dirs:
        xs = [ox for _, ox, _ in rcl[k * n_rcl:(k + 1) * n_rcl]] + [ox for _, ox, _ in fla[k * n_fla:(k + 1) * n_fla]]
        ys = [oy for _, _, oy in rcl[k * n_rcl:(k + 1) * n_rcl]] + [oy for _, _, oy in fla[k * n_fla:(k + 1) * n_fla]]
        x1 = max(ox + im.width for im, ox, _ in rcl[k * n_rcl:(k + 1) * n_rcl] + fla[k * n_fla:(k + 1) * n_fla])
        y1 = max(oy + im.height for im, _, oy in rcl[k * n_rcl:(k + 1) * n_rcl] + fla[k * n_fla:(k + 1) * n_fla])
        cells.append((k, min(xs), min(ys), x1, y1))
    cw = max(c[3] - c[1] for c in cells) + 8
    ch = max(c[4] - c[2] for c in cells) + 8
    shots = []
    for ms in list(range(0, total + 40, 20)) + [total + 40] * 5:
        canvas = Image.new('RGBA', (cw * len(cells), ch), (90, 90, 80, 255))
        for i, (k, x0, y0, _, _) in enumerate(cells):
            r = at(fire['recoil_ms'], ms)
            if r is None:
                r = n_rcl - 1
            im, ox, oy = rcl[k * n_rcl + r]
            canvas.alpha_composite(im, (i * cw + 4 + ox - x0, 4 + oy - y0))
            f = at(fire['flash_ms'], ms)
            if f is not None:
                im, ox, oy = fla[k * n_fla + f]
                canvas.alpha_composite(im, (i * cw + 4 + ox - x0, 4 + oy - y0))
        canvas = canvas.convert('RGB')
        shots.append(canvas.resize((canvas.width * 2, canvas.height * 2), Image.NEAREST))
    shots[0].save(path, save_all=True, append_images=shots[1:], duration=[20] * (len(shots) - 5) + [200] * 5, loop=0)
    print('preview', path)


if __name__ == '__main__':
    main()
