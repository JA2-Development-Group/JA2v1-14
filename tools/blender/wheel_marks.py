"""The standard wheel marks of every wheeled vehicle (docs/wheel-marks-standard.md, A + B + C + D):
one side of the wheel dusty, on the side wall, the rim and in the tread's grooves.

  blender -b WHEELS.blend -P wheel_marks.py -- OUT.blend --rim 0.1195 --radius 0.1925 [--round]

WHEELS.blend: the vehicle for render_tank_32.py --gear, its wheels cut out as the objects wheel_*, each
with its origin on its axle (along Y), turned about Y by the property 'phase' (0..1) of the empty
'running_gear'. Sizes in the model's units: --rim the rim's edge, --radius the tyre's.
- every wheel gets its own copy of the hull's material with the marks over its base colour, at its
  own starting angle (any older marks are gone);
- one cycle of the phase becomes a WHOLE turn: render with --gear 16 and give vehicles.json
  "trackLink" the tyre's circumference in metres;
- --size T,0.0117,0.0217,2: a wheel of another size (wheel_T: its rim and tyre), here with two whole turns in one
  cycle: a helicopter's small tail wheel rolls faster than the main ones, yet must end the cycle as it began;
- --dust: another dust colour (linear), for a vehicle whose palette darkens it (the M1025's halves it);
- --round: the tyres made round about their axles (a tyre off its axle shakes while it turns).
"""
import argparse
import math
import sys

import bpy
import numpy as np

DUST, SOOT = (0.46, 0.36, 0.22), (0.030, 0.026, 0.020)       # linear
START = {'FL': 0.6, 'FR': 2.1, 'RL': 3.9, 'RR': 5.3, 'ML': 1.4, 'MR': 4.6, 'T': 3.0, 'NL': 2.7, 'NR': 5.9}   # the wheels' starting angles
D = math.pi / 180
W, H = 2048, 256                                             # the marks' maps: the angle x the radius or the width
R_MAX, U_MAX = 1.1, 1.3


def ss(x, lo, hi):
    t = np.clip((x - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def band(x, lo, hi, e):
    return ss(x, lo - e, lo + e) * (1 - ss(x, hi - e, hi + e))


def off(a, at):
    """the angle from 'at' degrees, 0 .. 180 degrees"""
    return np.abs((a - at * D + math.pi) % (2 * math.pi) - math.pi) / D


def arc(a, at, half, e):
    return 1 - ss(off(a, at), half - e, half + e)


def side(a, r, rim):
    """dust and soot on the side wall and the rim; r in tyre radii"""
    s = lambda t: rim + (1 - rim) * t                        # 0 the rim's edge, 1 the tread
    rag = (np.sin(5 * a + 1) + np.sin(9 * a) + np.sin(13 * a + 2) + np.sin(3 * a)) / 4 * 0.035
    e = off(a, 0) / 75
    m, w = (s(.08) + s(.55)) / 2, (s(.55) - s(.08)) / 2 * (1 - .35 * np.clip(e, 0, 1))
    lit = band(r, m - w + rag, m + w + rag, .02) * (1 - ss(e, .55, 1)) * .65             # A the arc
    lit += .28 * (1 - ss(off(a, 0), 40, 85)) * band(r, .2, rim * .95, .02)               # B the rim
    lit += .45 * arc(a, 165, 20, 8) * band(r, s(.08), s(.365), .02)                      # C opposite
    return np.clip(lit, 0, 1), arc(a, 180, 65, 20) * band(r, rim * .75, s(.3), .02) * .5


def tread(a, u):
    """D: the mud over the tread's whole width (u -1 .. 1), 0..1"""
    g = (np.sin(7 * a + 3 * u + 1) + np.sin(17 * a - 5 * u) + np.sin(29 * a + 9 * u + 2) + np.sin(11 * u + 5 * a)) / 4
    return np.maximum(1 - ss(off(a, 0) + 16 * g, 38, 74), .7 * (1 - ss(off(a, 165) + 10 * g, 12, 30))) * ss(1.25 - np.abs(u), 0, .1)


def image(name, *channels):
    im = bpy.data.images.new(name, W, H, float_buffer=True, is_data=True)
    px = np.ones((H, W, 4), np.float32)
    px[..., :3] = 0
    for i, c in enumerate(channels):
        px[..., i] = c
    im.pixels.foreach_set(px.ravel())
    im.pack()
    return im


def make_round(w, rim, radius):
    """the tyre's smooth outline (3 harmonics) stretched to a circle, the rim untouched"""
    p = np.empty(len(w.data.vertices) * 3)
    w.data.vertices.foreach_get('co', p)
    p = p.reshape(-1, 3)
    r, a = np.hypot(p[:, 0], p[:, 2]), np.arctan2(p[:, 2], p[:, 0])
    base = lambda q: np.stack([np.ones_like(q)] + [f(n * q) for n in (1, 2, 3) for f in (np.cos, np.sin)], 1)

    def fit():
        t = r > radius * .9
        b = ((a[t] + math.pi) / (2 * math.pi) * 72).astype(int) % 72
        top = np.array([np.percentile(r[t][b == k], 99) for k in range(72)])
        return np.linalg.lstsq(base((np.arange(72) + .5) * 2 * math.pi / 72 - math.pi), top, rcond=None)[0]
    co = fit()
    k = np.where(r > rim, (rim + (r - rim) * (radius - rim) / (base(a) @ co - rim)) / np.maximum(r, 1e-9), 1)
    p[:, 0] *= k
    p[:, 2] *= k
    r = r * k
    w.data.vertices.foreach_set('co', p.ravel())
    w.data.update()
    print(w.name, 'outline before x1000', (co * 1000).round(2).tolist(), 'after', (fit() * 1000).round(2).tolist())


def main():
    p = argparse.ArgumentParser()
    p.add_argument('out')
    p.add_argument('--rim', type=float, required=True)
    p.add_argument('--radius', type=float, required=True)
    p.add_argument('--round', action='store_true')
    p.add_argument('--size', action='append', default=[], metavar='NAME,RIM,RADIUS,TURNS')
    p.add_argument('--dust', type=lambda t: tuple(float(v) for v in t.split(',')), default=DUST, metavar='R,G,B')
    a = p.parse_args(sys.argv[sys.argv.index('--') + 1:])
    ang = (np.arange(W) + .5) / W * 2 * math.pi - math.pi
    v = (np.arange(H) + .5) / H
    A, V = np.meshgrid(ang, v)
    on_tread = image('marks_tread', tread(A, (V * 2 - 1) * U_MAX))
    hull = bpy.data.objects['Hull']
    wheels = [o for o in bpy.data.objects if o.name.startswith('wheel_')]
    assert wheels, 'no wheel_* objects'
    own = {n: (float(rim), float(r), int(k)) for n, rim, r, k in (t.split(',') for t in a.size)}
    on_side = {}
    for w in wheels:
        rim, radius, turns = own.get(w.name[6:], (a.rim, a.radius, 1))
        if rim / radius not in on_side:
            on_side[rim / radius] = image('marks_side', *side(A, V * R_MAX, rim / radius))
        for d in w.animation_data.drivers:
            assert d.data_path == 'rotation_euler' and d.array_index == 1
            d.driver.expression = f'-phase * {turns * 2 * math.pi:.9f}'  # forward (to -X)
        if a.round:
            make_round(w, rim, radius)
        paint(w, hull.data.materials[0].copy(), radius, a.dust, on_side[rim / radius], on_tread)
    bpy.ops.wm.save_as_mainfile(filepath=a.out, copy=True, compress=False)
    print('SAVED', a.out, len(wheels), 'wheels', flush=True)


def paint(w, m, radius, dust, on_side, on_tread):
    p = np.empty(len(w.data.vertices) * 3)
    w.data.vertices.foreach_get('co', p)
    p = p.reshape(-1, 3)
    y = p[np.hypot(p[:, 0], p[:, 2]) > .95 * radius][:, 1]
    lo, hi = np.percentile(y, [1, 99])
    outer = 1 if (w.matrix_world.translation.y + (lo + hi) / 2) > 0 else -1
    m.name = 'marks_' + w.name
    N, L = m.node_tree.nodes, m.node_tree.links
    bsdf = N['Principled BSDF']
    base = bsdf.inputs['Base Color'].links[0].from_socket

    def f(op, *v):
        q = N.new('ShaderNodeMath')
        q.operation = op
        for i, x in enumerate(v):
            if isinstance(x, (int, float)):
                q.inputs[i].default_value = x
            else:
                L.new(x, q.inputs[i])
        return q.outputs[0]

    def ramp(x, lo, hi, to0=0., to1=1.):
        q = N.new('ShaderNodeMapRange')
        q.interpolation_type = 'SMOOTHSTEP'
        L.new(x, q.inputs['Value'])
        for k, v in (('From Min', lo), ('From Max', hi), ('To Min', to0), ('To Max', to1)):
            q.inputs[k].default_value = v
        return q.outputs['Result']

    def look(im, u, v):
        c = N.new('ShaderNodeCombineXYZ')
        L.new(u, c.inputs[0])
        L.new(v, c.inputs[1])
        t = N.new('ShaderNodeTexImage')
        t.image = im
        t.extension = 'REPEAT'
        L.new(c.outputs[0], t.inputs['Vector'])
        s = N.new('ShaderNodeSeparateColor')
        L.new(t.outputs['Color'], s.inputs[0])
        return s.outputs

    def mix(fac, col, rgb):
        q = N.new('ShaderNodeMix')
        q.data_type = 'RGBA'
        L.new(fac, q.inputs[0])
        L.new(col, q.inputs[6])
        q.inputs[7].default_value = (*rgb, 1)
        return q.outputs[2]
    sep = N.new('ShaderNodeSeparateXYZ')
    L.new(N.new('ShaderNodeTexCoord').outputs['Object'], sep.inputs[0])
    x, yy, z = sep.outputs
    r = f('DIVIDE', f('SQRT', f('ADD', f('MULTIPLY', x, x), f('MULTIPLY', z, z))), radius)
    turn = f('FRACT', f('ADD', f('DIVIDE', f('ARCTAN2', z, x), 2 * math.pi), .5 + START[w.name[6:8]] / (2 * math.pi)))
    u = f('MULTIPLY', f('SUBTRACT', yy, float(lo + hi) / 2), outer * 2 / float(hi - lo))
    s = look(on_side, turn, f('MINIMUM', f('DIVIDE', r, R_MAX), .995))
    t = look(on_tread, turn, f('MINIMUM', f('MAXIMUM', f('ADD', f('DIVIDE', u, 2 * U_MAX), .5), .005), .995))
    mud = f('MULTIPLY', f('MULTIPLY', t[0], ramp(r, .925, .945)), ramp(r, .965, .99, .45, .18))   # the grooves, the worn tops
    col = mix(s[1], base, SOOT)
    col = mix(f('MAXIMUM', s[0], mud), col, dust)
    L.new(col, bsdf.inputs['Base Color'])
    w.data.materials.clear()
    w.data.materials.append(m)
    print(w.name, 'tread', round(float(lo), 4), round(float(hi), 4), 'outer', outer, flush=True)


main()
