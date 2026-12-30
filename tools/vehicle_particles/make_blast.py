#!/usr/bin/env python3
"""The explosion of a large bomb (docs/su-24m-fencer-pipeline-plan.md, stage B5): a full colour
PNG for the game's tile cache, made of some hundreds of puffs of fire, smoke, dust and earth
that move in three dimensions and are drawn from the back to the front.

Usage (numpy is needed, PIL is not: Blender's own python will do):
  python make_blast.py OUT_DIR [--name su24_bomb] [--only 0,20,60 (single full pictures)] [--jobs 3] [--seed 7]

Writes OUT_DIR/<name>.png + .png.json: frames cropped to their pixels, their offsets from the
place that was hit, each with its own duration, or with --only OUT_DIR/<name>_NNN.png.

Lengths are pixels of the game (a tile is 40 wide): x to the right, y away from the eye, z up;
a tile's circle on the ground is twice as wide as high. The light comes from the upper left.
"""

import argparse
import json
import math
import os
import struct
import zlib
from concurrent.futures import ProcessPoolExecutor

import numpy as np

W, H = 1240, 1090               # the canvas, the place hit at (AX, AY)
AX, AY = 620, 730
BANK, SIDE = 20, 192            # different puffs (as many hard ones and soft ones), their pictures' side
# (until which second, how many ms a frame): fast while it bursts, slow while the smoke stays;
# all of them have to fit in the game's largest sheet
TIMES = ((.9, 30), (2.6, 72), (4.6, 104), (9.4, 140))
SHEET_PIXELS = 1 << 26
SUN = np.array((-.55, -.42, .72)) / math.hypot(.55, .42, .72)       # to the light: left, up in the picture, to the eye

# how hot -> colour: soot, dull red, orange, yellow, nearly white
HEAT = np.array([(0, 34, 25, 20), (.16, 62, 32, 18), (.30, 138, 54, 16), (.45, 212, 98, 24), (.60, 244, 152, 52),
                 (.78, 254, 208, 116), (1, 255, 246, 214)], float)


def write_png(path, rgba):
    h, w = rgba.shape[:2]
    raw = np.zeros((h, 1 + w * 4), np.uint8)
    flat = rgba.reshape(h, w * 4)
    raw[:, 0] = 2                                           # each row less the one above it: packs well
    raw[:, 1:] = flat - np.vstack([np.zeros((1, w * 4), np.uint8), flat[:-1]])

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(raw.tobytes(), 6)) + chunk(b'IEND', b''))


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def make_bank(seed):
    """Puffs like cauliflowers, balls sitting on balls sitting on a ball: how dense each pixel
    is, how it is lit, how far it stands out and how long it lasts when the puff is worn away."""
    rnd = np.random.default_rng(seed)
    c = (np.arange(SIDE) + .5) / SIDE * 2 - 1
    x, y = np.meshgrid(c, c)
    out = []
    for i in range(2 * BANK):
        gentle = i >= BANK                                  # dust and thrown earth: no hard lumps
        balls = [(0, 0, 0, .52)]
        for count, size, spread in ((12, .30, .8), (30, .16, .9))[:2] if gentle else ((16, .27, .8), (70, .135, .85), (170, .065, .9)):
            on = list(balls)
            for _ in range(count):
                bx, by, bz, br = on[rnd.integers(len(on))]
                d = rnd.normal(size=3)
                d[2] = abs(d[2])                            # those behind are never seen
                d /= np.linalg.norm(d)
                balls.append((*(np.array((bx, by, bz)) + d * br * spread), size * rnd.uniform(.7, 1.2)))
        height = np.full((SIDE, SIDE), -1.)
        for bx, by, bz, br in balls:
            q = br * br - (x - bx) ** 2 - (y - by) ** 2
            inside = q > 0
            height[inside] = np.maximum(height[inside], bz + np.sqrt(q[inside]))
        solid = (height > -1).astype(float)
        height = np.where(height > -1, height, -.15)
        soft = blur(height, 7 if gentle else 2)
        light = .5 * lit(soft, .9) + .5 * lit(blur(height, 7), .8)
        # what lies deeper than the lumps round it gets less light
        deep = np.clip(.5 + (soft - blur(height, 12)) * 3.2, 0, 1)
        dense = blur(solid, 15 if gentle else 4) ** (2.2 if gentle else 1.6) * smooth(1, .75, np.hypot(x, y))
        last = np.clip(.62 * blur(np.clip(height, 0, 1), 3) + .38 * blur(rnd.random((SIDE, SIDE)), 5, True), 0, 1)
        out.append(np.stack([dense, light, deep, last], -1).astype(np.float32))
    return out


def blur(a, radius, stretch=False):
    """Three box blurs, nearly a Gaussian one; stretched to 0..1 again if asked."""
    for axis in (0, 1, 0, 1, 0, 1):
        n = 2 * radius + 1
        pad = np.pad(a, [(radius + 1, radius) if i == axis else (0, 0) for i in (0, 1)], mode='edge')
        s = np.cumsum(pad, axis)
        a = (np.take(s, range(n, s.shape[axis]), axis) - np.take(s, range(s.shape[axis] - n), axis)) / n
    return (a - a.min()) / (a.max() - a.min()) if stretch else a


def lit(height, steep):
    gy, gx = np.gradient(height, 2 / SIDE)
    n = np.stack([-gx * steep, -gy * steep, np.ones_like(gx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return np.clip(n @ SUN, 0, 1)


def puffs(seed):
    """Every puff's life, as columns of numbers."""
    rnd = np.random.default_rng(seed)
    rows = []

    def add(kind, to, tau, start, life, size, heat=0., cool=1., rise=0., colour=(0, 0, 0), alpha=1., fall=0., origin=(0, 0, 0)):
        rows.append(dict(kind=kind, to=to, tau=tau, start=start, life=life, size=size, heat=heat, cool=cool, rise=rise,
                         colour=colour, alpha=alpha, fall=fall, origin=origin, bank=int(rnd.integers(BANK)) + (BANK if kind in ('dust', 'earth') else 0),
                         turn=rnd.uniform(-.45, .45), wear=rnd.uniform(-.08, .08)))

    def soot(lo, hi):
        v = rnd.uniform(lo, hi)
        return v * 1.04, v, v * .95
    # the fire: a dome that bursts, tears and rises
    for _ in range(150):
        a, up = rnd.uniform(0, 2 * math.pi), rnd.uniform(.02, 1) ** .8
        r = rnd.uniform(.35, 1) ** .6 * 235
        flat = math.sqrt(1 - up * up * .92)
        add('fire', (r * flat * math.cos(a) * 1.15, r * flat * math.sin(a) * 1.1, r * up * 1.15 + 20), rnd.uniform(.13, .22), rnd.uniform(0, .07),
            rnd.uniform(5.0, 9.0), (rnd.uniform(26, 44), rnd.uniform(75, 125), rnd.uniform(130, 190)), heat=rnd.uniform(.95, 1.2),
            cool=rnd.uniform(.75, 1.15), rise=rnd.uniform(130, 290) * (.25 + .75 * up), colour=soot(50, 84), alpha=.97)
    # the column under it, drawn up from the ground
    for _ in range(120):
        a, q = rnd.uniform(0, 2 * math.pi), rnd.random()
        r = rnd.uniform(0, 95) * (1 - .35 * q)
        add('smoke', (r * math.cos(a), r * math.sin(a), 25 + 250 * q), rnd.uniform(.3, .7), rnd.uniform(.12, .9),
            rnd.uniform(6.6, 9.3), (24, rnd.uniform(65, 100), rnd.uniform(120, 175)), heat=rnd.uniform(.7, 1.0) * (1 - .25 * q), cool=rnd.uniform(.8, 1.1),
            rise=40 + 215 * q, colour=soot(62, 104), alpha=.93)
    # earth thrown up in spikes
    for _ in range(30):
        a, up = rnd.uniform(0, 2 * math.pi), rnd.uniform(.45, 1.25)
        reach = rnd.uniform(260, 520)
        c = rnd.uniform(.75, 1.1)
        fall = rnd.uniform(190, 260)
        for i in range(44):
            q = (i + 1) / 44
            d = reach * q * rnd.uniform(.93, 1.05)
            b, u = a + rnd.normal() * .022, up + rnd.normal() * .022
            add('earth', (d * math.cos(b) * math.cos(u), d * math.sin(b) * math.cos(u), d * math.sin(u)), .20, .01,
                rnd.uniform(1.1, 2.0) * (1.15 - .4 * q), (9, (14 + 36 * (1 - q)) * rnd.uniform(.55, 1.45), 46 + 70 * (1 - q)),
                colour=(104 * c, 86 * c, 64 * c), alpha=.62, fall=fall)
    # the dust driven along the ground, 16 tiles far
    for _ in range(480):
        a = rnd.uniform(0, 2 * math.pi)
        r = 480 * rnd.uniform(.01, 1) ** .55
        c = rnd.uniform(.88, 1.08)
        add('dust', (r * math.cos(a), r * math.sin(a), rnd.uniform(4, 34)), rnd.uniform(.30, .50), rnd.uniform(.0, .12),
            rnd.uniform(2.4, 5.4), (20, rnd.uniform(62, 104), rnd.uniform(120, 190)), rise=rnd.uniform(3, 14),
            colour=(186 * c, 165 * c, 132 * c), alpha=rnd.uniform(.38, .62))
    return rows


def state(p, t):
    """-> where the puff is, its size, heat, opacity and wear at the second t, or None"""
    s = t - p['start']
    if s <= 0 or s >= p['life']:
        return None
    q = s / p['life']
    go = 1 - math.exp(-s / p['tau'])
    x, y, z = (o + v * go for o, v in zip(p['origin'], p['to']))
    lift = 1 - math.exp(-s / 2.6)
    z += p['rise'] * lift * 1.5 - .5 * p['fall'] * s * s
    if p['kind'] == 'earth' and z < 0:
        return None
    x += 13 * s * lift * min(1, max(0, z) / 160 + .15)                  # a little wind, more of it higher up
    s0, s1, s2 = p['size']
    size = s0 + (s1 - s0) * go + (s2 - s1) * q ** .7
    heat = p['heat'] * math.exp(-s / p['cool'] * 1.1)
    grow = min(1, s / .05)
    wear = smooth(.30 if p['kind'] != 'dust' else .12, 1, q) * 1.08 + p['wear'] * q
    return x, y, z, size, heat, p['alpha'] * grow * (1 - .45 * q) * (1 - smooth(.86, 1, q)), wear


def sample(sprite, cx, cy, radius, turn):
    """The puff's picture at a place between the pixels: -> (its pixels, left, top)"""
    left, top = math.floor(cx - radius), math.floor(cy - radius)
    n = math.ceil(2 * radius) + 1
    x0, y0, x1, y1 = max(0, left), max(0, top), min(W, left + n), min(H, top + n)
    if x1 <= x0 or y1 <= y0:
        return None
    u = ((np.arange(x0, x1) + .5 - cx) / radius)[None, :]
    v = ((np.arange(y0, y1) + .5 - cy) / radius)[:, None]
    co, si = math.cos(turn), math.sin(turn)
    u, v = (np.clip((q + 1) / 2 * SIDE - .5, 0, SIDE - 1.001) for q in (u * co + v * si, v * co - u * si))
    i, j = u.astype(np.int32), v.astype(np.int32)
    f, g = (u - i)[..., None].astype(np.float32), (v - j)[..., None].astype(np.float32)
    at = j * SIDE + i
    s = sprite.reshape(-1, 4)
    return (s[at] * (1 - f) + s[at + 1] * f) * (1 - g) + (s[at + SIDE] * (1 - f) + s[at + SIDE + 1] * f) * g, x0, y0


def frame(t):
    """The whole explosion at the second t, RGBA 0..1 not multiplied, H x W."""
    rgb, cover = np.zeros((H, W, 3), np.float32), np.zeros((H, W), np.float32)
    alive = []
    for p in PUFFS:
        s = state(p, t)
        if s:
            alive.append((s[1] + s[2] * -.12, p, s))            # far ones first; of two as far the higher one last
    alive.sort(key=lambda v: -v[0])
    fire_light = math.exp(-t / .55)
    for _, p, (x, y, z, size, heat, alpha, wear) in alive:
        got = sample(SPRITES[p['bank']], AX + x, AY - y * .5 - z * .866, size / 2 * 1.25, p['turn'] * (1 - math.exp(-(t - p['start']) / 3)))
        if got is None:
            continue
        q, x0, y0 = got
        dense, light, billow, last = q[..., 0], q[..., 1], q[..., 2], q[..., 3]
        a = dense * alpha
        if wear > 0:
            a = a * smooth(wear - .30, wear + .05, last + .25 * dense)
        shade = (.34 + .62 * light) * (.62 + .56 * billow)
        # the cloud's own light and shadow side
        if p['kind'] == 'dust':
            shade = shade * 1.06
        else:
            side = float(np.dot((x / 300, -z / 420 + .55, -y / 400), SUN))
            shade = shade * (.92 + .42 * max(-1, min(1, side)))
        # soot thins out and gets lighter with time
        pale = smooth(1.5, 7, t) * (.55 if p['kind'] in ('fire', 'smoke') else .1)
        c = (np.array(p['colour'], np.float32) * (1 - pale) + np.array((150, 146, 140), np.float32) * pale) * shade[..., None]
        # the fire lights the smoke and the dust round it
        near = fire_light * math.exp(-math.hypot(x, y, z - 120) / 260)
        c = c * (1 + near * np.array((1.5, .75, .25), np.float32))
        if heat > .03:
            h = np.clip(heat * (.42 + .62 * billow + .34 * last) + .22 * (light - .55), 0, 1)
            glow = np.stack([np.interp(h, HEAT[:, 0], HEAT[:, k]) for k in (1, 2, 3)], -1)
            c = c + (glow - c) * smooth(.06, .30, h)[..., None]
        k = a[..., None].astype(np.float32)
        part = rgb[y0:y0 + q.shape[0], x0:x0 + q.shape[1]]
        part *= 1 - k
        part += np.minimum(c, 255) * k
        under = cover[y0:y0 + q.shape[0], x0:x0 + q.shape[1]]
        under += (1 - under) * k[..., 0]
    # the flash: a ball of light of the first tenth of a second
    if t < .16:
        yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
        r = np.hypot((xx - AX) / 1.25, yy - (AY - 60)) / (90 + 1500 * t)
        k = (np.exp(-(r * 1.6) ** 2) * (1 - smooth(.04, .16, t))).astype(np.float32)
        k = np.maximum(0, k - .02) / .98                    # to nothing before the frame is cut there
        rgb = rgb * (1 - k)[..., None] + np.array((255, 247, 222), np.float32) * k[..., None]
        cover = cover + (1 - cover) * k
    colour = rgb / np.maximum(cover, 1e-4)[..., None]
    out = np.dstack([np.clip(colour, 0, 255), np.clip(cover, 0, 1) * 255])
    out[out[..., 3] < (3 if t < .16 else 9)] = 0
    return (out + .5).astype(np.uint8)


def begin(seed):
    global SPRITES, PUFFS
    SPRITES, PUFFS = make_bank(seed), puffs(seed)


def cropped(t):
    f = frame(t)
    a = f[..., 3] > 0
    ys, xs = np.nonzero(a.any(1))[0], np.nonzero(a.any(0))[0]
    if not len(ys):
        return np.zeros((1, 1, 4), np.uint8), 0, 0
    if xs[0] == 0 or xs[-1] == W - 1 or ys[0] == 0 or ys[-1] == H - 1:
        print(f'  {t:.2f} s: touches the canvas edge', flush=True)
    return f[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1], int(xs[0]) - AX, int(ys[0]) - AY


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('out_dir')
    p.add_argument('--name', default='su24_bomb')
    p.add_argument('--only')
    p.add_argument('--jobs', type=int, default=3)
    p.add_argument('--seed', type=int, default=7)
    a = p.parse_args()
    times, ms, t = [], [], .012
    for until, step in TIMES:
        while t < until:
            times.append(t)
            ms.append(step)
            t += step / 1000
    os.makedirs(a.out_dir, exist_ok=True)
    if a.only:
        some = [int(v) for v in a.only.split(',')]
        with ProcessPoolExecutor(a.jobs, initializer=begin, initargs=(a.seed,)) as pool:
            for i, f in zip(some, pool.map(frame, [times[i] for i in some])):
                write_png(os.path.join(a.out_dir, f'{a.name}_{i:03d}.png'), f)
        print(len(times), 'frames in all', flush=True)
        return
    with ProcessPoolExecutor(a.jobs, initializer=begin, initargs=(a.seed,)) as pool:
        got = list(pool.map(cropped, times))
    rows, width = [[]], 0
    for i in sorted(range(len(got)), key=lambda i: -got[i][0].shape[0]):    # as high ones side by side
        f = got[i][0]
        if rows[-1] and width + f.shape[1] > 16000:
            rows.append([])
            width = 0
        rows[-1].append(i)
        width += f.shape[1]
    sheet = np.zeros((sum(max(got[i][0].shape[0] for i in r) for r in rows),
                      max(sum(got[i][0].shape[1] for i in r) for r in rows), 4), np.uint8)
    rects, y = [None] * len(got), 0
    for r in rows:
        x = 0
        for i in r:
            f, ox, oy = got[i]
            h, w = f.shape[:2]
            sheet[y:y + h, x:x + w] = f
            rects[i] = {'x': x, 'y': y, 'w': w, 'h': h, 'offsetX': ox, 'offsetY': oy, 'duration': ms[i]}
            x += w
        y += max(got[i][0].shape[0] for i in r)
    if sheet.shape[0] * sheet.shape[1] > SHEET_PIXELS:
        raise SystemExit(f'a sheet of {sheet.shape[1]}x{sheet.shape[0]} is too large for the game (by {sheet.shape[0] * sheet.shape[1] / SHEET_PIXELS:.2f})')
    write_png(os.path.join(a.out_dir, a.name + '.png'), sheet)
    with open(os.path.join(a.out_dir, a.name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': len(rects)}, 'outline': False, 'frames': rects}, f, separators=(',', ':'))
    print(f'{a.name}.png: {len(got)} frames, {sum(ms) / 1000:.1f} s, sheet {sheet.shape[1]}x{sheet.shape[0]}, '
          f'{sheet.shape[0] * sheet.shape[1] / 1e6:.0f} Mpx', flush=True)


if __name__ == '__main__':
    main()
