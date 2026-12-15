# Weapon redraw

A developer tool (Python + Pillow): it changes the weapon a soldier holds in an
animation, automatically. In JA2 the weapon is not
a separate graphic: it is painted into every frame of the soldier animation
together with the arms and the body. The tool finds the weapon in each frame,
measures where it is and how it is held, erases it and draws another weapon
shape in its place. It is independent of the engine and not part of the build.

It has two parts:

- `make_class_file.py` writes **weapon class files** for the game
  ([docs/weapon-class-animations-plan.md](../../docs/weapon-class-animations-plan.md),
  stage 2): a base animation file with a weapon picture drawn in, as the full
  colour PNG the game loads instead of the class STI;
- `preview.py`, the first prototype, tried on `s_merc/s_r_std.sti` (regular male
  standing with a rifle): it draws a made-up rifle shape and writes comparison
  pictures only.

## Class files: `make_class_file.py`

    python -I -B make_class_file.py --anim s_merc/s_n_shot.sti --class SMG --weapon weapons/smg_example.json --out out

writes, for the SMG class of `assets/externalized/weapon-class-animations.json`
(the class file of `anims/s_merc/s_n_shot.sti` there is
`anims/s_merc/s_n_shot_smg.sti`):

| File | Content |
|---|---|
| `out/anims/s_merc/s_n_shot_smg.png` | full colour sheet, one row per direction |
| `out/anims/s_merc/s_n_shot_smg.mask.png` | colour mask: the character's replaceable indices (hair, skin, vest, pants), 0 elsewhere |
| `out/anims/s_merc/s_n_shot_smg.png.json` | the frames (position, size, offsets) and `"animation": { "framesPerDirection": N }` |
| `out/anims/s_merc/s_n_shot_smg.muzzle.json` | the muzzle pixel of every frame, relative to the frame's anchor (below) |
| `out/preview/s_n_shot_smg.dirs.png` | one frame of every direction: the original (the old weapon taken outlined in magenta) and the new one (its muzzle in a yellow square) |
| `out/preview/s_n_shot_smg.anim.gif` | every frame, the 8 directions: originals above, new ones below |

The game uses the PNG instead of `s_n_shot_smg.sti` (also when no STI exists,
docs/png-images.md); the three files go to `Data/Anims/S_MERC/` (or a mod) after
checking the previews. The game takes a class file only if it has the same
number of frames per direction and directions as its base file (stage 1 of the
plan); the tool keeps the frames of the base file.

| Option | Default | Meaning |
|---|---|---|
| `--data` | `E:/JA2_Release1/Data` | game data directory with `Anims.slf` and `Binarydata.slf` (preview outfit) |
| `--anim` | (required) | the base animation inside `Anims.slf`, or an `.sti` file |
| `--weapon` | (required) | the weapon definition (`.json`, below); not with `--keep-weapon` |
| `--class` | | the weapon class; names the output file from `weapon-class-animations.json` |
| `--classes` | `assets/externalized/weapon-class-animations.json` | the class file list |
| `--name` | | output PNG path instead of the name from `--class` |
| `--out` | `out` | output directory |
| `--behind` | none | directions where the weapon is behind the body |
| `--level` | `0.8` | 0-1: how far the aimed weapon turns towards the direction of the shot |
| `--level-dir` | | `ROW=V`: `--level` for one row (direction), repeatable; `2=1` makes the shot to the right exactly level |
| `--length-dir` | | `ROW=K`: the weapon drawn K times as long in that row (direction), repeatable; `4=0.5` for a long gun pointing at the viewer |
| `--other-weapon` | | `FILE.json:FRAMES`: another weapon definition drawn in those frames within each direction, e.g. the bipod down only while lying and shooting (`s_r_prn` frames 19-28; 0-2 going down, 3-18 crawling) |
| `--steady` | `0.75` | 0-1: how much of the aimed weapon's up-down turn between frames is taken away |
| `--no-weapon` | | frames within each direction (from 0) that show no weapon, e.g. `3-25` or `3,5-9`: copied as they are |
| `--hair-holds` | | a grey group touching the hair counts as held, not only one touching skin (a long gun raised by the head while crawling) |
| `--fill-gaps` | | a frame with no weapon in the hand (hidden by the body, or raised by the head) between frames with one (at most 3 away in its direction) gets a weapon placed between theirs; its old gun and small detached specks of it are erased |
| `--black-weapon` | | a weapon drawn mostly in the black outline index (203, under a quarter greys) and held in the hand is found too (`s_r_swat`: the rifle at the eyes) |
| `--hidden-weapon` | ROWS | rows 0-7 where a long gun is mostly hidden by the head (`s_r_swat` rows 1 and 7; row 7: the back turned, the rifle at the eyes in front): a frame whose hand point lies over 6 px from those of the frames with a weapon just before and after it (which agree) took other greys, left alone (also a run of up to 3 such frames: `s_r_walk` row 0, the belt taken while the rifle stands behind the head); then every frame with only the tip (under 0.6 of the row's median length) or no weapon, between two frames with a whole one, gets one placed between theirs, moving with the head (the middle of the hair); a row is a loop, the frames around one are looked for across its end too (`s_r_swat` row 1: the rifle raised upright behind the head from the last frames to the first) |
| `--one-angle` | ROWS | rows 0-7 where every frame takes the median direction of the row's weapons (`sw_r_std` rows 0, 3, 4: a breathing animation barely moves, but the long gun mostly hidden by the body gives another axis in each frame) |
| `--two` | | a gun in each hand (the dual shot files): both replaced, see "Two guns" below |
| `--muzzle-to-shot` | | a row whose weapons point clearly against its shot (mean cosine below -0.3) is turned round: long guns held across the body (the rifle files) |
| `--move-flash` | | a muzzle flash drawn in a frame (the yellow ramp, palette 1-10) moves from the old muzzle to the new one |
| `--scale` | `1`, with `--two` `0.75` | the weapon drawn this many times its size |
| `--pair-frames` | | with `--two` or `--keep-weapon`: 2 frames added per direction, both guns firing |
| `--keep-weapon` | | two guns found as with `--two` but not replaced (the machine pistol class) |
| `--preview` | `<out>/preview` | preview directory |
| `--zoom` | `3` | zoom of the previews |
| `--frame` | `10` | frame within each direction on the direction sheet |

### The weapon

A picture of the weapon in full colour, seen from the side, the muzzle to the
right, at game scale (as long as it looks from the side in the game), with a
transparent background, and a JSON next to it:

```json
{
  "picture": "smg_example.png",
  "grip": [3, 4],
  "muzzle": [15, 3],
  "scale": 1.0,
  "directions": { "3": { "picture": "smg_example_3.png", "grip": [3, 4] } }
}
```

| Key | Meaning |
|---|---|
| `picture` | the side view, used in every direction without its own picture |
| `grip` | the pixel `[x, y]` the hand holds; the weapon's axis is the picture row through it |
| `muzzle` | the pixel `[x, y]` the bullet leaves from (optional: the middle of the rightmost opaque column) |
| `scale` | screen pixels per picture pixel (optional, 1) |
| `directions` | optional own pictures for directions 0-7 (each with `picture`, `grip`, `scale`) |

`weapons/smg_example.png` is a small made-up SMG (16 x 9 pixels) for trying
the tool; `weapons/shotgun_example.png` a made-up pump shotgun (32 x 7: the
side view rifle's length + a longer barrel and tube magazine, the grip as the hands on
the rifle), a placeholder until the real pictures are drawn;
`weapons/rifle_example.png` a made-up rifle (37 x 10: the sniper
rifle without the longer barrel, in the sniper rifle's black and dark greys), also a
placeholder, and
`weapons/lmg_example.png` a made-up light machine gun (49 x 12: a
perforated barrel jacket, a muzzle block, a solid stock, an ammo box with the
belt under the receiver, no front sight; black and dark greys 20-50), also a
placeholder, and
`weapons/lmg_bipod.png` the same with the bipod down (49 x 19);
`weapons/sniper_example.png` a made-up sniper rifle (42 x 10: a scope on
rails, a long barrel with a muzzle brake, a grey and black stock, a wide box
magazine; black and dark greys 16-50 as the game's own rifle, no coloured scope
lenses), also a placeholder, and `weapons/sniper_bipod.png` the same rifle
with the bipod down (42 x 13), drawn only while lying and shooting.

### How a frame is made

1. **Old weapon.** The grey pixels (indices 197-202 and their 203 edge) as in
   the prototype (below), but the group held in the hand (touching skin) is
   taken, not the biggest one, and blobs on its line count only within 6 pixels:
   a pistol is small and the body has other greys (e.g. near the other hand).
   A frame where no grey group touches the hand (skin or hair) shows no
   weapon (the greys are the belt or the boots), unless a group lies within 6
   pixels of a held weapon of a frame at most 2 away in its direction (the
   weapon briefly behind the body). Frames named by `--no-weapon` are not
   searched at all: where the belt touches the hand it would pass as a weapon.
2. **The same weapon through the frames.** Of the grey groups touching skin in
   each frame, the chain through the frames of a direction is taken that has
   the most weapon pixels less 1 pixel for every pixel the hand point jumps
   more than 3 pixels from frame to frame (in the frames' common anchor, the
   offsets): a grey patch elsewhere on the body loses even where it is bigger.
   A frame whose weapon is more than 1.5 times as long as the median of its
   direction is cut to the pixels within 1.2 medians of the hand.
3. **Placement.** The axis (PCA) of the old weapon, the muzzle away from the
   vest and pants, the hand point where the weapon touches skin (else the end
   near the body). Within a direction the muzzle points the same way: a frame
   pointing against the sum of the others is turned round (a weapon over the
   body, towards or away from the viewer, has no clear far end). A frame
   turned more than 60 degrees from the mean of its 2 + 2 neighbours takes
   their direction (a few greys give a wrong axis). The picture's grip goes to the hand point, its row along the
   axis, its top up on the screen (a weapon pointing left is mirrored, not
   turned upside down).
4. **Level and steady.** The old pistol is drawn raised and swings up and
   down while firing; a longer weapon makes that look exaggerated, and the
   bullets fly level. In each direction the aiming frames (the weapon within
   75 degrees of the screen direction of a level shot, below) turn about the
   hand: their mean angle moves `--level` (0.8) of the way to
   the shot's direction, and each frame's own turn from the mean is cut by
   `--steady` (0.75). A frame between the first and the last aiming frame that
   points further away (a wrong axis) gets the mean; the frames with the arm
   hanging stay as they are. `--level 0 --steady 0` follows the old weapon.

   The rows (directions) of an animation file are not the world directions:
   row = world direction + 1 (`OneCDirection()`, `Isometric_Utils.h`), and the
   world's north is up right on the screen (2:1 tiles). `--level-dir` and
   `--behind` count rows:

   | Row | World direction | Shot on the screen | Clock |
   |---|---|---|---|
   | 0 | NORTHWEST | up (away from the viewer) | 12 |
   | 1 | NORTH | up right | about 2 |
   | 2 | NORTHEAST | right | 3 |
   | 3 | EAST | down right | about 4 |
   | 4 | SOUTHEAST | down (towards the viewer) | 6 |
   | 5 | SOUTH | down left | about 8 |
   | 6 | SOUTHWEST | left | 9 |
   | 7 | WEST | up left | about 10 |
5. **Foreshortening.** Along the axis the picture is shortened by the median
   length of the old weapon in that direction over the longest direction (the
   side view); across the axis it keeps its size.
6. **Erase and draw.** The old weapon is erased as in the prototype; the
   picture is sampled 4 times per pixel (a pixel is drawn when 2 samples hit
   it, in their commonest colour). Skin and hair stay over it; in the
   `--behind` directions it is drawn only on empty, shadow or old weapon pixels.
   Where it sticks out of the frame, the frame grows and its offsets move with
   it.
7. **Output.** Body pixels keep the colours of the base file's palette, the
   replaceable ones also go to the mask (the game paints them with the
   character's colours), the shadow (254) becomes black with alpha 110, the
   weapon has the picture's colours.

A frame where no weapon is found is copied unchanged (a warning names it).

### The files made for the game (stage 4)

The SMG class of the regular male body (`s_merc`), all with
`--weapon weapons/smg_example.json --level-dir 2=1 --class SMG`:

| Base file | Animation | Extra options |
|---|---|---|
| `s_n_shot` | standing shot | |
| `s_n_c_ai` | crouched shot | |
| `s_n_prne` | going prone, crawling, prone shot | `--no-weapon 3-25` (lying and crawling: the pistol is not drawn, the greys are the belt and the boots) |
| `s_p_shlo` | low shot | |
| `sw_n_shot` | shot in water | |

The SHOTGUN class, from the rifle files, all with
`--weapon weapons/shotgun_example.json --muzzle-to-shot --move-flash`
(not in the game yet: no class entries):

| Base file | Animation | Extra options |
|---|---|---|
| `s_sr_aim` | standing aim and shot | `--level-dir 2=1` |
| `s_cr_aim` | crouched aim and shot | `--level-dir 2=1` |
| `s_r_prn` | prone, crawling, prone shot | `--level-dir 2=1 --hair-holds --fill-gaps` |
| `s_shtlo` | low shot (the gun points down) | `--level 0 --steady 0` |
| `sw_sr_aim` | standing shot in water | `--level-dir 2=1` |
| `s_r_std` | standing at rest (breath) | `--level 0 --steady 1`, no `--muzzle-to-shot --move-flash` |
| `s_r_c` | crouching and crouched at rest | `--level 0 --steady 1 --hair-holds --fill-gaps`, no `--muzzle-to-shot --move-flash` |
| `s_r_walk` | walking | `--level 0 --steady 1 --hidden-weapon 0`, no `--muzzle-to-shot --move-flash` |
| `s_r_swat` | sneaking (walking crouched) | `--level 0 --steady 1 --hair-holds --fill-gaps --black-weapon --hidden-weapon 1,7`, no `--muzzle-to-shot --move-flash` |
| `s_r_run` | running | `--level 0 --steady 1 --hair-holds --fill-gaps --hidden-weapon 1`, no `--muzzle-to-shot --move-flash` |
| `sw_r_walk` | walking in water | `--level 0 --steady 1 --hidden-weapon 0`, no `--muzzle-to-shot --move-flash` |
| `sw_r_std` | standing in water at rest | `--level 0 --steady 1 --one-angle 0,3,4`, no `--muzzle-to-shot --move-flash` |

The SNIPER_RIFLE class (weapon type `SN_RIFLE`), the same files and
options as the shotgun with `--weapon weapons/sniper_example.json` and
`--length-dir 4=0.5` (pointing at the viewer the long rifle would reach the
knees); `s_r_prn` also with `--other-weapon weapons/sniper_bipod.json:19-28`
(the bipod down while lying and shooting, not while going down or crawling).
`--hair-holds --fill-gaps` in `s_r_prn`: while going down and crawling the
rifle is held up by the head or hidden by the body (frames 0-3, 10-12); the
old one is erased and the new one stays at the hand.

The RIFLE class (weapon type `RIFLE`, plain rifles), the same files and
options as the sniper rifle with `--weapon weapons/rifle_example.json`
and no `--other-weapon` (no bipod while lying).

The LMG class (weapon type `LMG`), the same files and options as the sniper
rifle with `--weapon weapons/lmg_example.json`, `s_r_prn` with
`--other-weapon weapons/lmg_bipod.json:19-28` (the bipod while lying and
shooting). Assault rifles keep the original long gun animations for now.

The rocket launchers (internal type `LAW`, [docs/rocket-launcher-animations-plan.md](../../docs/rocket-launcher-animations-plan.md)),
`weapons/law_example.png` (28 x 5: the launcher of the game's LAW shot,
`s_law` frame 8 facing right, the part hidden by the head filled in) on the
rifle files of standing, walking, running, crouching, sneaking, prone and
water, all with `--level 0 --steady 0` (no aiming files: the launcher keeps
the rifle's angle):

| Base file | Animation | Extra options |
|---|---|---|
| `s_r_std` | standing | |
| `s_r_walk` | walking | |
| `s_r_run` | running | |
| `s_r_c` | crouching | `--hair-holds --fill-gaps` |
| `s_r_swat` | sneaking | `--hair-holds --fill-gaps --black-weapon --hidden-weapon 1,7` |
| `s_r_prn` | going prone, crawling | `--hair-holds --fill-gaps` |
| `sw_r_std` | standing in water | |
| `sw_r_walk` | walking in water | |

### Two guns: `--two`, `--pair-frames`, `--keep-weapon`

For the dual shot files (`s_dblsht`, `sw_dblsht`: a pistol in each hand) and
[docs/dual-burst-simultaneous-plan.md](../../docs/dual-burst-simultaneous-plan.md):

- **Finding the two pistols.** The light greys (indices 189-196) of the
  pistols count as weapon greys too; a blob is all light or all dark greys,
  and a blob lying on the clothes (at least 75 % of the pixels around it vest,
  pants or boots, under 15 % empty: the belt) is left out before the blobs are
  grouped, so a belt next to a hand does not join its pistol. The two biggest
  held groups are the two guns; one group is cut in two: into its two biggest
  connected pieces when they lie further apart across the shot than along it
  (two pistols one above the other), else into two straight lines (two
  pistols close together). The two are ordered across the shot, so each is
  followed through the frames of its direction on its own.
- **Drawing.** Both are replaced by the weapon at `--scale` 0.75 (two guns at
  once look smaller). The muzzle point is the middle of the two muzzles, but
  in the frames of a single-hand shot it is the firing gun's.
- **The flash.** The dual shot files draw the flash in the frames (palette
  index 9): the first frame of a direction with it is the right-hand shot, the
  second the left-hand shot (script frames 17 and 21 of the standing file).
  The gun nearest the right-hand flash is the right hand's. With `--two` the
  flash of each single-hand shot moves from its base (the flash pixel nearest
  the old gun) to the new gun's muzzle. A frame with fewer than 3 flash
  pixels is no shot frame (single yellow pixels of the body). A direction
  whose shot frames have no yellow flash but one in light grey (palette 190:
  `m_dblsht`/`mw_dbl` direction 7, `f_dblsht`/`fw_dbl` direction 6) gets it
  recoloured to the flash colour first, so it is no gun.
- **`--pair-frames`.** 2 frames are added after each direction's frames
  (25 -> 27): copies of the right-hand shot frame with both flashes, the
  right-hand shot's at the right gun and the left-hand shot's at the left
  gun; the second pair frame keeps only the half of each flash nearest the
  muzzle (the flash fading). Muzzle point: the right gun's in the first, the
  left gun's in the second. The tool prints the `"extraFrames"` note for
  `weapon-class-animations.json`.
- **`--keep-weapon`.** The machine pistol class: the frames stay as they are
  (today's pistols), only the pair frames and the muzzle points are new; in
  the pair frames the left-hand flash moves as the left pistol moved between
  its shot frame and the right-hand shot frame.

    python -I -B make_class_file.py --anim s_merc/s_dblsht.sti --two --pair-frames         --weapon weapons/smg_example.json --level-dir 2=1 --name out/anims/s_merc/s_dblsht_smg.png
    python -I -B make_class_file.py --anim s_merc/s_dblsht.sti --keep-weapon --pair-frames         --name out/anims/s_merc/s_dblsht_mpistol.png

The same for `sw_dblsht` (in water), `sc_dblsh` (crouched) and `s_db_prn`
(prone, 12 -> 14 frames per direction), with the same options. Where only one
gun is found for both hands in a shot frame, `--keep-weapon` leaves that
flash where it is instead of moving it with the other gun.

### The muzzle file

For [docs/bullet-muzzle-start-plan.md](../../docs/bullet-muzzle-start-plan.md)
(bullets drawn from the muzzle, switch `"bullet_from_muzzle"` in `game.json`;
the format and how the game uses it: [docs/png-images.md](../../docs/png-images.md),
"Muzzle points") the tool also writes `<name>.muzzle.json` next to the graphic:

```json
{
  "framesPerDirection": 21,
  "muzzle": [
    [-4, -30], [-5, -30], ...,
    [16, -18], [20, -22], ...
  ]
}
```

One `[x, y]` per frame in the file's order (one line per row / direction), in
screen pixels relative to the frame's anchor, like the frame offsets of the
`png.json` (the anchor is the character's position on the ground); `null` for a
frame where no weapon was found. The point is the weapon picture's muzzle
placed like the picture (grip at the hand, levelled, foreshortened).

### A weapon added to empty hands: `--add-weapon`, `--hands`

For [docs/smg-empty-hand-animations-plan.md](../../docs/smg-empty-hand-animations-plan.md):
a one-handed SMG uses the empty-hand files (`s_n_crch`, `s_n_walk`, `s_n_run`,
`s_n_swat`), which show no gun to replace. `--add-weapon REFERENCE` adds the
weapon instead, held as in REFERENCE, a file with the gun in the hand at rest:

    python -I -B make_class_file.py --anim s_merc/s_n_walk.sti --weapon weapons/smg_example.json \
        --add-weapon s_merc/s_p_brth.sti --name out/anims/s_merc/s_n_walk_smg.png --preview out/preview

- **The reference**, per row: the hand holding the gun, the gun's angle and
  foreshortening. A row where the reference shows no gun (s_p_brth rows 5 and
  7, the pistol hidden by the body) holds the weapon along the shot, behind the
  body when the soldier faces away.
- **The hand** in each frame: the end of an arm (skin pixels farthest from the
  head; the vest has no sleeves), followed through the row relative to the head.
  The weapon's grip goes there, with the reference row's angle (steady).
- **Hand not found** (hidden by the body) for up to 3 frames: a weapon placed
  between the neighbours', behind the body. Longer: no weapon.
- **No muzzle file**: these files never fire.

Arms and bodies merge too often for the search to be right everywhere
(crouching, sneaking), so every run also writes, to the preview directory:

- `<name>.hands.json`: the weapon of every frame, one frame a line, `null` for
  none, else `[x, y, degrees, behind]`:
  - `x, y`: the grip in pixels from the frame's anchor (as the offsets);
  - `degrees`: the angle on the screen (0 right, 90 down);
  - `behind`: 1 to draw the weapon behind the body.
- `<name>.hands.png`: all frames, a row per direction, each frame labelled with
  its number and grip:
  - the grip as a red square, with a yellow line along the weapon;
  - the anchor as a blue cross, plus a blue dot every 5 pixels to read
    positions (darker every 10).

Correct the wrong frames in the JSON and run again with `--hands FILE`.
- The rows given there take their grips from it, without searching.
- In an entry, a missing angle takes the reference row's and a missing `behind` is 0.
- A row whose reference shows no gun needs the angle.

`--fixes JSON` (`{"row": {"frame": [dx, dy, degrees]}}`) nudges single weapons
instead.

The 12 SMG files of the plan are made by `hands/make_smg.sh [OUT]` from the
corrected hand points files in `hands/`. Every body takes the `s_merc`
reference: in `m_p_brth` and `f_p_brth` the search takes the belt for the
pistol in some rows.

### Tests

    py -3 -m unittest discover -s tools/weapon_redraw/tests -v

Synthetic frames for the drawing rules and the output files; with the game's
`Anims.slf` (in `E:/JA2_Release1/Data` or `JA2_DATA`) also the whole
`s_n_shot.sti` -> SMG run.

## Prototype: `preview.py`

    python -I -B preview.py --data E:/JA2_Release1/Data --out out

| Option | Default | Meaning |
|---|---|---|
| `--data` | `E:/JA2_Release1/Data` | game data directory with `Anims.slf` and `Binarydata.slf` |
| `--anim` | `s_merc/s_r_std.sti` | the animation inside `Anims.slf` |
| `--out` | `out` | output directory |
| `--zoom` | `4` | nearest-neighbour zoom of the pictures |
| `--behind` | `0,7` | directions where the weapon is carried behind the body |
| `--anim-dirs` | `2,5` | directions shown in the animated GIF |
| `--frame` | `0` | frame within each direction shown in the pictures |

Output:

- `masks.png` - the first frame of every direction: the weapon pixels found
  (magenta), the pixels touching the hands (yellow) and the weapon's axis
  (cyan);
- `compare_dirs.png` - per direction: original | weapon erased | new weapon;
- `compare_anim.gif` - every frame of `--anim-dirs`, original next to new.

The soldier is drawn with a fixed outfit (`BROWNHEAD`, `PINKSKIN`, `greyVEST`,
`GREENPANTS`), without the game's lighting.

## How the prototype works

Files:

- `ja2sprite.py` - readers for SLF archives, 8-bit ETRLE STCI sprites and the
  palette replacements of `ja2pal.dat`;
- `weapon.py` - weapon detection, erasing and drawing;
- `preview.py` - the prototype's command line tool;
- `classfile.py`, `make_class_file.py` - the class files (above); they read the
  STI with `tools/sti_editor/sti.py` and write the sheet the way its
  `png-sheet --mask` does.

The soldier sprites use fixed palette index ranges, which makes the weapon
separable from the body:

| Indices | Use |
|---|---|
| 245-250 | hair (replaced) |
| 235-244 | skin (replaced) |
| 220-234 | vest (replaced) |
| 205-219 | pants (replaced) |
| 173-187 | boots (brown ramp) |
| 197-202 | the weapon (grey ramp) |
| 203 | darkest grey: the weapon's edge, also the outline of the body |
| 254 | shadow |

Steps, per frame:

1. **Mask.** The blobs of grey indices 197-202. The weapon is the biggest group
   of blobs lying within 5 pixels of each other (a hand over the gun splits
   it), plus blobs further away on the weapon's line (a cut-off muzzle), plus
   the index-203 pixels touching them.
2. **Axis.** The principal axis of the mask (PCA): centre, angle, length. The
   muzzle is the end away from the centre of the vest and pants pixels. The
   grip is where the mask touches skin pixels.
3. **Erase.** Weapon pixels mostly surrounded by body pixels (at least 4 of 8
   neighbours) take the commonest body index around them, the body seen behind
   the gun; the others become transparent.
4. **Draw.** The new shape is defined in the weapon's own frame (along the
   barrel and across it, in pixels) and rasterised with 4 samples per pixel,
   from the old stock end, at the old angle, 1.35 times the old length (the
   isometric foreshortening comes with the old length). The prototype draws a
   long rifle with a scope and a magazine, shaded with the same grey indices.
   Skin and hair stay over it (the hands hold it). In the `--behind`
   directions it shows only where nothing else is drawn.

## Known limits

- The ground shadow still has the old weapon's shape (class files too).
- In the back views (directions 0 and 7) only a small part of the weapon is
  visible, so its axis is less reliable; which directions are "behind" is
  given by hand.
- Erasing guesses the body behind the gun from its neighbours; larger hidden
  areas (an arm partly behind the gun) are not rebuilt.
- The shape is drawn flat, without the weapon's own 3D turn in the isometric
  directions, and the outlines are simpler than hand-made pixel art.
- Class files: tried on `s_merc/s_n_shot.sti` (regular male, one-handed pistol
  shot, 21 frames x 8 directions); other files and body types not yet. In the
  frames with the arm down (start and end of the shot) the pistol points
  downwards and the picture follows it; a weapon seen from the muzzle or the
  stock end (towards or away from the viewer) is only shortened, not drawn
  from the front.
