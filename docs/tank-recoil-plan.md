# Tank recoil on the layered tank

Status: plan written 2026-12-08 (user on Remote Control, no code changes yet);
decision R1 = A (the user, 2026-12-08). Branch: `Additional_Animations`.
Follows [tank-hull-and-turret-layers-plan.md](tank-hull-and-turret-layers-plan.md)
and [tank-flash-frame-durations-plan.md](tank-flash-frame-durations-plan.md).

## Goal

The player's two-layer tank (hull, turret, flash) shows a cannon recoil
again: the whole tank jerks back, away from the barrel, and returns; and
optionally the barrel itself recoils in drawn frames. No complete tank
animations for all combinations of hull direction, turret direction and shot.

## Facts (analysis 2026-12-08)

- **The original recoil moves the tank's real position.** `TANK_SHOOT`
  (`animation-scripts.json`):
  1. frame 1;
  2. 7 x `PRONE_UP_MOVE_FORWARD` (code 413);
  3. frame 2;
  4. 7 x `PRONE_DOWN_MOVE_BACK` (code 412);
  5. frames 3-6.

  Code 413 calls `MoveMercFacingDirection(s, TRUE, 0.2)`: 0.2 units *backwards*, despite its name (`Soldier_Ani.cc`). Code 412 moves 0.2 units forwards. The tank therefore moves 1.4 units back (a tile is 10), about 3 px on the screen, then returns, along the hull's 8-way `bDirection`.
- **The shot STIs do not move the hull.** `tnk2_sht.sti`, `tank_sht.sti`: 8
  directions x 8 frames. In every frame the hull lies where it lies at rest
  (best alignment 0, 0; 92-98 % of the pixels equal). The differences are local:
  - frames 1-2: the barrel shorter (recoiled), a little shading on the hull;
  - frames 0-5: flash and smoke at the muzzle;
  - frame 7: a wisp of smoke.

  Frame sizes and offsets change only because the canvas grows to hold the flash.
- **The layered tank has no recoil now.**
  - Codes 412/413 skip a tank with a turret layer: its hull does not face the shot.
  - `DetermineSoldierAnimationSurface()` gives it the standing surface for `TANK_SHOOT` / `TANK_BURST`.
  - The flash layer (`<turret>_fla`) is all there is.

## Decision

| | Question | Options | Decision |
|---|---|---|---|
| R1 | Recoil on the layers | **A** the whole tank (hull, turret, flash) drawn shifted away from the barrel for a moment, plus optional recoil frames of the turret (the barrel); **B** the turret alone shifted, plus optional frames; **C** frames only | **A** |

## Design

- **Render offset, not a move.** After a cannon shot (`StartTankTurretFlash`,
  cannon only, not the machine gun) `RenderWorld.cc` draws the hull, the
  turret and the flash shifted by `recoil(t)` pixels opposite to the turret's
  screen direction (32 directions, the same unit vector as
  `turret_flashes.py`'s `screen_dir`). The tank's position, tile, LOS and
  bullets are not touched; the bullet's start (`Bullets.cc`, the muzzle
  point) stays where the barrel is at rest (the shot leaves before the
  recoil).
- **Profile.** `recoil(t)`: 0 -> `distance` px in `back` ms (eased out), held
  `hold` ms, back to 0 in `return` ms (eased in-out). Values in `game.json`:
  `"tank_recoil": { "distance": 3, "back": 60, "hold": 40, "return": 300 }`;
  `distance` 0 turns it off. Fractions of a pixel are rounded per frame.
- **Dirty rectangles and z.**
  - The shifted frames register their own background rectangles.
  - While the recoil lasts the tank's area is redrawn, as for the flash.
  - The z level and z-strips are those of the unshifted tank; a few pixels change nothing visible.
- **Optional barrel frames.**
  - `<turret>_rcl.sti` (or a PNG next to it) is the turret with the barrel recoiling, 32 directions x N frames, on the turret's canvas or cropped with offsets.
  - Frame durations come from its `png.json` (as the flash, [tank-flash-frame-durations-plan.md](tank-flash-frame-durations-plan.md)); 40 ms by default.
  - While its frames last it is drawn instead of the turret, then the turret again.
  - No file: the normal turret.
- **Old tanks** (`TANK_NW`, `TANK_NE`, the player's tank without a turret
  layer) keep the original recoil (codes 412/413 and the shot STIs).
- Firing while moving ([tank-firing-while-moving-plan.md](tank-firing-while-moving-plan.md))
  uses the same offset over the moving tank.

## Stages

1. **Code** (at the PC):
   - `TankRecoilOffset(s, dx, dy)` (time since the cannon shot, turret frame, game.json profile; unit tests: before, peak, during the return, after, machine gun none, distance 0);
   - `RenderWorld.cc`: hull, turret and flash shifted, dirty rectangles;
   - the `game.json` entry and its schema;
   - build + tests, game check by the user (each turret direction, the hull standing in other directions), commit.
2. **Barrel frames** (at the PC, after stage 1):
   - loading `<turret>_rcl` (32 x N), drawn instead of the turret while its frames last, unit tests;
   - `tools/tank_placeholders` can make trial frames (the barrel shortened in each direction) until the user's art exists;
   - game check, commit.
3. **Docs**: README of `tools/tank_placeholders`, the layers plan's progress table.

## Stage 1 done (2026-12-08)

- `TankRecoilDistance(ms, distance, back, hold, return)` and
  `TankRecoilScreenOffset(hires_direction, distance, dx, dy)`
  (`Animation_Data.cc`, unit test `AnimationData.TankRecoil`): the profile
  (eased out, held, eased in and out) and the screen way of the barrel
  (`turret_flashes.py`'s `screen_dir`), the offset pointing away from it,
  rounded to whole pixels.
- `TankRecoilOffset(s, dx, dy)` (`Soldier_Control.cc`): the cannon's shot
  time (`StartTankTurretFlash`, kind cannon; the machine gun has none) and
  `ubTurretDirection`.
- `RenderWorld.cc`: the offset is added to the tank's screen position right
  after its turret and flash are chosen, so the hull, the turret, the flash
  and the dirty rectangles move together; Z level and z-strips stay the
  unshifted tank's. The tank is redrawn every frame of the screen.
- game.json `"tank_recoil": { "distance": 3, "back": 60, "hold": 40,
  "return": 300 }` (distance 0-20, 0 = off; without the entry the recoil is
  off) and its schema entry.

## Stage 2 done (2026-12-08)

- `<turret>_rcl.sti` (or a PNG next to it): `TurretRecoilFileName()`, loaded
  with the turret like the flashes (32 x N, the turret's z-strips),
  `GetTankTurretRecoil()`.
- `RenderWorld.cc`: after a cannon shot (not the machine gun) its frame of
  the turret's direction is drawn instead of the turret while its frames
  last: `TankTurretFlashFrame()` with the frame durations of a PNG, else
  `TURRET_RECOIL_MS` (40) each; then the turret again. The flash and the
  whole-tank offset of stage 1 stay as they are.
- Trial frames: `tools/tank_placeholders/turret_recoil.py TURRET.STI OUT_DIR
  [--preview PNG]` moves the barrel back by 4, 3, 2, 1 px (32 x 4 frames on
  the turret's canvas); `tnk3_tur_rcl.sti` installed in the game data.

## Lift and bounce (2026-12-12, docs/m1a2-abrams-pipeline-plan.md stage G2)

- `tank_recoil` `"lift"` (0-20 px, default 0): the picture also goes up by
  lift x the recoil's share; `"bounce"` (0-100 %, default 0): after the
  return the tank goes past its place toward the barrel by bounce % of the
  recoil and back in `return` / 2 ms (a half sine).
- `TankRecoilShare()` (one curve, unit test `AnimationData.TankRecoilBounce`),
  `TankRecoilDistance()` = distance x share, `TankRecoilOffset()` adds the
  lift. Both fields 0: the recoil as before.

