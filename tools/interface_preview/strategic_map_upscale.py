"""Strategic map enlargement preview (docs/strategic-map-enlarge-analysis.md).

Takes the original 714x612 b_map (sector pitch 42x36: 41x35 tiles + 1 px
grid line, 1 pitch black border left/top), removes the grid lines, scales
the grid area to 16 x pitch for a factor m (pitch 7m x 6m), redraws the
grid lines and the border, and optionally places the result on a 1920x1080
screenshot with the variants' outlines.

  python strategic_map_upscale.py --src B_MAP_1024_original.PCX --m 8 --out DIR
     [--screen shot.png] [--ai-exe realesrgan-ncnn-vulkan.exe --ai-models a,b]

With --ai-exe the grid area is first upscaled 4x by Real-ESRGAN
(ncnn-vulkan, each model of --ai-models), then Lanczos down to the target.
"""
import argparse
import os
import subprocess
import tempfile
from PIL import Image, ImageDraw

LINE = (45, 14, 4)
SRC_X0, SRC_Y0, SRC_PX, SRC_PY = 40, 34, 42, 36  # first grid line, pitch
FRAME_W, FRAME_H, FRAME_LEFT, FRAME_TOP = 32, 53, 10, 10  # map border around the picture (mbs today)


def remove_lines(im):
    im = im.copy()
    px = im.load()
    W, H = im.size
    xs = [SRC_X0 + i * SRC_PX for i in range(17)]
    ys = [SRC_Y0 + i * SRC_PY for i in range(17)]
    for x in xs:
        if x >= W:
            continue
        for y in range(H):
            a = px[x - 1, y] if x > 0 else px[x + 1, y]
            b = px[x + 1, y] if x + 1 < W else a
            px[x, y] = tuple((p + q) // 2 for p, q in zip(a, b))
    for y in ys:
        if y >= H:
            continue
        for x in range(W):
            a = px[x, y - 1] if y > 0 else px[x, y + 1]
            b = px[x, y + 1] if y + 1 < H else a
            px[x, y] = tuple((p + q) // 2 for p, q in zip(a, b))
    return im


def ai_upscale(grid, exe, model):
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, 'in.png')
        dst = os.path.join(tmp, 'out.png')
        grid.save(src)
        scale = '2' if model.endswith('-x2') else '3' if model.endswith('-x3') else '4'
        subprocess.run([exe, '-i', src, '-o', dst, '-n', model, '-s', scale,
                        '-m', os.path.join(os.path.dirname(exe), 'models')],
                       check=True, capture_output=True)
        return Image.open(dst).convert('RGB')


def build(src, m, method, exe=None, model=None):
    px_, py_ = 7 * m, 6 * m
    im = remove_lines(Image.open(src).convert('RGB'))
    grid = im.crop((SRC_X0, SRC_Y0, SRC_X0 + 16 * SRC_PX, SRC_Y0 + 16 * SRC_PY))
    if exe:
        grid = ai_upscale(grid, exe, model)
    grid = grid.resize((16 * px_, 16 * py_), method)
    out = Image.new('RGB', (17 * px_ + 1, 17 * py_ + 1), (0, 0, 0))
    out.paste(grid, (px_, py_))
    d = ImageDraw.Draw(out)
    for i in range(17):
        d.line([(px_ + i * px_, py_), (px_ + i * px_, py_ + 16 * py_)], fill=LINE)
        d.line([(px_, py_ + i * py_), (px_ + 16 * px_, py_ + i * py_)], fill=LINE)
    return out


def save_game_picture(src, m, dst):
    """The picture the game draws 1:1: Lanczos, reduced to the source map's
    own 256 colours without dithering (the map is shaded through its
    palette, so it must be 8 bit). Grid lines at 7m*k / 6m*k."""
    rgb = build(src, m, Image.LANCZOS)
    pal = Image.new('P', (1, 1))
    pal.putpalette(Image.open(src).getpalette())
    out = rgb.quantize(palette=pal, dither=Image.Dither.NONE)
    out.save(dst, optimize=True)
    print(dst, out.size, out.mode)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--src', required=True)
    ap.add_argument('--m', type=int, default=8)
    ap.add_argument('--out', required=True)
    ap.add_argument('--screen')
    ap.add_argument('--game', help='write only the game picture (8 bit, the source palette) to this file')
    ap.add_argument('--ai-exe')
    ap.add_argument('--ai-models', default='realesrgan-x4plus,realesrgan-x4plus-anime,realesr-animevideov3-x4')
    a = ap.parse_args()
    if a.game:
        save_game_picture(a.src, a.m, a.game)
        return
    os.makedirs(a.out, exist_ok=True)
    if a.ai_exe:
        for model in a.ai_models.split(','):
            img = build(a.src, a.m, Image.LANCZOS, a.ai_exe, model)
            img.save(os.path.join(a.out, f'b_map_m{a.m}_ai_{model}.png'))
            img.crop((0, 0, 400, 300)).resize((800, 600), Image.NEAREST).save(os.path.join(a.out, f'b_map_m{a.m}_ai_{model}_corner_x2.png'))
        return
    methods = {'lanczos': Image.LANCZOS, 'bicubic': Image.BICUBIC, 'nearest': Image.NEAREST}
    for name, meth in methods.items():
        img = build(a.src, a.m, meth)
        img.save(os.path.join(a.out, f'b_map_m{a.m}_{name}.png'))
        img.crop((0, 0, 400, 300)).resize((800, 600), Image.NEAREST).save(os.path.join(a.out, f'b_map_m{a.m}_{name}_corner_x2.png'))
    if a.screen:
        shot = Image.open(a.screen).convert('RGB').resize((1920, 1080))
        img = build(a.src, a.m, Image.LANCZOS)
        x = 1920 - FRAME_W + FRAME_LEFT - img.width
        black = Image.new('RGB', (img.width + FRAME_W, img.height + FRAME_H), (20, 16, 10))
        shot.paste(black, (1920 - black.width, 0))
        shot.paste(img, (x, FRAME_TOP))
        d = ImageDraw.Draw(shot)
        for m, col in ((7, (255, 255, 0)), (8, (0, 255, 0)), (9, (255, 0, 0))):
            w, h = 17 * 7 * m + 1 + FRAME_W, 17 * 6 * m + 1 + FRAME_H
            d.rectangle([1920 - w, 0, 1919, h - 1], outline=col, width=2)
            d.text((1920 - w + 6, h - 16), f'm={m}: {w}x{h}', fill=col)
        shot.save(os.path.join(a.out, f'strategic_map_m{a.m}_on_screen.png'))


if __name__ == '__main__':
    main()
