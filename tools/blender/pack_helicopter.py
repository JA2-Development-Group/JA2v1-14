#!/usr/bin/env python3
"""Pack a helicopter's own layers rendered by render_tank_32.py --rotor, --tail-rotor,
--missiles, --belly-gun, --missile-fly and --missile-fire into the game's files
(docs/ah-64d-apache-pipeline-plan.md, stages B2 to B4, G6). Its hull, wheels, lamps and
shadow are any vehicle's: pack_gear.py and pack_shadows.py.

Usage: pack_helicopter.py RENDER_DIR OUT_DIR --hull ah64_rot --palette-from HULL.png
                     --match-colours PICTURE --frames-from RENDER_DIR
                     [--saturation 1.6] [--highlights K] [--brightness 1.0] [--scale 13/10]
                     [--smears 4,8,16,32] [--strength 1.05,1.2,1.7,2.8] [--smear-phases 16]
                     [--rear-rotor] [--max-width 640] [--tail-smears 8] [--tail-strength 1.7] [--tail-smear-phases 8] [--gun ah64_gun] [--level-gun]
                     [--missile ah64_hf]

What RENDER_DIR's render.json names is packed.

rotor (mro_PP.png) and tail_rotor (tro_KK_PP.png):
- <hull>_mro.png + .png.json: the main rotor standing or turning slowly, one frame
  a phase of one blade pitch, the offsets from its hub; it is level, so the same
  frames serve all directions of the hull;
- <hull>_mrs.png + .png.json: the same rotor smeared by its turning, in full colour
  with its real alpha: --smears levels x --smear-phases frames. A level is the mean
  of that many neighbouring phases with its middle on the frame's own phase; each
  level smears twice as much as the one before it, the widest half a blade pitch;
- with --rear-rotor (a tandem's second one, --rotor-object rear_rotor): the same as
  <hull>_rro and <hull>_rrs;
- <hull>_tro.png + .png.json: the tail rotor, 32 directions x the phases of its
  repeat, the offsets from the hull's anchor;
- <hull>_trs.png + .png.json: the tail rotor smeared, 32 directions x levels x phases
  (--tail-smear-phases: fewer than the sharp one's, for a large one's memory).

A blade smeared over n phases covers a pixel for 1 / n of the time and nearly
disappears; the eye and photos show it stronger: --strength multiplies its alpha.

missiles (msl_KK_SS.png; rendered with --each: <hull>_wpn, each weapon alone):
- <hull>_msl.png + .png.json: 32 directions x how many are left (frame SS: SS + 1),
  the offsets from the hull's anchor.

gun_angles (gun_KK_EE.png), with --gun NAME:
- <gun>.png + .png.json: 32 directions x angles below the horizon, the offsets from
  the ground under the gun's trunnion;
- <gun>.offsets.json: that point's place per direction of the hull, as a turret's;
- <gun>.muzzle.json: "angles" (degrees below the horizon) and "muzzle", the muzzle's
  pixel per frame from the gun's anchor.
With --level-gun only the first angle: 32 frames, a turret's file.
With gun_shd_KK_00.png there (--belly-gun --shadow into the same folder):
- <gun>_shd.png + .png.json: the level gun's shadow, 32 directions, palette index 254.

flash_angles (fla_KK_EE_FF.png, --belly-fire), with --gun NAME:
- <gun>_fla_EE.png + .png.json: the muzzle flash at EE degrees below the horizon, 32
  directions x its frames with their times, in full colour with its soft alpha, the
  offsets as the gun's (as pack_gun.py's --gun-flash).

fly_angles (fly_KK_EE_FF.png, --missile-fly), with --missile NAME:
- <missile>.png + .png.json: the missile in flight, 32 directions x angles below the
  horizon x the pictures of its flame, the offsets from its middle, in full colour: its
  body as the hull, its flame as rendered.
launch_ms (mfl_KK_S_FF.png, --missile-fire), with --missile NAME:
- <missile>.png + .png.json: the launch flash, 32 directions x 2 wings (left, right) x
  its frames with their times, the offsets from the missile's rail.

--doors DIR,DIR,... (the hull rendered with its door open further and further, the last one
open: hull_KK.png with KK of --doors-frames), RENDER_DIR the same with the door shut:
- <hull>_dor.png + .png.json: each of those directions x the phases, only what differs from
  the shut hull, drawn over it (docs/mi-24v-sliding-doors-plan.md).

--alone: the renders of --doors show one part alone, cut by what is in front of it, so
several moving parts can overlap (docs/mi-26-halo-pipeline-plan.md, B4). One list of
renders for each of --doors-frames, divided by ';', where a direction has a part of its
own (the door on the viewer's side is the left or the right one). RENDER_DIR is the hull
without any of the parts; --cut-hull writes it, with the pixels of --frames-from
wherever the two hardly differ.
- --layer _NAME: that name instead of _dor (a ramp's _rmp, its extensions' _rmx, ...).
- with --cut-hull _NAME also <hull>_NAME.png + .png.json: the hull (of --frames-from) in
  those directions without what is seen of the shut one but not of an opening one, such as
  a tail that opens downwards. A picture over the hull cannot take that away: the game
  draws this one instead while it is open (docs/mh-47e-chinook-pipeline-plan.md, B5).

The sharp frames are cut at half alpha and in the palette of the hull
(--palette-from), graded as the hull (as pack_gear.py); the smeared ones have the
same grade without the palette.
"""

import argparse
import json
import os
import sys

from PIL import Image, ImageChops, ImageFilter

sys.path.insert(0, os.path.dirname(__file__))
import pack_frames  # noqa: E402
import pack_gun  # noqa: E402
import pack_shadows  # noqa: E402

DIRECTIONS = 32
MAX_FRAME_WIDTH = 600  # the game's MAX_TANK_LAYER_FRAME_WIDTH


def scaled(path, ss, anchor):
    """The render scaled down, its colours multiplied by the alpha (RGBa), and the
    anchor's pixel."""
    im = Image.open(path).convert('RGBA')
    box = im.getchannel('A').getbbox()
    if box and (box[0] == 0 or box[1] == 0 or box[2] == im.width or box[3] == im.height):
        raise SystemExit(f'{path} touches the frame edge: render again with a bigger --resolution')
    im = im.convert('RGBa')
    ax, ay = round(anchor[0] / ss), round(anchor[1] / ss)
    w, h = round(im.width / ss), round(im.height / ss)
    return im.resize((w, h), Image.LANCZOS), ax, ay


def mean(a, b):
    return Image.merge('RGBa', [ImageChops.add(x, y, 2.0) for x, y in zip(a.split(), b.split())])


class Phases:
    """The phases of one turning part and the means of neighbouring ones."""

    def __init__(self, images):
        self.images = images
        self.cache = {}

    def smeared(self, first, n):
        first %= len(self.images)
        if n == 1:
            return self.images[first]
        if (first, n) not in self.cache:
            self.cache[first, n] = mean(self.smeared(first, n // 2), self.smeared(first + n // 2, n // 2))
        return self.cache[first, n]


def max_channel(im):
    r, g, b = im.split()
    return ImageChops.lighter(ImageChops.lighter(r, g), b)


def stronger(im, gain):
    r, g, b, a = im.convert('RGBA').split()
    return Image.merge('RGBA', (r, g, b, a.point(lambda v: min(255, round(v * gain)))))


def cropped(im, ax, ay, least=1):
    box = im.getchannel('A').point(lambda v: 255 if v >= least else 0).getbbox()
    if box is None:
        return Image.new(im.mode, (1, 1)), 0, 0
    return im.crop(box), box[0] - ax, box[1] - ay


def write_rows(frames, a_row, a_direction, out_dir, name, flat=None, outline=True):
    """A sheet of a_row frames a row and its .png.json (as pack_gear.py's); outline: False
    where the game never draws one (it would keep another byte a pixel for it)."""
    rows = [frames[i:i + a_row] for i in range(0, len(frames), a_row)]
    width = max(sum(im.width for im, _, _ in row) for row in rows)
    heights = [max(im.height for im, _, _ in row) for row in rows]
    if width > 65535 or width * sum(heights) > 1 << 26:
        raise SystemExit(f'{name}: a sheet of {width}x{sum(heights)} is too large for the game')
    sheet = Image.new('P' if flat else 'RGBA', (width, sum(heights)), 0)
    if flat:
        sheet.putpalette(flat)
    rects, y = [], 0
    for row, h in zip(rows, heights):
        x = 0
        for im, ox, oy in row:
            sheet.paste(im, (x, y))
            rects.append({'x': x, 'y': y, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
            x += im.width
        y += h
    sheet.save(os.path.join(out_dir, name + '.png'), **({'transparency': 0} if flat else {}))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({**({} if outline else {'outline': False}), 'animation': {'framesPerDirection': a_direction}, 'frames': rects}, f, indent=1)
    widest = max(r['w'] for r in rects)
    print(f'{name}.png: {len(frames)} frames ({a_direction} a direction), widest {widest} px, sheet {width}x{sum(heights)}')
    if widest > MAX_FRAME_WIDTH:
        raise SystemExit(f'{name}: a frame is wider than {MAX_FRAME_WIDTH} px')


def numbers(text, kind):
    return [kind(v) for v in text.split(',')]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--hull', required=True, help='the hull file name, e.g. ah64_rot')
    p.add_argument('--palette-from', required=True, help="the hull's palette (a palettised PNG)")
    p.add_argument('--match-colours', required=True, metavar='PICTURE', help="as the hull's pack_gear.py")
    p.add_argument('--frames-from', required=True, metavar='RENDER_DIR', help="as the hull's pack_gear.py")
    p.add_argument('--saturation', type=float, default=1.6, help='as pack_frames.py')
    p.add_argument('--match-contrast', type=float, default=1.0, help='as pack_frames.py')
    p.add_argument('--highlights', type=int, metavar='K', help='as pack_frames.py')
    p.add_argument('--brightness', type=float, default=1.0, help='as pack_frames.py')
    p.add_argument('--scale', default='1')
    p.add_argument('--smears', default='4,8,16,32', help='the phases a level smears, each twice the one before')
    p.add_argument('--strength', default='1.05,1.2,1.7,2.8', help="each level's alpha times this")
    p.add_argument('--smear-phases', type=int, default=16, help='frames of a level')
    p.add_argument('--rear-rotor', action='store_true', help="the rotor is a tandem's rear one: _rro, _rrs")
    p.add_argument('--tail-smears', default='8')
    p.add_argument('--tail-strength', default='1.7')
    p.add_argument('--tail-smear-phases', type=int, help='frames of a level, as many as rendered without it')
    p.add_argument('--gun', metavar='NAME', help="the gun's file name, e.g. ah64_gun")
    p.add_argument('--level-gun', action='store_true', help='only its first angle')
    p.add_argument('--missile', metavar='NAME', help="the flying missile's or its launch flash's file name, e.g. ah64_hf")
    p.add_argument('--doors', metavar='DIR,DIR,...', help='the renders with the sliding doors open further and further')
    p.add_argument('--alone', action='store_true', help='with --doors: they show the moving part alone')
    p.add_argument('--doors-frames', default='8,24', help="the hull's frames in them")
    p.add_argument('--layer', default='_dor', help="with --doors: the layer's name")
    p.add_argument('--cut-hull', metavar='_NAME', help='with --doors: also the hull without what vanishes when it opens')
    p.add_argument('--max-width', type=int, default=MAX_FRAME_WIDTH, help='the widest frame allowed, if the game takes more')
    a = p.parse_args()
    globals()['MAX_FRAME_WIDTH'] = a.max_width
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    os.makedirs(a.out_dir, exist_ok=True)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    ss = info['supersample'] / scale
    anchor = info['anchor']

    ref = Image.open(a.palette_from)
    if ref.mode != 'P':
        raise SystemExit(f'{a.palette_from} is not palettised')
    flat = ref.getpalette()[:768]
    pal = [tuple(flat[i:i + 3]) for i in range(0, 768, 3)]
    with open(os.path.join(a.frames_from, 'render.json')) as f:
        finfo = json.load(f)
    pack_frames.SCALE = scale
    parts = [pack_frames.load_frames(a.frames_from, 'hull', finfo)]
    matched = pack_frames.matching_grade(parts, a.match_colours, a.saturation, a.match_contrast, a.highlights)
    colours, indices = {}, {}

    def colour(c):
        if c not in colours:
            v = matched(*c)
            colours[c] = tuple(min(255, round(q * a.brightness)) for q in v)
        return colours[c]

    def index(c):
        if c not in indices:
            r, g, b = colour(c)
            indices[c] = min(range(1, 254), key=lambda i: (pal[i][0] - r) ** 2 + (pal[i][1] - g) ** 2 + (pal[i][2] - b) ** 2)
        return indices[c]

    def graded(im):
        """In the vehicle's colours, still with its soft alpha (RGBa)."""
        im = im.convert('RGBA')
        im.putdata([(*colour(q[:3]), q[3]) if q[3] else (0, 0, 0, 0) for q in im.getdata()])
        return im.convert('RGBa')

    def sharp(im, ax, ay):
        """Cut at half alpha, in the palette."""
        im = im.convert('RGBA')
        im.putalpha(im.getchannel('A').point(lambda v: 255 if v >= 128 else 0))
        im, ox, oy = cropped(im, ax, ay)
        idx = Image.new('P', im.size, 0)
        idx.putdata([index(q[:3]) if q[3] else 0 for q in im.getdata()])
        return idx, ox, oy

    def in_flight(im, ax, ay):
        """In full colour with its soft alpha: the body in the vehicle's colours, the
        flame's bright pixels as they are."""
        def pixel(r, g, b, alpha):
            if alpha < 8:
                return 0, 0, 0, 0
            burns = (r > b + 35 and r > 110) or min(r, g, b) > 200
            return (r, g, b, alpha) if burns else (*colour((r, g, b)), alpha)

        im = im.convert('RGBA')
        im.putdata([pixel(*q) for q in im.getdata()])
        return cropped(im, ax, ay, 8)

    def levels(phases, smears, strengths, count):
        """The smeared frames of one direction: each level's count phases."""
        n = len(phases.images)
        if n % count:
            raise SystemExit(f'{count} smeared phases do not divide the {n} rendered ones')
        return [stronger(phases.smeared(q * n // count - s // 2, s), g) for s, g in zip(smears, strengths) for q in range(count)]

    if a.doors:
        def solid(im):
            return im.convert('RGBA').getchannel('A').point(lambda v: 255 if v >= 128 else 0)

        opened, cut = [], []
        directions = numbers(a.doors_frames, int)
        if a.alone:
            lists = [part.split(',') for part in a.doors.split(';')]
            if len(lists) == 1:
                lists *= len(directions)
            if len(lists) != len(directions) or len({len(v) for v in lists}) != 1:
                raise SystemExit('--alone: one list of renders, or one as long for each of --doors-frames')
            for k, renders in zip(directions, lists):
                opened += [sharp(*scaled(os.path.join(d, f'hull_{k:02d}.png'), ss, anchor)) for d in renders]
                if a.cut_hull:
                    bare, ax, ay = scaled(os.path.join(a.render_dir, f'hull_{k:02d}.png'), ss, anchor)
                    whole, wx, wy = scaled(os.path.join(a.frames_from, f'hull_{k:02d}.png'), finfo['supersample'] / scale, finfo['anchor'])
                    if (wx, wy, whole.size) != (ax, ay, bare.size):
                        raise SystemExit('--alone: RENDER_DIR and --frames-from differ in size')
                    same = max_channel(ImageChops.difference(bare.convert('RGB'), whole.convert('RGB'))).point(lambda v: 255 if v < 16 else 0)
                    same = ImageChops.multiply(same.filter(ImageFilter.MedianFilter(3)), ImageChops.multiply(solid(whole), solid(bare)))
                    print(f"direction {k}: {solid(bare).histogram()[255] - same.histogram()[255]} pixels of the hull are not the whole one's")
                    bare, whole = bare.convert('RGBA'), whole.convert('RGBA')
                    bare.paste(whole, (0, 0), same)
                    cut.append(sharp(bare, ax, ay))
            write_rows(opened, len(lists[0]), len(lists[0]), a.out_dir, a.hull + a.layer, flat)
            if cut:
                write_rows(cut, 1, 1, a.out_dir, a.hull + a.cut_hull, flat)
            return
        for k in directions:
            shut, ax, ay = scaled(os.path.join(a.render_dir, f'hull_{k:02d}.png'), ss, anchor)
            phases = [scaled(os.path.join(d, f'hull_{k:02d}.png'), ss, anchor)[0] for d in a.doors.split(',')]
            gone = Image.new('L', shut.size, 0)
            for im in phases:
                gone = ImageChops.lighter(gone, ImageChops.subtract(solid(shut), solid(im)))
            print(f'direction {k}: {gone.histogram()[255]} pixels of the shut hull vanish')
            for im in phases:
                # (a little more around it: the renders differ by their noise too)
                off = max_channel(ImageChops.difference(im.convert('RGB'), shut.convert('RGB'))).point(lambda v: 255 if v >= 10 else 0)
                off = off.filter(ImageFilter.MedianFilter(3)).filter(ImageFilter.MaxFilter(3))
                if a.cut_hull:
                    off = ImageChops.lighter(off, gone)
                alpha = solid(im)
                im = im.convert('RGBA')
                im.putalpha(ImageChops.multiply(alpha, off))
                opened.append(sharp(im, ax, ay))
            if a.cut_hull:
                im, ax, ay = scaled(os.path.join(a.frames_from, f'hull_{k:02d}.png'), finfo['supersample'] / scale, finfo['anchor'])
                alpha = ImageChops.subtract(solid(im), gone)
                im = im.convert('RGBA')
                im.putalpha(alpha)
                cut.append(sharp(im, ax, ay))
        n = len(opened) // len(directions)
        write_rows(opened, n, n, a.out_dir, a.hull + a.layer, flat)
        if cut:
            write_rows(cut, 1, 1, a.out_dir, a.hull + a.cut_hull, flat)
        return
    if 'rotor' in info:
        n = info['rotor']['phases']
        got = [scaled(os.path.join(a.render_dir, f'mro_{i:02d}.png'), ss, anchor) for i in range(n)]
        ax, ay = got[0][1:]
        write_rows([sharp(im, ax, ay) for im, _, _ in got], n // 4, n, a.out_dir, a.hull + ('_rro' if a.rear_rotor else '_mro'), flat)
        smears = numbers(a.smears, int)
        if smears[-1] * 2 != n or any(v * 2 != w for v, w in zip(smears, smears[1:])):
            raise SystemExit(f'--smears {a.smears}: each twice the one before, the last half of the {n} phases')
        blurred = levels(Phases([graded(im) for im, _, _ in got]), smears, numbers(a.strength, float), a.smear_phases)
        write_rows([cropped(im, ax, ay, 2) for im in blurred], a.smear_phases, a.smear_phases, a.out_dir, a.hull + ('_rrs' if a.rear_rotor else '_mrs'), outline=False)
    if 'tail_rotor' in info:
        n = info['tail_rotor']['phases']
        smears = numbers(a.tail_smears, int)
        if smears[-1] * 2 != n or any(v * 2 != w for v, w in zip(smears, smears[1:])):
            raise SystemExit(f'--tail-smears {a.tail_smears}: each twice the one before, the last half of the {n} phases')
        few = a.tail_smear_phases or n
        cut, blurred = [], []
        for k in range(DIRECTIONS):
            got = [scaled(os.path.join(a.render_dir, f'tro_{k:02d}_{i:02d}.png'), ss, anchor) for i in range(n)]
            ax, ay = got[0][1:]
            cut += [sharp(im, ax, ay) for im, _, _ in got]
            blurred += [cropped(im, ax, ay, 2) for im in levels(Phases([graded(im) for im, _, _ in got]), smears,
                                                              numbers(a.tail_strength, float), few)]
        write_rows(cut, n, n, a.out_dir, a.hull + '_tro', flat)
        write_rows(blurred, few * len(smears), few * len(smears), a.out_dir, a.hull + '_trs')
    if 'missiles' in info:
        n = info['missiles']
        got = [sharp(*scaled(os.path.join(a.render_dir, f'msl_{k:02d}_{i:02d}.png'), ss, anchor))
               for k in range(DIRECTIONS) for i in range(n)]
        write_rows(got, n, n, a.out_dir, a.hull + ('_wpn' if info.get('each') else '_msl'), flat)
    if 'gun_angles' in info and a.gun:
        n = 1 if a.level_gun else len(info['gun_angles'])
        got = [sharp(*scaled(os.path.join(a.render_dir, f'gun_{k:02d}_{i:02d}.png'), ss, anchor))
               for k in range(DIRECTIONS) for i in range(n)]
        write_rows(got, max(n, 8), n, a.out_dir, a.gun, flat)
        with open(os.path.join(a.out_dir, a.gun + '.offsets.json'), 'w') as f:
            json.dump({'offsets': [[round(x * scale), round(y * scale)] for x, y in info['turret_offsets']]}, f)
        with open(os.path.join(a.out_dir, a.gun + '.muzzle.json'), 'w') as f:
            json.dump({'framesPerDirection': n, 'angles': info['gun_angles'][:n],
                       'muzzle': [[round(x * scale), round(y * scale)] for row in info['gun_muzzle'] for x, y in row[:n]]}, f)
        if os.path.exists(os.path.join(a.render_dir, 'gun_shd_00_00.png')):
            pack_shadows.write_sheet(pack_shadows.load_shadows(a.render_dir, 'gun', info, scale, range(DIRECTIONS), '_00'),
                                     a.out_dir, a.gun + '_shd')
    if 'flash_angles' in info and a.gun:
        ms = info['flash_ms']
        for i, deg in enumerate(info['flash_angles']):
            got = [pack_gun.flash_frame(os.path.join(a.render_dir, f'fla_{k:02d}_{i:02d}_{f:02d}.png'), ss, anchor)
                   for k in range(DIRECTIONS) for f in range(len(ms))]
            pack_gun.write_rows(got, len(ms), a.out_dir, f'{a.gun}_fla_{round(deg):02d}', None, ms * DIRECTIONS)
    if 'fly_angles' in info and a.missile:
        n, ms = len(info['fly_angles']), info['fly_ms']
        got = [in_flight(*scaled(os.path.join(a.render_dir, f'fly_{k:02d}_{i:02d}_{f:02d}.png'), ss, anchor))
               for k in range(DIRECTIONS) for i in range(n) for f in range(len(ms))]
        pack_gun.write_rows(got, n * len(ms), a.out_dir, a.missile, None, ms * n * DIRECTIONS)
    if 'launch_ms' in info and a.missile:
        ms = info['launch_ms']
        got = [pack_gun.flash_frame(os.path.join(a.render_dir, f'mfl_{k:02d}_{s}_{f:02d}.png'), ss, anchor)
               for k in range(DIRECTIONS) for s in range(2) for f in range(len(ms))]
        pack_gun.write_rows(got, 2 * len(ms), a.out_dir, a.missile, None, ms * 2 * DIRECTIONS)


if __name__ == '__main__':
    main()
