"""Pack a vehicle's rendered shadows into the game's shadow pictures
(docs/vehicle-code-shadow-plan.md, S1 D).

From RENDER_DIR (render_tank_32.py --shadow: hull_shd_KK.png, turret_shd_KK.png
and render.json) writes to OUT_DIR:

  <hull>_shd.png + .png.json     the hull's shadow, one frame per hull frame
  <turret>_shd.png + .png.json   the turret's shadow, one frame per turret frame

as the colour pictures of pack_frames.py: the frames scaled down to the
game's size times --scale (the same --scale as the colour pictures), cut at
half alpha (a hard edge, S7), cropped, their offsets from the anchor. Every
shadow pixel is palette index 254, the game's shadow index; the rest 0. The
game draws the turret's shadow at the turret's offset (<turret>.offsets.json):
no offsets of its own.

  python tools/blender/pack_shadows.py RENDER_DIR OUT_DIR [--hull tnk3_rot] [--turret tnk3_tur]
      [--scale 3/2] [--frames 0,8] [--preview preview.png --game-dir <Data>/Anims/VEHICLES]
      [--classic TNK2_ROT.STI]

--preview draws the vehicle's colour pictures from --game-dir (the installed
<hull>.png, <turret>.png and <turret>.offsets.json) over their shadows, the
turret turned against the hull (turret frame = hull frame + 4), the ground
darkened as the game's shadows; with --classic also that STI's frames with
their own painted shadows beside them, for comparison. --frames packs only
those frames (a test render), the others left empty.
"""

import argparse
import json
import os
import sys

from PIL import Image

FRAMES = 32
SHADOW_INDEX = 254
SHADOW_DARKNESS = 0.5   # the preview's shadow: the ground's colour times this
GROUND = (112, 128, 84)


def load_shadows(render_dir, part, info, scale, frames, angle=''):
    ss = info['supersample'] / scale
    ax, ay = info['anchor']
    out = []
    for k in range(FRAMES):
        path = os.path.join(render_dir, f'{part}_shd_{k:02d}{angle}.png')
        if k not in frames or not os.path.exists(path):
            out.append(None)
            continue
        a = Image.open(path).convert('RGBA').getchannel('A')
        a = a.resize((round(a.width / ss), round(a.height / ss)), Image.LANCZOS)
        a = a.point(lambda v: 255 if v >= 128 else 0)
        box = a.getbbox()
        if box is None:
            out.append(None)
            continue
        out.append((a.crop(box), box[0] - round(ax / ss), box[1] - round(ay / ss)))
    return out


def weapons_shadow(hull, render_dir, info, scale, frames, count):
    """render_tank_32.py --shadow --each: per direction what every set of the weapons
    adds to the hull's own shadow (bit i of the frame: weapon i hangs there). The two
    never overlap, so nothing is darkened twice."""
    each = [load_shadows(render_dir, 'msl', info, scale, frames, f'_{i:02d}') for i in range(count)]
    out = []
    for k in range(FRAMES):
        for some in range(1 << count):
            parts = [each[i][k] for i in range(count) if some >> i & 1 and each[i][k]]
            if not parts:
                out.append(None)
                continue
            x, y = min(p[1] for p in parts), min(p[2] for p in parts)
            whole = Image.new('L', (max(p[1] + p[0].width for p in parts) - x, max(p[2] + p[0].height for p in parts) - y), 0)
            for value, some_parts in ((255, parts), (0, [hull[k]] if hull[k] else [])):
                for m, ox, oy in some_parts:
                    whole.paste(value, (ox - x, oy - y, ox - x + m.width, oy - y + m.height), m)
            box = whole.getbbox()
            out.append((whole.crop(box), x + box[0], y + box[1]) if box else None)
    return out


def write_sheet(masks, out_dir, name, columns=0):
    """The masks side by side, palette index 254 where the shadow is; a
    missing frame is one transparent pixel."""
    frames = [m if m else (Image.new('L', (1, 1), 0), 0, 0) for m in masks]
    columns = columns or len(frames)
    rows = [frames[i:i + columns] for i in range(0, len(frames), columns)]
    width = max(sum(m.width for m, _, _ in row) for row in rows)
    height = sum(max(m.height for m, _, _ in row) for row in rows)
    sheet = Image.new('P', (width, height), 0)
    pal = [0, 0, 0] * 256
    sheet.putpalette(pal)
    rects = []
    y = 0
    for row in rows:
        x = 0
        for m, ox, oy in row:
            sheet.paste(SHADOW_INDEX, (x, y, x + m.width, y + m.height), m)
            rects.append({'x': x, 'y': y, 'w': m.width, 'h': m.height, 'offsetX': ox, 'offsetY': oy})
            x += m.width
        y += max(m.height for m, _, _ in row)
    sheet.save(os.path.join(out_dir, name + '.png'), transparency=0)
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': max(1, len(frames) // FRAMES)}, 'frames': rects}, f, indent=1)
    print(f'{name}.png: {sum(1 for m in masks if m)} frames, widest {max(r["w"] for r in rects)} px')


def game_frames(game_dir, name):
    """The installed colour picture's frames as (RGBA image, offsetX, offsetY)."""
    sheet = Image.open(os.path.join(game_dir, name + '.png')).convert('RGBA')
    with open(os.path.join(game_dir, name + '.png.json')) as f:
        rects = json.load(f)['frames']
    return [(sheet.crop((r['x'], r['y'], r['x'] + r['w'], r['y'] + r['h'])), r['offsetX'], r['offsetY'])
            for r in rects]


def darken(cell, mask, at):
    """The ground under the mask darkened (one shadow, no double darkening)."""
    dark = Image.new('RGBA', cell.size, (0, 0, 0, 0))
    m, ox, oy = mask
    shade = tuple(round(c * SHADOW_DARKNESS) for c in GROUND) + (255,)
    dark.paste(shade, (at[0] + ox, at[1] + oy, at[0] + ox + m.width, at[1] + oy + m.height), m)
    return dark


def classic_cell(sti_path, k, size):
    sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'weapon_redraw'))
    from ja2sprite import read_sti
    with open(sti_path, 'rb') as f:
        pal, frames = read_sti(f.read())
    f = frames[k % len(frames)]
    cell = Image.new('RGBA', size, GROUND + (255,))
    cx, cy = size[0] // 2, size[1] // 2
    shade = tuple(round(c * SHADOW_DARKNESS) for c in GROUND) + (255,)
    for y, row in enumerate(f.px):
        for x, v in enumerate(row):
            p = (cx + f.ox + x, cy + f.oy + y)
            if v and 0 <= p[0] < size[0] and 0 <= p[1] < size[1]:
                cell.putpixel(p, shade if v == SHADOW_INDEX else tuple(pal[v]) + (255,))
    return cell


def preview(hull_shd, turret_shd, a):
    hull = game_frames(a.game_dir, a.hull)
    turret = game_frames(a.game_dir, a.turret)
    with open(os.path.join(a.game_dir, a.turret + '.offsets.json')) as f:
        offsets = json.load(f)['offsets']
    shown = [k for k in range(FRAMES) if hull_shd[k]]
    size = (620, 420)
    cols = 2 if a.classic else 1
    out = Image.new('RGBA', (size[0] * cols * 2, size[1] * len(shown)), GROUND + (255,))
    for row, k in enumerate(shown):
        for col, t in enumerate((k, (k + 4) % FRAMES if turret_shd[(k + 4) % FRAMES] else k)):
            cell = Image.new('RGBA', size, GROUND + (255,))
            at = (size[0] // 2, size[1] // 2 + 30)
            mask = Image.new('L', size, 0)
            for shd, dx, dy in ((hull_shd[k], 0, 0), (turret_shd[t], offsets[k][0], offsets[k][1])):
                if shd:
                    m, ox, oy = shd
                    mask.paste(255, (at[0] + dx + ox, at[1] + dy + oy,
                                     at[0] + dx + ox + m.width, at[1] + dy + oy + m.height), m)
            cell.alpha_composite(darken(cell, (mask, 0, 0), (0, 0)))
            im, ox, oy = hull[k]
            cell.alpha_composite(im, (at[0] + ox, at[1] + oy))
            im, ox, oy = turret[t]
            cell.alpha_composite(im, (at[0] + offsets[k][0] + ox, at[1] + offsets[k][1] + oy))
            out.paste(cell, (col * size[0], row * size[1]))
        if a.classic:
            for col in range(2):
                out.paste(classic_cell(a.classic, k + 4 * col, size), ((2 + col) * size[0], row * size[1]))
    out.save(a.preview)
    print('preview', a.preview)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--hull', default='tnk3_rot')
    p.add_argument('--turret', default='tnk3_tur')
    p.add_argument('--scale', default='1', help="as pack_frames.py --scale, e.g. 3/2")
    p.add_argument('--frames', help='only these frames, e.g. 0,8 (a test render)')
    p.add_argument('--preview')
    p.add_argument('--game-dir', help='the installed colour pictures, for --preview')
    p.add_argument('--classic', metavar='STI', help='with --preview: an original vehicle STI beside it')
    p.add_argument('--weapons', type=int, default=0, metavar='N', help="also <hull>_wps: what each set of its N weapons adds to the hull's shadow, 2^N a direction")
    a = p.parse_args()
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    frames = set(range(FRAMES)) if not a.frames else {int(v) for v in a.frames.split(',')}
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    os.makedirs(a.out_dir, exist_ok=True)
    hull = load_shadows(a.render_dir, 'hull', info, scale, frames) if a.hull else [None] * FRAMES
    turret = load_shadows(a.render_dir, 'turret', info, scale, frames) if a.turret else [None] * FRAMES
    if a.hull:
        write_sheet(hull, a.out_dir, a.hull + '_shd')
    if a.hull and a.weapons:
        write_sheet(weapons_shadow(hull, a.render_dir, info, scale, frames, a.weapons), a.out_dir, a.hull + '_wps', 1 << a.weapons)
    if a.turret:
        write_sheet(turret, a.out_dir, a.turret + '_shd')
    if a.preview:
        if not a.game_dir:
            raise SystemExit('--preview needs --game-dir')
        preview(hull, turret, a)


if __name__ == '__main__':
    main()
