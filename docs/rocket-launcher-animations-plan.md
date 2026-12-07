# Rocket launchers in the hands: class animations

Status: COMPLETE 2026-12-07 on `Additional_Animations`: plan and tool work
on Remote Control, the game part (stage 2) on the PC, game-verified by the
user (stage 3), commit 28b030519. Decisions D1-D5 taken by the user
2026-12-07: all A.

## Goal

A merc with a rocket launcher in the hands (every weapon of internal type
`LAW`: ROCKET_LAUNCHER, RPG7, CARLGUSTAF_M3, JAVELIN and the ones to come)
shows the launcher while standing, walking, running, crouching, sneaking,
going prone and crawling, and in shallow water. For now the picture is the
launcher of the game's own LAW shot (`s_law.sti`) for all of them. The
shooting animations (`s_law`, the crouched LAW shot of
[additional-animations-plan.md](additional-animations-plan.md)) stay as
they are.

## Facts (analysis 2026-12-07)

- **Today the launcher is invisible outside the shot.**
  `DetermineSoldierAnimationSurface()` (`Animation_Control.cc`) treats a
  rocket launcher (`IsRocketLauncher()`: internal type `LAW`) like an empty
  hand: `gusNothingBreath` when standing, else
  `gubAnimSurfaceItemSubIndex` (the `s_n_*` files). Only the shot
  (`RGMROCKET`, `s_law.sti`) draws it.
- **The class files follow the weapon type.** `HandWeaponType()` returns
  `NOT_GUN` for rocket launchers, so no class file is ever looked up for
  them; `WeaponClassAnimationSurface(surface, type)` maps a base surface to
  the class file of that weapon type (`weapon-class-animations.json`,
  `WeaponClassAnimationModel`: type names PISTOL ... SHOTGUN, no `LAW`).
- **The rifle files hold a long gun the tool can replace.** The class files
  below are made from the rifle files (`s_r_*`) by `tools/weapon_redraw`
  with `weapons/law_example.png` (28 x 5, cut from `s_law` frame 8 facing
  right; the part hidden by the head and hands filled with the tube's
  greys).
- **Sneaking draws the rifle in black.** In some directions of `s_r_swat`
  the rifle held at the eyes is drawn in the outline index (203) only, with
  no greys; new tool option `--black-weapon` finds it.

## Class files made (tool, previews sent 2026-12-07)

| Base file | Animation | Options (all with `--weapon weapons/law_example.json --level 0 --steady 0`) |
|---|---|---|
| `s_r_std` | standing (breath) | |
| `s_r_walk` | walking | |
| `s_r_run` | running | |
| `s_r_c` | crouching | `--hair-holds --fill-gaps` |
| `s_r_swat` | sneaking | `--hair-holds --fill-gaps --black-weapon --hidden-weapon 1,7` |
| `s_r_prn` | going prone, crawling | `--hair-holds --fill-gaps` |
| `sw_r_std` | standing in water | |
| `sw_r_walk` | walking in water | |

`--level 0 --steady 0`: these are no aiming files, the launcher keeps the
rifle's angle. `--hidden-weapon 7` (added 2026-12-07): in `s_r_swat`
direction 7 (the back turned, the rifle at the eyes in front of the body,
mostly hidden by the head) 3 frames showed no launcher, 3 took greys of the
vest for it and the frames with only the rifle's tip put it above the head,
a flicker; now those frames get the launcher placed between the frames with
a whole rifle, moving with the head. Direction 1 the same way: the
rifle raised upright behind the head in the last frames and the first
(frame 0 showed no launcher, the others turned it every way); the frames
of a row are a loop, so the frames around are looked for across its end.
The prone shot frames of `s_r_prn`
(19-28) are never used with a launcher.

## Design

- **The type.** `WeaponClassAnimationModel` accepts the type name `LAW`
  (a new value `GUN_LAW`, internal to the class lookup; D2);
  `HandWeaponType()` returns it for a rocket launcher instead of `NOT_GUN`.
- **The surface.** For a rocket launcher `DetermineSoldierAnimationSurface()`
  first takes the rifle surface of the state (as for a two-handed gun) and
  looks up the class file of `LAW`; if the class has a file for it, that
  file is used, else the empty hand surfaces as today (D1, D3). The shot
  surfaces (`RGMROCKET` and the crouched LAW shot) are not touched.
- **Data.** A class `"LAW"` with `"weaponTypes": ["LAW"]` and the 8 files
  above in `weapon-class-animations.json`; the PNG files + masks in
  `Data/Anims/S_MERC`.

## Decisions

| | Question | Options | Decision |
|---|---|---|---|
| D1 | Which states show the launcher | **A** the 8 files above; every other state with a rifle file (side step, hurt, drunk, hit, raise...) keeps the empty hands; **B** all rifle states (more files first) | **A** (B later, file by file) |
| D2 | How the class finds rocket launchers | **A** the type name `LAW` (internal type of every rocket launcher) in `weaponTypes`; **B** a list of items per class | **A** (new launchers need no data change) |
| D3 | A state with no class file | **A** the empty hands as today; **B** the rifle file (the old rifle would show) | **A** |
| D4 | Pictures | **A** one picture (the LAW) for all launchers now, own pictures per launcher later (a class per item list then); **B** own pictures now | **A** |
| D5 | Bodies | **A** the regular male first, big male and female as data later; **B** all bodies now | **A** |

## Stages

### Stage 1 - tool (done 2026-12-07)

`weapons/law_example.png`, `--black-weapon` (black_weapons() in
`classfile.py`), unit test, README; previews of the 8 files.

### Stage 2 - game (done 2026-12-07)

`GUN_LAW` in the class model and its unit tests; `HandWeaponType()` and
`DetermineSoldierAnimationSurface()` (rifle surface + class file, else
empty hands); the `LAW` class entries; the files copied to the game data
(compare first, ask before overwriting); unit tests for the surface choice
(a launcher with and without a class file, the shot unchanged).

Done: `GUN_LAW` in `WeaponModels.h` (not a `ubWeaponType`), the type name
`LAW` in `WeaponClassAnimationModel` and in the schema of
`weapon-class-animations.json`; `DetermineSoldierAnimationSurface()` keeps
the two-handed gun file of the state (`usRifleSurface`: in water the rifle
water file, injured the rifle injured file) and gives a rocket launcher its
LAW class file, else the empty hands; unit test
`WeaponClassAnimations.rocketLauncher`.

### Stage 3 - game check by the user (done 2026-12-07)

Each launcher standing, walking, running, crouching, sneaking, going prone,
crawling, in water, all 8 directions; the shot standing and crouched
unchanged; a state with no file shows empty hands.

Each stage: build + unit tests, then game verification by the user before
commit. No save compatibility work (project rule).
