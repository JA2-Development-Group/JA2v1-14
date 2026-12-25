# The vehicles' common colour standard

Analysis and trial of 2026-12-23. Two versions, A and B, were made for the 2S19 Msta-S, the Tigr-M
and the M923A2 and compared in the game. **The user's choice: B** (the Msta-S at `"brightness"` day
1.0). The Tigr-M and the M923A2 stayed flat in it, so their paint was corrected too (section 4);
the T-90 and the M1A2 follow in B. **Checked in the game by the user 2026-12-23.**

## 1. Why three vehicles look washed out

The user's screenshot: the Msta-S, the Tigr-M and the M923A2 are grey, cool and flat beside the
T-55, T-90, M1A2, M1025 and Paladin. The cause is the last step, the colours given in packing:

| Vehicle | Colours from | Result |
|---|---|---|
| M1A2, Paladin | `--grade ja2`: warm, darker shadows | fits |
| T-55, T-90 | `--match-colours` a photograph in warm light | fits |
| 2S19 Msta-S | `--match-colours` its own flat base colour texture | no real black: a grey haze |
| Tigr-M, M923A2 | `--match-colours` a cool, grey preview picture | cool, pale |

Direction 8 in the light of the screenshot (darkest 2 % / brightest 2 %; red / blue):

| Vehicle | Dark / bright | Red / blue |
|---|---|---|
| 2S19 | 0.22 | 1.21 |
| Tigr-M | 0.12 | 1.20 |
| M923A2 | 0.14 | 1.24 |
| T-90 | 0.07 | 1.51 |
| M1A2 | 0.08 | 1.95 |

Not the cause:

- **textures**: T-55, T-90, 2S19, Tigr-M and M923A2 are alike (chroma 8-11), and so are their raw
  renders (chroma 7-10, red / blue 1.07-1.12);
- **light, camera, Color Management**: one script for all (white sun 4.0, grey world 0.35, Standard,
  no look, exposure 0, gamma 1);
- **downscaling**: the same for all;
- **the game**: multiplies every palette alike (about 0.9 on the screenshot), then by `"brightness"`,
  which darkens and does not change the hue.

For the Tigr-M and the M923A2 the paint counts as well, more than first thought: their roughness was
set to 0.85, matt, in place of the models' own maps (about 0.5, as the others'); no grade can bring
back reflections that are not in the render (section 4).

## 2. The standard

- **One grade for every vehicle** in place of a picture each: `--match-colours standard-a` or
  `standard-b` in `pack_frames.py`, `pack_gear.py`, `pack_gun.py`, `pack_fire.py`, `pack_wreck.py`
  (`STANDARDS` in `pack_frames.py`). Black and white come from the vehicle's own frames; saturation,
  tint and gamma are the same for all, so each keeps its camouflage.
- `--brightness` = 1 / the vehicle's day brightness in the game.
- **Blender's light stays.** A warmer, harder light was tried: the shaded sides became too dark.
- **The model's own roughness map** (its middle about 0.5-0.6), never one matt value.
- Before installing: dark / bright at most about 0.15; red / blue at least 1.3 for green paint,
  about 1.7-2.0 for desert paint.

| | A, gentle | B, full |
|---|---|---|
| black point (x darkest 2 %) | 0.35 | 0.5 |
| white (brightest 2 %) | 145 | 152 |
| gamma | 1.3 | 1.4 |
| saturation | 1.15 | 1.35 |
| tint | 1.035, 1, 0.935 | 1.045, 1, 0.915 |

## 3. The files to compare

Work files `E:/ToBeMerged/Animations/VEHICLES/colour_standard` (`pal.py`, `pack.sh`, `install.py`). The palette
of a vehicle is made from its graded hull, turret, wheels, gun and lock together. vehicles.json chooses:

| Vehicle | `"hull"` | `"turret"` | `"gun"` |
|---|---|---|---|
| 2S19 | `2s19_a_rot` / `2s19_b_rot` | `2s19_a_tur` / `2s19_b_tur` | `2s19_a_gun` / `2s19_b_gun` |
| Tigr-M | `tigr_a` / `tigr_b` | `tigr_a_tur` / `tigr_b_tur` | |
| M923A2 | `m923_a` / `m923_b` | | |

Made for a day brightness of 0.75 (2S19) and 1.0 (Tigr-M, M923A2). Shadows, lamps and muzzle
flashes are the present ones under the new names. **The wrecks** follow after the choice.

The T-55, M1025 and Paladin stay as they are (since then: sections 6 and 7).

## 4. The paint's finish, and the T-90 and the M1A2

`tools/blender/paint_finish.py` on the Tigr-M's and the M923A2's models, before the render
(`-- OUT.blend 0.56 1.4 3 0.7 1.4 0.9 2.0`):

- the model's roughness map again, its middle at 0.56 (0.48 gave a white glare on the bonnet);
- the normal map 3 times as strong, the texture's own contrast squared about its middle;
- ambient occlusion and lighter edges / darker seams, made from the mesh, in the paint's colour.

The clarity of the detail (mean difference from the 7 x 7 mean / brightness; directions 20 / 8), in the trial:

| | before | with the finish |
|---|---|---|
| Tigr-M | 0.150 / 0.142 | 0.215 / 0.208 |
| M923A2 | 0.097 / 0.084 | 0.188 / 0.169 |
| T-90, 2S19 for comparison | 0.22-0.24 | |

Only the hulls and the Tigr-M's turret are rendered again; the wheels' pictures stay. The grade is
`standard-c`: B with lighter middle tones (white 178, gamma 1.25, saturation 1.6), as these two are
large plain surfaces.

The T-90 and the M1A2 are packed again from their present renders in `standard-b`: the M1A2 for its
day brightness 0.85; the T-90 1.3 times as bright, as the user made the Msta-S, with
`--highlights 115` against a white glare on its front armour. `pack_fire.py` got `--recoil-only`
and `--brightness`, `pack_gun.py` `--highlights`.

| Vehicle | `"hull"` | `"turret"` |
|---|---|---|
| Tigr-M | `tigr_c` | `tigr_c_tur` |
| M923A2 | `m923_c` | |
| T-90 | `tnk5_b_rot` | `tnk5_b_tur` |
| M1A2 | `tnk4_b_rot` | `tnk4_b_tur` |

Set in vehicles.json with the user's day brightness: 2S19 1.0, T-90 0.85, M923A2 0.85, M1A2 0.85,
Tigr-M 1.0.

## 5. The wrecks

2026-12-23, **checked in the game by the user.** The five wrecks (`2s19_wreck`, `t90_wreck`, `m1a2_wreck`,
`tigr_wreck`, `m923_wreck`) are packed again from their renders in the live vehicle's grade
(`pack_wreck.py --match-colours standard-b | standard-c --frames-from LIVE_RENDER`): the levels are
the live vehicle's, `--saturation` stands in place of the standard's own.

- Saturation 1.3, a warm burnt grey; the M1A2 3.0, as its wreck is the brown one.
- `--brightness` evens them: 2S19 and M923A2 1.55, T-90 and M1A2 1.4, Tigr-M 1.05. The game shows a
  wreck at the live vehicle's day brightness; with it the mean grey is 37-38 for all five (26-49 before).

The file names are the same; the outlines, shadows and places too.

**The M1025's wreck**, the oldest, was blue-grey and flat; the grade alone gave the colour, not the
detail. `tools/blender/m1025_wreck_burn.py` on `hummer/wreck/hummer_wreck.blend`
(`-- OUT.blend 0.42 0.45 0.9 0.7 2`) gives it the Tigr-M's burning (ash, less rust, black windows
and gaps), with occlusion, light edges and dark seams from the mesh; the 8 pictures rendered again, the
shadow pass kept. Packed in `standard-c`, saturation 1.3, brightness 1.08 (for the user's day
brightness 1.3 of the M1025).

**The T-55's and the Paladin's wrecks** (2026-12-23, checked in the game by the user) the same way:
`t55_wreck` in `standard-b`, saturation 1.3, brightness 1.43; `m109_wreck_brown` in `standard-c`,
saturation 3.0, brightness 1.7, as it is the brown one. Mean grey 37 and 38 at the day brightness 0.75
(27 and 21 before). The grey `m109_wreck` is not packed again.

The former wrecks: `E:/JA2_Release1/backup_wrecks_before_colours_2026-12-23`.

## 6. The M1025 dirtied, with dark olive rims

2026-12-23, checked in the game by the user. The user: the M1025 is very clean and smooth; its rims have the
hull's colour, so the dust on them shows only with the vehicle brightened (day 1.3).

`tools/blender/m1025_paint.py` on the model with the marked wheels and on the turret
(`-- OUT.blend G=.965 B=.6 paint=.82 grime=.6 streak=.4 dust=.9 rr=.05 rg=.058 rb=.036`):

- the ochre in the paint itself, no longer in the picture's palette, which yellowed the tyres, the rims
  and the dust as well;
- grime in patches and in streaks down the walls, dust from the ground up;
- occlusion, light edges and dark seams from the mesh, the normal map 2.5 times as strong;
- the rims (radius below 0.1) dark olive under the dust of `wheel_marks.py`, whose colour is now
  `--dust 0.7,0.53,0.32`: the double brightness is not needed any more.

Packed in `standard-c`, in a palette of its own (`m1025_c`, `m1025_c_tur`), for a day brightness of 1.0.
The wreck is drawn at the same brightness: for day 1.0 it is packed at 1.41 instead of 1.08.
Shadows, lamps, muzzle flashes and points are the present ones under the new names. Back to the clean
one: `"hull": "anims/vehicles/m1025.sti"`, `"turret": "anims/vehicles/m1025_tur.sti"`, day 1.3.

## 7. The T-55 and the Paladin

2026-12-24, checked in the game by the user. Packed again from their present renders, 1.333 times as bright for the
day brightness 0.75 of both (`game.json` for the T-55, `vehicles.json` for the Paladin). The mean
brightness stays (T-55) or rises by a tenth (Paladin); the shadows are deeper and the colours fuller.

- **T-55:** `standard-b` with `--highlights 115` against a white glare on the front armour, as the T-90.
- **Paladin:** the new `standard-d`: B with a yellower tint (1.015, 1, 0.865), white 165, gamma 1.45. Its render
  is a pinkish sand, which B left pink; D keeps the yellow sand it had. No `--highlights`: they
  flattened its big plain plates.

| Vehicle | `"hull"` | `"turret"` | `"gun"` |
|---|---|---|---|
| T-55 | `tnk3_b_rot` | `tnk3_b_tur` | |
| Paladin | `m109_b_rot` | `m109_b_tur` | `m109_b_gun` |

The raw renders of the recoil frames are gone, so `_rcl` is recoloured: each colour of the former palette
gets the mean new colour of the pixels it stands for in the turret (T-55) or the gun (Paladin), packed both
ways. Checked on the half of the frames not used for it: mean error 2.9 of 255 (T-55) and 1.9
(Paladin), as much as the palette's own. Shadows, lamps, muzzle flashes and points are the present ones under the new names.
Back to the former colours: the names without `_b`, all of a vehicle's together.

## 8. The AH-64D in American drab

2026-12-25, the user's choice from three trials, **checked in the game by the user.** The user: the real Apache
is a dull, dirty olive with a little ochre and ash grey in it, ours runs into green.

Measured on the hull (red / green, blue / green, saturation):

| | Red / green | Blue / green | Saturation |
|---|---|---|---|
| the reference photograph | 1.00-1.02 | 0.83-0.88 | 0.12-0.17 |
| the game before, `standard-c`, saturation 1.8 | 0.98 | 0.75 | 0.26 |
| the game now, `standard-e` | 1.03 | 0.83 | 0.20 |

Three causes:

- the saturation 1.8 was too much for this paint;
- one tint for all lights made the bright parts cream; on the photograph they are ash grey;
- the game keeps 5 bits of red and blue and 6 of green and cuts the rest off, so a dark colour loses more
  red and blue than green and turns greenish.

`standard-e` is `standard-c` with saturation 1.3 and a tint by light (`'by_light'`: rows of luminance, red, blue; the
luminance is kept), warm in the shadows and nearly neutral in the lights. `'lift'` adds 2 to red and blue
against the cut to 16 bits.

- **The numbers are a little warmer than the photograph's:** taken exactly from it the machine looks plain grey on
  the warm ground of the game.
- **The glass keeps its own hue:** what is blue in the render itself gets neither the tint nor the lift.
- **The palette needs colours for the glass:** its pixels go into the palette's sample as a part of their own.
  Without it the panes were green, violet or grey from one direction to the next.

Only colours changed: outlines, frames, shadows and lamps are the same, under the same names (`ah64*`).

**The gloss.** The first pictures in `standard-e` had `--highlights 115` against a glare: a third of the light above
luminance 115 was kept. The user found the colours the best so far but missed the shine of the first version. Two
strengths were compared in the game on 2026-12-25, and the user chose the weaker one: `'gloss': (115, 2 / 3)`, two
thirds are kept. Luminance of the hull in the game, direction 12:

| | Middle | Brightest 10 % | 5 % | 2 % |
|---|---|---|---|---|
| the first version, `standard-c`, saturation 1.8 | 46 | 139 | 161 | 184 |
| `standard-e`, a third kept: too matt | 46 | 123 | 131 | 139 |
| **`standard-e` now, two thirds kept** | 46 | 131 | 147 | 162 |
| `standard-e`, all kept: as shiny as the first version | 46 | 139 | 162 | 184 |

Hue, middle tones, shadows and glass are the same in all three. `--highlights K` replaces the standard's own gloss.
