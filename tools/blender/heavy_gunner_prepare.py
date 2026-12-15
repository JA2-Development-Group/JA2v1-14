"""Prepare the heavy minigunner's three generated models for rigging.

docs/heavy-gunner-model-requirements.md, docs/heavy-gunner-character-analysis.md
(variant C). Reads the three image-to-3D models (one welded mesh each,
largest size normalised to 1.9 units) and writes one work file with:

  HG_Body       the body in its suit: decimated, 2.0 m tall, faces -Y, origin
                on the ground between the feet;
  HG_Backpack   turned 180 degrees (mount face to the body), 0.6 m tall, deeper
                (the generator made it flat), colour matched to the suit's
                plates, origin in the middle of the mount face;
  HG_Gun        the M134 without its barrels: barrels along -Y, 0.8 m long,
                origin on the barrels' axis;
  HG_Barrels    three barrels in triangular clamps, rebuilt from simple shapes
                (sizes are the arguments below), origin on the spin axis;
  empties       pack_mount, belt_out, grip_R, grip_L, muzzle, feed, gun_hip.

The props are placed on the body for a size check only: rigging parents them.

  blender -b --python heavy_gunner_prepare.py -- <folder with the three .blend> <out.blend>
      [--height 2.0] [--pack-height 0.6] [--pack-depth 0.23] [--gun-length 0.8]
      [--barrel-radius R] [--barrel-spread S]   (gun units of the source model)
      [--body-tris 180000] [--pack-tris 50000] [--gun-tris 60000]
"""
import bpy, bmesh, sys, math, colorsys
import numpy as np
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = argv[0], argv[1]
def opt(name, default):
    return float(argv[argv.index(name) + 1]) if name in argv else default
HEIGHT = opt('--height', 2.0)
PACK_H = opt('--pack-height', 0.6)
PACK_D = opt('--pack-depth', 0.23)
GUN_LEN = opt('--gun-length', 0.8)
BODY_TRIS = opt('--body-tris', 180000)
PACK_TRIS = opt('--pack-tris', 50000)
GUN_TRIS = opt('--gun-tris', 60000)

bpy.ops.wm.read_homefile(use_empty=True)
scene = bpy.context.scene


def load(fname, new_name):
    with bpy.data.libraries.load(f'{SRC}/{fname}', link=False) as (src, dst):
        dst.objects = ['Mesh_0']
    o = dst.objects[0]
    scene.collection.objects.link(o)
    o.name = new_name
    o.data.name = new_name
    mat = o.material_slots[0].material
    mat.name = new_name + '_mat'
    for n in mat.node_tree.nodes:
        if n.type == 'TEX_IMAGE':
            n.image.name = new_name + '_' + n.image.name
    return o


def verts(o):
    a = np.zeros(len(o.data.vertices) * 3, np.float64)
    o.data.vertices.foreach_get('co', a)
    return a.reshape(-1, 3)


def set_verts(o, a):
    o.data.vertices.foreach_set('co', a.reshape(-1).astype(np.float64))
    o.data.update()


def decimate(o, tris):
    n = sum(len(p.vertices) - 2 for p in o.data.polygons)
    if n <= tris:
        return
    m = o.modifiers.new('dec', 'DECIMATE')
    m.ratio = tris / n
    dg = bpy.context.evaluated_depsgraph_get()
    new = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
    old = o.data
    o.modifiers.remove(m)
    o.data = new
    new.name = old.name
    bpy.data.meshes.remove(old)
    print(f'{o.name}: {n} -> {sum(len(p.vertices) - 2 for p in new.polygons)} triangles')


def base_image(o):
    mat = o.material_slots[0].material
    for l in mat.node_tree.links:
        if l.to_socket.name == 'Base Color' and l.from_node.type == 'TEX_IMAGE':
            return mat, l
    raise RuntimeError('no base colour texture')


def pixels(img, step=4):
    w, h = img.size
    a = np.empty(w * h * 4, np.float32)
    img.pixels.foreach_get(a)
    return a.reshape(h, w, 4)[::step, ::step, :3].reshape(-1, 3)


def olive_mean(img):
    """Mean colour of the greenish (painted plate) pixels of a base colour map."""
    p = pixels(img)
    g = (p[:, 1] > p[:, 0] * 1.02) & (p[:, 1] > p[:, 2] * 1.1) & (p.max(1) > 0.08)
    return p[g].mean(0), int(g.sum())


def empty(name, loc, size=0.03):
    e = bpy.data.objects.new(name, None)
    e.empty_display_type = 'SPHERE'
    e.empty_display_size = size
    e.location = loc
    scene.collection.objects.link(e)
    return e


def move_origin(o, point):
    """Make 'point' (in the mesh's coordinates) the object's origin."""
    a = verts(o) - np.array(point)
    set_verts(o, a)
    o.location = o.matrix_world @ Vector(point)


# ---------------------------------------------------------------- body
body = load('heavy_gunner.blend', 'HG_Body')
decimate(body, BODY_TRIS)
v = verts(body)
s = HEIGHT / (v[:, 2].max() - v[:, 2].min())
v *= s
feet = v[v[:, 2] < v[:, 2].min() + 0.15 * HEIGHT]
ground = np.array([(feet[:, 0].min() + feet[:, 0].max()) / 2,
                   (feet[:, 1].min() + feet[:, 1].max()) / 2, v[:, 2].min()])
set_verts(body, v - ground)
v = verts(body)
print(f'body {v.max(0) - v.min(0)} m')

# ---------------------------------------------------------------- backpack
pack = load('backpack.blend', 'HG_Backpack')
decimate(pack, PACK_TRIS)
v = verts(pack)
# the generator put the mount face at +Y; turn it to -Y (to the body) and
# with it the belt exit from +X to -X (the soldier's right)
v[:, 0] *= -1
v[:, 1] *= -1
s = PACK_H / (v[:, 2].max() - v[:, 2].min())
v *= s
d = v[:, 1].max() - v[:, 1].min()
v[:, 1] *= PACK_D / d
mid = v[np.abs(v[:, 2] - (v[:, 2].min() + v[:, 2].max()) / 2) < 0.02]
box_x = np.percentile(mid[:, 0], [1, 99])
mount = np.array([box_x.mean(), v[:, 1].min(), (v[:, 2].min() + v[:, 2].max()) / 2])
chute = v[v[:, 0] < box_x[0] - 0.005]
belt_out = np.array([chute[:, 0].min(), np.median(chute[:, 1]), np.median(chute[:, 2])])
set_verts(pack, v - mount)
belt_out -= mount
print(f'backpack {verts(pack).max(0) - verts(pack).min(0)} m, chute {len(chute)} verts')

# colour: shift the backpack's green to the suit's olive plates
bm_mean, bn = olive_mean(base_image(body)[1].from_node.image)
pm_mean, pn = olive_mean(base_image(pack)[1].from_node.image)
bh, bs, bv = colorsys.rgb_to_hsv(*bm_mean)
ph, ps, pv = colorsys.rgb_to_hsv(*pm_mean)
mat, link = base_image(pack)
hs = mat.node_tree.nodes.new('ShaderNodeHueSaturation')
hs.inputs['Hue'].default_value = 0.5 + (bh - ph)
hs.inputs['Saturation'].default_value = bs / ps
hs.inputs['Value'].default_value = bv / pv
tex, to = link.from_node, link.to_socket
mat.node_tree.links.remove(link)
mat.node_tree.links.new(tex.outputs['Color'], hs.inputs['Color'])
mat.node_tree.links.new(hs.outputs['Color'], to)
print(f'colour: suit {bm_mean} ({bn} px) pack {pm_mean} ({pn} px) -> hue {bh - ph:+.3f} '
      f'sat x{bs / ps:.2f} value x{bv / pv:.2f}')

# ---------------------------------------------------------------- gun
gun = load('minigun.blend', 'HG_Gun')
v = verts(gun)  # source: barrels toward -X, the feed at +Y, Z up


def slice_x(x, half=0.002):
    return v[np.abs(v[:, 0] - x) < half]


# the receiver's front plate: the first x (from the muzzle) where the
# cross-section becomes much wider than the barrel cluster
xmin = v[:, 0].min()
xs = np.arange(xmin + 0.02, 0.3, 0.002)
width = np.array([np.ptp(slice_x(x)[:, 1]) if len(slice_x(x)) else 0 for x in xs])
cluster_w = np.median(width[: len(width) // 3])
plate_x = xs[np.argmax(width > cluster_w * 2)]
barrel_zone = v[(v[:, 0] < plate_x - 0.01) & (v[:, 0] > xmin + 0.01)]
# clamps: slices wider than the barrels
xs2 = np.arange(xmin + 0.002, plate_x - 0.005, 0.003)
wide = np.array([np.ptp(slice_x(x, 0.0015)[:, 1]) > cluster_w * 1.06 if len(slice_x(x, 0.0015)) else False
                 for x in xs2])
clamps = []
for i, w in enumerate(wide):
    if w and (i == 0 or not wide[i - 1]):
        start = xs2[i]
    if w and (i == len(wide) - 1 or not wide[i + 1]):
        clamps.append((start, xs2[i]))
plain = np.array([not w for w in wide])
pv_ = np.concatenate([slice_x(x, 0.0015) for x, p in zip(xs2, plain) if p])
y0, y1 = pv_[:, 1].min(), pv_[:, 1].max()
z0, z1 = pv_[:, 2].min(), pv_[:, 2].max()
# three barrels, one up and two down: radius from the top barrel's height
top = pv_[pv_[:, 2] > z1 - (z1 - z0) * 0.45]
r_src = (top[:, 2].max() - top[:, 2].min()) / 2
axis_y = (y0 + y1) / 2
top_c = top[:, 2].max() - r_src
bot_c = z0 + r_src
side_off = (y1 - y0) / 2 - r_src
axis_z = (top_c + 2 * bot_c) / 3
r = opt('--barrel-radius', r_src)
R = opt('--barrel-spread', math.dist((0, top_c - axis_z), (0, 0)) * 0.5
        + math.dist((side_off, bot_c - axis_z), (0, 0)) * 0.5)
print(f'gun: plate x {plate_x:.3f}, muzzle x {xmin:.3f}, axis y {axis_y:.4f} z {axis_z:.4f}, '
      f'barrel r {r:.4f} spread {R:.4f}, clamps {[(round(a, 3), round(b, 3)) for a, b in clamps]}')

# colour of the old barrels for the new material
mat_g, link_g = base_image(gun)
img = link_g.from_node.image
uv = gun.data.uv_layers.active.data
sel = np.zeros(len(gun.data.vertices), bool)
sel[(v[:, 0] < plate_x - 0.01)] = True
cols = []
W, H = img.size
pix = np.empty(W * H * 4, np.float32)
img.pixels.foreach_get(pix)
pix = pix.reshape(H, W, 4)
for i in range(0, len(gun.data.polygons), 7):
    poly = gun.data.polygons[i]
    if sel[poly.vertices[0]]:
        u, w_ = uv[poly.loop_start].uv
        cols.append(pix[int(w_ % 1 * (H - 1)), int(u % 1 * (W - 1)), :3])
barrel_col = np.median(np.array(cols), 0)
# the texture holds sRGB values, a material colour is linear
barrel_col = np.where(barrel_col <= 0.04045, barrel_col / 12.92, ((barrel_col + 0.055) / 1.055) ** 2.4)
print(f'barrel colour {barrel_col} from {len(cols)} faces')

# cut the old barrels off at the plate
bm = bmesh.new()
bm.from_mesh(gun.data)
bmesh.ops.delete(bm, geom=[f for f in bm.faces if all(vv.co.x < plate_x - 0.004 for vv in f.verts)],
                 context='FACES')
bmesh.ops.delete(bm, geom=[vv for vv in bm.verts if not vv.link_faces], context='VERTS')
bm.to_mesh(gun.data)
bm.free()
decimate(gun, GUN_TRIS)

# new barrels and clamps (source units, barrels along -X)
def principled(name, colour, metallic, roughness):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None)
    if b is None:
        b = nt.nodes.new('ShaderNodeBsdfPrincipled')
    out = next((n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'), None)
    if out is None:
        out = nt.nodes.new('ShaderNodeOutputMaterial')
    if not out.inputs['Surface'].is_linked:
        nt.links.new(b.outputs['BSDF'], out.inputs['Surface'])
    b.inputs['Base Color'].default_value = (*colour, 1)
    b.inputs['Metallic'].default_value = metallic
    b.inputs['Roughness'].default_value = roughness
    return m


bmat = principled('HG_Barrels_mat', barrel_col, 0.85, 0.45)
bore = principled('HG_Bore_mat', (0.01, 0.01, 0.01), 0.0, 0.9)

bm = bmesh.new()
x_back = plate_x + 0.01
x_front = xmin
centres = [(R * math.sin(math.radians(a)), R * math.cos(math.radians(a))) for a in (0, 120, 240)]


def cylinder(cy, cz, rad, xa, xb, mat_index, segs=24):
    m = Matrix.Translation(((xa + xb) / 2, cy, cz)) @ Matrix.Rotation(math.radians(90), 4, 'Y')
    res = bmesh.ops.create_cone(bm, cap_ends=True, segments=segs, radius1=rad, radius2=rad,
                                depth=abs(xb - xa), matrix=m)
    for f in {f for vv in res['verts'] for f in vv.link_faces}:
        f.material_index = mat_index


for cy, cz in centres:
    cylinder(cy, cz, r, x_front, x_back, 0)
    cylinder(cy, cz, r * 0.45, x_front - 0.002, x_front + 0.02, 1, 16)   # bore, dark
# clamps: a rounded triangle round the three barrels
pts = []
for cy, cz in centres:
    for k in range(24):
        a = 2 * math.pi * k / 24
        pts.append((cy + (r + 0.014) * math.cos(a), cz + (r + 0.014) * math.sin(a)))
pts.sort()
def cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
lower, upper = [], []
for p in pts:
    while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
        lower.pop()
    lower.append(p)
for p in reversed(pts):
    while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
        upper.pop()
    upper.append(p)
hull = lower[:-1] + upper[:-1]
for xa, xb in clamps:
    vs = [bm.verts.new((xb + 0.003, cy, cz)) for cy, cz in hull]
    f = bm.faces.new(vs)
    ext = bmesh.ops.extrude_face_region(bm, geom=[f])
    bmesh.ops.translate(bm, vec=(-(xb - xa + 0.006), 0, 0),
                        verts=[e for e in ext['geom'] if isinstance(e, bmesh.types.BMVert)])
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
bm.verts.ensure_lookup_table()
for vv in bm.verts:
    vv.co.y += axis_y
    vv.co.z += axis_z
me = bpy.data.meshes.new('HG_Barrels')
bm.to_mesh(me)
bm.free()
barrels = bpy.data.objects.new('HG_Barrels', me)
scene.collection.objects.link(barrels)
me.materials.append(bmat)
me.materials.append(bore)
for p in me.polygons:
    p.use_smooth = True

# marker points on the gun (source units)
v = verts(gun)
grip_r = v[v[:, 0] > v[:, 0].max() - 0.16]
grip_r = grip_r[grip_r[:, 2] > np.percentile(grip_r[:, 2], 40)]
front = v[(np.abs(v[:, 0] - plate_x) < 0.12) & (v[:, 2] > axis_z + R + r + 0.08)]
feed = v[v[:, 1] > v[:, 1].max() - 0.05]
pts_src = {
    'muzzle': (x_front, axis_y, axis_z),
    'grip_R': tuple(grip_r.mean(0)),
    'grip_L': (front[:, 0].mean(), axis_y, np.percentile(front[:, 2], 85)),
    'feed': (feed[:, 0].mean(), v[:, 1].max(), feed[:, 2].mean()),
    'gun_hip': (plate_x + 0.25 * (v[:, 0].max() - plate_x), axis_y, v[:, 2].min()),
}

# turn the gun so the barrels point to -Y (the feed goes to -X: the gun's
# right), scale it to its length, origin on the spin axis
gs = GUN_LEN / (v[:, 0].max() - xmin)
turn = Matrix.Rotation(math.radians(90), 4, 'Z')
origin_src = Vector((plate_x, axis_y, axis_z))
T = Matrix.Scale(gs, 4) @ turn @ Matrix.Translation(-origin_src)
for o in (gun, barrels):
    o.data.transform(T)
pts_gun = {k: T @ Vector(p) for k, p in pts_src.items()}
print('gun points (m, from the spin axis at the plate):',
      {k: tuple(round(c, 3) for c in p) for k, p in pts_gun.items()})

# ---------------------------------------------------------------- size check placement
bv_ = verts(body)
chest = bv_[(bv_[:, 2] > 0.6 * HEIGHT) & (bv_[:, 2] < 0.78 * HEIGHT) & (np.abs(bv_[:, 0]) < 0.15)]
pack.location = (0, chest[:, 1].max() + 0.005, 0.66 * HEIGHT)
gun.location = barrels.location = (-0.30, -0.15, 0.50 * HEIGHT)
barrels.parent = gun
barrels.location = (0, 0, 0)
for k, p in pts_gun.items():
    e = empty(k, p, 0.02)
    e.parent = gun
e = empty('pack_mount', (0, 0, 0))
e.parent = pack
e = empty('belt_out', tuple(belt_out))
e.parent = pack
for o in (body, pack, gun, barrels):
    o.select_set(False)

bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True)
print('saved', OUT)
