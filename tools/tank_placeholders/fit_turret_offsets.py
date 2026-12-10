"""Consistent turret offsets over a classic 32 direction hull.

The classic hull frames (HUMMER2.STI) are hand-made: their anchors do not sit
at the same point of the vehicle, so offsets measured frame by frame make the
turret jump along the roof when the vehicle turns. This tool places the turret
by a model instead:

    turret(k) = middle(k) + a * forward(k) + b * right(k) + (cx, cy)

middle(k) is the middle of the hull frame's bounding box without the shadow
(the projection of the vehicle's middle: a box looks the same from both
sides), forward/right the screen projections of the vehicle's axes in hull
direction k (2:1 isometric). a, b, cx, cy (one point of the roof, the same
for all frames) are fitted by least squares to the given offsets (the old
ones, or any rough guess); the frame numbering (start, sense) is fitted too.

Usage:
  python fit_turret_offsets.py HULL.STI OLD.offsets.json OUT.offsets.json [--shift DX,DY]

--shift moves the fitted roof point on the screen, the same in every frame
(the Hummer: --shift 0,15, the turret 15 px lower, on the roof's middle).
"""
import argparse
import json
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from sti import STIFile  # noqa: E402

FRAMES = 32
SHADOW = 254


def middles(hull):
    out = []
    for fr in hull.frames[:FRAMES]:
        xs, ys = [], []
        for i, p in enumerate(fr.pixels):
            if p not in (0, SHADOW):
                xs.append(i % fr.width)
                ys.append(i // fr.width)
        out.append((fr.offset_x + (min(xs) + max(xs) + 1) / 2, fr.offset_y + (min(ys) + max(ys) + 1) / 2))
    return out


def axes(k, base, sense):
    phi = sense * (k - base) * 2 * math.pi / FRAMES
    s, c = math.sin(phi), math.cos(phi)
    forward = (2 * (s + c), s - c)       # world (sin, -cos): x - y, x + y
    right = (2 * (c - s), -(c + s))
    return forward, right


def solve(rows, rhs):
    n = len(rows[0])
    m = [[sum(r[i] * r[j] for r in rows) for j in range(n)] for i in range(n)]
    v = [sum(r[i] * b for r, b in zip(rows, rhs)) for i in range(n)]
    for i in range(n):
        p = max(range(i, n), key=lambda r: abs(m[r][i]))
        m[i], m[p] = m[p], m[i]
        v[i], v[p] = v[p], v[i]
        for r in range(n):
            if r != i:
                f = m[r][i] / m[i][i]
                m[r] = [a - f * b for a, b in zip(m[r], m[i])]
                v[r] -= f * v[i]
    return [v[i] / m[i][i] for i in range(n)]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('hull')
    p.add_argument('old')
    p.add_argument('out')
    p.add_argument('--shift', default='0,0', help='DX,DY screen pixels added to every offset')
    a = p.parse_args()
    shift_x, shift_y = (int(v) for v in a.shift.split(','))
    mids = middles(STIFile.load(a.hull))
    old = json.load(open(a.old))['offsets']
    best = None
    for sense in (1, -1):
        for base in range(FRAMES):
            rows, rhs = [], []
            for k in range(FRAMES):
                f, r = axes(k, base, sense)
                rows += [[f[0], r[0], 1, 0], [f[1], r[1], 0, 1]]
                rhs += [old[k][0] - mids[k][0], old[k][1] - mids[k][1]]
            s = solve(rows, rhs)
            err = sum((sum(x * y for x, y in zip(row, s)) - b) ** 2 for row, b in zip(rows, rhs))
            if best is None or err < best[0]:
                best = (err, sense, base, s)
    err, sense, base, s = best
    new = []
    for k in range(FRAMES):
        f, r = axes(k, base, sense)
        new.append([round(mids[k][0] + s[0] * f[0] + s[1] * r[0] + s[2]) + shift_x,
                    round(mids[k][1] + s[0] * f[1] + s[1] * r[1] + s[3]) + shift_y])
    with open(a.out, 'w', newline='\n') as fh:
        json.dump({'offsets': new}, fh)
    print(f'frame {base} north, sense {sense}; forward {s[0]:.2f}, right {s[1]:.2f}, '
          f'roof ({s[2]:.1f}, {s[3]:.1f}); old offsets off by {math.sqrt(err / FRAMES / 2):.1f} px rms')
    print(f'{a.out}: max change {max(max(abs(n[0] - o[0]), abs(n[1] - o[1])) for n, o in zip(new, old))} px')


if __name__ == '__main__':
    main()
