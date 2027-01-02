#!/usr/bin/env python3
"""One of the game's explosions (STI, 256 colours) made larger, smoother and in full colour
(docs/su-24m-fencer-pipeline-plan.md, stage B5: the Kh-29T's from the Hellfire's ZGRAV_A.sti).

Usage: enlarge_blast.py ZGRAV_A.sti OUT_DIR --name su24_kh_blast [--scale 1.8] [--ms 80] [--between 1]
           [--work DIR (keeps the pictures between the steps)] [--fade 8]

1. every frame on the same canvas, its colours carried on past its edge, so that the edge
   does not take the background's colour;
2. tools/realesrgan four times as large: the grain of the 256 colours goes, the lumps stay;
3. down to --scale by Lanczos, the opacity by itself, its edge soft;
4. --between pictures blended between each two (while it bursts the first one, growing), so that --ms a frame of the original becomes
   ms / (between + 1);
5. the last --fade frames of the original get thinner and thinner.
"""

import argparse
import json
import math
import os
import subprocess
import sys

from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'sti_editor'))
from sti import STIFile  # noqa: E402


def carried_on(im):
    """RGB of an RGBA picture whose colours go on where it is transparent."""
    out = Image.new('RGB', im.size)
    solid = im.copy()
    solid.putalpha(im.getchannel('A').point(lambda v: 255 if v else 0))
    layers = [solid]
    small = solid.convert('RGBa')
    while min(small.size) > 2:
        small = small.resize((max(1, small.width // 2), max(1, small.height // 2)), Image.BOX)
        layers.append(small.convert('RGBA'))
    for layer in reversed(layers):
        big = layer.resize(im.size, Image.BILINEAR if layer is not solid else Image.NEAREST)
        a = big.getchannel('A').point(lambda v: min(255, v * 4))
        out.paste(big.convert('RGB'), (0, 0), a)
    return out


def covered(im):
    return max(1, sum(im.getchannel('A').histogram()[128:]))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('sti')
    p.add_argument('out_dir')
    p.add_argument('--name', required=True)
    p.add_argument('--scale', type=float, default=1.8)
    p.add_argument('--ms', type=int, default=80)
    p.add_argument('--between', type=int, default=1)
    p.add_argument('--fade', type=int, default=8)
    p.add_argument('--work', required=True)
    a = p.parse_args()
    s = STIFile.load(a.sti)
    n = len(s.frames)
    geo = [s.frame_geometry(i) for i in range(n)]           # w, h, offset x, offset y
    room = 12
    x0, y0 = min(g[2] for g in geo) - room, min(g[3] for g in geo) - room
    w, h = max(g[2] + g[0] for g in geo) + room - x0, max(g[3] + g[1] for g in geo) + room - y0
    small, big = os.path.join(a.work, 'small'), os.path.join(a.work, 'big')
    alphas = []
    for d in (small, big):
        os.makedirs(d, exist_ok=True)
    for i in range(n):
        full = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        full.paste(s.frame_rgba(i), (geo[i][2] - x0, geo[i][3] - y0))
        # single specks go, and the holes a pixel wide the grain left
        alpha = full.getchannel('A').filter(ImageFilter.MedianFilter(3))
        full.putalpha(alpha)
        alphas.append(alpha)
        carried_on(full).save(os.path.join(small, f'{i:03d}.png'))
    if len(os.listdir(big)) < n:
        tool = os.path.join(HERE, '..', 'realesrgan', 'realesrgan-ncnn-vulkan.exe')
        subprocess.run([tool, '-i', small, '-o', big, '-n', 'realesrgan-x4plus', '-s', '4', '-t', '128', '-j', '1:1:1'],
                       check=True, stderr=subprocess.DEVNULL)
    size = (round(w * a.scale), round(h * a.scale))
    kx, ky = size[0] / w, size[1] / h
    frames = []
    for i in range(n):
        rgb = Image.open(os.path.join(big, f'{i:03d}.png')).convert('RGB').resize(size, Image.LANCZOS)
        soft = alphas[i].resize(size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(a.scale * .8))
        soft = soft.point(lambda v: max(0, min(255, round((v - 70) * 255 / 130))))
        thin = min(1, (n - i) / (a.fade + 1))
        rgb.putalpha(soft.point(lambda v: round(v * thin)))
        frames.append(rgb)
    out = []
    for i, f in enumerate(frames):
        out.append(f)
        after = frames[i + 1].convert('RGBa') if i + 1 < n else Image.new('RGBa', size)
        grown = math.sqrt(covered(frames[i + 1]) / covered(f)) if i + 1 < n else 1
        for k in range(a.between):
            if grown > 1.06:                                # it bursts: a blend would have a pale rim
                z = grown ** ((k + 1) / (a.between + 1))
                cx, cy = -x0 * kx, -y0 * ky
                out.append(f.convert('RGBa').transform(size, Image.AFFINE, (1 / z, 0, cx - cx / z, 0, 1 / z, cy - cy / z),
                                                       Image.BICUBIC).convert('RGBA'))
                continue
            out.append(Image.blend(f.convert('RGBa'), after, (k + 1) / (a.between + 1)).convert('RGBA'))
    cut = []
    for f in out:
        box = f.getchannel('A').getbbox() or (0, 0, 1, 1)
        cut.append((f.crop(box), round(x0 * kx) + box[0], round(y0 * ky) + box[1]))
    rows, width = [[]], 0
    for i in sorted(range(len(cut)), key=lambda i: -cut[i][0].height):
        if rows[-1] and width + cut[i][0].width > 8000:
            rows.append([])
            width = 0
        rows[-1].append(i)
        width += cut[i][0].width
    sheet = Image.new('RGBA', (max(sum(cut[i][0].width for i in r) for r in rows), sum(cut[r[0]][0].height for r in rows)), (0, 0, 0, 0))
    rects, y = [None] * len(cut), 0
    for r in rows:
        x = 0
        for i in r:
            f, ox, oy = cut[i]
            sheet.paste(f, (x, y))
            rects[i] = {'x': x, 'y': y, 'w': f.width, 'h': f.height, 'offsetX': ox, 'offsetY': oy, 'duration': round(a.ms / (a.between + 1))}
            x += f.width
        y += cut[r[0]][0].height
    os.makedirs(a.out_dir, exist_ok=True)
    sheet.save(os.path.join(a.out_dir, a.name + '.png'))
    with open(os.path.join(a.out_dir, a.name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': len(rects)}, 'outline': False, 'frames': rects}, f, separators=(',', ':'))
    print(f'{a.name}.png: {len(cut)} frames, sheet {sheet.width}x{sheet.height}, largest {size[0]}x{size[1]}', flush=True)


if __name__ == '__main__':
    main()
