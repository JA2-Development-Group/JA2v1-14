# Vehicle AP from the driver plan

Status: **COMPLETE 2026-12-15**, all stages checked in the game. Decided 2026-12-14: D1 A, D2 A
with a change (below), D3-D8 A. Branch `Additional_Animations`: stage 1 d5f118487, stage 2
36e9e450c, stage 3 (docs) next to them. The current state: docs/vehicles-current-implementation.md,
section 17.

D2 change (user): every other vehicle gets the **Driver** role shown on its first seat in the
team panel too, as the tanks and the turret Hummer show theirs (the cars, the ice cream truck,
the chopper, the classic Hummer without its turret).

Progress: stage 1 (game.json vehicle_ap_from_driver true; VehicleDriver, SyncVehicleAPFromDriver at
the turn start, on seat changes and getting out, DeductPoints mirrors the vehicle's AP to the
driver; the Driver role name on every other vehicle's first seat) checked in the game by
the user 2026-12-14. Stage 2 (VehicleAttackAPScope: UseGun, the gun branch of HandleItem and the turret turn
(L key) check and take the Gunner's AP; in the target mode the checks of the selected vehicle
are the Gunner's) checked in the game by the user 2026-12-15.

## 1. The request

In turn-based combat a vehicle has its own action points, apart from its driver's: the
driver can use up all of the vehicle's AP and still have all of his own. The user wants
one shared pool: the vehicle has and shows exactly its driver's AP, every action of the
driver at the wheel takes the same AP from both, AP spent before getting in are missing
in the vehicle, after getting out the driver keeps only what is left, and a new driver
brings his own AP.

## 2. How it works now (code read 2026-12-14)

- **The vehicle's own AP.** The vehicle is a soldier of its own (`SOLDIER_VEHICLE`) with
  its own `bActionPoints`. `CalcActionPoints` (`Soldier_Control.cc`) gives the vehicles
  that drive in tactical (`IsDrivingVehicleBody`: both Hummers, the ice cream truck, the
  Eldorado, the jeep, the chopper and the player's four tanks) a fixed `AP_MAXIMUM` (25)
  each turn (driving plan, D14), whoever drives; other vehicle bodies (the helicopter)
  get the formula + 35. `CalcNewActionPoints` caps them at 25.
- **Driving.** `Points.cc`: 1 AP a tile on a road, 2 off it (set for the 25 AP).
  No breath for the vehicle: its breath fields hold its fuel.
- **Firing.** The tank's cannon (13 AP) and machine gun (6 a shot, 10 a burst), the
  Hummer's roof turret, and turning a turret (1 AP) are paid from the vehicle's 25 AP
  too (`docs/tank-cannon-firing-plan.md` G4, `docs/tank-machine-gun-plan.md` M4,
  `docs/hummer-turret-plan.md`). The tank's Gunner selects the tank to fire; his own AP
  are not used.
- **The crew's own AP.** Every crew member keeps his own pool (the formula: experience,
  agility, health, dexterity, wounds, breath, weight). Passengers who may shoot from
  inside (`IsSelectablePassenger`) fire with their own AP. The Driver of a car and the
  tank's Driver and Gunner select the vehicle instead of themselves, so their own AP stay
  unused (unused AP turn into breath at the turn's end, `UnusedAPsToBreath`).
- **Who drives.** Cars: the first seat (`SOLDIER_DRIVER`, `UpdateCarDriverFlags`).
  Hummers: the Driver seat (`HUMMER_DRIVER`). Tanks: the Driver role (`TANK_DRIVER`);
  moving needs the Commander and the Driver (`TankCanMove`).
- **AP are taken** by `DeductPoints` (`Points.cc`), with a few direct writes elsewhere
  (23 in all, none for vehicles but the cap above).
- **Save:** both pools are already saved; the change needs no new save data.

## 3. Is it possible?

Yes, for every vehicle that drives in tactical. The vehicle stays a soldier with its own
`bActionPoints`, but that number becomes a mirror of its driver's: set from the driver at
the points below, and every deduction from the vehicle taken from the driver too.

| Moment | Rule |
|---|---|
| Turn start | After all `CalcNewActionPoints`: vehicle AP = its driver's AP |
| Getting in as the driver / a change of driver | Vehicle AP = the new driver's current AP |
| Any AP taken from the vehicle (`DeductPoints`) | The same taken from the driver (driver AP = vehicle AP) |
| Getting out | The driver keeps his AP (already the same as the vehicle's) |
| No able driver aboard (none, dead, unconscious, asleep) | Vehicle AP = 0: it can't drive |

The driver's own AP formula then decides how far the vehicle drives: low agility, wounds,
tiredness or weight mean fewer tiles. A driver with 15 AP drives 15 road tiles, or 7 off
road.

## 4. Decisions

### D1 – who pays for firing the vehicle's weapons (cannon, MG, roof turret, turret turn)

- **A (recommended)** – the **Gunner's own AP**: he aims and fires, the Driver drives.
  The vehicle shows the driver's AP; the target cursor's AP and the check use the
  Gunner's. A tank can then drive the Driver's whole pool and still fire the Gunner's.
  More work (the firing path must take AP from another soldier): a stage of its own.
- B – the **Driver's** shared pool, as the vehicle's 25 AP today: driving and firing from
  one pool; the Gunner's AP stay unused.

### D2 – who is the driver

- **A (recommended)** – as today: cars the first seat (`SOLDIER_DRIVER`), Hummers the
  Driver seat, tanks the Driver role. No able driver: the vehicle has 0 AP.

### D3 – the tank's Commander

- **A (recommended)** – he is still needed to drive (`TankCanMove`), but only the
  Driver's AP are used.
- B – driving takes AP from both (the vehicle has the lower of the two pools).

### D4 – breath of the driver

- **A (recommended)** – driving costs the driver no breath, as now. He gets less breath
  back at the turn's end only because fewer of his AP are left unused.
- B – a small breath cost per tile, as for walking.

### D5 – AP cost of a tile

- **A (recommended)** – unchanged: 1 AP on a road, 2 off it. Tune in the game later.
- B – the costs in game.json (`vehicle_tile_ap`: road, off road), to tune without a build.

### D6 – which vehicles

- **A (recommended)** – every player vehicle that drives in tactical (`IsDrivingVehicleBody`:
  both Hummers, ice cream truck, Eldorado, jeep, chopper, four tanks). The helicopter and
  the enemy's tanks keep their own AP.

### D7 – the display

- **A (recommended)** – the vehicle's AP box shows the shared pool; the driver's own team
  panel slot shows the same number. Nothing new to draw.

### D8 – a switch

- **A (recommended)** – game.json `vehicle_ap_from_driver` true/false, so the old fixed
  25 AP can come back without a build.
- B – no switch.

## 5. Stages (with the recommended answers)

1. **Shared pool for driving** (D2-D8), and the Driver role name on the first seat of every
   other vehicle (D2 change): helper `VehicleDriver(vs)`; the sync at turn start
   (after all teams' `CalcNewActionPoints`), on getting in, on a change of driver
   (`UpdateCarDriverFlags`, `UpdateTankCrewFlags`, the Hummer seats), on getting out;
   `DeductPoints` on a player's driving vehicle takes the same from its driver; `CalcActionPoints`
   no longer gives the fixed 25 (with the switch on). Tests: the sync rules.
2. **Firing from the Gunner** (D1 A): the vehicle's shots, bursts and turret turns check and
   take the Gunner's AP; the cursor shows them.
3. **Docs**: this plan's status, `docs/vehicles-current-implementation.md`.

No save format change.

## 6. Checks in the game

- A driver with low agility or wounded: fewer AP in the vehicle's box, fewer tiles.
- Walk to the vehicle (spend AP), get in: the vehicle has only what is left.
- Drive part way, get out: the driver has only what is left.
- Change the driver: the vehicle's AP follow the new one.
- Tank: the Gunner fires with his AP after the Driver used all of his (D1 A).
