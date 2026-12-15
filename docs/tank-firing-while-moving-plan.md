# Player's tank: firing while driving in real time — plan

> Since docs/four-tanks-plan.md stage 2 (2026-12-11) game.json `tank_layers`
> is gone: each tank's vehicles.json `"tank"` block says `"graphics":
> "layers"` or `"classic"`. Below, `tank_layers` true/false means that.

Status: **plan, not implemented, all decisions taken** (written 2026-11-03 on Remote
Control, branch `Tanks`; F2-F4 and G1-G3 updated 2026-12-08 for the turret drawn as a
layer of its own, `docs/tank-hull-and-turret-layers-plan.md` T9; reviewed 2026-12-09
for the classic two-axis tank, section 8, decisions K1-K3 all A). Related:
`docs/tank-rotating-hull-plan.md` (the hull), `docs/tank-hull-and-turret-layers-plan.md`
(the turret, its direction, firing and flash), `docs/tactical-vehicle-driving-analysis.md`
(driving rules).

## 1. Goal

The player's tank fires its cannon while it keeps driving, in real time only.
Turn-based combat does not change: there a tank fires standing, by its own rules.
Enemy tanks do not change.

## 2. What exists today

Checked in the code; nothing here has been tried in the game.

### 2.1 Why a moving tank cannot fire

- **One animation state.** `EVENT_FireSoldierWeapon` (`Soldier_Control.cc`) readies
  the weapon, waits for the turn to the target (`fTurningToShoot`) and replaces the
  animation with `SelectFireAnimation()`: for a tank `TANK_SHOOT`, flagged stationary
  and ending in `ANIM_STAND`. So a shot through this path ends the drive.
- **The player's tank has no firing.** It holds no cannon (`EquipTank` in
  `Inventory_Choosing.cc` only equips generated enemies), `CanShootFromVehicle`
  excludes it, and a click with a vehicle selected only means driving.
  *Since then (2026-12):* the player's tank fires standing
  (`docs/tank-cannon-firing-plan.md`, COMPLETE), and the `TANK_PLAYER` body has a
  turret of its own: `ubTurretDirection`, turned by `TurnTankTurret()` one step per
  animation tick in `Overhead.cc` (also while the hull drives), a shot waits for the
  turret, the cannon's and machine gun's flashes are drawn over it
  (`docs/tank-hull-and-turret-layers-plan.md`, stages 1-5).
- **The attack count.** A shot raises `ubAttackBusyCount`; while it is above zero a
  vehicle takes no new drive order (`Turn_Based_Input.cc`).

### 2.2 What helps

- **The shot does not need the animation.** The animation only times the call of
  `FireWeapon()` → `UseGun()`. `Handle_Items.cc` already has a path that raises the
  attack count and calls `FireWeapon()` directly.
- **Attacks are detached from movement.** Bullets, sound (`tank_cannon.wav`), noise
  and hits all come from `UseGun()` and need no state change on the shooter.
- **The cannon exists:** `TANK_CANNON` in `weapons.json`, `TANK_SHELL` calibre.
- **Short overlays exist:** `CreateAnimationTile()` (`Tile_Animation.h`).

### 2.3 Why real time ends quickly

With `turnbased_starts_when_spotted: true` (`game.json`):

- **The attack itself starts the turns.** After an attack by our team that was
  noticed, on a target, `ReduceAttackBusyCount` (`Overhead.cc`) takes
  `ProcessImplicationsOfPCAttack()` and calls `EnterCombatMode()`. The first shot at
  an enemy therefore ends real time, unless this plan changes it (F1).
- **An enemy seeing a merc starts the turns** (`AnEnemySeesAMerc()`, `OppList.cc`).
  Its loop counts every soldier of our team in the sector, with no neutral check.
  Whether the crew and the tank (neutral since `4e15ce057`) actually get seen this
  way is not settled: to check in stage 1.
- **A merc seeing an enemy in real time stops** (`StopMercOnSpotting`, `OppList.cc`).
  What that does to a tank whose crew spots an enemy is also to check in stage 1: a
  tank that stops on every sighting would rarely fire while moving.

## 3. Dependencies

- `docs/tank-rotating-hull-plan.md`: the `TANK_PLAYER` body and the 32 hull frames.
- `docs/tank-hull-and-turret-layers-plan.md`: the turret aims on its own (F2, G1-G3),
  its flash is the shot's look (F4). Done in the code; the final art is open there.
- **Firing a tank at all:** `docs/tank-cannon-firing-plan.md`. Stages 2 and 3 of that
  plan replace stage 2 here. F6 and F7 below are shared with it.

## 4. Decisions

All decided as proposed (user, 2026-11-03). F1 may be revisited after stage 1.

| # | Question | Decision |
|---|---|---|
| F1 | Does a shot from a moving tank start the turns? | **No.** The tank's real time shot doesn't call `EnterCombatMode()` by itself; turns start the usual way, when an enemy sees a merc. Otherwise the feature is one shot long. A whole real time tank battle, as `IsRealtimeFight()` does for militia fights, would be a much larger, separate decision |
| F2 | Where can it aim? | **Where the turret can turn: all around** (changed 2026-12-08, T9 of the layers plan; was: the hull's front only, an arc of about 45 degrees, while the turret was part of the hull picture). The turret turns to the target (`TankTurretDirectionTo()`, 32 steps) while the hull keeps its course |
| F3 | During a turn? | **No limit** (changed 2026-12-08; was: not while the hull is between world directions, for an 8 direction flash): the turret has its own direction, the flash 32 |
| F4 | How does the shot look? | The turret's muzzle flash (`<turret>_fla.sti`, layers plan stage 5), no recoil; the hull keeps driving. Smoke: later, optional (section 5) |
| F5 | Rate of fire | No AP in real time, so a reload timer: a constant, first 3 seconds, tuned in the game; shown by a refusal message when clicked too early |
| F6 | Who aims? | The tank's own stats are almost all 1 or 0 (`mercs-profile-info.json`), so the chance to hit is taken from the best marksman aboard. Nobody able aboard: no shot. **Replaced by `docs/tank-crew-roles-plan.md`, stage 4: the merc in the Gunner's seat aims, and firing needs all four.** Shared with stationary firing |
| F7 | Ammunition | `TANK_SHELL` from the tank's cargo slots, as a passenger's reload takes ammunition from cargo; the cannon sits in `HANDPOS` (not a cargo slot) and can't be dropped. Today shells are not deducted for tanks by the AI's rule, so `Points.cc` must take the player's tank apart. Shared with stationary firing |
| F8 | Controls | The existing action cursor toggle, for a selected tank in real time: a left click on a target fires without touching the path; a move click stays a move click |
| F9 | Machine gun | Not in this plan |
| G1 | A click on a target while the turret faces elsewhere | **A:** the shot waits: the turret turns, the shot is fired once it faces the target; dropped when the target is gone (dead, out of sight) or turns start. (B: refused with a message, the player turns the turret first) |
| G2 | The turret's speed while driving | **A:** as standing, one step per animation tick. (B: slower on the move) |
| G3 | The reload time (F5) counts from | **A:** the shot. (B: the end of the turret's turn) |

G1-G3 decided A (user, 2026-12-08).

## 5. Art

No new art is needed: the flash is the turret's (layers plan, stage 5), 32 directions
on the turret's canvas, drawn over the turret as long as the flash lasts, so it moves
with the tank; `tools/tank_placeholders/turret_flashes.py` makes it from any turret
file. The table of 8 muzzle offsets on the hull planned here is gone (the barrel's
end is found in the turret's frames).

Optional later: smoke after the shot, an overlay that stays where the shot was
(`CreateAnimationTile()`).

(Was: an 8 direction flash at a muzzle offset of the hull, because the turret was
part of the hull picture; the independent turret, variant C, is now done.)

## 6. Stages

### Stage 1: checks, no behaviour

Answer the open points of 2.3 by reading and with debug output: does an enemy see a
tank's crew or the tank; what does `StopMercOnSpotting` do to a driving tank; and
does anything at the end of an attack reset the shooter's animation (`FreeUpAttacker`,
`ReduceAttackBusyCount`, `UnSetUIBusy`). Revisit F1 if the answers change it.

### Stage 2: the cannon aboard

`TANK_CANNON` in `HANDPOS` of the player's tank (`OBJECT_UNDROPPABLE`); shells from
cargo (F7); the gunner (F6). The chance to hit reads the attacker's stats, so
`CalcChanceToHitGun` and friends need the gunner's values for a tank. Experience
gain and kill credit go to the gunner.

### Stage 3: the shot while moving

A new function in `Vehicles.cc`, used only out of combat (`!(uiFlags & INCOMBAT)`):

1. refuse when: not the player's tank, in combat, reloading (F5), no gunner or shell
   (no arc check: F2, F3);
2. aim the turret: `ubTurretDesiredDirection = TankTurretDirectionTo(target)` and keep
   the order pending (a new soldier field, not saved: a pending shot is dropped on
   load); `TurnTankTurret()` turns it while the hull drives (G2);
3. once `ubTurretDirection == ubTurretDesiredDirection` (checked in the same tick,
   after `TurnTankTurret()`): check the target again (alive, seen, still out of combat),
   else drop the order (G1); set `sTargetGridNo`, `bTargetLevel`, `target`,
   `usAttackingWeapon`, `ubAttackingHand = HANDPOS`, no burst, no aiming,
   `bBulletsLeft = 1`; start the flash (`StartTankTurretFlash()`);
4. raise the attack count and call `FireWeapon()` directly, as `Handle_Items.cc` does;
   the reload time starts now (G3);
5. no call of `EVENT_FireSoldierWeapon`, `SoldierReadyWeapon` or any animation (they
   would stop the drive).

A new click on another target while a shot is pending replaces it.

Check the attack count: a shell in flight must not block the drive already under way,
and a move order given during the flight must not simply be lost (`Turn_Based_Input.cc`
refuses it today).

### Stage 4: the real time rule (F1)

In `ReduceAttackBusyCount`: no `EnterCombatMode()` for such a shot. The target must
still react: under fire, hostile, its noise heard. If combat starts mid-drive, the
existing driving rules take over (`docs/tactical-vehicle-driving-analysis.md`, 2a);
a shot under way must finish cleanly.

### Stage 5: controls (F8)

Action cursor for the tank, target cursor, the refusal messages. New strings in all
translations, as usual.

### Stage 6: the look

Mostly done by the turret's flash (section 5). Left: check it on the move, smoke if
wanted.

## 7. Risks

| Risk | Note |
|---|---|
| The shell hits the tank itself | It starts inside a multi-tile footprint; `LOS.cc` has tank cases, but they were written for standing enemy tanks. Test in all directions, the turret across the hull too (F2 all around), with the new footprint |
| Attack bookkeeping | The attacker's attack is usually tied to its animation; a leftover count locks the interface. The heaviest test of stage 3: shoot, drive, get interrupted, die, leave the sector |
| Shots at neutrals or friends | A shot at civilians or militia must follow the usual consequences, also with F1 |
| Too strong | A tank firing freely before turns start can kill unaware enemies from afar. `usRange` 800 and `ubDeadliness` 80 were set for the AI; F1 and F5 are the brakes (F2 no longer, all around since 2026-12-08), the turret's turning time a small one. Balance in the game |
| A pending shot | An order waiting for the turret outlives its reason: the target dies, hides, combat starts, the tank leaves the sector. G1: checked again before the shot; dropped on combat, on leaving the sector and on load |
| Little use | If 2.3 shows that enemies see the tank at once, real time lasts seconds. Stage 1 exists to find that before the work |

## 8. Review 2026-12-09: the plan today, and the classic two-axis tank

Checked against the code after `c29df08d1` / `edeb7eef1` (game.json
`tank_layers`, `docs/tank-classic-graphics-switch-plan.md`; the classic tank on two
hull axes, `docs/tank-two-axis-driving-plan.md`). Not implemented yet.

### 8.1 Still true, for both systems

- 2.1: a shot goes through `EVENT_FireSoldierWeapon` -> `SelectFireAnimation()` ->
  `TANK_SHOOT` (stationary), so it ends a drive; a vehicle takes no drive order while
  `ubAttackBusyCount > 0` (`Turn_Based_Input.cc`, returns -3).
- 2.2: `FireWeapon()` can be called without an animation, as `Handle_Items.cc` does.
- 2.3: `ReduceAttackBusyCount()` (`Overhead.cc`) still calls `EnterCombatMode()` after
  a noticed attack (F1 still needs stage 4); the open questions of stage 1 (does an
  enemy see the crew / the tank, `StopMercOnSpotting` on a driving tank, attack
  bookkeeping) are still open.
- Stage 2 is done elsewhere: `TANK_CANNON` in `HANDPOS` (`Vehicles.cc`), shells from
  cargo, the Gunner aims (`docs/tank-crew-roles-plan.md`), firing needs the crew
  (`PlayerVehicleCanFire()`).
- F1, F5, F6 (as replaced), F7, F8, F9, G1, G3 stand as decided.

### 8.2 True only for the layered tank (`tank_layers` true)

F2, F3, F4, G2 and stage 3 steps 2-3 lean on the turret layer: `TurnTankTurret()`,
`ubTurretDirection`, `StartTankTurretFlash()`, `<turret>_fla.sti`, the muzzle points
of the turret, the recoil. All of them start with `HasVehicleTurret()`, which is false
for the classic tank, so there they do nothing today:

- the classic picture's frame is `ExtOneCDirection(ubHiResDirection)`
  (`ConvertAniCodeToAniFrame()`), and while driving `ubHiResDirection` follows the
  drive (two-axis plan D5 A): the turret always looks where the tank drives;
- the classic cannon's flash exists only inside the shot files `TNK2_SHT` /
  `TANK_SHT`: whole tank pictures, 8 directions, played as the stationary
  `TANK_SHOOT` animation.

So the plan cannot be used for the classic tank as written; with the layered tank it
can, unchanged.

### 8.3 Can the classic two-axis tank fire while driving? Yes, with two additions

1. **A turret direction of its own (K1).** In `TNK2_ROT` and `TANK_ROT` the hull stays
   on its axis in all 32 frames; only the turret turns. Since the two-axis plan, the
   file is chosen by the hull's axis alone, so the frame is free to show a turret
   direction that is not the drive's. The classic tank can take the frame from
   `ubTurretDirection` and use `TurnTankTurret()` / `TankTurretDirectionTo()` like the
   layered tank: helpers split into "has its own turret direction" (both systems)
   and "has a turret layer" (layered only). Without a target the turret follows the
   drive as now (desired direction = the step's direction), so driving looks the
   same; with a target it stays on it while the hull switches axes under it.
2. **A flash on the move (K2).** The shot files can't be played while driving. The
   flash layer already drawn for the layered tank (`GetTankTurretFlash()`, drawn in
   `RenderWorld.cc` over the hull) can take its files from the hull surface instead:
   `tnk2_rot_fla.sti` and `tank_rot_fla.sti`, 32 directions each, made by
   `tools/tank_placeholders/turret_flashes.py` from the two rotation files (it finds
   the barrel's end in the frames; the hull being in the frames too is new for the
   tool, to check). The drawing code now sits inside the turret-layer branch and has
   to work without a turret object.

The rest of stage 3 (pending order, refusal rules, reload timer, direct
`FireWeapon()`), stage 4 (no combat from the shot) and stage 5 (controls) are the same
for both systems. The bullet starts at the tank's centre in the classic system (no
muzzle points), as for its standing shot today; muzzle points for the two rotation
files would be an optional extra.

### 8.4 New decisions for the classic tank (all A, user, 2026-12-09)

- **K1** turret direction:
  - A (recommended): its own direction as above (two-axis plan D5 becomes "follows
    the drive unless it has a target");
  - B: no own direction; a shot on the move only along the drive (the turret is
    drawn there), targets elsewhere refused.
- **K2** flash on the move:
  - A (recommended): 32-direction flash files made from `TNK2_ROT` / `TANK_ROT`;
  - B: 8 directions cut from `TNK2_SHT` / `TANK_SHT` (shot - rotation frame), shots
    only with the turret on one of the 8 world directions;
  - C: no flash, sound only.
- **K3** the classic standing shot:
  - A (recommended): the same as on the move (turret aims in 32 steps, flash layer,
    the tank stays as it stands), so standing and driving look alike and the turret
    never snaps to 8 directions;
  - B: keep the `TNK2_SHT` / `TANK_SHT` animation (the turret snaps to the nearest of
    8 directions for the shot).

### 8.5 Stages, if K1-K3 are A

0. (this plan's stage 1) the checks of 2.3, for both systems.
1. Classic turret direction (K1): split the helpers, frame from `ubTurretDirection`,
   the turret follows the drive without a target; game check of driving.
2. Classic flash (K2, K3): flash files, drawing without a turret layer, standing shot
   through the flash; game check of the standing shot.
3. This plan's stages 3-6 for both systems.

### 8.6 Stage 1 (K1) done in the code, waiting for the game check

- `HasOwnTurretDirection()` (`Soldier_Control.cc`): `HasVehicleTurret()` or
  `IsTwoAxisTank()`. `TurnTankTurret()` runs for both; for the classic tank it sets
  `ubTurretDesiredDirection` to `bDesiredDirection * 4`, so the turret follows what
  the tank turns to (driving, aiming) until firing on the move gives it its own aim.
- `ConvertAniCodeToAniFrame()`: the classic tank's 32-frame picture takes the frame
  from `ubTurretDirection`; the file still comes from the hull's axis.
- The classic standing shot also waits for the turret (`TurnSoldier()`); the turret
  sounds are the turret's (`TurnTankTurret()`), not the hull's turning.

### 8.7 Stage 2 (K2, K3) done in the code, waiting for the game check

- Flash files: `turret_flashes.py --hull` (`tools/tank_placeholders/README.md`) made
  `tnk2_rot_fla/_mgf.sti` and `tank_rot_fla/_mgf.sti`, 32 x 4 / 32 x 2 frames, the
  barrel's end found in all 32 frames of both files; in the game data
  `Data/Anims/VEHICLES` (not in the repository, like the turret layer's flashes).
  The cannon's flash is the classic tank's own fire (game check 2026-12-09: the
  tool's ellipse was not wanted): `--flash-from tnk2_sht.sti` / `tank_sht.sti`
  cuts it from the shot files (6 frames, 8 directions, placed at the barrel's end
  of all 32 frames), shown at the `TANK_SHOOT` tempo: `gAnimControl` 200 ms times
  game.json `game_durations_multiplier` (0.4), as `RESETTIMECOUNTER()` takes the
  animation's delay, so 80 ms a frame, 0.48 s in all; the script shows frames 1-6
  (1-based), so frame 7 of the shot file (index 6) is not taken (game check
  2026-12-09: the first version, 7 frames at 200 ms, ran too slowly).
  The classic tank's machine gun has no flash, as before (user, 2026-12-09): the
  `_mgf` files are not in the game data (moved to
  `backup_classic_mg_flash_2026-12-09`); without the file the game draws none.
  Each flash frame is cropped to its pixels: a 364 pixel wide frame (the whole
  canvas) failed the z-strips' assertion in `Structure.cc` (at most 16 strips of
  20 pixels, `VObject.h`); `LoadTankTurretFlash()` now refuses a layer with a frame
  wider than `MAX_TANK_LAYER_FRAME_WIDTH` (280) with an error in the log.
- `GetTankTurretFlash()` loads them for the classic hull surfaces (`TANKPL_READY`,
  `TANKPL_READY_NW`) when first wanted, with the hull axis' structure for the
  z-strips; `RenderWorld.cc` draws the flash (frame by `ubTurretDirection`) and the
  recoil offset (game.json `tank_recoil_*`) for the classic tank without a turret
  object.
- K3: the aiming and firing paths that were the turret layer's now ask
  `HasOwnTurretDirection()`: `SoldierReadyWeapon()` aims the turret, the shot
  waits for it (`TurnSoldier()`), the cannon's `TANK_SHOOT` uses the rotation
  picture (`DetermineSoldierAnimationSurface()`), no hull push back
  (`Soldier_Ani.cc` 412/413), the flash at 430, the L key and the turn's AP cost
  by the turret (`Handle_UI.cc`, `Points.cc`).
- K1 changed for K3: the classic turret follows each new direction the hull
  turns to (driving) and otherwise keeps its aim, so an aimed turret is not
  turned back.

### 8.8 Stages 3-4 (this plan) done in the code, waiting for the game check

For both systems (layered and classic tank), the cannon only (F9: the machine gun
keeps its stationary `TANK_BURST`, refused while driving as before).

- **Which shots.** Every cannon shot of the player's tank out of combat, driving or
  standing (`TankFiresOnTheMove()`, `Vehicles.cc`): a real time shot never stops the
  tank and never starts turns by itself, so both behave alike. In combat the shot is
  the standing one of stage 2 (`TANK_SHOOT`, AP).
- **The order** (`HandleItem()` after the ammunition check ->
  `OrderTankShotOnTheMove()`): refused while reloading (new string
  `pVehiclePassengerStrings[10]`, all translations); else pending, a new click
  replaces it (G1). Fields in `SOLDIERTYPE`, not saved (`fMoveShotPending`,
  `sMoveShotGridNo`, `bMoveShotLevel`, `bMoveShotCubeLevel`, `move_shot_target`,
  `uiMoveShotReadyTime`, `fMoveShotUnderWay`): a load starts without them.
- **Every tick** (`HandleTankShotOnTheMove()`, `Overhead.cc`, before
  `TurnTankTurret()`): dropped when combat starts, the tank left the sector, the
  crew or the shell is gone, the target soldier died or is no longer seen; a target
  soldier is followed, the turret aims from where the tank is now (G2: one step per
  tick); when it faces the target: the attack fields as `EVENT_FireSoldierWeapon()`
  sets them (one bullet, no burst, no aiming), attack count + 1, the turret's flash,
  `FireWeapon()` directly; the reload (`TANK_MOVE_SHOT_RELOAD_MS`, 3 s, F5) counts
  from the shot (G3). The classic turret no longer follows the hull's turns while a
  shot waits.
- **The drive goes on.** `Turn_Based_Input.cc` takes a drive order for the tank
  while its own shot on the move is under way (out of combat).
- **Stage 4 (F1):** `InternalReduceAttackBusyCount()` calls no `EnterCombatMode()`
  for an attack with `fMoveShotUnderWay`; `ProcessImplicationsOfPCAttack()`,
  `NoticeUnseenAttacker()` and "under fire" still run, so the target reacts.
  `EVENT_FireSoldierWeapon()` clears the flag for any attack with an animation.

To check in the game (with this plan's stage 1 questions):

- a shot while driving: the tank keeps driving, the turret turns, flash and
  shell, the turret follows the drive again after the shot (classic);
- a shot at an enemy who doesn't see the tank: no turns from the shot; an enemy
  who sees the tank: turns, then the standing rules;
- a second click within 3 s: the message; a click on another target while one
  waits: the new one;
- the shell's hits around the tank, the turret across the hull (risk 1);
- a drive order right after a shot; save and load with a pending shot.

### 8.9 Stage 5 (controls, F8) done in the code, waiting for the game check

The action cursor and its click already reach the shot on the move
(`UIHandleMercAttack()` -> `HandleItem()`); added:

- **Reloading:** while the cannon reloads after a shot on the move
  (`TankCannonReloading()`) the target cursor is the black target
  (`ACTION_TARGET_RELOADING`, `GetProperItemCursor()`); a click says so
  (`pVehiclePassengerStrings[10]`) and `HandleItem()` returns
  `ITEM_HANDLE_RELOADING`, which keeps that cursor.
- **Weapons that don't fire on the move:** an armed vehicle driving with the
  machine gun in hand, and the turret Hummer driving (`VehicleCantFireDriving()`),
  show the X (`GetActionModeCursor()` -> `INVALIDCURS` -> `FLOATING_X_UICURSOR`),
  and a click says "can't fire while driving" (`HandleUIReloading()`,
  `pVehiclePassengerStrings[4]`) instead of a shooting cursor whose click was
  refused.
- No new strings were needed.

Left as is: the Look button stays off while driving (the L key still turns the
turret); a pending shot has no mark of its own and is cancelled only by its
rules (G1) or replaced by a new click.

### 8.10 Stage 6 (the look) done in the code, waiting for the game check

- The flash on the move is the turret's (layered) or the classic tank's own fire
  (8.7); it moves with the tank.
- **Smoke:** every cannon shot of the player's tank, standing or on the move, in
  both systems (`StartTankTurretFlash()` -> `StartTankMuzzleSmoke()`,
  `Soldier_Control.cc`), leaves three puffs of the shell's smoke
  (`tilecache/msle_smk.sti`, 9 frames, translucent, about 110-200 ms a frame) at
  the barrel's end, a little apart along the barrel. They are animation tiles of
  the world, so they stay where the shot was while the tank drives on. The
  barrel's end is computed from the turret's direction: 47 world units from the
  tank's middle and 34 pixels high, fitted to the barrel's ends of all 32 frames
  of `TNK2_ROT` and `TANK_ROT` (spread about 3 units). The machine gun makes no
  smoke. The cannon shell itself still leaves no trail (`Bullets.cc`, as before).

Changed 2026-12-09 (user, after the game check): instead of the smoke at the
muzzle, the player's tank's shell leaves a smoke trail as a rocket does.
`AddMissileTrail()` (`Bullets.cc`) used to return for every tank shell; now it
draws the trail (`msle_smk`, as for `BULLET_FLAG_MISSILE`) for a shell of the
player's tank once it is `TANK_MUZZLE_REACH` (47 world units, `Animation_Data.h`)
from the tank, so it starts at the barrel's end. Enemy tanks' shells keep no
trail. `StartTankMuzzleSmoke()` is gone.

Removed 2026-12-12 (user: the rocket's smoke trail did not suit the new
tanks' look): `AddMissileTrail()` returns again for every tank shell; the
shot's smoke and dust at the muzzle come from docs/vehicle-particles-plan.md
stage 4.
