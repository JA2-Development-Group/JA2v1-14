# Tank Commander's leadership plan

Status: **COMPLETE 2026-12-15**: L1 B, L2-L8 A; stages 1-2 checked in the game by the user. Branch `Additional_Animations`.

## 1. The request

A player's tank and its crew get bonuses from the Leadership of the tank's Commander, only
from the Commander's:

| Commander's Leadership | Commander's sight | Driver's AP | Gunner's hit chance |
|---|---|---|---|
| 0-25 | - | - | - |
| 26-50 | +1 tile | +1 | +3% |
| 51-75 | +2 tiles | +2 | +6% |
| 76-100 | +3 tiles | +3 | +10% |

The AP stay at most 25 (`AP_MAXIMUM`).

## 2. How it works now

- Leadership is a stat (0-100, `bLeadership`), not a trait: every merc has some.
  `EffectiveLeadership` (`SkillCheck.cc`) is the value the game uses: the stat, +20% while the
  merc is tipsy (drunk level FEELING_GOOD).
- Sight: `DistanceVisible` (`OppList.cc`) gives the range in tiles; the tank crew already get
  their night sights there by role (docs/tank-sight-plan.md).
- AP: with `vehicle_ap_from_driver` the tank has its Driver's AP, set at the turn start
  (`CalcNewActionPoints`, `SyncVehicleAPFromDriver`, docs/vehicle-driver-ap-plan.md).
- Hit chance: `CalcChanceToHitGun` (`Weapons.cc`) takes the tank's aim from its Gunner
  (`aimer`); the chance ends between `MINCHANCETOHIT` and `MAXCHANCETOHIT`.

## 3. Decisions

**L1. Which Leadership counts**
- A: `EffectiveLeadership` of the Commander (the stat, +20% while he is tipsy).
- **B (recommended)**: the bare stat, as the merc's panel shows it.

**L2. When the Commander gives it**
- **A (recommended)**: only an able Commander in the Commander's seat: conscious, at least
  OKLIFE, not asleep or collapsed. A wounded-out Commander gives nothing.
- B: whenever someone sits in the seat.

**L3. The Driver's AP**
- **A (recommended)**: added at the turn start to the Driver's AP while he drives a tank with
  such a Commander, at most 25; as the tank shares his pool, the tank has them too. A change of
  Commander or Driver during the turn changes nothing until the next turn. The Driver keeps
  the unused bonus AP if he gets out (as the rest of his AP).
- B: recounted at once on every change of seats during the turn.

**L4. The Gunner's bonus**
- **A (recommended)**: percentage points added to the final hit chance (before its cap
  `MAXCHANCETOHIT`) of every shot of the tank: the cannon and the roof machine gun.
- B: the cannon only.

**L5. The Commander's sight**
- **A (recommended)**: +1/+2/+3 tiles to the Commander's sight range by day and by night (after
  the light and his night sights, as Night Ops), when he looks for the enemy.
- B: by night only.

**L6. Which vehicles**
- **A (recommended)**: the four player tanks only (only they have a Commander).

**L7. Where the values live**
- **A (recommended)**: game.json `"tank_commander_leadership"`: a table of tiers
  `[ { "min": 26, "sight": 1, "ap": 1, "hit": 3 }, { "min": 51, ... }, { "min": 76, ... } ]`,
  an empty table = off; values tunable without a build.
- B: fixed in the code.

**L8. Showing it**
- **A (recommended)**: nothing extra; the AP in the team panel and the chance on the cursor
  show it.
- B: a line in the Commander's description or a message at the turn start.

## 4. Stages (if all A)

1. game.json `tank_commander_leadership` and the helper `CommanderLeadershipTier(tank)`
   (`Vehicles.cc`); the Gunner's hit chance bonus.
2. The Driver's AP at the turn start (capped at 25) and the Commander's sight.
3. Docs: `docs/vehicles-current-implementation.md`, plan complete.

Progress: stage 1 (game.json tank_commander_leadership, TankCommanderLeadershipTier, the
Gunner's hit chance bonus) 61f0e398a pushed, checked in the game. Stage 2 (the Driver's AP
at the turn start in CalcNewActionPoints, at most 25; the Commander's sight in DistanceVisible)
107302c61 pushed, checked in the game (2026-12-15). Stage 3 (docs: `docs/vehicles-current-implementation.md`
section 18) done 2026-12-15 - plan COMPLETE.
