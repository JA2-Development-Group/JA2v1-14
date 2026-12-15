# Vehicle flash and move speed plan

Status: **COMPLETE 2026-12-15**: D1-D8 all A (the user); stages 1-2 checked in the game by the user. Branch `Additional_Animations`.

## 1. The request

Two new optional fields in `assets/externalized/vehicles.json`, set for each vehicle on its own:

- `flashSpeed`: how fast a tank's muzzle flash (and the gun's recoil) plays;
- `moveSpeed`: how fast the vehicle drives across the tactical screen.

Missing = 1.0 = the game as it is now. Changed in the file and seen after the game's restart,
without new renders.

## 2. How it works now

**The flash.** A shot starts a clock per soldier (`StartTankTurretFlash`, `gTurretFlashStart`,
`Soldier_Control.cc`); `TankTurretFlashTime()` gives the milliseconds since the shot.
`RenderWorld.cc` walks the flash frames with that time and each frame's duration:

- the Blender tanks (T-55, M1A2, T-90): the durations from the picture's own `.png.json`
  (`durations`), made by `pack_fire.py` from `render_tank_32.py` `FLASH_MS` / `RECOIL_MS`;
- the classic tank (`tnk2_rot_fla.sti`, cut from TNK2_SHT): the TANK_SHOOT delay (200) times
  game.json `game_durations_multiplier` (0.4), so 80 ms a frame;
- the gun's recoil frames (`<turret>_rcl`) and the whole picture's recoil push (game.json
  `tank_recoil`, `TankRecoilOffset`) read the same clock;
- the roof machine gun's flash (Hummer, M1025, tanks' roof MG) too, as kind 2.

So the time of one place, `TankTurretFlashTime()`, drives every part of a shot's picture. Today
the tempo can only be changed by editing the 256 `durations` of a `.png.json` or packing again.

**The driving.** A vehicle moves while its WALKING animation runs. Each animation tick moves it
`gubAnimWalkSpeeds[body].dMovementChange` pixels (`Overhead.cc`, `MoveMerc`), fixed in code per
body type (`Animation_Control.cc`): the four tanks 1.0, the Hummer and M1025 3.0, the Jeep and
the chopper 2.0, the Eldorado and the ice cream truck 4.0. The ticks come every `sAniDelay` ms
(`CalculateSoldierAniSpeed`, `Soldier_Control.cc`): the terrain (road 5 ... deep water 30) plus
the vehicle soldier's breath, life and agility shortfalls, halved in turn-based combat, times
game.json `game_durations_multiplier`. `travelTimePerSector` is the strategic map only.

The screen is drawn at game.json `target_fps` 40, a frame every 25 ms: a flash frame or a move
tick shorter than that is not seen on its own.

## 3. Decisions

**D1. What the numbers mean**
- **A (recommended)**: a speed, bigger = faster: `flashSpeed` 2.0 = the flash twice as fast
  (half the time), 0.5 = twice as slow; `moveSpeed` 1.5 = drives 1.5 times as fast. Both
  0.1-10, missing 1.0. As the fields' names say.
- B: time multipliers as game.json `game_durations_multiplier` (bigger = slower).

**D2. What `flashSpeed` changes**
- **A (recommended)**: the whole shot's picture: the flash frames, the gun's recoil frames and
  the recoil push, all from the one clock (`TankTurretFlashTime` returns the time times
  `flashSpeed`), so they stay together.
- B: the flash frames only (the recoil keeps its tempo; the flash may end before or after it).

**D3. The roof machine gun's flash**
- **A (recommended)**: not changed: `flashSpeed` is the cannon's (the MG's flash belongs to each
  shot of a burst and is already short, 4 frames, about 0.11 s).
- B: the same `flashSpeed` for both.
- C: its own field `mgFlashSpeed`.

**D4. Which vehicles get `flashSpeed`**
- **A (recommended)**: every `"kind": "tank"` of vehicles.json, the classic tank too (its flash
  is the same kind of layer); for a vehicle without a cannon it does nothing. Enemy tanks
  (TANK_NW/NE, the original TNK2_SHT animation) are not in vehicles.json and stay as they are.

**D5. How `moveSpeed` makes a vehicle faster**
- **A (recommended)**: the move ticks come more often: `sAniDelay` divided by `moveSpeed`
  (at least 1 ms), the step stays; as smooth as now, the terrain and combat rules stay.
  Above about 2-3 the ticks are shorter than a screen frame (25 ms), several ticks fall in one
  frame, it still drives faster but in bigger jumps.
- B: the step grows: `dMovementChange` times `moveSpeed`; bigger jumps at once.
- C: both halves (square root each).

**D6. What `moveSpeed` does not change**
- **A (recommended)**: only the look on the screen: AP per tile, fuel per tile
  (`tacticalFuelPer100Tiles`), noise, sight and the strategic map (`travelTimePerSector`)
  stay as they are. Every vehicle of vehicles.json (the helicopter's tactical flight too).

**D7. A global setting in game.json**
- **A (recommended)**: none; only vehicles.json, each vehicle its own (game.json
  `game_durations_multiplier` keeps slowing / speeding all animations as now).
- B: also game.json `vehicle_flash_speed` / `vehicle_move_speed` for vehicles without their own.

**D8. The values written in vehicles.json**
- **A (recommended)**: `"flashSpeed": 1.0` for the four tanks and `"moveSpeed": 1.0` for every
  vehicle, so the fields are seen and ready to change; the game looks the same as now.

## 4. Stages (if all A)

1. **flashSpeed**: `VehicleModel` field `flash_speed` (float, 0.1-10, default 1.0, a clear error
   outside), vehicles.json header text + values; `TankTurretFlashTime()` multiplies the elapsed
   time by the vehicle's `flashSpeed` (`TankFlashSpeed(s)`, from `pVehicleList` /
   `GCM->getVehicle` as `TankTurretStepMs`); unit test for the parse and the time; build,
   tests (388 + new), game check (a tank at 0.5 and 2.0).
2. **moveSpeed**: field `move_speed` (0.1-10, default 1.0), values; in
   `CalculateSoldierAniSpeed` a vehicle's WALKING `sAniDelay` divided by it (at least 1);
   unit test for the parse; build, tests, game check (a tank at 2.0, the Hummer at 0.5).
3. **Docs**: this plan's progress, `docs/vehicles-current-implementation.md`, vehicles.json
   header.

Rules: no save change (the fields are read from vehicles.json at the start, nothing saved);
`E:\Release1\externalized\vehicles.json` compared with HEAD before the copy (backup
`vehicles.json.bak_before_flash_move_speed_2026-12-1x`); commits only on the user's request.

Progress: stage 1 done 2026-12-15: `VehicleModel::flash_speed` (vehicles.json `flashSpeed`,
0.1-10, default 1, a DataError outside); `ScaledFlashTime()` and `TankFlashSpeed()` in
`Soldier_Control.cc`: `TankTurretFlashTime()` (the cannon only, D3) and `TankRecoilOffset()`
read the clock times the vehicle's flashSpeed; `"flashSpeed": 1.0` for the four tanks; tests
`SoldierControl.scaledFlashTime` and the shipped values in `ExternalizedData.tankVehicleKind`
(389 pass); `E:/Release1/externalized/vehicles.json` copied (backup
`vehicles.json.bak_before_flash_move_speed_2026-12-15`); 4efe5de00 pushed, checked in the game
2026-12-15.

Stage 2 done 2026-12-15: `VehicleModel::move_speed` (vehicles.json `moveSpeed`, 0.1-10, default
1, a DataError outside); `VehicleMoveDelay()` in `Soldier_Control.cc`: `SetSoldierAniSpeed()`
divides a vehicle's WALKING `sAniDelay` from `CalculateSoldierAniSpeed` by it (at least 1 ms, 0
stays 0); `"moveSpeed": 1.0` for all 11 vehicles; tests `SoldierControl.vehicleMoveDelay` and the
shipped values (390 pass); `E:/Release1/externalized/vehicles.json` copied (the backup of stage
1 kept); b99d945c2 pushed, checked in the game 2026-12-15.

Stage 3 done 2026-12-15: `docs/vehicles-current-implementation.md` section 19, the vehicles.json
header - plan COMPLETE.
