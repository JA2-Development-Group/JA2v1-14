#!/usr/bin/env python3
"""The vehicles' particle pictures (docs/vehicle-particles-plan.md, D1 A):
full colour PNG flipbooks for the game's tile cache, drawn from noise.

Usage: make_puffs.py OUT_DIR [--kinds diesel,turbine,...] [--preview PNG] [--seed N]

Writes OUT_DIR/vp_<kind>.png + .png.json for each kind: frames side by side,
each cropped to its pixels, its offset from the particle's place (the anchor:
the puff's middle, rising with --rise baked into the offsets) and its own
duration; "outline": false. A puff grows from start to end size, its alpha
rises over the first frames and fades to nothing, its colour from KINDS.
The game shades the frames by the ground's light (ANITILE_LIT), so the
colours here are the daylight ones.
"""

import argparse
import json
import math
import os
import random

from PIL import Image, ImageChops, ImageFilter

# size: diameter px at the first / last frame; squash: height / width (dust
# lies low); alpha: the peak opacity (0-255); rise: px up over the whole
# puff; drift: px sideways; colour: (r, g, b) at the start and at the end;
# frames and ms: the count and each frame's duration; lumps: the noise's
# coarseness (higher = more, smaller lumps)
KINDS = {
    'diesel': dict(size=(10, 34), squash=0.8, alpha=190, rise=18, drift=4, colour=((52, 50, 48), (96, 94, 90)),
                   frames=14, ms=70, lumps=4),
    'turbine': dict(size=(10, 30), squash=0.8, alpha=128, rise=14, drift=3, colour=((200, 196, 186), (220, 218, 212)),
                    frames=12, ms=70, lumps=3),
    'dust': dict(size=(12, 44), squash=0.55, alpha=170, rise=6, drift=6, colour=((150, 124, 88), (176, 156, 124)),
                 frames=16, ms=80, lumps=5),
    'shot_dust': dict(size=(24, 92), squash=0.45, alpha=200, rise=8, drift=0, colour=((158, 132, 96), (182, 164, 132)),
                      frames=16, ms=90, lumps=6),
    'muzzle_smoke': dict(size=(14, 52), squash=0.9, alpha=170, rise=30, drift=6, colour=((150, 146, 140), (196, 194, 190)),
                         frames=16, ms=110, lumps=4),
    # a helicopter's missile (docs/ah-64d-apache-pipeline-plan.md, G6): the trail behind it, the cloud at its rail
    'rocket_trail': dict(size=(13, 38), squash=0.85, alpha=205, rise=8, drift=3, colour=((226, 222, 214), (206, 204, 200)),
                         frames=14, ms=90, lumps=4),
    'rocket_launch': dict(size=(22, 74), squash=0.8, alpha=215, rise=4, drift=0, colour=((222, 214, 200), (200, 197, 192)),
                          frames=16, ms=80, lumps=5),
    # one shot down (G8): out of its engines while it falls, over its wreck afterwards
    'wreck_smoke': dict(size=(28, 128), squash=0.92, alpha=250, rise=170, drift=34, colour=((12, 11, 10), (58, 55, 53)),
                        frames=26, ms=110, lumps=7),
    # behind an aeroplane's afterburners (docs/su-24m-fencer-pipeline-plan.md, G2): thin and wide,
    # one runs into the next
    'jet_blast': dict(size=(46, 176), squash=0.5, alpha=74, rise=16, drift=0, colour=((176, 162, 142), (196, 188, 176)),
                      frames=20, ms=85, lumps=4),
}


def noise(w, h, lumps, rnd):
    """Fractal value noise 0-255 (L): random grids upscaled, 3 octaves."""
    out = Image.new('L', (w, h), 0)
    weight = 0
    for octave, share in ((lumps, 0.55), (lumps * 2, 0.3), (lumps * 4, 0.15)):
        g = Image.new('L', (octave + 2, octave + 2))
        g.putdata([rnd.randrange(256) for _ in range((octave + 2) ** 2)])
        layer = g.resize((w, h), Image.BICUBIC)
        out = Image.blend(out, layer, share / (weight + share)) if weight else layer
        weight += share
    return out


def puff_frame(kind, t, rnd_seed):
    """Frame at t (0-1 of the puff's life): RGBA, anchor in its middle."""
    k = KINDS[kind]
    s0, s1 = k['size']
    ease = 1 - (1 - t) ** 2                        # fast first, then slow
    d = s0 + (s1 - s0) * ease
    w = max(4, int(round(d)))
    h = max(3, int(round(d * k['squash'])))
    pad = 2
    W, H = w + 2 * pad, h + 2 * pad
    rnd = random.Random(rnd_seed)                  # the same lumps through the puff
    n = noise(W, H, k['lumps'], rnd)
    # a soft ellipse, its edge eaten by the noise
    shape = Image.new('L', (W, H), 0)
    px = shape.load()
    nx = n.load()
    cx, cy = (W - 1) / 2, (H - 1) / 2
    for y in range(H):
        for x in range(W):
            r = math.hypot((x - cx) / (w / 2), (y - cy) / (h / 2))
            v = max(0.0, 1.0 - r) * 1.6 + (nx[x, y] / 255.0 - 0.5) * 0.9
            px[x, y] = int(max(0.0, min(1.0, v)) * 255)
    shape = shape.filter(ImageFilter.GaussianBlur(0.6))
    # opacity over the life: in over the first 15 %, out to 0 at the end
    life = min(1.0, t / 0.15) * (1.0 - t) ** 1.3
    alpha = shape.point(lambda v: int(v * life * k['alpha'] / 255))
    (r0, g0, b0), (r1, g1, b1) = k['colour']
    c = tuple(int(a + (b - a) * t) for a, b in ((r0, r1), (g0, g1), (b0, b1)))
    # lighter lumps on top, darker below: a little volume
    shade = n.point(lambda v: int(0.85 * 255 + (v - 128) * 0.25))
    img = Image.new('RGB', (W, H), c)
    img = ImageChops.multiply(img, Image.merge('RGB', (shade, shade, shade)).point(lambda v: min(255, int(v * 1.12))))
    img.putalpha(alpha)
    return img


def make(kind, out_dir, seed):
    k = KINDS[kind]
    frames = []
    for i in range(k['frames']):
        t = (i + 0.5) / k['frames']
        im = puff_frame(kind, t, seed)
        box = im.getchannel('A').point(lambda v: 255 if v >= 4 else 0).getbbox()
        if box is None:
            im, box = Image.new('RGBA', (1, 1), (0, 0, 0, 0)), (0, 0, 1, 1)
        ease = 1 - (1 - t) ** 2
        up = k['rise'] * ease
        side = k['drift'] * ease
        ox = int(round(-im.width / 2 + box[0] + side))
        oy = int(round(-im.height / 2 + box[1] - up))
        frames.append((im.crop(box), ox, oy))
    width = sum(f.width for f, _, _ in frames)
    height = max(f.height for f, _, _ in frames)
    sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    rects, x = [], 0
    for f, ox, oy in frames:
        sheet.paste(f, (x, 0))
        rects.append({'x': x, 'y': 0, 'w': f.width, 'h': f.height, 'offsetX': ox, 'offsetY': oy, 'duration': k['ms']})
        x += f.width
    name = f'vp_{kind}'
    sheet.save(os.path.join(out_dir, name + '.png'))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': len(frames)}, 'outline': False, 'frames': rects}, f, indent=1)
    print(f'{name}.png: {len(frames)} frames, {k["frames"] * k["ms"]} ms, widest {max(r["w"] for r in rects)} px')
    return frames


def preview(all_frames, path):
    """Every kind's frames in a row, on a ground colour and on dark, x3."""
    cell = max(max(f.width, f.height) for fr in all_frames.values() for f, _, _ in fr) + 30
    cols = max(len(fr) for fr in all_frames.values())
    img = Image.new('RGBA', (cols * cell, len(all_frames) * cell * 2), (0, 0, 0, 255))
    for row, (kind, fr) in enumerate(all_frames.items()):
        for bg, dy in (((118, 104, 76, 255), 0), ((30, 34, 40, 255), cell)):
            y0 = row * cell * 2 + dy
            img.paste(Image.new('RGBA', (cols * cell, cell), bg), (0, y0))
            for i, (f, ox, oy) in enumerate(fr):
                img.alpha_composite(f, (i * cell + cell // 2 + ox, y0 + cell // 2 + 10 + oy))
    img = img.convert('RGB')
    img.resize((img.width * 3 // 2, img.height * 3 // 2), Image.NEAREST).save(path)
    print('preview', path)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('out_dir')
    p.add_argument('--kinds', default=','.join(KINDS))
    p.add_argument('--seed', type=int, default=7)
    p.add_argument('--preview')
    a = p.parse_args()
    os.makedirs(a.out_dir, exist_ok=True)
    done = {}
    for kind in a.kinds.split(','):
        if kind not in KINDS:
            raise SystemExit(f'unknown kind {kind}: {", ".join(KINDS)}')
        done[kind] = make(kind, a.out_dir, a.seed + sum(map(ord, kind)))
    if a.preview:
        preview(done, a.preview)


if __name__ == '__main__':
    main()
