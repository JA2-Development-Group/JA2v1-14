"""The paint's finish (paint_finish.py) for a vehicle of three materials: metal, canvas and rubber, each with its own
roughness, normal map strength and contrast (docs/ural-4320-pipeline-plan.md, stage B1).

  blender -b IN.blend -P paint_materials.py -- OUT.blend METAL CANVAS RUBBER [AO EDGE CAVITY] [--parts]

METAL, CANVAS, RUBBER: ROUGH,SPREAD,NORMAL,CONTRAST: the middle of the model's own roughness map, how much of its
variation stays, the normal map's strength and the power of the texture's contrast about the material's own middle.
The generated maps give all three nearly the same finish. The place of each comes from the model's point attribute
'mat' (red: canvas, green: rubber, neither: metal), painted by the vehicle's own script; without it all is metal.
AO EDGE CAVITY (0.7 1.4 0.9): occlusion, lighter ridges and darker grooves, from the mesh, into the point
attribute 'ao'; the wheels' (wheel_*) from the wheel alone, since it turns.
--parts: every other mesh of the hull's material as well (a helicopter's rotors, gun and missiles), each shaded alone;
red is then any dull surface, such as the rotor blades (docs/ah-64d-apache-pipeline-plan.md, stage B1).
"""
import sys

import bpy
import numpy as np

A = sys.argv[sys.argv.index('--') + 1:]
PARTS = '--parts' in A
A = [v for v in A if v != '--parts']
OUT = A[0]
SETS = [tuple(float(v) for v in t.split(',')) for t in A[1:4]]
AO, EDGE, CAVITY = [float(v) for v in A[4:7]] or (0.7, 1.4, 0.9)
LUM = np.array((.2126, .7152, .0722))

sc = bpy.context.scene
mat = bpy.data.objects['Hull'].data.materials[0]
obs = [o for o in bpy.data.objects if o.type == 'MESH' and (o.name == 'Hull' or o.name.startswith('wheel_')
                                                            or PARTS and o.data.materials[:1] == [mat])]
tree = mat.node_tree
bsdf = next(n for n in tree.nodes if n.type == 'BSDF_PRINCIPLED')
base = bsdf.inputs['Base Color'].links[0].from_socket
picture = base.node.image


def verts(me, what, n):
    v = np.empty(n * 3)
    me.vertices.foreach_get(what, v)
    return v.reshape(-1, 3)


def shade(o):
    """occlusion x ridges and grooves of the mesh, one value a vertex"""
    me = o.data
    n = len(me.vertices)
    co, no = verts(me, 'co', n), verts(me, 'normal', n)
    e = np.empty(len(me.edges) * 2, np.int64)
    me.edges.foreach_get('vertices', e)
    a, b = e.reshape(-1, 2).T
    deg = np.maximum(1, np.bincount(a, minlength=n) + np.bincount(b, minlength=n))
    avg = lambda v: np.stack([np.bincount(a, v[b, i], n) + np.bincount(b, v[a, i], n) for i in range(v.shape[1])], 1) / deg[:, None]
    s = co
    for _ in range(6):
        s = avg(s)
    c = avg(((co - s) * no).sum(1)[:, None])[:, 0]          # + a ridge, - a groove
    c = np.clip(c / np.percentile(np.abs(c), 92), -1, 1)
    at = me.color_attributes.get('ao') or me.color_attributes.new('ao', 'FLOAT_COLOR', 'POINT')
    me.color_attributes.active_color = at
    others = [q for q in bpy.data.objects if q.type == 'MESH' and q is not o]
    was = [q.hide_render for q in others]
    hidden = o.hide_render
    for q in others:
        q.hide_render = o.name != 'Hull' or not q.name.startswith('wheel_')
        q.select_set(False)
    o.hide_render = False
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.bake(type='AO', target='VERTEX_COLORS')
    for q, h in zip(others, was):
        q.hide_render = h
    o.hide_render = hidden
    v = np.empty(n * 4, np.float32)
    at.data.foreach_get('color', v)
    ao = np.clip(avg(v.reshape(-1, 4)[:, :1])[:, 0], 0, 1)
    print(o.name, n, 'ao p5,50,95', np.percentile(ao, [5, 50, 95]).round(2), flush=True)
    f = (1 - AO * (1 - ao)) * (1 + EDGE * np.clip(c, 0, 1) + CAVITY * np.clip(c, -1, 0))
    at.data.foreach_set('color', np.repeat(f.astype(np.float32), 4))


def brightness(o, px, size):
    """the texture's brightness (linear) and the 'mat' weights, a value a vertex"""
    me = o.data
    n = len(me.vertices)
    uv = np.empty(len(me.loops) * 2)
    me.uv_layers.active.data.foreach_get('uv', uv)
    uv = uv.reshape(-1, 2)
    vi = np.empty(len(me.loops), np.int64)
    me.loops.foreach_get('vertex_index', vi)
    ij = np.clip((uv % 1 * size).astype(int), 0, np.array(size) - 1)
    lum = np.full(n, np.nan)       # a vertex of no face has no paint
    lum[vi] = px[ij[:, 1], ij[:, 0]]
    w = np.zeros((n, 4), np.float32)
    if me.color_attributes.get('mat'):
        me.color_attributes['mat'].data.foreach_get('color', w.reshape(-1))
    return lum, w[:, :2]


sc.render.engine = 'CYCLES'
sc.cycles.samples = 48
sc.cycles.device = 'CPU'
sc.world = sc.world or bpy.data.worlds.new('w')
sc.world.light_settings.distance = .12
for o in obs:
    shade(o)

size = tuple(picture.size)
px = np.empty(size[0] * size[1] * 4, np.float32)
picture.pixels.foreach_get(px)
px = px.reshape(size[1], size[0], 4)[..., :3]
px = np.where(px <= .04045, px / 12.92, ((px + .055) / 1.055) ** 2.4) @ LUM       # the texture is sRGB
got = [brightness(o, px, size) for o in obs]
lum, w = np.concatenate([g[0] for g in got]), np.concatenate([g[1] for g in got])
is_ = [(w.max(1) < .5), w[:, 0] >= .5, w[:, 1] >= .5]
mids = [float(np.nanmedian(lum[k])) if k.any() else .066 for k in is_]
print('vertices, middle brightness: metal %d %.3f, canvas %d %.3f, rubber %d %.3f' % tuple(v for k, m in zip(is_, mids) for v in (k.sum(), m)))

N, L = tree.nodes, tree.links


def f(op, *v, clamp=False):
    q = N.new('ShaderNodeMath')
    q.operation = op
    q.use_clamp = clamp
    for i, x in enumerate(v):
        if isinstance(x, (int, float)):
            q.inputs[i].default_value = x
        else:
            L.new(x, q.inputs[i])
    return q.outputs[0]


def attribute(name):
    q = N.new('ShaderNodeAttribute')
    q.attribute_name = name
    return q.outputs


sep = N.new('ShaderNodeSeparateColor')
L.new(attribute('mat')['Color'], sep.inputs[0])
canvas, rubber = sep.outputs[0], sep.outputs[1]


def by(metal, cv, rb):
    """the materials' values weighed by 'mat'"""
    return f('ADD', f('ADD', metal, f('MULTIPLY', canvas, cv - metal)), f('MULTIPLY', rubber, rb - metal))


grey = N.new('ShaderNodeRGBToBW')
L.new(base, grey.inputs[0])
con = f('POWER', f('DIVIDE', grey.outputs[0], by(*mids)), by(*[s[3] - 1 for s in SETS]))
scale = N.new('ShaderNodeVectorMath')
scale.operation = 'SCALE'
L.new(base, scale.inputs[0])
L.new(f('MULTIPLY', con, attribute('ao')['Fac']), scale.inputs['Scale'])
L.new(scale.outputs[0], bsdf.inputs['Base Color'])

rough = bsdf.inputs['Roughness'].links[0].from_socket        # the model's own map
rm = f('MULTIPLY_ADD', f('SUBTRACT', rough, .5), by(*[s[1] for s in SETS]), by(*[s[0] for s in SETS]), clamp=True)
L.new(rm, bsdf.inputs['Roughness'])
if bsdf.inputs['Metallic'].links:
    L.remove(bsdf.inputs['Metallic'].links[0])               # painted, not bare, metal
bsdf.inputs['Metallic'].default_value = 0
normal = next(n for n in N if n.type == 'NORMAL_MAP')
L.new(by(*[s[2] for s in SETS]), normal.inputs['Strength'])
for o in obs:
    o.data.materials[0] = mat
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=False)
print('SAVED', OUT, flush=True)
