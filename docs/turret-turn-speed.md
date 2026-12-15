# Turret turn speed

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **done, game-verified**.

## Before

A tank's or the Hummer's turret (`HasOwnTurretDirection()`) turned one step,
1/32 of a turn (11.25 degrees), each tick of the vehicle's animation
(`TurnTankTurret()` from the overhead loop). So its pace was the vehicle's
animation's: standing, 2 x the breath (a vehicle's breath bar is its fuel)
+ (100 - its condition) ms, at least 40 ms: about 200 ms a step with a full
tank, 40 ms with an empty one; while driving, the drive's tempo.

## Now

Each turret has its own pace, in ms a step:

- vehicles.json `"turretStepMs"` (0-2000), the vehicle's own;
- else game.json `"vehicle_turret_step_ms"` (0-2000, default 200: half a
  turn in 3.2 s, as before with a full tank);
- 0 in both: the old way, a step each animation tick.

Values chosen by the user (2026-12-12): the default 200 ms (the classic
tank, tank 4, the enemy tanks), the M1A2 120 ms (half a turn in 1.9 s),
the Hummer's roof turret 80 ms (1.3 s). Then tuned: the M1A2 75 ms (1.2 s,
the user's own value), the T-55 240 ms (3.8 s).

## Code

- `TankTurretStepMs()` (Soldier_Control.cc): the vehicle's own value, else
  the game.json one.
- `TurnTankTurretOnItsOwn()`: called every overhead pass for each soldier
  (Overhead.cc, before the animation's timer), steps the turret when its
  time has passed (`GetJA2Clock()`, per soldier, not saved); the old call in
  the animation tick runs only when the pace is 0.
- Everything that waits for the turret (the shot standing,
  `fTurningToShoot`; the shot on the move, `HandleTankShotOnTheMove()`)
  compares the turret's direction with the wanted one, so it simply waits
  less or more.
