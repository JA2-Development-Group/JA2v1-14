"""Tests for the weapon class file tool (classfile.py, make_class_file.py).

Run from the repository root:
    py -3 -m unittest discover -s tools/weapon_redraw/tests -v

The test with the game's Anims.slf is skipped when E:/JA2_Release1/Data (or
JA2_DATA) does not have it.
"""
import json
import math
import os
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL_DIR = os.path.dirname(HERE)
sys.path.insert(0, TOOL_DIR)

from PIL import Image  # noqa: E402

import classfile  # noqa: E402
import make_class_file  # noqa: E402
from ja2sprite import Frame  # noqa: E402
from weapon import weapon_mask  # noqa: E402

VEST, SKIN, GREY, SHADOW = 225, 238, 200, 254
DATA = os.environ.get('JA2_DATA', 'E:/JA2_Release1/Data')
GUN_RGB = (10, 200, 30)


def soldier_frame(w=30, h=20, gun=True):
    """A body (vest) on the left, a hand (skin) at x 12, a gun along row 10
    from the hand to the right, a shadow at the bottom."""
    px = [[0] * w for _ in range(h)]
    for y in range(4, 16):
        for x in range(2, 10):
            px[y][x] = VEST
    for x in range(10, 13):
        px[10][x] = SKIN
    if gun:
        for x in range(13, 19):
            px[10][x] = GREY
            px[11][x] = GREY
    for x in range(2, 12):
        px[18][x] = SHADOW
    return Frame(-5, -10, w, h, px)


def animation(frames, per_direction=1):
    a = classfile.Animation.__new__(classfile.Animation)
    a.palette = [(i, i, i) for i in range(256)]
    a.frames = frames
    a.per_direction = per_direction
    return a


def weapon_file(tmp, w=8, h=3, grip=(0, 1), extra=None):
    img = Image.new('RGBA', (w, h), GUN_RGB + (255,))
    img.save(os.path.join(tmp, 'gun.png'))
    d = {'picture': 'gun.png', 'grip': list(grip)}
    d.update(extra or {})
    path = os.path.join(tmp, 'gun.json')
    with open(path, 'w') as fh:
        json.dump(d, fh)
    return path


class Redraw(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()

    def test_old_weapon_replaced_at_the_hand(self):
        anim = animation([soldier_frame() for _ in range(8)])
        frames, warnings = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)))
        self.assertEqual(warnings, [])
        self.assertEqual(len(frames), 8)
        f = frames[0]
        self.assertFalse(any(v == GREY for row in f.px for v in row), 'the old weapon is erased')
        xs = [x for x, _ in f.colours]
        self.assertTrue(f.colours, 'the new weapon is drawn')
        self.assertGreaterEqual(min(xs), 10, 'the muzzle points away from the body')
        self.assertTrue(all(f.px[y][x] != SKIN for x, y in f.colours), 'the hand stays over the weapon')
        self.assertEqual(f.px[18][5], SHADOW)

    def test_canvas_grows(self):
        anim = animation([soldier_frame() for _ in range(8)])
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp, w=40)))
        f = frames[0]
        self.assertGreater(f.w, 30)
        self.assertEqual(f.ox, -5, 'grown to the right only: the offset stays')
        self.assertTrue(any(x >= 30 for x, _ in f.colours))

    def test_canvas_grows_left_moves_offset(self):
        anim = animation([soldier_frame() for _ in range(8)])
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp, w=40, grip=(30, 1))))
        f = frames[0]
        grow = f.w - 30
        self.assertGreater(grow, 0)
        self.assertEqual(f.ox, -5 - grow)
        self.assertEqual(f.px[10][10 + grow], SKIN, 'the body moved with the canvas')

    def test_behind_draws_only_on_empty_pixels(self):
        anim = animation([soldier_frame() for _ in range(8)])
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp, w=20, grip=(15, 1))), behind={0})
        self.assertTrue(all(frames[0].px[y][x] in (0, SHADOW) or (x, y) in {(c, r) for c in range(13, 19) for r in (10, 11)}
                            for x, y in frames[0].colours))
        self.assertTrue(any(frames[1].px[y][x] == VEST for x, y in frames[1].colours), 'in front elsewhere')

    def test_frame_without_weapon_copied(self):
        anim = animation([soldier_frame(gun=(i != 3)) for i in range(8)])
        frames, warnings = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)))
        self.assertEqual(len(warnings), 1)
        self.assertIn('frame 3', warnings[0])
        self.assertFalse(frames[3].colours)
        self.assertEqual(frames[3].px, anim.frames[3].px)

    def test_loose_greys_are_no_weapon(self):
        """Greys not touching the hand (a belt, boots) are no weapon when no
        frame near has a held weapon there; near a held one they stay."""
        def loose(f):
            for x in range(10, 13):
                f.px[10][x] = VEST      # no hand: the gun touches the vest only
            return f
        anim = animation([soldier_frame(), loose(soldier_frame()), soldier_frame(),
                          loose(soldier_frame()), loose(soldier_frame()), loose(soldier_frame())], 6)
        frames, warnings = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)))
        self.assertEqual([f.found for f in frames], [True, True, True, True, True, False])
        self.assertEqual(len(warnings), 1)

    def test_no_weapon_frames(self):
        anim = animation([soldier_frame() for _ in range(8)], 4)
        frames, warnings = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)), bare={1, 2})
        self.assertEqual([f.found for f in frames], [True, False, False, True] * 2)
        self.assertFalse(warnings)
        self.assertEqual(frames[1].px, anim.frames[1].px)
        self.assertEqual(make_class_file.frame_set('3-5, 8'), {3, 4, 5, 8})
        for bad in ('5-3', 'x', '-1'):
            with self.assertRaises(ValueError):
                make_class_file.frame_set(bad)

    def test_follow_the_hand(self):
        """A bigger grey patch touching skin far from the hand in one frame
        is not taken: the chain through the frames keeps the gun."""
        frames = []
        for i in range(24):
            f = soldier_frame()
            if i % 3 == 1:
                for y in range(1, 4):              # another hand with greys, top left
                    f.px[y][2] = SKIN
                    for x in range(3, 8):
                        f.px[y][x] = GREY
            frames.append(f)
        anim = animation(frames, per_direction=3)
        self.assertIn((4, 2), classfile.find_weapon(frames[1]), 'the patch is the biggest group alone')
        out, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)))
        self.assertIn((15, 10), out[1].old_weapon)
        self.assertNotIn((4, 2), out[1].old_weapon)
        self.assertEqual(out[1].px[2][4], GREY, 'the patch stays')

    def test_same_muzzle_side_and_smooth_angles(self):
        anim = animation([soldier_frame() for _ in range(40)], per_direction=5)
        places = [classfile.Placement(f, classfile.find_weapon(f)) for f in anim.frames]
        places[2].point_to(-places[2].ux, -places[2].uy)     # the wrong end
        classfile.same_muzzle_side(anim, places)
        self.assertAlmostEqual(places[2].ux, places[0].ux)
        places[7].point_to(0.0, -1.0)                         # turned 90 degrees
        classfile.smooth_angles(anim, places)
        self.assertAlmostEqual(places[7].ux, places[6].ux)
        self.assertLessEqual(places[7].ny, 0, 'the top stays up')

    def test_level_weapons(self):
        """Row 2 (NORTHEAST) shoots to the right on the screen: aimed weapons
        turned up move towards it, their spread shrinks; a hanging weapon stays."""
        anim = animation([soldier_frame() for _ in range(40)], per_direction=5)
        places = [classfile.Placement(f, classfile.find_weapon(f)) for f in anim.frames]
        ups = [-40, -30, -50, -40]
        for p, deg in zip(places[10:14], ups):
            p.point_to(math.cos(math.radians(deg)), math.sin(math.radians(deg)))
        places[14].point_to(0.0, 1.0)                        # hanging down, after the aiming frames
        classfile.level_weapons(anim, places, 0.8, 0.75)
        got = [math.degrees(math.atan2(p.uy, p.ux)) for p in places[10:14]]
        self.assertAlmostEqual(got[0], -8.0, places=3)
        self.assertAlmostEqual(got[1], -8.0 + 10 * 0.25, places=3)
        self.assertAlmostEqual(got[2], -8.0 - 10 * 0.25, places=3)
        self.assertAlmostEqual(math.degrees(math.atan2(places[14].uy, places[14].ux)), 90.0, places=3)
        classfile.level_weapons(anim, places, {None: 0.0, 2: 1.0}, 0.0)
        got = [math.degrees(math.atan2(p.uy, p.ux)) for p in places[10:14]]
        self.assertAlmostEqual(sum(got) / 4, 0.0, places=3)     # row 2 exactly on the path
        before = (places[0].ux, places[0].uy)
        classfile.level_weapons(anim, places, 0.0, 0.0)
        self.assertEqual((places[0].ux, places[0].uy), before)

    def test_muzzle_point(self):
        """The muzzle (default: the rightmost column's middle) is a pixel of
        the new weapon, at its far end from the body."""
        anim = animation([soldier_frame() for _ in range(8)])
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)))
        f = frames[0]
        mx, my = math.floor(f.muzzle[0]), math.floor(f.muzzle[1])
        self.assertIn((mx, my), f.colours)
        self.assertEqual(mx, max(x for x, _ in f.colours))
        self.assertEqual(f.muzzle_from_anchor(), [mx + f.ox, my + f.oy])
        w = classfile.Weapon(weapon_file(self.tmp, extra={'muzzle': [3, 0]}))
        self.assertEqual((w.default.mx, w.default.my), (3.5, 0.5))
        with self.assertRaises(classfile.WeaponError):
            classfile.Weapon(weapon_file(self.tmp, extra={'muzzle': [8, 0]}))

    def test_muzzle_to_shot(self):
        """Row 6 shoots to the left: a gun pointing right (away from the body)
        is turned round only with to_shot."""
        anim = animation([soldier_frame() for _ in range(8)])
        _, pl = classfile.place_weapon(anim, [[classfile.find_weapon(f)] for f in anim.frames], 0.0, 0.0)
        self.assertGreater(pl[6].ux, 0)
        _, pl = classfile.place_weapon(anim, [[classfile.find_weapon(f)] for f in anim.frames], 0.0, 0.0, True)
        self.assertLess(pl[6].ux, 0, 'against the shot: turned')
        self.assertGreater(pl[2].ux, 0, 'row 2 shoots to the right: kept')

    def test_length_dir(self):
        anim = animation([soldier_frame() for _ in range(8)])
        w = classfile.Weapon(weapon_file(self.tmp, w=14))
        full, _ = classfile.redraw(anim, w)
        half, _ = classfile.redraw(anim, w, length={4: 0.5})

        def reach(f):
            return max(x for x, _ in f.colours) - min(x for x, _ in f.colours)
        self.assertEqual(reach(half[2]), reach(full[2]), 'other rows unchanged')
        self.assertLess(reach(half[4]), reach(full[4]) * 0.7, 'row 4 shorter')

    def test_other_weapon_frames(self):
        anim = animation([soldier_frame() for _ in range(8)], 4)
        w = classfile.Weapon(weapon_file(self.tmp, w=8))
        os.rename(os.path.join(self.tmp, 'gun.json'), os.path.join(self.tmp, 'short.json'))
        long_ = classfile.Weapon(weapon_file(self.tmp, w=14))
        out, _ = classfile.redraw(anim, w, other=(long_, {2, 3}))
        width = [max(x for x, _ in f.colours) - min(x for x, _ in f.colours) for f in out]
        self.assertEqual(width[0], width[1])
        self.assertGreater(width[2], width[1], 'frames 2-3 of each direction: the other weapon')
        self.assertGreater(width[6], width[5])

    def test_specks(self):
        """The outline of an old gun's tip, left alone once the gun is
        removed, is found; body pixels and a removed-free frame's big groups
        are not."""
        px = [[0] * 10 for _ in range(6)]
        for x in range(4, 10):
            px[4][x] = px[5][x] = 7          # body
        px[0][0] = px[1][0] = px[1][1] = 203  # tip outline
        for x in range(2, 5):
            px[1][x] = 199                   # the gun, removed
        px[2][4] = px[3][4] = 199
        f = Frame(0, 0, 10, 6, px)
        removed = frozenset({(2, 1), (3, 1), (4, 1), (4, 2), (4, 3)})
        self.assertEqual(classfile.specks(f, removed), {(0, 0), (0, 1), (1, 1)})
        self.assertEqual(classfile.specks(f), set())

    def test_fill_gaps_and_hair(self):
        """A frame with the gun hidden, and one with the gun raised by the
        head (touching the hair only), get a gun between their neighbours'."""
        HAIR = 246

        def hidden(f):
            for x in range(13, 19):
                f.px[10][x] = f.px[11][x] = 0
            return f

        def raised(f):
            hidden(f)
            for y in range(0, 4):
                f.px[y][24] = HAIR
            for y in range(4, 9):
                f.px[y][24] = GREY
            return f
        frames = [soldier_frame(), hidden(soldier_frame()), raised(soldier_frame()), soldier_frame()]
        anim = animation(frames * 2, 4)
        w = classfile.Weapon(weapon_file(self.tmp))
        out, warnings = classfile.redraw(anim, w)
        self.assertFalse(out[1].found)
        self.assertEqual(len(warnings), 2, 'the hidden gun: no weapon')
        self.assertFalse({y for _, y in out[2].colours} & {10, 11}, 'without fill the gun goes by the head')
        out, warnings = classfile.redraw(anim, w, hair=True, fill=True)
        self.assertEqual(warnings, [])
        self.assertTrue(out[1].colours, 'the hidden gun is drawn')
        self.assertNotEqual(out[2].px[5][24], GREY, 'the raised gun is erased')
        ys = sorted({y for _, y in out[2].colours})
        self.assertTrue(set(ys) & {10, 11}, 'and the new gun drawn at the hand, not by the head')

    def test_black_weapon(self):
        """A gun drawn in the outline index only is found with black=True
        (and erased), not without; a grey gun's dark edge is not one."""
        def black(f):
            for x in range(13, 23):
                f.px[10][x] = f.px[11][x] = 203
            f.px[11][22] = GREY             # a few greys are allowed
            return f
        f = black(soldier_frame(gun=False))
        self.assertEqual(len(classfile.black_weapons(f)), 1)
        self.assertEqual(classfile.black_weapons(soldier_frame()), [])
        anim = animation([black(soldier_frame(gun=False)) for _ in range(8)])
        w = classfile.Weapon(weapon_file(self.tmp))
        _, warnings = classfile.redraw(anim, w)
        self.assertEqual(len(warnings), 8, 'without black: no weapon')
        out, warnings = classfile.redraw(anim, w, black=True)
        self.assertEqual(warnings, [])
        left = [out[0].px[y][x] for y in range(out[0].h) for x in range(out[0].w)
                if out[0].px[y][x] == 203 and (x, y) not in out[0].colours]
        self.assertEqual(left, [], 'the black gun is erased')

    def test_raised_by_the_head(self):
        """A gun raised by the head (touching the hair only) with no frame
        holding it before: kept upright (not levelled towards the shot) and
        drawn behind the body."""
        HAIR = 246

        def raised(f):
            for x in range(13, 19):
                f.px[10][x] = f.px[11][x] = 0
            for y in range(0, 4):
                f.px[y][24] = HAIR
            for y in range(4, 12):
                f.px[y][24] = GREY
            return f
        frames = [raised(soldier_frame()), raised(soldier_frame()), soldier_frame(), soldier_frame()]
        anim = animation(frames * 8, 4)
        w = classfile.Weapon(weapon_file(self.tmp))
        out, _ = classfile.redraw(anim, w, hair=True, fill=True)
        f = out[2 * 4]                       # direction 2: the shot to the right
        xs = [x for x, _ in f.colours]
        ys = [y for _, y in f.colours]
        self.assertGreater(max(ys) - min(ys), max(xs) - min(xs), 'the raised gun stays upright')
        level = out[2 * 4 + 2]
        lys = [y for _, y in level.colours]
        self.assertLess(max(lys) - min(lys), max(ys) - min(ys), 'the held gun is levelled')

    def test_hidden_weapon(self):
        """A gun hidden by the head in some frames (only its tip, none, or
        greys far from the hand taken instead): with hidden rows every frame
        between two whole guns gets one at the hand, the far greys stay."""
        HAIR = 246

        def head(f):
            for x in range(3, 9):
                f.px[1][x] = f.px[2][x] = HAIR
            return f

        def tip(f):
            for x in range(15, 19):
                f.px[10][x] = f.px[11][x] = 0
            return f

        def far_greys(f):
            f = tip(f)
            for x in range(13, 15):
                f.px[10][x] = f.px[11][x] = 0
            f.px[3][25] = SKIN
            for y in range(2, 5):
                for x in range(22, 25):
                    f.px[y][x] = GREY
            return f

        def cycle():
            return [head(soldier_frame()), head(tip(soldier_frame())), head(far_greys(soldier_frame())),
                    head(soldier_frame(gun=False)), head(soldier_frame())]
        anim = animation([f for _ in range(8) for f in cycle()], 5)
        w = classfile.Weapon(weapon_file(self.tmp))
        out, warnings = classfile.redraw(anim, w)
        self.assertEqual(len(warnings), 8, 'without hidden: the frame with no gun has none')
        self.assertFalse(out[2].px[3][23], 'without hidden: the far greys are taken for the gun')
        out, warnings = classfile.redraw(anim, w, hidden={0})
        self.assertEqual(len(warnings), 7, 'hidden only in row 0')
        self.assertEqual(out[2].px[3][23], GREY, 'the far greys stay')
        for k in range(1, 4):
            xs = [x for x, _ in out[k].colours]
            self.assertTrue(xs, f'frame {k} has a gun')
            self.assertLessEqual(abs(min(xs) - min(x for x, _ in out[0].colours)), 1, f'frame {k}: the gun at the hand')

    def test_one_angle(self):
        """In the given rows every weapon takes the median direction of the
        row (sw_r_std: a gun mostly hidden gives another axis each frame)."""
        anim = animation([soldier_frame() for _ in range(8 * 3)], 3)
        ps = [classfile.Placement(f, {(x, 10) for x in range(13, 19)}) for f in anim.frames]
        for i, a in ((0, 0.0), (1, 0.3), (2, 1.2), (3, 0.0), (4, 0.3), (5, 1.2)):
            ps[i].point_to(math.cos(a), math.sin(a))
        classfile.one_angle(anim, ps, {0})
        for i in range(3):
            self.assertAlmostEqual(math.atan2(ps[i].uy, ps[i].ux), 0.3, places=6)
        self.assertAlmostEqual(math.atan2(ps[5].uy, ps[5].ux), 1.2, places=6, msg='other rows keep theirs')

    def test_hidden_weapon_run(self):
        """Two frames in a row with greys far from the hand taken (s_r_walk
        row 0: the belt while the rifle stands behind the head): both keep
        the greys and get a gun at the hand."""
        HAIR = 246

        def far_greys(f):
            for x in range(13, 19):
                f.px[10][x] = f.px[11][x] = 0
            f.px[3][25] = SKIN
            for y in range(2, 5):
                for x in range(22, 25):
                    f.px[y][x] = GREY
            return f

        def cycle():
            fs = [soldier_frame(), soldier_frame(), far_greys(soldier_frame()), far_greys(soldier_frame()),
                  soldier_frame(), soldier_frame()]
            for f in fs:
                for x in range(3, 9):
                    f.px[1][x] = f.px[2][x] = HAIR
            return fs
        anim = animation([f for _ in range(8) for f in cycle()], 6)
        w = classfile.Weapon(weapon_file(self.tmp))
        out, _ = classfile.redraw(anim, w)
        self.assertFalse(out[2].px[3][23], 'without hidden: the far greys are taken for the gun')
        out, _ = classfile.redraw(anim, w, hidden={0})
        for k in (2, 3):
            self.assertEqual(out[k].px[3][23], GREY, f'frame {k}: the far greys stay')
            xs = [x for x, _ in out[k].colours]
            self.assertLessEqual(abs(min(xs) - min(x for x, _ in out[0].colours)), 1, f'frame {k}: the gun at the hand')

    def test_hidden_weapon_loop(self):
        """The frames of a row are a loop: a frame at the start or the end of
        it gets a gun placed from the whole ones across the end."""
        HAIR = 246

        def head(f):
            for x in range(3, 9):
                f.px[1][x] = f.px[2][x] = HAIR
            return f

        def tip(f):
            for x in range(15, 19):
                f.px[10][x] = f.px[11][x] = 0
            return f

        def cycle():
            return [head(soldier_frame(gun=False)), head(soldier_frame()), head(soldier_frame()),
                    head(soldier_frame()), head(tip(soldier_frame()))]
        anim = animation([f for _ in range(8) for f in cycle()], 5)
        w = classfile.Weapon(weapon_file(self.tmp))
        _, warnings = classfile.redraw(anim, w)
        self.assertEqual(len(warnings), 8, 'without hidden: the first frame has no gun')
        out, warnings = classfile.redraw(anim, w, hidden={0})
        self.assertEqual(len(warnings), 7, 'the first frame of row 0 has one')
        for k in (0, 4):
            xs = [x for x, _ in out[k].colours]
            self.assertLessEqual(abs(min(xs) - min(x for x, _ in out[1].colours)), 1, f'frame {k}: the gun at the hand')

    def test_move_flash(self):
        def flashing(f):
            for x in (20, 21):
                f.px[10][x] = 5             # the yellow ramp of the flash
            return f
        anim = animation([flashing(soldier_frame()) for _ in range(8)])
        w = classfile.Weapon(weapon_file(self.tmp, w=14))
        kept, _ = classfile.redraw(anim, w)
        self.assertEqual(kept[0].px[10][20], 5, 'without move_flash the flash stays')
        moved, _ = classfile.redraw(anim, w, move_flash=True)
        f = moved[0]
        flash = [(x, y) for y, r in enumerate(f.px) for x, v in enumerate(r) if v == 5]
        self.assertEqual(len(flash), 2)
        mx = f.muzzle[0]
        self.assertLessEqual(abs(min(x for x, _ in flash) - math.floor(mx)), 1, 'the flash starts at the new muzzle')

    def test_weapon_at_hand_preferred(self):
        f = soldier_frame()
        for y in range(5, 9):          # a bigger grey patch on the vest, away from the hand
            for x in range(3, 8):
                f.px[y][x] = GREY
        held = weapon_mask(f, at_hand=True)
        self.assertIn((15, 10), held)
        self.assertNotIn((4, 6), held)
        self.assertIn((4, 6), weapon_mask(f))


FLASH = 9
LIGHT = 193


def two_gun_frame(shot=None, light=False):
    """A body on the left, two hands (skin) at x 10-12 in rows 6 and 12, a gun
    to the right of each (rows 6-7 and 12-13, x 13-20; light greys if light),
    a flash beyond the lower gun (shot 'R') or the upper one (shot 'L')."""
    px = [[0] * 40 for _ in range(24)]
    for y in range(2, 21):
        for x in range(2, 10):
            px[y][x] = VEST
    for top in (6, 12):
        for x in range(10, 13):
            px[top][x] = SKIN
        for y in (top, top + 1):
            for x in range(13, 21):
                px[y][x] = LIGHT if light else GREY
    if shot:
        for y in ((12, 13) if shot == 'R' else (6, 7)):
            for x in range(22, 26):
                px[y][x] = FLASH
    return Frame(-5, -12, 40, 24, px)


def two_gun_animation():
    """8 directions of 4 frames: aim, right-hand shot, aim, left-hand shot."""
    return animation([two_gun_frame(s) for _ in range(8) for s in (None, 'R', None, 'L')], 4)


class TwoGuns(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()

    def test_light_pistols_and_side_by_side(self):
        f = two_gun_frame(light=True)
        self.assertFalse(classfile.find_weapons(f), 'light greys are no weapon of one gun')
        groups = classfile.find_weapons(f, two=True)
        self.assertEqual(len(groups), 1, 'the two pistols lie within the grouping gap')
        anim = animation([f] * 8)
        a, b = classfile.split_two(anim, 2, groups)      # row 2: the shot to the right
        self.assertEqual({y for _, y in a}, {6, 7})
        self.assertEqual({y for _, y in b}, {12, 13})

    def test_shot_frames_and_hands(self):
        anim = two_gun_animation()
        self.assertEqual(classfile.shot_frames(anim), (1, 3))
        self.assertIsNone(classfile.shot_frames(animation([two_gun_frame() for _ in range(8)])))

    def test_shot_frames_ignore_stray_flash_pixels(self):
        # f_db_prn: single yellow pixels of the body in frames without a shot
        frames = [two_gun_frame(s) for _ in range(8) for s in (None, 'R', None, 'L')]
        for i in (0, 2):
            frames[i].px[3][3] = FLASH
            frames[i].px[3][4] = FLASH
        self.assertEqual(classfile.shot_frames(animation(frames, 4)), (1, 3))

    def test_grey_flashes(self):
        # m_dblsht direction 7: the flash drawn in light grey
        frames = [two_gun_frame(s) for _ in range(8) for s in (None, 'R', None, 'L')]
        for i in (7 * 4 + 1, 7 * 4 + 3):
            f = frames[i]
            f.px = [[classfile.GREY_FLASH if v == FLASH else v for v in r] for r in f.px]
        anim = animation(frames, 4)
        self.assertEqual(classfile.grey_flashes(anim), [7 * 4 + 1, 7 * 4 + 3])
        self.assertEqual(len(classfile.flash_pixels(anim.frames[7 * 4 + 1])), 8)
        self.assertEqual(classfile.grey_flashes(anim), [], 'the other directions keep their frames')

    def test_pair_frames_keep(self):
        anim = two_gun_animation()
        frames, _ = classfile.redraw(anim, None, pair=True, keep=True)
        self.assertEqual(len(frames), 8 * 6)
        base = frames[2 * 6 + 1]
        self.assertEqual(base.px, anim.frames[2 * 4 + 1].px, 'keep: the base frames stay')
        self.assertLess(base.muzzle[1], 14, 'the right-hand shot: the lower gun muzzle')
        self.assertGreater(base.muzzle[1], 11)
        p1, p2 = frames[2 * 6 + 4], frames[2 * 6 + 5]
        for y in (6, 7, 12, 13):
            self.assertEqual(p1.px[y][22], FLASH, 'both guns flash')
            self.assertEqual(p1.px[y][25], FLASH)
            self.assertEqual(p2.px[y][22], FLASH)
            self.assertEqual(p2.px[y][25], 0, 'the second pair frame: the flash fading')
        self.assertGreater(p1.muzzle[1], 11, 'pair frame 1: the right (lower) gun')
        self.assertLess(p2.muzzle[1], 9, 'pair frame 2: the left (upper) gun')
        self.assertLess(frames[2 * 6 + 3].muzzle[1], 9, 'the left-hand shot: the upper gun')

    def test_moved_base_one_gun_found(self):
        """keep: a flash moves as its gun moved, but not where only one gun
        was found for both hands (its move is the other gun's)."""
        anim = animation([soldier_frame(gun=False), soldier_frame(gun=False)], 2)
        a, b, c = {(5, 5), (6, 5)}, {(15, 5), (16, 5)}, {(20, 5), (21, 5)}
        src = ({}, (30.0, 4.0))
        tracks = [([a, b], [None, None]), ([c, c], [None, None])]
        self.assertEqual(classfile.moved_base(anim, tracks, src, 0, 1, 0), (40.0, 4.0), 'moved with its gun')
        shared = [([c, b], [None, None]), ([c, b], [None, None])]
        self.assertEqual(classfile.moved_base(anim, shared, src, 0, 1, 0), (30.0, 4.0), 'one gun for both: kept')

    def test_pair_frames_redrawn(self):
        anim = two_gun_animation()
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(self.tmp)), two=True, pair=True)
        self.assertEqual(len(frames), 8 * 6)
        p1 = frames[2 * 6 + 4]
        self.assertTrue(p1.colours, 'the new guns are drawn')
        flash = [(x, y) for y, r in enumerate(p1.px) for x, v in enumerate(r) if v == FLASH]
        self.assertTrue(any(y < 9 for _, y in flash) and any(y > 10 for _, y in flash), 'a flash at each gun')
        self.assertFalse(any(p in p1.colours for p in flash), 'the flash over the gun')
        for mx, my in p1.muzzles:
            self.assertTrue(any(math.hypot(x + 0.5 - mx, y + 0.5 - my) <= 1.5 for x, y in flash),
                            'each flash leaves its gun\'s new muzzle')

    def test_pair_frames_need_shots_and_two_guns(self):
        with self.assertRaises(classfile.WeaponError):
            classfile.redraw(animation([two_gun_frame() for _ in range(32)], 4), None, pair=True, keep=True)
        with self.assertRaises(classfile.WeaponError):
            classfile.redraw(two_gun_animation(), classfile.Weapon(weapon_file(self.tmp)), pair=True)

    def test_two_scale(self):
        w = classfile.Weapon(weapon_file(self.tmp))
        self.assertEqual(w.default.scaled(classfile.TWO_SCALE).scale, classfile.TWO_SCALE)
        self.assertEqual(w.default.scale, 1.0, 'the weapon itself is not changed')


class AddWeapon(unittest.TestCase):
    """--add-weapon (docs/smg-empty-hand-animations-plan.md): the weapon added
    to frames without one, held as in a reference file."""

    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.weapon = classfile.Weapon(weapon_file(self.tmp))

    @staticmethod
    def frame(gun):
        f = soldier_frame(gun=gun)
        for y in range(0, 3):          # the head: hair above the body
            for x in range(4, 8):
                f.px[y][x] = 247
        for x in range(4, 10):         # the arm (no sleeves) over the vest up to the hand
            f.px[10][x] = SKIN
        return f

    def test_weapon_added_at_the_hand_as_in_the_reference(self):
        ref = animation([self.frame(True) for _ in range(8)])
        anim = animation([self.frame(False) for _ in range(16)], per_direction=2)
        frames, warnings, points = classfile.add_weapon(anim, ref, self.weapon)
        self.assertEqual(warnings, [])
        for f, p in zip(frames, points):
            self.assertTrue(f.colours, 'every frame gets the weapon')
            xs = [x for x, _ in f.colours]
            self.assertGreaterEqual(min(xs), 11, 'from the hand to the right')
            self.assertTrue(all(abs(y - 10.5) <= 2 for _, y in f.colours), 'along the hand row')
            self.assertLess(abs(p[2] % 360) if p[2] % 360 < 180 else 360 - p[2], 20, 'pointing right')
            self.assertEqual(p[3], 0)

    def test_hand_points_file_round_trip_and_override(self):
        ref = animation([self.frame(True) for _ in range(8)])
        anim = animation([self.frame(False) for _ in range(16)], per_direction=2)
        _, _, points = classfile.add_weapon(anim, ref, self.weapon)
        path = os.path.join(self.tmp, 'h.json')
        classfile.write_hand_points(path, points, 2, 's_merc/s_p_brth.sti')
        given = classfile.read_hand_points(path)
        self.assertEqual(sorted(given), list(range(8)))
        self.assertEqual(given[3][1], points[7])
        given[0] = [None, [2.0, -2.0, 90, 0]]       # row 0: frame 0 no weapon, frame 1 held pointing down
        frames, _, out = classfile.add_weapon(anim, ref, self.weapon, hand_points=given)
        self.assertEqual(frames[0].colours, {})
        self.assertIsNone(out[0])
        self.assertEqual(out[1], [2.0, -2.0, 90, 0])
        ys = [y for _, y in frames[1].colours]
        xs = [x for x, _ in frames[1].colours]
        self.assertGreater(max(ys) - min(ys), max(xs) - min(xs), 'drawn downwards')
        given[0] = [None]
        with self.assertRaises(classfile.WeaponError):
            classfile.add_weapon(anim, ref, self.weapon, hand_points=given)

    def test_bad_hand_points_file(self):
        path = os.path.join(self.tmp, 'bad.json')
        with open(path, 'w') as fh:
            json.dump({'rows': {'0': [[1]]}}, fh)
        with self.assertRaises(classfile.WeaponError):
            classfile.read_hand_points(path)


class Output(unittest.TestCase):
    def test_sheet_mask_and_json(self):
        tmp = tempfile.mkdtemp()
        anim = animation([soldier_frame() for _ in range(16)], per_direction=2)
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(tmp)))
        path = os.path.join(tmp, 'anims', 'x_smg.png')
        mask_path, json_path = classfile.write_class_file(path, frames, anim.palette, 2)
        self.assertEqual(mask_path, os.path.join(tmp, 'anims', 'x_smg.mask.png'))
        with open(json_path) as fh:
            meta = json.load(fh)
        self.assertEqual(meta['animation'], {'framesPerDirection': 2})
        self.assertEqual(len(meta['frames']), 16)
        fr = meta['frames'][0]
        self.assertEqual((fr['w'], fr['h'], fr['offsetX'], fr['offsetY']), (frames[0].w, frames[0].h, -5, -10))
        self.assertEqual(meta['frames'][2]['y'], meta['frames'][0]['h'] + 1, 'one row per direction')
        sheet = Image.open(path)
        mask = Image.open(mask_path)
        self.assertEqual(sheet.mode, 'RGBA')
        self.assertEqual(sheet.size, mask.size)
        x0, y0 = fr['x'], fr['y']
        self.assertEqual(sheet.getpixel((x0 + 5, y0 + 18)), classfile.SHADOW_RGBA)
        self.assertEqual(mask.getpixel((x0 + 5, y0 + 18)), 0)
        self.assertEqual(mask.getpixel((x0 + 5, y0 + 5)), VEST)
        self.assertEqual(mask.getpixel((x0 + 11, y0 + 10)), SKIN)
        gx, gy = next(iter(frames[0].colours))
        self.assertEqual(sheet.getpixel((x0 + gx, y0 + gy)), GUN_RGB + (255,))
        self.assertEqual(mask.getpixel((x0 + gx, y0 + gy)), 0)
        self.assertEqual(sheet.getpixel((x0, y0))[3], 0)

    def test_muzzle_file(self):
        tmp = tempfile.mkdtemp()
        anim = animation([soldier_frame(gun=(i != 3)) for i in range(16)], per_direction=2)
        frames, _ = classfile.redraw(anim, classfile.Weapon(weapon_file(tmp)))
        path = classfile.write_muzzle_file(os.path.join(tmp, 'x_smg.png'), frames, 2)
        self.assertEqual(path, os.path.join(tmp, 'x_smg.muzzle.json'))
        self.assertEqual(classfile.muzzle_path('a/b.sti'), 'a/b.muzzle.json')
        with open(path) as fh:
            d = json.load(fh)
        self.assertEqual(d['framesPerDirection'], 2)
        self.assertEqual(len(d['muzzle']), 16)
        self.assertIsNone(d['muzzle'][3])
        self.assertEqual(d['muzzle'][0], frames[0].muzzle_from_anchor())

    def test_class_file_name(self):
        name = classfile.class_file_name(make_class_file.CLASSES_JSON, 'SMG', 'anims/s_merc/s_n_shot.sti')
        self.assertEqual(name, 'anims/s_merc/s_n_shot_smg.png')
        self.assertEqual(classfile.class_file_name(make_class_file.CLASSES_JSON, 'SMG', 'ANIMS\\S_MERC\\S_N_SHOT.STI'),
                         'anims/s_merc/s_n_shot_smg.png')
        # a file with extra frames: { "file": ..., "extraFrames": 2 }
        self.assertEqual(classfile.class_file_name(make_class_file.CLASSES_JSON, 'M_PISTOL', 'anims/s_merc/s_dblsht.sti'),
                         'anims/s_merc/s_dblsht_mpistol.png')
        with self.assertRaises(classfile.WeaponError):
            classfile.class_file_name(make_class_file.CLASSES_JSON, 'SMG', 'anims/s_merc/s_r_std.sti')
        with self.assertRaises(classfile.WeaponError):
            classfile.class_file_name(make_class_file.CLASSES_JSON, 'NONE', 'anims/s_merc/s_n_shot.sti')

    def test_weapon_errors(self):
        tmp = tempfile.mkdtemp()
        with self.assertRaises(classfile.WeaponError):
            classfile.Weapon(weapon_file(tmp, grip=(9, 1)))
        with self.assertRaises(classfile.WeaponError):
            classfile.Weapon(weapon_file(tmp, extra={'directions': {'8': {'picture': 'gun.png', 'grip': [0, 0]}}}))
        w = classfile.Weapon(weapon_file(tmp, extra={'directions': {'3': {'picture': 'gun.png', 'grip': [2, 2]}}}))
        self.assertEqual((w.view(3).gx, w.view(3).gy), (2.5, 2.5))
        self.assertIs(w.view(4), w.default)

    def test_example_weapon_loads(self):
        w = classfile.Weapon(os.path.join(TOOL_DIR, 'weapons', 'smg_example.json'))
        self.assertIsNotNone(w.default.sample(w.default.gx, w.default.gy))


@unittest.skipUnless(os.path.isfile(os.path.join(DATA, 'Anims.slf')), 'no game data')
class GameData(unittest.TestCase):
    def test_pistol_shot_to_smg(self):
        tmp = tempfile.mkdtemp()
        rc = make_class_file.main(['--data', DATA, '--anim', 's_merc/s_n_shot.sti', '--class', 'SMG',
                                   '--weapon', os.path.join(TOOL_DIR, 'weapons', 'smg_example.json'),
                                   '--out', tmp, '--zoom', '1'])
        self.assertEqual(rc, 0)
        with open(os.path.join(tmp, 'anims', 's_merc', 's_n_shot_smg.png.json')) as fh:
            meta = json.load(fh)
        self.assertEqual(meta['animation'], {'framesPerDirection': 21})
        self.assertEqual(len(meta['frames']), 168)
        self.assertTrue(os.path.isfile(os.path.join(tmp, 'preview', 's_n_shot_smg.anim.gif')))
        with open(os.path.join(tmp, 'anims', 's_merc', 's_n_shot_smg.muzzle.json')) as fh:
            self.assertEqual(len(json.load(fh)['muzzle']), 168)


if __name__ == '__main__':
    unittest.main()
