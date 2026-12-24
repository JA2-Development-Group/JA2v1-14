#!/usr/bin/env python3
"""Pack a vehicle's wreck, rendered by render_tank_32.py --only hull (and its
shadow pass --only hull --shadow) at the 8 frames 0,4,...,28, into the game's
corpse picture (docs/hummer-wreck-plan.md, stage W-B2).

Usage: pack_wreck.py RENDER_DIR OUT_DIR --name m1025_wreck --scale 13/10
                     [--match-colours PICTURE --frames-from LIVE_RENDER_DIR
                      [--saturation 1.0] | --grade ja2] [--brightness F] [--black N] [--preview PNG]

From RENDER_DIR (hull_KK.png, hull_shd_KK.png, render.json) writes to OUT_DIR
<name>.png + <name>.png.json: 8 frames, one a direction in the order of a
corpse's picture (OneCDirection: NW, N, NE, E, SE, S, SW, W; frame i is the
32 direction render's frame 4 i), in a palette of their own colours with the
shadow baked in as the game's shadow index 254 (a corpse gets no code shadow).
The colours are graded as the live vehicle's were (--match-colours with
--frames-from the live vehicle's pack_frames.py RENDER_DIR: the same
render-to-game grade, so the wreck's soot stays soot), else by --grade.
Each frame is scaled and cut as pack_frames.py does (alpha at 128, cropped to
the picture and its shadow, the offset from the anchor).
"""
import argparse
import json
import os
import sys
from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import pack_frames  # noqa: E402

FRAMES = [4 * i for i in range(8)]
SHADOW = 254


def load(render_dir, info, scale):
    """Per frame the picture (RGBA, alpha cut) and the shadow mask, both
    cropped to their union, with its offset from the anchor."""
    ss = info['supersample'] / scale
    ax, ay = info['anchor']
    out = []
    for k in FRAMES:
        im = Image.open(os.path.join(render_dir, f'hull_{k:02d}.png')).convert('RGBA')
        im = im.resize((round(im.width / ss), round(im.height / ss)), Image.LANCZOS)
        alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
        im.putalpha(alpha)
        sh = Image.open(os.path.join(render_dir, f'hull_shd_{k:02d}.png')).convert('RGBA')
        sh = sh.resize((round(sh.width / ss), round(sh.height / ss)), Image.LANCZOS)
        shadow = sh.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
        if shadow.size != alpha.size:
            raise SystemExit(f'hull_shd_{k:02d}.png: not the picture\'s size')
        boxes = [b for b in (alpha.getbbox(), shadow.getbbox()) if b]
        if not alpha.getbbox():
            raise SystemExit(f'hull_{k:02d}.png is empty')
        box = (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))
        out.append((im.crop(box), shadow.crop(box), box[0] - round(ax / ss), box[1] - round(ay / ss)))
    return out


def main():
    p = argparse.ArgumentParser()
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--name', required=True, help='the corpse picture, e.g. m1025_wreck (the M1025, docs/m1025-separate-vehicle-plan.md)')
    p.add_argument('--scale', default='1')
    p.add_argument('--match-colours', metavar='PICTURE')
    p.add_argument('--frames-from', metavar='LIVE_RENDER_DIR', help="with --match-colours: the live vehicle's render")
    p.add_argument('--saturation', type=float, default=1.6)
    p.add_argument('--grade', default='ja2')
    p.add_argument('--brightness', type=float, default=1.0,
                   help='the palette this many times as bright, e.g. 0.8 a fifth darker (the wrecks of one '
                        'family alike, docs/tank-wrecks-plan.md)')
    p.add_argument('--black', type=int, default=0, metavar='N',
                   help='the grade lifted the soot: grey N becomes black, 128 stays, the greys between and '
                        'over them stretched (the Tigr-M, docs/tigr-m-pipeline-plan.md, E2)')
    p.add_argument('--preview')
    a = p.parse_args()
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    pack_frames.SCALE = scale
    os.makedirs(a.out_dir, exist_ok=True)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    frames = load(a.render_dir, info, scale)
    fn = None
    if a.match_colours:
        if not a.frames_from:
            raise SystemExit('--match-colours needs --frames-from (the live vehicle\'s render)')
        with open(os.path.join(a.frames_from, 'render.json')) as f:
            live_info = json.load(f)
        live = [pack_frames.load_frames(a.frames_from, part, live_info) for part in ('hull', 'turret')
                if os.path.exists(os.path.join(a.frames_from, f'{part}_00.png'))]
        if a.match_colours in pack_frames.STANDARDS:   # docs/vehicle-colour-standard.md
            fn = pack_frames.standard_grade(live, a.match_colours, saturation=a.saturation)
        else:
            fn = pack_frames.matching_grade(live, a.match_colours, a.saturation)
    pictures = [(im, ox, oy) for im, _, ox, oy in frames]
    pal, done = pack_frames.own_palette([pictures], None if fn else a.grade, grade_fn=fn)
    pal = pack_frames.brightened(pal, a.brightness)
    if a.black:
        pal = [tuple(max(0, min(255, round((v - a.black) * 128 / (128 - a.black)))) for v in c) for c in pal]
    out = []
    for (idx, ox, oy), (_, shadow, _, _) in zip(done[0], frames):
        idx = idx.copy()
        idx.putdata([v if v else (SHADOW if s else 0) for v, s in zip(idx.get_flattened_data(), shadow.get_flattened_data())])
        out.append((idx, ox, oy))
    pack_frames.FRAMES = len(out)
    pack_frames.write_sheet(out, a.out_dir, a.name, pal)
    if a.preview:
        flat = [v for c in pal for v in c]
        cell = max(max(im.width for im, _, _ in out), max(im.height for im, _, _ in out)) + 8
        sheet = Image.new('RGB', (cell * 4, cell * 2), (95, 110, 80))
        for i, (im, _, _) in enumerate(out):
            rgb = im.copy(); rgb.putpalette(flat); rgb = rgb.convert('RGB')
            ground = Image.new('RGB', im.size, (95, 110, 80))
            mask_pic = Image.new('L', im.size, 0); mask_pic.putdata([255 if v not in (0, SHADOW) else 0 for v in im.get_flattened_data()])
            mask_shd = Image.new('L', im.size, 0); mask_shd.putdata([255 if v == SHADOW else 0 for v in im.get_flattened_data()])
            ground.paste((48, 56, 40), mask=mask_shd)
            ground.paste(rgb, mask=mask_pic)
            sheet.paste(ground, ((i % 4) * cell + 4, (i // 4) * cell + 4))
        sheet = sheet.resize((sheet.width * 2, sheet.height * 2), Image.NEAREST)
        sheet.save(a.preview)
        print('preview', a.preview)


if __name__ == '__main__':
    main()
