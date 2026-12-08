"""Weapon class files (docs/weapon-class-animations-plan.md, stage 2): one base
animation file of a soldier with one weapon drawn in instead of the original
one, written as the full colour PNG the game loads in place of the class STI
(<name>.png + <name>.mask.png + <name>.png.json, see docs/png-images.md).

The weapon is a picture (side view, muzzle to the right, at game scale) with
the point where the hand holds it; see README.md for the format.
"""
import copy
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
from weapon import GUN_CORE, LIGHT_CORE, OUTLINE as OUTLINE_INDEX, N8, SHADOW, axis, erase, grip, part, touches_hand, touches_skin, weapon_candidates, weapon_mask  # noqa: E402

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
MIN_PISTOL = 6                    # split_two(): each of two weapons cut from one group has this many pixels
SECOND_GROUP = 0.4                # split_two(): a second held group this big against the first is the other weapon
BODY_SHARE = 0.75                 # on_the_body(): this share of the pixels around a grey group is clothes,
EMPTY_SHARE = 0.15                # and less than this share empty: the belt, not a weapon
LOOSE_REACH = 6                   # held_weapons(): a grey group not in the hand kept this near a held one
TWO_SCALE = 0.75                  # redraw(two=True): the weapons drawn at this size (two guns at once look smaller)
FLASH = set(range(1, 11))         # palette indices of the muzzle flash drawn in the frames (the yellow ramp)
GREY_FLASH = 190                  # grey_flashes(): the light grey some directions draw the flash in (m_dblsht 7, f_dblsht 6)
FLASH_COLOUR = 9                  # grey_flashes(): the flash index a grey flash gets
FLASH_MIN = 3                     # shot_frames(): a flash has at least this many pixels (fewer: a yellow detail of the body)
FADE = 0.5                        # pair_frames(): the second pair frame keeps the flash this near its muzzle (share)
PAIR_FRAMES = 2                   # pair_frames(): frames added per direction
AGAINST_SHOT = 0.3                # same_muzzle_side(): weapons pointing this clearly against the shot are turned
FILL_GAP = 3                      # fill_gaps(): a frame without a weapon this many frames from ones with it
SPECK = 6                         # fill_gaps(): a detached grey/outline speck of at most this many pixels is erased
HIDDEN_SHARE = 0.6                # hidden_weapons(): a weapon under this share of its direction's median length shows only its tip
HIDDEN_JUMP = 6                   # hidden_weapons(): a hand point this far from the frames around it took other greys
HIDDEN_RUN = 3                    # hidden_weapons(): up to this many such frames in a row are dropped
ANGLE_JUMP = 60                   # a weapon turned this many degrees from its neighbours': theirs taken


def find_weapon(f):
    """The old weapon's pixels: the grey group held in the hand."""
    return weapon_mask(f, at_hand=True, line_reach=LINE_REACH)


BLACK_MIN = 12                    # black_weapons(): pixels of a weapon drawn in the outline index only
BLACK_LONG = 8                    # black_weapons(): its length at least
BLACK_GREY = 0.25                 # black_weapons(): greys under this share of its pixels


def black_weapons(f):
    """Weapons drawn mostly in the outline index (203), with few greys (the
    rifle held at the eyes in some directions of s_r_swat): groups of
    outline and grey pixels where the greys are under BLACK_GREY of them, at
    least BLACK_MIN pixels and BLACK_LONG long, touching the skin (held)."""
    seen, out = set(), []
    for y in range(f.h):
        for x in range(f.w):
            if f.px[y][x] != OUTLINE_INDEX or (x, y) in seen:
                continue
            group, todo = [], [(x, y)]
            seen.add((x, y))
            while todo:
                cx, cy = todo.pop()
                group.append((cx, cy))
                for dx, dy in N8:
                    nx, ny = cx + dx, cy + dy
                    if (0 <= nx < f.w and 0 <= ny < f.h and (nx, ny) not in seen
                            and (f.px[ny][nx] == OUTLINE_INDEX or f.px[ny][nx] in GUN_CORE)):
                        seen.add((nx, ny)); todo.append((nx, ny))
            greys = sum(1 for gx, gy in group if f.px[gy][gx] in GUN_CORE)
            xs, ys = [p[0] for p in group], [p[1] for p in group]
            if (greys < BLACK_GREY * len(group) and len(group) >= BLACK_MIN
                    and max(max(xs) - min(xs), max(ys) - min(ys)) + 1 >= BLACK_LONG and touches_skin(f, group)):
                out.append(set(group))
    return out


def find_weapons(f, two=False, hair=False, black=False):
    """The possible old weapons of a frame, the most likely first; two: two
    pistols (the dual shot files): their light greys count too, and grey blobs
    lying on the clothes (the belt) are left out before grouping, so a belt
    near a hand does not join its pistol."""
    if two:
        return weapon_candidates(f, at_hand=True, line_reach=LINE_REACH, core=LIGHT_CORE, drop=on_the_body, hair=hair)
    found = weapon_candidates(f, at_hand=True, line_reach=LINE_REACH, hair=hair)
    if black:
        # black: a weapon drawn in black only, bigger than the greys found
        blacks = sorted(black_weapons(f), key=len, reverse=True)
        found = blacks + found if blacks and (not found or len(blacks[0]) > len(found[0])) else found + blacks
    return found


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

    def scaled(self, k):
        """The same picture drawn k times as big."""
        v = object.__new__(WeaponView)
        v.__dict__.update(self.__dict__)
        v.scale = self.scale * k
        return v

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
        self.muzzles = []            # two weapons: the muzzle of each, as redraw()'s tracks (None: not in the frame)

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


def on_the_body(f, m):
    """A grey group lying on the clothes (the belt): of the pixels around it
    at least BODY_SHARE vest, pants or boots and under EMPTY_SHARE empty; a
    held weapon has the background or the hand around it."""
    around = [part(f.px[y + dy][x + dx]) if 0 <= x + dx < f.w and 0 <= y + dy < f.h else None
              for x, y in m for dx, dy in N8 if (x + dx, y + dy) not in m]
    if not around:
        return False
    body = sum(p in ('vest', 'pants', 'boots') for p in around) / len(around)
    empty = sum(p is None for p in around) / len(around)
    return body >= BODY_SHARE and empty < EMPTY_SHARE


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


def same_muzzle_side(anim, placements, to_shot=False):
    """Within a direction the muzzle points the same way: a frame whose
    weapon is near the body (towards or away from the viewer) may have taken
    the wrong end; it is turned to agree with the direction's other frames.
    to_shot: when the direction's weapons point clearly against its shot (their mean
    cosine to it below -AGAINST_SHOT
    BULLET_PATH: a long gun held across the body, its muzzle nearer the body
    than its stock), all of them are turned round."""
    for d in range(len(anim.frames) // anim.per_direction):
        frames = [p for p in placements[d * anim.per_direction:(d + 1) * anim.per_direction] if p]
        for _ in range(2):
            sx = sum(p.ux for p in frames)
            sy = sum(p.uy for p in frames)
            for p in frames:
                if p.ux * sx + p.uy * sy < 0:
                    p.point_to(-p.ux, -p.uy)
        bx, by = BULLET_PATH[d % 8]
        n = math.hypot(bx, by)
        if to_shot and frames and sum(p.ux * bx + p.uy * by for p in frames) / (n * len(frames)) < -AGAINST_SHOT:
            for p in frames:
                p.point_to(-p.ux, -p.uy)


def smooth_angles(anim, placements):
    """A weapon turned far from its neighbours (a few greys of a small gun
    give a wrong axis) takes their mean direction."""
    turns = []
    for i, p in enumerate(placements):
        near = neighbours(anim, placements, i)
        if not p or len(near) < 2 or getattr(p, 'raised', False):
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
        frames = [(p, math.atan2(p.uy, p.ux)) for p in placements[d * per:(d + 1) * per]
                  if p and not getattr(p, 'raised', False)]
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
    return redraw_frame_weapons(f, [(mask, place, view, k)], behind)


def redraw_frame_weapons(f, weapons, behind):
    """redraw_frame() for several weapons (mask, placement, view,
    foreshortening): all old ones erased, the new ones drawn in turn; the
    muzzle is the middle of the new muzzles."""
    old_all = set().union(*(m for m, _, _, _ in weapons))
    px = erase(f, old_all)
    corners = [p.to_screen(v, k, x, y) for _, p, v, k in weapons for x in (0, v.w) for y in (0, v.h)]
    left = max(0, -math.floor(min(c[0] for c in corners)))
    top = max(0, -math.floor(min(c[1] for c in corners)))
    right = max(0, math.ceil(max(c[0] for c in corners)) - f.w)
    bottom = max(0, math.ceil(max(c[1] for c in corners)) - f.h)
    w, h = f.w + left + right, f.h + top + bottom
    rows = [[0] * w for _ in range(top)]
    rows += [[0] * left + r + [0] * right for r in px]
    rows += [[0] * w for _ in range(bottom)]
    old = {(x + left, y + top) for x, y in old_all}

    colours = {}
    muzzles = []
    for _, place, view, k in weapons:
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
        for (x, y), c in shape.items():
            cur = rows[y][x]
            p = part(cur)
            if p in ('skin', 'hair'):
                continue                  # the hands hold it
            if behind and cur > 0 and (x, y) not in old and p != 'shadow':
                continue                  # behind the body: only where nothing else is
            colours[(x, y)] = c
        mx, my = place.to_screen(view, k, view.mx, view.my)
        muzzles.append((mx + left, my + top))
    cf = ClassFrame(f.ox - left, f.oy - top, w, h, rows, colours, True)
    cf.muzzles = muzzles
    cf.muzzle = middle(muzzles)
    return cf


def middle(points):
    """The middle of the points (x, y); None if there are none."""
    points = [q for q in points if q is not None]
    if not points:
        return None
    return sum(x for x, _ in points) / len(points), sum(y for _, y in points) / len(points)


def two_lines(pts, seeds):
    """Two weapons in one grey group: pixels given to the nearer of two lines
    (each weapon a short straight piece), refitted until nothing changes;
    starts from each seed split, keeps the one with the least squared
    distance. Returns (a, b) or None."""
    best = None
    for a, b in seeds:
        a, b = set(a), set(b)
        for _ in range(12):
            if len(a) < 2 or len(b) < 2:
                break
            lines = []
            for m in (a, b):
                (cx, cy), (ux, uy), _, _ = axis(m)
                lines.append((cx, cy, -uy, ux))

            def dist(p, ln):
                return abs((p[0] - ln[0]) * ln[2] + (p[1] - ln[1]) * ln[3])
            na = {p for p in pts if dist(p, lines[0]) <= dist(p, lines[1])}
            nb = set(pts) - na
            if na == a:
                break
            a, b = na, nb
        if len(a) < MIN_WEAPON_PIXELS or len(b) < MIN_WEAPON_PIXELS:
            continue
        err = 0.0
        for m in (a, b):
            (cx, cy), (ux, uy), _, _ = axis(m)
            err += sum(((x - cx) * -uy + (y - cy) * ux) ** 2 for x, y in m)
        if best is None or err < best[0]:
            best = (err, a, b)
    return best[1:] if best else None


def side_by_side(anim, i, m):
    """Two guns that touch no pixel of each other but lie within the
    grouping gap (two pistols one above the other): the two biggest
    connected pieces of the group, each at least MIN_PISTOL, lying further
    apart across the direction's shot (BULLET_PATH) than along it (not one
    gun cut by a hand); the other pieces go to the nearer one. None if not."""
    seen, parts = set(), []
    for p in sorted(m):
        if p in seen:
            continue
        part_, todo = set(), [p]
        seen.add(p)
        while todo:
            x, y = todo.pop()
            part_.add((x, y))
            for dx, dy in N8:
                n = (x + dx, y + dy)
                if n in m and n not in seen:
                    seen.add(n)
                    todo.append(n)
        parts.append(part_)
    parts.sort(key=len, reverse=True)
    if len(parts) < 2 or len(parts[1]) < MIN_PISTOL:
        return None
    a, b = set(parts[0]), set(parts[1])
    bx, by = BULLET_PATH[anim.direction(i) % 8]
    n = math.hypot(bx, by)
    bx, by = bx / n, by / n
    (ax_, ay_), (cx_, cy_) = [(sum(x for x, _ in q) / len(q), sum(y for _, y in q) / len(q)) for q in (a, b)]
    dx, dy = cx_ - ax_, cy_ - ay_
    if abs(dx * -by + dy * bx) <= abs(dx * bx + dy * by):
        return None
    for q in parts[2:]:
        da = min(math.hypot(x1 - x2, y1 - y2) for x1, y1 in q for x2, y2 in a)
        db = min(math.hypot(x1 - x2, y1 - y2) for x1, y1 in q for x2, y2 in b)
        (a if da <= db else b).update(q)
    return a, b


def split_two(anim, i, groups):
    """Two weapons, one in each hand, of frame i: the two biggest held grey
    groups, or the one group cut in two lines (two_lines(): two pistols close
    together join into one group); ordered across the direction's shot
    (BULLET_PATH), so each track keeps the same hand. One group too small to
    cut is both (one weapon seen, the other hidden)."""
    if not groups:
        return None
    if len(groups) >= 2 and len(groups[1]) >= SECOND_GROUP * len(groups[0]):
        a, b = groups[0], groups[1]
    else:
        a = b = groups[0]
        apart = side_by_side(anim, i, a)
        if apart:
            a, b = apart
        elif len(a) >= 2 * MIN_PISTOL:
            (cx, cy), (ux, uy), _, _ = axis(a)
            seeds = []
            for vx, vy in ((-uy, ux), (ux, uy)):
                vals = sorted((x - cx) * vx + (y - cy) * vy for x, y in a)
                mid = vals[len(vals) // 2]
                lo = {(x, y) for x, y in a if (x - cx) * vx + (y - cy) * vy < mid}
                seeds.append((lo, a - lo))
            two = two_lines(a, seeds)
            if two and min(len(two[0]), len(two[1])) >= MIN_PISTOL:
                a, b = two
    bx, by = BULLET_PATH[anim.direction(i) % 8]
    nx, ny = -by, bx

    def key(m):
        return sum(x * nx + y * ny for x, y in m) / len(m)
    return (a, b) if key(a) <= key(b) else (b, a)


def fill_gaps(anim, masks, placements, bare=()):
    """A frame without a weapon held in the hand (none found: the old gun
    hidden by the body; or one touching only the hair: a long gun raised by
    the head) between two frames with one in the hand (at most FILL_GAP
    frames away on each side, in its direction; not a bare frame) gets a
    weapon placed between theirs: the hand point, the direction and the
    length in between. Its old weapon, if any, is still erased."""
    per = anim.per_direction
    found = [p is not None and bool(m) and touches_skin(f, m)
             for f, m, p in zip(anim.frames, masks, placements)]
    for i, p in enumerate(placements):
        if found[i] or i % per in bare:
            continue
        d = anim.direction(i)
        before = [j for j in range(i - 1, max(d * per, i - FILL_GAP) - 1, -1) if found[j]]
        after = [j for j in range(i + 1, min((d + 1) * per, i + FILL_GAP + 1)) if found[j]]
        if not before or not after:
            continue
        placements[i] = between(anim, placements, i, before[0], after[0])


def head_point(f):
    """The middle of the hair in the frame's anchor, None if no hair."""
    hair = [(x, y) for y in range(f.h) for x in range(f.w) if part(f.px[y][x]) == 'hair']
    if not hair:
        return None
    return (sum(x for x, _ in hair) / len(hair) + 0.5 + f.ox, sum(y for _, y in hair) / len(hair) + 0.5 + f.oy)


def between(anim, placements, i, a, b, head=False, t=None):
    """A placement for frame i between those of frames a < i < b of its
    direction: the hand point, the direction and the length in between (the
    hand point in the frames' common anchor; head: relative to the head, so
    the weapon moves with it). t: the share of the way from a to b (None:
    from the frame numbers)."""
    if t is None:
        t = (i - a) / (b - a)
    pa, pb, f = placements[a], placements[b], anim.frames[i]
    fa, fb = anim.frames[a], anim.frames[b]
    q = copy.copy(pa)
    ax, ay = pa.gx + fa.ox, pa.gy + fa.oy
    bx, by = pb.gx + fb.ox, pb.gy + fb.oy
    hs = [head_point(g) for g in (fa, fb, f)] if head else [None]
    if all(hs):
        (hax, hay), (hbx, hby), (hx, hy) = hs
        ax, ay, bx, by = ax - hax + hx, ay - hay + hy, bx - hbx + hx, by - hby + hy
    q.gx, q.gy = ax + (bx - ax) * t - f.ox, ay + (by - ay) * t - f.oy
    ux, uy = pa.ux * (1 - t) + pb.ux * t, pa.uy * (1 - t) + pb.uy * t
    n = math.hypot(ux, uy)
    q.point_to(*((ux / n, uy / n) if n > 1e-6 else (pa.ux, pa.uy)))
    q.length = pa.length + (pb.length - pa.length) * t
    return q


def hidden_weapons(anim, masks, placements, bare=(), rows=()):
    """A long gun mostly hidden by the head (the back turned, the gun at the
    eyes in front of the body, s_r_swat row 7): within each of the given rows
    (directions 0-7 of the file) a frame whose
    hand point lies over HIDDEN_JUMP from those of the frames with a weapon
    just before and after it (which lie within HIDDEN_JUMP of each other)
    took other greys (the vest, the belt): they are kept, no weapon there;
    the same for a run of up to HIDDEN_RUN such frames (s_r_walk row 0: two
    frames took the belt while the rifle stood behind the head). Then every
    frame without a whole weapon (none, or one under HIDDEN_SHARE of the
    direction's median length: only its tip shows) between two frames with
    one gets a weapon placed between theirs, moving with the head (between()).
    The tip it had is still erased. The frames of a row are a loop (the last
    one is followed by the first): the frames around one are looked for
    across the end too."""
    per = anim.per_direction
    med = median_lengths(anim, placements)

    def at(i):
        p, f = placements[i], anim.frames[i]
        return p.gx + f.ox, p.gy + f.oy

    for d in range(len(anim.frames) // per):
        if d % 8 not in rows:
            continue
        idx = [i for i in range(d * per, (d + 1) * per) if placements[i] and i % per not in bare]
        jumps = []
        for run in range(1, HIDDEN_RUN + 1):
            for n in range(len(idx) if len(idx) > run + 1 else 0):
                part = [idx[(n + r) % len(idx)] for r in range(run)]
                if any(i in jumps for i in part):
                    continue
                a, b = at(idx[n - 1]), at(idx[(n + run) % len(idx)])
                if (all(math.dist(at(i), a) > HIDDEN_JUMP and math.dist(at(i), b) > HIDDEN_JUMP for i in part)
                        and math.dist(a, b) <= HIDDEN_JUMP):
                    jumps.extend(part)
        for i in jumps:
            masks[i], placements[i] = set(), None
    whole = [p is not None and bool(m) and touches_skin(f, m) and p.length >= HIDDEN_SHARE * med[anim.direction(i)]
             for i, (f, m, p) in enumerate(zip(anim.frames, masks, placements))]
    for i in range(len(anim.frames)):
        d = anim.direction(i)
        if whole[i] or i % per in bare or d % 8 not in rows:
            continue
        k, first = i % per, d * per
        back = next((s for s in range(1, per) if whole[first + (k - s) % per]), None)
        ahead = next((s for s in range(1, per) if whole[first + (k + s) % per]), None)
        if back and ahead:
            placements[i] = between(anim, placements, i, first + (k - back) % per, first + (k + ahead) % per,
                                    head=True, t=back / (back + ahead))


def specks(f, removed=frozenset()):
    """Small groups of grey or outline pixels (at most SPECK) touching no
    other pixel once the removed ones are gone, and touching a removed one
    (none removed: any such group): what is left of an old gun, e.g. the
    outline of its tip."""
    seen, out = set(removed), set()
    for y in range(f.h):
        for x in range(f.w):
            if not f.px[y][x] or (x, y) in seen:
                continue
            group, todo = [], [(x, y)]
            seen.add((x, y))
            while todo:
                cx, cy = todo.pop()
                group.append((cx, cy))
                for dx, dy in N8:
                    nx, ny = cx + dx, cy + dy
                    if 0 <= nx < f.w and 0 <= ny < f.h and f.px[ny][nx] and (nx, ny) not in seen:
                        seen.add((nx, ny)); todo.append((nx, ny))
            if len(group) <= SPECK and all(197 <= f.px[gy][gx] <= 203 for gx, gy in group) and (
                    not removed or any((gx + dx, gy + dy) in removed for gx, gy in group for dx, dy in N8)):
                out.update(group)
    return out


def one_angle(anim, placements, rows=()):
    """Within each of the given rows (directions 0-7 of the file) every
    weapon takes the median direction of the row's weapons (a breathing
    animation barely moves, but a long gun mostly hidden by the body gives a
    different axis in each frame: sw_r_std rows 3 and 4). Raised weapons keep
    their own direction."""
    per = anim.per_direction
    for d in range(len(anim.frames) // per):
        if d % 8 not in rows:
            continue
        ps = [p for p in placements[d * per:(d + 1) * per] if p and not getattr(p, 'raised', False)]
        if not ps:
            continue
        mx, my = sum(p.ux for p in ps), sum(p.uy for p in ps)
        base = math.atan2(my, mx)
        deltas = sorted((math.atan2(p.uy, p.ux) - base + math.pi) % (2 * math.pi) - math.pi for p in ps)
        a = base + deltas[len(deltas) // 2]
        for p in ps:
            p.point_to(math.cos(a), math.sin(a))


def place_weapon(anim, candidates, level, steady, to_shot=False, fill=False, bare=(), hair=False, hidden=(),
                 angle_rows=()):
    """The old weapon of every frame and its placement, through the frames:
    returns (masks, placements). hair: a weapon touching the hair but no skin
    is raised by the head (held up behind it): marked `raised`, it keeps its
    own direction (not smoothed, not levelled) and is drawn behind the body.
    hidden: rows (directions 0-7 of the file) where a weapon mostly hidden by
    the head is placed from the frames around it (hidden_weapons()).
    angle_rows: rows where every weapon takes the row's median direction
    (one_angle())."""
    masks = [c[0] if c else set() for c in candidates]
    placements = [Placement(f, c[0]) if c else None for f, c in zip(anim.frames, candidates)]
    follow_the_hand(anim, candidates, masks, placements)
    trim_outliers(anim, masks, placements)
    if hair:
        for f, m, p in zip(anim.frames, masks, placements):
            if p and m and not touches_skin(f, m) and touches_hand(f, m):
                p.raised = True
    if fill:
        fill_gaps(anim, masks, placements, bare)
    if hidden:
        hidden_weapons(anim, masks, placements, bare, hidden)
    if fill:
        for i, f in enumerate(anim.frames):
            if i % anim.per_direction in bare or placements[i] is None:
                continue
            masks[i] = set(masks[i]) | (specks(f, frozenset(masks[i])) if masks[i] else specks(f))
    same_muzzle_side(anim, placements, to_shot)
    smooth_angles(anim, placements)
    if angle_rows:
        one_angle(anim, placements, angle_rows)
    level_weapons(anim, placements, level, steady)
    return masks, placements


def redraw(anim, weapon, behind=(), level=LEVEL, steady=STEADY, bare=(), two=False, scale=None,
           pair=False, keep=False, to_shot=False, move_flash=False, length=None, other=None,
           hair=False, fill=False, black=False, hidden=(), angle_rows=()):
    """Every frame of the animation with the new weapon; returns (frames,
    warnings). bare: frames within each direction (0-based) that show no
    weapon (the greys there are the body's): copied as they are. two: a
    weapon in each hand (split_two()), each followed through the frames on
    its own, at TWO_SCALE; scale: the weapon's size times this (None: 1, with
    two TWO_SCALE). move_flash: a flash drawn in a frame (FLASH) moves from
    the old muzzle to the new one (one gun; with two always). With two the flash of each single-hand shot moves to the
    new muzzle of the firing gun and the muzzle points of those frames are
    the firing gun's (shot_frames()). keep: two guns found as with two, but
    nothing is redrawn (weapon may be None): the frames stay as they are.
    pair: PAIR_FRAMES frames added per direction after the base ones, both
    guns firing (pair_frames()); WeaponError if the file has no single-hand
    shots to take the flashes from. to_shot: a direction whose weapons point
    clearly against its shot is turned round (long guns, same_muzzle_side()).
    length: {row: factor} the weapon's length on the screen in that row
    (direction) times the factor (a long gun pointing at the viewer).
    other: (weapon, frames) another picture of the weapon drawn in those
    frames within each direction (0-based), e.g. the bipod down while lying.
    hair: a grey group touching the hair counts as held (a long gun raised by
    the head); fill: a frame without a weapon between frames with one gets
    one placed between theirs (fill_gaps()); black: a weapon drawn in black
    only (black_weapons()) is found too; hidden: rows (directions 0-7 of the
    file) where a weapon mostly hidden by the head is placed from the frames
    around it (hidden_weapons()); angle_rows: rows where every weapon takes
    the row's median direction (one_angle())."""
    if keep:
        two = True
    if two:
        grey_flashes(anim)
    if scale is None:
        scale = TWO_SCALE if two else 1.0
    candidates, warnings = [], []
    for i, f in enumerate(anim.frames):
        if i % anim.per_direction in bare:
            candidates.append([])
            continue
        candidates.append([m for m in find_weapons(f, two, hair, black) if len(m) >= MIN_WEAPON_PIXELS
                           and not (two and on_the_body(f, m))])
    candidates = held_weapons(anim, candidates)
    if two:
        pairs = [split_two(anim, i, c) for i, c in enumerate(candidates)]
        tracks = [place_weapon(anim, [[pr[t]] if pr else [] for pr in pairs], level, steady, to_shot, fill, bare, hair, hidden, angle_rows) for t in (0, 1)]
    else:
        tracks = [place_weapon(anim, candidates, level, steady, to_shot, fill, bare, hair, hidden, angle_rows)]
    ks = [foreshortening(anim, pl) for _, pl in tracks]
    for k in ks:
        for d in k:
            k[d] *= (length or {}).get(d % 8, 1.0)
    out = []
    for i, f in enumerate(anim.frames):
        d = anim.direction(i)
        on = [t for t, (_, pl) in enumerate(tracks) if pl[i]]
        if not on:
            if i % anim.per_direction not in bare:
                warnings.append(f'frame {i} (direction {d}): no weapon found, copied as it is')
            out.append(ClassFrame(f.ox, f.oy, f.w, f.h, [r[:] for r in f.px], {}, False))
            continue
        if keep:
            cf = ClassFrame(f.ox, f.oy, f.w, f.h, [r[:] for r in f.px], {}, True)
            cf.muzzles = [far_end(tracks[t][0][i], tracks[t][1][i]) if t in on and tracks[t][0][i] else None for t in range(len(tracks))]
            cf.muzzle = middle(cf.muzzles)
            out.append(cf)
            continue
        wp = other[0] if other and i % anim.per_direction in other[1] else weapon
        view = wp.view(d) if scale == 1.0 else wp.view(d).scaled(scale)
        items = [(tracks[t][0][i], tracks[t][1][i], view, ks[t][d]) for t in on]
        cf = redraw_frame_weapons(f, items, d in behind or any(getattr(p, 'raised', False) for _, p, _, _ in items))
        got = dict(zip(on, cf.muzzles))
        cf.muzzles = [got.get(t) for t in range(len(tracks))]
        cf.old_weapon = set().union(*(m for m, _, _, _ in items))
        out.append(cf)
    if two:
        shots = shot_frames(anim)
        if shots:
            hands = [hand_tracks(anim, tracks, d, shots[0]) for d in range(len(anim.frames) // anim.per_direction)]
            single_shots(anim, tracks, out, shots, hands, keep)
        if pair:
            if not shots:
                raise WeaponError('--pair-frames: the file has no right-hand and left-hand shot (frames with the flash)')
            out = pair_frames(anim, tracks, out, shots, hands, keep)
    else:
        if pair:
            raise WeaponError('pair frames need two guns (--two or --keep-weapon)')
        for i, cf in enumerate(out):      # a flash drawn in the frame leaves the new muzzle
            src = flash_source(anim, tracks, i, 0) if move_flash and cf.found else None
            if src:
                clear_flash(cf)
                put_flash(cf, src, cf.muzzle, 1.0)
    return out, warnings


def far_end(mask, place):
    """The old weapon's muzzle in its frame: the pixel of the mask furthest
    along the placement's axis from the grip (pixel middle)."""
    x, y = max(mask, key=lambda q: (q[0] + 0.5 - place.gx) * place.ux + (q[1] + 0.5 - place.gy) * place.uy)
    return x + 0.5, y + 0.5


def flash_pixels(f):
    """{(x, y): index} of the muzzle flash (FLASH) drawn in a frame."""
    return {(x, y): v for y, r in enumerate(f.px) for x, v in enumerate(r) if v in FLASH}


def grey_flashes(anim):
    """In a direction whose shot frames (shot_frames() of the other
    directions) have no flash, a flash drawn in GREY_FLASH (light grey: the
    big male's direction 7, the female's direction 6 of the dual shot files)
    is recoloured FLASH_COLOUR in those frames, in place, so it is no weapon
    grey and moves like any flash. Returns the frames changed."""
    shots = shot_frames(anim)
    if not shots:
        return []
    per, changed = anim.per_direction, []
    for d in range(len(anim.frames) // per):
        for k in shots:
            f = anim.frames[d * per + k]
            grey = [(x, y) for y, r in enumerate(f.px) for x, v in enumerate(r) if v == GREY_FLASH]
            if len(flash_pixels(f)) < FLASH_MIN and len(grey) >= FLASH_MIN:
                for x, y in grey:
                    f.px[y][x] = FLASH_COLOUR
                changed.append(d * per + k)
    return changed


def shot_frames(anim):
    """(right, left): the frames within a direction (0-based) where the right
    hand and the left hand fire, the first and the second frame with the
    flash drawn (the dual shot files: the first hand fires first); None if
    the file has not exactly two such frames. A frame with fewer than
    FLASH_MIN flash pixels has none (a yellow pixel of the body: f_db_prn)."""
    per = anim.per_direction
    found = sorted({i % per for i, f in enumerate(anim.frames) if len(flash_pixels(f)) >= FLASH_MIN})
    return tuple(found) if len(found) == 2 else None


def hand_tracks(anim, tracks, d, right):
    """(right track, left track) of direction d: the right hand's gun is the
    one whose old muzzle is nearest the flash of the right-hand shot."""
    i = d * anim.per_direction + right
    flash = flash_pixels(anim.frames[i])
    ends = [far_end(ms[i], pl[i]) if pl[i] and ms[i] else None for ms, pl in tracks]
    if not flash or None in ends or len(ends) < 2:
        return 0, len(tracks) - 1
    fx = sum(x + 0.5 for x, _ in flash) / len(flash)
    fy = sum(y + 0.5 for _, y in flash) / len(flash)
    near = min(range(len(ends)), key=lambda t: math.hypot(ends[t][0] - fx, ends[t][1] - fy))
    return near, 1 - near


def single_shots(anim, tracks, out, shots, hands, keep):
    """The single-hand shots of the two-gun frames: the muzzle point of the
    shot frame and the one after it is the firing gun's (D5 of
    docs/dual-burst-simultaneous-plan.md); unless keep, the flash moves from
    the old gun's muzzle to the new gun's."""
    per = anim.per_direction
    for d, hand in enumerate(hands):
        for side, k in enumerate(shots):
            t = hand[side]
            i = d * per + k
            if not keep:
                src = flash_source(anim, tracks, i, t)
                if src:
                    clear_flash(out[i])
                    put_flash(out[i], src, out[i].muzzles[t], 1.0)
            for j in (i, i + 1):
                if j < (d + 1) * per and out[j].muzzles and out[j].muzzles[t] is not None:
                    out[j].muzzle = out[j].muzzles[t]


def flash_source(anim, tracks, i, t):
    """The flash of frame i fired by track t's gun: ({anchor point: index},
    its base as an anchor point: the flash pixel nearest the old gun, where
    it leaves the muzzle), None if there is none."""
    f = anim.frames[i]
    ms, pl = tracks[t]
    flash = flash_pixels(f)
    if not flash or not pl[i] or not ms[i]:
        return None
    bx, by = min(flash, key=lambda q: min(math.hypot(q[0] - x, q[1] - y) for x, y in ms[i]))
    return {(x + f.ox, y + f.oy): v for (x, y), v in flash.items()}, (bx + 0.5 + f.ox, by + 0.5 + f.oy)


def moved_base(anim, tracks, src, i, j, t):
    """keep: where the flash base of track t's gun fired in frame i lies when
    the gun is posed as in frame j (moved as the gun's pixels moved). Where
    only one gun was found in frame i or j (both tracks have the same pixels
    there: the other gun hidden or merged), its move says nothing about this
    gun: the base stays where it is."""
    (ms, _), fi, fj = tracks[t], anim.frames[i], anim.frames[j]
    if not ms[i] or not ms[j]:
        return None
    others = [o for n, (o, _) in enumerate(tracks) if n != t]
    if any(o[k] == ms[k] for o in others for k in (i, j)):
        return src[1]

    def centre(m, f):
        return sum(x for x, _ in m) / len(m) + f.ox, sum(y for _, y in m) / len(m) + f.oy
    (ax, ay), (bx, by) = centre(ms[i], fi), centre(ms[j], fj)
    return src[1][0] + bx - ax, src[1][1] + by - ay


def clear_flash(cf):
    """Removes the flash drawn in a result frame (the body behind it stays)."""
    m = {(x, y) for y, r in enumerate(cf.px) for x, v in enumerate(r) if v in FLASH}
    if m:
        cf.px = erase(cf, m)


def grow(cf, x0, y0, x1, y1):
    """Grows the canvas of a result frame to hold the local box x0..x1, y0..y1."""
    left, top = max(0, -x0), max(0, -y0)
    right, bottom = max(0, x1 + 1 - cf.w), max(0, y1 + 1 - cf.h)
    if not (left or top or right or bottom):
        return
    w = cf.w + left + right
    cf.px = [[0] * w for _ in range(top)] + [[0] * left + r + [0] * right for r in cf.px] + \
            [[0] * w for _ in range(bottom)]
    cf.colours = {(x + left, y + top): c for (x, y), c in cf.colours.items()}
    cf.old_weapon = {(x + left, y + top) for x, y in cf.old_weapon}
    cf.muzzles = [(q[0] + left, q[1] + top) if q else None for q in cf.muzzles]
    if cf.muzzle:
        cf.muzzle = (cf.muzzle[0] + left, cf.muzzle[1] + top)
    cf.ox, cf.oy, cf.w, cf.h = cf.ox - left, cf.oy - top, w, cf.h + top + bottom


def put_flash(cf, src, muzzle, share):
    """Draws a flash (flash_source()) with its base moved onto muzzle (local
    point of cf); share < 1 keeps only the flash pixels within that share of
    the flash's reach from the base (the flash fading)."""
    if muzzle is None:
        return
    pix, (ax, ay) = src
    reach = max(math.hypot(x + 0.5 - ax, y + 0.5 - ay) for x, y in pix)
    keep = {p: v for p, v in pix.items() if math.hypot(p[0] + 0.5 - ax, p[1] + 0.5 - ay) <= share * reach + 0.5}
    if not keep:
        keep = dict([min(pix.items(), key=lambda e: math.hypot(e[0][0] + 0.5 - ax, e[0][1] + 0.5 - ay))])
    dx = round(muzzle[0] + cf.ox - ax)
    dy = round(muzzle[1] + cf.oy - ay)
    pts = {(x + dx - cf.ox, y + dy - cf.oy): v for (x, y), v in keep.items()}
    grow(cf, min(x for x, _ in pts), min(y for _, y in pts), max(x for x, _ in pts), max(y for _, y in pts))
    ox, oy = dx - cf.ox, dy - cf.oy
    for (x, y), v in keep.items():
        cf.px[y + oy][x + ox] = v
        cf.colours.pop((x + ox, y + oy), None)


def copy_frame(cf):
    c = ClassFrame(cf.ox, cf.oy, cf.w, cf.h, [r[:] for r in cf.px], dict(cf.colours), cf.found)
    c.old_weapon, c.muzzle, c.muzzles = set(cf.old_weapon), cf.muzzle, list(cf.muzzles)
    return c


def pair_frames(anim, tracks, out, shots, hands, keep=False):
    """The frames with PAIR_FRAMES pair frames added after each direction's
    base frames: copies of the right-hand shot frame with both guns
    flashing, the flashes of the right-hand and the left-hand shot moved to
    each gun's muzzle (D3, D4 of docs/dual-burst-simultaneous-plan.md); the
    second pair frame with the flashes fading (FADE). The muzzle point of the
    first is the right gun's, of the second the left gun's. keep: the
    guns are not redrawn, each flash moves as its gun moved between its
    shot frame and the right-hand shot frame."""
    per = anim.per_direction
    right, left = shots
    res = []
    for d, (tr, tl) in enumerate(hands):
        res.extend(out[d * per:(d + 1) * per])
        base = out[d * per + right]
        shot = [d * per + right, d * per + left]
        srcs = [flash_source(anim, tracks, i, t) for i, t in zip(shot, (tr, tl))]
        targets = []
        for i, t, src in zip(shot, (tr, tl), srcs):
            if not keep:
                targets.append(base.muzzles[t] if base.muzzles else None)
                continue
            q = moved_base(anim, tracks, src, i, shot[0], t) if src else None
            targets.append((q[0] - base.ox, q[1] - base.oy) if q else None)
        for n, share in enumerate((1.0, FADE)):
            cf = copy_frame(base)
            clear_flash(cf)
            for src, q in zip(srcs, targets):
                if src and q:
                    put_flash(cf, src, (q[0] - (cf.ox - base.ox), q[1] - (cf.oy - base.oy)), share)
            if cf.muzzles:
                cf.muzzle = cf.muzzles[(tr, tl)[n]]
            res.append(cf)
    return res


# ---------------------------------------------------------------------------
# output

# ---------------------------------------------------------------------------
# --add-weapon: a weapon added to frames that have none (the empty-hand
# files, docs/smg-empty-hand-animations-plan.md)

HAND_JUMP = 8                     # add_weapon(): the hand followed further than this between frames is lost
SIDE_WEIGHT = 0.6                 # add_weapon(): the first frame's hand: height difference counted this much
GUESSED_K = 0.7                   # add_weapon(): foreshortening of a row the reference shows no gun in


def skin_groups(f, face=False):
    """The connected skin pixels (8 neighbours) of a frame, lists of (x, y):
    the hands and arms; without the groups touching the hair (the face)
    unless face."""
    seen, out = set(), []
    for y in range(f.h):
        for x in range(f.w):
            if (x, y) in seen or part(f.px[y][x]) != 'skin':
                continue
            group, todo = [], [(x, y)]
            seen.add((x, y))
            while todo:
                cx, cy = todo.pop()
                group.append((cx, cy))
                for dx, dy in N8:
                    nx, ny = cx + dx, cy + dy
                    if 0 <= nx < f.w and 0 <= ny < f.h and (nx, ny) not in seen and part(f.px[ny][nx]) == 'skin':
                        seen.add((nx, ny)); todo.append((nx, ny))
            if face or not any(0 <= gx + dx < f.w and 0 <= gy + dy < f.h and part(f.px[gy + dy][gx + dx]) == 'hair'
                               for gx, gy in group for dx, dy in N8):
                out.append(group)
    return out


HAND_END = 1.5                    # hands(): the pixels this near an arm's end (along the arm) make the hand
END_REACH = 3                     # hands(): an arm's end is the farthest pixel (along the skin) within this radius
MIN_ARM = 5                       # hands(): an end at least this far (along the skin) from where the skin starts
MIN_FROM_HEAD = 10                # hands(): and this far from the head's middle (not a chin or an ear)


def hands(f):
    """The possible hands of a frame in its anchor: the ends of the arms. The
    vest has no sleeves, so arms, shoulders, chest and face may be one skin
    group: in each group the distance along the skin (8 neighbours) is
    measured from its pixel nearest the head (head_point()), and every pixel
    farthest that way within END_REACH around it is an end; the ends at least
    MIN_ARM along the skin and MIN_FROM_HEAD from the head are the hands, each
    the middle of its pixels within HAND_END of its distance."""
    head = head_point(f)
    if head is None:
        return []
    hx, hy = head[0] - f.ox - 0.5, head[1] - f.oy - 0.5
    out = []
    for g in skin_groups(f, face=True):
        inside = set(g)
        start = min(g, key=lambda q: math.hypot(q[0] - hx, q[1] - hy))
        dist = {start: 0}
        todo = [start]
        while todo:
            nxt = []
            for cx, cy in todo:
                for dx, dy in N8:
                    q = (cx + dx, cy + dy)
                    if q in inside and q not in dist:
                        dist[q] = dist[(cx, cy)] + 1
                        nxt.append(q)
            todo = nxt
        ends = [q for q in g if dist[q] >= MIN_ARM and math.hypot(q[0] - hx, q[1] - hy) >= MIN_FROM_HEAD
                and all(dist[r] <= dist[q] for r in g if abs(r[0] - q[0]) <= END_REACH and abs(r[1] - q[1]) <= END_REACH)]
        used = set()
        for q in sorted(ends, key=lambda q: -dist[q]):
            if q in used:
                continue
            near = [r for r in g if abs(r[0] - q[0]) <= END_REACH and abs(r[1] - q[1]) <= END_REACH
                    and dist[r] >= dist[q] - HAND_END]
            used.update(e for e in ends if abs(e[0] - q[0]) <= END_REACH and abs(e[1] - q[1]) <= END_REACH)
            out.append((sum(x for x, _ in near) / len(near) + 0.5 + f.ox, sum(y for _, y in near) / len(near) + 0.5 + f.oy))
    return out


REF_REACH = 8                     # reference_grips(): gun pixels this near the hand are the gun (not greys of the body)


def reference_grips(ref):
    """Per row (direction 0-7) of the reference file (a file with the gun in
    the hand at rest, e.g. s_p_brth): how the gun is held, from its frames
    with a gun found as redraw() finds it: {row: {'hand': hand point in the
    anchor, 'axis': unit vector to the muzzle, 'k': foreshortening, 'length':
    gun length}}. The hand is the hand (hands()) nearest the grip point; the hand is the one with the most gun pixels within
    REF_REACH, the gun those pixels (greys of the body found with it lie
    further), its axis and length as Placement() gives them (the muzzle the end
    away from the body); k is the row's median gun length over the longest
    row's."""
    candidates = []
    for f in ref.frames:
        candidates.append([m for m in find_weapons(f) if len(m) >= MIN_WEAPON_PIXELS])
    candidates = held_weapons(ref, candidates)
    masks, placements = place_weapon(ref, candidates, 0.0, 0.0)
    rows = {}
    per = ref.per_direction
    for d in range(len(ref.frames) // per):
        found, heads, us, lengths = [], [], [], []
        for i in range(d * per, (d + 1) * per):
            p, f, m = placements[i], ref.frames[i], masks[i]
            hs = hands(f)
            if not p or not m or not hs:
                continue

            def near_of(h):
                return {(x, y) for x, y in m if math.hypot(x + 0.5 + f.ox - h[0], y + 0.5 + f.oy - h[1]) <= REF_REACH}
            hx, hy = max(hs, key=lambda h: len(near_of(h)))
            near = near_of((hx, hy))
            if len(near) < MIN_WEAPON_PIXELS:
                continue
            q = Placement(f, near)
            ux, uy = q.ux, q.uy
            lengths.append(q.length)
            found.append((hx, hy))
            heads.append(head_point(f))
            us.append((ux, uy))
        if not found:
            continue
        sx, sy = sum(u[0] for u in us), sum(u[1] for u in us)
        n = math.hypot(sx, sy) or 1.0
        rows[d % 8] = {'hand': (statistics.median(h[0] for h in found), statistics.median(h[1] for h in found)),
                       'head': (statistics.median(h[0] for h in heads), statistics.median(h[1] for h in heads)),
                       'axis': (sx / n, sy / n), 'length': statistics.median(lengths)}
    longest = max((r['length'] for r in rows.values()), default=1.0)
    for r in rows.values():
        r['k'] = max(MIN_FORESHORTENING, r['length'] / longest)
    return rows


def new_placement(gx, gy, u, length):
    """A Placement for a weapon that is not in the frame: grip point (frame
    coordinates), unit axis, length."""
    q = object.__new__(Placement)
    q.gx, q.gy, q.length, q.behind_hand = gx, gy, length, False
    q.point_to(*u)
    return q


def add_weapon(anim, ref, weapon, behind=(), scale=1.0, fixes=None, hand_points=None):
    """Every frame of an animation without a weapon (the empty-hand files)
    with the weapon added in the gun hand, held as in the reference file
    (reference_grips()); returns (frames, warnings, points): points per frame
    [x, y, degrees, behind] of the weapon's grip in the frame's anchor, its
    angle on the screen (0 right, 90 down) and 1 if drawn behind the body, or
    None (no weapon), as read_hand_points() reads them back.

    hand_points: {row: [entry per frame of the row]} as read_hand_points()
    gives them: those rows take their grips from it (no search; an entry None
    shows no weapon, a missing angle the reference row's, a missing behind 0).

    The gun hand is followed through each row: the first frame takes the
    hand (hands()) nearest the reference's hand,
    every next frame the one nearest the previous frame's hand (at most
    HAND_JUMP away). The weapon's grip is drawn at the hand, with the reference
    row's angle, length and foreshortening (D2 A: steady through the row). A
    frame whose hand is not found (hidden behind the body) gets a weapon
    placed between its neighbours' (the row a loop, moving with the head)
    drawn behind the body (D3 A), when the hand is missing for at most
    FILL_GAP frames; a longer run gets none (the body covers the hand; a
    guess that far floats in the air). The hand points file (hand_points)
    corrects what the search got wrong. behind: rows where the weapon is always behind the body. fixes:
    {row: {frame within the row: [dx, dy, degrees]}} moves and turns single
    weapons after review (design step 6)."""
    rows = reference_grips(ref)
    per = anim.per_direction
    n_rows = len(anim.frames) // per
    placements = [None] * len(anim.frames)
    hidden = set()
    warnings = []
    given = {}
    for d in range(n_rows):
        r = rows.get(d % 8)
        if d in (hand_points or {}):
            entries = hand_points[d]
            if len(entries) != per:
                raise WeaponError(f'hand points: row {d} has {len(entries)} frames, the file {per}')
            length = r['length'] if r else statistics.median([v['length'] for v in rows.values()] or [1.0])
            for k, e in enumerate(entries):
                i, f = d * per + k, anim.frames[d * per + k]
                if e is None:
                    continue
                if r is None and len(e) < 3:
                    raise WeaponError(f'hand points: row {d} frame {k} needs an angle (the reference shows no gun in that row)')
                a = math.radians(e[2]) if len(e) > 2 and e[2] is not None else math.atan2(r['axis'][1], r['axis'][0])
                placements[i] = new_placement(e[0] - f.ox, e[1] - f.oy, (math.cos(a), math.sin(a)), length)
                given[i] = bool(e[3]) if len(e) > 3 else False
            if r is None:
                rows[d % 8] = {'hand': None, 'axis': (1.0, 0.0), 'k': GUESSED_K, 'length': length}
            continue
        if not r:
            # no gun seen in the reference's row (hidden by the body): held along the shot's path,
            # in the hand furthest that way, behind the body when the soldier faces away
            bx, by = BULLET_PATH[d % 8]
            n = math.hypot(bx, by)
            r = rows[d % 8] = {'hand': None, 'axis': (bx / n, by / n), 'k': GUESSED_K,
                               'length': statistics.median([v['length'] for v in rows.values()] or [1.0])}
            if by < 0:
                behind = set(behind) | {d % 8}
            warnings.append(f'row {d}: the reference shows no gun there, the weapon held along the shot'
                            + (', behind the body' if by < 0 else ''))
        prev, prev_head = r['hand'], r.get('head')
        for i in range(d * per, (d + 1) * per):
            f = anim.frames[i]
            hs = hands(f)
            if prev is None and hs:
                head = head_point(f)
                prev = max(hs, key=lambda h: (h[0] - head[0]) * r['axis'][0] + (h[1] - head[1]) * r['axis'][1])
            head = head_point(f)
            if prev_head is None or head is None:
                gs = [(math.dist(h, prev), h) for h in hs]
            else:   # compared relative to the head: the body moves (kneels down) more than the hand on it
                gs = [(math.dist((h[0] - head[0], h[1] - head[1]), (prev[0] - prev_head[0], prev[1] - prev_head[1])), h)
                      for h in hs]
            if gs and i == d * per and r['hand'] is not None and r.get('head') and head:
                # the first frame: the hand on the reference hand's side of the head, its height counting less
                # (the reference holds the gun out, an empty hand hangs)
                rx, ry = r['hand'][0] - r['head'][0], r['hand'][1] - r['head'][1]
                gs = [(abs(h[0] - head[0] - rx) + SIDE_WEIGHT * abs(h[1] - head[1] - ry), h) for h in hs]
            if gs:
                dist, c = min(gs)
                if i == d * per or dist <= HAND_JUMP:
                    gx, gy = c[0] - f.ox, c[1] - f.oy
                    placements[i] = new_placement(gx, gy, r['axis'], r['length'])
                    prev, prev_head = c, head
        found = [i for i in range(d * per, (d + 1) * per) if placements[i]]
        if not found:
            warnings.append(f'row {d}: no hand found, the frames copied as they are')
            continue
        whole = set(found)
        for i in range(d * per, (d + 1) * per):
            if i in whole:
                continue
            k, first = i % per, d * per
            back = next(s for s in range(1, per) if first + (k - s) % per in whole)
            ahead = next(s for s in range(1, per) if first + (k + s) % per in whole)
            if back + ahead - 1 > FILL_GAP:
                # hidden longer: the body covers the hand (the far arm); a guess that far floats in the air
                warnings.append(f'frame {i} (row {d}, frame {k}): the hand not found for {back + ahead - 1} frames, no weapon')
                continue
            placements[i] = between(anim, placements, i, first + (k - back) % per, first + (k + ahead) % per,
                                    head=True, t=back / (back + ahead))
            hidden.add(i)
            warnings.append(f'frame {i} (row {d}, frame {k}): the hand not found, the weapon placed between '
                            f'its neighbours, behind the body')
    for row, frames in (fixes or {}).items():
        for k, (dx, dy, deg) in frames.items():
            i = int(row) * per + int(k)
            q = placements[i] if 0 <= i < len(placements) else None
            if q is None:
                warnings.append(f'fix row {row} frame {k}: no weapon there')
                continue
            q.gx += dx
            q.gy += dy
            a = math.atan2(q.uy, q.ux) + math.radians(deg)
            q.point_to(math.cos(a), math.sin(a))
    out, points = [], []
    for i, f in enumerate(anim.frames):
        d = anim.direction(i)
        q = placements[i]
        if q is None:
            out.append(ClassFrame(f.ox, f.oy, f.w, f.h, [r[:] for r in f.px], {}, False))
            points.append(None)
            continue
        back = given[i] if i in given else (d % 8 in behind or i in hidden)
        view = weapon.view(d % 8) if scale == 1.0 else weapon.view(d % 8).scaled(scale)
        cf = redraw_frame_weapons(f, [(set(), q, view, rows[d % 8]['k'])], back)
        cf.old_weapon = set()
        out.append(cf)
        points.append([round(q.gx + f.ox, 1), round(q.gy + f.oy, 1),
                       round(math.degrees(math.atan2(q.uy, q.ux))) % 360, int(back)])
    return out, warnings, points


def write_hand_points(path, points, per_direction, reference):
    """The hand points file of add_weapon() (one frame a line, easy to edit):
    {"framesPerDirection": N, "reference": ..., "rows": {"0": [[x, y, degrees,
    behind] or null, ...], ...}}."""
    with open(path, 'w', encoding='utf-8') as fh:
        fh.write('{\n')
        fh.write(f'  "framesPerDirection": {int(per_direction)},\n')
        fh.write(f'  "reference": {json.dumps(reference)},\n')
        fh.write('  "rows": {\n')
        rows = []
        for d in range(len(points) // per_direction):
            frames = ',\n'.join('      ' + json.dumps(p) for p in points[d * per_direction:(d + 1) * per_direction])
            rows.append(f'    "{d}": [\n{frames}\n    ]')
        fh.write(',\n'.join(rows))
        fh.write('\n  }\n}\n')


def read_hand_points(path):
    """{row: [entry per frame]} of a hand points file (write_hand_points());
    WeaponError if it is malformed."""
    with open(path, encoding='utf-8') as fh:
        d = json.load(fh)
    out = {}
    for row, entries in d.get('rows', {}).items():
        if not row.isdigit() or not isinstance(entries, list):
            raise WeaponError(f'{path}: row "{row}" must be a number with a list of frames')
        for k, e in enumerate(entries):
            if e is not None and (not isinstance(e, list) or not 2 <= len(e) <= 4):
                raise WeaponError(f'{path}: row {row} frame {k}: give null or [x, y], [x, y, degrees] or [x, y, degrees, behind]')
        out[int(row)] = entries
    return out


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
            if isinstance(f, dict):          # { "file": ..., "extraFrames": N }
                f = f['file']
            if b.replace(chr(92), '/').lower() == norm:
                return f[:-4] + '.png' if f.lower().endswith('.sti') else f
        raise WeaponError(f'class {class_name} has no file for {base} in {classes_json}')
    raise WeaponError(f'no class {class_name} in {classes_json}')
