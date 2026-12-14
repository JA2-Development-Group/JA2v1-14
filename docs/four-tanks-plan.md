# Four player's tanks, each with its own profile (plan)

Status: decisions D1-D9 all A (decided by the user 2026-12-11); stages 1-5 done, COMPLETE, game-verified by the user 2026-12-11 (all four tanks work).
Branch: Additional_Animations (D9 A).

## 1. Goal

The game holds four player's tanks at once. Each is a vehicle of its own
with its own profile ID (its own name, sector, inventory, condition, fuel,
crew) and its own graphics. Two exist now:

1. the classic tank: the original JA2 one-piece pictures (TANK_NE files),
   two-axis driving, the TNKPL_NS / TNK2_ROT footprint
   (docs/tank-classic-graphics-switch-plan.md, docs/tank-two-axis-driving-plan.md);
2. the layered T-55: hull + turret in 32 directions (tnk3_rot, tnk3_tur),
   9x5 TNK3_ROT.JSD, game.json tank_brightness
   (docs/tank-hull-and-turret-layers-plan.md, docs/tank-night-darkening.md).

Tanks 3 and 4 get their art later (Blender models). Until then they use
copies of the T-55's files under their own names, so everything can be
tested with four tanks before the art exists.

The global switch game.json `"tank_layers": true/false` goes away: whether a
tank is classic or layered becomes a property of that tank.

## 2. How it is now (why only one tank is possible)

- Vehicle types are a fixed enum (src/game/Tactical/Vehicles.h): ELDORADO_CAR,
  HUMMER, ICE_CREAM_TRUCK, JEEP_CAR, TANK_CAR, HELICOPTER, CHOPPER_CAR;
  vehicles.json lists them in the same order.
- A vehicle type has ONE profile (vehicles.json "profile": PROF_TANK = 232).
  The profile is the vehicle's identity in the strategic layer (sector,
  OKUseVehicle, inventory). Two vehicles of one type would share a profile,
  so every tank must be its own vehicle type.
- A tank's body type is TANK_PLAYER (enemy tanks: TANK_NE / TANK_NW).
  Soldier_Create.cc maps the body to the vehicle type
  (TANK_PLAYER -> TANK_CAR), so the body type is what tells the tanks apart
  when a soldier is created from a map or a profile.
- The graphics hang on the body: gubAnimSurfaceIndex[TANK_PLAYER] ->
  TANKPL_READY (tnk3_rot) / TANKPL_SHOOT / TANKPL_DIE, the turret layer table
  gTurretLayers { TANKPL_READY, TANKPL_TURRET, TANK_PLAYER }, and the
  footprint gAnimStructureDatabase[TANK_PLAYER][S_STRUCT] (TNK3_ROT.JSD).
- The tank's rules ask "is it TANK_CAR?" or "is it TANK_PLAYER?" in about 45
  places. TANK_CAR (15 places): IsTankVehicle, IsTankSoldier, the crew of 4
  and roles, the tank panel and its texts, the Armament box, the strategic
  panel, the tracks' sound loop, the passengers that cannot be selected.
  TANK_PLAYER (32 places): animation surfaces and directions, AP maximum,
  height, firing, bullets, editor, inventory choosing, the TANK() macro.
- game.json tank_layers switches TANK_PLAYER between the two looks
  (InitAnimationSystem copies TANK_NE's file name into TANKPL_READY and
  takes TANK_NE's footprint; IsTwoAxisTank; HasTankTurret; TurretLayerOn).

## 3. The design (recommended)

### 3.1 Vehicle types and profiles

Four vehicle types for the tanks, appended at the END of the enum (the
order is stored in saves and vehicles.json; appending keeps the other
vehicles' numbers):

| Type         | Profile                 | Body           | Look      |
|--------------|-------------------------|----------------|-----------|
| TANK_CAR     | 232 PROF_TANK           | TANK_PLAYER    | (D2)      |
| TANK2_CAR    | 234 PROF_TANK2          | TANK_PLAYER2   | (D2)      |
| TANK3_CAR    | 235 PROF_TANK3          | TANK_PLAYER3   | layered   |
| TANK4_CAR    | 236 PROF_TANK4          | TANK_PLAYER4   | layered   |

- Profiles 234-236 are free (characters use 165-199 and 201-254; 230-233 are
  vehicles). Each gets an entry in mercs-profile-info.json like PROF_TANK
  (its name shown in the panel, e.g. "T-55").
- vehicles.json gets three entries like the tank's (movement TRACKED,
  armour, seats 4, fuel, repair, slot limit) and a new field
  `"kind": "tank"` on all four (see 3.3).

### 3.2 One body type per tank

Three new body types TANK_PLAYER2, TANK_PLAYER3, TANK_PLAYER4 appended to
the body enum (maps store body numbers: append only). Each body has its
own animation surfaces (ready, shoot, die, turret, flash, recoil) and its
own footprint, exactly as TANK_PLAYER now. This is the way the engine
already ties graphics, footprints and per-body tables (AP, height) together;
the alternative (one body, surfaces chosen by profile at drawing time) would
need a second lookup in every place that reads gubAnimSurfaceIndex and
gAnimStructureDatabase (see D3).

### 3.3 Tank rules by "kind", not by one type

- `IsTankVehicle(v)`: `GCM->getVehicle(v.ubVehicleType)->kind == TANK` instead
  of `== TANK_CAR`. All the TANK_CAR places use IsTankVehicle /
  IsTankSoldier (crew of 4, roles, panel, Armament box, texts, sounds).
- `IsPlayerTankBody(body)`: TANK_PLAYER..TANK_PLAYER4. The TANK_PLAYER places
  and the TANK() macro use it.
- Soldier_Create.cc: the vehicle type from the body by a table built from
  vehicles.json (each tank entry names its body, D4), not a switch.
- The panel's vehicle name: the profile's name (each tank its own) instead
  of the fixed "Tank" string (pHummerInventoryStrings[22]).

### 3.4 Each tank's look in vehicles.json

The look moves from game.json to the tank's entry:

```json
"tank": {
    "graphics": "layers",          // or "classic"
    "hull": "anims/vehicles/tnk3_rot.png",
    "turret": "anims/vehicles/tnk3_tur.sti",
    "structure": "anims/structdata/tnk3_rot.jsd",
    "brightness": { "day": 0.75, "night": 0.25 }
}
```

- `"classic"`: the TANK_NE pictures, two-axis driving, the classic
  footprint (the files are fixed; hull/turret/structure not needed).
- `"layers"`: hull + turret (the flash, recoil, muzzle and offsets files
  found next to the turret by the existing naming: _fla, _mgf, _rcl,
  .offsets.json, .muzzle.json).
- `brightness`: optional, default 1 (the classic tank has none);
  game.json tank_brightness stays as the default for layered tanks without
  it (D6).
- game.json tank_layers is removed (the game stops with a message if it is
  there, as with the old brightness).

### 3.5 Where the tanks are

- Each tank's start sector from its profile (mercs-profile-info.json sector)
  as now for PROF_TANK; Game_Init.cc no longer sets only TANK_CAR's sector.
- Testing switch TANK_IN_A9_FOR_TESTING: all four tanks in A9 (D7), each on
  its own grid number so their footprints (up to 9x5) do not overlap.
- Enemy tanks (TANK_NE / TANK_NW) are not touched.

### 3.6 Saves

No save compatibility (project rule): new vehicle types, bodies and
profiles mean a new game.

## 4. Stages

1. **Kinds and helpers** (no visible change): vehicles.json `kind`,
   IsTankVehicle / IsTankSoldier / IsPlayerTankBody, every TANK_CAR and
   TANK_PLAYER test through them; unit tests (each vehicle's kind).
   DONE (2026-12-11): VehicleModel `kind` (VehicleKind VEHICLE / TANK,
   isTank(); vehicles.json and schema; the game stops if the 5th vehicle is
   not a tank), IsTankVehicleType(type) behind IsTankVehicle, IsTankSoldier,
   IsDrivingVehicle, CanShootFromVehicle, the tracks' sound, the panel texts
   and both portraits (the tank's checked before the car portraits);
   IsPlayerTankBody(body) (Animation_Data.h) in the TANK() macro, turret
   surface, brightness, map light, the cannon's smoke, enemy-equipment
   choosing, HasTankTurret, IsTwoAxisTank. Left for stage 2/3 on purpose:
   per-body tables and switch cases (Animation_Control, Soldier_Create,
   Soldier_Ani, Turn_Based_Input, editor, AP table), the tank_layers copy
   and TankHullAxisStructure, the panel built for TANK_CAR
   (Interface_Panels BuildTankSMPanelSurface, MapScreen), Game_Init's A9
   sector. Test ExternalizedData.tankVehicleKind.
2. **Per-tank look**: vehicles.json `tank` block parsed and checked;
   TANK_PLAYER reads its look from TANK_CAR's entry instead of game.json
   tank_layers (IsTwoAxisTank, HasTankTurret, TurretLayerOn,
   InitAnimationSystem's classic copy, TankBrightness per tank). Still one
   tank; tank_layers removed.
   DONE (2026-12-11): vehicles.json `"tank": { "body", "graphics", "hull",
   "turret", "structure", "brightness" }` (VehicleModel TankLook, checked:
   only and always for a tank, a player's tank body, each tank its own body,
   the 5th vehicle TANK_PLAYER, file names up to 49 characters, classic
   without files, brightness 0.01-1.5; schema); PlayerTankLook(body) /
   PlayerTankInLayers(body) (Vehicles.cc) in place of gamepolicy(tank_layers)
   in InitAnimationSystem (layers: the hull's and turret's names copied into
   TANKPL_READY / TANKPL_TURRET, the footprint from "structure"; classic as
   before), TurretLayerOn, IsTwoAxisTank, LoadClassicTankFlashes,
   HasTankTurret; TankBrightness takes the tank's own brightness, else
   game.json tank_brightness. game.json tank_layers removed (an error names
   vehicles.json if it is there). The T-55 entry: body TANK_PLAYER, layers,
   tnk3_rot.sti / tnk3_tur.sti / TNK3_ROT.JSD, no own brightness. To see the
   classic tank now: "graphics": "classic" and no hull/turret/structure.
3. **Tank 2**: TANK2_CAR + PROF_TANK2 + body TANK_PLAYER2 + its surfaces
   (copies of TANK_PLAYER's rows with its own files) + the gTurretLayers
   row + its footprint; body -> vehicle table; both tanks in A9. Game
   test: the classic tank and the T-55 side by side, each its own profile,
   panel, crew, fuel, inventory.
   DONE (2026-12-11): profile 234 PROF_TANK2 "Tank" (mercs-profile-info.json,
   names; 232 renamed "T-55"), body TANK_PLAYER2 (appended: enums.cc,
   enums.lua, body schema, walk speed, AP table, surfaces per body,
   corpse, editor, Soldier_Ani, Turn_Based_Input, Soldier_Create), surfaces
   TANKPL2_READY .. TANKPL2_DIE_NW (appended after RGMPRONETHROW), vehicle
   type TANK2_CAR (8th vehicles.json entry: body TANK_PLAYER2, graphics
   classic). Animation_Data: gPlayerTankSurfaces + PlayerTankSurfacesOf()
   (each body's ready/shoot/die/turret/_NW surfaces) in InitAnimationSystem
   (each tank's look applied), TurretLayerOn, TankHullAxisSurface,
   LoadClassicTankFlashes, the _NW footprints; TankHullAxisStructure(body,
   axis); gTurretLayers row for TANKPL2. Soldier_Create: a player's tank's
   vehicle type from its body (PlayerTankVehicleType). Panel: the tactical
   tank panel rebuilt for the shown tank, the map panel for the selected
   one; a tank's name in the panel is its profile's nickname.
   Vehicle names (D8): VehicleLongName / VehicleShortName /
   VehicleSoldierName in place of pVehicleStrings / pShortVehicleStrings /
   zVehicleName[type]: a tank, and any vehicle past the 6 translated names,
   by its profile (this also fixes the chopper, CHOPPER_CAR = 6, which read
   past those arrays). TANK_IN_A9_FOR_TESTING puts both tanks in A9.
4. **Tanks 3 and 4**: the same with the T-55's files copied under new names
   (tnk4_*, tnk5_*) as placeholders until their art exists.
   DONE (2026-12-11): profiles 235 PROF_TANK3 "Tank 3", 236 PROF_TANK4
   "Tank 4", bodies TANK_PLAYER3 / TANK_PLAYER4, surfaces TANKPL3_* /
   TANKPL4_* (appended), vehicle types TANK3_CAR / TANK4_CAR (the 9th and
   10th vehicles.json entries, layers: tnk4_rot / tnk4_tur / TNK4_ROT.JSD and
   tnk5_*), the same per-body rows as tank 2, all four tanks in A9. The
   placeholder art: every tnk3_* file in Data/Anims/VEHICLES copied as
   tnk4_* and tnk5_*, TNK3_ROT.JSD as TNK4_ROT.JSD / TNK5_ROT.JSD (game data,
   not in git). Their own art later: replace those files (or name others in
   vehicles.json).
   2026-12-12 (user): tank 3 and tank 4 will be a T-90 and an Abrams M1A2;
   their 3D models are not ready yet. With their art come their shadow
   pictures (docs/vehicle-code-shadow-plan.md stage 4), new profile names
   and, if the size differs, a new footprint (.JSD).
   2026-12-12: tank 3 IS the M1A2 Abrams (docs/m1a2-abrams-pipeline-plan.md,
   stage G5): profile 235 "M1A2 Abrams" / "M1A2", its own art, shadows,
   running gear, lamps and an 11x5 footprint TNK4_ROT.JSD; tank 4 waits for
   the T-90.
   2026-12-14: tank 4 IS the T-90 (docs/t90-pipeline-plan.md, stage G5):
   profile 236 "T-90", its own art (tnk5_*), shadows, running gear, billow
   flash, exhaust on the left, lamps and a 9x3 footprint TNK5_ROT.JSD.
5. **Docs**: this plan's status, docs/vehicles-current-implementation.md,
   the classic-switch and night docs (tank_layers gone).
   DONE (2026-12-11): docs/vehicles-current-implementation.md section 14
   (the four tanks, how to add one) and a pointer in 3.1; the notes about
   tank_layers in the older tank docs (stage 2); tank brightness per tank in
   docs/tank-night-darkening.md; this plan's stage notes. Game test by the
   user pending (a new game).

Every stage: build, 368+ tests, game check by the user, commit on request.

## 5. Decisions (all A, decided 2026-12-11)

- **D1 Number of tanks**: A four fixed types (TANK_CAR..TANK4_CAR) as above;
  B a general list (any number of tanks from vehicles.json). Recommended A:
  the engine has fixed tables per vehicle type and body; B means dynamic
  body types, a much bigger change.
- **D2 Which of the two existing tanks keeps TANK_CAR / PROF_TANK**:
  A the layered T-55 stays TANK_CAR (now in the game, A9 tests), the classic
  tank becomes TANK2_CAR / PROF_TANK2; B the other way round. Recommended A.
- **D3 Graphics per tank**: A a body type per tank (3.2); B one body,
  surfaces chosen by the vehicle type at load/draw time. Recommended A.
- **D4 Where a tank's body is named**: A in vehicles.json (`"body":
  "TANK_PLAYER2"`); B fixed in code. Recommended A.
- **D5 The look's place**: A vehicles.json per tank (3.4); B game.json
  (`"tanks": [...]`). Recommended A (with the rest of the vehicle's data).
- **D6 Brightness**: A per tank in vehicles.json, game.json tank_brightness
  the default; B only game.json for all layered tanks. Recommended A.
- **D7 Testing in A9**: A all four tanks there under
  TANK_IN_A9_FOR_TESTING; B only tank 1 and 2. Recommended A.
- **D8 Names**: A each tank's profile name in the panel and messages
  (e.g. "T-55", "Tank"); B one "Tank" for all. Recommended A.
- **D9 Branch**: A on Additional_Animations (where the tank work is);
  B a new branch "Tanks_Four" from current ja2master (the tank work on
  Additional_Animations is not merged yet, so B would first need that
  merge). Recommended A.
