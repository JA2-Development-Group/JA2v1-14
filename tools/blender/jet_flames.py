"""The flames of an aeroplane's jet engines for render_tank_32.py --film ... --film-layers jet
(docs/su-24m-fencer-pipeline-plan.md, stage B4).

Built at every empty called exhaust_* that is a child of the Hull, blowing along its +X (the
vehicle's front is -X), driven by two properties of an object "jet":
  power  0 the small flame of an engine idling, 1 the full afterburner, anything between
  phase  how far the gas has moved; a whole number is the same picture again

A flame is a few shells round one axis. A shell lets through more where it is seen edge on, as
a body of glowing gas does (the way through a round body is as long as its surface faces the
eye), so it needs no volume rendering and has no grain. All noise runs round a circle, hence
the loop without a seam.
"""

import math

import bpy

# Lengths and radii in radii of the nozzle. A shell: where it begins and ends (idling, full),
# its radius along the way, its colours and how dense it is along the way, how strongly it
# flickers, the bright knots of the core (how strong, how far apart).
STYLES = {
    # a long clear plume, orange-pink turning lilac (reference 1)
    'lilac': [
        dict(end=(4.5, 27), radius=[(0, .92), (.15, 1.02), (.6, 1.0), (1, .62)], flicker=.55,
             colour=[(0, (1, .62, .22)), (.12, (1, .42, .20)), (.4, (.98, .50, .46)), (1, (.86, .62, .80))],
             dense=[(0, .55), (.12, .62), (.45, .42), (.8, .18), (1, 0)]),
        dict(end=(2.4, 21), radius=[(0, .70), (.2, .55), (1, .22)], flicker=.3, knots=(.35, 3.0),
             colour=[(0, (1, .90, .55)), (.15, (1, .80, .66)), (.4, (.95, .82, .98)), (1, (.78, .74, 1))],
             dense=[(0, .85), (.2, .7), (.6, .45), (1, 0)]),
    ],
    # ragged orange flame round a clear blue-white core (references 3 and 5)
    'ragged': [
        dict(end=(4.0, 21), radius=[(0, .95), (.2, 1.18), (.6, 1.15), (1, .75)], flicker=1.0,
             colour=[(0, (1, .60, .10)), (.2, (1, .36, .05)), (.6, (.92, .24, .05)), (1, (.62, .15, .06))],
             dense=[(0, .8), (.3, .72), (.7, .42), (1, 0)]),
        dict(end=(2.6, 21.5), radius=[(0, .62), (.2, .48), (1, .30)], flicker=.25, knots=(.25, 3.4),
             colour=[(0, (1, .92, .60)), (.12, (.98, .84, .82)), (.4, (.80, .82, 1)), (1, (.66, .72, 1))],
             dense=[(0, .8), (.2, .7), (.6, .42), (1, 0)]),
    ],
    # a full yellow and orange flame with bright knots (reference 2)
    'golden': [
        dict(end=(4.0, 22), radius=[(0, .95), (.12, 1.08), (.5, .85), (1, .25)], flicker=.6,
             colour=[(0, (1, .70, .18)), (.25, (1, .48, .10)), (.7, (.98, .33, .10)), (1, (.85, .28, .16))],
             dense=[(0, .85), (.35, .75), (.75, .42), (1, 0)]),
        dict(end=(2.4, 17), radius=[(0, .72), (.2, .60), (1, .15)], flicker=.3, knots=(.6, 3.2),
             colour=[(0, (1, .96, .70)), (.3, (1, .88, .45)), (1, (1, .66, .25))],
             dense=[(0, .95), (.4, .8), (.8, .45), (1, 0)]),
    ],
}
IDLE_DENSITY = .5       # of an idling engine's flame, of the full one's
AROUND, ALONG = 32, 40
PERIOD = 9.0            # after how many radii the gas looks the same again


def at(curve, t):
    if callable(curve):
        return curve(t)
    for (t0, v0), (t1, v1) in zip(curve, curve[1:]):
        if t <= t1:
            f = (t - t0) / (t1 - t0)
            f = f * f * (3 - 2 * f)
            return tuple(a + (b - a) * f for a, b in zip(v0, v1)) if isinstance(v0, tuple) else v0 + (v1 - v0) * f
    return curve[-1][1]


def material(name, flicker, seed, facing_power=1.0):
    """Emission with the mesh's colours (attribute 'col', its alpha the density), thinner
    towards the edge, torn by the moving noise."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    mat.use_backface_culling = True
    mat.surface_render_method = 'BLENDED'
    nt = mat.node_tree
    nt.nodes.clear()
    new, link = nt.nodes.new, nt.links.new

    def maths(op, a, b=None):
        n = new('ShaderNodeMath')
        n.operation = op
        for i, v in enumerate((a, b)):
            if v is None:
                continue
            if isinstance(v, (int, float)):
                n.inputs[i].default_value = v
            else:
                link(v, n.inputs[i])
        return n.outputs[0]
    col = new('ShaderNodeAttribute')
    col.attribute_name = 'col'
    place = new('ShaderNodeAttribute')     # x along in radii, y and z round the axis
    place.attribute_name = 'place'
    xyz = new('ShaderNodeSeparateXYZ')
    link(place.outputs['Vector'], xyz.inputs[0])
    phase = new('ShaderNodeValue')
    phase.name = 'phase'
    noises = []
    for i, (fine, across, turns) in enumerate(((.3, 1.0, 1), (.8, 2.4, 2))):
        angle = maths('MULTIPLY', maths('SUBTRACT', maths('DIVIDE', xyz.outputs[0], PERIOD), maths('MULTIPLY', phase.outputs[0], turns)), 2 * math.pi)
        r = PERIOD * fine / (2 * math.pi)
        c = new('ShaderNodeCombineXYZ')
        link(maths('ADD', maths('MULTIPLY', maths('COSINE', angle), r), seed * 7.3 + i * 31), c.inputs[0])
        link(maths('MULTIPLY', maths('SINE', angle), r), c.inputs[1])
        link(maths('MULTIPLY', xyz.outputs[1], across), c.inputs[2])
        n = new('ShaderNodeTexNoise')
        n.noise_dimensions = '4D'
        n.inputs['Scale'].default_value = 1
        n.inputs['Detail'].default_value = 1
        link(c.outputs[0], n.inputs['Vector'])
        link(maths('MULTIPLY', xyz.outputs[2], across), n.inputs['W'])
        noises.append(n.outputs[0])
    noise = maths('ADD', maths('MULTIPLY', noises[0], .6), maths('MULTIPLY', noises[1], .4))
    # 0.5 is the middle: 1 + flicker x (-1 to 1), stronger further from the nozzle
    swing = maths('MULTIPLY', maths('MULTIPLY', maths('SUBTRACT', noise, .5), 5.0), flicker)
    swing = maths('ADD', maths('MULTIPLY', swing, maths('MINIMUM', maths('ADD', maths('DIVIDE', xyz.outputs[0], 7), .25), 1)), 1)
    geo = new('ShaderNodeNewGeometry')
    dot = new('ShaderNodeVectorMath')
    dot.operation = 'DOT_PRODUCT'
    link(geo.outputs['Normal'], dot.inputs[0])
    link(geo.outputs['Incoming'], dot.inputs[1])
    facing = maths('POWER', maths('MAXIMUM', dot.outputs['Value'], 0), facing_power)
    alpha = maths('MINIMUM', maths('MAXIMUM', maths('MULTIPLY', maths('MULTIPLY', col.outputs['Alpha'], facing), swing), 0), .97)
    em, tr, mix, out = new('ShaderNodeEmission'), new('ShaderNodeBsdfTransparent'), new('ShaderNodeMixShader'), new('ShaderNodeOutputMaterial')
    link(col.outputs['Color'], em.inputs['Color'])
    link(alpha, mix.inputs[0])
    link(tr.outputs[0], mix.inputs[1])
    link(em.outputs[0], mix.inputs[2])
    link(mix.outputs[0], out.inputs[0])
    return mat


def shell(name, parent, mat):
    """An empty tube of AROUND x ALONG places; shape() gives it its form."""
    faces = [(i * AROUND + j, i * AROUND + (j + 1) % AROUND, (i + 1) * AROUND + (j + 1) % AROUND, (i + 1) * AROUND + j)
             for i in range(ALONG) for j in range(AROUND)]
    me = bpy.data.meshes.new(name)
    me.from_pydata([(0, 0, 0)] * (AROUND * (ALONG + 1)), [], faces)
    me.attributes.new('col', 'FLOAT_COLOR', 'POINT')
    me.attributes.new('place', 'FLOAT_VECTOR', 'POINT')
    me.polygons.foreach_set('use_smooth', [True] * len(faces))
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.parent = parent
    o.visible_shadow = False
    return o


def shape(o, radius, start, end, radii, colours, dense, density, knots=None):
    co, col, place = [], [], []
    for i in range(ALONG + 1):
        t = i / ALONG
        x, r = start + (end - start) * t, at(radii, t)
        d = at(dense, t) * density
        c = at(colours, t)
        if knots:
            wave = .5 + .5 * math.cos(2 * math.pi * x / knots[1])
            d *= 1 - knots[0] + 2 * knots[0] * wave
            r *= 1 + .25 * knots[0] * (wave - .5)
        for j in range(AROUND):
            a = 2 * math.pi * j / AROUND
            y, z = math.cos(a), math.sin(a)
            co += [x * radius, y * r * radius, z * r * radius]
            col += [*c, min(1, d)]
            place += [x, y, z]
    me = o.data
    me.vertices.foreach_set('co', co)
    me.attributes['col'].data.foreach_set('color', col)
    me.attributes['place'].data.foreach_set('vector', place)
    me.update()


class JetFlames:
    """The flames of all of the hull's engines. radius: the nozzle's, depth: how far inside
    it the fire is seen, both in the file's units."""

    def __init__(self, hull, style, radius, depth):
        self.shells, self.inside, self.radius, self.depth = STYLES[style], [], radius, depth
        self.control = bpy.data.objects.new('jet', None)
        self.control['power'], self.control['phase'] = 0.0, 0.0
        bpy.context.scene.collection.objects.link(self.control)
        self.parts, self.materials = [], []
        exhausts = sorted((o for o in hull.children_recursive if o.name.startswith('exhaust_')), key=lambda o: o.name)
        if not exhausts:
            raise SystemExit('no exhaust_* under the hull')
        for e, at_ in enumerate(exhausts):
            mats = [material(f'jet_{e}_{i}', s['flicker'], e * 5 + i) for i, s in enumerate(self.shells)]
            fire = material(f'jet_{e}_fire', .35, e * 5 + 3, .15)
            glow = material(f'jet_{e}_glow', .1, e * 5 + 4, 3.5)
            self.materials += mats + [fire, glow]
            # drawn from the back to the front by their middle: the fire inside, the core, the flame
            self.parts.append([shell(f'jet_{e}_fire', at_, fire), shell(f'jet_{e}_glow', at_, glow)] +
                              [shell(f'jet_{e}_{i}', at_, m) for i, m in enumerate(mats)])

    def objects(self):
        return [o for p in self.parts for o in p]

    def update(self):
        power, phase = max(0.0, min(1.0, self.control['power'])), self.control['phase']
        density = IDLE_DENSITY + (1 - IDLE_DENSITY) * min(1, power * 2)
        for m in self.materials:
            m.node_tree.nodes['phase'].outputs[0].default_value = phase
        d = self.depth / self.radius
        breath = 1 + .04 * math.sin(2 * math.pi * phase) + .025 * math.sin(4 * math.pi * phase + 1)
        root = self.shells[0]['colour'][0][1]
        for p in self.parts:
            # the fire in the nozzle: a lid deep inside and the lit wall, closed towards the eye behind
            hot = tuple(a + (b - a) * (.35 + .5 * power) for a, b in zip(root, (1, .97, .78)))
            shape(p[0], self.radius, -d, .05, [(0, .98), (.5, .92), (.75, .6), (1, 0)],
                  [(0, root), (.5, root), (.8, hot), (1, hot)], [(0, .9), (1, 1)], .55 + .45 * power)
            size = 1.6 + 1.7 * power
            shape(p[1], self.radius, -size, size, lambda t: size * math.sqrt(max(0, 1 - (2 * t - 1) ** 2)),
                  [(0, root), (1, root)], [(0, 1), (1, 1)], .10 + .22 * power)
            for o, s in zip(p[2:], self.shells):
                end = (s['end'][0] + (s['end'][1] - s['end'][0]) * power) * breath
                shape(o, self.radius, -d * .5, end, s['radius'], s['colour'], s['dense'], density, s.get('knots'))
