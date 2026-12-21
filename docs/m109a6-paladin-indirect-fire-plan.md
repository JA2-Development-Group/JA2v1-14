# M109A6 Paladin: indirect fire (stage E5) - plan

Status: **decided, I1-I10 all A** (the user, 2026-12-21; written the same day, branch
`Additional_Animations`). **COMPLETE**: stages E5.1 to E5.4 done (sections 8 to 11), checked in the game by the user 2026-12-21. This is stage E5 of
[m109a6-paladin-pipeline-plan.md](m109a6-paladin-pipeline-plan.md) (H6 step 2:
a shell on a high arc over walls and roofs, as the mortar's).

## 1. What there is today

Read in the code; the numbers of section 2 are computed with the game's own
physics steps, not measured in the game.

- `HOWITZER_155MM` (item 2210) is a weapon of type `CANNON`: a click fires a
  straight, invisible bullet (`UseGun` -> `LOS.cc`), which explodes where it
  stops as the calibre's explosive (`CannonShell`), now the `MORTAR_SHELL`.
  A wall in between stops it.
- The gun picture already rises with the distance (vehicles.json `"gunAim"`,
  `[[5, 0], [45, 72]]`), but only for looks. For a real arc the order is the
  opposite: near targets need the steep gun.
- The mortar has everything an arc needs: `UseLauncher` ->
  `CalculateLaunchItemParamsForThrow` -> `CreatePhysicalObject`. The shell flies
  as a physics object, leaves smoke puffs, whistles from its highest point,
  explodes on the first thing it hits. The cursor (`TRAJECTORYCURS`) shows the
  tile it will hit and whether something is in the way.

### What cannot be taken over as it is

| | Today, in the mortar's code | For the howitzer |
|---|---|---|
| Launch angle | the vertical part is `sin(angle)` against a horizontal part of 1, so "45 degrees" flies at 35, and no angle ever exceeds 45 | `tan(angle)`, so the shell follows the drawn gun |
| Force | searched in at most 9 tries; at 100 tiles it can end up to 0.9 tile off | solved directly for the range |
| Start | the shooter's tile, near the ground | the drawn muzzle (`GetTankGunMuzzle`), up to 6.5 m high |
| Roofs | a target tile under a roof is "indoors": the angle drops to 6 degrees | the arc stays |
| Skill | `CalcThrownChanceToHit` reads the shooter itself, here the vehicle | the Gunner, as the direct shot does |
| Miss | 1 to about 4 tiles at any distance | grows with the distance (I6) |
| Which shell | several places test for the item `MORTAR_SHELL` by name: exploding on impact, duds, smoke, whistle | a property of the shell, true for both |

A miss near the map's edge can also pick no tile at all (`RandomGridFromRadius`
returns `NOWHERE`, which is then used as a tile). The howitzer's own scatter will
keep to the map; the mortar's gets the same guard.

## 2. The arcs, computed

Flight time (at the game's nominal 20 ms per step) and highest point, for the
true angle of the drawn gun. One level = one storey.

| Gun | 15 tiles | 30 tiles | 50 tiles | 100 tiles |
|---|---|---|---|---|
| 24 | 1.1 s, 3 levels | 1.5 s, 5 | 1.9 s, 7 | 2.7 s, 12 |
| 40 | 1.5 s, 4 | 2.0 s, 7 | 2.6 s, 12 | 3.6 s, 22 |
| 48 | 1.7 s, 5 | 2.3 s, 9 | 3.0 s, 15 | 4.2 s, 29 |
| 56 | 1.9 s, 7 | 2.7 s, 12 | 3.4 s, 20 | 4.8 s, 38 |
| 64 | 2.2 s, 9 | 3.1 s, 17 | 4.0 s, 27 | 5.7 s, 52 |
| 72 | 2.7 s, 13 | 3.8 s, 24 | 4.9 s, 40 | 6.9 s, 78 |

What decides whether a target right behind a building can be hit is the height of
the shell just before it (range 50 tiles, in levels):

| Gun | 1 tile before | 2 tiles before | 3 tiles before |
|---|---|---|---|
| 24 | 0.5 | 1.0 | 1.4 |
| 40 | 0.9 | 1.7 | 2.5 |
| 48 | 1.2 | 2.2 | 3.3 |
| 56 | 1.5 | 2.9 | 4.3 |
| 72 | 3.1 | 6.0 | 8.8 |

So **from 48 degrees up the shell clears a one-storey wall standing directly
before the target**; lower arcs hit it. All arcs fit the physics' number range
(the highest needs about 20 000 of 32 767 height units).

## 3. Decisions

**All A (the user, 2026-12-21).**

**I1. How the player chooses between the direct shot and the arc.**
A: the weapon mode key (B) and button switch between DIRECT and ARC; the weapon
window says which one is set; ARC is the default *(recommended)*. B: by itself,
direct when the way to the target is free, else the arc: no switching, but the
player does not know which shot will come. C: only the arc; closer than its
minimum range the howitzer cannot fire.

**I2. The gun's angle by the distance, for the arc** (vehicles.json, tunable).
A: `[[15, 72], [50, 56], [100, 48]]`: always over a wall next to the target,
flight 2.7 to 4.2 s *(recommended)*. B: `[[15, 72], [50, 48], [100, 24]]`: far
shots are faster and show more of the gun's angles, but far targets close behind
walls are safe. The direct shot gets a table of its own, almost flat: `[[40, 0],
[100, 8]]` replaces today's `gunAim`. With A the angles 16-40 are then rarely
seen (only when the table is changed).

**I3. The shell.** A: a new item `HE_SHELL_155MM` (index 4016) with a calibre of
its own, also for the direct shot *(recommended)*. B: the mortar shell stays.
C: the tanks' `TANK_SHELL`.

**I4. Its blast.** For comparison: mortar shell 70 damage, radius 8; tank shell
100 and 10 (the game adds 0-100% at random and lessens it with the distance).
A: **130 damage, radius 12**, stun 60 and 12, noise 100 *(recommended)*. B: 100
and 10, as the tank shell. C: 160 and 14: levels most of a building.

**I5. Range of the arc.** A: 15 to 100 tiles, practically the whole sector; closer
than 15 tiles only the direct shot *(recommended)*. B: 20 to 100. C: 15 to 60.
The blast of I4 A reaches 12 tiles, so 15 just keeps the crew's own shell away.

**I6. Accuracy.** The chance counts as the mortar's (dexterity, marksmanship,
wisdom, level, the heavy weapons skill), but the Gunner's; a miss lands somewhere
round the target. A: the miss grows with the distance, up to 8% of it, at least 2
and at most 8 tiles, values in game.json *(recommended)*. B: the mortar's 1 to 4
tiles at every distance; with a radius of 12 a miss then hardly matters.

**I7. Targets nobody sees.** The mortar may be fired at any tile. A: the howitzer
too, but with -30 to the chance when no merc of the player sees the tile
*(recommended)*: a scout is worth having. B: as the mortar, no penalty. C: only
tiles somebody sees.

**I8. Buildings.** A: the shell explodes on the first thing it hits, so on the
roof: people on the roof take the full blast, those below the game's debris
damage; the walls and the roof take damage as from the mortar *(recommended)*.
B: a delayed fuse as a second kind of shell, through the roof and exploding on
the ground floor; possible later on top of A.

**I9. AP.** A: 15 for both shots, as now, no reloading between shots
*(recommended)*. B: 20 for the arc. C: 15, and a loading time as well.

**I10. Where the shells come from.** Today nowhere: the vehicle gets its first
shells only while the testing switch `TANK_IN_A9_FOR_TESTING` is on
(`EquipPlayerTank`), and the `TANK_SHELL` is in no shop's list. A: Bobby Ray
sells the 155 mm shell, 1 500 a piece, 43 kg, from progress 70; Tony and Devin
don't *(recommended)*. B: nobody sells it for now, as the tank shell: with the
switch off the howitzer has nothing to fire. C: Bobby Ray, Tony
and Devin.

Not asked, taken over: firing only when standing (H7); no AP for elevating (H8);
turn-based and real time both; the enemy has no howitzer, so no AI; the old smoke
puffs and whistle of the mortar shell; the screen jumps to the explosion as
always; duds by the shell's condition as the mortar's.

## 4. How it will be done

1. **The mode**: a new `WM_ARC` at the end of `WeaponModes`, available only for a
   player tank whose cannon has an arc table. `GetActionModeCursor` gives
   `TRAJECTORYCURS` for it, so the landing tile and the "blocked" cross come for
   free. The mode's button needs a picture (the under-barrel launcher's for now);
   the weapon window shows DIRECT / ARC beside LIGHTS ON / OFF.
2. **The angle**: vehicles.json `"gunArc"` beside `"gunAim"` (schema, header
   comment, `VehicleModel`). `AimTankGun` reads the table of the mode and rounds
   to one of the ten firing angles.
3. **The flight**: one function gives start, angle and force for vehicle and
   target; the cursor, the "is it blocked" test and the shot all use it, so what
   is shown is what is fired. `UseGun` branches to it before the bullet; ammunition,
   AP, sound, recoil, flash and smoke stay as in E4.
4. **The shell**: `"detonatesOnImpact": true` in explosives.json for the mortar shell
   and the new one replaces the tests by item number in `Physics.cc`. The mortar
   must behave exactly as before.
5. **Accuracy**: `CalcThrownChanceToHit` takes the Gunner for a player tank;
   game.json `"howitzer_scatter"`; a miss always stays on the map.

## 5. Stages

| Stage | Contents |
|---|---|
| **E5.1** | the shell: item, calibre, blast, shop; `detonatesOnImpact`; the direct shot fires it, with the flat `gunAim` |
| **E5.2** | the arc: mode, angle table, flight from the muzzle, cursor |
| **E5.3** | accuracy: Gunner, scatter, unseen targets; mode text in the weapon window |
| **E5.4** | docs, final values after the check in the game |

E5.1 and E5.2 together are the first thing worth looking at in the game.

## 6. Tests

- For all ten angles and 15-100 tiles: the shell lands within half a tile of the
  target, and the flown angle equals the drawn one (simulated with the game's
  steps).
- The mortar's force, angle and landing tile are the same as before the change.
- The table gives a firing angle for every distance; closer than the minimum the
  arc is refused, with a message.
- Scatter: grows with the distance, within its limits, never off the map.
- In the game: a target behind a house, on a roof, under a roof, beside the map's
  edge, in water, unseen, at 15 and at 100 tiles; the direct shot; the mortar.

## 7. Risks

- **The gun waits, then the shell flies**: raising the gun by up to 72 degrees plus
  up to 4 s of flight makes a turn-based shot long. Values to tune: `gunArc`,
  the gun's speed.
- **The picture**: the shell itself is not drawn (as the mortar's), only its puffs,
  and at 50 tiles it is 20 storeys up, mostly off the screen.
- **Balance**: a whole sector in range is strong. Limits: price and weight of the
  shell, normally one shot a turn (15 AP), the penalty for unseen targets, the noise.
- **Buildings and civilians**: owners get angry about their houses, as from the
  mortar; a larger radius touches more of them.
- **Release1**: `vehicles.json`, `explosives.json` and `game.json` with new fields
  need the new `ja2.exe`; Release1's `game.json` holds the user's own values and
  only gets the new block added.
- Saved games: a new weapon mode and item, so a new game (project rule).

## 8. E5.1 done (2026-12-21)

407 unit tests pass; checked in the game by the user 2026-12-21.

- **`HE_SHELL_155MM`**, explosives.json 4016: calibre `HOWITZER_155MM` (new in
  explosive-calibres.json, weapons.json item 2210 uses it), damage 130, radius 12, stun 60
  and 12, noise 100, 43 kg, price 1 500, sold by Bobby Ray (3 in stock at most, from
  progress 70, on his page of heavy explosives), never dropped by enemies. The tank
  shell's pictures and explosion for now. The direct shot fires it and the vehicle's first
  shells (testing switch) are these, both by the calibre;
- **`"detonatesOnImpact"`**, explosives.json, optional: explodes on the first thing it hits,
  flies unseen with smoke and a whistle, may be a dud. The mortar shell and the new one
  have it; `Physics.cc` no longer asks for the item `MORTAR_SHELL`, the mortar's rules are
  the same;
- **the direct shot's gun** is almost flat: `gunAim` `[[40, 0], [100, 8]]`;
- explosives.json with the new field needs the new `ja2.exe`, and the old
  `explosive-calibres.json` does not fit the new explosives.json and weapons.json: the
  files go together.

## 9. E5.2 done (2026-12-21)

408 unit tests pass; checked in the game by the user 2026-12-21.

- **The mode** `WM_ARC`: the B key switches ARC and the direct shot; ARC is what the
  howitzer starts with and returns to when it is taken in hand again. Only for a player
  tank with `"gunArc"`, its cannon in hand; the panel's shot count shows the "+" of a
  special mode, the text DIRECT / ARC comes with E5.3;
- **`"gunArc"`** in vehicles.json: `[[15, 72], [50, 56], [100, 48]]`. Its first and last
  tiles are the arc's range: nearer or farther the cursor is the blocked one and a click
  says that the target is too close or too far (from the vehicle's middle);
- **the flight** (`Physics.cc`, `PlanTankArc`): from the drawn muzzle at the firing elevation
  (`TankGunMuzzlePlace`), with the slope `tan(angle)` and the force found by the game's own
  steps (`ForceForArc`, tested for eight elevations and four ranges, on the ground and on a
  roof: within half a tile). Over the map's edge it starts from the vehicle's middle;
- **the cursor** shows where the same arc comes down (`TankArcLanding`); it is good when
  that is the target or a tile beside it, so a target under a roof is allowed: the shell
  explodes on the roof (I8);
- **the chance** is already the Gunner's (`CalcThrownChanceToHit`), the scatter still the
  mortar's 1 to about 4 tiles. A miss near the map's edge that finds no tile now goes to
  the target, for the mortar and thrown items too;
- recoil, flash, smoke, sound, AP and the shell from the cargo are those of the direct shot.

**A difference to section 1.** The flight counts a storey (50 pixels) as one tile, the
pictures draw heights about half as tall. So on the screen the path is steeper than the
drawn gun, by about 9 degrees at 72 and 18 at 48. Drawing it exact would halve the arcs:
at 56 degrees the shell would no longer clear a wall next to the target. Kept, as the
clearance and the flight times of section 2 were decided; the shell itself is not drawn.

**Fixed after the first check in the game (2026-12-21).** The cursor was always the blocked
one with 0%: the shell flew about 17% too far. `SimulateObject()` adds its float sub-step
time up to a little less than the tick after ten steps, so it makes 11 a tick, and the
force was found for 10. `ArcRange` now counts them the same way, and the test checks it.
Checked in the game by the user: the cursor shows a chance, the shell comes down at the target.

## 10. E5.3 done (2026-12-21)

The unit tests pass; checked in the game by the user 2026-12-21.

- **game.json `"howitzer_scatter"`**: `{ "percent": 8, "min": 2, "max": 8, "unseen_penalty": 30 }`,
  the same values without the entry. Only for the arc; the mortar keeps its own 1 to about
  4 tiles, the direct shot its bullet's;
- **the scatter** (`HowitzerScatter`, Physics.cc): a miss comes down between `min` and a
  reach of `percent` of the distance, held between `min` and `max`. The reach is full for a
  miss by 30 and more, less for a narrow one, as the mortar's. So up to 2 tiles at 15-25,
  4 at 50, 8 at 100. The tile is drawn among those round the target that are on the
  visible map, so a miss never leaves it;
- **unseen targets**: 30 off the chance, last of all before the lower limit, when no able
  merc of the player sees the tile (`TileSeenByMercs`, OppList.cc: sight range with light,
  goggles and smoke, and the line of sight to a man standing there, or to who is there).
  The vehicle's own crew counts, looking from its sight point; militia doesn't. The cursor's
  chance has the penalty too, for the level the player aims at;
- **the mode** is written in the top left corner of the weapon window in the team panel:
  ARC or DIRECT. The low team panel has no such window.

## 11. E5.4 done (2026-12-21)

Checked in the game by the user, every value kept as it is; no code changed.

| Value | Where | Kept |
| --- | --- | --- |
| shell damage, radius | explosives.json 4016 `HE_SHELL_155MM` | 130, 12 tiles |
| the arc's range and steepness | vehicles.json `"gunArc"` | `[[15, 72], [50, 56], [100, 48]]`: 15 to 100 tiles, 72 to 48 degrees |
| the direct shot's gun | vehicles.json `"gunAim"` | `[[40, 0], [100, 8]]` |
| scatter of a miss | game.json `"howitzer_scatter"` | 8% of the distance, 2 to 8 tiles |
| an unseen target | game.json `"howitzer_scatter"` `unseen_penalty` | 30 off the chance |
| the mode's text | team panel weapon window | ARC / DIRECT |

The values may be tuned later in the same files (restart the game); the tests check the
shipped data, so a change there needs the tests' numbers too.
