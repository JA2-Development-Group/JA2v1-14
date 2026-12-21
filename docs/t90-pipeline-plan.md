# T-90: pipeline plan

Date: 2026-12-14. Branch: `Additional_Animations`. Status: **plan, decisions
T1-T9 all A** (user, 2026-12-14, section 3). Written in Remote Control mode (analysis and plan,
no code).

The road from the generated model `E:/ToBeMerged/Anims/VEHICLES/t90/t90.blend`
to the T-90 in the game with every animation and effect made for the M1A2
Abrams (docs/m1a2-abrams-pipeline-plan.md, all stages done and
game-verified): the 32-direction hull and turret, the code shadow, the muzzle
flash and the gun's recoil frames, the recoil rock, the running gear layer,
exhaust / track dust / shot smoke and dust / shot light, the headlights (cone,
lamp glow, SHIFT+H, LIGHTS ON/OFF, saved) and night brightness.

**The main finding: no new game code is needed.** Every effect was made
universal for the M1A2: per-vehicle data in vehicles.json (`"tank"` look,
`"effects"`) and files next to the vehicle's pictures (`_shd`, `_fla`, `_mgf`,
`_rcl`, `_trk`, `_lgt`, `.offsets.json`, `.muzzle.json`). The T-90 needs
Blender work (the M1A2's scripts adapted to this model), packing with the
existing tools and data. This is what the M1A2 plan section 5 foresaw ("the
T-90 needs only B1, B2, B3 and the passes, about a week").

## 1. The generated model (measured 2026-12-14)

`t90.blend` (407 MB), inspected and rendered with Blender 5.3 in the
background (orthographic views top / side / front / iso, workbench with the
textures):

| | |
|---|---|
| Objects | **one mesh** `Mesh_0`, no parts, no empties, no cameras or lights |
| Size | 1.901 x 0.835 x 0.855 units (X long, Y wide, Z up), the generator's 1.9-unit normalisation, as the M1A2 and the T-55 |
| Front | the gun points to **-X** (as the M1A2: render_tank_32.py `hull_front_deg` 90 fits); right side = +Y |
| Gun | the tube x -0.951 ... about -0.57, axis z about 0.004, about 0.04 thick |
| Hull | x about -0.65 ... 0.85 (**1.50 units**); two fuel drums on the rear plate to x 0.951 |
| Tracks | bottom z -0.42, width y -0.415 ... 0.416 |
| Turret roof | about 0.50 units above the ground; the commander's machine gun and sights above it; **one antenna** up to z 0.435 |
| Running gear | **6 road wheels** a side (correct for the T-90), sprocket at the rear, idler at the front, welded into the hull mesh |
| Mesh | 2 185 983 vertices, **4 372 417 faces** (more than the M1A2's 3.78 M) |
| Material | one material, 3 textures packed: 4096² (base colour), 2048² (metallic / roughness), 4096² (normal), as the M1A2 |
| Look | a clean three-tone camouflage (dark green, olive, sand), "Shtora" dazzler boxes beside the gun, reactive armour blocks; the base colour shows no baked directional light at a first look (checked in B1) |

Against the real T-90 (hull 6.86 m, width 3.78 m, height to the turret roof
2.23 m, length with the gun 9.53 m, so the gun's overhang 2.67 m):

- at 6.86 m / 1.50 units = **4.57 m a unit**: width 0.835 x 4.57 = **3.82 m
  (+1%)**, turret roof about **2.29 m (+3%)**: the proportions are right,
  **no correction needed** (the M1A2 needed width -5.4%, height -5%);
- the gun's overhang in front of the hull is about 0.30-0.34 units =
  **1.4-1.6 m against 2.67 m (about -45%)**: the generator shortened the gun
  much more than the M1A2's (-18%).

## 2. What the T-90 gets, and how

| Effect (M1A2 stage) | T-90 work | New game code |
|---|---|---|
| Hull + turret, 32 + 32 directions (B2) | cut the model (hull / turret / gun), empties, render_tank_32.py model `'t90'`, pack_frames.py | none |
| Code shadow `_shd` (vehicle-code-shadow-plan) | shadow pass + pack_shadows.py | none |
| Muzzle flash `_fla`, gun recoil frames `_rcl` (B4) | `--fire` pass, pack_fire.py; the flash shape for the T-90's 125 mm gun (no muzzle brake, as the M256) | none |
| Roof machine gun flash + muzzle points `_mgf`, `.muzzle.json` | `mg_commander` empty, turret_flashes.py `--mg-points` | none |
| Recoil rock (G2) | game.json `tank_recoil` is common to all tanks | none |
| Running gear `_trk` (B3, G3) | new wheels, sprocket, idler and track bands (6 road wheels), `--gear 8` pass, pack_gear.py; vehicles.json `trackLink` | none |
| Exhaust, track dust, shot smoke / dust / light (G1) | empties -> vehicle_points.py -> vehicles.json `"effects"`: `"exhaust": "diesel"`, points, `muzzleUp` | none |
| Headlights: cone, SHIFT+H, LIGHTS ON/OFF, saved (G4.1, G4.3) | `lampPoints` from the `lamp_L/R` empties | none |
| Lamp glow `_lgt` (G4.2) | lens objects at the lamps, `--lights` pass, pack_gear.py `--lights` | none |
| Night brightness (tank-night-darkening) | vehicles.json `"brightness"` if the default does not fit | none |
| In the game (G5) | tank 4's data: name, armour, fuel, speed, footprint JSD, sound | none (data) |

## 3. Decisions

**Decided by the user 2026-12-14: T1-T9 all A** (as recommended): tank 4
(profile 236, `tnk5_*`); the real size, footprint 9 x 3; the gun lengthened
to 2.67 m; the antenna removed; the fuel drums kept; the Shtora without
light; colours chosen after B2 on two previews; 400 k faces; each pass
installed early under tank 4's names.

**T1. Which slot the T-90 takes.**
- A: **tank 4** (profile 236, `tnk5_*` files, today a T-55 placeholder), as
  decided for the M1A2 (P3 A: "the T-90 later tank 4") *(recommended)*.
- B: another slot (replacing the T-55 or the M1A2).

**T2. Size in the game.**
- A: the real size relative to the T-55 and the M1A2 at the common 1.3 times
  scale (hull 6.86 m: 1.06 x the T-55, 0.87 x the M1A2), footprint **9 x 3
  tiles** as the T-55 (9.6 tiles by the T-55's ratio, 9 is closer than 11)
  *(recommended)*.
- B: the same footprint as the M1A2, 11 x 3 (more room around it, harder in
  narrow streets).

**T3. The gun's length.**
- A: lengthen the gun's overhang in stage B2 to the real 2.67 m (the plain
  barrel stretched, the muzzle end moved, as the M1A2's +20%; here about
  +75%) *(recommended: the T-90's long gun is its look; the flash and the
  muzzle points follow the new end)*.
- B: a middle way, about 2.0 m.
- C: leave it as generated (1.4-1.6 m).

**T4. The antenna.**
- A: remove it (as the M1A2's, P6 A) *(recommended: thin lines flicker in
  small frames and push the frame's height up)*.
- B: keep it.

**T5. The fuel drums on the rear plate.**
- A: keep them (part of the T-90's look; they stay in the hull) *(recommended)*.
- B: remove them (a shorter picture).

**T6. The "Shtora" dazzlers (the two boxes beside the gun with red lenses).**
- A: no light, they stay as painted *(recommended: they are infra-red
  jammers, a red glow would look like lamps)*.
- B: a faint red glow in the lights pass with the headlights.

**T7. Colours.**
- A: decide after stage B2 on two previews, as for the M1A2: the JA2 grade
  (`--own-palette ja2`, the M1A2's choice) or the model's own camouflage
  (`--match-colours`) *(recommended)*.
- B: the JA2 grade now (the same look as the M1A2).
- C: the model's own camouflage now.

**T8. Faces after the decimation.**
- A: **400 k faces** (the M1A2's choice: at the game's size no visible
  difference from the original) *(recommended)*.
- B: 200 k (faster renders, flat panels start to smear).

**T9. Testing the effects early.**
- A: install the renders under tank 4's names as soon as each pass is packed
  (data only, backed up first), so every stage is checked in the game on the
  T-90; the last stage only finishes the data *(recommended, as the M1A2's
  P7 A)*.
- B: everything at the end.

## 4. Stages

Every stage is Blender work (scripts kept in the model's folder, as the
M1A2's in `m1a2_abrams/`) or data; each ends with previews sent to the chat
(away from the PC) and a check in the game (at the PC); commits only on
request. The M1A2's scripts are copied and given the T-90's numbers; where a
number comes from the model it is measured on grid views first
(`b2_views.py` + `b2_grid.py`).

### Stage B1: clean-up (half a day)

**Done 2026-12-14 (from the mobile app, previews sent to the chat), scripts
and files in `E:/ToBeMerged/Anims/VEHICLES/t90/` (b1_decimate.py,
b1_clean.py, b1_preview.py copied from the M1A2's folder):**

- work copy `t90_work.blend` (equal to the generated file, cmp-checked);
- decimated: `t90_work_400k.blend` (4 372 417 -> 400 000 faces, 82 s) and,
  for comparison, `t90_work_600k.blend` (600 000, 79 s);
- the antenna removed (`b1_clean.py`: the mast at x 0.300 y 0.0877, r < 0.009
  from z 0.135 up; 233 / 349 vertices, its base kept; the short sensor at
  x 0.31 y -0.06, up to z 0.25, stays): `t90_work_b1.blend` (400 k),
  `t90_work_b1_600k.blend` (600 k); top of the model now z 0.2515;
- hull measured on the cleaned model: x -0.650 (front fenders) ... 0.875
  (rear fenders), **1.525 units**; the fuel drums to 0.951; **game metres a
  unit 4.06** (= 4.00 x 6.86 / 6.45 x 1.457 / 1.525);
- baked light (`--unlit`): the base colour has no directional light baked
  in, only mild darkening in crevices: **no de-lighting needed**;
- the decimation at the game's size (frame 12, mean difference to the
  original on the tank's pixels, 0-255; the M1A2 by the same measure: 400 k
  2.67, 200 k 4.40): **T-90 400 k 3.84, 600 k 2.82** (renders are
  deterministic: the original twice gives 0.0). The T-90 has more fine
  detail than the M1A2; at 400 k flat panels (the turret's armour blocks)
  show crumpled shading in close-ups; 600 k reaches the M1A2's 400 k
  quality;
- previews: `b1_previews/compare_size.png` (T-55 4.00, T-90 4.06, M1A2 4.49
  at the game's camera), `trial_4_directions.png`, `compare_texture_light.png`,
  `compare_decimate_400_600.png`.

Decided after B1 (user, 2026-12-14): **600 k faces** (T8 changed from A to
600 k: the M1A2's 400 k quality) -> `t90_work_b1_600k.blend`, **the model for
stage B2**. **Stage B1 COMPLETE.**

1. Work copy `t90_work.blend`; the generated file stays untouched.
2. `b1_decimate.py`: 4.37 M -> 400 k faces (T8), keeping the UVs; compared
   with the original at the game's size (`b1_preview.py`).
3. `b1_clean.py`: the antenna removed (T4), its base kept.
4. Baked light check (`b1_preview.py --unlit`): de-light only if the base
   colour has baked directional light.
5. Proportions: no correction (section 1); the exact metres a unit measured
   on the cleaned hull (game metres a unit = the T-55's 4.00 x the hull ratio
   6.86 / 6.45 x the T-55's 1.457 units / the T-90's hull units, about 4.13).
6. Trial render of 4 directions beside the T-55 and the M1A2 at the real size
   ratio; previews to the chat.

### Stage B2: the cut, the empties, the first install (1-2 days)

1. `b2_views.py` / `b2_grid.py`: top, side, front, back views with a 0.1-unit
   grid; the cut measured.
2. `b2_split.py` for the T-90: **Gun** (the tube in front of the mantlet, the
   origin on its axis at the mantlet, child of the Turret), **Turret** (the
   faces above the cut line between the deck and the turret's bottom, within
   the ring; the T-90's turret is low and flat, the reactive armour blocks
   and the Shtora boxes belong to it), **Hull** (the rest, the fuel drums
   included, T5). The deck's hole under the turret noted (`ring` empty).
3. The gun lengthened (T3).
4. Empties: `muzzle` (Gun), `mg_commander` (the 12.7 mm on the turret roof),
   `exhaust` (the T-90's exhaust: the grille on the **left** side of the hull
   above the last road wheels, as all the T-72 family; one or two points),
   `track_L/R_front/rear`, `lamp_L/R` (the headlights on the glacis / front
   fenders), `tail_L/R`, `ring`.
5. Lamp lenses (emissive, hidden in the normal render) at the lamps; the
   Shtora lenses only if T6 B.
6. `b2_export.py`: `t90_hull.blend`, `t90_turret.blend`.
7. tools/blender/render_tank_32.py: a model entry `'t90'` (hull middle, ring
   and turret axis, barrel tip, roof MG tip, `muzzle_reach_m`, `gun_axis`,
   `gun_recoil`, `lamp_place`), as `'m1a2'`.
8. Render 32 + 32 and the shadow pass; pack at `--scale 13/10` (the common
   1.3 times) with `--hull tnk5_rot --turret tnk5_tur`: two colour variants
   (T7); turret_flashes.py for the roof MG's flash and muzzle points.
9. Footprint `TNK5_ROT.JSD` by tools/structure_jsd/make_vehicle_jsd.py (T2:
   9 x 3, `--front 4 --rear 4 --half-width 1`).
10. Installed under tank 4's names (T9), the T-55 placeholder files backed
    up; check in the game: size, colours, turning, the turret, the shadow.

**Done 2026-12-14 (scripts in `E:/ToBeMerged/Anims/VEHICLES/t90/`, adapted
from the M1A2's; previews sent to the chat):**

- `b2_views/full`, `b2_views/zoom` (5 close orthographic views with a
  0.05 grid), measured on `t90_work_b1_600k.blend`: the deck up to z -0.05
  and the turret's bottom from -0.04 (cut -0.045, behind x 0.40 -0.030);
  the gun's bore at y 0, z 0.0035, the mantlet's face x -0.245, the tube's
  half width 0.030; the turret within |y| 0.34, x < 0.52; the deck's hole
  x -0.15..0.30 and the turret's bottom x -0.231..0.372 -> `ring` (0.07, 0,
  -0.045);
- `b2_split.py`: Hull 470 782 faces, Turret 121 162, Gun 7 344 (the fuel
  drums stay in the hull, T5; the Shtora boxes and the armour blocks in the
  turret); the gun lengthened by 0.2927 units (stretch x -0.90..-0.27): the
  muzzle at x -1.2434, overhang 0.593 units = 2.67 m (T3 A);
- empties: `muzzle`, `mg_commander` (-0.1523, 0.1113, 0.19), `exhaust`
  (0.62, -0.40, -0.10, left side), `track_L/R_front/rear` (x -0.40 / 0.62,
  |y| 0.335, z -0.42), `lamp_L/R` (-0.484, +-0.17, -0.115: the round lamps on
  the upper glacis), `tail_L/R` (0.89, +-0.37, -0.09), `ring`; lamp lenses;
- `b2_export.py`: `b2/t90_hull.blend`, `b2/t90_turret.blend`;
- tools/blender/render_tank_32.py: model `'t90'` (hull middle 0.1505 = the
  bounding box with the drums x -0.650..0.951, ring and turret axis 0.07,
  barrel tip -1.2434, `gun_axis` (0, 0.0035), `gun_recoil` 0.067,
  `lamp_place` (-0.488, 0.17, -0.115), `mg_tip`, `muzzle_reach` 5.66 m ->
  render.json 4.06 m a unit);
- render 32 + 32 and the shadow pass (`b2/render`, `b2/render_shadow`,
  64 + 64 frames); packed at `--scale 13/10` as `tnk5_rot` / `tnk5_tur`
  (hull up to 256 px wide, turret 261) in two colour variants (T7):
  `b2/game_ja2` (`--own-palette ja2`) and `b2/game_own` (`--match-colours
  b2/base_colour.png --saturation 1.0`, the model's 4096 base colour
  texture); `--sti` with the installed placeholder `tnk5_tur.sti`'s palette;
  shadows `b2/game_shadow`; flashes per variant (`turret_flashes.py
  --flash-from TNK2_SHT.STI --flash-scale 13/10 --mg-points
  render_scaled.json --mg-flash-from S_SR_AIM.STI`): `tnk5_tur_fla.sti`,
  `tnk5_tur_mgf.sti`, `tnk5_tur.muzzle.json`;
- footprint `b2/TNK5_ROT.JSD` 9 x 3 (`make_vehicle_jsd.py TNK2_ROT.JSD
  --front 4 --rear 4 --half-width 1`, T2 A);
- `b2/compare_colours.png` (T-55, M1A2, T-90 A and B at the game's size,
  frames 4/12/20/28), `compare_colours_zoom.png`.

**Decided T7 (user, 2026-12-14): B, the model's own camouflage.** The first
`game_own` pack lacked `--own-palette` (then `--match-colours` does nothing:
raw render colours, an RGBA PNG); packed again right in `b2/game_own2`
(`--own-palette ja2 --match-colours b2/base_colour.png --saturation 1.0`:
own palette, a little greener than the preview, `compare_own_fix.png`),
flashes made again on it. **Installed** under tank 4's names in
`E:/JA2_Release1/Data/Anims/VEHICLES` (cmp-checked): `tnk5_rot.png` +
`.png.json`, `tnk5_tur.png` + `.png.json`, `tnk5_tur.sti`,
`tnk5_tur.offsets.json`, `tnk5_tur.muzzle.json`, `tnk5_tur_fla.sti`,
`tnk5_tur_mgf.sti`; new `tnk5_rot_shd.png`, `tnk5_tur_shd.png` (+ json);
`Anims/STRUCTDATA/TNK5_ROT.JSD` 9 x 3. The placeholder's 11 files backed up
in `E:/JA2_Release1/backup_tnk5_placeholder_before_t90_2026-12-14`. **Not
checked in the game yet.**

### Stage B3: the running gear (1-2 days)

1. Measured on one side alone (`b3_gear_view.py`, `b3_zoom.py`): **6 road
   wheels**, the sprocket at the rear, the idler at the front, the track's
   width and thickness; the T-90 has small return rollers on the upper run
   (hidden by the fenders from the game's camera: modelled only if they
   show).
2. `b3_running_gear.py` for the T-90: the templates cut from the model (one
   road wheel, the sprocket, the idler), placed on every axle, the left side
   mirrored; the generated running gear removed from the hull (the fenders
   and the side rubber skirt stay); the track bands with the moving link
   texture; the `running_gear` empty with `phase` and its drivers (one link
   a loop, the road wheels' spokes, the sprocket's teeth).
3. Previews: close-up and the game's size (gif).

**Done 2026-12-14** (`E:/ToBeMerged/Anims/VEHICLES/t90/b3_running_gear.py`,
adapted from the M1A2's; helpers b3_gear_view.py, b3_grid.py, b3_zoom.py
(y range 0.20-0.44), b3_preview.py (4.06 m a unit, hull at -0.1505, z 0.42)):

- measured by circle fits on `b2/t90_hull.blend`: road wheels (dual, y 0.22
  ... 0.37) at x 0.6023, 0.4075, 0.2136, 0.0178, -0.1720, -0.3647, axle z
  -0.315, r 0.087; sprocket (rear) (0.7931, -0.2012), the track wraps it at
  r 0.065, 12 teeth; idler (front) (-0.5371, -0.2336), r 0.060; the track y
  0.228 ... 0.383, its bottom z -0.400 ... -0.420; the hull's side wall
  |y| 0.225 ... 0.25 and the side skirt plate |y| 0.39 ... 0.418 (to z
  -0.22) kept; the return rollers and the top run are under the fender and
  the skirt (not modelled: the band runs straight over the sprocket and the
  idler);
- removed from the Hull (269 507 faces): between the wall (|y| 0.255) and the
  skirt (0.388) everything inside the wheels' circles and below z -0.13;
  between |y| 0.215 and 0.388 the bottom run (z < -0.33) and the slanted
  runs' inner strip (z < -0.24, x > 0.66 or < -0.42); the wheels' inner rims
  behind the new wheels stay;
- templates: road wheel 9 324 faces (the middle wheel, cut above z -0.394),
  sprocket 8 130, idler 6 562; placed on both sides (left mirrored) with
  drivers on `running_gear["phase"]`; the track band: path 3.13 units, **92
  links, pitch 0.0340 units (0.15 m)**; `b3/t90_hull_gear.blend`;
- previews: `b3/new_gear_R_grid.png`, `b3/wall_R_grid.png`,
  `b3/gear_close.gif` (3x, frame 4, 8 phases), `b3/gear_game_x2.gif`.
  **Next: G3 data** (`render_tank_32.py --gear 8` on `b3/t90_hull_gear.blend`,
  pack_gear.py, vehicles.json tank 4 `trackLink`).

### Stage B4: muzzle flash and the gun's recoil (1 day)

1. `render_tank_32.py --fire --resolution 1920` (the long gun's flash needs
   the room, as the M1A2's): `rcl_*` (the Gun moved back along the bore by
   the T-90's stroke, about 0.3 m) and `fla_*` (the fireball ahead of the
   muzzle).
2. `pack_fire.py --turret tnk5_tur --palette-from <installed turret png>
   [--grade ja2] --scale 13/10`: `tnk5_tur_rcl.png`, `tnk5_tur_fla.png` with
   durations; `tnk5_tur_rcl.sti` a copy of `tnk5_tur.sti`.
3. Installed; check in the game: the flash, the gun's recoil, the rock
   (game.json `tank_recoil`, common to all tanks).

**Done 2026-12-14 (before B3, the user asked for the flash first):**

- the user asked for a flash of its own, more irregular than the M1A2's
  (a picture of a real tank's shot: two billowing lobes):
  render_tank_32.py `make_billow_flash` / `update_billow_flash`, chosen by
  the model's `'flash': 'billow'`: 23 ragged puffs (`BILLOW_PUFFS`, fixed,
  no random) in two lobes ahead of the muzzle, the second farther and a
  little up and aside, a neck between; kinds core / fire / smoke; a second
  coarse noise makes bright and dark patches in each puff; fire cools
  yellow -> dark red, the smoke puffs show and fade (`BILLOW_SMOKE_FADE`);
  the same 8 frames and times as the M1A2 (about 0.3 s). The M1A2's flash
  is unchanged. Approved by the user on a preview ("Błysk jest dobry");
- `render_tank_32.py --model t90 --fire --resolution 1920` -> `b4/fire_1920`
  (32 x (6 recoil + 8 flash) frames);
- pack_fire.py got `--match-colours PICTURE --frames-from RENDER_DIR
  --saturation` (the T-90's turret is matched, not graded): the same grade
  worked out again from b2/render; `pack_fire.py b4/fire_1920 b4/game
  --turret tnk5_tur --palette-from b2/game_own2/tnk5_tur.png --match-colours
  b2/base_colour.png --frames-from b2/render --saturation 1.0 --scale 13/10`
  -> `tnk5_tur_rcl.png` (192 frames, its colours equal the turret's),
  `tnk5_tur_fla.png` (256 frames, widest 88 px), `b4/fire_preview.gif`;
- installed (cmp-checked, new files): `tnk5_tur_rcl.png` + json,
  `tnk5_tur_fla.png` + json (the PNG wins over `tnk5_tur_fla.sti`),
  `tnk5_tur_rcl.sti` a copy of `tnk5_tur.sti`. **Not checked in the game
  yet.**

### Stage G3 data: the running gear layer (half a day)

1. `render_tank_32.py --gear 8` on the hull with its new running gear: the
   hull without it and `trk_*` (8 phases), the Hull and a ring holdout.
2. `pack_gear.py` -> `tnk5_rot.png` (the hull without the running gear) and
   `tnk5_rot_trk.png`; vehicles.json tank 4 `"trackLink"` (one link in game
   metres).
3. Check in the game: the tracks moving forwards, backwards, turning in
   place.

**Done 2026-12-14 (user: B, with the data):**

- `render_tank_32.py --model t90 --gear 8` on `b3/t90_hull_gear.blend` ->
  `g3/render` (32 hulls without the running gear + 256 `trk_KK_PP`);
- pack_gear.py got `--match-colours PICTURE --frames-from RENDER_DIR
  --saturation` (as pack_fire.py): `pack_gear.py g3/render g3/game --hull
  tnk5_rot --palette-from b2/game_own2/tnk5_rot.png --match-colours
  b2/base_colour.png --frames-from b2/render --saturation 1.0 --scale 13/10`
  -> `tnk5_rot.png` (the hull without its running gear, widest 255 px),
  `tnk5_rot_trk.png` (256 frames, widest 250 px), `g3/gear_preview.gif`;
- installed (cmp-checked): `tnk5_rot.png` + json replaced (the B2 hull backed
  up in `E:/JA2_Release1/backup_tnk5_t90_before_g3_gear_2026-12-14`),
  `tnk5_rot_trk.png` + json new;
- vehicles.json tank 4: `"effects": {"trackLink": 0.138}` (0.0340 units x
  4.06), the comment says T-90; test `tankVehicleKind` checks it; build OK,
  385 tests passed. **Not checked in the game yet.**

### Stage G1 / G4 data: exhaust, dust, shot, headlights (1 day)

1. `vehicle_points.py` on the hull file prints the empties as vehicles.json
   points; tank 4 gets `"effects"`: `"exhaust": "diesel"`, `unitsPerMetre`
   13, `exhaustPoints`, `trackPoints`, `trackFrontPoints`, `muzzleUp`,
   `trackLink`, `lampPoints`.
2. `render_tank_32.py --lights` (white lamps, red tail lights; the Shtora if
   T6 B) and `pack_gear.py --lights` -> `tnk5_rot_lgt.png`.
3. Check in the game at night: exhaust on the left rear, dust behind the
   tracks, the shot's smoke and light, SHIFT+H with the cone and the glow;
   lamp places corrected if needed (`--lamp-place`, as the M1A2's).

**Done 2026-12-14 (data only, no new game code):**

- `vehicle_points.py` on `b2/t90_hull.blend` (`--middle 0.1505,0
  --front-deg 90 --scale 13/10 --exhaust diesel`, render.json 4.06 m a
  unit): exhaust [-1.91, -1.62, 1.3] (one point, left side), track ends
  [-1.91, +-1.36, 0], fronts [2.24, +-1.36, 0], lamps [2.58, +-0.69, 1.24];
  `muzzleUp` 1.72 (the bore z 0.0035, the ground z -0.42: 0.4235 x 4.06);
  vehicles.json tank 4 `"effects"` with these and `trackLink` 0.138; test
  `tankVehicleKind` checks them; build OK, 385 tests passed;
- `render_tank_32.py --model t90 --lights` on `b3/t90_hull_gear.blend`
  (lenses at the model's `lamp_place`, the tail lights where the file has
  them, 0.89 +-0.37 -0.09) -> `g4/render`; `pack_gear.py g4/render g4/game
  --hull tnk5_rot --lights --scale 13/10` -> `tnk5_rot_lgt.png` (32 frames,
  widest 124 px); preview `g4/lights_preview.png` (day / night);
- installed (new files, cmp-checked): `tnk5_rot_lgt.png` + json. **Not
  checked in the game yet.**

### Stage G5: the T-90 in the game (half a day, data)

1. vehicles.json tank 4: armour (the T-90's is between the T-55's
   `SPECTRA_VEST` and the M1A2's `SPECTRA_VEST_Y`: the user's choice), fuel
   for a diesel (the T-55's 800 / 12 or a little more), speed (a road sector
   in 45-60 minutes), seats 4, `turretStepMs` (the T-90 turns its turret a
   little slower than the M1A2: about 100), brightness if needed.
2. Profile 236 named "T-90" (mercs-profile-names-eng.json), the move sound
   `tank_tracks.wav` (a diesel, no own sound needed).
3. Data copied to `_bin/Release` and E:\Release1\externalized under the
   usual rules (compared first, backed up); docs updated
   (four-tanks-plan.md, blender-render-settings.md, this plan).

**Done 2026-12-14 (data):**

- vehicles.json tank 4: `armourType` `SPECTRA_VEST_18` (the item between the
  T-55's `SPECTRA_VEST` and the M1A2's `SPECTRA_VEST_Y`; one line to change
  if the user wants another), `tacticalFuelPer100Tiles` 900 and
  `fuelPerTravelMinute` 13 (a diesel a little thirstier than the T-55's
  800 / 12), `travelTimePerSector` 50 (between 60 and 45), `turretStepMs`
  100 (half a turn in 1.6 s), seats 4, the move sound `tank_tracks.wav`;
- mercs-profile-names-eng.json: profile 236 "T-90" / "T-90";
- test `tankVehicleKind` checks the armour and the turret's step; build OK,
  385 tests passed; four-tanks-plan.md says tank 4 is the T-90.
  `E:/Release1/externalized` vehicles.json and mercs-profile-names-eng.json
  equal HEAD: the user may overwrite them. **Not checked in the game yet.**
  The T-90 pipeline is complete once checked in the game.

### Roof machine gun flash from Blender (2026-12-14, the user's picture)

For the M1A2 and the T-90 alike (it replaces the S_SR_AIM.STI flash of
turret_flashes.py, which stays as the fallback `_mgf.sti`): a long flame,
narrow at the muzzle, wide at once and tapering to a far point, a white core
and peach edges, wavy and ragged (the user's photo of a machine gun's flash).

- tools/blender/render_tank_32.py `--mg-fire`: `make_mg_flame` (a spindle
  along the turret's forward from the model's `mg_tip`, radius by
  `mg_flame_profile`, a fixed noise for bulges and tongues), three layers
  (orange halo, peach flame, white core), 1.0 m long, 0.11 m radius;
  `MG_FLASH` 4 frames (25 / 30 / 30 / 25 ms, about 0.11 s; each shot of a
  burst starts it again, the frames differ so a burst flickers), the turret
  as holdout -> `mgf_KK_FF.png` + mg.json;
- tools/blender/pack_fire.py `--mg` -> `<turret>_mgf.png` + json (full colour,
  soft alpha, durations); the PNG wins over `<turret>_mgf.sti`;
- `t90/mg/render` -> `tnk5_tur_mgf.png` (128 frames, widest 40 px),
  `m1a2_abrams/mg/render` -> `tnk4_tur_mgf.png` (widest 38 px), both
  `--scale 13/10`; previews `mg/prev_game.png`, `mg/prev_close.png`;
- installed in `E:/JA2_Release1/Data/Anims/VEHICLES` (new files,
  cmp-checked; the `_mgf.sti` files untouched). **Not checked in the game
  yet.**
- the T-55 too (2026-12-14, the user: A, the same flame): `render_tank_32.py
  --model realistic --mg-fire` on `tank_realistic_hull.blend` /
  `tank_realistic_turret.blend` (its `mg_tip`), `pack_fire.py --turret
  tnk3_tur --mg --scale 13/10` -> `tank_realistic/mg/game/tnk3_tur_mgf.png`
  (128 frames, widest 40 px), previews `tank_realistic/mg/prev_game.png`,
  `prev_close.png`; installed (new file, cmp ok; `tnk3_tur_mgf.sti` stays as
  the fallback). Verified in the game 2026-12-14 by the user.

### Shtora glow and its game.json switch (2026-12-14, the user: T6 changed to B)

The user asked for the Shtora's red glow after all, with a true/false switch:

- the lenses measured on a textured front view of `b2/t90_turret.blend`
  (`b2_views/shtora_front.png`): two round lenses in the boxes beside the
  gun, the boxes' front faces at x -0.233 -> model `shtora_place` (-0.234,
  +-0.19, 0.01) in render_tank_32.py;
- render_tank_32.py `--shtora`: `stg_KK.png`, 32 turret directions, a lens
  disc (r 0.020, strength 5) and a halo (r 0.06, 1.6) per lens, faint red
  (1.0, 0.07, 0.03), facing forward with backface culling, the turret and
  gun as holdouts -> `shtora/render`;
- pack_gear.py `--lights --layer stg --hull tnk5_tur --scale 13/10` ->
  `tnk5_tur_stg.png` (32 frames, widest 72 px), preview `shtora/preview.png`;
  installed (new files, cmp-checked);
- game: Animation_Data `TurretShtoraFileName` / `GetTankTurretShtora`
  (`<turret>_stg`, loaded with the turret, its z-strips; NULL without the
  file or with the switch off); RenderWorld draws it unshaded over the turret
  at the turret's direction frame, under the muzzle flash; game.json
  `"tank_shtora_glow": true` (GamePolicy `tank_shtora_glow`, default true;
  shown day and night); unit test of the file name. **Not checked in the
  game yet.**

## 5. Work and order

| Stage | Days |
|---|---|
| B1 clean-up | 0.5 |
| B2 cut, empties, first install | 1-2 |
| B3 running gear model | 1-2 |
| B4 flash and recoil | 1 |
| G3 data: running gear layer | 0.5 |
| G1 / G4 data: particles, headlights, glow | 1 |
| G5 data: the T-90 in the game | 0.5 |
| **Total** | **about 1-1.5 weeks** |

Blender stages can run from the mobile app (previews to the chat); the game
checks need the PC. Rendering times as the M1A2's: about 30 minutes for the
hull and turret with the shadow, 20 for the fire pass, 15 for the running
gear.

## 6. Risks

- The generated turret and hull are one welded shape: the cut line follows
  the T-90's low turret, whose cheeks overhang the deck; faces under the
  overhang may need the M1A2's approach (a cut line z(x) and a filled ring).
- The gun's lengthening by about 75% stretches its texture; the plain tube is
  one colour, so only the bands of the camouflage on it get longer.
- The left-side exhaust: if the model has no visible grille there, the point
  is placed by the real tank's drawings.

## 7. Rules kept

- No save compatibility (no save change is expected here).
- The generated model and every installed picture are backed up before they
  are replaced; copies checked with cmp.
- Data for E:\Release1\externalized compared first (CRLF kept).
- Commits only on request, after the user's check in the game.

### Colours from a photo (2026-12-14, the user: variant B)

The model's texture made the T-90 too dark, its camouflage hardly seen. The
user's photo of a T-90 (sand, olive and dark green) is the colour reference
now: the tank cut out of it (`t90/colour_photo/t90_photo_tank.png`, no sky,
no ground) and every colour layer packed again with `--match-colours` on it,
`--saturation 1.0` (variant B of A 0.8 / B 1.0 / C 1.3, `compare_game.png`):

- `pack_frames.py b2/render colour_photo/install/b2 --hull tnk5_rot --turret
  tnk5_tur --own-palette ja2 --match-colours colour_photo/t90_photo_tank.png
  --saturation 1.0 --scale 13/10 --sti <installed tnk5_tur.sti>`;
- `pack_gear.py g3/render .../g3 --hull tnk5_rot --palette-from
  .../b2/tnk5_rot.png --match-colours <photo> --frames-from b2/render
  --saturation 1.0 --scale 13/10` (the hull without its running gear, `_trk`);
- `pack_fire.py b4/fire_1920 .../b4 --turret tnk5_tur --palette-from
  .../b2/tnk5_tur.png --match-colours <photo> --frames-from b2/render
  --saturation 1.0 --scale 13/10` (`_rcl`, `_fla`); `tnk5_tur_rcl.sti` a copy
  of the new `tnk5_tur.sti`;
- unchanged: offsets, muzzle, shadows, lamp glow, Shtora, MG flash;
- installed (cmp-checked), the old files in
  `E:/JA2_Release1/backup_tnk5_t90_before_photo_colours_2026-12-14`; preview
  `colour_photo/install/final_preview.png`. **Not checked in the game yet.**
- then variant A for a game test (the user): the same three packs with
  `--saturation 0.8` in `colour_photo/install_s0.8` installed over B (B's
  files stay in `colour_photo/install`). **Not checked in the game yet.**
- then a second photo (the user: a sand / khaki T-90 like the other tanks):
  the tank cut out as `colour_photo2/t90_photo2_tank.png`, variants D 0.8 /
  E 1.0 / F 1.3 (`colour_photo2/compare_game.png`); E, the closest, packed
  as above in `colour_photo2/install_s1.0` and installed over A (A's files
  stay in `colour_photo/install_s0.8`). **Not checked in the game yet.**
- E looked shiny beside the matt M1A2: not the model nor the render (both
  raw renders matt, brightest 1 % below 177 / 145) but `--match-colours`,
  which took the sunlit photo's whole spread (E: 7 % of pixels above 200,
  the M1A2's JA2 grade none, its brightest 1 % below 151). New options of
  pack_frames.py, pack_gear.py and pack_fire.py: `--match-contrast F` (the
  reference's spread times F) and `--highlights K` (luminance above K
  softly compressed, a third kept); variants G 0.5 / 150, H 0.6 / 160,
  I 0.75 / 175 (`colour_photo2/compare_matt.png`). **Chosen H (user)**:
  every layer packed with `--saturation 1.0 --match-contrast 0.6
  --highlights 160` in `colour_photo2/install_H` and installed over E (E's
  files stay in `colour_photo2/install_s1.0`). **Not checked in the game
  yet.**
- then the forest camouflage matt for a game test (the user): photo 1,
  `--saturation 0.8 --match-contrast 0.6 --highlights 160`, every layer in
  `colour_photo/install_A_matt`, installed over H (H's files stay in
  `colour_photo2/install_H`); preview `colour_photo/compare_A_matt.png`.
  **Not checked in the game yet.**
- then a third photo, a plain desert brown T-90 (the user, variant I at
  once): the middle tank cut out as `colour_photo3/t90_photo3_tank.png`
  without the green emblem and the white number, every layer packed with
  `--saturation 1.0 --match-contrast 0.75 --highlights 175` in
  `colour_photo3/install_I`, installed over the forest matt one (its files
  stay in `colour_photo/install_A_matt`); preview
  `colour_photo3/compare_I.png`. **Not checked in the game yet.**
- **T90-Best (user, 2026-12-14): variant I** kept as the best: every
  `tnk5_*` file of the game data copied to `t90/T90-Best` and
  `E:/JA2_Release1/T90-Best_2026-12-14` (README inside).
- one paint, no camouflage (the user): smoothing the packed colours cannot
  do it (the camouflage's light and dark stripes differ in brightness as the
  shading does), so the paint is changed in the render:
  `render_tank_32.py --flat-colour R,G,B` (new) sets every Principled
  BSDF's Base Color of the body to one sRGB colour (the normal, metallic and
  roughness maps stay; the running gear, GEAR_PREFIXES, keeps its textures
  through copied materials). `--flat-colour 150,128,95` (the photo 3
  paint): `flat/render` (b2 hull + turret), `flat/g3_render` (`--gear 8`
  on `b3/t90_hull_gear.blend`), `flat/fire_1920` (`--fire --resolution
  1920`). Packed as variant M with the JA2 grade as the M1A2 (variants N /
  O matched to photo 3 at `--brightness` 1.35 / 1.6 tried,
  `flat/compare_flat.png`): the palette from `flat/render_pal` (the g3
  hulls with their running gear's phase 0 composited, so the tracks' dark
  greys are in it, + the b2 turrets) `pack_frames.py --own-palette ja2
  --sti`, then `pack_gear.py flat/g3_render --palette-from <its hull>
  --grade ja2` and `pack_fire.py flat/fire_1920 --palette-from <its turret>
  --grade ja2`, all `--scale 13/10`, in `flat/install_M`; installed over I
  (preview `flat/install_M/final_preview.png`). Checked in the game by the
  user 2026-12-14.
- **Final (user, 2026-12-14): T90-Best restored** in the game data (all
  `tnk5_*` from `E:/JA2_Release1/T90-Best_2026-12-14`, cmp-checked); the
  other variants stay in `t90/colour_photo*` and `t90/flat` for later.

## Later: cannon flash and wreck (2026-12-16)

The T-90's billowing cannon flash was rendered again without its turning
(docs/tank-muzzle-flashes-plan.md, stage 3a), and it leaves its own burnt
wreck, the turret blown off (docs/tank-wrecks-plan.md); both checked in the
game by the user 2026-12-16.

## Later: the wheels and tracks seen turning (2026-12-21)

**Not checked in the game yet.** As the M1A2's (docs/m1a2-abrams-pipeline-plan.md,
"The wheels and tracks seen turning"): the running gear's 8 phases are now
four links, half a turn of a road wheel; vehicles.json `trackLink`
0.138 -> 0.552 (metres a cycle), a step of the game (1/13 m) about one phase.
The road wheel has 6 windows: half a turn (3 x 60 degrees) looks the same, the
former 45 degrees did not, so the wheels jumped every cycle.

- Worn patches on the wheels and idlers, weaker than the M1A2's (these wheels
  are lighter), dusty and dark links on the tracks; the wheels' size kept.
- Two variants of the tracks' marks, chosen by vehicles.json tank 4 `"hull"`
  (restart the game): `tnk5_rot.sti` subtle (set), `tnk5_strong_rot.sti`
  stronger; the same hull, lamps and shadow pictures under both names.
- Made by `E:/ToBeMerged/Anims/VEHICLES/t90/wheel_marks/wheel_marks.py` on
  `b3/t90_hull_gear.blend` (LIGHT 0.3, DARK 0.6, TRACK 0.2 / 0.42),
  `render_tank_32.py --gear 8`, pack_gear.py with the T90-Best colours
  (variant I); the hull's picture came out the same. Installed (cmp-checked),
  the former `_trk` in
  `E:/JA2_Release1/backup_tnk5_trk_before_wheel_marks_2026-12-21`.
- `ExternalizedData.tankVehicleKind` expects the new `trackLink`.

## Later: the road wheels turned about their own centres (2026-12-21)

**Checked in the game by the user 2026-12-21.** The user saw the road wheels bob about a pixel
each cycle. The model's pivots lay off the wheels' centres: road wheels 0.0035
units (1.5 cm) low, idlers 0.002, sprockets 0.001; with half a turn a cycle
(the stage above) the wheels went round a small circle and jumped back at the
cycle's start. `E:/ToBeMerged/Anims/VEHICLES/t90/wheel_marks/centre_wheels.py`
fits a circle to each wheel's outermost tenth of vertices and moves the mesh and
the pivot there (left 0.0001 off), on `marks_subtle.blend` and
`marks_strong.blend` -> `marks_*_centred.blend`; rendered again
(`render_tank_32.py --model t90 --gear 8`) and packed with the same pack_gear.py
command (it gave the installed files byte for byte from the former renders).
Only `tnk5_rot_trk` and `tnk5_strong_rot_trk` changed, the hull came out the
same; the former files in `E:/JA2_Release1/backup_tnk5_trk_before_wheel_centring_2026-12-21`.
