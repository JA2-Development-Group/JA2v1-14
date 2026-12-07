"""Writes a weapon class file (docs/weapon-class-animations-plan.md, stage 2):
a base soldier animation with another weapon drawn in, as the full colour PNG
+ colour mask + png.json the game loads instead of the class STI, and preview
pictures for checking it (see README.md).

    python -I -B make_class_file.py --anim s_merc/s_n_shot.sti --class SMG \\
        --weapon weapons/smg_example.json --out out
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from PIL import Image, ImageDraw  # noqa: E402

from classfile import (LEVEL, PAIR_FRAMES, STEADY, TWO_SCALE, Animation, Weapon, WeaponError, class_file_name,  # noqa: E402
                       redraw, shot_frames, write_class_file, write_muzzle_file)
from weapon import SHADOW, read_palreps, slf_file  # noqa: E402

REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
CLASSES_JSON = os.path.join(REPO, 'assets', 'externalized', 'weapon-class-animations.json')
OUTFIT = ['BROWNHEAD', 'PINKSKIN', 'greyVEST', 'GREENPANTS']
BG = (150, 140, 120)


def outfit_palette(palette, data_dir):
    """The palette with one outfit in the replaceable ranges (for the previews)."""
    pal = list(palette)
    try:
        ranges, reps = read_palreps(data_dir)
    except OSError:
        return pal
    for r in OUTFIT:
        t, rgb = reps[r]
        s, e = ranges[t]
        for k in range(e - s + 1):
            pal[s + k] = rgb[k]
    return pal


def render(px, w, h, pal, zoom, colours=None, at=(0, 0), size=None):
    """A zoomed picture of index rows (+ weapon colours) on the preview
    background; at/size place it on a bigger canvas (a grown frame)."""
    W, H = size or (w, h)
    im = Image.new('RGB', (W, H), BG)
    for y in range(h):
        for x in range(w):
            c = colours.get((x, y)) if colours else None
            v = px[y][x]
            if c:
                im.putpixel((x + at[0], y + at[1]), c)
            elif v == SHADOW:
                im.putpixel((x + at[0], y + at[1]), tuple(int(b * 0.55) for b in BG))
            elif v > 0:
                im.putpixel((x + at[0], y + at[1]), tuple(pal[v]))
    return im.resize((W * zoom, H * zoom), Image.NEAREST)


def pair(orig, new, pal, zoom, mask=None):
    """Original and new frame side by side, aligned on the frames' anchor
    (the offsets); the old weapon pixels magenta on the original if mask."""
    left = min(orig.ox, new.ox)
    top = min(orig.oy, new.oy)
    right = max(orig.ox + orig.w, new.ox + new.w)
    bottom = max(orig.oy + orig.h, new.oy + new.h)
    size = (right - left, bottom - top)
    a = render(orig.px, orig.w, orig.h, pal, zoom, None, (orig.ox - left, orig.oy - top), size)
    if mask:
        dr = ImageDraw.Draw(a)
        for x, y in mask:
            X, Y = (x + orig.ox - left) * zoom, (y + orig.oy - top) * zoom
            dr.rectangle([X, Y, X + zoom - 1, Y + zoom - 1], outline=(255, 0, 255))
    b = render(new.px, new.w, new.h, pal, zoom, new.colours, (new.ox - left, new.oy - top), size)
    m = getattr(new, 'muzzle_from_anchor', lambda: None)()
    if m:   # the muzzle pixel: a yellow square
        X, Y = (m[0] - left) * zoom, (m[1] - top) * zoom
        ImageDraw.Draw(b).rectangle([X - 1, Y - 1, X + zoom, Y + zoom], outline=(255, 230, 0))
    return a, b


def originals(anim, n_out, right=None):
    """The original frame of every result frame: the same frame, or for the
    pair frames added after each direction's base frames the right-hand shot
    frame (right, within the direction) they were made from."""
    per, out_per = anim.per_direction, n_out // 8
    return [anim.frames[d * per + (k if k < per else right)] for d in range(8) for k in range(out_per)]


def write_previews(origs, frames, pal, out_dir, stem, zoom, frame_no):
    os.makedirs(out_dir, exist_ok=True)
    per = len(frames) // 8
    # one frame per direction: original (old weapon outlined) | new
    tiles = []
    for d in range(8):
        i = d * per + min(frame_no, per - 1)
        a, b = pair(origs[i], frames[i], pal, zoom, frames[i].old_weapon)
        t = Image.new('RGB', (a.width * 2 + 6, a.height + 14), (235, 235, 235))
        t.paste(a, (0, 14))
        t.paste(b, (a.width + 6, 14))
        ImageDraw.Draw(t).text((2, 1), f'dir {d} frame {i}', fill=(0, 0, 0))
        tiles.append(t)
    W = max(t.width for t in tiles)
    H = max(t.height for t in tiles)
    sheet = Image.new('RGB', (W * 4 + 30, H * 2), (235, 235, 235))
    for n, t in enumerate(tiles):
        sheet.paste(t, ((n % 4) * (W + 10), (n // 4) * H))
    p1 = os.path.join(out_dir, stem + '.dirs.png')
    sheet.save(p1)
    # every frame: the 8 directions, originals above, new ones below
    gif = []
    for k in range(per):
        pairs = [pair(origs[d * per + k], frames[d * per + k], pal, zoom) for d in range(8)]
        W = max(a.width for a, _ in pairs)
        H = max(a.height for a, _ in pairs)
        fr = Image.new('RGB', (W * 8 + 4 * 7, H * 2 + 4), (235, 235, 235))
        for d, (a, b) in enumerate(pairs):
            fr.paste(a, (d * (W + 4), 0))
            fr.paste(b, (d * (W + 4), H + 4))
        gif.append(fr)
    p2 = os.path.join(out_dir, stem + '.anim.gif')
    gif[0].save(p2, save_all=True, append_images=gif[1:], duration=120, loop=0)
    return p1, p2


def frame_set(text):
    """'3-25' or '3,5-9' as a set of frame numbers; ValueError if wrong."""
    out = set()
    for item in filter(None, (t.strip() for t in text.split(','))):
        a, _, b = item.partition('-')
        lo, hi = int(a), int(b) if b else int(a)
        if lo < 0 or hi < lo:
            raise ValueError(item)
        out.update(range(lo, hi + 1))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--data', default=r'E:/JA2_Release1/Data', help='game Data directory (Anims.slf, Binarydata.slf)')
    ap.add_argument('--anim', required=True, help='base animation inside Anims.slf (s_merc/s_n_shot.sti) or an .sti file')
    ap.add_argument('--weapon', help='weapon definition (.json); not with --keep-weapon')
    ap.add_argument('--other-weapon', metavar='JSON:FRAMES',
                    help='another weapon definition drawn in the given frames within each direction (from 0), '
                         'e.g. weapons/sniper_bipod.json:19-28 (the bipod down while lying)')
    ap.add_argument('--class', dest='cls', help='weapon class of weapon-class-animations.json: names the output file')
    ap.add_argument('--classes', default=CLASSES_JSON, help='weapon-class-animations.json')
    ap.add_argument('--out', default='out', help='output directory (the file goes to <out>/<class file>.png)')
    ap.add_argument('--name', help='output PNG path instead of the name from --class')
    ap.add_argument('--behind', default='', help='directions where the weapon is behind the body, e.g. 0,7')
    ap.add_argument('--level', type=float, default=LEVEL,
                    help='0-1: how far the aimed weapon turns towards the bullet path (0: as the old weapon)')
    ap.add_argument('--level-dir', action='append', default=[], metavar='D=V',
                    help='--level for one row (direction) 0-7 of the file, e.g. 2=1 (the shot to the right exactly level); repeatable')
    ap.add_argument('--length-dir', action='append', default=[], metavar='D=K',
                    help='the weapon drawn K times as long in row (direction) 0-7, e.g. 4=0.5 (a long gun pointing at the viewer); repeatable')
    ap.add_argument('--steady', type=float, default=STEADY,
                    help='0-1: how much of the up-down turn of the aimed weapon between frames is taken away')
    ap.add_argument('--no-weapon', default='', metavar='FRAMES',
                    help='frames within each direction (from 0) that show no weapon, copied as they are, e.g. 3-25 or 3,5-9')
    ap.add_argument('--two', action='store_true',
                    help='a weapon in each hand (two guns at once): both are replaced, the muzzle file gets the middle of the two muzzles')
    ap.add_argument('--pair-frames', action='store_true',
                    help='with --two or --keep-weapon: %d frames added per direction, both guns firing '
                         '(docs/dual-burst-simultaneous-plan.md)' % PAIR_FRAMES)
    ap.add_argument('--keep-weapon', action='store_true',
                    help='two guns found as with --two, but not replaced: the frames stay as they are '
                         '(the machine pistol class: only the pair frames and the muzzle points are new)')
    ap.add_argument('--muzzle-to-shot', action='store_true',
                    help='a direction whose weapons point clearly against its shot is turned round '
                         '(long guns held across the body: the rifle files)')
    ap.add_argument('--move-flash', action='store_true',
                    help='a muzzle flash drawn in a frame moves from the old muzzle to the new one (one gun)')
    ap.add_argument('--hair-holds', action='store_true',
                    help='a grey group touching the hair counts as held (a long gun raised by the head while crawling)')
    ap.add_argument('--fill-gaps', action='store_true',
                    help='a frame without a weapon in the hand between frames with one (3 frames at most) gets one placed between theirs')
    ap.add_argument('--black-weapon', action='store_true',
                    help='a weapon drawn in the black outline index only (no greys) is found too (s_r_swat)')
    ap.add_argument('--hidden-weapon', default='', metavar='ROWS',
                    help='rows (directions 0-7 of the file) where a long gun is mostly hidden by the head, e.g. 1,7 '
                         '(s_r_swat: raised behind the head, the back turned): a frame with only its tip, or none, gets one '
                         'placed from the frames around it (the row a loop), moving with the head; greys far from the hand '
                         'of those frames are left alone')
    ap.add_argument('--one-angle', default='', metavar='ROWS',
                    help='rows (directions 0-7 of the file) where every frame takes the median direction of the '
                         "row's weapons, e.g. 3,4 (sw_r_std: a breathing animation, the long gun mostly hidden)")
    ap.add_argument('--scale', type=float, default=None,
                    help='the weapon drawn this many times its size (default 1, with --two %.2f)' % TWO_SCALE)
    ap.add_argument('--preview', default=None, help='preview directory (default: <out>/preview)')
    ap.add_argument('--zoom', type=int, default=3)
    ap.add_argument('--frame', type=int, default=10, help='frame within each direction on the direction sheet')
    args = ap.parse_args(argv)

    try:
        if os.path.isfile(args.anim):
            with open(args.anim, 'rb') as fh:
                data = fh.read()
            base = os.path.basename(args.anim)
        else:
            data = slf_file(os.path.join(args.data, 'Anims.slf'), args.anim)
            base = 'anims/' + args.anim.replace(chr(92), '/')
        if args.name:
            path = args.name
        elif args.cls:
            path = os.path.join(args.out, class_file_name(args.classes, args.cls, base))
        else:
            ap.error('give --class or --name')
        anim = Animation(data)
        if args.keep_weapon:
            weapon = None
        elif args.weapon:
            weapon = Weapon(args.weapon)
        else:
            ap.error('give --weapon (or --keep-weapon)')
    except (WeaponError, KeyError, OSError) as e:
        print('error:', e, file=sys.stderr)
        return 1

    behind = {int(d) for d in args.behind.split(',') if d}
    level = {None: args.level}
    for item in args.level_dir:
        d, _, v = item.partition('=')
        try:
            level[int(d)] = float(v)
        except ValueError:
            ap.error(f'--level-dir {item}: give ROW=LEVEL, e.g. 2=1')
        if not 0 <= int(d) <= 7:
            ap.error(f'--level-dir {item}: the row is 0-7')
    length = {}
    for item in args.length_dir:
        d, _, v = item.partition('=')
        try:
            length[int(d)] = float(v)
        except ValueError:
            ap.error(f'--length-dir {item}: give ROW=FACTOR, e.g. 4=0.5')
        if not 0 <= int(d) <= 7 or length[int(d)] <= 0:
            ap.error(f'--length-dir {item}: the row is 0-7, the factor above 0')
    if not (all(0 <= v <= 1 for v in level.values()) and 0 <= args.steady <= 1):
        ap.error('--level, --level-dir and --steady are 0-1')
    try:
        bare = frame_set(args.no_weapon)
    except ValueError:
        ap.error(f'--no-weapon {args.no_weapon}: give frames like 3-25 or 3,5-9')
    other = None
    if args.other_weapon:
        wf, _, fr = args.other_weapon.rpartition(':')
        try:
            other = (Weapon(wf), frame_set(fr))
        except ValueError:
            ap.error(f'--other-weapon {args.other_weapon}: give FILE.json:FRAMES, e.g. x.json:19-28')
        except (WeaponError, OSError) as e:
            print('error:', e, file=sys.stderr)
            return 1
    try:
        hidden = frame_set(args.hidden_weapon)
        if any(r > 7 for r in hidden):
            raise ValueError(args.hidden_weapon)
    except ValueError:
        ap.error(f'--hidden-weapon {args.hidden_weapon}: give rows 0-7 like 7 or 0,7')
    try:
        angle_rows = frame_set(args.one_angle)
        if any(r > 7 for r in angle_rows):
            raise ValueError(args.one_angle)
    except ValueError:
        ap.error(f'--one-angle {args.one_angle}: give rows 0-7 like 4 or 3,4')
    if args.pair_frames and not (args.two or args.keep_weapon):
        ap.error('--pair-frames needs --two or --keep-weapon')
    try:
        frames, warnings = redraw(anim, weapon, behind, level, args.steady, bare, args.two, args.scale,
                                  args.pair_frames, args.keep_weapon, args.muzzle_to_shot, args.move_flash, length, other,
                                  args.hair_holds, args.fill_gaps, args.black_weapon, hidden, angle_rows)
    except WeaponError as e:
        print('error:', e, file=sys.stderr)
        return 1
    per = len(frames) // 8
    mask_path, json_path = write_class_file(path, frames, anim.palette, per)
    muzzle = write_muzzle_file(path, frames, per)
    for w in warnings:
        print('warning:', w)
    print(f'{len(frames)} frames ({per} per direction) written:')
    for p in (path, mask_path, json_path, muzzle):
        print('  ' + os.path.abspath(p))
    if per != anim.per_direction:
        print(f'  "extraFrames": {per - anim.per_direction} for this file in weapon-class-animations.json '
              f'(frames {anim.per_direction + 1}-{per} of each direction in the scripts)')

    pal = outfit_palette(anim.palette, args.data)
    stem = os.path.splitext(os.path.basename(path))[0]
    shots = shot_frames(anim)
    for p in write_previews(originals(anim, len(frames), shots[0] if shots else None), frames, pal, args.preview or os.path.join(args.out, 'preview'), stem,
                            args.zoom, args.frame):
        print('  preview ' + os.path.abspath(p))
    return 0


if __name__ == '__main__':
    sys.exit(main())
