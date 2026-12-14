# The Hummer from a realistic 3D model: pipeline plan

Status: PLAN, D1-D9 decided. Written 2026-12-14 in Remote Control mode.

**Decided by the user 2026-12-14: D1-D9 all A** (as recommended): 1.3 times;
600 k faces; turret front plates +30 %, side and rear walls +12 %; the body's
width kept; the model's own colours; turning wheels; antennas removed; the
tanks' brightness rule; a new footprint about 7 x 3.

**Since 2026-12-14 this 3D Hummer is the M1025**, a vehicle of its own
(profile 237, body `M1025`) beside the classic Hummer, which shows its 2D
`hummer2.sti` again (docs/m1025-separate-vehicle-plan.md). The text below
keeps the old names; the files are now: `hummer2.png` -> `m1025.png`,
`hummer2_trk` / `_lgt` / `_shd` -> `m1025_trk` / `_lgt` / `_shd`,
`hummer2_tur.*` (png, offsets, muzzle, `_mgf`, `_shd`) -> `m1025_tur.*`,
`HUMMER2.JSD` -> `M1025.JSD`; vehicles.json's effects, brightness and
`trackLink` moved to the M1025 entry. Pack new renders with these names
(`render_tank_32.py --model hummer` stays).

The user's model: `E:/ToBeMerged/Anims/VEHICLES/hummer/hummer.blend` (a
realistic HMMWV with a roof gunner turret and an M2 machine gun). The goal:
give the player's Hummer every effect the M1A2 and the T-90 got
(docs/m1a2-abrams-pipeline-plan.md, docs/t90-pipeline-plan.md) wherever it
fits a wheeled vehicle with a machine gun turret, and check the turret's
proportions.

## 1. The model as delivered

Measured on `hummer.blend` (Blender 5.3, views `hummer/a0_views/*_grid.png`
made by `a0_views.py` / `a0_grid.py`, copies of the T-90's b2_views scripts):

| What | Value |
|---|---|
| Objects | one mesh `Mesh_0`, **4 267 620 faces**, one material (base colour 4096, normal map, metallic/roughness) - a generated (image-to-3D) model, as the M1A2 and the T-90 were |
| Axes | front (grille, brush guard) along **-X**, right side +Y, up +Z; origin about the body's middle |
| Bounding box | x -0.952 ... 0.940, y -0.482 ... 0.481 (the mirrors), z -0.482 ... 0.470 |
| Wheels | front axle x -0.694, rear axle x 0.590: **wheelbase 1.284 units**; track (wheel middles) y +-0.345 = 0.69 units; tyre about 0.35 units across |
| Body | width without the mirrors about 0.78 units (y +-0.39); the roof z 0.212 |
| Turret | ring and walls from z 0.245 (3 cm above the roof); footprint x -0.27 ... 0.26, y -0.21 ... 0.21; side and rear walls up to z about 0.43, the two front plates up to z 0.455; the M2 on top, its barrel to x -0.53 |
| Other | two whip antennas at the rear (x 0.79, up to z 0.47); round head lamps on the grille (y about +-0.17, z -0.09); tail lights at the rear corners (x about 0.9, y +-0.37, z -0.10) |

**Scale.** The HMMWV's wheelbase is 3.30 m (130 in, every variant): **2.57 m
a model unit**. With it:

| | Model | Real HMMWV | Model vs real |
|---|---|---|---|
| Wheelbase | 3.30 m | 3.30 m | (the scale) |
| Length (bumpers, brush guard) | 4.86 m | 4.57 m (M998) ... 4.99 m (M1114, with the guard) | fits |
| Width without mirrors | 2.00 m | 2.16 m (M998) ... 2.30 m (M1114 armour) | **7-13 % narrow** |
| Track | 1.77 m | 1.82 m | -3 % |
| Roof height | 1.78 m | 1.83 m (M998) ... 1.94 m (M1114) | -3 ... -8 % |
| Tyre diameter | 0.90 m | 0.94 m (37 in) | -4 % |

The generator squeezed the body a little across (as it made the M1A2 too wide
and too high); the rest is right within a few per cent.

## 2. The turret's proportions (the user's question)

Model values at 2.57 m a unit:

| Part | Model | Reference | Verdict |
|---|---|---|---|
| Footprint (walls, x by y) | 1.36 x 1.08 m | the armoured HMMWV turret is a 42 in (1.07 m) turret (Military Systems Group's "42″ Turret for M1114 HMMWV"); the walls stand round it | **right**: 1.08 m across = the 42 in turret; it covers 54 % of the model's roof width (1.08 / 2.00), about 50 % on a real 2.16 m body |
| Front shield plates | 0.54 m tall (z 0.245 ... 0.455), top 0.62 m above the roof | front armour shields 27 x 27 in (0.69 m) as the common steel shield; the O-GPK fronts 32 x 25 in and 33 x 30 in (0.64 ... 0.76 m tall) | **too low** |
| Side / rear walls | about 0.48 m tall (to z 0.43) | Gunner Protection Kit walls 21 in (0.53 m); O-GPK side panels with their armoured windows higher | **a little low** |

So:

- **Horizontal size: no change needed (0 %).** The turret is as wide as a
  real 42 in armoured turret. If the body is widened to the real width (D3
  C), the turret should not grow with it: the real turret does not depend on
  the body's width.
- **Front plates: +27 % (to 0.69 m, the 27 in shield, GPK look) up to +40 %
  (to 0.76 m, the O-GPK look).**
- **Side and rear walls: +12 % (to 0.53 m, the 21 in GPK walls)**, more only
  with the O-GPK look (+40 %, as the front).

The change is a vertical stretch of the wall and plate faces above the ring
in Blender (stage H-B2): the ring, the M2's mount and the gun keep their
height (the gun must stay where the gunner fires it, over the front plates'
notch). The numbers come from shield kit names (27″x27″, 33″x30″, 21″
walls) on a maker's listing; they vary by kit and are good to about +-10 %.

## 3. What fits from the M1A2 and the T-90

| Effect | M1A2 / T-90 | The Hummer | New game code |
|---|---|---|---|
| Hull in 32 directions from Blender, own palette, shadow `_shd` | yes | **yes**: `hummer2.png` (32 frames) wins over the classic `HUMMER2.STI`; the Hummer's hull is already drawn with the layered vehicle path (its turret layer, docs/hummer-turret-plan.md) | none (the hull layers load for any hull in `gTurretLayers`) |
| Turret in 32 directions | yes | **yes**: ring + walls + M2 from the same model, replacing the separate turret_hummer_blender art | none |
| Running gear `_trk` | tracks, 8 phases | **wheels turning**: 4 wheels cut out of the body, 8 phases of one bolt pitch (the hub's 8 nuts: one phase cycle = 1/8 of a turn, 0.35 m); `trackLink` in vehicles.json | none (`VehicleTrackPhase` and `GetTankHullTracks` are per hull surface) |
| Cannon flash `_fla`, recoil `_rcl`, rock | yes | **no** (no cannon) | - |
| Roof MG flash `_mgf` | the new Blender flame (`--mg-fire`) | **yes**, the same flame at the M2's muzzle | none |
| Exhaust, dust | diesel / turbine, tracks' ends | **yes**: the 6.5 L diesel's exhaust (the HMMWV's tailpipe exits on the right under the rear body; checked on the model in H-B2), dust behind the rear wheels, in front of the front wheels when reversing | none (vehicles.json `"effects"`) |
| Shot smoke / dust / light (`muzzleUp`) | cannon only | **no** | - |
| Headlights: cone, SHIFT+H, LIGHTS ON/OFF, saved | yes | **yes**: `lampPoints` from the grille lamps; the team panel button exists for vehicles with lamps | none |
| Lamp glow `_lgt` | yes | **yes**: the two round head lamps (white) and the tail lights (red) | none |
| Brightness by day / night (`tank_brightness`, night darkening) | tanks | **yes, needed**: the photo colours are drawn undarkened, as the tanks' | **small**: `TankBrightness()` and the night rule today take player tank bodies only; the Hummer (body `HUMVEE`, with a turret layer) added, its own values in vehicles.json |
| Footprint JSD | 9 x 3 / 11 x 3 | **new if the size changes** (D1, D4) | none (data) |
| Shtora glow | T-90 only | no | - |
| Wreck picture | - | optional later (`hm_wrek.sti` stays) | - |

## 4. Decisions for the user

**D1. Size in the game.**
- A: the tanks' common 1.3 times (`--scale 13/10`), so a Hummer stands to a
  T-90 as in reality *(recommended)*; about 6.3 m on the screen's scale.
- B: as the classic HUMMER2 picture today (measured on it, smaller).

**D2. Faces after the decimation.**
- A: 600 k (as the T-90, checked by the mean difference at the game's size)
  *(recommended)*.
- B: 400 k.

**D3. The turret's correction** (section 2).
- A: front plates +30 %, side and rear walls +12 % (the GPK look)
  *(recommended)*.
- B: everything +40 % (the O-GPK look, taller walls with windows).
- C: no change.

**D4. The body's width** (7-13 % narrower than a real HMMWV).
- A: leave it (a game's top-down view hides 7 %; the wheels, the track and the
  roof are right) *(recommended)*.
- B: widen the body by 8 % across (the turret and the wheels not), as the
  M1A2 was made narrower.

**D5. Colours.**
- A: the model's own desert tan (`--own-palette ja2 --match-colours`, as the
  T-90) *(recommended)*.
- B: graded to JA2's colours (`--grade ja2`, as the M1A2).

**D6. Wheels.**
- A: turning wheels as a `_trk` layer (8 phases) *(recommended)*.
- B: still wheels (no layer).

**D7. The antennas.**
- A: removed (thin lines flicker at the game's size; the T-90's was removed)
  *(recommended)*.
- B: kept.

**D8. Brightness by day and night.**
- A: the Hummer gets the tanks' rule (`tank_brightness` and the night
  darkening, its own values possible in vehicles.json) *(recommended)*.
- B: the game's usual shading only.

**D9. Footprint.**
- A: a new `HUMMER2.JSD` sized to the new picture by
  tools/structure_jsd/make_vehicle_jsd.py (about 7 x 3 at 1.3 times)
  *(recommended)*.
- B: the classic footprint.

## 5. Stages

As the T-90's (scripts in `E:/ToBeMerged/Anims/VEHICLES/hummer/`, adapted
from the T-90's; previews to the chat; every pass installed early in
`E:/JA2_Release1/Data`, the classic files backed up first).

### H-B1: clean-up (half a day)
Decimate 4.27 M faces to D2 (UVs kept), compare at the game's size; remove
the antennas (D7); check the base colour for baked light.

**Done 2026-12-14** (`E:/ToBeMerged/Anims/VEHICLES/hummer/`: `b1_decimate.py`,
`b1_clean.py`, `b1_preview.py`, adapted from the T-90's):

- `hummer.blend` 4 267 620 -> **600 000 faces** in 77 s (collapse, UVs kept):
  `hummer_work_600k.blend`;
- the two whip antennas removed (masts at x 0.794, y +-0.298, everything
  within r 0.016 above z 0.13; 1 517 vertices, their round bases kept):
  `hummer_work_b1.blend`, 596 919 faces, top z 0.455 (the turret's front
  plates);
- previews at the game's camera and 1.3 times (3.34 m a unit):
  `b1_previews/orig`, `b1_previews/b1`, `compare_orig_600k.png`; the mean
  colour difference at the game's size **2.2-2.3** (of 255; the antennas
  included), less than the T-90's 600 k (2.82);
- the base colour alone (`b1_previews/unlit`): no baked directional light
  (only soft occlusion in the wheel wells and under the body): no de-lighting.

### H-B2: cut, turret correction, empties, first install (1-2 days)

**Correction 2026-12-14 (on the split model):** the side and rear walls'
top is z 0.397, not about 0.43 (that band held the front plates' sides): the
walls are **0.39 m** tall (0.152 units), so the 21 in (0.53 m) GPK walls need
**+36 %**, not +12 %. `b2_split.py` (Hull 529 899 faces, Turret 67 020 with
the M2) takes `--walls`; variants 1.0 / 1.12 / 1.36 with the front plates
+30 % (top z 0.455 -> 0.519): `b2/walls_compare.png`. **Decided by the
user 2026-12-14: A, the walls +36 %** (top z 0.397 -> 0.452, 0.53 m).

**Done 2026-12-14** (`E:/ToBeMerged/Anims/VEHICLES/hummer/`):

- `b2_split.py` (`SIDE_WALLS` 1.36): **Hull** 529 899 faces (the body with
  the wheels until H-B3) and **Turret** 67 020 (the ring, the walls, the front
  plates and the M2 in one object: the M2 turns with the turret, no Gun
  object, as the roof gun has no recoil stage); empties `mg_tip` (-0.531, 0,
  0.409), `exhaust` (0.37, 0.37, -0.30: the HMMWV's tailpipe on the right
  before the rear wheel, not modelled), `track_L/R_front/rear` (x -0.81 /
  0.71, |y| 0.345, z -0.482: the tyres' outer edges on the ground),
  `lamp_L/R` (-0.875, +-0.18, -0.089), `tail_L/R` (0.94, +-0.349, -0.056),
  `ring` (0.01, 0, 0.245); lamp lenses (off);
- `b2_export.py`: `b2/hummer_hull.blend`, `b2/hummer_turret.blend`;
  `b2_base_colour.py`: `b2/base_colour.png` (the 4096 texture);
- tools/blender/render_tank_32.py model `'hummer'`: the hull's middle -0.006,
  the ring and the turret's axis 0.01, `mg_tip`, `lamp_place`, `muzzle_reach`
  1.2175 m -> **2.319 game metres a unit** (2.57 real x 0.9025, the tanks'
  ratio of the T-90's 4.06 / 4.50: a Hummer stands to the tanks as in
  reality);
- render 32 + 32 (`b2/render`) and the shadow pass (`b2/render_shadow`);
  packed at `--scale 13/10` with `--own-palette ja2 --match-colours
  b2/base_colour.png --saturation 1.0` (D1 A, D5 A) as `hummer2` (hull up to
  172 px wide) / `hummer2_tur` (70 px), `--sti` in the old `hummer2_tur.sti`'s
  palette; `turret_flashes.py --mg-at-end --mg-points render_scaled.json
  --mg-flash-from S_SR_AIM.STI --flash-scale 13/10`: `hummer2_tur_mgf.sti`,
  `hummer2_tur.muzzle.json` (the Blender flame is H-B4);
- footprint `b2/HUMMER2.JSD` **7 x 3** (`make_vehicle_jsd.py TNK2_ROT.JSD
  --front 3 --rear 3 --half-width 1`, D9 A); the game's code: the HUMVEE
  row of `gAnimStructureDatabase` reads `HUMMER2.JSD` (the other cars keep
  `HMMV.JSD`), the classic `HMMV.JSD` when the file is missing; unit test
  `AnimationData.HummerStructure`; the hull's shadow file `hummer2_shd.png`
  is read by the generic `GetVehicleHullShadow` (the HUMVEE hull has a
  turret layer);
- installed in `E:/JA2_Release1/Data/Anims/VEHICLES` (cmp-checked): new
  `hummer2.png` + json (wins over the classic `hummer2.sti` in Anims.slf),
  replaced `hummer2_tur.png` + json, `.sti`, `.offsets.json`,
  `.muzzle.json`, `hummer2_tur_mgf.sti` (the Blender art of 2026-12-10 backed
  up in `E:/JA2_Release1/backup_hummer_before_3d_2026-12-14`); new
  `Anims/STRUCTDATA/HUMMER2.JSD`; the shadows `pack_shadows.py --scale
  13/10`: new `hummer2_shd.png`, `hummer2_tur_shd.png` (+ json), preview
  `b2/shadow_preview.png`, `b2/hb2_preview.png`. **Not checked in the game
  yet.**
1. Split: **Body** (with the wheels until H-B3), **Turret** (the ring, walls,
   front plates, the M2's mount above the roof's opening), **Gun** (the M2,
   child of the Turret, `mg_tip` at its muzzle).
2. The turret's walls and plates stretched up by D3.
3. Empties: `exhaust`, `track_L/R_rear` / `_front` (behind / before the
   wheels, on the ground), `lamp_L/R`, `tail_L/R` with lenses, `ring`.
4. tools/blender/render_tank_32.py model entry `'hummer'` (hull middle, ring
   and turret axis, gun tip, `mg_tip`, `lamp_place`, the scale); render 32 +
   32 and the shadow pass; pack (D1, D5) as `hummer2` / `hummer2_tur`
   (`--hull hummer2 --turret hummer2_tur`); `hummer2_tur.offsets.json`
   from render.json; turret_flashes.py for the muzzle points.
5. Footprint (D9). Install; check in the game: size, colours, turret,
   shadow.

### H-B3: wheels (1 day)
Cut the four wheels (tyre + hub) out of the body; `running_gear` empty with
`phase` turning them by one bolt pitch; render `--gear 8`, pack_gear.py ->
`hummer2.png` without wheels + `hummer2_trk.png`; vehicles.json Hummer
`"trackLink"` (one pitch in game metres).

**Done 2026-12-14** (`E:/ToBeMerged/Anims/VEHICLES/hummer/b3_wheels.py`):

- the rims carry 12 outer and 8 inner bolts (`b3_wheel_side.png`): both
  repeat in 90 degrees, so **one cycle = a quarter turn** of a wheel;
- the four wheels cut out of `b2/hummer_hull.blend` (faces within r 0.180 of
  the axles at x -0.695 / 0.5905, z -0.305, |y| > 0.272: the tyre and the
  rim; the brakes and the hubs' insides stay in the Hull, 329 297 faces) as
  `wheel_FL/FR/RL/RR` (about 50 k faces each), origins on the axles,
  children of the Hull; the empty `running_gear` with `phase` (0..1) and a
  driver per wheel: rotation about Y = -phase x pi / 2 (forward to -X, the
  bottom moving +X); `b3/hummer_hull_wheels.blend`;
- `render_tank_32.py --model hummer --gear 8` (`b3/render`: 32 hull frames
  without the wheels and 32 x 8 wheel frames, the hull as holdout, so the
  far wheels are hidden by the body); test sheet `b3/test_sheet.png`;
- `pack_gear.py --hull hummer2 --palette-from` the installed `hummer2.png
  --match-colours b2/base_colour.png --frames-from b2/render --saturation 1.0
  --scale 13/10`: `hummer2.png` (without wheels, the same palette, so the
  turret files stay) and `hummer2_trk.png` (256 frames, up to 153 px wide);
  preview `b3/drive.gif`;
- vehicles.json Hummer `"effects"`: `"unitsPerMetre": 13`, `"trackLink":
  0.645` (0.177 x 2.319 x pi / 2 game metres a cycle); unit test in
  `DefaultContentManager_unittests.cc`; the game's code needed nothing
  (`GetTankHullTracks` and `UpdateVehicleTrack` serve any vehicle with a
  turret layer);
- installed in `E:/JA2_Release1/Data/Anims/VEHICLES` (cmp-checked):
  `hummer2.png` + json replaced, `hummer2_trk.png` + json new. The shadows
  of H-B2 stay (rendered with the wheels). **Not checked in the game yet.**

### H-B4: machine gun flash (half a day)
`render_tank_32.py --model hummer --mg-fire`, `pack_fire.py --mg` ->
`hummer2_tur_mgf.png` (wins over the drawn `hummer2_tur_mgf.sti`).

**Done 2026-12-14** (`E:/ToBeMerged/Anims/VEHICLES/hummer/mg/`): the M1A2's
and the T-90's long flame (1.0 m, 4 frames 25 / 30 / 30 / 25 ms) from the
model's `mg_tip` (-0.531, 0, 0.409), the turret as holdout: `mg/render`
(`--mg-fire`, 128 frames + mg.json); `pack_fire.py --turret hummer2_tur --mg
--scale 13/10`: `hummer2_tur_mgf.png` (128 frames, widest 40 px) + json;
previews `mg/prev_game.png`, `mg/prev_close.png`; installed in
`E:/JA2_Release1/Data/Anims/VEHICLES` (new files, cmp-checked; the
`hummer2_tur_mgf.sti` of H-B2 stays as the fallback, the bullets' start
stays `hummer2_tur.muzzle.json`). No code. **Not checked in the game yet.**

### H-G1: effects and headlights data (half a day)
vehicle_points.py -> vehicles.json Hummer `"effects"`: `"exhaust":
"diesel"`, `unitsPerMetre`, points, `lampPoints`, `trackLink`;
`render_tank_32.py --lights` + `pack_gear.py --lights` -> `hummer2_lgt.png`.

**Done 2026-12-14** (`E:/ToBeMerged/Anims/VEHICLES/hummer/g1/`):

- `vehicle_points.py` on `b2/hummer_hull.blend` (the wheels in the Hull, so
  the ground is the tyres' bottom; on `b3/hummer_hull_wheels.blend` the
  ground would be the body's lowest point, 0.27 m too high) with
  `b3/render/render.json`, `--middle=-0.006,0 --front-deg 90 --scale 13/10`:
  vehicles.json Hummer `"effects"`: `"exhaust": "diesel"` (the HMMWV's
  6.5 l diesel), `exhaustPoints` [[-0.87, 0.86, 0.42]] (the tailpipe on the
  right before the rear wheel), `trackPoints` [[-1.66, +-0.8, 0]] (behind the
  rear tyres), `trackFrontPoints` [[1.86, +-0.8, 0]], `lampPoints` [[2.02,
  +-0.42, 0.91]], with H-B3's `trackLink` 0.645 and `unitsPerMetre` 13; unit
  test extended;
- `render_tank_32.py --model hummer --lights` on `b3/hummer_hull_wheels.blend`
  (`g1/render_lights`, the model's `lamp_place` (-0.875, 0.18, -0.089)) and
  `pack_gear.py --hull hummer2 --lights --scale 13/10`: `hummer2_lgt.png`
  (32 frames, widest 68 px; no lamp in sight from the sides and the rear);
  night preview `g1/prev_lights.png`;
- the game's code needed nothing: the exhaust, the dust, the cone light, the
  SHIFT+H switch and the LIGHTS ON/OFF text serve any vehicle with
  `lampPoints` (`VehicleHasHeadlights`), the glow layer any hull with a turret
  layer (`GetTankHullLights`);
- installed in `E:/JA2_Release1/Data/Anims/VEHICLES` (new `hummer2_lgt.png`
  + json, cmp-checked). **Not checked in the game yet.**

### H-G2: brightness for the Hummer (half a day, code, D8)
`TankBrightness()` and the night rule for the Hummer's body when it has its
turret layer; vehicles.json brightness for it; unit test.

**Done 2026-12-14:**

- Animation_Data.cc `IsModelHummer`: the HUMVEE body with the Hummer's
  profile and its turret (`HasVehicleTurret`) when `hummer2.png` exists (the
  3D pictures in place of the classic `hummer2.sti`; looked up once): the
  classic painted Hummer keeps the game's usual shading;
- `TankBrightness` takes it as a layered tank: game.json `tank_brightness`
  (day 0.75, night 0.25 in the clock's night) or its own vehicles.json
  values; the clock's rule moved to `VehicleBrightnessAt(hour, day, night)`;
  `TankShadedByMapLight` ("light" mode) too;
- vehicles.json: a vehicle's (not a tank's) `"brightness": { "day", "night" }`
  (VehicleModel `day_brightness` / `night_brightness`, 0 = game.json's,
  0.01-1.5; on a tank an error: its brightness stays in the "tank" block;
  `ParseBrightness` shared with it); the Hummer has none (game.json's values,
  a comment says how to give its own); game.json comments name the Hummer;
- unit test: no vehicle has its own brightness in the data.
  **Not checked in the game yet.**

### Order and time

| Stage | Days |
|---|---|
| H-B1 clean-up | 0.5 |
| H-B2 cut, turret, first install | 1-2 |
| H-B3 wheels | 1 |
| H-B4 MG flash | 0.5 |
| H-G1 effects data | 0.5 |
| H-G2 brightness code | 0.5 |
| **Total** | **about 4-5 days** |

## 6. Risks

- One welded mesh: the turret's ring meets the roof; the cut follows z 0.245
  (the ring's bottom) inside the turret's footprint.
- The wheels sit in the fenders; cutting them may leave holes in the wheel
  wells (filled as the T-55's wheel gaps were, with slabs).
- The exhaust may not be modelled; then its point is placed by the real
  vehicle's drawings.
- The Hummer is driven by mercs and has passengers: its 32 hull directions
  must keep the classic picture's anchor (the turret offsets, the name above
  it, the bullets from the muzzle all use the same points).

## 7. Rules kept

No save compatibility work; docs English; game data backed up before
replacing, copies cmp-checked; commits only after the user's game check (or
the user's explicit request with the note "not checked in the game").
