#!/usr/bin/env python3
"""Pack the frames rendered by render_tank_32.py into the game's files
(docs/blender-render-settings.md, docs/png-images.md).

Usage: pack_frames.py RENDER_DIR OUT_DIR [--hull tnk3_rot] [--turret tnk3_tur]
                      [--sti REF_TURRET.STI] [--preview PNG]

From RENDER_DIR (hull_00.png ... turret_31.png and render.json) writes to
OUT_DIR:
- <hull>.png + <hull>.png.json: the 32 hull frames;
- <turret>.png + <turret>.png.json: the 32 turret frames;
- <turret>.offsets.json: the turret's place per hull frame (render.json);
- with --sti REF_TURRET.STI also <turret>.sti: the turret's frames on one
  canvas in the palette of the reference STI, for the game's fallback (the PNG
  wins) and for tools/tank_placeholders/turret_flashes.py (flashes, muzzle).

Each frame is scaled down to the game's size (1 / supersample), its alpha cut
at 128 (no half transparent edges: the game would take dark ones for shadow)
and cropped to its pixels; its offset is the crop's top left from the anchor,
the world's origin (the vehicle's middle on the ground) in the render's middle.
"""

import argparse
import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'tank_placeholders'))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))

FRAMES = 32


def load_frames(render_dir, part, info):
    ss = info['supersample']
    ax, ay = info['anchor']
    out = []
    for k in range(FRAMES):
        im = Image.open(os.path.join(render_dir, f'{part}_{k:02d}.png')).convert('RGBA')
        im = im.resize((im.width // ss, im.height // ss), Image.LANCZOS)
        alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
        im.putalpha(alpha)
        box = alpha.getbbox()
        if box is None:
            raise SystemExit(f'{part}_{k:02d}.png is empty')
        out.append((im.crop(box), box[0] - ax // ss, box[1] - ay // ss))
    return out


def write_sheet(frames, out_dir, name):
    width = sum(im.width for im, _, _ in frames)
    height = max(im.height for im, _, _ in frames)
    sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    rects = []
    x = 0
    for im, ox, oy in frames:
        sheet.paste(im, (x, 0))
        rects.append({'x': x, 'y': 0, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
        x += im.width
    sheet.save(os.path.join(out_dir, name + '.png'))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': 1}, 'frames': rects}, f, indent=1)
    widest = max(r['w'] for r in rects)
    print(f'{name}.png: {FRAMES} frames, widest {widest} px, sheet {width}x{height}')
    if widest > 280:
        print(f'  WARNING: wider than 280 px (the game\'s z-strips allow 16 x 20 px)')
    return rects


def write_sti(frames, ref, path):
    """The frames on one canvas (their union) in the palette of the STI ref."""
    from make_tank_placeholders import nearest
    from sti import STIFile
    sti = STIFile.load(ref)
    if len(sti.frames) != FRAMES:
        raise SystemExit(f'{ref}: {len(sti.frames)} frames, expected {FRAMES}')
    left = min(ox for _, ox, _ in frames)
    top = min(oy for _, _, oy in frames)
    w = max(ox + im.width for im, ox, _ in frames) - left
    h = max(oy + im.height for im, _, oy in frames) - top
    cache = {}
    for fr, (im, ox, oy) in zip(sti.frames, frames):
        c = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        c.paste(im, (ox - left, oy - top))
        pixels, mask = bytearray(w * h), bytearray(w * h)
        for i, (r, g, b, al) in enumerate(c.getdata()):
            if al:
                key = (r, g, b)
                if key not in cache:
                    cache[key] = nearest(sti.palette, key)
                pixels[i], mask[i] = cache[key], 255
        fr.offset_x, fr.offset_y = left, top
        fr.replace_pixels(bytes(pixels), bytes(mask), w, h)
    sti.save(path)
    print(f'{path}: {FRAMES} frames {w}x{h} in the palette of {os.path.basename(ref)}')


def preview(hull, turret, offsets, path):
    cell = 300
    out = Image.new('RGBA', (8 * cell, 4 * cell), (90, 100, 70, 255))
    for k in range(FRAMES):
        cx, cy = (k % 8) * cell + cell // 2, (k // 8) * cell + cell // 2 + 40
        im, ox, oy = hull[k]
        out.alpha_composite(im, (cx + ox, cy + oy))
        im, ox, oy = turret[k]
        out.alpha_composite(im, (cx + ox + offsets[k][0], cy + oy + offsets[k][1]))
    out.save(path)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--hull', default='tnk3_rot')
    p.add_argument('--turret', default='tnk3_tur')
    p.add_argument('--sti', metavar='REF_TURRET.STI',
                   help='also write <turret>.sti in the palette of this STI')
    p.add_argument('--preview')
    a = p.parse_args()
    os.makedirs(a.out_dir, exist_ok=True)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    hull = load_frames(a.render_dir, 'hull', info)
    turret = load_frames(a.render_dir, 'turret', info)
    write_sheet(hull, a.out_dir, a.hull)
    write_sheet(turret, a.out_dir, a.turret)
    offsets = info['turret_offsets']
    with open(os.path.join(a.out_dir, a.turret + '.offsets.json'), 'w') as f:
        json.dump({'offsets': offsets}, f)
    if a.sti:
        write_sti(turret, a.sti, os.path.join(a.out_dir, a.turret + '.sti'))
    if a.preview:
        preview(hull, turret, offsets, a.preview)


if __name__ == '__main__':
    main()
