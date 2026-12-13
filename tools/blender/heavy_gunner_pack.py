"""Pack the heavy minigunner's renders (heavy_gunner_render.py) into the
game's files at one or more sizes (stage 4 of
docs/heavy-gunner-character-analysis.md).

For every scale (times a big male's height) and action writes, as the weapon
class files are written (tools/weapon_redraw/classfile.py):

  <out>/x<scale>/hg_<action>.png        full colour sheet, a row per direction
  <out>/x<scale>/hg_<action>.mask.png   colour mask (empty: no palette zones)
  <out>/x<scale>/hg_<action>.png.json   frames, offsets, framesPerDirection
  <out>/x<scale>/hg_<action>.muzzle.json  the muzzle pixel of every frame
  <out>/x<scale>/preview_<action>.gif   the 8 directions beside a big male

All the soldier's pixels are full colour (it never changes its colours); the
shadow is the game's shadow. The render is scaled down (area average), never
up; the muzzle flash of the fire frames is drawn into them unless --no-flash.

  python heavy_gunner_pack.py <render dir> <out dir> [--scales 1.3,1.5,1.7,2.0]
      [--no-flash] [--shift X,Y]
"""
import sys, os, json, math, argparse, glob
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'weapon_redraw'))
sys.path.insert(0, os.path.join(HERE, '..', 'sti_editor'))
from PIL import Image
import ja2sprite as js
from classfile import write_class_file

ap = argparse.ArgumentParser()
ap.add_argument('render')
ap.add_argument('out')
ap.add_argument('--scales', default='1.3,1.5,1.7,2.0')
ap.add_argument('--no-flash', action='store_true')
ap.add_argument('--shift', default='0,0', help='moves every frame (game pixels)')
ap.add_argument('--big-male', default='E:/JA2_Release1/Data/UNSLF/ANIMS/M_MERC/M_R_STD.STI')
a = ap.parse_args()
SX, SY = [int(v) for v in a.shift.split(',')]
ROW_DIR = [7, 0, 1, 2, 3, 4, 5, 6]          # file row -> render direction
SHADOW = 254
NAMES = {'HG_Idle': 'idle', 'HG_Walk': 'walk', 'HG_Fire': 'fire'}

meta = json.load(open(os.path.join(a.render, 'meta.json'), encoding='utf-8'))
SIZE = meta['size']
bm_path = a.big_male if os.path.exists(a.big_male) else \
    next((p for p in glob.glob(os.path.join(os.path.dirname(a.big_male), '*'))
          if os.path.basename(p).upper() == os.path.basename(a.big_male).upper()))
pal, big_male = js.read_sti(open(bm_path, 'rb').read())


# the size unit: a big male's head top above his anchor (the mean of
# M_R_STD.STI's directions); the soldier is 2.0 m tall, seen from 30 degrees
# above, so "1.0 times" puts its head top as high as a big male's
HEIGHT_M = 2.0
tops = []
for row in range(8):
    f = big_male[row * (len(big_male) // 8)]
    tops.append(min(y for y in range(f.h) for x in range(f.w) if f.px[y][x] not in (0, SHADOW)) + f.oy)
BIG_MALE_TOP = -sum(tops) / len(tops)
PX_PER_M_1 = BIG_MALE_TOP / (HEIGHT_M * math.sin(math.radians(60)))
print(f'big male head top {BIG_MALE_TOP:.1f} px above the anchor: {PX_PER_M_1:.2f} px/m at 1.0')


class CF:
    def muzzle_from_anchor(self):
        return self.muzzle


def pack_frame(tag, ratio, anchor, muzzle):
    c = Image.open(os.path.join(a.render, f'c_{tag}.png')).convert('RGBA')
    fp = os.path.join(a.render, f'f_{tag}.png')
    if not a.no_flash and os.path.exists(fp):
        c = Image.alpha_composite(c, Image.open(fp).convert('RGBA'))
    s = Image.open(os.path.join(a.render, f's_{tag}.png')).getchannel('A')
    n = max(1, round(SIZE * ratio))
    small = c.convert('RGBa').resize((n, n), Image.BOX).convert('RGBA')
    sh = s.resize((n, n), Image.BOX)
    ax, ay = round(anchor[0] * ratio), round(anchor[1] * ratio)
    px = [[0] * n for _ in range(n)]
    colours = {}
    sp, shp = small.load(), sh.load()
    for y in range(n):
        for x in range(n):
            p = sp[x, y]
            if p[3] >= 128:
                colours[(x, y)] = p[:3]
            elif shp[x, y] >= 128:
                px[y][x] = SHADOW
    used = [(x, y) for y in range(n) for x in range(n) if px[y][x] or (x, y) in colours]
    x0 = min(p[0] for p in used); x1 = max(p[0] for p in used)
    y0 = min(p[1] for p in used); y1 = max(p[1] for p in used)
    cf = CF()
    cf.w, cf.h = x1 - x0 + 1, y1 - y0 + 1
    cf.ox, cf.oy = x0 - ax + SX, y0 - ay + SY
    cf.px = [r[x0:x1 + 1] for r in px[y0:y1 + 1]]
    cf.colours = {(x - x0, y - y0): v for (x, y), v in colours.items()}
    cf.muzzle = [math.floor(muzzle[0] * ratio) - ax + SX, math.floor(muzzle[1] * ratio) - ay + SY]
    return cf


def frame_image(cf):
    im = Image.new('RGBA', (cf.w, cf.h), (0, 0, 0, 0))
    for y in range(cf.h):
        for x in range(cf.w):
            c = cf.colours.get((x, y))
            if c:
                im.putpixel((x, y), c + (255,))
            elif cf.px[y][x] == SHADOW:
                im.putpixel((x, y), (0, 0, 0, 110))
    return im


def sti_image(f):
    im = Image.new('RGBA', (f.w, f.h), (0, 0, 0, 0))
    for y in range(f.h):
        for x in range(f.w):
            v = f.px[y][x]
            if v == SHADOW:
                im.putpixel((x, y), (0, 0, 0, 110))
            elif v:
                im.putpixel((x, y), tuple(pal[v]) + (255,))
    return im


def write_muzzle(path, frames, per):
    with open(path, 'w', encoding='utf-8') as fh:
        fh.write('{\n')
        fh.write(f'  "framesPerDirection": {per},\n')
        fh.write('  "muzzle": [\n')
        rows = []
        for d in range(0, len(frames), per):
            rows.append('    ' + ', '.join(json.dumps(f.muzzle) for f in frames[d:d + per]))
        fh.write(',\n'.join(rows))
        fh.write('\n  ]\n}\n')


for scale in [float(x) for x in a.scales.split(',')]:
    ratio = scale * PX_PER_M_1 / meta['pxPerMetre']
    if ratio > 1.0001:
        sys.exit(f'scale {scale} needs a bigger render (--max-scale)')
    folder = os.path.join(a.out, f'x{scale:g}'.replace('.', '_'))
    os.makedirs(folder, exist_ok=True)
    for act, info in meta['actions'].items():
        n = info['frames']
        frames = []
        for row in range(8):
            d = ROW_DIR[row]
            for f in range(1, n + 1):
                frames.append(pack_frame(f'{act}_{d}_{f:02d}', ratio, meta['anchor'],
                                         info['muzzle'][str(d)][f - 1]))
        path = os.path.join(folder, f'hg_{NAMES[act]}.png')
        write_class_file(path, frames, pal, n)
        write_muzzle(path[:-4] + '.muzzle.json', frames, n)
        # preview: each direction beside a big male (standing, same row)
        cw, chh = 120, 130
        gif = []
        for k in range(n):
            g = Image.new('RGBA', (8 * cw, chh), (118, 124, 84, 255))
            for row in range(8):
                cf = frames[row * n + k]
                bm = big_male[row * (len(big_male) // 8)]
                base_x, base_y = row * cw + 70, chh - 22
                g.alpha_composite(sti_image(bm), (base_x - 38 + bm.ox, base_y + bm.oy))
                g.alpha_composite(frame_image(cf), (base_x + cf.ox, base_y + cf.oy))
            gif.append(g.convert('RGB').resize((g.width * 2, g.height * 2), Image.NEAREST))
        gif[0].save(os.path.join(folder, f'preview_{NAMES[act]}.gif'), save_all=True,
                    append_images=gif[1:], duration={'idle': 150, 'walk': 90, 'fire': 60}[NAMES[act]], loop=0)
        hs = [f.h for f in frames]
        print(f'x{scale}: {path} {len(frames)} frames, height {min(hs)}-{max(hs)} px', flush=True)
