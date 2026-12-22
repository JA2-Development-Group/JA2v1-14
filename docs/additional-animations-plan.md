# Additional animations plan (branch `Additional_Animations`)

Status: decisions D1-D7 made by the user 2026-12-06; stages 1-2 game-verified
and committed (5c267c4c4), stage 3 committed (2d3dc51e9), stage 4
game-verified and committed - COMPLETE; stage 5 (prone throw, 2026-12-10)
game-verified and committed, switched off for now (game.json "prone_throw").

## Goal

Three actions that today force a fixed body position get new positions, using
the new animations from `E:\ToBeMerged\Animations`:

| Action | Today | New |
|---|---|---|
| Throwing (grenades, items, knives excluded) | standing only (`THROW_ITEM` / `LOB_ITEM`) | also crouched |
| Firing a rocket launcher (LAW etc.) | standing only (`SHOOT_ROCKET`) | also crouched |
| First aid in tactical | crouched only (`START_AID` / `GIVING_AID` / `END_AID`) | also prone |

## The new graphics

All files: 8 directions, indexed STI with aux data, same layout as the originals.

| File (F_/M_/S_ MERC) | Frames per direction | Original counterpart |
|---|---|---|
| `*_CR_THR.sti` crouched throw | 14 | `*_THROW` / `*_LOB`: 14 |
| `*_LAW_CR.sti` crouched rocket | 20 | `*_LAW`: 20 (rocket leaves after frame 12, as in the original) |
| `*_PRN_MED.sti` prone first aid | 7 | `*_MEDIC`: 8 |

Body types: `S_` files for REGMALE and STOCKYMALE, `M_` for BIGMALE, `F_` for
REGFEMALE (as the existing medic/throw/LAW surfaces). The files go to
`Data/Anims/{S,M,F}_MERC/` (user copies them; release data per the Release1
copy rule).

## Decisions

- **D1** A prone merc throws from the crouched position (gets up to crouch, not to stand).
- **D2** A prone merc fires a rocket launcher from the crouched position.
- **D3** A standing merc giving first aid still crouches (as now); only a prone merc uses the prone animation.
- **D4** Everything applies to enemies and militia (AI) too.
- **D5** AP: the only change is that no stand-up cost is charged when the action is done crouched / prone (prone -> crouch is charged as a normal stance change).
- **D6** In water the current (standing water) throw animation stays.
- **D7** The throw start height is NOT changed: the trajectory and chance to hit stay as for a standing throw (`GET_SOLDIER_THROW_HEIGHT`).

## Implementation stages

### Stage 1 — animation states, surfaces, scripts

- New animation states at the end of the enum in `Animation_Control.h`:
  `CROUCH_THROW_ITEM`, `CROUCH_SHOOT_ROCKET`, `START_AID_PRONE`,
  `GIVING_AID_PRONE`, `END_AID_PRONE` (5 states; 314 used of `MAX_ANIMATIONS`
  320 — fits; if not, raise the limit and read only the file's part of
  `ja2bin.dat`).
- `gAnimControl` rows: copies of `THROW_ITEM` / `SHOOT_ROCKET` / the aid states
  with heights `ANIM_CROUCH` / `ANIM_PRONE`.
- New surfaces in `Animation_Data.cc` (9 files) and their
  `gubAnimSurfaceIndex` entries per body type.
- Scripts built in code (like `BuildDualBurstScripts`), from the originals in
  `ja2bin.dat`:
  - crouched throw: the `THROW_ITEM` script (frames 1-14, release code 460 after frame 9);
  - crouched rocket: the `SHOOT_ROCKET` script unchanged (frames 1-20);
  - prone aid: start 1-3, loop on frames 3-7 ending with the `GIVING_AID` loop
    code, end 3..1 with the `END_AID` codes (the 8-frame scripts shifted to 7 frames).
- Unit test: the new scripts end correctly and use no frame beyond the file.

Done: `BuildAdditionalScripts()` and `IsAdditionalAnimation()` in
`Animation_Control.cc`, surfaces `RGM/BGM/RGF` + `CROUCHTHROW` /
`CROUCHROCKET` / `PRONEMEDIC`, unit test `AnimationControl.additionalScripts`.
States 314-318 are above 299, which the script jump codes (600-999) cannot
reach, so START_AID_PRONE goes on to GIVING_AID_PRONE with the new code
`ANI_CODE_GOTO_GIVING_AID_PRONE` (414, `Soldier_Ani.cc`). The crouched throw
ends with 499 (stationary of its height) instead of THROW_ITEM's 601.

### Stage 2 — throwing from crouch (D1, D4, D5, D6)

- `HandleSoldierThrowItem` (`Handle_Items.cc`): crouched -> `CROUCH_THROW_ITEM`;
  prone -> crouch, then `CROUCH_THROW_ITEM`; in water the current animation.
  Lob and throw share the crouched animation.
- `MinAPsToThrow` (`Points.cc`): stance cost to crouch instead of to stand for a
  crouched/prone merc.
- Attack-busy and got-hit handling (`EVENT_SoldierGotHit`, `Handle_UI.cc`
  throw-in-progress check) include the new state.
- AI goes through the same code, so enemies and militia throw crouched too.

Done: `ThrowHeight()` (`Handle_Items.cc`) decides the height (crouched /
prone, not in water, body type with the graphics -> ANIM_CROUCH);
`HandleSoldierThrowItem` turns a crouched merc and throws, a prone one goes
to crouch through the automatic stance change; `MinAPsToThrow` charges the
stance change to `ThrowHeight()`; `EVENT_SoldierGotHit` and
`SelectedGuyInBusyAnimation` know `CROUCH_THROW_ITEM`; unit test
`WeaponsTest.CrouchedThrow`.

### Stage 3 — rocket launcher from crouch (D2, D4, D5)

- `SelectFireAnimation` (`Soldier_Control.cc`): rocket launcher with
  crouched height -> `CROUCH_SHOOT_ROCKET`; prone -> crouch first.
- `MinAPsToShootOrStab` (`Points.cc`): stance cost to crouch instead of stand.
- Got-hit / attack-busy handling as for `SHOOT_ROCKET`.
- The rocket's start height follows the merc's stance as for other shots (check
  in `LOS.cc` while implementing).

Done: `RocketLauncherHeight()` (`Handle_Items.cc`; crouched / prone and a
body type with the graphics -> ANIM_CROUCH); `SelectFireAnimation` returns
`CROUCH_SHOOT_ROCKET` then, a prone merc gets up to crouch through the
automatic stance change; `MinAPsToShootOrStab` charges the rocket
launcher's stance change to `RocketLauncherHeight()` (the throwing knife
still stands up); `EVENT_SoldierGotHit` knows the new state. The rocket
leaves from the shooter's height like any bullet (`LOS.cc` unchanged). Unit
test `WeaponsTest.CrouchedRocketLauncher`.

### Stage 4 — prone first aid (D3)

- Giving first aid (`Soldier_Control.cc`, start aid): prone -> `START_AID_PRONE`,
  otherwise as now (crouch).
- Every place that checks `START_AID` / `GIVING_AID` / `END_AID`
  (`Auto_Bandage.cc`, `Overhead.cc`, AP deduction, cancel services, end of aid)
  accepts the prone states too (a helper `IsGivingAidAnimation`).

Done: `AidAnimation()` (`Soldier_Control.cc`) gives the prone variant of
START_AID / GIVING_AID / END_AID for a prone merc of a body type with the
graphics; used when the aid starts, when it goes on to its loop
(`SoldierGotoStationaryStance`) and at both ends of it (giver and receiver
cancel); `IsGivingAidAnimation()` in `Overhead.cc` (`HandlePlayerServices`,
the healing itself), `Auto_Bandage.cc` and the UI unlock; `START_AID_PRONE`
pays `AP_START_FIRST_AID` as START_AID. Unit test `WeaponsTest.ProneFirstAid`.

Fix after the game test: a stationary prone merc gets up to crouch to turn
(`EVENT_InternalSetSoldierDesiredDirection`), so a prone medic next to the
patient who did not face him yet gave the crouched first aid (one crawling in
turns at once and stayed prone). `EVENT_SoldierBeginFirstAid` now chooses the
animation before the turn and turns a prone medic lying down, paying
`AP_LOOK_PRONE` as any stationary prone turn (user's decision).

Each stage: build + unit tests, then game verification by the user before commit.

## Stage 5 — throwing from the prone position (user's request 2026-12-10)

The user asked for a prone throw animation for S_MERC, made in Blender from
their 3D model of the S_MERC sprite (`E:\ToBeMerged\Animations\S_MERC`):

- `sprite_smerc_stand.blend` is a static mesh; it got a 19 bone armature with
  automatic weights (`sprite_smerc_rigged.blend`) and its colour zones split by
  the texture (`sprite_smerc_rigged_zones.blend`: hair, skin incl. the magenta
  sleeves, vest, pants; boots and belt keep their colours);
- 14 frames posed by key poses (rest = the prone breathing frame 21 of
  `S_N_PRNE`, rise on the left elbow and wind-up, right arm over the head,
  release after frame 9, back to rest), rendered in the game's camera in 8
  directions (file row = render direction + 1) with a shadow from the mesh
  flattened along the light;
- packed as `anims/s_merc/s_pr_thr.png` + `.mask.png` + `.png.json` (full
  colour, the four zones in the character ranges of the colour mask, their
  shades matched by rank to the original crouched throw). The scripts are in
  `E:\ToBeMerged\Animations\S_MERC\prone_throw\scripts`.

This changes D1 for the body types with the graphics: a prone regular or
stocky male throws lying down (state `PRONE_THROW_ITEM`, surface
`RGMPRONETHROW`, script as `CROUCH_THROW_ITEM` going back to prone).
`ThrowHeight()` gives `ANIM_PRONE` for them (no stance change AP); the turn
to the target is done lying down (its AP are already in `MinAPsToThrow()`).
The big male and the female (no prone throw graphics yet) still get up to
crouch. The item starts at the standing throw height as every throw.

Game-verified by the user 2026-12-11 and committed (74f12de0e). Then, at the
user's request, switched off for now without removing anything: game.json
`"prone_throw": false` (default false) makes `ThrowHeight()` give the crouched
throw again; `"prone_throw": true` brings the prone throw back (no new game
needed). The state, the surface, the script and the graphics stay.

## After the plan: the medic stays in position after first aid

User's decision 2026-12-06: after first aid ends (END_AID / END_AID_PRONE),
the medic stays in the position he gave it in (crouched or prone), also in
real time in a cleared sector, where the original game stood him up (script
code 768: stand up when `NumCapableEnemyInSector() == 0`). Code 768 (used only
by END_AID and END_AID_PRONE) now does nothing. With enemies in the sector
(real time or turn-based) nothing changes: he stayed already. The end of auto
bandage (everyone stands up, `Auto_Bandage.cc`) is unchanged.
