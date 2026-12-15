# SMG drawn into the empty-hand animations

Status: plan written 2026-12-08 (user on Remote Control), decisions D1-D5 all A
(user, 2026-12-08). Stage 1 (tool) done 2026-12-08 at the PC, with the hand
points file (decision D6 below); stage 2 files made and reviewed; stage 3
installed, game check pending. Branch: `Additional_Animations`.

## Goal

A character holding a one-handed SMG shows it in every pose, not only when
aiming: crouching at rest, kneeling down and up, walking, running and sneaking.
Today the SMG is seen only in the shooting files (and, after the files of
2026-12-08, standing at rest).

## Facts (analysis 2026-12-08)

- **A one-handed gun uses the empty-hand files** (`gubAnimSurfaceItemSubIndex`,
  `Animation_Control.cc`), the same files as a character with nothing in the
  hands:

| State | File (`s_merc` / `m_merc` / `f_merc`) | Frames per direction | Gun in the original |
|---|---|---|---|
| STANDING | `s_p_brth` / `m_p_brth` / `f_p_brth` | 8 | yes, the pistol in the hand |
| KNEEL_DOWN, CROUCHING, KNEEL_UP | `s_n_crch` / `m_n_crch` / `f_n_crch` | 15 | no |
| WALKING | `s_n_walk` / `m_n_walk` / `f_n_walk` | 12 | no |
| RUNNING | `s_n_run` / `m_n_run` / `f_n_run` | 12 | no |
| SWATTING, START_SWAT, END_SWAT | `s_n_swat` / `m_n_swat` / `f_n_swat` | 22 | no |

- Two-handed SMGs use the rifle files (A10 of `docs/weapon-class-animations-plan.md`);
  this plan does not touch them.
- The class mapping (`weapon-class-animations.json`) replaces a base file by
  its path while a gun of the class is in the hand, so an SMG entry for
  `s_n_walk.sti` changes nothing for a character with empty hands or a pistol.
- **The tool can only replace a gun it sees** (`tools/weapon_redraw/make_class_file.py`):
  it finds the grey gun pixels at the hand, erases them and draws the new
  weapon along their axis. In the empty-hand files there is no gun: a trial on
  `s_n_crch` took grey pixels near the boots for a gun and drew the SMG at the
  feet. A new way of placing the weapon is needed.
- `s_p_brth` (standing at rest) already shows where and at what angle the
  pistol is held at rest in each of the 8 directions, and whether it is in
  front of the body or behind it. The SMG class file of it was made 2026-12-08.

## Design

A new mode of the tool, `--add-weapon REFERENCE`: the weapon is added to frames
that have none, with no gun search and nothing erased.

1. **Reference per row** (from REFERENCE, e.g. `s_merc/s_p_brth.sti`, the gun
   found there as today): per direction the grip point relative to the
   gun hand, the gun's angle and length, and whether it lies in front of the
   body or behind it (the gun hidden by body pixels in the reference).
2. **The gun hand in each frame**: the skin groups of the frame (connected skin
   pixels, without the face: the group touching the hair). The first frame of a
   row takes the group nearest to the reference's grip point (both from the
   anchor); every next frame the group nearest to the previous frame's hand
   (the hand followed through the row, the row a loop for walk/run). The
   grip point is the group's point farthest from the shoulder (the hand's end).
3. **Placing the weapon**: at the grip point, with the angle of the reference row
   (D3), drawn like today (same weapon picture, `--level` does not apply, no
   muzzle file needed: these files never fire).
4. **Behind the body**: in rows where the reference has the gun behind the body,
   the weapon is drawn only on empty or shadow pixels (the body covers it).
5. **No hand found** (the hand hidden behind the body): the frame gets a weapon
   placed between its neighbours' (as `--fill-gaps`), drawn behind the body.
6. Manual corrections: an optional JSON `{"row": {"frame": [dx, dy, angle]}}`
   for frames that need a nudge after review.

## Decisions

- **D1 - which files.** A (recommended): crouch, walk, run and sneak, 4 files x 3
  bodies = 12 files. B: crouch only, 3 files.
- **D2 - gun angle.** A (recommended): the reference row's angle, steady
  through the row (the gun held still, the hand moving it). B: the angle follows
  the forearm (the gun swings with the arm when walking or running).
- **D3 - hand hidden behind the body.** A (recommended): the weapon placed
  between the neighbouring frames' and drawn behind the body (the parts out of the
  body's outline show). B: no weapon in those frames.
- **D4 - pistols.** A (recommended): only the SMG class now; pistols stay as in
  the original. B: later the same for a new PISTOL class (its own picture).
- **D5 - review.** A (recommended): previews of each file to the chat (direction
  sheet + animation), game check at the PC; corrections via the JSON of design
  step 6. B: game check only.

- **D6 - wrong hands (after the first trial, 2026-12-08).** The search alone found the
  hand in running and walking, but lost it in crouching and sneaking (arms and
  body merged: s_n_swat 83 of 176 frames without a weapon). A (chosen): the tool
  writes the hand points of every frame to a file with a picture sheet; wrong
  frames are corrected there and the tool run again with `--hands`. B: more
  search rules.

## Stages

### Stage 1 - tool (at the PC)

`--add-weapon REFERENCE` in `make_class_file.py` and `classfile.py`: reference
per row, the hand followed per frame, placing, behind the body, gaps,
corrections JSON; tests in `tools/weapon_redraw/tests`; README section.

### Stage 2 - files

For each body (`s_merc`, `m_merc`, `f_merc`) and each file of D1:

```
python -I -B make_class_file.py --anim s_merc/s_n_walk.sti --weapon weapons/smg_example.json \
    --add-weapon s_merc/s_p_brth.sti --class SMG
```

Previews to the chat, corrections, then the files to `Data/Anims/<BODY>`.

Made 2026-12-08 with `tools/weapon_redraw/hands/make_smg.sh` into
`tools/weapon_redraw/out/smg_add` (12 files `anims/<body>/<x>_n_crch_smg.png`,
`_n_walk_smg`, `_n_run_smg`, `_n_swat_smg`).

- **Search improved after the first trial.** The hand is an arm's end measured along the skin from the head. The face is no longer dropped, because a sleeveless arm joins it.
- **Reference.** Every body uses the `s_merc` reference, because the `m`/`f` `p_brth` searches took the belt.
- **Hand hidden.** A hand hidden for more than 3 frames shows no weapon (the far arm behind the body).
- **Review and corrections.** The result sheets of all 12 files were reviewed. Corrected in `hands/`:
  - `s_n_walk` row 2 frames 4-9 (the gun at the head) -> no weapon;
  - `m_n_swat` row 6 frames 9-21 and `f_n_swat` row 6 frames 1-19 (the gun on the back) -> no weapon.

### Stage 3 - game

SMG class entries in `assets/externalized/weapon-class-animations.json` for
the new files, together with the class files made 2026-12-08 and not yet
installed:

- shooting files: `m_n_shot`, `m_n_c_ai`, `m_n_prne`, `m_p_shlo`, `mw_n_sht`
  and the same 5 for `f_merc` (`f_n_shot`, `f_n_c_ai`, `f_n_prne`, `f_p_shlo`,
  `fw_n_sht`);
- standing at rest: `s_p_brth`, `m_p_brth`, `f_p_brth`.

The user checks in the game with an SMG in the hand: stand, kneel, crouch, walk,
run, sneak, in all 8 directions, for each body. Commit after the check.
