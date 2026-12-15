# Tank sight plan

Status: **COMPLETE 2026-12-14**, all stages checked in the game. Decided 2026-12-14: S1-S7
all as recommended (S1 A, S2 A, S3 A, S4 B, S5 B, S6 A, S7 A). Branch `Additional_Animations`:
stage 1 f7784879a, stage 2 9591537d9, stage 3 acb5f56b2, stage 4 22c60fbd2, stage 5 (docs) next
to them. The current state: docs/vehicles-current-implementation.md, section 16.

Progress: stage 1 (game.json tank_sight 0/0, the original +5/26 only for the enemy tanks) checked in the game by the user 2026-12-14.
Stage 2 (vehicles.json sightPoint: T-55 [0.8, 0, 2.2], classic tank [0.5, 0, 2.0], M1A2
[0.9, 0, 2.4], T-90 [0.9, 0, 2.2], the turret's front top, estimated from the turret ring places
in render_tank_32.py and the real heights) checked in the game by the user 2026-12-14.
Stage 3 (CrewLookDirection by role, UpdateCrewLookDirections re-looks when the turret or
the hull turns; Overhead.cc still copies the hull direction to the crew, harmless) checked
in the game by the user 2026-12-14.
Stage 4 (vehicles.json nightSight: T-55 3, M1A2 and T-90 8, classic tank none; the better of
the goggles and the sights, CrewNightSight) checked in the game by the user 2026-12-14.

## 1. The problem

In the game, enemies spot a player tank from a few tiles further than the crew spots
them. At night the gap is large. This applies to all four player tanks (T-55, classic
tank, M1A2, T-90).

## 2. How it works now (code read 2026-12-14)

### The crew looks

- The player's vehicle does not look itself: `ManLooksForMan` / `HandleSight`
  skip `SOLDIER_VEHICLE` of `OUR_TEAM` (`OppList.cc`). The crew does, each member with
  his own sight (goggles, NIGHTOPS, light, smoke).
- Every crew member stands on the tank's **base (centre) tile**
  (`UpdateAllVehiclePassengersGridNo`). Distances (`PythSpacesAway`) and the line of
  sight start there, at a **crouched** eye height (`CROUCHED_LOS_POS`, the passengers
  crouch inside).
- While driving, `Overhead.cc` gives every crew member the **hull direction**
  (`bDirection = vehicle bDirection`). The turret (`ubTurretDirection`) plays no part.
- A crew member not aware of an enemy uses the `gbLookDistance` cone:
  straight 26, angle 26 (our team), side 14, side-behind and behind 0 tiles.
- Darkness (`gbLightSighting`): normal night (level 12) = 43 % → about 11 tiles.
- The tank's own hull does not block the view: the tank JSD structures carry
  `STRUCTURE_TRANSPARENT` (flags 0x8090 in `TNK5_ROT.JSD`, `TNK2_ROT.JSD`).
- The T-90 reaches about 4 tiles in front of its centre (33 footprint tiles), so from
  the front of the hull the crew sees about 4 tiles less than its range.

### The enemy looks at the tank

- The target is only the tank's **base tile**, aimed at head height
  (`CalculateSoldierZPos`, `TANK` → `HEAD_TARGET_POS`). Barrel, front or sides are not
  separate targets. Footprint size does not matter (all tiles transparent).
- `DistanceVisible` (`OppList.cc`): if the subject is a `TANK`,
  `sDistVisible = max(sDistVisible + 5, MaxDistanceVisible())` – **+5 tiles and never
  less than 26**, whatever the light and the looker's facing. Original JA2 rule meant
  for the enemy tanks; it now also works against ours.
- `SoldierToSoldierLineOfSightTest` (`LOS.cc`): a `TANK` target gets **no tree
  reduction** (`ubTreeReduction = 0`).
- The engine (`VEHICLE_ENGINE_NOISE` 25, every step, `Overhead.cc`) is heard far.
  `HearNoise` turns the listener and looks with `DIRECTION_IRRELEVANT` = full 26 + 5.
  An enemy who heard the tank looks at it with full range in any direction afterwards
  (`bAware`).

### Numbers (from the tank's centre)

| Case | Enemy sees the tank | Crew sees the enemy |
|---|---|---|
| Day, straight | 31 | 26 (about 22 from the hull front) |
| Day, enemy heard the engine | 31 in any direction | 26 ahead, 14 side, 0 behind |
| Normal night | at least 26 | about 11 (more only with goggles) |
| Target in trees | no reduction | normal reduction |

## 3. Decisions

### S1 – the "tank is seen far" bonus (+5, minimum 26)

- **A (recommended)** – keep it only for the original enemy tanks (`TANK_NE`/`TANK_NW`);
  for player tanks use values from `game.json` `"tank_sight": { "seen_bonus": 0,
  "seen_min": 0 }`, so they can be tuned without a build.
- B – remove it for all tanks.
- C – keep it, and give the crew the same bonus (both see further).

### S2 – trees and bushes in front of a tank

- **A (recommended)** – keep: a tank is too big to hide behind a bush.
- B – reduce sight to the tank through trees like a standing man.

### S3 – engine noise

- **A (recommended)** – keep (25 per step, enemies turn to the sound). With S1 A an
  enemy who heard the tank sees it at 26, not 31.
- B – own volume per vehicle in `vehicles.json` (`"engineNoise"`), default 25.

### S4 – where the crew looks from

- A – the centre tile, as now.
- **B (recommended)** – a `"sightPoint": [forward, right, up]` metres per vehicle in
  `vehicles.json`, converted like `lampPoints` (`unitsPerMetre`, hull direction,
  `pictureShift`): the turret hatch / sights. It gives the tile the distance and the
  line of sight start from, and the eye height (`up`). Without the entry: centre tile,
  crouched, as now.
- C – the front tile of the hull in the hull direction (better ahead, worse behind).

### S5 – which way the crew looks

- A – hull direction for everyone, as now.
- **B (recommended)** – by role (`TankRole`): **Commander** 360° with full range
  (periscopes, no cone), **Gunner** the turret direction (`ubTurretDirection`),
  **Driver** the hull direction, **Loader** the turret direction. Other vehicles
  (Hummers, cars) unchanged.
- C – the whole crew 360° with full range.

### S6 – which point of the tank the enemy aims his sight at

- **A (recommended)** – the centre tile, as now (with S4 B both sides measure from
  about the same middle point; fair).
- B – the nearest footprint tile to the looker (the barrel or the front is seen
  first). More realistic, but the enemy sees the tank up to ~4 tiles earlier again.

### S7 – night sights of modern tanks

- **A (recommended)** – `"nightSight": tiles` per vehicle in `vehicles.json`, added at
  night (light level above day) for the Commander and the Gunner, like the goggle
  bonus: M1A2 and T-90 (thermal) e.g. 8, T-55 e.g. 3 (infrared), classic tank 0.
  Values from data, tuned in the game.
- B – none; the crew relies on its own goggles.

## 4. Stages (with the recommended answers)

1. **Target bonus** (S1): `game.json` `tank_sight`, `DistanceVisible` reads it for
   player tanks; original tanks keep +5/26. Test: game.json parsing.
2. **Sight point** (S4): `vehicles.json` `sightPoint` + schema + parsing
   (`VehicleModel`), helper `CrewSightOrigin(SOLDIERTYPE const&, GridNo&, FLOAT& z)`
   used by `ManLooksForMan` (distance), `SoldierToSoldierLineOfSightTest`,
   `SoldierTo3DLocationLineOfSightTest`, `HearNoise` (turn/look) and the cursor
   distance checks in `Handle_UI.cc`. Data: points for the four tanks measured on the
   models (as the lamp points). Test: parsing.
3. **Directions by role** (S5): in `DistanceVisible` / `ManLooksForMan` a crew member
   of a tank gets his facing from his role (Commander = `DIRECTION_IRRELEVANT`,
   Gunner/Loader = turret, Driver = hull); `Overhead.cc` no longer copies the hull
   direction to all of them. Re-look when the turret turns.
4. **Night sights** (S7): `vehicles.json` `nightSight`, bonus in `DistanceVisible`.
5. **Docs**: this plan's status, `docs/vehicles-current-implementation.md`.

No save format change is needed (all values from data and roles).

## 5. Checks in the game

- Day: an enemy and the tank approach head-on on open ground – who sees whom first
  (expected: the crew at about the same distance as the enemy, or first with a
  commander).
- Night without goggles, with goggles, T-90/M1A2 vs T-55.
- An enemy behind the tank: the commander sees him (S5 B), the driver alone does not.
- Turret turned sideways: the gunner sees that side.

## 6. Extension: the Hummers (2026-12-14)

Asked by the user after the plan was complete: both Hummers (the classic one and the M1025)
get the tanks' rules where they fit.

- **Sight point:** vehicles.json `sightPoint` [-0.2, 0, 2.3] on both: the roof turret, the
  gunner's head above the roof. In a Hummer it counts **only for the Gunner** in the turret
  (`CrewSightPoint`); the Driver and the passengers look from the middle tile as before.
- **Directions:** the Driver looks the hull's way, the Gunner the roof turret's
  (`CrewLookDirection`); the others their own (the vehicle's while driving). The crew looks
  again when the turret or the hull turns (`UpdateCrewLookDirections`).
- **Unchanged:** no night sights, being seen as a standing man (no tank bonus), the
  Eldorado, the jeep, the ice cream truck and the motorbike (no sight point, no roles).

Progress: checked in the game by the user 2026-12-14.

## 7. Extension: the other cars (2026-12-14)

Asked by the user: vehicles.json `sightPoint` for the Eldorado [0.2, 0, 1.2] (a low car), the ice
cream truck [1.0, 0, 1.8] (the cab, high up), the jeep [0, 0, 1.4] (open seats) and the motorbike
(chopper) [0, 0, 1.4] (the rider). The whole crew looks from it (data only, no code). Nothing else
changes for them: no roles, no night sights, seen as a standing man.

Progress: checked in the game by the user 2026-12-14.
