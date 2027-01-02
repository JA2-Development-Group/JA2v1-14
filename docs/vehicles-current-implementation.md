# Vehicles — current (original) implementation

Reference analysis of how vehicles work in the code on branch `Vehicles`
(state of `ja2master` d696d6a5a, 2026-10-26). Nothing here is a change; it is
the starting point for the vehicles work.

## 1. Overview

A vehicle exists in **two linked forms**:

| Form | Where | What it holds |
|---|---|---|
| `VEHICLETYPE` | `pVehicleList` (`src/game/Tactical/Vehicles.cc`) | strategic data: type, sector, movement group, strategic path, passengers, destroyed flag |
| `SOLDIERTYPE` with `SOLDIER_VEHICLE` | the normal soldier array | tactical body: position, animation, **condition = `bLife`**, **fuel = `sBreathRed`/`bBreath`**, team, AP |

Link: `SOLDIERTYPE::bVehicleID` → index in `pVehicleList`;
`GetSoldierStructureForVehicle(v)` searches the soldier array the other way.

**Exception — the helicopter (Skyrider):** it is a `VEHICLETYPE` only
(`iHelicopterVehicleId`), with **no** `SOLDIERTYPE`. Many functions check
`IsHelicopter(v)` / `InHelicopter(s)` and branch.

Passengers are ordinary mercs with `bAssignment == VEHICLE` and
`iVehicleId` = vehicle index; the first one in gets `SOLDIER_DRIVER`, the others
`SOLDIER_PASSENGER`.

## 2. Files

| File | Role |
|---|---|
| `src/game/Tactical/Vehicles.h/.cc` | core: list, add/remove, enter/exit, damage, repair, fuel init, driver rules, save/load |
| `src/game/Tactical/LoadSaveVehicleType.cc` | 128-byte save record of `VEHICLETYPE` |
| `src/externalized/VehicleModel.h/.cc` | `vehicles.json` model (sounds, profile, movement type, armour, seats) |
| `assets/externalized/vehicles.json` | the 6 vehicle types (data) |
| `src/game/Strategic/Strategic_Movement.cc` | vehicle movement groups, travel time per terrain, fuel use, out-of-gas, gas can refuel |
| `src/game/Strategic/Strategic_Pathing.cc` | vehicle path lives in `VEHICLETYPE::pMercPath` |
| `src/game/Strategic/Assignments.cc` | "Vehicle" assignment menu, repair menu (vehicles), sleep/driver rules |
| `src/game/Strategic/Map_Screen_Interface.cc` | move errors (empty / damaged / no gas), status line (condition/fuel) |
| `src/game/Strategic/MapScreen.cc` | vehicles in the team list (own rows from `FIRST_VEHICLE`) |
| `src/game/Strategic/Map_Screen_Helicopter.cc` | the helicopter: Skyrider, refuel sites, SAM danger, costs |
| `src/game/Strategic/PreBattle_Interface.cc` | battle entry: passengers leave vehicles; retreat drives away |
| `src/game/Tactical/Soldier_Create.cc` | body type → vehicle type, `AddVehicleToList` when a vehicle soldier is created |
| `src/game/Tactical/Soldier_Control.cc` | damage scaling, enter event, refuel event, AP, stance/turning rules |
| `src/game/Tactical/Turn_Based_Input.cc`, `Handle_UI.cc`, `UI_Cursors.cc` | click on vehicle → walk up and enter; cursors; "vehicle can't move" |
| `src/game/Tactical/Interface_Panels.cc`, `Interface.cc`, `Interface_Utils.cc` | team panel (exit button in hand slots), vehicle portrait, popup with Drive button |
| `src/game/Tactical/Weapons.cc`, `LOS.cc`, `OppList.cc` | armour vs bullets, hit location, sight |
| `src/game/Tactical/Squads.cc` | vehicle as a squad member, squad rules |

## 3. Data model

### 3.1 Vehicle types (`Vehicles.h`)

```
ELDORADO_CAR = 0, HUMMER, ICE_CREAM_TRUCK, JEEP_CAR, TANK_CAR, HELICOPTER
```

(Since then: `CHOPPER_CAR` 6 and the tanks `TANK2_CAR` 7, `TANK3_CAR` 8,
`TANK4_CAR` 9, see section 14.)

The order is hard-coded: `vehicles.json` must have at least these 6 entries in
this order (`VehicleModel::validateData`); HELICOPTER must be index 5.

### 3.2 `vehicles.json` fields → `VehicleModel`

| Field | Use |
|---|---|
| `enterSound` | played on enter/exit (`AddSoldierToVehicle`, `ExitVehicle`) |
| `moveSound` | looped while moving in tactical (`HandleVehicleMovementSound`) |
| `profile` | profile of the vehicle (must be type `VEHICLE` or `NOT_USED`); used for name/face, `OKUseVehicle` |
| `movementType` | `FOOT`/`CAR`/`TRUCK`/`TRACKED`/`AIR` → `GROUP::ubTransportationMask` |
| `armourType` | armour item used as the vehicle's protection against bullets |
| `seats` | max passengers, ≤ `MAX_PASSENGERS_IN_VEHICLE` (84) |

Current data: all 5 ground vehicles are `CAR` with 6 seats; Hummer and Tank use
`SPECTRA_VEST` armour, the others `KEVLAR_VEST`; Jeep and Tank point to the
placeholder profile `NPC164`. Only Hummer, Ice cream truck and Helicopter are
used in the vanilla campaign.

Vehicle profiles (`mercs-profile-info.json`, type `VEHICLE`): 160
`PROF_HUMMER`, 161 `PROF_ELDERODO`, 162 `PROF_ICECREAM`, 163 `PROF_HELICOPTER`.

### 3.3 `VEHICLETYPE`

```
PathSt*   pMercPath        // strategic path (vehicle owns the group's path)
UINT8     ubMovementGroup  // strategic movement group
UINT8     ubVehicleType    // index into vehicles.json
SGPSector sSector
BOOLEAN   fBetweenSectors
INT16     sGridNo          // tactical position (set at creation)
SOLDIERTYPE* pPassengers[84]
BOOLEAN   fDestroyed
UINT32    uiMovementSoundID
BOOLEAN   fValid           // slot in use
```

Limits: `MAX_VEHICLES` 27 (pre-created movement groups; section 22),
`MAX_PASSENGERS_IN_VEHICLE` 84 (section 23).

### 3.4 Vehicle stats stored in `SOLDIERTYPE`

| Meaning | Field | Notes |
|---|---|---|
| condition | `bLife` / `bLifeMax` | < `OKLIFE` → can't travel; 0 → destroyed |
| fuel | `sBreathRed` 0..10000, `bBreath` 0..100 | 10000 = full tank |
| kind | `ubWhatKindOfMercAmI = MERC_TYPE__VEHICLE`, flag `SOLDIER_VEHICLE` | |
| body | `ubBodyType` HUMVEE, ELDORADO, ICECREAMTRUCK, JEEP, TANK_NW, TANK_NE | |

## 4. Lifecycle

### 4.1 Creation

- **New game:** `InitVehicles()` creates 27 (`MAX_VEHICLES`) persistent vehicle movement groups
  (`gubVehicleMovementGroups`), all with `ubTransportationMask = CAR`.
- **Ground vehicles come from maps:** a vehicle is placed in a sector map as a
  soldier with a vehicle body type (civilian team). When that soldier is created
  (`Soldier_Create.cc`), the body type picks the vehicle type,
  `AddVehicleToList()` gets a slot (reusing the slot's pre-made group and setting
  its transport mask from `movementType`), and `SetVehicleValuesIntoSoldierType()`
  sets name, profile, full fuel and `MERC_TYPE__VEHICLE`. Hummer, Eldorado and
  Ice cream truck are created `bNeutral`.
- **Helicopter:** `SetUpHelicopterForPlayer()` → `AddVehicleToList(..., HELICOPTER)`
  when Skyrider is set up.
- **Debug:** a cheat key in `Turn_Based_Input.cc` turns the selected soldier into
  a tank body with a MINIMI, registered as a HUMMER vehicle.

### 4.2 Ownership / permission to use

`OKUseVehicle(profile)`:

- Hummer → fact `FACT_OK_USE_HUMMER` (set by NPC action
  `NPC_ACTION_TIMER_FOR_VEHICLE`, scheduled for the next day from NPC dialogue);
- Ice cream truck → `FACT_OK_USE_ICECREAM` (set by NPC scripts; Hamous and the
  truck move together between sectors until the player has the truck or Hamous);
- Helicopter → `CanHelicopterFly()`;
- everything else → allowed.

The vehicle soldier stays on the civilian team until the first merc gets in:
`AddSoldierToVehicle` then calls `ChangeSoldierTeam(vs, OUR_TEAM)`. From then on
it occupies a **player team slot** (`PlayerTeamFull` counts vehicles;
`NumberOfMercsOnPlayerTeam` does not).

### 4.3 Entering

Paths into a vehicle, all ending in `PutSoldierInVehicle` → `AddSoldierToVehicle`:

- **Map screen:** Assignment → Vehicle → pick a vehicle (`DisplayVehicleMenu`).
  Only in map mode, vehicle in the same sector and not between sectors, usable
  (`OKUseVehicle`), no battle in the loaded sector, merc not EPC-restricted /
  mechanical (`CanCharacterVehicle`). Full vehicles are shaded.
- **Tactical:** clicking a vehicle (`CheckForAndHandleHandleVehicleInteractiveClick`)
  walks the merc next to it (pending action `MERC_ENTER_VEHICLE`), then
  `EVENT_SoldierEnterVehicle`. Only `OK_ENTERABLE_VEHICLE` = not a tank and
  condition ≥ `OKLIFE`; costs the walking AP only.
  With several mercs selected all of them go (section 26).

What `AddSoldierToVehicle` does:

1. (not helicopter) switch the vehicle to the player team; if the vehicle was
   empty, put the vehicle soldier into its own new squad
   (`AddCharacterToUniqueSquad`) and into the vehicle movement group;
2. put the merc in the first free seat; take him out of any other vehicle,
   squad or group;
3. assignment → `VEHICLE`, `iVehicleId` set, merc added to the vehicle group;
4. first passenger → `SOLDIER_DRIVER`, others → `SOLDIER_PASSENGER`;
5. merc removed from the map grid and moved onto the vehicle's position; enter
   sound; in tactical the vehicle's squad becomes current.

So the **vehicle is a squad member** and its passengers belong to that squad
indirectly (`IsSoldierInThisVehicleSquad`). A squad that contains a vehicle
accepts only drivers/passengers/the vehicle itself (`Squads.cc`).

### 4.4 Exiting

- **Tactical:** clicking the second hand slot of a passenger in the team panel
  (`TMClickSecondHandInvCallbackPrimary` → `ExitVehicle`). The merc is placed on
  a free tile near the vehicle (sweet-spot search radius 5, then 20), put in a
  new unique squad and selected.
- **Elsewhere:** `TakeSoldierOutOfVehicle` → `RemoveSoldierFromVehicle` (no
  tactical placement). Used when assigning to a squad, other assignments,
  contract end, capture, etc.
- When the **last** passenger leaves a ground vehicle: its path is cancelled; if
  it was between sectors it is **teleported to the nearer of the two sectors**
  (`TeleportVehicleToItsClosestSector`); it is removed from its squad, put back
  into its vehicle group and its assignment is cleared.
- Leaving the helicopter marks the sector as visited and sets insertion data
  (Drassen airport uses a fixed gridno).

## 5. Strategic movement (map screen)

- The vehicle and passengers form **one movement group** (`fVehicle = TRUE`); the
  path belongs to the vehicle (`MoveCharactersPathToVehicle`,
  `SetUpMvtGroupForVehicle`).
- **Can it move?** (`CanCharacterMoveInStrategic`):
  - empty → `ME_VEHICLE_EMPTY` (needs a driver),
  - condition < `OKLIFE` → `ME_VEHICLE_DAMAGED`,
  - fuel 0 → `ME_VEHICLE_NO_GAS`,
  - plus all normal checks (combat, enemies in sector, robot without its
    controller in the vehicle, EPC without a non-EPC in the vehicle, too tired…).
- **Who drives?** `SoldierMustDriveVehicle`: when the vehicle is travelling and
  exactly one passenger can drive (not the helicopter, not mechanical, not EPC,
  life ≥ `OKLIFE`, breath max above minimum), that merc can't sleep. With several
  possible drivers, nobody is forced.
- **Travel time** (`GetSectorMvtTimeForGroup`, minutes per sector):

  | Mask | Base | Allowed terrain (speed %) |
  |---|---|---|
  | FOOT | 89 | road 100, plains 85, sparse 70, dense 60, sand 50, hills 50, swamp 35, water/rivers 25 |
  | **CAR** | **30** | **road only** |
  | TRUCK | 32 | road 100, plains 75, sparse 60, hills 50 |
  | TRACKED | 46 | road/plains 100, sand 70, sparse 60, hills 60, rivers 20, water 10 |
  | AIR | 10 | everywhere, same time (also over towns) |

  Town sectors: 5 minutes for everything except AIR. A group uses the slowest of
  its masks. All current ground vehicles are `CAR` → roads only.
- **Fuel use:** on arrival in each sector (not the helicopter)
  `fuel -= traverse_time × 6` (`SpendVehicleFuel`). Example: a road sector (30
  min) costs 180 of 10000 → about 55 road sectors per full tank. At 0 the
  "out of gas" message is shown and the path is cleared.
- **No travel experience** is given to mercs riding in a vehicle (only walking
  gives it).
- On arrival the vehicle soldier and the passengers get the sector, insertion
  direction and code; if the sector is loaded they are put into tactical.

## 6. Fuel

- Full tank = `sBreathRed` 10000 (`bBreath` 100). Shown on the map screen as
  "fuel X/100".
- **Gas can (`GAS_CAN`) in tactical:** merc with a gas can in hand, cursor
  `REFUELCURS` over the vehicle, cost = crouch AP + `AP_REFUEL_VEHICLE` (10),
  animation `REFUEL_VEHICLE`, then `AddFuelToVehicle`: each status point of the
  can = 50 fuel (a 100 % can = half a tank); the can loses status, an empty can
  is deleted.
- **NPC refuel:** `NPC_ACTION_FILL_UP_CAR` fills the Hummer (or the ice cream
  truck if the Hummer is full / missing) to 100 %.
- Saves older than version 74 get full fuel on load (`AddVehicleFuelToSave`).

## 7. Condition, damage and repair

- **Damage** (`SoldierTakeDamage` for a vehicle soldier):
  - gunfire damage ÷ 3, explosion damage above 50 × 2 (tanks: unchanged);
  - hand-to-hand and gas do nothing;
  - armour: bullets are reduced by the armour item from `armourType`
    (`Weapons.cc`, `GetVehicleArmour`);
  - `VehicleTakeDamage` → `HandleCriticalHitForVehicleInLocation`: life drops, the
    damage number is shown; life < `OKLIFE` is set to 0.
- **Destroyed** (life 0): `fDestroyed`, a `GREAT_BIG_EXPLOSION` at the vehicle,
  death handling (`VEHICLE_DIE` animation, single-direction vehicle corpse) and
  **every passenger is killed** (`KillAllInVehicle`, 100 damage each).
- **Battle sounds of a vehicle** (e.g. "OK" on a command) are spoken by a random
  passenger (`PickRandomPassengerFromVehicle`); passengers take no damage from
  hits on the vehicle until it is destroyed.
- **Repair:** assignment Repair → vehicle (map screen) or toolkit click on the
  vehicle in tactical (sets the same assignment). Each 10 repair points
  (`VEHICLE_REPAIR_POINTS_DIVISOR`) restore 1 condition point. Allowed when the
  vehicle is not destroyed, damaged, accessible to the merc. The helicopter can't
  be damaged or repaired this way.

## 8. Tactical behaviour

- **Vehicles cannot be driven in tactical.** Moving a selected vehicle gives the
  message `VEHICLE_CANT_MOVE_IN_TACTICAL` (`HandleMoveModeInteractiveClick`).
  There is leftover driving support (Drive button text, vehicle move cursors,
  continuous turning in `PathAI.cc`, 32-direction turning, movement sound), but
  the entry point is blocked.
- Vehicle soldiers: only stance "stand", no turning by command, no attack
  (popup action button is "N/A — until we get mounted weapons"), no sight for
  player vehicles (`OppList.cc`), +35 AP and a 50 AP cap (`AP_VEHICLE_MAXIMUM`),
  no breath regeneration, no lights for passengers.
- Passengers are hidden from the map grid and follow the vehicle's position
  (`UpdateAllVehiclePassengersGridNo`). In the team panel their hand slots show
  vehicle icons (`inventor.sti`): the second one is the **exit** button; a
  driver's AP shown is the vehicle's AP.
- The vehicle's portrait is drawn from `giCarPortraits[type]`.
- AI ignores empty vehicles; enemies can shoot vehicles; enemy vehicles (jeep,
  tank) exist only as body types (editor / debug), not in the campaign.

## 9. Battles

- **Entering a battle sector:** the pre-battle interface takes everyone out of
  the vehicles (`PutNonSquadMercsInBattleSectorOnSquads(TRUE)`); each vehicle's
  passengers go to one new empty squad (needed because simultaneous groups may
  arrive from different edges). The vehicle itself does not take part
  (`PlayerMercInvolvedInThisCombat` excludes `SOLDIER_VEHICLE`); in tactical
  placement vehicles are skipped.
- **Retreat:** passengers stay inside and the vehicle drives back
  (`RetreatAllInvolvedPlayerGroups`, `fExitVehicles = FALSE`); empty vehicle
  groups don't retreat.
- **Auto-resolve:** vehicles are not combatants.
- **Capture:** a vehicle soldier is never captured; captured mercs are taken out
  of their vehicle first.
- Enemy forces ignore vehicle groups when counting player groups in a sector.

## 10. Map screen UI

- Team list: vehicles have their own rows starting at `FIRST_VEHICLE`
  (= `PLAYER_TEAM_SIZE`), at most 10.
- Status line for a vehicle: condition X/Y, fuel X/Y.
- Assignment menu: "Vehicle" line (shaded if not possible) → popup with the
  accessible vehicles; Repair menu lists vehicles in the sector (shaded if not
  repairable).
- Moving vehicles are listed in the "moving" box with `*name*` when moving.

## 11. Save / load

- `pVehicleList`: count (UINT8) + per slot `fValid`, then a 128-byte record
  (`LoadSaveVehicleType.cc`: path pointer placeholder, group, type, sector,
  between-sectors flag, gridno, 10 passenger **profile IDs**, destroyed, sound
  id, valid) + the strategic path.
- `gubVehicleMovementGroups` (10 × INT8).
- Vehicle condition/fuel are saved with the vehicle's `SOLDIERTYPE`.
- On load, a passenger whose assignment is not `VEHICLE` is repaired or dropped
  (workaround for issue 1885).

## 12. Hard-coded points to keep in mind for changes

1. Vehicle type enum order and `HELICOPTER == 5` (`vehicles.json` order).
2. Body type → vehicle type mapping only in `Soldier_Create.cc`.
3. Vehicle profiles 160–163 and `OKUseVehicle` facts per profile.
4. Fuel and condition live in the breath/life fields of `SOLDIERTYPE`; any new
   "breath"/"life" logic must skip vehicles (many places already check
   `SOLDIER_VEHICLE`).
5. All ground vehicles are `CAR` → road-only travel; `TRUCK`/`TRACKED` exist but
   are unused.
6. `MAX_VEHICLES` 27 (pre-made groups, team list rows; section 22) and
   `MAX_PASSENGERS_IN_VEHICLE` 84 (struct array, save record; section 23).
7. Vehicles take player team slots (`PLAYER_TEAM_SIZE`).
8. Tactical driving is blocked at one place (`HandleMoveModeInteractiveClick`);
   the old driving code behind it is untested.
9. The helicopter has no `SOLDIERTYPE`; every generic vehicle function needs its
   `IsHelicopter` branch.

## 13. Later changes: the Hummer with a roof turret

The sections above describe the original code. Since 2026-12-08 the player's
Hummer (profile `PROF_HUMMER`) is an armed vehicle like the player's tank
(docs/hummer-turret-plan.md, stages 1-4):

- **Turret layer:** a roof turret (`hummer2_tur.sti`, surface
  `HUMVEE_TURRET`) is drawn over the hull in 32 directions, at the roof's
  place per hull frame (`hummer2_tur.offsets.json`), with the hull's
  z-strips. The table `gTurretLayers` (`Animation_Data.cc`) names hull,
  turret and body type; `VehicleTurretSurface`, `HasVehicleTurret`. Without
  the turret file the Hummer stays the original unarmed car.
- **Turret control:** the turret turns on its own towards the target
  (1 AP), with the L key and the look cursor, as the tank's; the hull keeps
  its direction.
- **Roles:** seat 0 is the Driver, seat 1 the Gunner (`HummerRole`,
  `GetHummerGunner`); the team panel shows the role names. Seats 2-5 are
  passengers who fire their own weapons as before. The Gunner fires the
  turret only: clicking him selects the Hummer.
- **Weapon:** a `MINIMI` in `HANDPOS` (`EquipPlayerHummer`, at creation and
  on boarding), shown in the Armament box, undroppable, reloaded from the
  cargo with the reload cursor or by dropping a magazine on it; no jams, no
  wear; the wreck keeps it.
- **Firing:** `TANK_SHOOT` / `TANK_BURST` on the Hummer's standing surface,
  the flash `hummer2_tur_mgf.sti`, bullets from `hummer2_tur.muzzle.json`;
  the Gunner's marksmanship aims and he gets the experience. Without a
  Gunner the red X and a message; no firing while driving.
- Common checks: `IsPlayerArmedVehicle`, `GetVehicleGunner`,
  `PlayerVehicleCanFire` (`Vehicles.cc`) cover the tank and the Hummer.

## 14. Later changes: four player's tanks

Since 2026-12-11 the player has four tanks, each a vehicle of its own
(docs/four-tanks-plan.md, stages 1-4):

| Tank | Vehicle type | Profile | Body | Look (vehicles.json) |
|---|---|---|---|---|
| 1 | `TANK_CAR` (4) | 232 `PROF_TANK` "T-55" | `TANK_PLAYER` | layers: tnk3_rot / tnk3_tur / TNK3_ROT.JSD |
| 2 | `TANK2_CAR` (7) | 234 `PROF_TANK2` "Tank" | `TANK_PLAYER2` | classic (TANK_NE / TANK_NW pictures, two-axis driving) |
| 3 | `TANK3_CAR` (8) | 235 `PROF_TANK3` "M1A2 Abrams" | `TANK_PLAYER3` | layers: tnk4_* / TNK4_ROT.JSD, the M1A2's own art (docs/m1a2-abrams-pipeline-plan.md) |
| 4 | `TANK4_CAR` (9) | 236 `PROF_TANK4` "Tank 4" | `TANK_PLAYER4` | layers: tnk5_* / TNK5_ROT.JSD (copies of the T-55 for now) |

- **Why a type per tank:** a vehicle type has exactly one profile (its
  identity: sector, permission, inventory), so two tanks of one type would
  share it.
- **vehicles.json:** `"kind": "tank"` gives a vehicle the tank's rules (crew
  of 4 with roles, Armament box, cannon; `VehicleModel::isTank`,
  `IsTankVehicleType`, `IsTankVehicle`, `IsTankSoldier`). Its `"tank"` block
  names its body and look: `"graphics": "layers"` with `hull`, `turret`,
  `structure`, or `"classic"`; an optional `brightness` { day, night }
  (default game.json `tank_brightness`). game.json `tank_layers` is gone.
- **Bodies:** `IsPlayerTankBody` (TANK_PLAYER .. TANK_PLAYER4); each body
  has its own surfaces (`gPlayerTankSurfaces`: ready, shoot, die, turret and
  the classic east-west ones), turret layer row and footprint.
  `Soldier_Create` finds a player's tank's vehicle type by its body
  (`PlayerTankVehicleType`); enemy tanks (TANK_NE / TANK_NW) stay as they
  were.
- **Names:** `VehicleLongName` / `VehicleShortName` / `VehicleSoldierName`
  replace `pVehicleStrings` / `pShortVehicleStrings` / `zVehicleName[type]`:
  a tank, and any vehicle past the 6 translated names, is named by its
  profile. The tank panel shows its profile's nickname as the model and is
  rebuilt for the tank shown.
- **Who speaks** (2026-12-29): in a tank or a howitzer its Commander, in
  every other vehicle its Driver or Pilot (`VehicleSpeaker()`), no longer a
  random passenger: when a route on the map or an order in tactical is
  confirmed, on arrival in a sector, on meeting enemies there and as
  reinforcements. On foot, or when he can't speak, still anybody; Skyrider
  speaks himself.
- **Testing:** `TANK_IN_A9_FOR_TESTING` puts all four tanks in A9 (TEMP,
  off before a merge).
- **Shadow** (2026-12-12, docs/vehicle-code-shadow-plan.md): a layered
  tank's shadow is drawn by the game from `<hull>_shd` and `<turret>_shd`
  next to its pictures (`GetVehicleShadowMask`, `RenderVehicleShadow`),
  game.json `vehicle_code_shadow`; the T-55 and the M1A2 (tank 3) have
  them; tank 4 will be a T-90 (art not ready yet), its shadows made with
  its art; the classic tank keeps its painted shadow.
- **Adding a tank:** a profile (`mercs-profile-info.json`, names), a body
  appended (enums.cc, enums.lua, body schema, walk speed, AP table, surface
  indices and corpse, switch cases, editor), its surfaces appended with a
  `gPlayerTankSurfaces` and `gTurretLayers` row, a vehicle type appended
  with its vehicles.json entry. A new game is needed (no save
  compatibility).

## 15. Later changes: the M1025 beside the classic Hummer

Since 2026-12-14 the Hummer from the 3D model is a vehicle of its own,
the M1025 (docs/m1025-separate-vehicle-plan.md, stages M-1 to M-3):

- **Two Hummers:** the classic one (profile 160 `PROF_HUMMER`, body
  `HUMVEE`, type `HUMMER`, `hummer2.sti` with its 2D roof turret
  `hummer2_tur.*`, footprint `HMMV.JSD`, wreck `hm_wrek`) and the M1025
  (profile 237 `PROF_M1025`, body `M1025`, type `M1025_CAR`, surfaces
  `M1025_BASIC` / `M1025_TURRET` / `M1025_DIE` from `m1025*` pictures,
  footprint `M1025.JSD`, wreck corpse `M1025_DEAD` in 8 directions).
- **Common rules:** `IsHummerBody` (`HUMVEE` or `M1025`) and
  `IsHummerVehicleType` (`HUMMER` or `M1025_CAR`) give both the turret,
  the Driver/Gunner roles, tactical driving and the Hummer panels. The
  classic turret still follows game.json `hummer_turret`; the M1025's is
  there whenever its turret pictures load.
- **Look:** brightness, the map-light rule and the wreck's shade by
  `IsModelVehicle` (`IsModelHummer`, then `IsModelCar` until the M923A2), as the 3D tanks'.
- **Effects:** both by vehicles.json "effects"; the classic Hummer's
  points sit on its 2D pictures through `pictureShift` (screen pixels the
  picture's ground middle lies off the vehicle's place).
- **Quests:** `FACT_VEHICLE_PRESENT` and `NPC_ACTION_FILL_UP_CAR` count the
  M1025 too.
- **The second 3D car** (2026-12-23, docs/tigr-m-pipeline-plan.md): the AMN 233114 Tigr-M, body
  `TIGR_M`, profile 240 (`PROF_TIGR`), type `TIGR_CAR`, `tigr*` pictures, footprint `TIGR.JSD`, wreck
  `TIGR_DEAD` / `TIGR_DIE` (`tigr_wreck`, 8 directions), by the M1025's rules. `IsModelCarBody` / `IsModelCarType` name the two; `IsHummerBody` and
  `IsHummerVehicleType` hold for both and the classic Hummer. vehicles.json `"hull"` and `"turret"`
  choose the pictures of either.
- **The truck** (2026-12-23, docs/m923a2-pipeline-plan.md): the M923A2, body `M923A2`, profile 241 (`PROF_M923`), type
  `M923_CAR`, `m923*` pictures, footprint `M923.JSD` (9 x 3). A 3D model without a turret (`IsTurretlessHull`:
  only the hull's own layers) and without the Hummers' roles: `IsModelVehicleBody` / `IsModelVehicleType` hold for it and the
  two 3D cars, `IsModelCarBody` and `IsHummerBody` do not. Twenty seats, the Hummer's panel and cargo slots.
  The front wheels steer (`"steer"`, `m923_str`); its wreck is `M923_DEAD` / `M923_DIE` (`m923_wreck`, 8 directions).
- **The second truck** (2026-12-24, docs/ural-4320-pipeline-plan.md): the Ural-4320, body `URAL4320`, profile 242
  (`PROF_URAL`), type `URAL_CAR`, `ural*` pictures, footprint `URAL.JSD` (9 x 3), 30 seats, no steering wheels. Code
  common to both trucks asks `IsModelTruckBody` / `IsModelTruckType`. Its wreck is `URAL_DEAD` /
  `URAL_DIE` (`ural_wreck`, 8 directions).
- **The helicopter** (2026-12-25): section 24.

## 16. Later changes: the tanks' sight

Since 2026-12-14 (docs/tank-sight-plan.md) a player tank sees and is seen
on equal terms with a man:

- **Being seen:** the original rule "a tank is seen 5 tiles further and
  from at least 26 tiles, in any light" (`DistanceVisible`, `OppList.cc`)
  stays only for the enemy tanks (`TANK_NE`/`TANK_NW`). For a player tank
  game.json `tank_sight` { `seen_bonus`, `seen_min` } counts, set to 0/0.
  The target is still only the tank's middle tile at a man's head height,
  with no tree cover; its footprint is transparent for sight.
- **Where the crew looks from:** vehicles.json "effects" `sightPoint`
  [forward, right, up] metres: distances and the line of sight start at
  the tile under it, the eyes `up` metres high (1 m = 100 height units,
  0.3-2.4), by `CrewSightPoint` / `SightGridNo` (`Vehicle_Particles.cc`)
  in `ManLooksForMan`, `HearNoise`, `CalculateSoldierZPos` (LOS_POS) and
  every soldier LOS test in `LOS.cc`. Without it: the middle tile, crouched.
- **Which way:** `CrewLookDirection` by the tank role: Commander all
  around with full range, Gunner and Loader the turret's direction,
  Driver the hull's. `UpdateCrewLookDirections` (every update, `Overhead.cc`)
  makes the crew look again when one of these changes among the 8.
- **At night:** vehicles.json `nightSight` tiles for the Commander and the
  Gunner (`CrewNightSight`), the better of it and their own goggles:
  T-55 3, M1A2 and T-90 8, the classic tank none. A 3D helicopter's Pilot
  and Gunner both have it (the Apache 8).
- **Unchanged:** the engine's noise (25 a step) and other vehicles' crews.

## 17. Later changes: the vehicles' action points

Since 2026-12-14 (docs/vehicle-driver-ap-plan.md), with game.json `vehicle_ap_from_driver`
true, a player's vehicle that drives in tactical (`IsDrivingVehicleBody`: both Hummers, the
ice cream truck, the Eldorado, the jeep, the chopper, the four tanks) has no AP of its own in
turn-based combat:

- **Driving: the driver's AP.** `VehicleDriver` (the tank's Driver role, else the first seat).
  `SyncVehicleAPFromDriver` sets the vehicle's AP to its able driver's (0 without one: none,
  below OKLIFE, asleep, collapsed) at the turn start (`CalcNewActionPoints`, whichever of
  the two is refreshed last), on every change of seats (`UpdateTankCrewFlags`,
  `UpdateCarDriverFlags`) and on getting out. `DeductPoints` on the vehicle gives the driver
  the same AP. So AP spent before getting in are missing in the vehicle, the driver keeps
  only what is left after getting out, a new driver brings his own pool, and the driver's
  agility, wounds, breath and weight decide how far the vehicle drives (1 AP a road tile,
  2 off road, unchanged).
- **Firing: the Gunner's AP.** `VehicleAttackAPScope` (`Points.cc`) makes `EnoughPoints` and
  `DeductPoints` use the vehicle's Gunner (`GetVehicleGunner`: the tank's Gunner, the turret
  Hummer's) in `UseGun` (shots, bursts, shots on the move), in the gun branch of `HandleItem`
  and in the turret turn (L key); in the target (action) mode the checks of the selected
  vehicle are the Gunner's too. Without an able Gunner the vehicle's own pool pays.
- **The Driver role** shows on the first seat of every vehicle in the team panel
  (`TeamPanelRoles`), as the tanks' and the turret Hummer's roles.
- The helicopter and the enemy's tanks keep their own AP. `false`: the old fixed 25 AP a turn.

## 18. Later changes: the tank crew's experience and the Commander's leadership

Since 2026-12-15 (docs/vehicle-crew-experience-plan.md, docs/tank-commander-leadership-plan.md):

- **The crew share the kills.** game.json `vehicle_crew_experience` `{ "kill_share": 50,
  "role_stats": true }`. The vehicle's Gunner gets the shooter's experience as before (10 x
  the victim's level for a kill, 5 x for an assist); `CreditVehicleCrew` (`Vehicles.cc`, from
  `HandleNPCTeamMemberDeath`, `Overhead.cc`) gives each other crew member its own pool,
  `kill_share` % of it: on a tank every passenger but the Gunner, on the turret Hummer its
  Driver (`VehicleDriver`). `kill_share` 0 = only the Gunner, as before.
- **Role stats** (`role_stats` true, on kills only): the tank's Commander gets 2 x the
  victim's level chances of Leadership, the Loader of Strength.
- **The Commander's leadership.** game.json `tank_commander_leadership`, tiers by the able
  Commander's bare Leadership stat (`bLeadership`; not asleep, collapsed or below OKLIFE):
  26+ / 51+ / 76+ give sight +1 / +2 / +3 tiles to the Commander (`DistanceVisible`,
  `OppList.cc`), +1 / +2 / +3 AP to the Driver at the turn start (`CalcNewActionPoints`,
  never above 25, with `vehicle_ap_from_driver`) and +3 / +6 / +10 % hit chance to the
  Gunner's shots (`CalcChanceToHitGun`, `Weapons.cc`); `TankCommanderLeadership`
  (`Vehicles.cc`). Player's tanks only.
- **The cannon as a heavy weapon.** The Gunner aims the tank's cannon by the heavy weapons
  formula, (dexterity + marksmanship + wisdom + 10 x level) / 4 plus the Heavy Weapons trait's
  bonus; the vehicle's shots take the target's sight range from the Gunner.

## 19. Later changes: the flash and move speed per vehicle

Since 2026-12-15 (docs/vehicle-flash-and-move-speed-plan.md), two optional vehicles.json
fields, 0.1-10, default 1, bigger = faster, read at the game's start (nothing saved):

- **`flashSpeed`** (the four tanks): the clock of a cannon shot's picture
  (`TankTurretFlashTime`, `TankRecoilOffset` in `Soldier_Control.cc`) times it, so the
  flash frames, the gun's recoil frames and the recoil push play together faster or
  slower. The roof machine gun's flash keeps its tempo. With game.json `target_fps` 40 a
  frame shorter than 25 ms may be skipped.
- **`moveSpeed`** (every vehicle): a vehicle's WALKING animation delay
  (`CalculateSoldierAniSpeed`) divided by it in `SetSoldierAniSpeed` (`VehicleMoveDelay`, at
  least 1 ms), so its move ticks come that many times as often; the step per tick
  (`gubAnimWalkSpeeds`), AP, fuel, noise and the strategic map are unchanged. Above about
  2-3 the vehicle moves in bigger jumps.
- The tanks' cannon flashes are separate layers (`<turret>_fla`, `<turret>_rcl`), all three
  new tanks' from Blender (docs/tank-muzzle-flashes-plan.md): the T-55 (since 2026-12-15) and
  the T-90 billowing flashes of 8 frames that grow without turning (2026-12-16), the M1A2 its
  own white-yellow fireball of 12 frames (25 ms x 8, then 30-50 ms, size 0.7) with a ground
  line of dust (2026-12-16). The classic tank keeps the original flash of TNK2_SHT.

## 20. Later changes: the new tanks' wrecks

Since 2026-12-16 (docs/tank-wrecks-plan.md) the T-55, the M1A2 and the T-90 leave burnt
wrecks of their own, made from their 3D models as the M1025's:

- **Look:** the T-55's turret turned and its gun drooping, one track broken off on the ground;
  the T-90's turret blown off onto the rear deck, a black ring hole; the M1A2's turret turned a
  little on its ring, the gun drooping, the bustle burnt black, one side skirt panel missing.
  The tracks stay on; soot, ash and black road wheel rubber. The M1A2's wreck brown (the
  `--grade ja2` pack), the T-55's and the T-90's grey.
- **Data:** vehicles.json tank `"wreck"` (layers only, not `TANK_PLAYER2`): its picture,
  `anims/corpses/t55_wreck.sti`, `m1a2_wreck.sti`, `t90_wreck.sti` (a PNG of 8 directions
  replaces each), its footprint `tilecache/<the file's name>.jsd` (copies of the live tanks'
  `TNK3_ROT.JSD`, `TNK4_ROT.JSD`, `TNK5_ROT.JSD`). Missing: the classic wreck `TANK2_DEAD`.
- **Code:** corpse types `T55_DEAD`, `M1A2_DEAD`, `T90_DEAD` by the body (`TankWreckCorpse`:
  `TANK_PLAYER`, `TANK_PLAYER3`, `TANK_PLAYER4`), dying surfaces `T55_DIE`, `M1A2_DIE`,
  `T90_DIE` (`TankWreckDieSurface`, 8 directions, full colour). `SetTankWreck` in
  `InitAnimationSystem` gives the body its dying surface (`SetBodyAnimSurface`) and corpse,
  and the corpse type its file (`SetCorpseFileName`). `IsModelWreck` (the M1025's and these)
  keeps the corpse's 8 directions; `CorpseBrightness` follows the live tank's look by day and
  night.
- **Unchanged:** the classic tank (`TANK_PLAYER2`, both hull axes) and the enemy tanks keep
  `TANK1_DEAD` / `TANK2_DEAD`.
- **Tools:** the wreck models are scripts beside the art (`k_b1_t55_wreck.py`,
  `k_b2_t90_wreck.py`, `k_b3_m1a2_wreck.py` in `K:/JA2v1-14_Data/VEHICLES/<tank>/wreck`);
  `render_tank_32.py --only hull --frames 0,4,...,28` and `--shadow`, then `pack_wreck.py`
  (`--brightness` since 2026-12-16).
- **Saves:** a save holding such a wreck needs this build (no save compatibility).

## 21. Later changes: the M109A6 Paladin

Since 2026-12-21 (docs/m109a6-paladin-pipeline-plan.md) the player's fifth tank, a 155 mm
self-propelled howitzer: body `TANK_PLAYER5`, profile 238 (`PROF_M109A6`), vehicle type
`TANK5_CAR`, vehicles.json tank block; its cannon item 2210 `HOWITZER_155MM`.

- **The elevating gun:** a layer of its own (`"gun"`: 32 directions x 19 elevations) over a
  turret without one; the state `ubGunStep` / `ubGunDesiredStep`, moved by
  `RaiseTankGunOnItsOwn` (`"gunStepMs"`, sound `"gunSound"`).
- **The travel lock** (`"gunLock"`, `<hull>_lck`): driving locks it, aiming or turning the turret
  unlocks it; until it is folded the turret turns with the hull.
- **The shot:** `AimTankGun` sets the elevation by the target's distance (`"gunAim"`), the shot
  waits for the turret, the gun and the lock; `<gun>_rcl` is the tube's recoil, `<gun>_fla_EE` the
  flash at an elevation (the last two kept in memory), the smoke starts at the raised muzzle.
  The shell flies straight; indirect fire is stage E5. It does not fire on the move
  (`"fireOnTheMove": false`).
- **The wreck:** `M109_DEAD`, `M109_DIE`, as the other tanks' (section 20).
- **The second howitzer** (2026-12-22, docs/2s19-msta-pipeline-plan.md): the 2S19 Msta-S, body
  `TANK_PLAYER6`, profile 239 (`PROF_2S19`), `TANK6_CAR`, item 2211 `HOWITZER_152MM`, by the same keys;
  its lock holds the gun level (`"gunRest"` 0, `"clear"` 8), its wreck is `MSTA_DEAD`, `MSTA_DIE`.
- **Without these keys** a tank is as before.

## 22. Later changes: 27 vehicles instead of 10

Since 2026-12-22 `MAX_VEHICLES` (Vehicles.h) is 27. Before, nothing checked the limit of 10: the
eleventh vehicle read past the array of movement groups.

- **What counts:** one list for the whole game: every vehicle of the player in any sector (the
  helicopter too), and the loaded sector's others (the enemy's tanks, vehicles nobody has boarded
  yet), those only while the sector is loaded. There is no limit of its own for a sector.
- **The helicopter's place:** until it is on the list one place is kept for it, so the others get 26
  (`FreeVehicleSlot`).
- **Over the limit:** `AddVehicleToList` returns -1 and logs a warning; the vehicle is not put into
  the sector (`TacticalCreateSoldier` returns null), the rest of the sector's soldiers are.
- **Squads:** there are 20, and a manned vehicle takes one. Boarding an empty vehicle needs two free
  ones (one stays for those who get out); getting out with no free squad is refused unless the
  vehicle's own becomes free. Both give a message.
- **Why 27:** the team list's entries are INT8, 100 people + 27 vehicles = 127
  (`MAX_CHARACTER_COUNT`, checked when compiling). The repair, vehicle and movement menus follow the
  constant, and a long repair or vehicle menu moves up to stay on the strategic screen.
- **Saves:** version 119; older saves are refused, start a new game.

## 23. Later changes: up to 84 people in a vehicle instead of 10

`MAX_PASSENGERS_IN_VEHICLE` (Vehicles.h) is the most `seats` in vehicles.json may say, for each vehicle by itself: 30 since
2026-12-24, 84 since 2026-12-28 (80 passengers and a crew of four: the Mi-26 Halo, docs/mi-26-halo-pipeline-plan.md). The M923A2 has 20, the Ural-4320 30, the
MH-47E 34 with its crew, the others keep theirs. The saved record has room for 100, and more than 99 people never fit: the
player's team has 100 slots, vehicles included.

- **Changing a vehicle's seats** up to 84 needs only vehicles.json, no new build.
- **Getting out:** with no free place within 20 tiles the soldier stays inside, with a message. Where
  the game itself takes him out (dismissed, captured, another assignment) he is put at the vehicle's
  own place instead. Before, he was put at no place at all.
- **The panels and the squad:** as many slots as game.json `squad_size` (ours: 100), seven windows
  visible, the others scrolled to. With a `squad_size` below the seats, those without a slot do not show.
- **A destroyed vehicle** kills everyone aboard, twenty as well as four.
- **Saves:** version 120, a passenger takes one byte instead of four, the record is still 128 bytes;
  version 127 for the 84 of them;
  older saves are refused, start a new game.

## 24. Later changes: the first 3D helicopter

Since 2026-12-25 (docs/ah-64d-apache-pipeline-plan.md, stages B1-B4 and G1-G8) the player may have an
AH-64D Apache Longbow: vehicles.json kind `"helicopter"`, body `AH64D`, profile 243 (`PROF_AH64`),
type `AH64_HELI`, `ah64*` pictures, footprint `AH64.JSD` by the machine's own shape (about 60 tiles).
Skyrider's helicopter is another vehicle type and stays as it was: `IsHelicopter(v)` means his alone, the
new kind is asked for by `IsModelHelicopter` / `IsModelHelicopterType` / `IsModelHelicopterBody`.

- **The module** `src/game/Tactical/Helicopter.h/.cc`: the state is an order (engines off, engines on,
  in the air) and two numbers that follow it with the clock, `spin` (0-1) and `height` (screen pixels),
  saved with the soldier. All else is asked from them (`HelicopterIsParked`, `HasGroundFootprint`,
  `HelicopterDrawnInAir`, `HelicopterHeightUnits` ...). `bLevel` stays 0.
- **Orders:** Page Up / the stance button up: engines on, take-off, the next of the `"flightHeights"` (the
  Apache has one, 200 pixels, chosen in the game). Page Down / the button down: the height below, landing,
  engines off. In combat for the Pilot's AP
  (`"engineAp"`, `"takeOffAp"`, `"landingAp"`). It lands only where its footprint is free, level and dry.
  Without anybody able to fly, or without fuel, it lands by itself; where it can't, it flies to the nearest free place
  first.
- **On the ground** it drives like a car (`"movementType": "CAR"`), but only with its engines off and
  its rotors still. People get in and out on the ground, also with turning rotors.
- **In the air** its footprint is off the map from a storey (50 pixels) on: people walk under it. It
  turns on the spot. Only shots at the target level 2 (`TARGET_LEVEL_AIR`) find it; bullets hit its hull at its height
  (`HelicopterHullAt()`), blasts on the ground do not reach it. With a crew it is no longer neutral, so enemies choose
  it for their guns and rocket launchers, but not when it hangs exactly above them.
- **Flying to another place** (`HelicopterFlyTo()`): a click on the map sends it there in a straight line, over
  everything. No path and no moving animation: `UpdateHelicopter()` moves the standing soldier with the clock
  (`AdvanceHelicopterFlight()`), and `HelicopterIsOnItsWay()` says that it moves. The engine's common functions
  ask `HelicopterFlies()` first and hand over: `EVENT_InternalGetNewSoldierPath()`, `EVENT_StopMerc()`,
  `AdjustNoAPToFinishMove()`, `UIOKMoveDestination()`, `UIPlotPath()`, `SelectedMercCanAffordMove()`,
  `EndInterrupt()` (it flies on), `SetSoldierGridNo()` (no mines, water, smoke, smell), `SoldierOKForSectorExit()`.
  AP by the straight distance, fuel by tiles and minutes.
- **The crew** (`HelicopterRole`): seat 0 the Pilot, who needs what a driver needs, seat 1 the Co-Pilot (Gunner), whose click selects the
  machine and whose Marksmanship aims the gun. Both see from `"sightPoint"` plus the flight height, and see further by night.
  It flies only with `"minCrew"` people fit for it in the first seats (docs/helicopter-standard.md, section 1).
- **The gun** (`"gunItem"`, the M230): a weapon of weapons.json in the first hand, given at creation and on boarding
  as the turret Hummer's roof gun, single shots and bursts, reloaded with a magazine dropped on it. It turns
  `"gunArc"` degrees to each side of the nose, always past the nose, in the time of `"turretStepMs"`; to a target beyond
  the arc the hull turns first (`UpdateHelicopterGun()` in Helicopter.cc; the tanks' `TurnTankTurret()` leaves it
  alone). The barrel looks down at its target: six steps of 11 degrees (`"angles"` of the gun's `.muzzle.json`), chosen by the
  height and the distance. `HelicopterCannotFire()` says when it may not: on its way, climbing, landing, and beyond the arc
  on the ground with the engines on. No other order while it fires (`HelicopterFires()`). In the air it has the bonus for
  firing down at both storeys (TAB).
- **The missiles** (`"rockets"`, eight AGM-114 Hellfires; `src/game/Tactical/Helicopter_Rockets.h/.cc`): the second weapon,
  CTRL+Q or the weapon's box changes over. Their launcher is a rocket launcher of weapons.json with a `"ubMagSize"`; each
  missile is an item of its own on it (AGM114_HELLFIRE), as a drum's grenades. The whole machine turns its nose to the
  target, one missile leaves a shot, from the left and the right wing in turn, and is gone from its rail. New ones are put on only
  on the ground with the engines off. From the air no target nearer than 5 tiles, on the ground none whose blast would
  reach the machine's own footprint (`HelicopterHurtsItself()`).
- **A missile's flight** is still a bullet, which hits what stands in its way, but `MoveHelicopterRocket()` moves it with the
  clock, faster and faster (`"startSpeed"`, `"acceleration"`), and draws it as a full colour animation of its own:
  32 directions x the degrees it dives, on a line from its rail to the bullet's end. Smoke and flash: docs/vehicle-particles-plan.md.
- **Its panel** is the tanks' (`HasTankPanel()`): two weapon slots, eight big cargo pockets, two for fuel.
  `HasTwoVehicleWeapons()` asks for a tank or a helicopter with missiles.
- **Pictures by name** next to the hull's: `_mro` / `_mrs` the main rotor sharp (64 phases) and smeared (levels of 16), `_tro` /
  `_trs` the tail rotor (32 directions), `_msl` the missiles left on the wings, one frame for each number; `_shd`, `_trk`, `_lgt` as every 3D vehicle's. The gun is
  the turret layer with its flash `_fla_00` to `_fla_55`, one file for each step of the barrel. The hull covers it, but for the
  directions towards the viewer, where the flash lies over the hull. A missing file is not drawn.
- **Drawing:** the main rotor on the ground and the whole machine in the air come in a pass of their own, `RENDER_DYNAMIC_AIR`,
  after the roofs and the people on them. The shadow moves along the sun's rays with the height; the rotor's is its own
  picture, as dark as it is dense (`Blt16BPPBufferSoftShadow`). Only `UpdateHelicopter()` sets its height; the rule that a
  vehicle at rest is at height 0 (`EVENT_InitNewSoldierAnim()`) leaves a helicopter alone.
- **vehicles.json** `"helicopter"`: both rotors' speeds and the main one's smear in degrees (45, or 22), run-up, climb,
  heights, sway, AP, sound, the flight's speed, AP and fuel. The file's head describes every key.
- **Soldiers down ropes** (`"dropsSoldiers"`, `"ropePoint"`, the Mi-24V): `HandleModelHelicopterDrop()` in Merc_Entering.cc asks
  `HelicopterHoversForDrop()` until it hangs over the next one's spot, then starts his `HELIDROP` animation; `HelicopterEndsDrop()` lets
  it climb back. Skyrider's drop has no such machine and keeps its shadow.
- **Shot down in the air** (stage G8) it falls first: `VehicleTakeDamage()` calls `StartHelicopterFall()`, order `HELI_FALLING`,
  life 0, `fDestroyed` still false, one attack counted till it hits the ground. There `DestroyVehicle()`, common to all
  vehicles, blows it up. A new helicopter needs only its own wreck, corpse type and footprint.
- **Its wreck** is `AH64_DEAD` / `AH64_DIE` (`ah64_wreck`, 8 directions, `AH64_WRECK.jsd`), the Mi-24V's `MI24_DEAD` / `MI24_DIE`
  (`mi24_wreck`, `MI24_WRECK.jsd`), the MH-47E's `MH47_DEAD` / `MH47_DIE` (`mh47_wreck`, `MH47_WRECK.jsd`); the Mi-26's
  `MI26_DEAD` / `MI26_DIE` (`mi26_wreck`, `MI26_WRECK.jsd`). All smoke for a minute.
  `HelicopterCrashTiles()`: how far from the hit it may lie, by its footprint's size. On the ground
  `MakeRoomForHelicopterWreck()` pushes people out of its footprint. Every vehicle's wreck closes its tiles to paths in `AddRottingCorpse()`.
- **Between sectors** (stage G9, `src/game/Strategic/Helicopter_Travel.h/.cc`): its group always goes by air: `TravellingHelicopter()` is asked, not the
  group's movement type, which stays the vehicle's `CAR` of the ground. `FindStratPath()` gives it Skyrider's costs, so it goes round
  enemy airspace where it can. `PlotHelicopterPath()` plans the way for the map screen, and refuses one longer than the fuel lasts.
  `GroupArrivedAtSector()` hands a sector that is only flown over to `FlyOverSector()`: no visit, no battle, no control.
  A hostile SAM site shoots in each sector it reaches: `HelicopterReachesAirspace()`; it can't fly on: `StopHelicopterAtSector()`. `HelicopterArrives()` notes how it
  comes (`HELI_COMES_FLYING`, `HELI_COMES_TO_BATTLE`), `ResetHelicopter()` then puts it in the air. Keys `"minutesPerSector"`, `"fuelPerSector"`.
- **Fuel** only from gas cans in its fuel fields (`HelicopterTakesFuelFromCans()`), poured in while it stands on the ground.
- **Its own tactical panel**, 1920 wide: key `"panel"`, docs/helicopter-panel-plan.md.
- **The next helicopter:** docs/helicopter-standard.md.
- **Saves:** version 123; older saves are refused, start a new game.

## 25. Later changes: no pieces of a vehicle left behind

Since 2026-12-25 a full redraw of the view draws every ground tile (`RenderStaticWorld()`). Before, a vehicle that
moved on now and then left a piece of its picture, with the shadow, at its last place, cut along the tiles' diamonds.

- **Why:** the original engine looked for the ground tiles wholly hidden by something and left them out of the full
  redraws that followed. It looked (at the end of a scroll, after a door, an explosion, a new corpse ...) by the depth in the
  Z buffer after the moving things were drawn, and a vehicle writes its depth there: the tiles beside its footprint that
  its picture covers were marked too, up to 13 for the T-55, 26 for the Ural, 44 for the AH-64D (calculated).
- **When it showed:** at the next full redraw with the vehicle or its shadow over such a tile (a light, a door, a revealed
  room ...). The tile was not drawn, so the last frame's picture stayed there, and `UpdateSaveBuffer()` made it the
  background. It stayed until the engine looked again.
- **What is gone:** the look (`ExamineZBufferRect()`), `InvalidateWorldRedundency()`, `RENDER_FLAG_CHECKZ`,
  `NOHIDE_REDUNDENCY` and the tiles' two marks. It saved nothing that can be measured (a full redraw of A9 took 34.45 ms
  either way). Whatever hid a tile may now go away (a corpse, a door, a dead queen monster) without leaving a hole.
- **New code** that changes something still in the world asks for `SetRenderFlags(RENDER_FLAG_FULL)`, nothing more.
- **Right as it was:** every layer of a vehicle reports the area it draws, shadow, wheels, flash and rotors as well as the
  hull, and all the old places are put back before each frame. Too many areas at once mean the whole view, none is
  lost. The processor draws the world, so the graphics card has no part in it.
- **Stopped time:** a quote that stops the time (a mine, a booby trap: `EnterModalTactical()`) asks for a full redraw.
  Before, it saved the picture with the people and vehicles in it as the background, and those on the move stood
  in it twice until the quote ended. The sector exit menu still does so: it shows that saved picture.
- **Places where nothing was drawn** kept old pieces too: a full redraw does not clear the view first. All are closed:
  - tiles with partial ground pictures only (the edge of a road or a meadow with nothing below it), 1 to 17 on 16 maps,
    A9 and D8 among them: `CompleteLand()` puts the full picture of a neighbour below them when a map is loaded;
  - the view past the map's edge, in the lower left corner of every map: the full ground of the edge's tiles goes on there;
  - gaps beside and above the pictures of the cliffs on 20 maps: a pass of its own (`TILES_BASE`) draws the raised tiles'
    ground at the height of the low ground first.
- **Single dots may stay:** four ground pictures have one open pixel each, on 27 maps. A new ground picture marked as full
  (`gFullBaseTileValues` or its auxiliary data) must cover the whole diamond.
- **Light that moves** (a turning vehicle's headlights) marks the tiles it changes, and once only the pictures on these
  tiles were drawn again, over the old ones with their depth still in the Z buffer. Bushes, rubble and other pictures of
  several tiles kept their old light so (spots of up to 8677 pixels beside a turning M923A2), and what is seen through
  a wall vanished behind it. `RenderMarkedWorld()` now draws the parts of the view such pictures may reach into
  (`PartsOfMarkedTiles()`) just as a full redraw does. It takes about half of a full redraw's time, as before, and only
  these parts go to the graphics card, not the whole view.
- **At the edges of the view:** the moving things were looked for only up to 40 pixels beyond them, so a vehicle vanished
  as a whole when its middle was farther out. `CalcRenderParameters()` now looks as far as a vehicle, its wreck or
  a helicopter in the air needs it, and only while there is one (`FarTiles`). Pictures on the map itself are looked for
  `STATIC_REACH_X`, `_UP` and `_DOWN` pixels around the view: a larger picture in a tileset needs larger numbers.
- **Checked** by a test inside the game, not kept in the sources: every type but Skyrider's helicopter turned, driven and
  scrolled past in A9, the AH-64D flown too. What the game showed was compared with the same view drawn anew:

  | | Now | Before |
  |---|---|---|
  | By day: pictures with a difference | 0 of 2719 | 61 of 529 with a piece of a vehicle (T-55 54, T-90 7, Ural 0) |
  | At night (T-55, M1025, M923A2, Ural, AH-64D) | 0 of 1006 | 268 of 688 with the wrong light, from single pixels to large spots |
  | Views with a vehicle or a wreck at an edge, something missing | 0 of 640 | 576 of 640 (without a 3D helicopter in the sector) |
  | Views of all 263 maps with a picture cut off at an edge | 0 of 12302 | 10, on A6, D13, F4 and G5 |

  All 19698 transfers to the graphics card were complete. On all 263 maps nothing larger than the single dots is open.

## 26. Later changes: groups

`docs/vehicle-groups-plan.md`, code in `Group_Orders.cc`:

- **Boarding:** `CTRL` keeps the group selected, and a click sends every selected merc into the vehicle until it is full.
  The rest stays outside.
- **Driving:** vehicles with a crew may be selected together (rubber band, `ALT` + click), also with mercs. A click sends
  each to a place of its own near it, where it fits.
- **On the move** the player's vehicles no longer drive into one another (`VehicleInItsWay()` in `Soldier_Tile.cc`).
