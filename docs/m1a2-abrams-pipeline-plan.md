# M1A2 Abrams: pipeline plan

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **plan,
decisions P1-P7 all A** (user, 2026-12-12, section 2). Written in Remote
Control mode: no code yet; the next step is stage B1 at the PC.

The whole road from the AI-generated model to the M1A2 in the game, with the
new effects. It follows the decisions already made:

- docs/tank-running-gear-and-effects-analysis.md section 11 (all A):
  running gear with tracks as a third layer, one layer when turning in
  place, exhaust / track dust / shot dust as world particles, muzzle flash
  from Blender, the order of the work;
- docs/tank-recoil-and-headlights-analysis.md section 4 (1B, 2A, 3 yes):
  recoil = game timing tuned to a rock + the gun's recoil frames from
  Blender (no hull rock layer); headlights = Blender lamp glow + a cone
  light in the game's lighting + a light at the shot; lights make the tank
  easier to see.

Everything new is made universal: per-vehicle data in vehicles.json and
files next to the vehicle's pictures, so the T-90, the T-55 (re-rendered),
the Hummer and other vehicles get the same effects later without new code.

## 1. The generated model (measured 2026-12-12)

`E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/m1a2_abrams.blend` (358 MB):

| | |
|---|---|
| Objects | **one mesh** `Mesh_0`, no parts, no empties |
| Size | 1.90 x 0.78 x 0.85 units (X long, Y wide, Z up), the same 1.9-unit normalisation as the T-55 models |
| Front | the gun points to **-X** (as the T-55: `hull_front_deg` 90 in render_tank_32.py fits) |
| Gun | x -0.95 ... about -0.57 (in front of the hull) |
| Hull | x about -0.57 ... 0.95 (1.52 units), deck and turret up to z about 0.19 |
| Thin vertical objects | z 0.19 ... 0.44, about 0.44 apart in Y: probably the two antennas |
| Mesh | 1 887 387 vertices, **3 775 261 faces** (far too many to edit and render 32 x N times) |
| Material | one Principled BSDF: base colour 4096², metallic+roughness 2048² (Separate Color), normal map 4096² |

Proportions against the real M1A2 (hull 7.93 m, width 3.66 m, height to
the turret roof 2.44 m, length with the gun 9.77 m), measured properly in
stage B1 (the first estimate of +11% / +25% counted the gun and the roof
machine guns): the hull is x -0.647 ... 0.950 (1.597 units, 4.97 m a
unit), so the model is **3.87 m wide (+5.7%)**, **2.57 m to the turret
roof (+5%**, roof plate z about 0.11, the tracks' bottom -0.408), and the
gun's overhang in front of the hull is **1.50 m against 1.84 m (-18%)**.

## 2. Decisions

**Decided by the user 2026-12-12: P1 A, P2 A, P3 A, P4 A, P5 A, P6 A,
P7 A** (all as recommended): the tank's tile counts as lit while its lights
are on; player vehicles only; the M1A2 is tank 3 (profile 235, `tnk4_*`),
the T-90 later tank 4; the real size (about 1.23 x the T-55, footprint
about 11 x 6 tiles); proportions corrected in Blender; antennas removed;
the M1A2's renders installed early under tank 3's names for the checks in
the game.

**P1. How lights make the tank easier to see.**
- A: the tank's own tile and the ones next to it count as lit while its
  lights are on (the light sprite's origin on the tank), so the existing
  sight rules see it at night as a lit target; nothing else changes
  *(recommended: uses the existing rules, no new numbers)*.
- B: a sight bonus for the enemy against a tank with its lights on (a new
  number in game.json).

**P2. Enemy vehicles with lights.**
- A: not now; player vehicles only, enemy tanks later with their own
  rules *(recommended)*.
- B: enemy tanks switch their lights on at night as well.

**P3. Which slot the M1A2 takes.**
- A: tank 3 (profile 235, `tnk4_*` files, now a T-55 placeholder);
  the T-90 later as tank 4 (`tnk5_*`) *(recommended: the Abrams is the
  first model ready)*.
- B: tank 4; tank 3 waits for the T-90.

**P4. Size in the game.**
- A: the real size relative to the T-55 (hull 7.93 m against 6.45 m, about
  1.23 x the T-55), a bigger footprint (JSD about 11 x 6 tiles against the
  T-55's 9 x 5, checked in the game) *(recommended: realistic; narrow
  streets become a real limit)*.
- B: the same size as the T-55 (same footprint, easier movement).

**P5. Proportions of the generated model.**
- A: correct them in Blender against drawings (width and height scaled
  separately, about -10% / -20%) before the cut *(recommended)*.
- B: leave the model as generated.

**P6. The antennas.**
- A: remove them *(recommended: thin lines flicker in 32 small frames and
  push the frame's height up)*.
- B: keep them.

**P7. Testing the effects in the game before the M1A2's final stage.**
- A: the M1A2's renders are installed early under the chosen slot's file
  names (data only, as the placeholders now) so every stage is checked on
  the M1A2 in the game; the last stage then only finishes its data
  (name, values, sound, footprint, docs) *(recommended)*.
- B: the effects are checked on the T-55 only, the M1A2 goes into the game
  at the very end.

## 3. Stages

The order of decision 7A. Stages B are Blender work (tools/blender, the
user's .blend files); stages G are game code. Each stage ends with a check
(previews sent to the chat when away from the PC; in the game at the PC)
and a commit on request.

### Stage B1: model clean-up (1-2 days)

**Done 2026-12-12 (from the mobile app, previews sent to the chat),
scripts and files in `E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/`:**

- work copy `m1a2_abrams_work.blend` (equal to the generated file, which
  stays untouched);
- `b1_decimate.py`: 3 775 261 -> 400 000 faces in 75 s
  (`m1a2_work_400k.blend`, 67 MB); 200 000 tried for comparison
  (`m1a2_work_200k.blend`). At the game's size the 400 k model differs from
  the original by 0.48 of 255 on average (200 k: 0.79); close up the
  400 k model keeps the detail, 200 k starts to smear flat panels;
- `b1_clean.py`: the two antenna masts removed (r < 0.016 around
  x 0.529 y 0.221 and x 0.525 y -0.214, from z 0.125 up; 821 vertices),
  their bases stay; top of the model now z 0.238 (the roof machine gun) ->
  `m1a2_work_b1.blend`;
- baked light check (`b1_preview.py --unlit`): the base colour has no
  directional light baked in, only a mild darkening in crevices and edges
  (ambient occlusion) which helps the small pictures: **no de-lighting
  needed**;
- proportions: measured above; a preview with width -5.4% and height -5%
  beside the T-55 at the real size ratio (P4: game metres per unit 4.49 =
  the T-55's 4.00 x 1.229 hull ratio x its 1.457 / 1.597 units);
- `b1_preview.py`: whole-model previews with the game's camera and light
  (`--metres`, `--frames`, `--zoom`, `--unlit`, `--scale`), also for the
  T-55's tank_realistic.blend.

Decided after B1 (user, 2026-12-12, "1A, 2A, 3A"): **400 k faces**; the
**proportion correction applied** (`b1_proportions.py`: width x 0.946,
height x 0.95 -> 0.737 x 0.614 units, 3.66 m wide at 4.97 m a unit) ->
`m1a2_work_b1_fixed.blend`, **the model for stage B2**; **the gun's
overhang lengthened by about 20% in stage B2** (1.50 -> about 1.84 m, the
gun a separate object there). Trial render in 4 directions (frames 4, 12,
20, 28, game metres per unit 4.49): `b1_previews/trial_4_directions.png`.
**Stage B1 COMPLETE.**

1. Keep the generated file untouched; work on a copy
   `m1a2_abrams_work.blend`.
2. Decimate: about 300-500 k faces (the render is about 1100 px wide at 4x
   supersampling; finer detail is lost), keep the UVs; the normal map keeps
   the small detail. Check side by side with the original at the render
   size.
3. Proportions (P5), antennas (P6).
4. De-light: compare the base colour texture with the render light; if the
   AI baked shadows / highlights into it, flatten them (a remove-lighting
   pass in the tool, or levels on the texture) so the shading is not
   doubled.
5. A trial render of 4 directions with render_tank_32.py settings (no
   cut yet) to see size, colours and night look; previews to the chat.

### Stage B2: the cut and the model requirements (2-3 days)

**Done 2026-12-12 (from the mobile app, previews sent to the chat), in
`E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/`:**

- `b2_views.py` + `b2_grid.py`: orthographic top / side / front / back
  views with a 0.1-unit grid (`b2_views/full`, `b2_views/check`) to measure
  the cut;
- `b2_split.py` (on `m1a2_work_b1_fixed.blend`, `--check` colours the
  parts): **Gun** = the tube in front of the mantlet (x < -0.305, |y| <
  0.035, near the mantlet < 0.024 so the coaxial MG's port stays), **Turret**
  = faces above a cut line z(x) between the deck (-0.08 in front, the
  engine deck rising -0.058 -> -0.018 under the bustle) and the turret's
  bottom (-0.045, the bustle's -0.042 -> 0.03), |y| < 0.35, x < 0.70;
  **Hull** = the rest. Faces: hull 275 670, turret 115 745, gun 6 903. The
  hull's deck hole (the empty disc under the turret): middle (0.08, 0),
  r 0.215 (2.1 m, the real turret ring);
- the gun's overhang lengthened by 0.0672 units (the plain barrel between
  x -0.90 and -0.62 stretched, the muzzle end moved): muzzle at x -1.0175,
  1.84 m in front of the hull; the Gun's origin on its axis at the mantlet
  (-0.305, 0, 0.021), parented to the Turret;
- empties: `muzzle` (Gun), `mg_commander` (the M2, -0.1786 0.1021 0.2020),
  `mg_loader` (the M240, 0.0007 -0.1144 0.2042) on the Turret; `exhaust`
  (0.955 0 -0.12), `track_L/R_front/rear` (x -0.375 / 0.692, y -/+0.288,
  z -0.3875), `lamp_L/R` (-0.635 -/+0.33 -0.075), `tail_L/R` (0.955
  -/+0.31 -0.06), `ring` (0.08 0 -0.05) on the Hull; the lamps' and tail
  lights' places are estimates from the views, to be checked in the lights
  pass (G4);
- lamp lenses: 12-sided discs r 0.012 at the lamps with an emissive material
  (white / red, strength 0), hidden in the normal render;
- **the generated running gear stays in the Hull for now** (unlike step 2
  above): the hull would stand without tracks until stage B3 builds the new
  ones; B3 removes it;
- `b2_export.py`: `b2/m1a2_hull.blend` (Hull + lenses + hull empties),
  `b2/m1a2_turret.blend` (Turret + Gun + turret empties);
- tools/blender/render_tank_32.py: model `m1a2` (hull middle (0.1515, 0),
  ring and turret axis (0.08, 0), barrel tip -1.0175, roof MG tip the M2,
  own `muzzle_reach` 5.25 m -> 4.49 m a unit), parts picked by name (Hull,
  Turret with its child Gun), the Gun in the shadow pass, `muzzle_reach_m`
  in render.json; pack_frames.py writes `muzzle_reach` from it (5.25 m x
  1.5 -> 78 in `tnk4_tur.offsets.json`, the T-55's 70);
- render 32 + 32 frames and the shadow pass (`b2/render`,
  `b2/render_shadow`, about 30 minutes), packed at `--scale 3/2` as
  `tnk4_rot` / `tnk4_tur` (hull frames up to 328 px wide, turret 321) in two
  colour variants: `b2/game_ja2` (`--own-palette ja2`, the chopper's JA2
  grade: warm desert tan) and `b2/game_own` (`--match-colours` the model's
  own base colour texture, saturation 1.0: greyer); shadows
  `b2/game_shadow` (`tnk4_rot_shd`, `tnk4_tur_shd`); flashes
  (`turret_flashes.py --flash-from TNK2_SHT.STI --flash-scale 3/2
  --mg-points render_scaled.json --mg-flash-from S_SR_AIM.STI`):
  `tnk4_tur_fla.sti`, `tnk4_tur_mgf.sti`, `tnk4_tur.muzzle.json` at the
  lengthened barrel's end.

Decided (user, 2026-12-12, "1A, 2A"): **colour variant A** (`game_ja2`,
the JA2 grade); **installed now** under tank 3's names in
`E:/JA2_Release1/Data/Anims/VEHICLES` (all copies checked with cmp): from
`b2/game_ja2` `tnk4_rot.png` + `.png.json`, `tnk4_tur.png` + `.png.json`,
`tnk4_tur.sti`, `tnk4_tur.offsets.json` (muzzle_reach 78),
`tnk4_tur.muzzle.json`, `tnk4_tur_fla.sti`, `tnk4_tur_mgf.sti`; from
`b2/game_shadow` `tnk4_rot_shd.png` + `.png.json`, `tnk4_tur_shd.png` +
`.png.json` (new). The T-55 placeholder files (10) backed up in
`E:/JA2_Release1/backup_tnk4_placeholder_before_m1a2_2026-12-12`; the old
`tnk4_rot.sti` stays (the PNG wins). No data in externalized changed. **Not
checked in the game yet.**

The footprint: an analysis first (user). It is only `TNK4_ROT.JSD`
(vehicles.json `structure`), made by `tools/structure_jsd/make_vehicle_jsd.py`;
changing it later needs no new render or packing, only the new file (and a
new game). **Decided 3A (user, 2026-12-12): 11 x 5 tiles**:
`make_vehicle_jsd.py TNK2_ROT.JSD TNK4_ROT.JSD --front 5 --rear 5
--half-width 2` (55 tiles straight, 53 diagonal), installed in
`E:/JA2_Release1/Data/Anims/STRUCTDATA` (the old 9 x 5 file backed up with
the pictures). The picture's size can be changed later too, by packing the
kept renders again with another `--scale` (and the shadow, the flashes),
up to about 2.5 x before the 600-pixel frame limit; a new render only for a
changed model.

A script `m1a2_split.py` (like split_script_used.py for the T-55), kept in
the model's folder:

1. **Hull / turret / gun:** the turret = the faces above the deck within
   the ring's radius; the gun = the faces in front of the mantlet, a
   separate object with its origin on the trunnion (needed for the recoil
   frames); the cut faces closed (a ring disc under the turret, as the
   T-55's filled hull).
2. **Running gear removed** from the hull mesh up to the skirts: the
   generated tracks and wheels are one welded shape and cannot move.
3. **Empties** (named, parented to their part):
   `muzzle` (gun), `mg_commander`, `mg_loader` (turret roof; the M2 and the
   M240, if both are to fire later), `exhaust` (the rear turbine grille,
   one wide point), `track_L_front`, `track_L_rear`, `track_R_front`,
   `track_R_rear` (dust), `lamp_L`, `lamp_R` (headlights), `tail_L`,
   `tail_R`, `ring` (the turret's axis).
4. **Lamp lenses:** small separate objects at the lamps with an emissive
   material (off in the normal render, on in the lights pass).
5. A new entry `'m1a2'` in render_tank_32.py `MODELS` (front, ring,
   turret axis, muzzle reach) and the turret offsets; the hull and turret
   render (32 + 32), the shadow pass (docs/vehicle-code-shadow-plan.md),
   packing; installed under the slot's names if P7 A.

### Stage B3: the running gear model (2-3 days, before stage G3)

**Done 2026-12-12 (from the mobile app, previews sent to the chat):**
`E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/b3_running_gear.py` on
`b2/m1a2_hull.blend` -> `b3/m1a2_hull_gear.blend` (the turret file of B2
is unchanged).

- Measured (`b3_gear_view.py`: one side alone, `b3_zoom.py`: close-ups;
  the hull's side wall has a hole at every axle): road wheels at x 0.642,
  0.480, 0.322, 0.165, 0.005, -0.153, -0.337, z -0.302, r 0.064 with the
  rubber, 8 bolts; the sprocket at the rear (0.794, -0.196), 11 teeth,
  the track wraps it at r 0.060; the idler at the front (-0.50, -0.215),
  r 0.050; the track |y| 0.223 ... 0.353, 0.022 thick (outer face on the
  ground at z -0.388).
- Templates cut from the generated model (one road wheel, the sprocket, the
  idler) and placed on every axle, the origin on the axle, the left side
  mirrored: `wheel_R1..R7`, `wheel_L1..L7`, `sprocket_R/L`, `idler_R/L`,
  children of the Hull.
- The generated running gear removed from the Hull: the faces between its
  side wall (|y| 0.226) and the skirt (|y| 0.358) below the fenders
  (z -0.10), and below z -0.335 from |y| 0.20 (the track's guides); the side
  wall, the skirts and the fenders stay (Hull 275 670 -> 71 670 faces).
- The track (`track_R`, `track_L`): a closed band on the belt line around
  all the wheels (the convex hull of their circles; the upper run straight
  from the sprocket to the idler, behind the skirts), 3.00 units long =
  **88 links of 0.0341 units (0.17 m)**, 8 samples a link, inner and outer
  faces and edges, UVs: one link per U unit; a packed 128 x 64 link texture
  (rubber pad, steel end connectors, gaps, grooves).
- The empty `running_gear` (child of the Hull) holds **`phase`** (0 ... 1 =
  one link). Drivers: the track texture's Mapping location X = -phase (the
  pattern moves +X on the bottom run), the road wheels and idlers turn
  -phase x 45 degrees (8 bolts), the sprockets -phase x 360/11 degrees (one
  tooth a link); so phase 1 looks exactly as phase 0 and **the 8 phases
  loop without a jump**; forward (to -X) the bottom run and the wheels'
  bottoms move backwards relative to the hull, as on the ground.
- Previews (`b3_preview.py`: the game's camera and light, the turret
  appended, the 8 phases): `b3/gear_close.gif`, `b3/gear_game_x2.gif`.
- **Not in the game:** the installed pictures (B2) still show the generated
  running gear. Stage G3 renders the hull without the running gear and the
  running gear as the `<hull>_trk` layer (32 directions x 8 phases, the hull
  as holdout) from this file, with the game's code for the layer.

1. Seven road wheels, the drive sprocket at the rear, the idler at the
   front, per side, each a separate object with its origin on its axle
   (taken as instances of one modelled wheel, textured from the generated
   texture or a simple dark rubber / steel material).
2. The track: a band along a curve around the wheels (curve modifier),
   with a link texture whose U offset moves; one custom property `phase`
   (0-1) drives the texture offset and the wheels' rotation by drivers.
3. The skirts stay in the hull and hide the upper run, as on the real tank.

### Stage B4: muzzle flash and the gun's recoil (2-3 days) + G2 (1 day)

**Blender part done 2026-12-12 (from the mobile app, previews sent to the
chat; G2 not started):**

- `render_tank_32.py --fire` (MODELS `gun_axis` (0, 0.021), `gun_recoil`
  0.060 units = 0.3 m): for each of the 32 turret directions
  `rcl_KK_FF.png`, the turret with its Gun child moved back along the bore
  by 100, 80, 55, 32, 15, 5 % of the stroke (50, 70, 90, 100, 110, 120 ms:
  back at once, out in about half a second), and `fla_KK_FF.png`, the
  muzzle flash with the turret and the gun as holdout: two ragged emissive
  ellipsoids ahead of the muzzle (a fireball of about 2 m, the M256 has no
  muzzle brake), noise-cut soft edges, 8 frames white-yellow -> orange ->
  fading (20 ... 55 ms, about 0.3 s); `fire.json` keeps the timeline.
  The whole render takes about 10 minutes (`b4/fire`).
- `tools/blender/pack_fire.py RENDER_DIR OUT_DIR --turret tnk4_tur
  --palette-from <installed turret png> [--grade ja2] --scale 3/2
  [--preview GIF]`: `tnk4_tur_rcl.png` (192 frames, 6 a direction) in the
  installed turret's palette and grade, so the game shades it as the
  turret (night) and its last frame matches the turret frame (13-14
  pixels of ~13 000 differ); `tnk4_tur_fla.png` (256 frames, 8 a
  direction) full colour with soft alpha; each frame cropped with its
  offset and its `duration` in `.png.json` (the game reads both:
  docs/tank-recoil-plan.md stage 2, docs/tank-flash-frame-durations-plan.md).
- Output `E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/b4/game`, preview
  `b4/fire_preview.gif`. **Installed 2026-12-12** (user: first the flash
  check in the game, then further decisions): `tnk4_tur_fla.png` + `.png.json`
  (next to `tnk4_tur_fla.sti`, which it replaces), `tnk4_tur_rcl.png` +
  `.png.json` and `tnk4_tur_rcl.sti` (a copy of `tnk4_tur.sti`: the game loads
  `_rcl` only when the STI exists, the PNG next to it replaces it); copies
  checked with cmp; the former `tnk4_tur_*` files backed up in
  `E:/JA2_Release1/backup_tnk4_before_b4_fire_2026-12-12`.
- Game check 2026-12-12 (user): the flash was cut straight when firing left.
  The flash ahead of the long barrel ran past the 1280 px render frame in 14
  directions (5-11, 21-27). Fixed: `render_tank_32.py --resolution` (the
  scale and the middle anchor stay, only more room), the shot rendered again
  at `--fire --resolution 1920` (`b4/fire_1920`, ~20 min), and
  `pack_fire.py` refuses a frame touching the render's edge. Packed to
  `b4/game_1920` (flash frames up to 100 px wide, the recoil frames
  unchanged) and installed (copies checked with cmp; the cut version in
  `E:/JA2_Release1/backup_tnk4_b4_fire_cut_flash_2026-12-12`).

**G2 coded 2026-12-12 (from the mobile app, the first code of the Remote
Control rule; build + unit tests, uncommitted, not game-verified):**
`game.json` `tank_recoil` gets `"lift"` (px up at the recoil's top, 0-20)
and `"bounce"` (past the rest place by this % of the recoil and back in
half the `return` time, 0-100); both 0 by default, so today's look stays
until they are set. `TankRecoilShare(ms, back, hold, ret, bounce)`
(`Animation_Data.cc`, unit test `AnimationData.TankRecoilBounce`) is the one
curve (1 at the top, negative in the bounce); `TankRecoilDistance` = distance
x share; `TankRecoilOffset` (`Soldier_Control.cc`) moves the picture away
from the barrel by distance x share and up by lift x share. To try in the
game, e.g. `"distance": 2, "lift": 1, "bounce": 30`.

1. **Blender:** a flash object at the `muzzle` empty (emissive shapes with
   noise, 6-10 frames), the gun sliding back on its axis (about 0.3 m) and
   out again on the same timeline; rendered in all 32 turret directions,
   the hull as holdout; packed as RGBA `<turret>_fla.png` (flash) and
   `<turret>_rcl.png` (gun frames) with png.json durations.
2. **Game (G2):** the recoil curve tuned to a rock: game.json
   `tank_recoil` gets a vertical part and a bounce (new fields, defaults
   keep today's look until changed); TankRecoilDistance gets the bounce
   term. The flash, the gun frames, the recoil and (later) the shot dust
   start at the same moment (`TankTurretFlashTime`).

### Stage G1: world particles, exhaust and dust (5-7 days)

Detailed plan: [vehicle-particles-plan.md](vehicle-particles-plan.md)
(2026-12-12, decisions D1-D7 open). Stage B4's flash: the present fireball
is kept (user, 2026-12-12).

1. **Particles:** short-lived animated world sprites (RGBA PNG puffs from
   the existing animated tile system: world position, Z, a few frames,
   fading), **shaded by the tile's light** (new: animated tiles are not
   lit today), a cap per vehicle (about 10-20) and in total.
2. **Points:** `<hull>.points.json` from the empties, per hull frame (32),
   exported by render_tank_32.py; the game turns a point into a world
   position at the hull's direction.
3. **Exhaust:** vehicles.json per vehicle `"exhaust": "diesel" | "turbine"
   | "none"`; diesel dark puffs, the M1A2's turbine a faint light haze;
   more when starting off, none while standing.
4. **Track dust:** at the track ends while driving, by `GetTerrainType`
   (dirt / sand yes, grass little, road / water / floor none).
5. **Shot dust:** a big puff under the muzzle and 4-6 smaller around the
   hull at the shot, by terrain; the smoke after the shot at the muzzle.
6. **Shot light:** a short light sprite at the muzzle at the shot (as the
   mercs' `L-R03`, larger).
7. game.json switch for the particles; checked on the T-55 too (its points
   from the T-55 model's empties, added the same way).

### Stage G3: the running gear layer (3-4 days, after B3)

**Done 2026-12-12, not game-verified:**

- tools/blender/render_tank_32.py `--gear 8` on `b3/m1a2_hull_gear.blend`:
  `hull_KK.png` without the running gear (the Hull's children `wheel_*`,
  `sprocket_*`, `idler_*`, `track_*` hidden; the hull still stands on the
  tracks' lowest point, 1 cm from B2's), `trk_KK_PP.png` the running gear
  alone at the 8 phases of the empty `running_gear`, the Hull as holdout
  and a holdout cylinder (r 0.25) in the deck's hole under the turret
  (`ring` empty), so nothing shows through it; render.json `gear_phases`.
  Render `E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/g3/render` (about 15
  minutes).
- tools/blender/pack_gear.py: `tnk4_rot.png` (the hull without its running
  gear) and `tnk4_rot_trk.png` (256 frames, 8 a direction, one row a
  direction: one row would pass 65535 pixels) in the installed hull's
  palette, graded ja2, `--scale 3/2` (the turret and its `_rcl` frames stay);
  `g3/game`, preview `g3/gear_preview.gif`. Installed in
  `E:/JA2_Release1/Data/Anims/VEHICLES` (the B2 hull backed up in
  `E:/JA2_Release1/backup_tnk4_before_g3_gear_2026-12-12`, copies checked
  with cmp).
- Game: `GetTankHullTracks()` loads `<hull>_trk` (STI or PNG; a tank layer
  now loads from a PNG alone) with the hull's z-strips; RenderWorld draws it
  at the hull's anchor one Z sublayer above the hull, the turret and its
  flash one higher. The phase: `UpdateVehicleTrack()` (each overhead update)
  moves the track along one link by the distance driven (backwards
  against) and, turning in place, by the tracks' arc;
  `VehicleTrackPhase()`; vehicles.json "effects" `"trackLink"` (metres,
  default 0.15, M1A2 0.153 = 0.0341 units x 4.49); not saved. Unit tests
  `VehicleParticles.trackPhase`, effects parsing, `HullTracksFileName`.

1. Blender: the running gear pass, the hull and the turret as holdouts,
   32 hull directions x 8 phases, packed as `<hull>_trk.png`.
2. Game: the layer drawn after the hull, before the turret, with the
   hull's z-strips (as `_fla` / `_rcl` today); the phase from a per-vehicle
   distance accumulator (moving and turning in place, decision 2A); not
   saved (it only shows the picture).

### Stage G4: headlights (5-7 days)

In three parts, each checked in the game: **G4.1** the cone of light and
SHIFT+H; **G4.2** the lamp glow layer from Blender; **G4.3** the panel's
button and the state saved.

**G4.1 done 2026-12-12, game-verified:**

- vehicles.json "effects" `"lampPoints"` (the M1A2's `lamp_L/R` empties:
  [3.53, -+1.48, 1.4]; tools/blender/vehicle_points.py prints `lamp*`).
- Lighting.cc `LightSpriteCreateCone(direction, length, half_angle)`: a
  template of rays from the origin within the angle (16 directions, one
  ray per unit of the arc's end) plus a 2-tile circle round the origin (P1:
  the vehicle's front is lit, a lit target), made once per direction and
  kept (`LTC<dir>_<len>_<angle>.LHT`); `MAX_LIGHT_TEMPLATES` 32 -> 64.
- Vehicle_Particles.cc: `ToggleVehicleHeadlights()` (SHIFT+H, the selected
  vehicle or its passenger's; a message), `UpdateVehicleHeadlights()` each
  overhead update: the cone at the lamps' middle, turned with the hull
  (`VehicleHeadlightDirection()`: 32 -> 16 steps), only in the dark
  (ambient >= `MIN_AMB_LEVEL_FOR_MERC_LIGHTS`, as the mercs' lights), on
  the ground floor; player vehicles only (P2); saved since G4.3.
- game.json `vehicle_headlights` {enabled, length 10, half_angle 20}
  (schema).
- Unit test `VehicleParticles.headlightDirection`.

**G4.2 done 2026-12-12, game-verified:**

- tools/blender/render_tank_32.py `--lights`: `lgt_KK.png`, the lamps'
  glow alone: each `*_lens` replaced by a lens disc and a halo disc (a
  spherical gradient) facing out of the hull, both with backface culling
  (a lamp facing away shows nothing), white lamps (lens r 0.016, strength
  12, halo r 0.09) and red tail lights (0.012, 8, 0.05); the hull and its
  running gear as holdouts. Render `m1a2_abrams/g4/render`.
- tools/blender/pack_gear.py `--lights`: `tnk4_rot_lgt.png` (32 frames,
  full colour, soft alpha, premultiplied scaling; a frame without a lamp in
  sight is one transparent pixel), `--scale 3/2`; installed in
  `E:/JA2_Release1/Data/Anims/VEHICLES` (new file, cmp-checked).
- Lamp place corrected after the game check (user, 2026-12-12: the far
  lamp sat on the hull's corner): the B2 estimate (-0.639, +-0.33, -0.075)
  was on the fenders' outer top corners; the lenses now sit in the dark
  recesses of the fenders' front faces, (-0.626, +-0.28, -0.13)
  (render_tank_32.py model `lamp_place`, `--lamp-place` / `--tail-place`
  to move them again; measured on b2_views and a close-up at the game's
  camera, `m1a2_abrams/g4_lamp_view.py`); vehicles.json `lampPoints`
  [3.49, +-1.26, 1.16]. Render `g4/render2`, the first one backed up in
  `E:/JA2_Release1/backup_tnk4_lgt_before_lamp_place_2026-12-12`.
- Game: `GetTankHullLights()` (`<hull>_lgt`, one frame a hull direction,
  the hull's z-strips; the hull layers share `GetHullLayer()`); RenderWorld
  draws it unshaded over the hull and its running gear, under the turret,
  while `VehicleHeadlightsBurning()` (on and in the dark). Unit test
  `HullLightsFileName`.

**G4.3 done 2026-12-12, game-verified:**

- The state saved with the vehicle: `VEHICLETYPE::fHeadlights` in the first
  of the 61 free bytes of its save record (an older save reads 0, off; a
  save format change all the same: start a new game). Vehicle_Particles.cc
  keeps only the burning cone; `ToggleVehicleHeadlights()` switches the
  saved flag, `UpdateVehicleHeadlights()` lights the cone of any vehicle
  with the flag on (after a load too).
- The button (user's choice: text, no new picture): the 1366x768 team
  panel's vehicle window, in the weapon window's top right corner,
  "LIGHTS ON" (light yellow) / "LIGHTS OFF" (dark grey); a click (either
  button) switches them as SHIFT+H; help "Headlights (Shift+H)". Shown
  while the weapon window is (player tank or turret Hummer with someone
  aboard, not the low panel), the vehicle has `lampPoints` and game.json
  `vehicle_headlights` is enabled. SHIFT+H redraws the panel.

1. Blender: the lights pass (only the lamp lenses' glow and a small halo,
   the hull as holdout, so lamps facing away are hidden), 32 hull
   directions, RGBA `<hull>_lgt.png`; tail lights in the same pass.
2. Game: the lamp layer drawn unshaded while the lights are on;
   cone light templates built in code with the existing ray casting (32
   directions, about 8-12 tiles long, about 20 degrees each side of the
   axis, falling off with distance), one light sprite per vehicle moved and
   turned with the hull from the lamp points; a key and a button in the
   vehicle's panel; off by day; the state saved with the vehicle (a save
   format change: a new game, no compatibility code); game.json switch;
   the visibility rule of P1.

### Stage G5: the M1A2 in the game (2-3 days)

**G5 done 2026-12-12, game-verified** (values chosen by the user):

- vehicles.json tank 3: armour `SPECTRA_VEST_Y` (protection 42, wear 5%;
  the T-55 keeps `SPECTRA_VEST` 30 / 15%), fuel 1.5x the T-55's for the
  turbine (`tacticalFuelPer100Tiles` 1200, `fuelPerTravelMinute` 18), a
  road sector in 45 minutes (the T-55 60), seats 4, brightness from
  game.json `tank_brightness` as the T-55.
- Profile 235 named "M1A2 Abrams", nickname "M1A2"
  (mercs-profile-names-eng.json).
- The footprint was made in B2 (11x5 `TNK4_ROT.JSD`, game-verified).
- Sound: `moveSound` `sounds/m1a2_turbine.wav`, for now a copy of
  tank_tracks.wav in E:/JA2_Release1/Data/Sounds (the user replaces the
  file with a turbine sound).
- Data copied to `_bin/Release` and E:/Release1/externalized (its older
  vehicles.json and mercs-profile-names-eng.json backed up in
  `E:/Release1/backup_externalized_before_m1a2_g5_2026-12-12`).

1. vehicles.json entry (slot of P3): name "M1A2 Abrams" by profile, armour,
   fuel (the turbine's high use), speed, seats 4, `exhaust` turbine,
   brightness day / night.
2. The footprint JSD (P4), made with tools/structure_jsd.
3. Sounds: a turbine engine sound instead of the diesel tracks (to be
   found or made; the existing sound until then).
4. Data copied to E:\JA2_Release1\Data and E:\Release1\externalized under
   the usual rules; docs updated (vehicles-current-implementation.md,
   four-tanks-plan.md, blender-render-settings.md).

### Size 1.3 times (2026-12-12, after G5)

The T-55 went from 1.5 to 1.3 times the classic tank (user:
docs/blender-render-settings.md section 8); the M1A2 follows at the same
scale, so the real size ratio between them stays (4.49 m a unit against the
T-55's 4.00). Everything repacked from the kept renders at `--scale 13/10`
into `m1a2_abrams/x1_3` (`--hull tnk4_rot --turret tnk4_tur` given to
pack_frames.py and pack_shadows.py, else they write tnk3_ names):

- `base`: pack_frames.py `b2/render --own-palette ja2 --sti <tnk4_tur.sti>`
  (the turret, its `.sti`, offsets with `muzzle_reach` 68), turret_flashes.py
  (`--flash-scale 13/10`, roof MG flash and muzzle points), pack_shadows.py
  `b2/render_shadow`;
- `gear`: pack_gear.py `g3/render --palette-from base/tnk4_rot.png --grade
  ja2` (the hull without its running gear, `_trk`);
- `fire`: pack_fire.py `b4/fire_1920 --palette-from base/tnk4_tur.png
  --grade ja2` (`_rcl`, `_fla`); `tnk4_tur_rcl.sti` a copy of the new
  `tnk4_tur.sti`;
- `lights`: pack_gear.py `g4/render2 --lights` (`_lgt`);
- footprint `TNK4_ROT.JSD` 11 x 3 (`--front 5 --rear 5 --half-width 1`, as
  the T-55's went 9 x 5 -> 9 x 3);
- vehicles.json `unitsPerMetre` 15 -> 13 (10 x the scale: exhaust, dust,
  lamps).

Installed (cmp-checked); the 1.5 times files and the 11 x 5 footprint backed
up in `E:/JA2_Release1/backup_tnk4_x1_5_before_x1_3_2026-12-12`.

### The wheels and tracks seen turning (2026-12-21, after G5)

**Not checked in the game yet.** The turning wheels and the moving tracks
were hardly seen: the game drives 1 world unit = 1/13 m a step, half a link
(0.153 m), so the 8 phases of one link showed only the phases 0, 4, 0, 4.
(The T-90's link of 0.138 m gives 0, 4, 0, 5, 1, 6 ...)

- **Four links a cycle:** the 8 phases are now four links, half a turn of a
  road wheel (the drivers' phase x 4); a step is one phase. vehicles.json
  `trackLink` 0.153 -> 0.612 (metres a cycle). As many frames as before.
- **Marks** (repeating once a cycle, so without a jump): each road wheel and
  idler two worn sandy patches opposite each other, darker between them, at
  its own angle; the tracks dusty and dark links, every four links the same.
- **Road wheels 10 % larger** (0.575 -> 0.63 m, the real ones about 0.635 m),
  still standing on the track.
- Two variants of the tracks' marks, chosen by vehicles.json tank 3 `"hull"`
  (restart the game): `tnk4_rot.sti` subtle (set), `tnk4_strong_rot.sti`
  stronger; the same hull, lamps and shadow pictures under both names.
- Made by `E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/wheel_marks/wheel_marks.py`
  on `b3/m1a2_hull_gear.blend` (LIGHT 0.6, DARK 0.5, TRACK 0.35 / 0.65,
  WHEEL_SCALE 1.1), `render_tank_32.py --gear 8`, pack_gear.py as for the size
  1.3; the hull's picture came out the same. Installed (cmp-checked), the
  former `_trk` in `E:/JA2_Release1/backup_tnk4_trk_before_wheel_marks_2026-12-21`.
- **For the next vehicles:** links a cycle chosen so that a step
  (1 / `unitsPerMetre` m) is about one phase, the marks repeating once a
  cycle. The user compares the two variants in the game first.

## 4. Tools to extend (tools/blender)

| Tool | Change | Stage |
|---|---|---|
| render_tank_32.py | `'m1a2'` model entry; separate gun object; points export (`<hull>.points.json`); passes: flash + gun recoil, running gear (phases), lights | B2, B4, G1, G3, G4 |
| pack_frames.py | RGBA sheets with durations for `_fla`, `_rcl`, `_trk`, `_lgt` (most of it exists for `_fla`) | B4, G3, G4 |
| pack_shadows.py | unchanged (the M1A2's names only) | B2 |
| m1a2_split.py (model folder) | new: the cut, the empties, the lenses | B2 |
| particle puffs | a small Blender scene or a script making the puff sprites (smoke dark / light, dust light brown) | G1 |

## 5. Work and order

| Stage | Days |
|---|---|
| B1 clean-up | 1-2 |
| B2 cut, requirements, first install | 2-3 |
| B4 + G2 flash, gun recoil, rock | 3-4 |
| G1 particles, exhaust, dust, shot light | 5-7 |
| B3 + G3 running gear | 5-7 |
| G4 headlights | 5-7 |
| G5 the M1A2 in the game | 2-3 |
| **Total** | **about 4-6 weeks** |

After this the T-90 needs only B1, B2, B3 and the passes (about a week);
the T-55 gets the effects by adding its empties and re-rendering (the
running gear needs its wheels separated first).

## 6. Rules kept

- No save compatibility: the headlight state is a save format change, a
  new game.
- Every new data field or file the game needs is copied to
  E:\Release1\externalized (compared first, CRLF kept).
- The generated model and every installed picture are backed up before
  they are replaced.
- Commits only on request, after the user's check in the game.

## Later: roof machine gun flash from Blender (2026-12-14)

The M1A2 shares the T-90's new machine gun flash: see
docs/t90-pipeline-plan.md, "Roof machine gun flash from Blender"
(`tnk4_tur_mgf.png`, not checked in the game yet).

## Later: cannon flash and wreck (2026-12-16)

The M1A2's cannon flash is now its own white fireball of 12 frames
(docs/tank-muzzle-flashes-plan.md, stage 4), and it leaves its own burnt
wreck, brown (docs/tank-wrecks-plan.md); both checked in the game by the
user 2026-12-16.
