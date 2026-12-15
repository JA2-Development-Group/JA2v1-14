#!/usr/bin/env python3
"""Muzzle flashes and the machine gun's muzzle points for a finished turret file
(docs/tank-hull-and-turret-layers-plan.md, stage 5), e.g. the turret cut out of
TNK2_ROT.STI by extract_turret.py.

For each of the 32 frames the barrel's end is found: the turret's pixel (not a
shadow) farthest in the frame's direction on the screen. Written next to the
turret, on its canvas and with its palette:

- <name>_fla.sti: the cannon's flash just past the barrel's end, 32 x 4 frames
  (the turret's canvas, MARGIN pixels wider each side: a flash may reach past it);
- <name>_mgf.sti: the machine gun's flash, 32 x 2 frames, at MG_ALONG of the way
  from the turret's middle to the barrel's end, MG_SIDE pixels to its right;
- <name>.muzzle.json: that machine gun point per frame, from the anchor.

With --mg-at-end the turret is a machine gun's alone (the Hummer's roof gun,
docs/hummer-turret-plan.md): its flash and muzzle point sit MG_END_PAST
pixels past the barrel's end, and no cannon flash is written.

With --hull the file is a whole classic tank, the hull with the turret on it
(TNK2_ROT.STI, TANK_ROT.STI: the hull stays, the turret turns from frame to
frame, docs/tank-firing-while-moving-plan.md, K2): the frames may be cropped
to their own canvases, so they are put on one canvas (the union), and only the
pixels that differ from the frames' common picture (the hull) count as the
turret.

With --flash-from SHT.STI (with --hull) the cannon's flash is the classic
tank's own, cut from its shot file (TNK2_SHT.STI, TANK_SHT.STI: 8 directions x
8 frames; TANK_SHOOT shows frames 0-5, none has a flash in 7): per direction the fire pixels
that differ from frame 7, put at the barrel's end of each of the 32 frames in
the shape of the nearest of the 8 directions. The shot file must share the
rotation file's palette.

Without --hull (a turret rendered alone, e.g. the Blender tank), --flash-from
takes the 8 directions' flashes the same way and fits them to the 32 frames
as --mg-flash-from does: the nearest flash, turned on the ground plane by the
rest of the angle, its pixel nearest to the gun at the barrel's end; all 6
frames of a direction turned alike. The flash file keeps the shot file's
palette.

With --mg-flash-from AIM.STI (with --mg-at-end) the machine gun's flash is a
merc's own, cut from a standing aim file (S_SR_AIM.STI: 8 directions x 21
frames, the flash in frame 18): per direction the fire pixels that differ from
frames 17 and 19. Each of the 32 frames takes the nearest of the 8 flashes,
turned by the rest of the angle (at most 22.5 degrees, turned on the ground
plane: the screen's y doubled, turned, halved), its pixel nearest to the gun
at the muzzle point. Frame 1 of a direction is the flash, frame 2 empty: the
game shows 40 ms each, every shot of a burst starts them again, so the flash
flickers like a merc's (his aim file shows it in one frame per shot). The
flash file gets the aim file's palette (a flash is drawn unshaded, with its
own palette).

With --mg-points FILE the machine gun's muzzle points are not guessed: they
are read from FILE, a render.json of render_tank_32.py ("mg_muzzle", the roof
gun's muzzle in the model projected per frame) or a muzzle.json ("muzzle"),
game pixels from the anchor. --mg-flash-from may be used with it.

With --flash-scale F (with --flash-from, without --hull) the cannon's flash is
F times its classic size, grown from its pixel nearest to the gun (a turret
drawn F times the game's size, pack_frames.py --scale; the flashes' canvas is
F times wider past the turret's too).

Usage: turret_flashes.py TURRET.STI OUT_DIR [--mg-at-end] [--hull] [--flash-from SHT.STI]
                         [--mg-points FILE] [--mg-flash-from AIM.STI] [--flash-scale F]
                         [--preview PNG]
"""

import argparse
import copy
import json
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'sti_editor'))
from make_tank_placeholders import (CANNON_FLASH, COLOURS, FRAMES, MG_FLASH, axes,  # noqa: E402
                                    half_direction, nearest)
from sti import STIFile  # noqa: E402

from PIL import ImageDraw  # noqa: E402

SHADOW = 254
FLASH_PAST = 4       # pixels past the barrel's end
MG_ALONG = 0.45
MG_SIDE = 5
MG_END_PAST = 2      # --mg-at-end: pixels past the barrel's end
MARGIN = 12          # the flashes' canvas is the turret's, this much wider each side
MARGIN_SHOT = 32     # (--flash-from: the classic flash is bigger)


def screen_dir(frame):
    front, _ = axes(half_direction(frame))
    dx, dy = 20 * (front[0] - front[1]), 10 * (front[0] + front[1])
    n = math.hypot(dx, dy)
    return dx / n, dy / n


def points(px, mask, w, common=None):
    """The turret's pixels and its middle in canvas pixels of the frame (with
    common, the hull's picture: only the pixels that differ from it)."""
    body = [(i % w, i // w) for i in range(len(px))
            if mask[i] and px[i] != SHADOW and (common is None or common[i] != px[i])]
    xs = sorted(x for x, _ in body)
    ys = sorted(y for _, y in body)
    return body, (xs[len(xs) // 2], ys[len(ys) // 2])


def union_canvas(frames):
    """The frames on one canvas: (width, height, offset x, offset y, [(pixels,
    mask)]), pixels with index 0 where a frame has none."""
    ox = min(f.offset_x for f in frames)
    oy = min(f.offset_y for f in frames)
    w = max(f.offset_x + f.width for f in frames) - ox
    h = max(f.offset_y + f.height for f in frames) - oy
    out = []
    for f in frames:
        px, mask = bytearray(w * h), bytearray(w * h)
        x0, y0 = f.offset_x - ox, f.offset_y - oy
        for y in range(f.height):
            row = (y0 + y) * w + x0
            px[row:row + f.width] = f.pixels[y * f.width:(y + 1) * f.width]
            mask[row:row + f.width] = f.mask[y * f.width:(y + 1) * f.width]
        out.append((px, mask))
    return w, h, ox, oy, out


SHT_DIRS, SHT_FRAMES, SHT_FLASH_FRAMES = 8, 8, 6  # TANK_SHOOT shows frames 1-6 (1-based)
FLASH_REACH = 10   # pixels of a flash at most this far from its fire pixels


def is_fire(rgb):
    r, g, b = rgb
    return r >= 140 and r >= g + 30 and r >= b + 60


def frame_pixels(f):
    """{(x, y) from the anchor: palette index} of a frame's opaque pixels."""
    return {(i % f.width + f.offset_x, i // f.width + f.offset_y): f.pixels[i]
            for i in range(f.width * f.height) if f.mask[i]}


def shot_flashes(sht, palette):
    """Per direction of the shot file: its flash frames, each {(x, y): index}
    from the anchor, and the picture of the tank without a flash (frame 7)."""
    out = []
    for d in range(SHT_DIRS):
        base = frame_pixels(sht.frames[d * SHT_FRAMES + SHT_FRAMES - 1])
        frames = []
        for k in range(SHT_FLASH_FRAMES):
            f = frame_pixels(sht.frames[d * SHT_FRAMES + k])
            diff = {q: v for q, v in f.items() if base.get(q) != v and v != SHADOW}
            fire = [q for q, v in diff.items() if is_fire(palette[v])]
            keep = {}
            for q, v in diff.items():
                if not (is_fire(palette[v]) or q not in base):
                    continue  # the hull lit by the flash: not taken
                if any(abs(q[0] - s[0]) <= FLASH_REACH and abs(q[1] - s[1]) <= FLASH_REACH for s in fire):
                    keep[q] = v
            frames.append(keep)
        out.append((frames, base))
    return out


AIM_DIRS, AIM_FRAMES, AIM_FLASH_FRAME = 8, 21, 18
AIM_REACH = 3        # flash pixels at most this far from its fire pixels


def is_flash_colour(rgb):
    """Yellow to white fire, not the gun's greys."""
    r, g, b = rgb[:3]
    return r >= 200 and g >= 150 and (r - b >= 20 or min(r, g, b) >= 240)


def aim_flashes(aim):
    """Per direction of the aim file: {(x, y) from the anchor: index}."""
    out = []
    for d in range(AIM_DIRS):
        fr = frame_pixels(aim.frames[d * AIM_FRAMES + AIM_FLASH_FRAME])
        before = frame_pixels(aim.frames[d * AIM_FRAMES + AIM_FLASH_FRAME - 1])
        after = frame_pixels(aim.frames[d * AIM_FRAMES + AIM_FLASH_FRAME + 1])
        diff = {q: v for q, v in fr.items() if before.get(q) != v and after.get(q) != v
                and v != SHADOW and is_flash_colour(aim.palette[v])}
        fire = [q for q, v in diff.items() if is_fire(aim.palette[v][:3])]
        out.append({q: v for q, v in diff.items()
                    if any(abs(q[0] - s[0]) <= AIM_REACH and abs(q[1] - s[1]) <= AIM_REACH for s in fire)})
    return out


def ground_angle(dx, dy):
    """A screen direction's angle on the ground plane (2:1 isometric)."""
    return math.atan2(2 * dy, dx)


def turned_flash(flash, base, angle):
    """The flash's pixels from its base point, turned by angle on the ground
    plane: {(x, y) from the base: index} (inverse mapping, no holes)."""
    c, s = math.cos(angle), math.sin(angle)
    src = {(q[0] - base[0], q[1] - base[1]): v for q, v in flash.items()}

    def turn(x, y, c, s):  # screen -> ground, turn, -> screen
        gx, gy = x, 2 * y
        return gx * c - gy * s, (gx * s + gy * c) / 2

    pts = [turn(x, y, c, s) for x, y in src]
    out = {}
    for ty in range(math.floor(min(p[1] for p in pts)) - 1, math.ceil(max(p[1] for p in pts)) + 2):
        for tx in range(math.floor(min(p[0] for p in pts)) - 1, math.ceil(max(p[0] for p in pts)) + 2):
            sx, sy = turn(tx, ty, c, -s)
            v = src.get((round(sx), round(sy)))
            if v is not None:
                out[(tx, ty)] = v
    return out


def scaled_flash(flash, factor):
    """The flash's pixels {(x, y) from its base point: index} factor times
    bigger about the base point (inverse mapping, nearest pixel)."""
    if factor == 1:
        return flash
    out = {}
    xs = [q[0] for q in flash]
    ys = [q[1] for q in flash]
    for ty in range(math.floor(min(ys) * factor) - 1, math.ceil(max(ys) * factor) + 2):
        for tx in range(math.floor(min(xs) * factor) - 1, math.ceil(max(xs) * factor) + 2):
            v = flash.get((round(tx / factor), round(ty / factor)))
            if v is not None:
                out[(tx, ty)] = v
    return out


def common_picture(canvases):
    """Per canvas pixel the value most frames have (-1 transparent)."""
    from collections import Counter
    n = len(canvases[0][0])
    common = [0] * n
    for i in range(n):
        c = Counter(px[i] if mask[i] else -1 for px, mask in canvases)
        common[i] = c.most_common(1)[0][0]
    return common


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('turret', help='the turret STI (32 frames on one canvas)')
    p.add_argument('out_dir')
    p.add_argument('--mg-at-end', action='store_true',
                   help='the machine gun is the barrel: its flash at the barrel end, no cannon flash')
    p.add_argument('--hull', action='store_true',
                   help='a whole classic tank (hull and turret): frames on one canvas, the turret is what differs')
    p.add_argument('--flash-from', help='with --hull: cut the cannon flash from this classic shot file')
    p.add_argument('--mg-points', help="the machine gun's muzzle points: render.json (mg_muzzle) or muzzle.json")
    p.add_argument('--mg-flash-from', help='with --mg-at-end or --mg-points: cut the machine gun flash from this aim file (S_SR_AIM.STI)')
    p.add_argument('--flash-scale', default='1',
                   help='with --flash-from (no --hull): the cannon flash this many times bigger, e.g. 1.5 or 3/2')
    p.add_argument('--preview', help='a PNG of the turret with both flashes per frame')
    a = p.parse_args()
    global MARGIN
    num, _, den = a.flash_scale.partition('/')
    flash_scale = float(num) / float(den or 1)
    if a.flash_from:
        MARGIN = math.ceil(MARGIN_SHOT * flash_scale)

    tur = STIFile.load(a.turret)
    if len(tur.frames) != FRAMES:
        raise SystemExit(f'{a.turret}: {len(tur.frames)} frames, expected {FRAMES}')
    sizes = {(f.width, f.height, f.offset_x, f.offset_y) for f in tur.frames}
    if len(sizes) != 1 and not a.hull:
        raise SystemExit(f'{a.turret}: the frames are not on one canvas')
    w, h, ox, oy, canvases = union_canvas(tur.frames)
    common = common_picture(canvases) if a.hull else None
    pal = {k: nearest(tur.palette, v) for k, v in COLOURS.items()}

    ends, mgs, tips = [], [], []
    for i, (px, mask) in enumerate(canvases):
        body, mid = points(px, mask, w, common)
        dx, dy = screen_dir(i)
        end = max(body, key=lambda q: q[0] * dx + q[1] * dy)
        tips.append(end)
        ends.append((end[0] + dx * FLASH_PAST, end[1] + dy * FLASH_PAST))
        if a.mg_at_end:
            mgs.append((end[0] + dx * MG_END_PAST, end[1] + dy * MG_END_PAST))
            continue
        # right of the barrel on the screen: (-dy, dx)
        mgs.append((mid[0] + MG_ALONG * (end[0] - mid[0]) - dy * MG_SIDE,
                    mid[1] + MG_ALONG * (end[1] - mid[1]) + dx * MG_SIDE))

    if a.mg_points:
        with open(a.mg_points) as f:
            data = json.load(f)
        given = data.get('mg_muzzle') or data.get('muzzle')
        if not given or len(given) != FRAMES:
            raise SystemExit(f'{a.mg_points}: no {FRAMES} machine gun points')
        mgs = [(x - ox, y - oy) for x, y in given]

    fw, fh = w + 2 * MARGIN, h + 2 * MARGIN

    classic = None
    if a.flash_from and not a.hull:
        sht = STIFile.load(a.flash_from)
        if len(sht.frames) != SHT_DIRS * SHT_FRAMES:
            raise SystemExit(f'{a.flash_from}: {len(sht.frames)} frames, expected {SHT_DIRS * SHT_FRAMES}')
        shots = [fl for fl, _ in shot_flashes(sht, sht.palette)]
        unions = [{q: v for fl in frames for q, v in fl.items()} for frames in shots]
        cx = sum(sum(q[0] for q in u) / len(u) for u in unions) / SHT_DIRS
        cy = sum(sum(q[1] for q in u) / len(u) for u in unions) / SHT_DIRS
        dirs = []
        for u in unions:
            mx = sum(q[0] for q in u) / len(u) - cx
            my = sum(q[1] for q in u) / len(u) - cy
            n = math.hypot(mx, my)
            dirs.append((mx / n, my / n))
        classic = []  # per turret frame: SHT_FLASH_FRAMES x {(x, y) on the canvas: index}
        for i in range(FRAMES):
            ti = ground_angle(*screen_dir(i))
            def diff(d):
                return (ti - ground_angle(*dirs[d]) + math.pi) % (2 * math.pi) - math.pi
            d = min(range(SHT_DIRS), key=lambda k: abs(diff(k)))
            base = min(unions[d], key=lambda q: q[0] * dirs[d][0] + q[1] * dirs[d][1])
            sx, sy = screen_dir(i)
            bx, by = round(tips[i][0] + sx), round(tips[i][1] + sy)
            frames = []
            for fl in shots[d]:
                if not fl:
                    frames.append({})
                    continue
                # the frame turned about the direction's common base point
                turned = scaled_flash(turned_flash({**fl, base: fl.get(base, 0)}, base, diff(d)), flash_scale)
                frames.append({(x + bx, y + by): v for (x, y), v in turned.items() if v})
            classic.append(frames)
        flash_palette = sht.palette
        print('cannon flash: 8 directions of', os.path.basename(a.flash_from), 'fitted to', FRAMES, 'frames')
    elif a.flash_from:
        sht = STIFile.load(a.flash_from)
        if len(sht.frames) != SHT_DIRS * SHT_FRAMES:
            raise SystemExit(f'{a.flash_from}: {len(sht.frames)} frames, expected {SHT_DIRS * SHT_FRAMES}')
        if sht.palette != tur.palette:
            raise SystemExit(f'{a.flash_from}: not the palette of {a.turret}')
        shots = shot_flashes(sht, sht.palette)
        rot = [frame_pixels(f) for f in tur.frames]
        # each shot direction's rotation frame: the one most like its tank
        match = [max(range(FRAMES), key=lambda i: sum(1 for q, v in base.items() if rot[i].get(q) == v))
                 for _, base in shots]
        print('shot directions on the rotation frames:', match)
        classic = []  # per rotation frame: SHT_FLASH_FRAMES x {(x, y) on the canvas: index}
        for i in range(FRAMES):
            d = min(range(SHT_DIRS), key=lambda k: min((i - match[k]) % FRAMES, (match[k] - i) % FRAMES))
            # the flash keeps its place from the barrel's end of its own direction
            tx, ty = tips[match[d]]
            ux, uy = tips[i]
            classic.append([{(q[0] - ox - tx + ux, q[1] - oy - ty + uy): v for q, v in fl.items()}
                            for fl in shots[d][0]])

    aimed = None
    if a.mg_flash_from:
        if not (a.mg_at_end or a.mg_points):
            raise SystemExit('--mg-flash-from needs --mg-at-end or --mg-points')
        aim = STIFile.load(a.mg_flash_from)
        if len(aim.frames) != AIM_DIRS * AIM_FRAMES:
            raise SystemExit(f'{a.mg_flash_from}: {len(aim.frames)} frames, expected {AIM_DIRS * AIM_FRAMES}')
        flashes = aim_flashes(aim)
        # the gun's pivot: the middle of the 8 flashes; each flash's direction from it
        cx = sum(sum(q[0] for q in f) / len(f) for f in flashes) / AIM_DIRS
        cy = sum(sum(q[1] for q in f) / len(f) for f in flashes) / AIM_DIRS
        dirs = []
        for f in flashes:
            mx = sum(q[0] for q in f) / len(f) - cx
            my = sum(q[1] for q in f) / len(f) - cy
            n = math.hypot(mx, my)
            dirs.append((mx / n, my / n))
        aimed = []  # per frame: [the flash, nothing], {(x, y) on the canvas: index}
        for i in range(FRAMES):
            ti = ground_angle(*screen_dir(i))
            def diff(d):
                return (ti - ground_angle(*dirs[d]) + math.pi) % (2 * math.pi) - math.pi
            d = min(range(AIM_DIRS), key=lambda k: abs(diff(k)))
            # the base: the flash's pixel nearest to the gun
            base = min(flashes[d], key=lambda q: q[0] * dirs[d][0] + q[1] * dirs[d][1])
            turned = turned_flash(flashes[d], base, diff(d))
            mx, my = round(mgs[i][0]), round(mgs[i][1])
            full = {(x + mx, y + my): v for (x, y), v in turned.items()}
            aimed.append([full, {}])
        print('machine gun flash: 8 directions of', os.path.basename(a.mg_flash_from),
              'pixels', [len(f) for f in flashes])

    def flash(centre, radius):
        img = Image.new('L', (fw, fh), 0)
        d = ImageDraw.Draw(img)
        x, y = centre[0] + MARGIN, centre[1] + MARGIN
        d.ellipse([x - radius, y - radius * 0.75, x + radius, y + radius * 0.75], fill=pal['flash_outer'])
        r = max(1, radius // 2)
        d.ellipse([x - r, y - r * 0.75, x + r, y + r * 0.75], fill=pal['flash_inner'])
        return img

    name = os.path.splitext(os.path.basename(a.turret))[0]
    os.makedirs(a.out_dir, exist_ok=True)
    out = {}
    kinds = [('_fla', ends, CANNON_FLASH), ('_mgf', mgs, MG_FLASH)]
    if a.mg_at_end:
        kinds = kinds[1:]
    if classic:
        kinds[0] = ('_fla', None, [0] * SHT_FLASH_FRAMES)
    if aimed:
        kinds[-1] = ('_mgf', 'aimed', [0, 1])

    def classic_flash(i, k):
        img = Image.new('L', (fw, fh), 0)
        for (x, y), v in classic[i][k].items():
            if 0 <= x + MARGIN < fw and 0 <= y + MARGIN < fh:
                img.putpixel((x + MARGIN, y + MARGIN), v)
        return img

    for suffix, where, radii in kinds:
        sti = STIFile.load(a.turret)
        sti.frames = sti.frames[:1]
        while len(sti.frames) < FRAMES * len(radii):
            sti.frames.append(copy.deepcopy(sti.frames[0]))
        for k, frame in enumerate(sti.frames):
            if where == 'aimed':
                img = Image.new('L', (fw, fh), 0)
                for (x, y), v in aimed[k // len(radii)][k % len(radii)].items():
                    if 0 <= x + MARGIN < fw and 0 <= y + MARGIN < fh:
                        img.putpixel((x + MARGIN, y + MARGIN), v)
            elif where is None:
                img = classic_flash(k // len(radii), k % len(radii))
            else:
                img = flash(where[k // len(radii)], radii[k % len(radii)])
            # each frame cropped to its flash: the game's z-strips of a frame
            # cover at most 32 x 20 pixels of width (VObject.h pbZChange)
            box = img.getbbox() or (0, 0, 1, 1)
            img = img.crop(box)
            pixels = img.tobytes()
            frame.offset_x, frame.offset_y = ox - MARGIN + box[0], oy - MARGIN + box[1]
            frame.replace_pixels(pixels, bytes(255 if q else 0 for q in pixels), img.width, img.height)
        if where == 'aimed':
            sti.palette = aim.palette
        if where is None and not a.hull:
            sti.palette = flash_palette
        path = os.path.join(a.out_dir, name + suffix + '.sti')
        sti.save(path)
        out[suffix] = sti
        print(f'{path}: {FRAMES} x {len(radii)} frames {fw}x{fh}')

    muzzle = os.path.join(a.out_dir, name + '.muzzle.json')
    with open(muzzle, 'w', newline='\n') as f:
        json.dump({'framesPerDirection': 1,
                   'muzzle': [[round(x) + ox, round(y) + oy] for x, y in mgs]}, f)
        f.write('\n')
    print(f'{muzzle}: {FRAMES} machine gun muzzle points')

    if a.preview:
        sheet = Image.new('RGBA', (fw * 8, fh * 4), (60, 90, 60, 255))
        for i in range(FRAMES):
            img = Image.new('RGBA', (fw, fh), (0, 0, 0, 0))
            f = tur.frames[i]
            img.alpha_composite(tur.frame_rgba(i), (MARGIN + f.offset_x - ox, MARGIN + f.offset_y - oy))
            def put(sti, k):
                f = sti.frames[k]
                img.alpha_composite(sti.frame_rgba(k), (f.offset_x - ox + MARGIN, f.offset_y - oy + MARGIN))
            if '_fla' in out:
                put(out['_fla'], i * (len(out['_fla'].frames) // FRAMES) + 1)
            put(out['_mgf'], i * len(MG_FLASH))
            sheet.alpha_composite(img, ((i % 8) * fw, (i // 8) * fh))
        sheet.save(a.preview)
        print(f'{a.preview}: the turret with both flashes')


if __name__ == '__main__':
    main()
