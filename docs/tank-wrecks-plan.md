# The new tanks' wrecks (T-55, T-90, M1A2)

Status: PLAN, written 2026-12-16 (Remote Control mode), branch `Additional_Animations`.
**Decided by the user 2026-12-16: K1-K8 all A** (K1: Claude's recommended look, the
turrets moved or blown off, the tracks kept; K2-K8 as recommended). Next: stage K-B1.

## 1. Today

When a player's tank is destroyed, `VEHICLE_DIE` plays the classic `tk2_wrek.sti`
(TANKPL_DIE, TANKPL3_DIE, TANKPL4_DIE in Animation_Data.cc) and the tank leaves the
classic corpse `TANK2_DEAD` (`gubAnimSurfaceCorpseID[TANK_PLAYER*][STANDING]`,
Animation_Control.cc), in one direction (`Corpse.bDirection = 7`, Rotting_Corpses.cc).
So the T-55 (`TANK_PLAYER`), the M1A2 (`TANK_PLAYER3`) and the T-90 (`TANK_PLAYER4`),
1.3 times and in 32 directions, all leave the same small picture of the old classic
tank.

The M1025 has its own wreck since 2026-12-14 (docs/hummer-wreck-plan.md): a burnt 3D
model rendered in 8 directions with its shadow baked in (`pack_wreck.py`), the corpse
`M1025_DEAD` (`anims/corpses/m1025_wreck.png`, footprint `tilecache/M1025_WRECK.jsd`
copied from the live vehicle's), the dying surface `M1025_DIE` (the same picture), its
brightness by day and night as the live vehicle's (`CorpseBrightness`). The tanks'
wrecks use the same tools and the same code path.

## 2. The look (K1 A)

The wreck must read at the game's size as *a destroyed tank*: the hull with its tracks
says "tank", a turret moved or blown off says "destroyed". Each tank dies in its own
way, as the real ones do:

- **T-55**: the turret stays on the hull, turned about 30-40 degrees from the hull's
  front and tilted a little; the gun lowered to the ground; one track broken and lying
  stretched out on the ground beside the hull, its wheels bare; the other track on.
- **T-90**: the turret blown off (the ammunition carousel's cook-off, typical of the
  T-72 family): lying tilted at the hull's rear corner, partly on the hull, within
  the hull's footprint (K8); a black, burnt-out ring hole where it stood; the tracks
  on.
- **M1A2**: the turret stays (its blow-out panels vent the ammunition): turned a
  little, the gun drooping; the turret's rear (the bustle) burnt out the most, its
  roof panels gone; one side skirt panel missing; the tracks on.

For all three, as the M1025's wreck:

- the paint burnt to grey (the base colour's saturation and value lowered), black soot
  patches (most round the hatches, the engine deck and the turret ring) and rust on
  the hottest parts, matt;
- the road wheels' rubber rims black (burnt);
- the hull sunk a few centimetres and tilted 1-2 degrees;
- the shadow baked in (palette index 254; a corpse gets no code shadow);
- 1.3 times as the live tank (`--scale 13/10`), its own palette, the colours graded
  as the live tank's (`--match-colours` / `--frames-from` of its own pack, so the soot
  stays soot).

## 3. Code

- Three corpse types after `M1025_DEAD` (Rotting_Corpses.h): `T55_DEAD`, `M1A2_DEAD`,
  `T90_DEAD`; their files in both corpse tables (Rotting_Corpses.cc):
  `anims/corpses/t55_wreck.sti`, `m1a2_wreck.sti`, `t90_wreck.sti` (a PNG replaces
  each, no STI needed); footprints `tilecache/T55_WRECK.jsd`, `M1A2_WRECK.jsd`,
  `T90_WRECK.jsd` (K3).
- Three dying surfaces (Animation_Data): `T55_DIE`, `M1A2_DIE`, `T90_DIE` (the
  wreck's picture, 8 directions, `ANIM_DATA_FLAG_NOFRAMES`), set for `TANK_PLAYER`,
  `TANK_PLAYER3`, `TANK_PLAYER4` (K4) with their corpses in Animation_Control.cc.
- The M1025-only checks made a list: a helper `IsModelWreck(corpse_type)` (M1025 and
  the three tanks) where the corpse keeps its 8 directions (TurnSoldierIntoCorpse,
  the unloaded sector's corpse) and in `CorpseBrightness`, which takes the vehicle
  of the wreck (K5).
- The classic tank (`TANK_PLAYER2`, both hull axes) and the enemy tanks keep
  `TANK1_DEAD` / `TANK2_DEAD` (K7).
- Unit tests: the corpse types' files and structures, the dying surfaces, the bodies'
  corpses, the 8 directions, the brightness.
- No save compatibility (project rule): a new game only for saves that hold such a
  wreck.

## 4. Decisions for the user

**K1. The look.** **Decided: A** (section 2). B was the hull alone (no turret, no
tracks, no wheels), C a mix.

**K2. Directions.** **Decided: A.**
- A: 8 (the corpse's own direction, as the M1025's and the helicopter's wrecks; the
  32-direction tank snaps to the nearest 8th, hidden by the explosion)
  *(recommended)*.
- B: 32 (exactly as the hull stood: a new saved field, more code).

**K3. The footprint.** **Decided: A.**
- A: the live tank's (`TNK3_ROT.JSD`, `TNK5_ROT.JSD`, `TNK4_ROT.JSD`, 8 of its
  structures in the corpse's direction order) *(recommended: the wreck has the same
  outline with its tracks)*.
- B: a smaller one of its own.

**K4. The dying animation.** **Decided: A.**
- A: the new wreck's picture (a new surface per tank, 8 directions) *(recommended)*.
- B: the classic `tk2_wrek.sti` for a moment, then the new corpse.

**K5. Brightness by day and night.** **Decided: A.**
- A: as the live tank's (vehicles.json `day_brightness` / `night_brightness` of that
  tank, game.json `tank_brightness`, the night rule) *(recommended: else the wreck is
  as bright at night as the live tank by day)*.
- B: the game's usual corpse shading.

**K6. Smoke over the wreck.** **Decided: A.**
- A: none now (the explosion's smoke only) *(recommended)*; a later stage may add it.
- B: a thin smoke column for some minutes of game time (the world particles of
  docs/vehicle-particles-plan.md, small code).

**K7. The classic and the enemy tanks.** **Decided: A.**
- A: keep their classic wrecks *(recommended: their pictures are classic too)*.
- B: the enemy's tanks get one of the new wrecks.

**K8. Where the T-90's turret lies.** **Decided: A.**
- A: tilted at the hull's rear corner, partly on the hull, inside the live tank's
  footprint *(recommended: K3 A stays true, nobody walks through the turret)*.
- B: on the ground beside the hull (a bigger picture and a wider footprint of its
  own).

## 5. Stages

Scripts in `E:/ToBeMerged/Anims/VEHICLES/<tank>/wreck/`, previews to the chat; installed
early in `E:/JA2_Release1/Data` (new files, nothing replaced).

### K-B1: the T-55's wreck model (half a day - 1 day)

From `tank_realistic_hull.blend` + `tank_realistic_turret_gun.blend`: the turret
turned and tilted, the gun lowered about its mantlet; the tracks are part of the
hull's mesh: one side's track faces cut out (by position, as the M1025's tyres) and
a flat strip of them laid on the ground beside; the burnt material (section 2), the
hull sunk and tilted. Close previews and the game's size; **the user approves the
look**.

### K-B2: the T-90's wreck model (half a day - 1 day)

From `b2/t90_hull.blend` (with its running gear) + `b2/t90_turret.blend`: the turret
lifted off, tilted and laid at the rear corner (K8), the ring hole blackened; the burnt
material; previews; **the user approves**.

### K-B3: the M1A2's wreck model (half a day)

From `b3/m1a2_hull_gear.blend` + `b2/m1a2_turret.blend`: the turret turned a little,
the gun drooping, the bustle burnt out, one side skirt panel removed; the burnt
material; previews; **the user approves**.

### K-B4: render and pack (half a day)

Each as the M1025's: `render_tank_32.py --model <tank> --only hull --frames
0,4,8,12,16,20,24,28` on the joined wreck model, again with `--shadow`;
`pack_wreck.py` with the live tank's grade -> `t55_wreck.png`, `t90_wreck.png`,
`m1a2_wreck.png` (+ `.json`); the footprints (K3).

### K-G1: game code (half a day)

Section 3; unit tests; build and tests.

### K-G2: game check

A tank of each kind destroyed in the game (the dying picture, the corpse in its
direction, its footprint, by day and night, a save and a load).

### K-D: docs

`docs/vehicles-current-implementation.md`, this plan's status.
