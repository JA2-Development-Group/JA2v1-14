# Scaling the Blender renders to the game's size: analysis and proposed standard

Date: 2026-12-23. Branch: `Additional_Animations`. Status: **analysis done; the user
decided 2026-12-23 on a trial Tigr-M with the gentle edge** (sections 6 and 7), made that day and checked
in the game 2026-12-24. **S1 decided 2026-12-24: the present edge stays** for all vehicles.

The user's question: which scaling algorithm and which treatment of the alpha channel give the best
vehicles: 1 natural antialiasing, 2 binary alpha, 3 controlled antialiasing.

## 1. What the tools do now

- The renders are 4 times the game's size; `pack_frames.py`, `pack_gear.py`, `pack_wreck.py` and
  `pack_fire.py` scale them with Pillow's **Lanczos** (the Tigr-M by 3.08, the chopper by 3).
- Pillow scales RGBA with **premultiplied** colours, so no dark or light fringe can come from the
  transparent pixels.
- Bodies, turrets, wheels, tracks, guns and wrecks: the alpha is then **cut at 128**: variant 2. Flashes
  and lamp glows keep their soft alpha.
- The colours are graded and put into one palette of up to 253 colours.

The game itself draws full colour PNGs with soft alpha as vehicles already (blended with the ground,
lit, hidden behind walls: `docs/png-images.md`); a palettised PNG is either opaque or transparent.

## 2. The trial

`E:/ToBeMerged/Animations/VEHICLES/downscale/` (`lib.py`, `compare.py`, `anim.py`, `flick.py`,
`kern.py`, `pal.py`, `final.py`): the same renders of the Tigr-M (body, turret, 16 wheel phases) and the
chopper (thin parts), the same size and grade, on the game's own ground tiles, in 16 bit colours, day and
night, with the game's way of zooming (50-300%). A simulation, not the game.

The gentle variant 3 maps the alpha 24-232 to 0-255 (below: gone, above: solid); the strong one 64-192.

## 3. The algorithm

Detail inside the Tigr-M, the plain average (box) = 1:

| Algorithm | Detail | Seen |
|---|---|---|
| nearest | 1.36 | false detail: broken lines, dotted edges |
| bilinear | 0.80 | soft |
| hamming | 0.94 | a little soft |
| bicubic | 0.96 | a little soft |
| box | 1.00 | good |
| **Lanczos (now)** | **1.06** | the sharpest without errors |
| Lanczos + sharpening | 1.24 | crisper, first light and dark outlines |

**Lanczos stays.** Adaptive scaling was not tried: at a factor of 3 nothing is left for it to gain.
The palette is no loss worth noting either: 0.75 of 255 on average.

## 4. The edges

Wheels turning, 4 directions x 16 phases, 2 grounds. "Flicker": the change of the edge pixels a step
beyond the change of the uncut picture; "jumps": edge pixels changing by over 24 of 255 too much.

| Variant | Flicker | Jumps a step |
|---|---|---|
| 2 binary (now) | 0.70 | 8.9 |
| 3 strong (64-192) | 0.39 | 0.4 |
| **3 gentle (24-232)** | **0.20** | **0.02** |
| 1 natural | 0.08 | 0 |

(The measure is against the uncut picture, so variant 1 is near 0 by its nature.)

- **Halo:** none in any variant. An edge pixel has the vehicle's own colour (brightness 68 against 72
  beside it on the Tigr-M, 80 against 75 on the chopper).
- **Steps:** variant 2 shows stairs along the roof, the machine gun and the turret from 125% up, most at
  200-300%. At 50-75% all look alike, the zoom smooths them.
- **Thin parts:** the chopper's fork is broken into blocks by 2, a little faint in 1, whole in 3.
- **Night, light and dark ground:** the same order everywhere.
- **Driving straight** moves the body by whole pixels with one picture, so its outline cannot flicker in
  any variant; only the wheels, tracks, guns and a turning vehicle can.
- **Seams** between the body and the wheels: no ground shines through with soft edges. A correction for
  it was tried and made errors, so none is needed.

## 5. The proposed standard

Lanczos on premultiplied colours, then **variant 3, gentle: alpha 24-232 stretched to 0-255**, saved
as a full colour PNG. Shadows (`_shd`) stay binary palette pictures, the game needs them so.

The price: 4 bytes a pixel in memory instead of a compressed palette picture. The bodies 3-5 MB,
the wheels and tracks 10-29 MB a vehicle (Tigr-M 26, M1A2 29).

The howitzers' elevating gun needs a small code change first: for a full colour gun the game takes
the whole rectangle, not its pixels, when it looks for the gun's top.

The packed files are to be checked in the game: the vehicle behind a wall, the night brightness,
the wheel and turret layers over the body, the highlight.

## 6. Decisions

**S1. The edge. Decided 2026-12-24, after the check in the game: 2, as now,** for all vehicles, present and
future. The trial was of variant 3 gentle; the others were 3 strong and 1 natural.

**S2. First step. Decided 2026-12-23: A,** a trial Tigr-M in its own files, compared in the game with
the present one. The other was: straight into the standard for new vehicles.

## 7. The trial Tigr-M (made 2026-12-23, checked in the game 2026-12-24, not adopted)

1. `pack_frames.py` and `pack_gear.py` have `--soft-edge` (alpha 24-232 stretched to 0-255, full colour
   PNG); without it their output is the same as before, byte for byte. The colours are still the
   palette's, so the two Tigr-Ms differ in their edges only. A half transparent black pixel would be a
   shadow to the game: it becomes (8, 8, 8).
2. Installed beside the present ones: `tigr_soft` and `tigr_soft_tur` with the wheels, shadow, lamp and
   flash files. The wheels are the new ones (docs/wheel-marks-standard.md).
3. The user switches in vehicles.json: `"hull": "anims/vehicles/tigr_soft.sti"`, `"turret":
   "anims/vehicles/tigr_soft_tur.sti"`, both together, then restarts the game.
4. To check in the game: the outline standing, driving and turning, zoom 50-300%, day and night, behind
   a wall, the highlight, the wheels and turret over the body, the wreck beside it.
5. Not adopted (S1): the tools' default, the other vehicles and the howitzers' gun stay as they are;
   `--soft-edge` stays in the tools as an option.
