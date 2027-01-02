#!/usr/bin/env python3
"""Pack the frames rendered by render_tank_32.py into the game's files
(docs/blender-render-settings.md, docs/png-images.md).

Usage: pack_frames.py RENDER_DIR OUT_DIR [--hull tnk3_rot] [--turret tnk3_tur]
                      [--palette TNK2_ROT.STI] [--sti REF_TURRET.STI] [--preview PNG]

From RENDER_DIR (hull_00.png ... turret_31.png and render.json) writes to
OUT_DIR:
- <hull>.png + <hull>.png.json: the 32 hull frames;
- <turret>.png + <turret>.png.json: the 32 turret frames;
- <turret>.offsets.json: the turret's place per hull frame (render.json);
- with --black-mask the turret's part masked in mask_KK.png
  (render_turret_32.py --mask-part, e.g. the Hummer's machine gun) in blacks
  and dark greys (with --palette in palette slots the original leaves free);
- with --hull '' only the turret (render_turret_32.py: no hull, no offsets;
  the turret's place on the hull stays the existing <turret>.offsets.json);
- with --turret '' only the hull: a vehicle of one layer
  (render_vehicle_32.py, e.g. the chopper);
- with --soft-edge the PNGs in full colour, their edges softened (soft_edge below,
  docs/downscale-standard.md), the colours still the palette's;
- with --sti REF_TURRET.STI also <turret>.sti: the turret's frames on one
  canvas in the palette of the reference STI, for the game's fallback (the PNG
  wins) and for tools/tank_placeholders/turret_flashes.py (flashes, muzzle).

With --palette the PNGs are palettised in the palette of that STI (e.g. the
classic tank's TNK2_ROT.STI): every rendered shade is replaced by the colour
the original uses at the same place of its brightness distribution (the
rendered frames' luminance histogram matched to the original's used colours,
index 0 and the shadow 254 left out). The tank then has the original's
colours and the game shades it (night, light) through the palette, which a
full colour PNG can't.

Each frame is scaled down to the game's size (1 / supersample), its alpha cut
at 128 (no half transparent edges: the game would take dark ones for shadow)
and cropped to its pixels; its offset is the crop's top left from the anchor,
the world's origin (the vehicle's middle on the ground) in the render's middle.
"""

import argparse
import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'tank_placeholders'))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))

FRAMES = 32


def load_frames(render_dir, part, info, masks=None):
    """The frames scaled down, alpha cut, cropped. With masks (a list) also
    the frames' mask_KK.png (render_turret_32.py --mask-part), cropped alike."""
    # --scale 2: twice the game's size (the render scaled down less); any
    # factor, e.g. 4/3 (a 4x render divided by 3)
    ss = info['supersample'] / SCALE
    ax, ay = info['anchor']
    out = []
    for k in range(FRAMES):
        im = Image.open(os.path.join(render_dir, f'{part}_{k:02d}.png')).convert('RGBA')
        im = im.resize((round(im.width / ss), round(im.height / ss)), Image.LANCZOS)
        alpha = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
        im.putalpha(alpha)
        box = alpha.getbbox()
        if box is None:
            raise SystemExit(f'{part}_{k:02d}.png is empty')
        out.append((im.crop(box), box[0] - round(ax / ss), box[1] - round(ay / ss)))
        if masks is not None:
            m = Image.open(os.path.join(render_dir, f'mask_{k:02d}.png')).convert('RGBA')
            m = m.resize((round(m.width / ss), round(m.height / ss)), Image.LANCZOS).getchannel('A')
            masks.append(m.point(lambda v: 255 if v >= 128 else 0).crop(box))
    return out


SOFT_LO, SOFT_HI = 24, 232        # --soft-edge: below gone, from it on solid


def soft_edge(path, ss, anchor):
    """A frame scaled down with its edge half transparent instead of cut at 128: the alpha
    SOFT_LO .. SOFT_HI stretched to 0 .. 255 (docs/downscale-standard.md, the gentle variant)."""
    im = Image.open(path).convert('RGBA')
    im = im.resize((round(im.width / ss), round(im.height / ss)), Image.LANCZOS)   # premultiplied by Pillow
    alpha = im.getchannel('A').point(lambda v: min(255, max(0, round((v - SOFT_LO) * 255 / (SOFT_HI - SOFT_LO)))))
    im.putalpha(alpha)
    box = alpha.getbbox()
    if box is None:
        return Image.new('RGBA', (1, 1), (0, 0, 0, 0)), 0, 0
    return im.crop(box), box[0] - round(anchor[0] / ss), box[1] - round(anchor[1] / ss)


def soft_colours(frame, index, pal):
    """The soft frame's pixels in the palette's colours, index(r, g, b) naming the slot, so that it
    differs from the palette picture in its edge only. A half transparent black would be a shadow
    to the game: it gets the darkest grey the 16 bit screen can tell from black."""
    im, ox, oy = frame
    out = []
    for r, g, b, al in im.getdata():
        c = pal[index(r, g, b)] if al else (0, 0, 0)
        out.append((*(c if al in (0, 255) or max(c) >= 8 else (8, 8, 8)), al))
    im = im.copy()
    im.putdata(out)
    return im, ox, oy


SCALE = 1                         # --scale: the frames' size against the game's
GREY_TOLERANCE = 10              # max - min of a palette colour taken as grey
BLACK_LEVELS = 12                 # the greys for --black-mask, from black ...
BLACK_DARKEST, BLACK_LIGHTEST = 14, 72   # (--black-range LO,HI: e.g. 50,160 for greys)


def black_levels(frames, masks):
    """Per frame the black level (0 .. BLACK_LEVELS-1, -1 not masked) of each
    pixel: the masked pixels' rendered luminance spread over the levels
    (its 2 % .. 98 % range)."""
    lums = sorted(int(luminance(r, g, b)) for (im, _, _), m in zip(frames, masks)
                  for (r, g, b, a), v in zip(im.getdata(), m.getdata()) if a and v)
    if not lums:
        raise SystemExit('the mask covers no pixel')
    lo, hi = lums[len(lums) * 2 // 100], lums[len(lums) * 98 // 100]
    out = []
    for (im, _, _), m in zip(frames, masks):
        lv = []
        for (r, g, b, a), v in zip(im.getdata(), m.getdata()):
            if a and v:
                t = (luminance(r, g, b) - lo) / max(hi - lo, 1)
                lv.append(min(BLACK_LEVELS - 1, max(0, int(t * BLACK_LEVELS))))
            else:
                lv.append(-1)
        out.append(lv)
    return out


def black_grey(level):
    return round(BLACK_DARKEST + (BLACK_LIGHTEST - BLACK_DARKEST) * level / (BLACK_LEVELS - 1))


def blacken_rgba(frames, levels):
    out = []
    for (im, ox, oy), lv in zip(frames, levels):
        im = im.copy()
        im.putdata([(black_grey(l),) * 3 + (255,) if l >= 0 else px for px, l in zip(im.getdata(), lv)])
        out.append((im, ox, oy))
    return out


def blacken_palette(frames, levels, pal, ref):
    """Put the masked pixels on the palette's own greys nearest to the black
    levels. The game draws a turret layer with the hull's shade tables (the
    hull's palette), so the turret may only use colours that palette has."""
    cands = [(luminance(*pal[i]), i) for i in range(1, 254)
             if max(pal[i]) - min(pal[i]) <= GREY_TOLERANCE and max(pal[i]) > 0]
    if not cands:
        raise SystemExit('no greys in the palette')
    slots = [min(cands, key=lambda c: abs(c[0] - black_grey(lv)))[1] for lv in range(BLACK_LEVELS)]
    out = []
    for (im, ox, oy), lv in zip(frames, levels):
        im = im.copy()
        im.putdata([slots[l] if l >= 0 else v for v, l in zip(im.getdata(), lv)])
        out.append((im, ox, oy))
    lo, hi = min(c[0] for c in cands), max(c[0] for c in cands)
    print(f'blacks: {BLACK_LEVELS} greys {BLACK_DARKEST}-{BLACK_LIGHTEST} on the palette\'s greys '
          f'(it has {lo:.0f}-{hi:.0f}): slots {slots}')
    return list(pal), out


def luminance(r, g, b):
    return 0.299 * r + 0.587 * g + 0.114 * b


def palettise(parts, ref):
    """Map the frames of all parts into the palette of the STI ref: rendered
    luminance -> the original's used colour at the same quantile. Returns the
    palette and, per part, the frames as palette indices ('P', 0 transparent)."""
    from collections import Counter
    from sti import STIFile
    sti = STIFile.load(ref)
    pal = [tuple(c[:3]) for c in sti.palette]
    used = Counter()
    for fr in sti.frames:
        for i in fr.pixels:
            if i not in (0, 254):
                used[i] += 1
    ramp = sorted((luminance(*pal[i]), i, n) for i, n in used.items())
    total = sum(n for _, _, n in ramp)
    cum, c = [], 0
    for _, i, n in ramp:
        c += n
        cum.append((c / total, i))

    def at(q):
        for qq, i in cum:
            if qq >= q:
                return i
        return cum[-1][1]

    rendered = Counter()
    for frames in parts:
        for im, _, _ in frames:
            for r, g, b, a in im.getdata():
                if a:
                    rendered[int(luminance(r, g, b))] += 1
    rtotal = sum(rendered.values())
    lut, c = [], 0
    for lum in range(256):
        n = rendered.get(lum, 0)
        lut.append(at((c + n / 2) / rtotal))
        c += n
    out = []
    for frames in parts:
        done = []
        for im, ox, oy in frames:
            idx = Image.new('P', im.size, 0)
            idx.putdata([lut[int(luminance(r, g, b))] if a else 0 for r, g, b, a in im.getdata()])
            done.append((idx, ox, oy))
        out.append(done)
    print(f'palette of {os.path.basename(ref)}: {len(used)} colours used by the original')
    return pal, out


GRADE = {
    # the game's look: colours partly to grey, a warm (sun, dust) cast, a
    # little darker and harder in the shadows than the render
    # (the chopper, 2026-12-10: four grades tried on a game screenshot, this one
    # chosen: dark leather, warm chrome, readable on the dirt)
    'ja2': {'saturation': 0.6, 'tint': (1.08, 1.0, 0.80), 'gamma': 1.5},
}


def graded(r, g, b, grade):
    lum = luminance(r, g, b)
    s = grade['saturation']
    out = []
    for v, t in zip((r, g, b), grade['tint']):
        v = (lum + (v - lum) * s) * t
        v = 255 * (max(0.0, v) / 255) ** grade['gamma']
        out.append(min(255, int(round(v))))
    return tuple(out)


def colour_stats(pixels):
    """Mean and standard deviation of each channel."""
    n = len(pixels)
    mean = [sum(p[i] for p in pixels) / n for i in range(3)]
    std = [max(1.0, (sum((p[i] - mean[i]) ** 2 for p in pixels) / n) ** 0.5) for i in range(3)]
    return mean, std


# The vehicles' common colour standard (docs/vehicle-colour-standard.md), chosen by
# --match-colours standard-a / -b / -c / -d / -e in every packing script instead of a picture:
# black: the raw render's darkest 2 % times this becomes 0; white: its brightest 2 % come
# to this luminance; then the saturation, the warm tint and the gamma, the same for all
STANDARDS = {
    'standard-a': {'black': 0.35, 'white': 145, 'gamma': 1.3, 'saturation': 1.15, 'tint': (1.035, 1.0, 0.935)},
    'standard-b': {'black': 0.5, 'white': 152, 'gamma': 1.4, 'saturation': 1.35, 'tint': (1.045, 1.0, 0.915)},
    # b with lighter middle tones, for big plain surfaces (the Tigr-M, the M923A2)
    'standard-c': {'black': 0.5, 'white': 178, 'gamma': 1.25, 'saturation': 1.6, 'tint': (1.045, 1.0, 0.915)},
    # b with a yellower tint and more contrast, for a paint whose render is a pinkish sand (the Paladin)
    'standard-d': {'black': 0.5, 'white': 165, 'gamma': 1.45, 'saturation': 1.35, 'tint': (1.015, 1.0, 0.865)},
    # c in American drab, an ash grey olive without a green cast in the game's 16-bit colours (the AH-64D)
    'standard-e': {'black': 0.5, 'white': 178, 'gamma': 1.25, 'saturation': 1.3, 'tint': (1, 1, 1),
                   'lift': (2, 0, 2), 'gloss': (115, 2 / 3),
                   'by_light': ((30, 1.075, 0.87), (75, 1.065, 0.881), (130, 1.044, 0.953))},
}


def standard_grade(parts, name, highlights=None, saturation=None):
    """STANDARDS' grade for a vehicle: the levels from all its frames (parts), the rest fixed;
    highlights as in matching_grade; saturation in place of the standard's own (a wreck's, pack_wreck.py).
    A standard with 'by_light' has a tint of its own for shadows, middle tones and lights: (luminance,
    red, blue) rows, green 1, straight lines between them, the luminance kept; 'lift' is added at the end.
    It is the paint's: what is blue in the render itself (the glass) keeps its own hue.
    'gloss' (K, share) keeps that share of every luminance above K; highlights is used in its place."""
    s = STANDARDS[name]
    rows = s.get('by_light')
    gloss = s.get('gloss') if highlights is None else None

    def tinted(v, glass):
        lum = luminance(*v)
        low = [q for q in rows if q[0] <= lum] or rows[:1]
        high = [q for q in rows if q[0] > lum] or rows[-1:]
        (la, ra, ba), (lb, rb, bb) = low[-1], high[0]
        f = (lum - la) / (lb - la) if lb > la else 0
        red, blue = (1 + (t - 1) * (1 - glass) for t in (ra + (rb - ra) * f, ba + (bb - ba) * f))
        w = [v[0] * red, v[1], v[2] * blue]
        k = lum / max(luminance(*w), 0.001)
        return [c * k + min(up, c) * (1 - glass) for c, up in zip(w, s['lift'])]
    sat = s['saturation'] if saturation is None else saturation
    lums = sorted(luminance(r, g, b) for frames in parts for im, _, _ in frames
                  for r, g, b, a in im.getdata() if a)
    lo, hi = lums[len(lums) * 2 // 100], lums[len(lums) * 98 // 100]
    black = s['black'] * lo
    k = (s['white'] / 255) ** (1 / s['gamma']) / (hi - black)

    def grade(r, g, b):
        v = [(c - black) * k for c in (r, g, b)]
        lum = luminance(*v)
        v = [255 * max(0.0, (lum + (c - lum) * sat) * t) ** s['gamma'] for c, t in zip(v, s['tint'])]
        lum = luminance(*v)
        if highlights is not None and lum > highlights:
            f = (highlights + (lum - highlights) / 3) / lum
            v = [c * f for c in v]
        if rows:
            v = tinted(v, min(1.0, max(0.0, (b - 1.03 * r - 1) / 4)))
        v = [min(255, int(round(c))) for c in v]
        lum = luminance(*v)
        if gloss and lum > gloss[0]:
            f = (gloss[0] + (lum - gloss[0]) * gloss[1]) / lum
            v = [min(255, int(round(c * f))) for c in v]
        return tuple(v)
    print(f'{name}: the render\'s luminance {lo:.0f}-{hi:.0f}, black {black:.0f}, white to {s["white"]}')
    return grade


def matching_grade(parts, ref_path, saturation, contrast=1.0, highlights=None):
    """A grade that gives the frames the colours of a reference picture
    (--match-colours): each channel's mean and spread moved to the
    reference's (its opaque, not near-white pixels), then the saturation
    raised or lowered (the render's own colours, e.g. jeans and leather,
    come back above 1).

    contrast (--match-contrast) scales the reference's spread: a sunlit photo
    has a wide one, and taking it whole turns the light edges nearly white,
    a shiny look; below 1 keeps the photo's colours with a flatter, matt
    light. highlights (--highlights K) softly compresses every luminance
    above K (a third of what is above it is kept), as the JA2 grade's darker
    light (the M1A2, T-55: their brightest pixels about 150-190)."""
    standard, _, own = ref_path.partition('@')
    if standard in STANDARDS:
        return standard_grade(parts, standard, highlights, float(own) if own else None)
    ref = Image.open(ref_path).convert('RGBA')
    mf, sf = colour_stats([(r, g, b) for r, g, b, a in ref.getdata()
                           if a > 128 and not (r > 245 and g > 245 and b > 245)])
    mr, sr = colour_stats([(r, g, b) for frames in parts for im, _, _ in frames
                           for r, g, b, a in im.getdata() if a])

    sf = [s * contrast for s in sf]

    def grade(r, g, b):
        v = [(c - m0) / s0 * s1 + m1 for c, m0, s0, m1, s1 in zip((r, g, b), mr, sr, mf, sf)]
        lum = luminance(*v)
        v = [lum + (c - lum) * saturation for c in v]
        if highlights is not None and lum > highlights:
            k = (highlights + (lum - highlights) / 3) / lum
            v = [c * k for c in v]
        return tuple(min(255, max(0, int(round(c)))) for c in v)
    print(f'colours matched to {os.path.basename(ref_path)}, saturation {saturation}, '
          f'contrast {contrast}, highlights {highlights}')
    return grade


def own_palette(parts, grade_name, colours=253, grade_fn=None):
    """A palette of the frames' own colours, graded to the game's look
    (GRADE) or by grade_fn (matching_grade): median cut over every opaque
    pixel of all parts to `colours` entries in slots 1.., 0 transparent,
    254 (the game's shadow) and 255 left free. Returns the palette and the
    frames as palette indices."""
    if grade_fn is None:
        g = GRADE[grade_name]

        def grade_fn(r, g_, b):
            return graded(r, g_, b, g)
    pixels = [grade_fn(r, g, b) for frames in parts for im, _, _ in frames
              for r, g, b, a in im.getdata() if a]
    strip = Image.new('RGB', (len(pixels), 1))
    strip.putdata(pixels)
    q = strip.quantize(colours, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qpal = q.getpalette()[:colours * 3]
    pal = [(0, 0, 0)] + [tuple(qpal[i:i + 3]) for i in range(0, len(qpal), 3)]
    pal += [(0, 0, 0)] * (256 - len(pal))
    cache = {}

    def index(c):
        if c not in cache:
            cache[c] = 1 + min(range(colours), key=lambda i: (pal[1 + i][0] - c[0]) ** 2 +
                               (pal[1 + i][1] - c[1]) ** 2 + (pal[1 + i][2] - c[2]) ** 2)
        return cache[c]
    out = []
    for frames in parts:
        done = []
        for im, ox, oy in frames:
            idx = Image.new('P', im.size, 0)
            idx.putdata([index(grade_fn(r, g, b)) if a else 0 for r, g, b, a in im.getdata()])
            done.append((idx, ox, oy))
        out.append(done)
    print(f'own palette: {colours} colours, grade {grade_name or "matched"}')
    return pal, out


def brightened(pal, factor):
    """The palette's colours (slots 1-253) times factor (--brightness), e.g.
    0.75 a quarter darker; 0 (transparent), 254 and 255 stay."""
    if factor == 1:
        return pal
    return [c if i in (0, 254, 255) else tuple(min(255, int(round(v * factor))) for v in c)
            for i, c in enumerate(pal)]


def as_rgba(frames, pal):
    """Palette index frames back to RGBA (for the STI and the preview)."""
    flat = [v for c in pal for v in c]
    out = []
    for im, ox, oy in frames:
        rgba = im.copy()
        rgba.putpalette(flat)
        rgba = rgba.convert('RGBA')
        mask = Image.new('L', im.size, 0)
        mask.putdata([255 if v else 0 for v in im.getdata()])
        rgba.putalpha(mask)
        out.append((rgba, ox, oy))
    return out


def write_sheet(frames, out_dir, name, pal=None):
    width = sum(im.width for im, _, _ in frames)
    height = max(im.height for im, _, _ in frames)
    if pal:
        sheet = Image.new('P', (width, height), 0)
        sheet.putpalette([v for c in pal for v in c])
    else:
        sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    rects = []
    x = 0
    for im, ox, oy in frames:
        sheet.paste(im, (x, 0))
        rects.append({'x': x, 'y': 0, 'w': im.width, 'h': im.height, 'offsetX': ox, 'offsetY': oy})
        x += im.width
    if pal:
        sheet.save(os.path.join(out_dir, name + '.png'), transparency=0)
    else:
        sheet.save(os.path.join(out_dir, name + '.png'))
    with open(os.path.join(out_dir, name + '.png.json'), 'w') as f:
        json.dump({'animation': {'framesPerDirection': 1}, 'frames': rects}, f, indent=1)
    widest = max(r['w'] for r in rects)
    print(f'{name}.png: {FRAMES} frames, widest {widest} px, sheet {width}x{height}')
    if widest > 600:
        print(f'  WARNING: wider than 600 px (the game\'s z-strips allow 32 x 20 px)')
    return rects


def write_sti(frames, ref, path, pal=None):
    """The frames on one canvas (their union) in the palette of the STI ref
    (or in pal, the frames' own colours)."""
    from make_tank_placeholders import nearest
    from sti import STIFile
    sti = STIFile.load(ref)
    if pal:
        sti.palette = [list(c) for c in pal] if isinstance(sti.palette[0], list) else [tuple(c) for c in pal]
    if len(sti.frames) != FRAMES:
        raise SystemExit(f'{ref}: {len(sti.frames)} frames, expected {FRAMES}')
    left = min(ox for _, ox, _ in frames)
    top = min(oy for _, _, oy in frames)
    w = max(ox + im.width for im, ox, _ in frames) - left
    h = max(oy + im.height for im, _, oy in frames) - top
    cache = {}
    for fr, (im, ox, oy) in zip(sti.frames, frames):
        pixels, mask = bytearray(w * h), bytearray(w * h)
        if im.mode == 'P':  # already the palette's indices (--palette)
            c = Image.new('P', (w, h), 0)
            c.paste(im, (ox - left, oy - top))
            for i, v in enumerate(c.getdata()):
                if v:
                    pixels[i], mask[i] = v, 255
            fr.offset_x, fr.offset_y = left, top
            fr.replace_pixels(bytes(pixels), bytes(mask), w, h)
            continue
        c = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        c.paste(im, (ox - left, oy - top))
        for i, (r, g, b, al) in enumerate(c.getdata()):
            if al:
                key = (r, g, b)
                if key not in cache:
                    cache[key] = nearest(sti.palette, key)
                pixels[i], mask[i] = cache[key], 255
        fr.offset_x, fr.offset_y = left, top
        fr.replace_pixels(bytes(pixels), bytes(mask), w, h)
    sti.save(path)
    print(f'{path}: {FRAMES} frames {w}x{h} in the palette of {os.path.basename(ref)}')


def write_soft(a, info, pal, fn):
    """--soft-edge: the sheets of the own palette written again with soft edges, full colour."""
    fn = fn or (lambda r, g, b: graded(r, g, b, GRADE[a.own_palette]))
    cache = {}

    def index(r, g, b):
        if (r, g, b) not in cache:
            c = [v * a.brightness for v in fn(r, g, b)]
            cache[r, g, b] = min(range(1, 254), key=lambda i: sum((x - y) ** 2 for x, y in zip(pal[i], c)))
        return cache[r, g, b]
    for part, name in (('hull', a.hull), ('turret', a.turret)):
        if name:
            write_sheet([soft_colours(soft_edge(os.path.join(a.render_dir, f'{part}_{k:02d}.png'),
                                                info['supersample'] / SCALE, info['anchor']), index, pal)
                         for k in range(FRAMES)], a.out_dir, name)


def preview(hull, turret, offsets, path):
    cell = 300
    out = Image.new('RGBA', (8 * cell, 4 * cell), (90, 100, 70, 255))
    for k in range(FRAMES):
        cx, cy = (k % 8) * cell + cell // 2, (k // 8) * cell + cell // 2 + 40
        im, ox, oy = hull[k]
        out.alpha_composite(im, (cx + ox, cy + oy))
        if turret:
            im, ox, oy = turret[k]
            out.alpha_composite(im, (cx + ox + offsets[k][0], cy + oy + offsets[k][1]))
    out.save(path)


GAME_MUZZLE_REACH = 47  # TANK_MUZZLE_REACH (Animation_Data.h)


def main():
    global BLACK_DARKEST, BLACK_LIGHTEST, SCALE
    p = argparse.ArgumentParser()
    p.add_argument('render_dir')
    p.add_argument('out_dir')
    p.add_argument('--hull', default='tnk3_rot')
    p.add_argument('--turret', default='tnk3_tur')
    p.add_argument('--palette', metavar='ORIGINAL.STI',
                   help='palettised PNGs in the palette of this STI, colours matched to its used ones')
    p.add_argument('--own-palette', choices=sorted(GRADE),
                   help="palettised PNGs in a palette of the frames' own colours, graded to the game's look")
    p.add_argument('--match-colours', metavar='PICTURE',
                   help="with --own-palette: the colours of this picture instead of the grade "
                        "(each channel's mean and spread), e.g. the vehicle's concept art; standard-a, "
                        "standard-b, -c, -d, -e: the vehicles' common colours (STANDARDS); "
                        "standard-c@1.3: with this saturation in place of the standard's (the Ural-4320)")
    p.add_argument('--brightness', type=float, default=1.0,
                   help='with --own-palette: the palette this many times as bright, e.g. 0.75 a quarter darker')
    p.add_argument('--saturation', type=float, default=1.6,
                   help='with --match-colours: the saturation after the match (default 1.6)')
    p.add_argument('--match-contrast', type=float, default=1.0,
                   help="with --match-colours: the reference's spread times this (below 1: flatter, matt light)")
    p.add_argument('--highlights', type=int, metavar='K',
                   help='with --match-colours: luminance above K softly compressed (a third kept), e.g. 150')
    p.add_argument('--sti', metavar='REF_TURRET.STI',
                   help='also write <turret>.sti in the palette of this STI')
    p.add_argument('--black-mask', action='store_true',
                   help='the turret\'s masked part (mask_KK.png) in blacks and dark greys')
    p.add_argument('--black-range', metavar='LO,HI',
                   help=f'the greys of --black-mask, default {BLACK_DARKEST},{BLACK_LIGHTEST} (blacks); e.g. 50,160 greys')
    p.add_argument('--scale', default='1',
                   help="the frames this many times the game's size, e.g. 2 or 4/3 (a 4x render divided by 3)")
    p.add_argument('--soft-edge', action='store_true',
                   help='with --own-palette and a turret: full colour PNGs with softened edges')
    p.add_argument('--preview')
    a = p.parse_args()
    if a.soft_edge and not (a.own_palette and a.turret and not a.palette):
        raise SystemExit('--soft-edge needs --own-palette and a turret')
    num, _, den = a.scale.partition('/')
    SCALE = float(num) / float(den or 1)
    if a.black_range:
        BLACK_DARKEST, BLACK_LIGHTEST = (int(v) for v in a.black_range.split(','))
    os.makedirs(a.out_dir, exist_ok=True)
    with open(os.path.join(a.render_dir, 'render.json')) as f:
        info = json.load(f)
    # --hull '' : a turret alone (render_turret_32.py), its offsets stay
    hull = load_frames(a.render_dir, 'hull', info) if a.hull else None
    if not a.turret:
        # --turret '' : a vehicle of one layer (render_vehicle_32.py)
        if not hull or a.black_mask or a.sti:
            raise SystemExit("--turret '' needs --hull, without --black-mask and --sti")
        if a.palette or a.own_palette:
            if a.palette:
                pal, done = palettise([hull], a.palette)
            else:
                fn = matching_grade([hull], a.match_colours, a.saturation, a.match_contrast, a.highlights) if a.match_colours else None
                pal, done = own_palette([hull], None if fn else a.own_palette, grade_fn=fn)
                pal = brightened(pal, a.brightness)
            write_sheet(done[0], a.out_dir, a.hull, pal)
            hull = as_rgba(done[0], pal)
        else:
            write_sheet(hull, a.out_dir, a.hull)
        if a.preview:
            preview(hull, None, None, a.preview)
        return
    masks = [] if a.black_mask else None
    turret = load_frames(a.render_dir, 'turret', info, masks)
    levels = black_levels(turret, masks) if a.black_mask else None
    parts = [x for x in (hull, turret) if x is not None]
    pal = None
    sti_turret = turret
    if a.own_palette and not a.palette:
        # hull and turret in one palette of their own colours (the hull's
        # surface and the turret's file are drawn with their own palettes,
        # one palette keeps them alike)
        if levels:
            raise SystemExit('--own-palette with --black-mask is not supported')
        fn = matching_grade(parts, a.match_colours, a.saturation, a.match_contrast, a.highlights) if a.match_colours else None
        pal, done = own_palette(parts, None if fn else a.own_palette, grade_fn=fn)
        pal = brightened(pal, a.brightness)
        if hull:
            write_sheet(done[0], a.out_dir, a.hull, pal)
            hull = as_rgba(done[0], pal)
        write_sheet(done[-1], a.out_dir, a.turret, pal)
        sti_turret = done[-1]
        turret = as_rgba(done[-1], pal)
        if a.soft_edge:
            write_soft(a, info, pal, fn)
    elif a.palette:
        pal, done = palettise(parts, a.palette)
        turret_p = done[-1]
        if levels:
            pal, turret_p = blacken_palette(turret_p, levels, pal, a.palette)
        if hull:
            write_sheet(done[0], a.out_dir, a.hull, pal)
            hull = as_rgba(done[0], pal)
        write_sheet(turret_p, a.out_dir, a.turret, pal)
        sti_turret = turret_p
        turret = as_rgba(turret_p, pal)
    else:
        if levels:
            turret = blacken_rgba(turret, levels)
            sti_turret = turret
        if hull:
            write_sheet(hull, a.out_dir, a.hull)
        write_sheet(turret, a.out_dir, a.turret)
    offsets = info.get('turret_offsets')
    if offsets and SCALE != 1:
        # render.json has them at the game's size: with the frames' size
        offsets = [[round(x * SCALE), round(y * SCALE)] for x, y in offsets]
    if info.get('mg_muzzle') and SCALE != 1:
        # the roof machine gun's muzzle per turret frame (turret_flashes.py
        # --mg-points) at the frames' size, beside render.json
        with open(os.path.join(a.out_dir, 'render_scaled.json'), 'w') as f:
            json.dump({'mg_muzzle': [[round(x * SCALE), round(y * SCALE)] for x, y in info['mg_muzzle']]}, f)
    if offsets:
        data = {'offsets': offsets}
        # the barrel's end from the tank's middle in world units (10 a metre):
        # render.json's muzzle_reach_m (the M1A2's 5.25 m), else the game's
        # TANK_MUZZLE_REACH (47, the classic tank's), at the frames' size; the
        # shell's smoke trail starts there
        reach = round(info['muzzle_reach_m'] * 10) if info.get('muzzle_reach_m') else GAME_MUZZLE_REACH
        if SCALE != 1 or reach != GAME_MUZZLE_REACH:
            data['muzzle_reach'] = round(reach * SCALE)
        with open(os.path.join(a.out_dir, a.turret + '.offsets.json'), 'w') as f:
            json.dump(data, f)
    if a.sti:
        write_sti(sti_turret, a.sti, os.path.join(a.out_dir, a.turret + '.sti'), pal)
    if a.preview:
        if hull:
            preview(hull, turret, offsets, a.preview)
        else:
            empty = [(Image.new('RGBA', (1, 1)), 0, 0)] * FRAMES
            preview(empty, turret, [[0, 0]] * FRAMES, a.preview)


if __name__ == '__main__':
    main()
