# Player's tank: hull and turret drawn as two layers — plan

> Since docs/four-tanks-plan.md stage 2 (2026-12-11) game.json `tank_layers`
> is gone: each tank's vehicles.json `"tank"` block says `"graphics":
> "layers"` or `"classic"`. Below, `tank_layers` true/false means that.

Status: **stages 0-5 done, stage 6 (final art) open; decisions T1-T9 decided (all A,
2026-12-07); T9 done 2026-12-08** (section 8) (written 2026-12-07 on branch
`Additional_Animations`, on the user's request). This is variant C of
[tank-rotating-hull-plan.md](tank-rotating-hull-plan.md) (D1), which the user had kept
for "a higher graphics level": a hull file and a turret file, 32 directions each, drawn
one on the other as one vehicle, the turret aiming on its own.

Until the final art is in the game this system is switched off: game.json
`"tank_layers": false` gives the classic one-piece tank, `true` these layers
([tank-classic-graphics-switch-plan.md](tank-classic-graphics-switch-plan.md)).

Related: [tank-rotating-hull-plan.md](tank-rotating-hull-plan.md) (the `TANK_PLAYER`
body, the footprint, the wreck), [tank-cannon-firing-plan.md](tank-cannon-firing-plan.md)
(firing, COMPLETE), [tank-firing-while-moving-plan.md](tank-firing-while-moving-plan.md)
(its F2 limits aiming to the hull's front because of variant A),
[tank-machine-gun-plan.md](tank-machine-gun-plan.md).

## 1. The question

Is it enough to draw a turret-only animation (32 directions) over a hull-only animation
(32 directions), so that the two read as one object, with two files of 32 frames?

**Yes for the picture, no for the work:** the game draws every soldier and vehicle as
one picture today, so the second layer, the turret's own direction and the firing that
waits for the turret need code. The art itself stays small (section 4).

## 2. What exists today (code reading 2026-12-07)

- **Drawing.** `RenderWorld.cc`, the `TILES_DYNAMIC_*MERCS` case: one surface
  (`GetSoldierAnimationSurface`) and one frame (`usAniFrame`) per soldier, blitted once,
  with the soldier's shade tables / RGBA shade, its Z level (a vehicle at
  `STRUCT_Z_LEVEL` of its row) and, for a multi-tile soldier, the Z strip blitter indexed
  by `OneCDirection(bDirection)`. 8 bit (STI) and RGBA (PNG) paths both exist.
- **Clicking.** `Soldier_Find.cc` tests the pixel under the cursor against that one frame
  (`CheckVideoObjectScreenCoordinateInData`).
- **Direction.** `bDirection` (8 world directions) and, for vehicles,
  `ubHiResDirection` (32). A vehicle turns through the 32 steps (`Soldier_Control.cc`,
  the vehicle branch of the turning code) and `bDirection` only changes on every fourth
  step. A 32 direction surface draws `ExtOneCDirection(ubHiResDirection)`.
- **The original art.** `TNK2_ROT.STI` already shows a turret turning on a hull that never
  moves, baked into one picture; the hull can't be cut out of it.
- **Firing.** A shot waits until `bDirection == bDesiredDirection` (`fTurningToShoot`),
  then plays `TANK_SHOOT` (`tnk2_sht.sti`, 8 directions x 8 frames) for the cannon; the
  machine gun keeps the standing picture (`Animation_Control.cc`). The L key turns the
  "turret", which today is the whole picture (1 AP).
- **Footprint.** `AddMercStructureInfoFromAnimSurface` (`WorldMan.cc`) takes the
  structure of `OneCDirection(bDirection)`: the hull's, 8 directions.
- **Save.** `LoadSaveSoldierType.cc` stores `ubHiResDirection`; `SAVE_GAME_VERSION` 118.

## 3. Design

- **Two surfaces for one body.** The `TANK_PLAYER` body of the rotating hull plan draws
  its hull surface as today and, when it has a turret surface, a second blit of the
  turret frame right after it, at the same screen point, with the same shade, the same
  Z level and the same flags (obscured, glow, fade, white flash). The turret always lies
  on the hull (it is above it), so drawing it second is always right; the turret file
  itself draws the barrel behind the turret where needed.
- **The turret's place.** Per hull direction, an offset (x, y) in pixels added to the
  turret frame's own offsets (T2): zero when the turret ring sits on the hull's point of
  rotation. A small JSON table next to the files.
- **The turret's direction.** A new field, the turret's world direction in 32 steps
  (T4), turned step by step like a vehicle's hull (with `TURRET_MOVE` / `TURRET_STOP`),
  kept when the hull turns (T6). Saved: a new game is needed (project rule, no
  compatibility code).
- **Firing.** For a tank with a turret layer, `fTurningToShoot` waits for the turret,
  not the hull: the hull may stand in any direction or (later) drive. The cannon's flash
  is an overlay drawn at the muzzle (T5); the machine gun fires from the turret too.
  The L key turns the turret only.
- **Clicking.** A pixel of the turret counts as the tank.
- **Unchanged.** The footprint (the hull's), the wreck (rotating hull plan, stage 4),
  enemy tanks (T7), the AI.

## 4. Art

| File | Frames | Notes |
|---|---|---|
| Hull, no turret | 32 | the 32 hull frames of the rotating hull plan, without the turret; order as `hummer2.sti` |
| Turret | 32 | the turret with its barrel, one frame per world direction in 32 steps, same order |
| Turret offsets | numbers | 32 (x, y), only if the ring is off the hull's rotation point (T2) |
| Muzzle flash | 32 x 4-8 (estimate) | overlay at the muzzle (T5); a muzzle point per turret direction, read off the turret frames |
| Wreck | 1, later 2 directions | as in the rotating hull plan |

Requirements: both files on the same anchor (the hull's point of rotation at the same
place in every frame); with T3 A also the same canvas size. STI or PNG (full colour),
as any animation (`docs/png-images.md`). Placeholders for the code stages can be made by
a script.

## 5. Decisions

| | Question | Options | Decided |
|---|---|---|---|
| T1 | Relation to the rotating hull plan | **A** that plan's stages 1, 2 and 4 (body, footprint, wreck) stay and come first; its stage 3 (hull art with the turret) and its 64 shot frames are replaced by this plan; **B** this plan stands alone | **A** |
| T2 | Turret position | **A** a table of 32 offsets (all zero allowed); **B** the ring always on the rotation point, no table | **A** |
| T3 | Canvas | **A** both files the same canvas size and anchor per direction (the redraw area and the click test stay simple); **B** any sizes, the code joins the two rectangles | **A** |
| T4 | Turret aim | **A** 32 directions: it turns to the step nearest the target and fires; **B** 8 directions like the hull | **A** |
| T5 | Shot art | **A** a flash overlay only, no recoil frames at first; **B** recoil frames in the turret file (32 x N) | **A** |
| T6 | Turret while the hull turns | **A** it keeps its world direction (it turns on the hull); **B** it turns with the hull | **A** |
| T7 | Enemy tanks | **A** unchanged (old files, old behaviour); **B** the same two layers | **A** |
| T8 | AP | **A** as today: the turret's turn 1 AP, the hull's turn part of driving | **A** |
| T9 | Firing while moving (other plan, F2) | **A** once this plan is done, F2 changes to "where the turret can turn"; **B** F2 stays | **A** |

## 6. Stages

Each stage: build + unit tests, then game verification by the user before commit. No
save compatibility work (project rule).

### Stage 0: before this plan

The rotating hull plan, stages 1 and 2: the `TANK_PLAYER` body and its footprint (T1).

### Stage 1: data and placeholders

- A turret surface for `TANK_PLAYER` (the animation surface table, 32 directions) and
  the offsets table (T2), loaded with checks (32 entries).
- Placeholder hull and turret files made by a script (e.g. a plain box and a box with a
  barrel), so the code stages need no final art.

### Stage 2: drawing the second layer

- `RenderWorld.cc`: after the hull, the turret frame (by the turret direction) with the
  same position, shade, Z and blitter choice, for both the 8 bit and the RGBA paths.
  The Z test must let the turret pass where the hull has just written its own Z (the
  same Z level: check the blitters' compare, "Inc" variants).
- The redraw area (background save) covers the turret (T3 A: the same rectangle).
- Check in the game: all 32 hull steps x several turret directions; walls, roofs,
  darkness, the enemy glow, the white flash of a hit.

### Stage 3: clicking

`Soldier_Find.cc`: the turret's pixels select the tank as the hull's do.

### Stage 4: the turret's direction

- New soldier field (turret direction, 32 steps), set from the hull at creation and on
  boarding; saved (`LoadSaveSoldierType.cc`; as done: in the spare byte after
  `ubHiResDirection`, no version change).
- Turning step by step with the turret sounds; it keeps its world direction while the
  hull turns (T6).
- The L key turns the turret only (1 AP, T8).

### Stage 5: firing from the turret

- `fTurningToShoot` waits for the turret for this body; the hull doesn't turn to fire.
- The cannon's flash overlay at the muzzle (T5), the machine gun from the turret.
- Test: all directions, the hull in another direction than the target, AP shown and
  taken, interrupts, out of shells, save and load.

### Stage 6: final art

The user's hull, turret and flash files replace the placeholders; the offsets table
filled in; drift checked while the hull and the turret turn together.

So far (2026-12-08): the turret cut out of the original `TNK2_ROT.STI`
(`extract_turret.py`), its flashes and machine gun muzzle made from it
(`turret_flashes.py`), and a trial hull in 32 directions (`hull_3d.py`: the hull cut
out of `TNK2_ROT.STI` projected onto a box), all in `tools/tank_placeholders`. They
work in the game; for the final quality a real 3D model of the tank is to be rendered
in 32 directions (user, 2026-12-08).

## 7. Risks

| Risk | Where it shows | Answer |
|---|---|---|
| The turret's Z rejected by the hull's | the turret vanishes in parts | stage 2: pick the blitter or Z level so equal Z passes; test on every direction |
| Redraw trails | bits of the barrel left behind while turning | T3 A, one rectangle for both |
| The two layers drift apart | the turret "swims" on the hull | one anchor in both files, the offsets table; stage 6 check |
| Every place that reads the soldier's one surface | a hit flash, fade or highlight missing on the turret | stage 2 goes through the same flags for both blits |
| A save format change | old saves | project rule: new game |
| Work size | code in rendering, turning, firing | stages kept apart; variant A remains possible if this is stopped |

## 8. Progress

| Stage | Commit | Notes |
|---|---|---|
| 0 | 886cd9f28, 9a4a0d2de | `TANK_PLAYER` body; footprint `TNK3_ROT.JSD` (`tools/structure_jsd`) |
| 1 | 07d9ed307 | turret surface, offsets file, placeholders (`tools/tank_placeholders`) |
| 2 | baec2e41f | `RenderTankTurret()`: turret Z = hull Z + 1 (the obscured blitter compares strictly) |
| 3 | c7838a329 | `OnTankTurret()` |
| 4 | 4d95adc83 | `ubTurretDirection`, `TurnTankTurret()`, the L key |
| 5 | e1bf6983d | the shot waits for the turret, the hull doesn't turn; flashes `<turret>_fla.sti` / `_mgf.sti`, machine gun muzzle `<turret>.muzzle.json` |
| 6 | 65da04ee4, 560d1ccfb | turret from `TNK2_ROT.STI`, trial 3D hull; the real 3D model open |
| T9 | (this change) | `docs/tank-firing-while-moving-plan.md`: F2 all around, F3 no limit, F4 the turret's flash, G1-G3 |
