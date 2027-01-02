#!/usr/bin/env python3
"""Pack the running gear rendered by render_tank_32.py --gear into the game's
files (docs/m1a2-abrams-pipeline-plan.md, stage G3).

Usage: pack_gear.py RENDER_DIR OUT_DIR --hull tnk4_rot --palette-from HULL.png
                    [--grade ja2 | --match-colours PICTURE --frames-from RENDER_DIR
                     [--saturation 1.0] [--brightness 1.0]] [--scale 3/2] [--preview GIF]
       pack_gear.py RENDER_DIR OUT_DIR --hull tnk4_rot --lights [--scale 3/2]

From RENDER_DIR (hull_KK.png, trk_KK_PP.png, render.json with gear_phases):
- <hull>.png + .png.json: the hull without its running gear, 32 frames;
- <hull>_trk.png + .png.json: the running gear alone, 32 hull directions x
  the phases (one track link in all of them, so they loop), the hull's
  parts in front of it cut away; the game draws it over the hull, before the
  turret, the phase by the distance the vehicle drove.
- <hull>_str.png + .png.json, when it was rendered with --steer
  (docs/m923a2-pipeline-plan.md, stage B3): the steering wheels alone, frame =
  direction x angles x phases + angle x phases + phase, drawn over <hull>_trk.
With --lights (render_tank_32.py --lights, stage G4.2) only <hull>_lgt.png +
.png.json: the lamps' glow, 32 frames in full colour with their soft alpha
(a frame with no lamp in sight is one transparent pixel), drawn unshaded
over the hull while the headlights burn. With --lights --layer stg
(render_tank_32.py --shtora) the same for the T-90's Shtora glow, --hull
naming the turret: <turret>_stg.png, drawn over the turret while game.json
tank_shtora_glow is true.

Both in the palette of the installed hull (--palette-from: the hull and the
turret share one palette, so the turret and its recoil frames stay as they
are), graded as it was packed (--grade, or --match-colours as pack_fire.py:
the grade worked out again from pack_frames.py's RENDER_DIR, the T-90); scaled and cut as pack_frames.py
does (alpha at 128, cropped, the offset from the anchor).
With --hull-only the hull alone, from a render without --gear (the Mi-24V in flight, its
wheels folded: <name>_air; docs/mi-24v-hind-e-pipeline-plan.md, stage B2).
With --soft-edge both in full colour with softened edges, as pack_frames.py --soft-edge.
"""

import argparse
import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import pack_frames  # noqa: E402

FRAMES = 32


def frame(path, ss, anchor):
    """Scaled down, alpha cut at 128, cropped: (image, offset x, offset y);
    an empty frame (the running gear hidden behind the hull) is one
    transparent pixel at the anchor."""
    im = Image.open(path).convert('RGBA')
    box = im.getchannel('A').getbbox()
    if box and (box[0] == 0 or box[1] == 0 or box[2] == im.width or box[3] == im.height):
        raise SystemExit(f'{path} touches the frame edge: render again with a bigger --resolution')
    im = im.resize((round(im.width / ss), round(im.height / ss)), Image.LANCZOS)
    alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
    im.putalpha(alpha)
    box = alpha.getbbox()
    if box is None:
        return Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0
    return im.crop(box), box[0] - round(anchor[0] / ss), box[1] - round(anchor[1] / ss)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--hull', required=True, help='the hull file name, e.g. tnk4_rot')
    p.add_argument('--palette-from', help='the installed hull PNG (palettised); not with --lights')
    p.add_argument('--lights', action='store_true', help="pack the lamps' glow (lgt_KK.png) only")
    p.add_argument('--layer', default='lgt', choices=('lgt', 'stg'),
                   help="with --lights: lgt (the lamps, <hull>_lgt) or stg (the Shtora's glow over the turret: "
                        "render_tank_32.py --shtora, give the turret's name as --hull: <turret>_stg)")
    p.add_argument('--grade', default='ja2', help="the hull's grade (pack_frames.GRADE), 'none' for none")
    p.add_argument('--scale', default='1')
    p.add_argument('--match-colours', metavar='PICTURE', help="the hull's pack_frames.py --match-colours picture")
    p.add_argument('--frames-from', metavar='RENDER_DIR', help="with --match-colours: pack_frames.py's RENDER_DIR")
    p.add_argument('--saturation', type=float, default=1.6, help='with --match-colours: as pack_frames.py')
    p.add_argument('--brightness', type=float, default=1.0,
                   help="as the hull's pack_frames.py --brightness (its palette is that many times as bright)")
    p.add_argument('--match-contrast', type=float, default=1.0, help='with --match-colours: as pack_frames.py')
    p.add_argument('--highlights', type=int, metavar='K', help='with --match-colours: as pack_frames.py')
    p.add_argument('--max-width', type=int, default=600, help='the widest frame allowed, if the game takes more')
    p.add_argument('--hull-only', action='store_true', help='the hull alone, of a render without a running gear')
    p.add_argument('--soft-edge', action='store_true', help='full colour with softened edges (pack_frames.py)')
    p.add_argument('--preview', help='an animated GIF of a few directions driving (hull + running gear)')
    a = p.parse_args()
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    os.makedirs(a.out_dir, exist_ok=True)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    if a.lights:
        pack_lights(a, info, scale)
        return
    if not a.palette_from:
        raise SystemExit('--palette-from is needed')
    phases = info.get('gear_phases')
    if not phases and not a.hull_only:
        raise SystemExit('render.json has no gear_phases: render with render_tank_32.py --gear')
    ss = info['supersample'] / scale
    anchor = info['anchor']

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
        # (a vehicle without a turret, the M923A2, has no turret frames)
        parts = [pack_frames.load_frames(a.frames_from, part, finfo) for part in ('hull', 'turret')
                 if os.path.exists(os.path.join(a.frames_from, f'{part}_00.png'))]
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

    def palettised(fr):
        im, ox, oy = fr
        idx = Image.new('P', im.size, 0)
        idx.putdata([index(r, g, b) if al else 0 for r, g, b, al in im.get_flattened_data()])
        return idx, ox, oy

    if a.soft_edge:
        def packed(path):
            return pack_frames.soft_colours(pack_frames.soft_edge(path, ss, anchor), index, pal)
    else:
        def packed(path):
            return palettised(frame(path, ss, anchor))

    hull = [packed(os.path.join(a.render_dir, f'hull_{k:02d}.png')) for k in range(FRAMES)]
    pack_frames.FRAMES = FRAMES
    pack_frames.write_sheet(hull, a.out_dir, a.hull, None if a.soft_edge else pal)
    if a.hull_only:
        return

    gear = [packed(os.path.join(a.render_dir, f'trk_{k:02d}_{f:02d}.png')) for k in range(FRAMES) for f in range(phases)]
    write_rows(gear, phases, phases, a, a.hull + '_trk', flat)
    angles = len(info.get('steer_angles', ()))
    if angles:
        steered = [packed(os.path.join(a.render_dir, f'str_{k:02d}_{i:02d}_{f:02d}.png'))
                   for k in range(FRAMES) for i in range(angles) for f in range(phases)]
        write_rows(steered, phases, angles * phases, a, a.hull + '_str', flat)

    if a.preview:
        if not a.soft_edge:
            hull, gear = pack_frames.as_rgba(hull, pal), pack_frames.as_rgba(gear, pal)
        preview(hull, gear, phases, a.preview)


def write_rows(frames, a_row, a_direction, a, name, flat):
    """A sheet of a_row frames a row (all in one would pass the 65535 pixels a
    picture's width may have) and its .png.json."""
    rows = [frames[i:i + a_row] for i in range(0, len(frames), a_row)]
    width = max(sum(im.width for im, _, _ in row) for row in rows)
    heights = [max(im.height for im, _, _ in row) for row in rows]
    height = sum(heights)
    sheet = Image.new('RGBA', (width, height)) if a.soft_edge else Image.new('P', (width, height), 0)
    if not a.soft_edge:
        sheet.putpalette(flat)
    rects, y = [], 0
    for row, h in zip(rows, heights):
        x = 0
        for im, ox, oy in row:
            sheet.paste(im, (x, y))
            rects.append({'x': x, 'y': y, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
            x += im.width
        y += h
    sheet.save(os.path.join(a.out_dir, name + '.png'), **({} if a.soft_edge else {'transparency': 0}))
    with open(os.path.join(a.out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': a_direction}, 'frames': rects}, f, indent=1)
    widest = max(r['w'] for r in rects)
    print(f'{name}.png: {len(frames)} frames ({a_direction} a direction), widest {widest} px, sheet {width}x{height}')
    if widest > a.max_width:
        raise SystemExit(f'a running gear frame is wider than {a.max_width} px (the game\'s z-strips)')


def pack_lights(a, info, scale):
    ss = info['supersample'] / scale
    ax, ay = info['anchor']
    frames = []
    for k in range(FRAMES):
        im = Image.open(os.path.join(a.render_dir, f'{a.layer}_{k:02d}.png')).convert('RGBa')  # premultiplied
        im = im.resize((round(im.width / ss), round(im.height / ss)), Image.LANCZOS).convert('RGBA')
        box = im.getchannel('A').point(lambda v: 255 if v >= 8 else 0).getbbox()
        if box is None:
            frames.append((Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0))
        else:
            frames.append((im.crop(box), box[0] - round(ax / ss), box[1] - round(ay / ss)))
    pack_frames.FRAMES = FRAMES
    pack_frames.write_sheet(frames, a.out_dir, a.hull + '_' + a.layer)
    print(f'{a.hull}_{a.layer}.png: {len(frames)} frames, widest {max(im.width for im, _, _ in frames)} px')


def preview(hull, gear, phases, path, dirs=(0, 4, 8, 12, 20, 28)):
    """The hull with its running gear turning through the phases, a few
    directions side by side, at the game's size x2."""
    cells = []
    for k in dirs:
        items = [hull[k]] + gear[k * phases:(k + 1) * phases]
        x0 = min(ox for _, ox, _ in items)
        y0 = min(oy for _, _, oy in items)
        x1 = max(ox + im.width for im, ox, _ in items)
        y1 = max(oy + im.height for im, _, oy in items)
        cells.append((k, x0, y0, x1, y1))
    cw = max(c[3] - c[1] for c in cells) + 8
    ch = max(c[4] - c[2] for c in cells) + 8
    shots = []
    for f in range(phases * 3):
        canvas = Image.new('RGBA', (cw * len(cells), ch), (90, 90, 80, 255))
        for i, (k, x0, y0, _, _) in enumerate(cells):
            im, ox, oy = hull[k]
            canvas.alpha_composite(im, (i * cw + 4 + ox - x0, 4 + oy - y0))
            im, ox, oy = gear[k * phases + f % phases]
            canvas.alpha_composite(im, (i * cw + 4 + ox - x0, 4 + oy - y0))
        canvas = canvas.convert('RGB')
        shots.append(canvas.resize((canvas.width * 2, canvas.height * 2), Image.NEAREST))
    shots[0].save(path, save_all=True, append_images=shots[1:], duration=80, loop=0)
    print('preview', path)


if __name__ == '__main__':
    main()
