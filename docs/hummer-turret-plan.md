# Hummer with a roof turret: layers, machine gun, Driver and Gunner

Status: plan written 2026-12-08; stages 1-4 done and game-verified, stage 5 docs done; the user's art open.
Scope chosen by the user: **A**, the full plan. Requirements from the user:
- a turret with a machine gun on the roof, turning in 32 directions;
- the tank's layer system;
- crew roles as in the tank, but only **Driver** and **Gunner**;
- the machine gun goes in the Armament box the Hummer's inventory panel already has.

Decisions: H2 replaced by the user's correction (passenger shooting already
works), H3 corrected (the Armament box is the second box), H6 = B (the
user, 2026-12-08); H1, H2, H4, H5 = A (the user, 2026-12-08). All decided.
Branch: `Additional_Animations`.

Builds on:
- [tank-hull-and-turret-layers-plan.md](tank-hull-and-turret-layers-plan.md) (layers);
- [tank-crew-roles-plan.md](tank-crew-roles-plan.md) (roles);
- [tank-machine-gun-plan.md](tank-machine-gun-plan.md) (the tank's MINIMI);
- [tank-flash-frame-durations-plan.md](tank-flash-frame-durations-plan.md);
- [tank-recoil-plan.md](tank-recoil-plan.md).

## 1. Goal

1. The Hummer (`HUMVEE`, `hummer2.sti`, 32 hull frames) carries a turret with
   a machine gun on its roof. The turret turns on its own in 32 directions,
   while the Hummer stands or drives, as the tank's turret does.
2. The Hummer fires that machine gun: single shots and the burst modes, in
   turn-based combat and in real time, with a muzzle flash over the turret.
3. Two crew roles in fixed seats: **Driver** (seat 0) and **Gunner** (seat 1).
   Moving needs an active Driver, firing an active Gunner.
4. The machine gun lies in the Hummer's **Armament** box: the second box
   from the left of `HUMMER_TACTICAL_INV_1366x768.png` /
   `HUMMER_STRATEGIC_INV_1366x768.png`, its wide field at the top. The two
   small fields below it are the fuel slots (working); the first box from
   the left, three wide fields, is for upgrades (not in this plan).

## 2. What exists (analysis 2026-12-08)

| What | Where | Today | Needed |
|---|---|---|---|
| Hull frames | `HUMVEE_BASIC` = `vehicles/hummer2.sti` | 32 directions, `ANIM_DATA_FLAG_NOFRAMES` | As is (the turret drawn over it) |
| Turret layer | `TankTurretSurface()` (`Animation_Data.cc`) | `TANKPL_READY` -> `TANKPL_TURRET` only | Any hull surface with a `<hull>_tur` file next to it |
| Who has a turret | `HasTankTurret()` (`Soldier_Control.cc`) | `ubBodyType == TANK_PLAYER` | Any vehicle whose surface has a turret |
| Turret z-strips | `GetTankTurretObject()`, `LoadTankTurretFlash()` | The structure of `TANK_PLAYER` | The structure of the vehicle's own body type |
| Turret place on the hull | `<turret>.offsets.json`, `GetTankTurretOffset()` | Tank: all `[0, 0]` | Hummer: the roof ring per hull frame (not on the point of rotation) |
| Flash, muzzle | `<turret>_mgf`, `<turret>.muzzle.json` | Tank | The same names for the Hummer's turret |
| Firing | `SelectFireAnimation()`, `TANK_SHOOT` / `TANK_BURST`, many `TANK()` checks | Tanks only | The Hummer as an armed vehicle |
| Roles | `tank-crew-roles-plan.md`: `TankRole`, `GetTankCrewMember`, `UpdateTankCrewFlags`, `pTankCrewStrings` | Tank: Commander, Driver, Gunner, Loader | Hummer: Driver, Gunner |
| Gunner | `GetTankGunner()` (`Vehicles.cc`), `ShooterFor` | Tank's seat 2 | Hummer's seat 1 |
| Seats | `vehicles.json` | Hummer 6 | **A** |
| Inventory | `UILayout.cc` (`m_invSlotPosition*Hummer`) | 16 cargo slots; 2 fuel slots (small pockets 17-18) in the Armament box under its wide field; the wide field has no slot | `HANDPOS` (the machine gun) in the wide field |
| Passenger shooting | `CanShootFromVehicle()` (`Vehicles.cc`), stages 1-5 (05e2b9743 ... 47a28c08b) | **Implemented and working**: passengers of every vehicle but the tank fire their own weapons, crouched inside (`CrouchShootingPassenger`); the driver does not (`vehicle-passenger-shooting-plan.md`) | H2: the Gunner |

## 3. Decisions (all taken 2026-12-08)

| # | Question | Options | Decision |
|---|---|---|---|
| H1 | Seats | **A** 6 as today: seat 0 Driver, seat 1 Gunner, seats 2-5 passengers without a role; **B** 2: Driver and Gunner only | **A** (the Hummer keeps carrying a squad) |
| H2 | The Gunner's own weapon (passengers already fire theirs) | **A** the Gunner fires the turret only: clicking him selects the Hummer for the turret (as the tank's Gunner, `SelectsTankAsGunner`), his own weapon is not used; passengers in seats 2-5 keep firing their own; **B** the Gunner may fire either, a choice in the panel | **A** |
| H3 | The Armament box | The machine gun in the wide field of the second box (the user, 2026-12-08); the fuel fields under it stay; the upgrades box is not touched | **decided** |
| H4 | The weapon | **A** a mounted gun item given by `EquipPlayerHummer` (a MINIMI-class gun as the tank's, ammo from the Hummer's cargo, no jams, cannot be taken out: the tank's rules); **B** any machine gun the player puts in the Armament field | **A** |
| H5 | Hummers that get it | **A** the player's Hummer only (profile `PROF_HUMMER`), others unchanged; **B** every Hummer (enemy ones too, with AI) | **A** |
| H6 | Branch | **A** a new branch; **B** on `Additional_Animations` | **B** (the user, 2026-12-08) |

## 4. Design

### 4.1 Layers for any vehicle (code)

- `TankTurretSurface(hull)` becomes data driven: a hull surface has a turret
  when `<hull file>_tur.sti` (or `.png`) exists. Its surface is created on
  first use, the way `TANKPL_TURRET` is loaded today: 32 frames, one per
  direction.
- `HasTankTurret(s)` -> `HasVehicleTurret(s)`: the vehicle's standing surface
  has a turret. The tank keeps working unchanged (its `tnk3_rot` ->
  `tnk3_tur` becomes the file rule).
- The z-strips of turret, flash and recoil frames come from the structure of
  the vehicle's own body type, not `TANK_PLAYER`'s.
- `ubTurretDirection` / `ubTurretDesiredDirection`, the turning
  (`TurnTankTurret`, 1 AP), aiming the turret (`TankTurretDirectionTo`),
  waiting for the turret before a shot (`fTurningToShoot`), the flash, the
  muzzle point and the recoil (`tank-recoil-plan.md`: none for a machine
  gun) all go through `HasVehicleTurret`.
- Files for the Hummer, in `Data/Anims/VEHICLES`:

| File | Contents |
|---|---|
| `hummer2_tur.png` (+ `.png.json`) or `.sti` | the turret with the machine gun, 32 directions, turret frame 0 = barrel up the screen, then clockwise |
| `hummer2_tur.offsets.json` | the turret's place on the roof per hull frame (32 `[x, y]`) |
| `hummer2_tur_mgf.png` / `.sti` | the machine gun's flash, 32 x N frames |
| `hummer2_tur.muzzle.json` | the muzzle per turret frame, where the bullets start |

- **Tool**: `tools/tank_placeholders` gets a mode for a small roof turret
  (a ring and a gun) and computes `offsets.json` from the hull frames (the
  roof's middle in each of the 32 frames), so the code can be tested before
  the user's art; `turret_flashes.py` makes the flash and muzzle from it.

### 4.2 The Hummer as an armed vehicle (code)

- `IsArmedVehicle(s)`: a vehicle with a turret and a gun in `HANDPOS`. The
  checks that today read `TANK()` / `IsPlayerTank()` for firing are reviewed
  one by one (list by search when implementing: `SelectFireAnimation`,
  `DetermineSoldierAnimationSurface`, `CalcChanceToHitGun`'s tank penalties,
  `DeductAmmo`, `CheckForGunJam`, pickup guards, `Rotting_Corpses.cc`, the
  burst button, ready costs, `GetActionModeCursor`, `HandleItem`). Machine gun
  rules: those of the tank's MINIMI (`tank-machine-gun-plan.md`), not the
  cannon's (no minimum range penalty, no explosion).
- Animation: `TANK_SHOOT` / `TANK_BURST` for the Hummer map to its standing
  surface (the layered tank's rule), so the hull stays and only the
  turret's flash shows; codes 412/413 do nothing for it.
- AP: the MINIMI's fixed costs (6 a shot, 10 a burst), no ready time,
  turning the turret 1 AP (as the tank).
- Sounds: the gun's own; the turret's turning sound of the tank or none
  (later: a lighter sound for the small turret).

### 4.3 Roles: Driver and Gunner

- `HummerRole { HUMMER_DRIVER, HUMMER_GUNNER }`, seats 0 and 1 of
  `pPassengers[]`; the tank's functions generalised by a role table per
  vehicle type (`TankRole` stays for the tank): `GetCrewMember(v, role)`,
  `IsRoleManned(v, role)` (the tank's R1-R3: awake, conscious, not an EPC,
  not the robot; the Gunner needs marksmanship above 0).
- `VehicleCanMove`: an active Driver. `VehicleCanFire`: an active Gunner.
  Fewer: the red X as the firing cursor, as the tank.
- Seats: the first empty role seat first (Driver, then Gunner), then the
  passenger seats (H1 A), who fire their own weapons as today; nobody changes seats (the tank's R8). The arrows of
  `team-panel-merc-order-plan.md` move a merc between the seats, so between
  roles.
- `SOLDIER_DRIVER` follows seat 0 (`UpdateTankCrewFlags` generalised).
- Panels: slot number = seat number for the Hummer's squad; the role's name
  in the first hand window of seats 0 and 1 (`pTankCrewStrings` gets
  DRIVER and GUNNER reused, no new strings); passengers as today.
- `GetTankGunner` -> `GetVehicleGunner`: the Gunner's seat; to-hit,
  experience, kills and statistics to that merc (`ShooterFor`).
- Sleep on the road: the Driver as the tank's Driver (refused while a route
  is set); the Gunner may sleep.

### 4.4 Inventory: the Armament box

- `m_invSlotPosition*Hummer[HANDPOS]`: the wide field at the top of the
  Armament box, above the fuel slots. Likely tactical `(startX + 453,
  tacHeliY + 99)` (where the tank's upper Armament slot lies; the fuel
  slots are 62 px lower, at `tacHeliY + 161`), strategic `(m_mapScreenOffsetX
  + 219, mapHeliY + 101)`: to be measured on the two PNGs at the PC.
  `SECONDHANDPOS` hidden. The fuel slots stay as they are.
- The machine gun cannot be taken out or swapped (the tank's pickup guards);
  its magazines come from the Hummer's cargo (`FindAmmoToReload`), reload by
  the usual click.
- `EquipPlayerHummer` (H4 A): creates the gun in `HANDPOS` when the Hummer is
  first created; a new game is needed (project rule, no save compatibility).

## 5. Stages

1. **Layers for any vehicle**: the file rule, `HasVehicleTurret`, z-strips by
   body type; trial Hummer turret, offsets and flash from the tool. Check:
   the tank unchanged; the Hummer shows its turret in all 32 hull directions,
   standing and driving, the turret on the roof.
2. **Turret control**: aiming turns the Hummer's turret (cursor, 1 AP), in
   turn-based and real time. Check: turret and hull independent.
3. **Roles**: Driver and Gunner seats, flags, panels, moving rule. Check:
   getting in and out in every order, the panel names, moving refused without
   a Driver, passengers in seats 2-5.
4. **Armament and firing**: `EquipPlayerHummer`, the Armament slot, the armed
   vehicle checks, `GetVehicleGunner`, ammo, flash, bullets from the muzzle.
   Check: shots and bursts, every turret direction, without a Gunner the red
   X, reload from cargo, the gun cannot be removed, the wreck.
5. **Docs and the user's art**: README of `tools/tank_placeholders`,
   `vehicles-current-implementation.md`; the user's turret, offsets and flash
   replace the trial ones.

Each stage: build + unit tests, game check by the user, then commit.

## 6. Risks

| Risk | Note |
|---|---|
| Tank checks spread over the code | Firing assumes `TANK()` in many places; review by search, unit tests for the armed vehicle, game check of the tank after each stage |
| The turret off the roof | `offsets.json` per hull frame; the trial tool measures it, the user's art may need corrections |
| Z order on the roof | The turret uses the hull's z-strips; a small turret high on a narrow vehicle may show through walls in some directions: check in stage 1 |
| Seat rules of the Hummer change | Roles only for the player's Hummer (H5); the truck, the Eldorado and the Jeep keep theirs |
| Save format | `ubTurretDirection` is already in the soldier; no save compatibility (project rule) |

## 7. Progress

### Stage 1, layers for any vehicle (2026-12-08)

- A table of hulls with a turret layer (`gTurretLayers` in
  `Animation_Data.cc`): `TANKPL_READY` -> `TANKPL_TURRET` (body `TANK_PLAYER`),
  `HUMVEE_BASIC` -> the new surface `HUMVEE_TURRET`,
  `vehicles/hummer2_tur.sti` (body `HUMVEE`). Instead of creating surfaces at
  run time (4.1) a fixed surface per vehicle; a turret file that does not
  exist (neither `.sti` nor `.png`) means no turret, without an error.
- `VehicleTurretSurface(s, hull)`: the turret only for the player's tank and
  the player's Hummer (`PROF_HUMMER`, H5); used for drawing
  (`RenderWorld.cc`) and for clicking the turret (`Soldier_Find.cc`).
- `VehicleTurretDirection(s)`: the tank's own turret direction; the Hummer's
  turret follows the hull until stage 2 (turret control).
- The z-strips of the turret, flash and recoil objects come from the
  structure of the vehicle's body type (`gTurretLayerStructure`, also used by
  `SetTankLayerZStrips()`).
- Firing, the muzzle (`Bullets.cc`), turning and the roles are still
  `HasTankTurret()` (the tank only): stages 2-4.
- Trial art: `tools/tank_placeholders/hummer_turret.py HUMMER2.STI OUT_DIR
  [--preview PNG]` draws a small ring with a shield and a machine gun (32
  frames, 64 x 64, the ring's middle on the anchor) and measures the roof's
  middle per hull frame for `hummer2_tur.offsets.json` (the middle of the
  body's highest pixels, shadow left out); `turret_flashes.py` made
  `hummer2_tur_mgf.sti` and `hummer2_tur.muzzle.json`. Installed in the game
  data: `hummer2_tur.sti`, `.offsets.json`, `_mgf.sti`, `.muzzle.json`.
  Note for stage 4: `turret_flashes.py` puts the machine gun's muzzle at the
  side of the turret (the tank's MINIMI); on the Hummer the gun is the barrel,
  so its muzzle should be the barrel's end.

### Stage 2, turret control (2026-12-08)

- `HasVehicleTurret(s)` (`Soldier_Control.cc`): the player's tank, or the
  player's Hummer when `hummer2_tur` loads. `HasTankTurret()` stays the tank
  only and keeps the firing rules (stage 4: flash, muzzle, the shot's
  animation, fire right away).
- Through `HasVehicleTurret()` now: the turret turning each frame
  (`TurnTankTurret`, the tank's turret sounds), the L key and the look
  cursor's AP (`Handle_UI.cc`, the turret's direction, the hull stays),
  the turning cost before a shot (`Points.cc`), aiming the turret when
  readying (`SoldierReadyWeapon`), waiting for the turret before a shot
  (`fTurningToShoot`) and the drawn turret direction
  (`VehicleTurretDirection`). The turret keeps its world direction while
  the hull turns or drives, as the tank's; it starts facing the hull's way
  (`ResetTankTurret` when the vehicle is added).

### Stage 3, roles (2026-12-08)

- What was already there: a newcomer takes the first empty seat and nobody
  changes seats; a car's seat 0 drives (`UpdateCarDriverFlags`,
  `CarCanMove` / `CarCanTravel`, `CancelRouteWithoutDriver`); the team
  panel's slot is the seat for every vehicle, and its arrows move a merc
  between seats. So the Driver's rules needed nothing new.
- New (`Vehicles.cc`): `HummerRole { HUMMER_DRIVER, HUMMER_GUNNER }`,
  `IsTurretHummer(v)` (the player's Hummer with its turret,
  `HasVehicleTurret`), `GetHummerGunner(v)` (seat 1, able as the tank's
  Gunner: awake, conscious, not an EPC or the robot, marksmanship above 0;
  for stage 4), `HasHummerRole(s)`.
- Team panel (`Interface_Panels.cc`): `TeamPanelRoles()` gives the role
  names per slot, the tank's four or the Hummer's two (`pTankCrewStrings`
  DRIVER and GUNNER, no new strings); the first hand's window of seats 0 and
  1 shows the role, also for an empty seat, instead of the steering wheel or
  the Gunner's weapon. Seats 2-5 stay passengers as before.
- The Gunner still fires his own weapon from his seat until stage 4 (H2 A:
  then the turret only).

### Stage 4, armament and firing (2026-12-08)

- New helpers (`Vehicles.cc`): `IsPlayerTurretHummer(s)`,
  `EquipPlayerHummer(s)` (a `MINIMI` in `HANDPOS`, undroppable; with
  `CARS_IN_A9_FOR_TESTING` magazines in `BIGPOCK8POS`), called from
  `TacticalCreateSoldier` as `EquipPlayerTank` and again on boarding
  (`AddSoldierToVehicle`: `ChangeSoldierTeam` copies the old soldier's
  inventory over the new one); `IsPlayerArmedVehicle(s)`
  (the tank or the turret Hummer), `GetVehicleGunner(s)` (the tank's Gunner
  or the Hummer's, `GetHummerGunner`), `PlayerVehicleCanFire(s)` (the tank's
  whole crew, the Hummer's Gunner), `SelectsVehicleAsGunner(s)`,
  `IsVehicleGunReload(s, ammo, slot)` (the Hummer: `HANDPOS`, the gun's
  calibre). `ShooterFor` gives the Hummer's Gunner (experience, credit).
- H2 A: the Hummer's Gunner is not a selectable passenger
  (`IsSelectablePassenger`); clicking him (panel, number keys) selects the
  Hummer, his slot is outlined with the Hummer's; his own weapon is not used.
- Firing, through `IsPlayerArmedVehicle` / `HasVehicleTurret`:
  `TANK_SHOOT` / `TANK_BURST` surfaces of `HUMVEE` (`HUMVEE_BASIC`) and the
  standing rule (`Animation_Control.cc`); `SelectFireAnimation`, firing
  after the turret turned, the fire-ready test (`Soldier_Control.cc`); no
  recoil codes 412/413, the flash at code 430, standing after a burst
  (`Soldier_Ani.cc`); bullets from the turret's muzzle point
  (`Bullets.cc`, `VehicleTurretSurface`, `VehicleTurretDirection`); no jams,
  no wear (`Weapons.cc`); the Gunner's skills aim
  (`CalcChanceToHitGun`); no raise cost, no new-target cost (`Points.cc`).
- Without a Gunner: the red X (`UI_Cursors.cc`), the click says "%s has
  nobody aboard able to aim." (`HandleUIReloading`, `HandleItem`); not
  while driving (`IsVehicleMoving`, as the tank).
- Panels: the burst and Look buttons (`Interface_Panels.cc`); the gun shown
  in the big team panel's vehicle window; the gun slot takes only a
  magazine of its calibre (`IsVehicleGunReload`), the gun cannot be picked
  up; no hand swap; in the strategic screen the gun slot is guarded the same
  way and the hand isn't drawn in the character info. The wreck keeps the
  gun (`Rotting_Corpses.cc`).
- Armament slot (`UILayout.cc`): `HANDPOS` at (453, 99) tactical and
  (219, 101) strategic in the Hummer's panels, set after the other cars
  copy the Hummer's layout (they have no gun).
- Reload: the reload cursor finds magazines in the cargo (`FindAmmoToReload`
  searches the whole inventory, as for the tank). Dropping a magazine on
  the gun slot reloads too: `CanItemFitInPosition` (`Items.cc`)
  asks `IsVehicleGunReload` (was `IsTankGunReload`, the tank only).
- Tool: `turret_flashes.py --mg-at-end` puts the machine gun's flash and
  muzzle point 2 px past the barrel's end and writes no cannon flash; the
  Hummer's `hummer2_tur_mgf.sti` and `hummer2_tur.muzzle.json` remade so.

### Stage 5, docs (2026-12-08)

- `tools/tank_placeholders/README.md`: the Hummer's tool commands with
  `--mg-at-end`, the four files the game reads (turret, offsets, flash,
  muzzle) with their formats and what happens without each, and how the
  user's own art (STI or full colour PNG) replaces them.
- `vehicles-current-implementation.md`: section 13, the Hummer as an armed
  vehicle, pointing here.
- Still open: the user's turret, offsets and flash replace the trial ones
  (no code change needed; check in the game after the swap).
