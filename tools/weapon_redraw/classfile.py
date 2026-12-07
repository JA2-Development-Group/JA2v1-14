"""Weapon class files (docs/weapon-class-animations-plan.md, stage 2): one base
animation file of a soldier with one weapon drawn in instead of the original
one, written as the full colour PNG the game loads in place of the class STI
(<name>.png + <name>.mask.png + <name>.png.json, see docs/png-images.md).

The weapon is a picture (side view, muzzle to the right, at game scale) with
the point where the hand holds it; see README.md for the format.
"""
import json
import math
import os
import statistics
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'sti_editor'))

from PIL import Image  # noqa: E402

import sti  # noqa: E402
from ja2sprite import Frame  # noqa: E402
from weapon import N8, SHADOW, axis, erase, grip, part, touches_hand, weapon_candidates, weapon_mask  # noqa: E402

SHADOW_RGBA = (0, 0, 0, 110)      # the shadow of a full colour character
ALPHA_OPAQUE = 128                # weapon picture pixels from this alpha on are drawn
MIN_WEAPON_PIXELS = 3             # fewer grey pixels: no weapon in the frame
MIN_FORESHORTENING = 0.25
OUTLIER_LENGTH = 1.5              # a weapon this many times its direction's median: trimmed
TRIM_RADIUS = 1.2                 # to the pixels this many medians from the hand
LINE_REACH = 6                    # weapon_mask(): blobs on the weapon's line at most this far


NEIGHBOURS = 2                    # frames on each side compared within a direction
FREE_MOVE = 3                     # follow_the_hand(): the hand moves this far between frames freely,
JUMP_COST = 1.0                   # a jump further costs this many weapon pixels per pixel
# the screen direction of a bullet fired level, per row (direction) of the
# animation file: row = world direction + 1 (OneCDirection(), Isometric_Utils.h),
# so row 0 is NORTHWEST = up, 1 NORTH = up right, 2 NORTHEAST = right,
# 3 EAST = down right, 4 SOUTHEAST = down, 5 SOUTH = down left,
# 6 SOUTHWEST = left, 7 WEST = up left (2:1 tiles)
BULLET_PATH = [(0, -1), (2, -1), (1, 0), (2, 1), (0, 1), (-2, 1), (-1, 0), (-2, -1)]
AIM_RANGE = 75                    # level_weapons(): frames aiming within this many degrees of the path
LEVEL = 0.8                       # level_weapons(): how far towards the bullet path (0-1)
STEADY = 0.75                     # level_weapons(): how much of the up-down turn is taken away (0-1)
LOOSE_REACH = 6                   # held_weapons(): a grey group not in the hand kept this near a held one
ANGLE_JUMP = 60                   # a weapon turned this many degrees from its neighbours': theirs taken


def find_weapon(f):
    """The old weapon's pixels: the grey group held in the hand."""
    return weapon_mask(f, at_hand=True, line_reach=LINE_REACH)


def find_weapons(f):
    """The possible old weapons of a frame, the most likely first."""
    return weapon_candidates(f, at_hand=True, line_reach=LINE_REACH)


class WeaponError(Exception):
    pass


# ---------------------------------------------------------------------------
# the weapon

class WeaponView:
    """One picture of the weapon: RGBA rows, the grip point (hand) and the
    scale (screen pixels per picture pixel)."""

    def __init__(self, img, grip_xy, scale=1.0, muzzle_xy=None):
        img = img.convert('RGBA')
        self.w, self.h = img.size
        self.px = [[img.getpixel((x, y)) for x in range(self.w)] for y in range(self.h)]
        self.gx, self.gy = grip_xy
        self.scale = scale
        self.mx, self.my = muzzle_xy if muzzle_xy else self.default_muzzle()

    def default_muzzle(self):
        """The middle of the rightmost opaque column (the muzzle points right)."""
        for x in range(self.w - 1, -1, -1):
            ys = [y for y in range(self.h) if self.px[y][x][3] >= ALPHA_OPAQUE]
            if ys:
                return x + 0.5, sum(ys) / len(ys) + 0.5
        return self.gx, self.gy

    def sample(self, x, y):
        """The colour at picture point (x, y), None if outside or transparent."""
        ix, iy = math.floor(x), math.floor(y)
        if 0 <= ix < self.w and 0 <= iy < self.h:
            c = self.px[iy][ix]
            if c[3] >= ALPHA_OPAQUE:
                return c[:3]
        return None


class Weapon:
    """A weapon definition: <name>.json next to its pictures.

        { "picture": "smg.png", "grip": [4, 5], "muzzle": [15, 3], "scale": 1.0,
          "directions": { "3": { "picture": "smg_3.png", "grip": [3, 5] } } }

    "picture" is the side view used in every direction without its own entry
    in "directions"; "grip" the picture pixel held by the hand, the weapon's
    axis is the picture row through it; "muzzle" the pixel the bullet leaves
    from (optional: the middle of the rightmost opaque column)."""

    def __init__(self, path):
        with open(path, encoding='utf-8') as fh:
            d = json.load(fh)
        base = os.path.dirname(os.path.abspath(path))

        def view(e, where):
            if 'picture' not in e or 'grip' not in e:
                raise WeaponError(f'{path}: {where} needs "picture" and "grip"')
            g = e['grip']
            if len(g) != 2:
                raise WeaponError(f'{path}: {where}: "grip" is [x, y]')
            mz = e.get('muzzle')
            if mz is not None and len(mz) != 2:
                raise WeaponError(f'{path}: {where}: "muzzle" is [x, y]')
            img = Image.open(os.path.join(base, e['picture']))
            v = WeaponView(img, (g[0] + 0.5, g[1] + 0.5), float(e.get('scale', d.get('scale', 1.0))),
                           (mz[0] + 0.5, mz[1] + 0.5) if mz is not None else None)
            for name, p in (('grip', g), ('muzzle', mz)):
                if p is not None and not (0 <= p[0] < v.w and 0 <= p[1] < v.h):
                    raise WeaponError(f'{path}: {where}: the {name} {p} is outside the picture {v.w}x{v.h}')
            return v

        self.default = view(d, 'the weapon')
        self.views = {}
        for k, e in d.get('directions', {}).items():
            if not k.isdigit() or not 0 <= int(k) <= 7:
                raise WeaponError(f'{path}: direction "{k}" must be 0-7')
            self.views[int(k)] = view(e, f'direction {k}')

    def view(self, direction):
        return self.views.get(direction, self.default)


# ---------------------------------------------------------------------------
# the soldier animation

class Animation:
    """A base animation file: palette, frames (ja2sprite.Frame, index rows),
    frames per direction."""

    def __init__(self, sti_bytes):
        s = sti.STIFile.from_bytes(sti_bytes)
        if not s.is_indexed or not s.frames:
            raise WeaponError('only indexed STI animations with frames')
        self.palette = list(s.palette)
        self.frames = []
        for f in s.frames:
            px, mk = f.pixels, f.mask
            rows = [[px[y * f.width + x] if mk[y * f.width + x] else 0 for x in range(f.width)]
                    for y in range(f.height)]
            self.frames.append(Frame(f.offset_x, f.offset_y, f.width, f.height, rows))
        self.per_direction = s.animation_frames_per_direction() or 0
        if not self.per_direction:
            if len(self.frames) % 8:
                raise WeaponError('the file has no animation data and its frames are not 8 directions')
            self.per_direction = len(self.frames) // 8

    def direction(self, i):
        return i // self.per_direction


class Placement:
    """Where the old weapon is in one frame: grip point, unit axis towards the
    muzzle, unit normal pointing up on screen, the old weapon's length."""

    def __init__(self, f, mask):
        (cx, cy), (ux, uy), (u0, u1), _ = axis(mask)
        body = [(x, y) for y in range(f.h) for x in range(f.w) if part(f.px[y][x]) in ('vest', 'pants')]
        if body:   # the muzzle is the end away from the body
            bx = sum(x for x, _ in body) / len(body)
            by = sum(y for _, y in body) / len(body)
            e0 = (cx + ux * u0, cy + uy * u0)
            e1 = (cx + ux * u1, cy + uy * u1)
            if math.hypot(e0[0] - bx, e0[1] - by) > math.hypot(e1[0] - bx, e1[1] - by):
                ux, uy, u0, u1 = -ux, -uy, -u1, -u0
        hands = grip(f, mask)
        if hands:
            ug = sum((x + 0.5 - cx) * ux + (y + 0.5 - cy) * uy for x, y in hands) / len(hands)
        else:
            ug = u0
        self.gx, self.gy = cx + 0.5 + ux * ug, cy + 0.5 + uy * ug
        self.ux, self.uy = ux, uy
        nx, ny = uy, -ux
        if ny > 0 or (ny == 0 and nx < 0):
            nx, ny = -nx, -ny
        self.nx, self.ny = nx, ny
        self.length = max(u1 - u0 + 1, 1.0)
        self.behind_hand = not hands

    def point_to(self, ux, uy):
        """Turns the axis to the unit vector (ux, uy) about the grip point."""
        self.ux, self.uy = ux, uy
        nx, ny = uy, -ux
        if ny > 0 or (ny == 0 and nx < 0):
            nx, ny = -nx, -ny
        self.nx, self.ny = nx, ny

    def to_picture(self, view, k, x, y):
        """Picture point of screen point (x, y); k: foreshortening along the axis."""
        dx, dy = x - self.gx, y - self.gy
        du = (dx * self.ux + dy * self.uy) / (k * view.scale)
        dv = (dx * self.nx + dy * self.ny) / view.scale
        return view.gx + du, view.gy - dv

    def to_screen(self, view, k, px, py):
        du = (px - view.gx) * k * view.scale
        dv = (view.gy - py) * view.scale
        return self.gx + self.ux * du + self.nx * dv, self.gy + self.uy * du + self.ny * dv


class ClassFrame:
    """A result frame: index rows (body, 0 empty, 254 shadow), the weapon's
    colours drawn over them, the offsets."""

    def __init__(self, ox, oy, w, h, px, colours, found):
        self.ox, self.oy, self.w, self.h = ox, oy, w, h
        self.px = px                 # px[y][x]: palette index
        self.colours = colours       # (x, y) -> (r, g, b) of the new weapon
        self.found = found           # False: no weapon in the original frame, copied
        self.old_weapon = set()      # the old weapon's pixels in the original frame
        self.muzzle = None           # (x, y) of the new weapon's muzzle in the frame, None: no weapon

    def muzzle_from_anchor(self):
        """The muzzle pixel relative to the frame's anchor (as the offsets), None if none."""
        if self.muzzle is None:
            return None
        return [math.floor(self.muzzle[0]) + self.ox, math.floor(self.muzzle[1]) + self.oy]


def median_lengths(anim, placements):
    """Per direction: the median length of the old weapon."""
    lengths = {}
    for i, p in enumerate(placements):
        if p:
            lengths.setdefault(anim.direction(i), []).append(p.length)
    return {d: statistics.median(v) for d, v in lengths.items()}


def foreshortening(anim, placements):
    """Per direction: the median old weapon length over the longest one (the
    side view); the new weapon is shortened by the same factor."""
    med = median_lengths(anim, placements)
    longest = max(med.values()) if med else 1.0
    return {d: max(MIN_FORESHORTENING, m / longest) for d, m in med.items()}


def trim_outliers(anim, masks, placements):
    """A frame whose weapon is much longer than the others of its direction
    took in greys of the body: only the pixels near the hand stay."""
    med = median_lengths(anim, placements)
    for i, (f, m, p) in enumerate(zip(anim.frames, masks, placements)):
        if not p:
            continue
        mm = med[anim.direction(i)]
        if p.length <= OUTLIER_LENGTH * mm:
            continue
        r = TRIM_RADIUS * mm
        near = {(x, y) for x, y in m if math.hypot(x + 0.5 - p.gx, y + 0.5 - p.gy) <= r}
        if len(near) >= MIN_WEAPON_PIXELS:
            masks[i] = near
            placements[i] = Placement(f, near)


def neighbours(anim, placements, i):
    """The placements of the frames near frame i in its direction."""
    d = anim.direction(i)
    first = d * anim.per_direction
    lo = max(first, i - NEIGHBOURS)
    hi = min(first + anim.per_direction - 1, i + NEIGHBOURS)
    return [(j, placements[j]) for j in range(lo, hi + 1) if j != i and placements[j]]


def held_weapons(anim, candidates):
    """A frame where no grey group touches the hand (skin or hair) shows no
    weapon (a prone soldier crawling: the greys are the belt and the boots):
    its groups are kept only if one lies within LOOSE_REACH of a held weapon of
    a frame near it in its direction (the weapon briefly behind the body)."""
    held = [any(touches_hand(f, m) for m in c) for f, c in zip(anim.frames, candidates)]

    def centre(i, m):
        f = anim.frames[i]
        return (sum(x for x, _ in m) / len(m) + f.ox, sum(y for _, y in m) / len(m) + f.oy)

    out = []
    for i, c in enumerate(candidates):
        if held[i] or not c:
            out.append(c)
            continue
        d, per = anim.direction(i), anim.per_direction
        near = [centre(j, m) for j in range(max(d * per, i - NEIGHBOURS), min((d + 1) * per, i + NEIGHBOURS + 1))
                if j != i and held[j] for m in candidates[j] if touches_hand(anim.frames[j], m)]
        out.append([m for m in c if any(math.hypot(cx - hx, cy - hy) <= LOOSE_REACH
                                        for cx, cy in [centre(i, m)] for hx, hy in near)])
    return out


def follow_the_hand(anim, candidates, masks, placements):
    """Within a direction the hand moves little from frame to frame: of the
    grey groups of each frame (the gun, but also greys of the body near the
    other hand) the chain through the frames is taken that has the most
    weapon pixels less JUMP_COST per pixel the hand point jumps beyond
    FREE_MOVE between frames (in the frames' common anchor)."""
    per = anim.per_direction
    for d in range(len(anim.frames) // per):
        idx = list(range(d * per, (d + 1) * per))
        pl = {i: [Placement(anim.frames[i], m) for m in candidates[i]] for i in idx}

        def anchor(i, q):
            return q.gx + anim.frames[i].ox, q.gy + anim.frames[i].oy

        best = {}            # (frame, candidate) -> (score, previous candidate)
        prev = None
        for i in idx:
            for c, q in enumerate(pl[i]):
                gain = len(candidates[i][c])
                if prev is None or not pl[prev]:
                    best[(i, c)] = (gain, None)
                    continue
                ax, ay = anchor(i, q)
                options = []
                for pc, pq in enumerate(pl[prev]):
                    px_, py_ = anchor(prev, pq)
                    jump = max(0.0, math.hypot(ax - px_, ay - py_) - FREE_MOVE)
                    options.append((best[(prev, pc)][0] - JUMP_COST * jump, pc))
                score, pc = max(options)
                best[(i, c)] = (score + gain, pc)
            prev = i
        # back from the last frame; a frame without candidates starts a new chain
        c = None
        for i in reversed(idx):
            if not pl[i]:
                c = None
                continue
            if c is None:
                c = max(range(len(pl[i])), key=lambda k: best[(i, k)][0])
            masks[i], placements[i] = candidates[i][c], pl[i][c]
            c = best[(i, c)][1]


def same_muzzle_side(anim, placements):
    """Within a direction the muzzle points the same way: a frame whose
    weapon is near the body (towards or away from the viewer) may have taken
    the wrong end; it is turned to agree with the direction's other frames."""
    for d in range(len(anim.frames) // anim.per_direction):
        frames = [p for p in placements[d * anim.per_direction:(d + 1) * anim.per_direction] if p]
        for _ in range(2):
            sx = sum(p.ux for p in frames)
            sy = sum(p.uy for p in frames)
            for p in frames:
                if p.ux * sx + p.uy * sy < 0:
                    p.point_to(-p.ux, -p.uy)


def smooth_angles(anim, placements):
    """A weapon turned far from its neighbours (a few greys of a small gun
    give a wrong axis) takes their mean direction."""
    turns = []
    for i, p in enumerate(placements):
        near = neighbours(anim, placements, i)
        if not p or len(near) < 2:
            continue
        sx = sum(q.ux for _, q in near)
        sy = sum(q.uy for _, q in near)
        n = math.hypot(sx, sy)
        if n < 1e-6:
            continue
        sx, sy = sx / n, sy / n
        if math.degrees(math.acos(max(-1.0, min(1.0, p.ux * sx + p.uy * sy)))) > ANGLE_JUMP:
            turns.append((p, sx, sy))
    for p, sx, sy in turns:
        p.point_to(sx, sy)


def level_weapons(anim, placements, level, steady):
    """The aimed weapon nearer the path of the bullets and calmer: of the
    frames of a direction where the weapon points within AIM_RANGE of the
    direction's bullet path on the screen (BULLET_PATH; the aiming frames, not
    the arm hanging) the mean angle M moves by `level` (0-1) towards the path
    and each frame's own turn from M is cut by `steady` (0-1), about the hand
    point (`level` may be a dict: direction -> level, None -> the others'); a frame between the first and the last aiming frame pointing
    further away gets M."""
    per = anim.per_direction
    for d in range(len(anim.frames) // per):
        lv = level.get(d % 8, level.get(None, 0.0)) if isinstance(level, dict) else level
        if not lv and not steady:
            continue
        bx, by = BULLET_PATH[d % 8]
        path = math.atan2(by, bx)
        frames = [(p, math.atan2(p.uy, p.ux)) for p in placements[d * per:(d + 1) * per] if p]
        near = [abs(turn(a - path)) <= math.radians(AIM_RANGE) for _, a in frames]
        if not any(near):
            continue
        first, last = near.index(True), len(near) - 1 - near[::-1].index(True)
        aim = [(p, a) for (p, a), n in zip(frames, near) if n]
        mean = path + math.atan2(sum(math.sin(a - path) for _, a in aim), sum(math.cos(a - path) for _, a in aim))
        target = path + turn(mean - path) * (1 - lv)
        for (p, a), n in zip(frames[first:last + 1], near[first:last + 1]):
            # a frame between the aiming ones but far from the path took a wrong axis: the mean
            b = target + (turn(a - mean) * (1 - steady) if n else 0.0)
            p.point_to(math.cos(b), math.sin(b))


def turn(a):
    """An angle (radians) as -pi..pi."""
    return math.atan2(math.sin(a), math.cos(a))


def redraw_frame(f, mask, place, view, k, behind):
    """The frame with the old weapon erased and the new one drawn; the canvas
    grows where the new weapon sticks out."""
    px = erase(f, mask)
    corners = [place.to_screen(view, k, x, y) for x in (0, view.w) for y in (0, view.h)]
    left = max(0, -math.floor(min(c[0] for c in corners)))
    top = max(0, -math.floor(min(c[1] for c in corners)))
    right = max(0, math.ceil(max(c[0] for c in corners)) - f.w)
    bottom = max(0, math.ceil(max(c[1] for c in corners)) - f.h)
    w, h = f.w + left + right, f.h + top + bottom
    rows = [[0] * w for _ in range(top)]
    rows += [[0] * left + r + [0] * right for r in px]
    rows += [[0] * w for _ in range(bottom)]
    old = {(x + left, y + top) for x, y in mask}

    shape = {}
    for y in range(h):
        for x in range(w):
            hits = []
            for ox, oy in ((0.25, 0.25), (0.75, 0.25), (0.25, 0.75), (0.75, 0.75)):
                c = view.sample(*place.to_picture(view, k, x - left + ox, y - top + oy))
                if c:
                    hits.append(c)
            if len(hits) >= 2:
                shape[(x, y)] = max(set(hits), key=hits.count)
    colours = {}
    for (x, y), c in shape.items():
        cur = rows[y][x]
        p = part(cur)
        if p in ('skin', 'hair'):
            continue                  # the hands hold it
        if behind and cur > 0 and (x, y) not in old and p != 'shadow':
            continue                  # behind the body: only where nothing else is
        colours[(x, y)] = c
    cf = ClassFrame(f.ox - left, f.oy - top, w, h, rows, colours, True)
    mx, my = place.to_screen(view, k, view.mx, view.my)
    cf.muzzle = (mx + left, my + top)
    return cf


def redraw(anim, weapon, behind=(), level=LEVEL, steady=STEADY, bare=()):
    """Every frame of the animation with the new weapon; returns (frames,
    warnings). bare: frames within each direction (0-based) that show no
    weapon (the greys there are the body's): copied as they are."""
    masks, placements, candidates, warnings = [], [], [], []
    for i, f in enumerate(anim.frames):
        if i % anim.per_direction in bare:
            candidates.append([])
            continue
        candidates.append([m for m in find_weapons(f) if len(m) >= MIN_WEAPON_PIXELS])
    candidates = held_weapons(anim, candidates)
    for f, c in zip(anim.frames, candidates):
        masks.append(c[0] if c else set())
        placements.append(Placement(f, c[0]) if c else None)
    follow_the_hand(anim, candidates, masks, placements)
    trim_outliers(anim, masks, placements)
    same_muzzle_side(anim, placements)
    smooth_angles(anim, placements)
    level_weapons(anim, placements, level, steady)
    k = foreshortening(anim, placements)
    out = []
    for i, (f, m, p) in enumerate(zip(anim.frames, masks, placements)):
        d = anim.direction(i)
        if p is None:
            if i % anim.per_direction not in bare:
                warnings.append(f'frame {i} (direction {d}): no weapon found, copied as it is')
            out.append(ClassFrame(f.ox, f.oy, f.w, f.h, [r[:] for r in f.px], {}, False))
            continue
        out.append(redraw_frame(f, m, p, weapon.view(d), k[d], d in behind))
        out[-1].old_weapon = m
    return out, warnings


# ---------------------------------------------------------------------------
# output

def frame_rgba(cf, palette):
    """(RGBA image, mask bytes) of one result frame: the weapon in its own
    colours, the character's replaceable colours (CHARACTER_PALETTE_RANGES)
    in the mask, the shadow as SHADOW_RGBA."""
    in_range = [any(a <= i <= b for a, b in sti.CHARACTER_PALETTE_RANGES) for i in range(256)]
    img = Image.new('RGBA', (cf.w, cf.h), (0, 0, 0, 0))
    mask = bytearray(cf.w * cf.h)
    for y in range(cf.h):
        for x in range(cf.w):
            c = cf.colours.get((x, y))
            if c:
                img.putpixel((x, y), c + (255,))
                continue
            v = cf.px[y][x]
            if v == 0:
                continue
            if v == SHADOW:
                img.putpixel((x, y), SHADOW_RGBA)
                continue
            img.putpixel((x, y), tuple(palette[v]) + (255,))
            if in_range[v]:
                mask[y * cf.w + x] = v
    return img, mask


def write_class_file(path, frames, palette, per_direction, max_width=1024):
    """<path> (full colour PNG sheet, one row per direction), its colour mask
    and <path>.json with the frames and the "animation" section, as
    sti_tool.py png-sheet --mask lays them out."""
    places, sw, sh = sti.sheet_layout([(f.w, f.h) for f in frames], max_width, per_direction)
    sheet = Image.new('RGBA', (sw, sh), (0, 0, 0, 0))
    mask = Image.new('P', (sw, sh), 0)
    for cf, (fx, fy) in zip(frames, places):
        img, m = frame_rgba(cf, palette)
        sheet.paste(img, (fx, fy))
        mask.paste(Image.frombytes('P', (cf.w, cf.h), bytes(m)), (fx, fy))
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    sheet.save(path, 'PNG')
    pal = [c for rgb in palette[:256] for c in rgb]
    mask.putpalette(pal + [0] * (768 - len(pal)))
    mask_path = sti.colour_mask_path(path)
    mask.save(mask_path, 'PNG', transparency=0)
    json_path = str(path) + '.json'
    sti.write_sheet_metadata(json_path, [{'x': fx, 'y': fy, 'w': f.w, 'h': f.h, 'offsetX': f.ox, 'offsetY': f.oy}
                                         for f, (fx, fy) in zip(frames, places)], 0, per_direction)
    return mask_path, json_path


def muzzle_path(path):
    """<name>.muzzle.json for the graphic <name>.png / <name>.sti
    (docs/bullet-muzzle-start-plan.md)."""
    path = str(path)
    stem = path[:-4] if path.lower().endswith(('.png', '.sti')) else path
    return stem + '.muzzle.json'


def write_muzzle_file(path, frames, per_direction):
    """<name>.muzzle.json for the graphic path: the muzzle pixel of every
    frame relative to the frame's anchor, null for a frame without a weapon;
    returns its path."""
    out = muzzle_path(path)
    points = [f.muzzle_from_anchor() for f in frames]
    with open(out, 'w', encoding='utf-8') as fh:
        fh.write('{\n')
        fh.write(f'  "framesPerDirection": {int(per_direction)},\n')
        fh.write('  "muzzle": [\n')
        rows = []
        for d in range(0, len(points), per_direction):
            rows.append('    ' + ', '.join(json.dumps(p) for p in points[d:d + per_direction]))
        fh.write(',\n'.join(rows))
        fh.write('\n  ]\n}\n')
    return out


def class_file_name(classes_json, class_name, base):
    """The class file of base ("anims/s_merc/s_n_shot.sti") in class_name of
    weapon-class-animations.json, as a .png path; WeaponError if it has none."""
    with open(classes_json, encoding='utf-8') as fh:
        classes = json.load(fh)
    norm = base.replace(chr(92), '/').lower()
    for c in classes:
        if c['name'] != class_name:
            continue
        for b, f in c.get('files', {}).items():
            if b.replace(chr(92), '/').lower() == norm:
                return f[:-4] + '.png' if f.lower().endswith('.sti') else f
        raise WeaponError(f'class {class_name} has no file for {base} in {classes_json}')
    raise WeaponError(f'no class {class_name} in {classes_json}')
