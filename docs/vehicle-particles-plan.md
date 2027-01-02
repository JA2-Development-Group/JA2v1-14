# Vehicle particles: exhaust, track dust, shot dust (stage G1)

Status: plan written 2026-12-12; decisions D1-D7 all A (user, 2026-12-12); stage 1 game-verified 2026-12-12. Branch: `Additional_Animations`.
Stage G1 of [m1a2-abrams-pipeline-plan.md](m1a2-abrams-pipeline-plan.md);
decided in [tank-running-gear-and-effects-analysis.md](tank-running-gear-and-effects-analysis.md)
section 11 (exhaust, track dust and shot dust as world particles, by
terrain, kind per vehicle).

## Goal

A tank leaves a trail of exhaust while driving, raises dust from its tracks
on soft ground, and a cannon shot kicks up dust around the hull and leaves
smoke at the muzzle, with a short flash of light. Purely visual: no game
effect (no smoke cover, no line of sight change), nothing saved.

## Facts (code, 2026-12-12)

- **Animated tiles (`Tile_Animation.cc`).** `CreateAnimationTile()` with a
  `zCachedFile` makes a level node on a grid number (object, structure,
  on-roof, topmost level) drawing a tile cache file (`Tile_Cache.cc`, up to
  50 files, least used ones swapped out) at a world position (`sX`, `sY` in
  world units, `sZ` height), frame after frame (`sDelay` or a PNG's
  `duration`s, `GetAniTileFrameDelay()`), deleted at the end
  (`ANITILE_FORWARD`) unless looping. Explosions and gas use it.
- **Full colour works.** A tile cache file may be a PNG animation; RGBA
  frames are drawn with alpha blending (`Blt32BPPDataTo16BPPBufferAlphaZ`,
  `RenderWorld.cc`, "Full colour objects: tile cache animations").
- **They are not lit.** That branch draws the colours as they are, day and
  night. Corpses (also tile cache animations) are shaded:
  `Blt32BPPDataTo16BPPBufferShadeZ(..., RGBAShade, ...)` with a shade from
  the light; `CreateBiasedRGBAShades()` (`Lighting.cc`) makes the 16 shade
  levels with the light's colour; the land tile's `ubShadeLevel` holds the
  ground's light.
- **Height.** `LEVELNODE_USEZ` draws a node `sRelativeZ` pixels higher;
  `ANITILE_ANIMATE_Z` lets it change.
- **Terrain.** `GetTerrainType(grid)`: FLAT_GROUND, FLAT_FLOOR, PAVED_ROAD,
  DIRT_ROAD, LOW_GRASS, HIGH_GRASS, TRAIN_TRACKS, LOW/MED/DEEP_WATER.
- **Light sprites.** `LightSpriteCreate("L-R03.LHT")` (the mercs' muzzle
  light, `Soldier_Ani.cc`), `L-R04.LHT` (explosions); placed at a world
  position, removed after a time.
- **Points of the M1A2.** The hull model has empties (stage B2): `exhaust`
  (0.955, 0, -0.12, the rear grille), the track ends (x -0.375 / 0.692,
  y +-0.288, z -0.3875), the muzzle (turret file). The T-55 model has none
  yet.
- **The shot's moment.** `gTurretFlashStart[s.ubID]` / `TankTurretFlashTime()`
  (`Soldier_Control.cc`): the flash, the gun frames and the recoil start
  there; the turret's muzzle per turret frame is in `<turret>.muzzle.json`.

## Design

1. **Particle = a tile cache animation** with the new flag `ANITILE_LIT`:
   RGBA PNG frames with alpha (the puff grows and fades inside the frames,
   durations in its `.png.json`), drawn with the ground's shade of its grid
   number (the biased RGBA shades of the land tile's `ubShadeLevel`, as
   corpses), so smoke darkens at night and takes the colour of lamps and
   fire. Object level, `USEZ` with a start height; one particle file per
   kind (`tilecache/vehicle_exhaust_diesel.png`, ...).
2. **A small spawner** (`Vehicle_Particles.cc`): per vehicle a time of the
   next puff per kind; called from the tactical update; counts the live
   particles (a cap per vehicle and in total); nothing saved, all deleted
   with the sector's animated tiles.
3. **Points in metres on the vehicle** (forward, right, up from the
   vehicle's middle on the ground): `vehicles.json` per vehicle,
   `"effects": { "exhaust": ..., "unitsPerMetre": 15, "exhaustPoints":
   [[-3.61, 0, 1.2]], "trackPoints": [...], "trackFrontPoints": [...] }`,
   printed from the Blender empties by `tools/blender/vehicle_points.py`;
   the game turns them by the hull's 32 directions and scales metres to
   world units by `unitsPerMetre` (10 x the pictures' scale: at scale 1 a
   metre is a tile). The cannon's muzzle comes from the existing
   `<turret>.muzzle.json`.
4. **Exhaust:** `"effects"` `"exhaust": "diesel" | "turbine" | "none"`
   (default none); a puff every N ms while the hull moves or turns, a
   burst of 3-4 when it starts off; diesel dark grey puffs, turbine a faint
   light heat haze.
5. **Track dust:** while moving, at the rear track ends, by terrain: dirt
   and flat ground brown-yellow dust, low grass a little, high grass none,
   road / floor / water none (water spray later).
6. **Shot dust:** at `TankTurretFlashTime` 0: one big low puff under the
   muzzle and 4-6 smaller ones around the hull (by terrain as track dust),
   a muzzle smoke puff rising for 1-2 s; a light sprite at the muzzle for
   about 150 ms.
7. **Pictures:** a generator `tools/vehicle_particles/make_puffs.py`
   (Python + PIL, noise, no Blender needed): RGBA flipbooks 12-16 frames,
   24-64 px, with durations; kinds diesel, turbine, dust, shot_dust,
   muzzle_smoke. Easy to tune and to redraw later.
8. **Switch:** `game.json` `"vehicle_particles": { "enabled": true,
   "exhaust": true, "track_dust": true, "shot_dust": true, "shot_light":
   true, "max_per_vehicle": 16, "max_total": 64 }`.

## Decisions

| | Question | Options | Decision |
|---|---|---|---|
| D1 | The puff pictures | **A** a Python generator (PIL noise), tunable by numbers; **B** Blender smoke simulation renders (more real, slower to make and tune) | A |
| D2 | Where the points come from | **A** metres on the vehicle in `vehicles.json` (from the empties, turned by the game: one set for 32 directions, the T-55's numbers easy to add); **B** per hull frame screen offsets in `<hull>.points.json` (exact to the picture, 32 entries a point) | A |
| D3 | Light on the particles | **A** shaded by the ground's light (new `ANITILE_LIT`, corpses' way); **B** unlit as the explosions (bright smoke at night) | A |
| D4 | Exhaust when | **A** while moving or turning + a burst when starting off; **B** also a slow idle puff while the crew is inside | A |
| D5 | Terrain table | **A** in `game.json` (`vehicle_particles.terrain`: per terrain dust kind and amount); **B** fixed in the code | A |
| D6 | The shot's light | **A** `L-R04.LHT` (explosion size) for about 150 ms; **B** `L-R03.LHT` (a merc's muzzle); **C** none | A |
| D7 | Which tanks | **A** the M1A2 (tank 3) now, the T-55 (tank 1) with points read from its model in the last stage, the classic tank and tank 4 by data later; **B** only the M1A2 | A |

## Stages

1. **Particles drawn:** `ANITILE_LIT` (shaded RGBA tile cache animations),
   the generator with a test puff, a cheat/test spawn of a particle at a
   grid number; unit tests (the shade choice, the generator's frames).
   Game check: puffs by day and night, under lamps.
2. **Points and exhaust:** `vehicles.json` `points` + `exhaust` (schema,
   loading, turning by the hull direction, unit tests),
   `render_tank_32.py` prints the empties in metres; the spawner with the
   caps; the M1A2's turbine haze. Game check: driving and turning.
3. **Track dust** by terrain (game.json table), on start and while moving.
4. **Shot dust, muzzle smoke and the shot's light** at the shot's moment.
5. **The T-55** (empties in tank_realistic.blend, numbers in
   vehicles.json), docs (`docs/png-images.md` table, this plan's status).

Each stage: build, unit tests, game check by the user, then commit on the
user's word.

## Stage 1 done (2026-12-12, game-verified)

- `ANITILE_LIT` (`Tile_Animation.h`): a full colour tile cache animation
  drawn with `LightLevelRGBAShade()` (`Lighting.cc`, unit test
  `Lighting.LightLevelRGBAShade`: the biased RGBA shade of the land tile's
  light level under it) and sorted as a structure of its tile
  (`RenderWorld.cc`).
- `Tactical/Vehicle_Particles.cc`: the kinds (diesel, turbine, dust,
  shot_dust, muzzle_smoke), `SpawnVehicleParticle(kind, world x, world y,
  height)` (structure level, forward once, unit tests `VehicleParticles.*`),
  the cheat **ALT+9** (cheat mode): the next kind at the cursor, 20 px up,
  named in a message.
- `tools/vehicle_particles/make_puffs.py OUT_DIR [--kinds] [--preview]`:
  the five flipbooks `vp_<kind>.png` + `.png.json` (frames cropped, the
  rise baked into the offsets, durations, `"outline": false`); installed in
  `E:/JA2_Release1/Data/tilecache` (copies checked with cmp).
- Game check: ALT+9 on open ground by day, at night, near a lamp; a puff
  behind and in front of the tank.

## Stage 2 done (2026-12-12, game-verified)

- `tools/blender/vehicle_points.py` (Blender: `-- --render-json ...
  --middle X,Y --front-deg DEG --scale 3/2 --exhaust KIND`) prints the
  `"effects"` block from the empties `exhaust*`, `track_*_rear`,
  `track_*_front`; for the M1A2: exhaust [-3.61, 0, 1.2], track ends
  [-2.43, +-1.29, 0] and [2.36, +-1.29, 0], 15 units a metre.
- `vehicles.json` `"effects"` (`VehicleEffects`, `ParseVehicleEffects()`,
  schema, unit test `VehicleParticles.effectsParsing`); the M1A2 (tank 3)
  has its turbine and points.
- `game.json` `"vehicle_particles"` (enabled, exhaust, track_dust,
  shot_dust, shot_light, max_per_vehicle 16, max_total 64; schema).
- `UpdateVehicleParticles()` (called with the tank's turret update in
  `Overhead.cc`): a vehicle with an exhaust, seen, on the ground floor,
  that moved or turned since the last update puffs at its exhaust points
  every 150 ms (diesel) / 200 ms (turbine), +-20 %; after 1.5 s standing
  a burst of 3; caps per vehicle and in total (the particles' lives from
  their frames' durations). `VehiclePointPlace()` (unit test
  `VehicleParticles.pointPlace`): forward (sin a, -cos a), right
  (cos a, sin a), height = up x unitsPerMetre / 10 x 24.5 px.
- Game check (user, 2026-12-12): the turbine haze at 27 % opacity was
  hardly seen; tried 50 % and 75 %, **50 % kept** (`make_puffs.py`
  turbine alpha 128).

## Stage 3 done (2026-12-12, game-verified)

- `game.json` `vehicle_particles` `"dust"`: the chance (0-100 %) of dust
  on each terrain, by the names of `TerrainTypeDefines` (flat_ground 100,
  dirt_road 100, low_grass 35, train_tracks 40, high grass, roads, floors
  and water 0; terrains not named keep these defaults; schema; `GamePolicy::TERRAIN_NAMES`,
  `vehicle_particles_dust`); shot dust (stage 4) uses the same table.
- `UpdateVehicleParticles()`: while a vehicle with `trackPoints` drives or
  turns, a dust puff at each track end every 240 ms +-20 % (and at once
  when it starts off), each by the chance of the terrain under it
  (`VehicleDustPercent()`); driving backwards (`VehicleMovesBackwards()`:
  the move against the hull's direction) at the `trackFrontPoints`.
  Unit tests `VehicleParticles.dustByTerrain`, `VehicleParticles.backwards`.


## Stage 4 done (2026-12-12, game-verified)

- `StartVehicleShotEffects()`, called from `StartTankTurretFlash()` for a
  cannon shot of a seen vehicle on the ground floor:
  - 3 `muzzle_smoke` puffs at the muzzle (the turret's muzzle reach along
    `ubTurretDirection`, `"muzzleUp"` metres high, vehicles.json "effects",
    default 1.5, M1A2 1.83), 1 `shot_dust` 1 m in front of the muzzle and
    5 `dust` puffs 0.5-2 m in front of it within +-60 degrees, by the
    terrain table; above the per-vehicle cap, within the total cap
    (game.json `shot_dust`);
  - at night (ambient light >= `MIN_AMB_LEVEL_FOR_MERC_LIGHTS`) the light
    `L-R04.LHT` at the muzzle's tile for 150 ms (`shot_light`),
    switched off by `UpdateVehicleShotLights()` in the overhead loop.
- `ResetVehicleParticles()` in `TrashWorld()`: the lights and states go
  with the old world.
- Unit test: `VehicleParticles.effectsParsing` reads `muzzleUp`.

## Stage 5 postponed (2026-12-12)

The T-55 stays as it is for now (no "effects" block: no particles); its
points come later. The next tank to get particles is the T-90 (its own
pipeline, as the M1A2's), with its points from `vehicle_points.py`.

## Stage 5 done after all (2026-12-12, user: what of the M1A2's work the T-55 can get without Blender), game-verified

- vehicles.json T-55 "effects": a diesel exhaust on the left rear fender
  [-1.83, -1.42, 1.25], track ends rear [-1.87, +-1.21, 0] and front
  [2.35, +-1.21, 0], `muzzleUp` 1.59, head lamps on the front fenders
  [2.81, +-1.2, 1.15] (the cone light, SHIFT+H and the panel's LIGHTS
  ON / OFF; no lamp glow layer, that needs a render), `unitsPerMetre` 13
  (1.3 times). The model has no empties: the points were measured on
  `tank_realistic_hull.blend` / `_turret.blend` by a read-only script
  (hull 4.00 m a unit, middle x 0.2224, ground z -0.332; track band x
  -0.366 .. 0.689 at y +-0.303; fender top z 0.004; nose top z -0.049;
  barrel end z 0.065).
- Its turret's pace `turretStepMs` 240 (docs/turret-turn-speed.md).
- Barrel recoil frames `tnk3_tur_rcl.sti` without Blender:
  tools/tank_placeholders/turret_recoil.py on the 1.3 times turret
  (`--shifts 10,8,5,3,1 --barrel-half 5`, 40 ms a frame; the turret STI
  shares the PNG's palette), output `tank_realistic/recoil_x1_3`, installed
  in E:/JA2_Release1/Data/Anims/VEHICLES (new file).
- Still only with Blender: the running gear layer (`_trk`, the wheels and
  tracks must be separated first), the lamp glow (`_lgt`) and a rendered
  muzzle flash.

## Later: the shot's puffs from game.json (2026-12-20)

The number and the spread of a cannon shot's puffs, fixed in the code until
then, are game.json `vehicle_particles` `"shot"` (the defaults as before):
`smoke_puffs` 3 out of the barrel `smoke_step` 0.3 m apart; `big_dust_puffs`
1 of the blast's big dust (`vp_shot_dust`) `big_dust_at` 1.0 m past the
muzzle, the first straight ahead, the others within the fan; `dust_puffs` 5 of
small dust (`vp_dust`) `dust_from` 0.5 - `dust_to` 2.0 m past the muzzle
within `dust_angle` 60 degrees to each side of the gun's line. Counts 0-20,
distances 0-10 m (a metre is vehicles.json `unitsPerMetre` world units, a
tile 10), the angle 0-180. Each dust puff still by its terrain's `dust`
chance and within `max_total`. The tank's recoil raises no dust of its own.
Unit test `VehicleParticles.shotParticles`.

## Later: the exhaust's and the tracks' puffs from game.json (2026-12-21)

The pace and the puffs of the exhaust's smoke and of the tracks' dust while
driving, fixed in the code until then, are game.json `vehicle_particles`
(the defaults as before): `"exhaust_puffs"` - a puff from each
`exhaustPoints` point every `diesel_every_ms` 150 / `turbine_every_ms` 200
(20-5000, +-20 %), `puffs` 1 at a time (0-10) scattered up to `spread` 0 m
(0-5); a vehicle standing `start_after_ms` 1500 (0-60000) starts off with
`start_puffs` 3 (0-10), its tracks' dust at once too; `"track_puffs"` - from
each `trackPoints` point (backwards `trackFrontPoints`) every `every_ms` 240,
`puffs` 1, `spread` 0 m. The dust still by its terrain's `dust` chance, all
within `max_per_vehicle` and `max_total`. Unit test
`VehicleParticles.drivePuffs`. Checked in the game by the user 2026-12-21.

## Later: no green tint while the puffs fade out (2026-12-21)

A puff fading out (alpha 5-20 of 255) blended into the 16 bit RGB565 screen
and rounded down changed only the 6 bit green channel of the ground under it,
the 5 bit red and blue not at all: the end of every exhaust and dust puff
looked a little green, the more puffs the more visible. The vehicle
particles (`ANITILE_LIT`) are now blended by `DitheredBlend16()`
(`sgp/VObject_Blitters.cc`): each channel's change rounded up or down by a
4x4 ordered dither, so on average every channel changes by its true amount.
Only these particles; every other picture is drawn as before. Unit test
`PNG.ditheredBlendKeepsTheColour`. Checked in the game by the user
2026-12-21.

## Later: no trail of puffs, and on time (2026-12-21)

The particles' level nodes had no `LEVELNODE_DYNAMIC`: drawn as static
world, a full render (each step of a moving vehicle) left their frame in the
background, and after the vehicle stopped a trail of puffs stayed until the
next full render. They are now `LEVELNODE_DYNAMIC`, drawn every frame over
the restored background. And `UpdateAniTiles()` moved a tile one frame an
update, the time over the frame's duration dropped: with a slow game loop
every frame lasted longer and the puffs faded out too slowly (and more lived
at once than the caps count). The vehicle particles (`ANITILE_LIT`) now keep
to the clock, `AdvanceAniTileByClock()`: the time over carried to the next
frame, frames skipped when the loop is late. Unit test
`VehicleParticles.framesKeepToTheClock`. Checked in the game by the user
2026-12-21.

## Later: the particles' animation pace from game.json (2026-12-21)

game.json `vehicle_particles` `"animation_speed"`: each particle's pace in
percent (10-1000, default 100 = the pictures' own frame durations), keys
`diesel`, `turbine`, `dust`, `shot_dust`, `muzzle_smoke`; 200 twice as fast
(fades out in half the time), 50 half as fast. Kept in the tile's
`ANITILE::usSpeed`, applied by `GetAniTileFrameDelay()` /
`AniTileDelayAtSpeed()`; the particle's life for the caps counted at the same
pace. Unit test `VehicleParticles.animationSpeed`. Checked in the game by
the user 2026-12-21.

## Later: two kinds for a helicopter's missiles (2026-12-25)

docs/ah-64d-apache-pipeline-plan.md, stage G6; both made by `make_puffs.py`,
with their own pace in `"animation_speed"`:

- `rocket_trail`: the light smoke behind a missile, 13 to 38 px, 14 frames,
  1.26 s. One puff each 0.3 tile, so the trail has no gaps (farther apart for
  a very fast missile). Always shown, as the old missile's trail was; at most
  300 at once.
- `rocket_launch`: the cloud where it left, 22 to 74 px, 16 frames, 1.28 s,
  four puffs in the first 140 ms. Switched by `"shot_dust"`.
- `wreck_smoke` (stage G8): black smoke, 28 to 128 px, 26 frames, 2.9 s. Out of
  both engines of a helicopter that falls, and over its wreck for a minute, one
  puff each 100 ms, thinner after 35 s (`WreckSmokePause()`). Switched by
  `"exhaust"`.

`SpawnVehicleParticle()` now also puts a particle over everything (for the
missile that passes in front of a helicopter in the air) and hands out its
tile. `DriftAniTile()` blows a particle on along the ground, slower and
slower (`AniTileDriftShare()`), and lets it rise or fall evenly: the launch
cloud goes back from the missile, and a turning rotor presses it down.
`ANITILE_SHINES` with `ANITILE_LIT` leaves a full colour animation unshaded:
the flying missile with its flame.
