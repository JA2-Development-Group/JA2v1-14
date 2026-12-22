# Tank muzzle flashes plan

Status: **COMPLETE 2026-12-16**. Decided 2026-12-15: F1-F8 all A (F4, F5: from the user's
pictures or descriptions), F9 A (the M1A2's 12 frames). Stages 1-3 done and checked in the game
by the user 2026-12-15; stage 3a (the flashes turn, section 5 below, a1d7bc01d, d6910e758) and
stage 4 (M1A2, section 6 below, 3809f5b76) checked in the game by the user 2026-12-16 (git
notes); stage 5 (docs) done 2026-12-16 (section 7). Branch `Additional_Animations`.

## 1. The request

Each of the four player tanks gets its own cannon flash:

| Tank | Profile, files | Now | Wanted |
|---|---|---|---|
| tank 2, classic | PROF_TANK2, TNK2_ROT / TNK2_SHT | the original flash of TNK2_SHT | unchanged |
| T-55 | PROF_TANK, `tnk3_tur*` | the classic flash cut from TNK2_SHT, scaled (`turret_flashes.py --flash-from`, `tnk3_tur_fla.sti`) | the T-90's present flash |
| M1A2 | PROF_TANK3, `tnk4_tur*` | Blender: one ragged fireball, core + outer (`make_flash`, `tnk4_tur_fla.png`) | a new flash of its own |
| T-90 | PROF_TANK4, `tnk5_tur*` | Blender: two billowing lobes of puffs (`make_billow_flash`, `tnk5_tur_fla.png`) | a new flash of its own |

## 2. How a tank's flash is made now

- `tools/blender/render_tank_32.py --fire` renders, for each of the 32 turret directions, the
  gun's recoil frames (`RECOIL_STEPS`, 6) and the flash frames (`FLASH_SCALE`, 8, about
  0.3 s by `FLASH_MS`). The flash sits at the muzzle in the turret's own coordinates
  (`turret_barrel_tip_x`, `gun_axis`); the turret and its child `Gun` are holdouts, so they
  hide the flash where they stand in front of it.
- `pack_fire.py` packs them as `<turret>_fla.png` and `<turret>_rcl.png` (+ `.png.json` with
  the frame times). The game draws the flash by the turret's direction; no game code knows
  the flash's look, so new flashes are data only.
- A model needs in `MODELS`: a `Gun` child of the turret, `gun_axis`, `gun_recoil`, and
  `flash` to pick the shape (`'billow'` = the T-90's; else `make_flash`, the M1A2's).
- The T-55 (`'realistic'`, `tank_realistic_turret.blend`) has none of these yet: its gun is
  part of the turret's mesh, its flash comes from the classic STI and its recoil frames from
  `turret_recoil.py` (a picture shift, docs/tank-recoil-plan.md).

## 3. Decisions

**F1. How the T-55 gets the T-90's flash**
- **A (recommended)**: rendered again in Blender on the T-55: the gun cut from its turret as a
  `Gun` child, `gun_axis`, `gun_recoil` and `flash: 'billow'` in its `MODELS` entry, then
  `--fire`. The turret and gun hide it correctly in all 32 directions and it starts at the
  T-55's own muzzle.
- B: the T-90's `tnk5_tur_fla.png` copied as `tnk3_tur_fla.png`. Quick, but the T-90's turret
  and longer gun are cut out of the flash: holes and a wrong start in many directions.

**F2. The T-55's flash size**
- **A (recommended)**: scaled to the T-55's 100 mm gun, about 0.8 of the T-90's 125 mm
  (a `flash_scale` in `MODELS`, the puffs are in the T-90's turret units now).
- B: the same size as the T-90's.

**F3. The T-55's gun recoil frames**
- **A (recommended)**: from the same Blender render (the real gun sliding back, as the M1A2's
  and the T-90's), replacing the `turret_recoil.py` frames.
- B: keep the `turret_recoil.py` frames; only the flash new.

**F4. The T-90's new flash look**
- **A (recommended)**: from your picture or description, as its present flash was made (the
  photo of 2026-12-14).
- B: my proposal: a long narrow jet of flame straight ahead (about 3 m) out of a smaller
  fireball at the muzzle, bright yellow-white, quickly cooling to orange, a dark smoke cloud
  left behind.

**F5. The M1A2's new flash look**
- **A (recommended)**: from your picture or description.
- B: my proposal: a large round fireball well ahead of the muzzle (the M256's flash about
  2-3 m wide), a white-hot core, a short ring of side flame at the muzzle, a grey smoke ball
  as it fades.

**F6. Frames and duration**
- **A (recommended)**: as now, 8 frames, about 0.3 s, for all three (the shot's smoke and
  dust are the game's particles, docs/vehicle-particles-plan.md).
- B: longer, 12-16 frames, about 0.5 s, the fire turning into smoke in the picture itself
  (the game reads any count and times from `.png.json`).

**F7. The present files**
- **A (recommended)**: backed up before each install in
  `E:/JA2_Release1/backup_tank_flashes_2026-12-15`; the T-90's present flash stays in the
  code as `'billow'` (now the T-55's), the M1A2's as the default `make_flash`.

**F8. Order**
- **A (recommended)**: the T-55 first (a known look on a new model), then the T-90, then the
  M1A2, each checked in the game before the next.

## 4. Stages (if all A)

1. **T-55 model**: the gun cut from `tank_realistic_turret.blend` as `Gun` (a small split
   script, as `b2_split.py`), measured `gun_axis`, `gun_recoil`, `muzzle_reach`;
   `MODELS['realistic']` with `flash: 'billow'`, `flash_scale` 0.8.
2. **T-55 render and install**: `--fire` at its 1.3x pack scale, `pack_fire.py` as
   `tnk3_tur_fla` / `tnk3_tur_rcl`; game check.
3. **T-90 new flash**: a new shape function from F4 (`flash: '<name>'`), render, install
   as `tnk5_tur_fla` / `_rcl`; game check.
4. **M1A2 new flash**: the same from F5, install as `tnk4_tur_fla` / `_rcl`; game check.
   **12 flash frames** (the user, 2026-12-15, F9 A below), not 8.
5. **Docs**: the pipeline plans and `docs/vehicles-current-implementation.md`.

Progress: stage 1 done 2026-12-15: `tank_realistic_turret_gun.blend` (gun_split.py in
`E:/ToBeMerged/Animations/VEHICLES/tank_realistic/flash`: Gun x -0.952..-0.198, origin at the
mantlet (-0.200, 0, 0.0655), the muzzle empty at -0.952); `MODELS['realistic']` gun_axis
(0, 0.0655), gun_recoil 0.068, flash 'billow', flash_scale 0.8, muzzle_reach 4.70;
render_fire scales the flash by flash_scale.

F1 changed on the user's picture (2026-12-15, the same two billowing lobes as the T-90's photo):
not the T-90's flash as it is but an improved one, `flash: 'billow2'` (`billow2_puffs`: a fixed
seed, many small puffs on each lobe's surface round a few big inner ones, small tongues out of
the surface for ragged edges, a strong yellow-white / dark red contrast inside every puff, smoke
only trailing back at the muzzle; `--flash billow|billow2|ball` picks a flash for a test render),
chosen by the user on previews (two rounds: grey smoke discs over the fire removed, edges made
ragged).

Stage 2 done 2026-12-15: `render_tank_32.py --model realistic --fire --resolution 1920` on
`tank_realistic_hull.blend` + `tank_realistic_turret_gun.blend` -> `tank_realistic/flash/fire_1920`;
`pack_fire.py ... --turret tnk3_tur --palette-from <installed tnk3_tur.png> --match-colours
colour_reference.webp --frames-from tank_realistic/render --saturation 1.6 --scale 13/10` ->
`tank_realistic/flash/game`: `tnk3_tur_rcl.png` (192 frames; its rest frame equals the installed
turret, mean difference 1.3 of 255), `tnk3_tur_fla.png` (256 frames, widest 85 px). Installed
(cmp ok; the PNGs win over the STIs of the same names); the old `tnk3_tur_fla.sti` and
`tnk3_tur_rcl.sti` backed up in `E:/JA2_Release1/backup_tank_flashes_2026-12-15/t55`. Checked in the game by the user 2026-12-15 (912524647).

Stage 3 done 2026-12-15 (the user's photo: an M1A2 firing, one huge nearly white fireball, its
rim ragged yellow-orange billows, flame along the ground, no dark smoke): `flash: 'fireball'`
(`fireball_puffs`, seed 1990, made in metres at 4.5 m a unit: ten white-hot inner puffs, 70
billows on an ellipsoid 4.8 x 3.8 x 3.8 m centred 2.6 m ahead, 26 ragged tongues out of its rim,
ten ground flames, a neck of four puffs at the muzzle; colours `FIREBALL_FIRE`, white to orange
over the eight frames); new `--flash-scale S` overrides a model's flash_scale for a test render.
Sizes 0.4 / 0.55 / 0.7 / 1.0 of the photo compared at game size (the installed hull and turret,
`t90/flash/size_*`); **chosen 0.55 (user)**: `MODELS['t90']` flash 'fireball', flash_scale 0.55.
`render_tank_32.py --model t90 --fire --resolution 2560` on `b2/t90_hull.blend` +
`b2/t90_turret.blend` -> `t90/flash/fire_2560`; `pack_fire.py ... --turret tnk5_tur
--palette-from <installed tnk5_tur.png> --match-colours colour_photo3/t90_photo3_tank.png
--frames-from b2/render --saturation 1.0 --match-contrast 0.75 --highlights 175 --scale 13/10`
(the T90-Best colours) -> `t90/flash/game`: `tnk5_tur_rcl.png` (192 frames; its rest frame
equals the installed turret, mean difference 0.7-1.0), `tnk5_tur_fla.png` (256 frames, widest
120 px). Installed (cmp ok); the old `tnk5_tur_fla.*` and `tnk5_tur_rcl.*` backed up in
`E:/JA2_Release1/backup_tank_flashes_2026-12-15/t90`. Checked in the game by the user 2026-12-15
(25a70f177).

**F9. The M1A2's flash frames (added 2026-12-15, the user: A)**

The screen is drawn at game.json `target_fps` 40, a frame every 25 ms; a flash frame shorter
than that may never be seen (today's 8 frames: 20, 25, 30 ... 55 ms, 300 ms, the first one
often skipped; 300 ms shows at most 12 different pictures).

- **A (chosen)**: 12 frames: 25 ms x 8, then 30, 35, 45, 50 ms = 360 ms; every frame seen at
  40 fps, a quick burst and a slower fade, about the length of today's flash; render time
  about 1.5 x.
- B: 16 frames, 30 ms x 10, then 30, 35, 40, 45, 50, 60 = 560 ms (a longer, slower blast).
- C: 16 frames x 25 ms = 400 ms (frames lost when the game drops below 40 fps).

How: `render_tank_32.py --flash-frames N` (new): the flash's per-frame curves (`FLASH_SCALE`,
`FLASH_GLOW`, `FLASH_FADE`, `FLASH_COLOUR`, the style's colours) stretched smoothly over N
frames, the durations from a list (`--flash-ms 25,25,...`, for A the list above) written to
`fire.json` `flash_ms`; `pack_fire.py` and the game take any number of frames as they are
(docs/tank-flash-frame-durations-plan.md). The recoil keeps its 6 frames. vehicles.json
`flashSpeed` above 1.0 makes A's 25 ms frames shorter than a screen frame: keep the M1A2 at 1.0.

## 5. Stage 3a: the T-55's and T-90's flashes seem to turn (planned 2026-12-15)

The user saw in the game that the new flashes seem to turn by 180-360 degrees while they play.
Checked on the installed files (`tnk3_tur_fla.png`, `tnk5_tur_fla.png`, slow zoomed GIFs and
frame strips of directions 4, 8, 16, 28): the growth and fade are right (bigger to frame 3-4,
yellow-white to orange, frames 5-6 a fading haze, frame 7 empty), the sheet's order is right
(direction-major, 8 frames each) and so is the game's frame choice (direction x 8 + step, the
`.png.json` durations). The turning is in the render, `update_billow_flash` in
`render_tank_32.py`:

- `root.rotation_euler = (f * 9 deg, 0, 0)`: the whole flash rolls about the gun's axis, 63
  degrees over 8 frames, seen as a circling in the directions towards / away from the viewer;
- `noise` `W = f * 0.37 + i * 0.11`: every puff's lumps and the light / dark patches jump to new
  places each frame, read as swirling;
- the puffs' radius `(1 + 0.04 * ((i * 7 + f * 3) % 5))`: each puff pulses at random, the
  surface boils.

(The M1A2's present `make_flash` rolls 23 degrees a frame, about 160 over the flash; its new
flash of stage 4 is made without it.)

Fix (the tool only, a few lines; shape, colours, size and timing unchanged):

1. no roll: `root.rotation_euler` stays (0, 0, 0) for the billow styles;
2. the texture evolves slowly in place: `W = f * 0.06 + i * 0.11` (about a sixth of the change);
3. no random pulse: the radius `radius * (0.55 + 0.45 * grow)` only.

Then, as stages 2 and 3 (render in the background, about the same time as before each):

- T-55: `render_tank_32.py --model realistic --fire --resolution 1920` on
  `tank_realistic_hull.blend` + `tank_realistic_turret_gun.blend` (absolute paths) ->
  `tank_realistic/flash/fire_1920_v2`; `pack_fire.py ... --turret tnk3_tur --palette-from
  <installed tnk3_tur.png> --match-colours colour_reference.webp --frames-from
  tank_realistic/render --saturation 1.6 --scale 13/10`;
- T-90: `--model t90 --fire --resolution 2560` on `b2/t90_hull.blend` + `b2/t90_turret.blend`
  -> `t90/flash/fire_2560_v2`; `pack_fire.py ... --turret tnk5_tur --palette-from <installed
  tnk5_tur.png> --match-colours colour_photo3/t90_photo3_tank.png --frames-from b2/render
  --saturation 1.0 --match-contrast 0.75 --highlights 175 --scale 13/10`;
- a slow zoomed GIF of both before installing (no turning, same growth and fade); the present
  `tnk3_tur_fla.*`/`_rcl.*` and `tnk5_tur_fla.*`/`_rcl.*` backed up in
  `E:/JA2_Release1/backup_tank_flashes_2026-12-15/<tank>_v1`; install (cmp); game check.

May be done together with stage 4 (the M1A2's 12 frames, F9) to render once.

T-55 done 2026-12-16: the fix 1-3 in `update_billow_flash`, rendered to
`tank_realistic/flash/fire_1920_v2`, packed to `tank_realistic/flash/game_v2`
(`tnk3_tur_fla.png` 256 frames, widest 84 px; `tnk3_tur_rcl.png` 192 frames), the old files
backed up in `backup_tank_flashes_2026-12-15/t55_v1`, installed (cmp ok).

T-90 done 2026-12-16: rendered to `t90/flash/fire_2560_v2`, packed with the T90-Best colours
to `t90/flash/game_v2` (`tnk5_tur_fla.png` 256 frames, widest 119 px; `tnk5_tur_rcl.png` 192
frames), the old files backed up in `backup_tank_flashes_2026-12-15/t90_v1`, installed (cmp ok).

## 6. Stage 4: the M1A2's own white fireball, 12 frames (2026-12-16)

The user's photo: an M1A2 firing in the desert, one round, nearly white fireball right ahead of
the muzzle (it reaches a little back past it and down to the ground), a cauliflower surface with
yellow-orange only at its rim, a thin orange flame line along the ground under it, no smoke.
Measured on the photo by the hull (7.93 m): the ball 5.3 m wide, 4.7 m high, its middle about
2 m ahead of the muzzle and 0.6 m above it, the muzzle 1.8 m above the ground.

`render_tank_32.py`:

- `flash: 'abrams'`: `abrams_puffs()` (seed 2003, metres at the M1A2's 4.97 m a unit): 12
  white-hot inner puffs, 48 big billows on a ball 5.3 x 5.3 x 4.7 m centred 1.7 m ahead and
  0.6 m up (30 % white-hot), 14 small tongues on its rim, 40 small puffs of kind 3 as the ground's
  orange flame line from 1.8 m behind the muzzle to 5.2 m ahead, a neck of three puffs; a milder
  cauliflower shading than the T-90's fireball; the rim two colour steps more orange than the
  core;
- its own 12-frame tables (F9 A): `ABRAMS_MS` 8 x 25, 30, 35, 45, 50 ms (360 ms),
  `ABRAMS_SCALE`, `ABRAMS_GLOW`, `ABRAMS_FADE`, `ABRAMS_FIRE` (white-yellow to dark orange);
- `flash_profile(style, frames, ms)`: a style's per-frame tables, resampled to another count by
  `--flash-frames N` or `--flash-ms 25,25,...` (any billow style); the 8-frame styles give the
  same tables as before; `fire.json` `flash_ms` from the profile;
- no roll, the slow texture of stage 3a.

Sizes 0.4 / 0.55 / 0.7 / 1.0 of the photo compared at game size (installed hull and turret,
`m1a2_abrams/flash/size_*`, the first look too pale and beaded was redone); **chosen 0.7
(user)**: `MODELS['m1a2']` `flash: 'abrams'`, `flash_scale: 0.7`.

Render: `render_tank_32.py --model m1a2 --fire --resolution 2560` on `b2/m1a2_hull.blend` +
`b2/m1a2_turret.blend` -> `m1a2_abrams/flash/fire_2560`; pack: `pack_fire.py ... --turret
tnk4_tur --palette-from <installed tnk4_tur.png> --grade ja2 --scale 13/10` ->
`m1a2_abrams/flash/game`: `tnk4_tur_rcl.png` 192 frames (its rest frame the installed turret's
size and offset), `tnk4_tur_fla.png` 384 frames (12 a direction, widest 179 px; the sheet 55115 x
171, under the PNG loader's 65535 width limit). The old files backed up in
`E:/JA2_Release1/backup_tank_flashes_2026-12-15/m1a2_v1`, installed (cmp ok). vehicles.json
`flashSpeed` of the M1A2 stays 1.0. Checked in the game by the user 2026-12-16.

## 7. Stage 5: docs (done 2026-12-16)

`docs/vehicles-current-implementation.md` section 19 (the three tanks' flashes from Blender,
the M1A2's 12 frames); the pipeline plans `docs/m1a2-abrams-pipeline-plan.md` and
`docs/t90-pipeline-plan.md` point here for their present cannon flash.

How to make a tank's flash again (the T-55's `realistic`, the M1A2's `m1a2`, the T-90's `t90`):
`render_tank_32.py --fire --model <model>` on the turret with its `Gun` (`--flash` and
`--flash-scale` from `MODELS`; `--flash-frames`, `--flash-ms` for another frame count and
tempo; `--resolution` big enough for the long barrel's flash), then `pack_fire.py` with the
installed turret's palette and the tank's pack scale 13/10 -> `<turret>_fla.png` and
`<turret>_rcl.png` (+ `.png.json` with `framesPerDirection` and `durations`); the PNG
replaces the STI of the same name. The game plays any frame count; one screen frame is 25 ms
at game.json `target_fps` 40.
