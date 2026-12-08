# Dual burst: both guns firing at the same moment

Status: plan written 2026-12-07 on `Additional_Animations`, on the user's
request (graphics variant A chosen: extra frames in the class file). Updated
2026-12-07: machine pistols too (D1), mixed guns keep taking turns (D6 A);
decisions D1-D8 taken by the user (D1 and D6 as below, the others as
recommended). Stage 1 (tool) done on Remote Control (b91d086c0); stage 2
(game) done and game-verified by the user 2026-12-07 (6b067ac69): two SMGs
and two machine pistols fire in pairs standing and in water. Stage 3: the
crouched and prone files of the regular male and the docs done 2026-12-07;
big male and female (D8) done and game-verified 2026-12-07 (efc017034); plan COMPLETE.

## Goal

A burst with two one-handed SMGs, or with two machine pistols (weapon type
`M_PISTOL`) (`DUAL_BURST_*`, [dual-burst-plan.md](dual-burst-plan.md)), looks
like both guns firing at once: both muzzles flash in the same frames and the
bullets leave both muzzles, instead of the right gun and the left gun taking
turns. Machine pistols keep today's pistol graphics. Two ordinary pistols, a
mixed pair (an SMG and a machine pistol), and all single dual shots stay as
they are today.

## Facts (analysis 2026-12-07)

- **The flash is part of the graphics.** In the dual files (`s_dblsht` and
  the others, 25 frames per direction) script frames 17-18 are the right-hand
  shot with its flash at the right muzzle, 21-22 the left-hand shot with its
  flash at the left muzzle. No frame shows both flashes. The animation code
  `MUZZLE_FLASH` (441) only lights the ground (`LightSpriteCreate`), it draws
  no flash.
- **The scripts fire one hand per block.** `animation-scripts.json`:

  ```
  "DUAL_BURST_STAND": [ATTACKER_BUSY, DUAL_BURST_NEXT_HAND,
     ATTACK_FIRST_HAND, MUZZLE_FLASH, BURST_CHECK, FIRE, 17, 18, SHOT_END,
     DUAL_BURST_NEXT_HAND,
     ATTACK_SECOND_HAND, MUZZLE_FLASH, BURST_CHECK, FIRE, 21, 22, SHOT_END,
     DUAL_BURST_NEXT_HAND, BURST_END, ATTACKER_FREE, JAM_CHECK, goto AIM_DUAL_STAND]
  ```

  (crouch the same, prone with frames 6-7 / 10-11).
  `ANI_CODE_DUAL_BURST_NEXT_HAND` (488) runs `NextDualBurstBlock()`
  (`Soldier_Ani.cc`): the hands take turns; a hand that has fired its length
  (`ubDualBurstShots` / `ubDualBurstLength`), jammed or is empty gives its
  turn to the other; `DUAL_BURST_FIRST_HAND_BLOCK` 2, `DUAL_BURST_BLOCK_SIZE` 8
  (`Animation_Control.h`), checked by the unit tests in
  `Animation_Control.cc`.
- **A shot is an event.** `FIRE` (430) queues `EV_S_FIREWEAPON`
  (`AddGameEvent(..., 0)`); `FireWeapon()` reads `ubAttackingHand` when the
  event runs, after the script stops at the next frame. Two `FIRE` codes with
  no frame between them would both fire the hand set last: the two shots of a
  pair need at least one frame between them.
- **Class files must match their base file.** `WeaponClassFileUsable()`
  (`Animation_Data.cc`) rejects a class file whose frame count or frames per
  direction differ from the base file's.
- **Bullets from the muzzle.** `<name>.muzzle.json` has one point per frame
  ([bullet-muzzle-start-plan.md](bullet-muzzle-start-plan.md));
  `SetBulletMuzzle()` takes the point of the frame shown when `FIRE` runs
  (`usAniFrame`).
- **The class follows the main hand.** `WeaponClassAnimationSurface(surface,
  HandWeaponType(soldier))` picks the class file by the weapon type of the gun
  in `HANDPOS`; the second gun is drawn the same way. Class entries take any
  weapon type, `M_PISTOL` included (`WeaponClassAnimationModel.cc`).
- **The SMG class file of the dual shot** (`s_dblsht_smg`, stage 4 of
  [weapon-class-animations-plan.md](weapon-class-animations-plan.md)) is being
  made by `tools/weapon_redraw` (`--two`); it is not in the game yet.

## Design (graphics variant A)

- **New frames.** The SMG class file of each dual file gets 2 extra frames per
  direction after the base frames (25 -> 27; prone 12 -> 14): the "pair"
  frames, both SMGs drawn as in the right-hand firing frame, a flash at each
  muzzle. The tool makes them (below).
- **Loading.** `WeaponClassFileUsable()` accepts a class file with the same
  frames as its base file plus extra frames per direction when the class
  entry says so (`"extraFrames": 2` per file in
  `weapon-class-animations.json`, D2); all other checks stay.
- **Script.** Each `DUAL_BURST_*` script gets a third block, "both hands":

  ```
  DUAL_BURST_NEXT_HAND,
  ATTACK_FIRST_HAND,  MUZZLE_FLASH, BURST_CHECK, FIRE, 26,
  ATTACK_SECOND_HAND,               BURST_CHECK, FIRE, 27, SHOT_END
  ```

  (prone: frames 13, 14). The first bullet is fired while frame 26 shows, the
  second one frame later while frame 27 shows: about one animation tick apart,
  seen as one moment. The light of `MUZZLE_FLASH` once per pair.
- **Choosing the block.** `NextDualBurstBlock()` returns the "both hands"
  block when both hands still have shots and rounds **and** the soldier's
  current animation surface has the pair frames (a class file with extra
  frames is loaded); else the single-hand blocks as today (D4 of the dual
  burst plan: a jammed or empty gun drops out, the other one fires on alone).
  The block constants and the unit tests grow by the new block.
- **Bookkeeping unchanged.** Each shot of a pair is one `FIRE` with its own
  hand: length per hand, AP (charged once), chance to hit with the per-hand
  burst penalty, ammo, wear, sound per shot, experience and the burst end
  work as today. Only the rhythm changes: pairs instead of turns.
- **Muzzle points.** In the muzzle file, pair frame 26 has the right gun's
  muzzle and frame 27 the left gun's, so each bullet of a pair leaves its own
  gun. The other frames keep the middle of the two muzzles (decided
  2026-12-07 for the two-SMG files), or the firing gun's muzzle in frames
  17-18 / 21-22 (D5).
- **Machine pistols.** A new class `"M_PISTOL"` (`"weaponTypes":
  ["M_PISTOL"]`) in `weapon-class-animations.json`, with files only for the
  dual shot files (`s_dblsht`, `sw_dblsht`, then `sc_dblsh`, `s_db_prn`, other
  bodies later). Its class file is the base file's graphics unchanged (the
  pistols as today) plus the 2 pair frames: both pistols in the right-hand
  firing pose, a flash at each muzzle. All other frames look exactly as
  today; ordinary pistols (`PISTOL`) get no class file.
- **Tool.** `make_class_file.py --two --pair-frames`: after redrawing the
  base frames, appends per direction two copies of the right-hand firing
  frame with the new weapons, the flash of the base frames' right-hand and
  left-hand shot moved to each new muzzle (D3), and their muzzle points;
  writes `framesPerDirection` 27 and the `extraFrames` note; previews show
  them. `--keep-weapon` (for the machine pistol class): the base frames are
  copied unchanged (no weapon replaced), the old pistols' muzzles are found
  from the far end of each old weapon (the detection of `--two`), and only
  the pair frames, their flashes and the muzzle points are added.
- **Mixed guns (D6 A).** `NextDualBurstBlock()` takes the "both hands" block
  only when both guns have the same weapon type (both `SMG` or both
  `M_PISTOL`); an SMG with a machine pistol takes turns as today, even though
  the loaded file has pair frames.
- **Ordinary pistols, single dual shots.** No class file with pair frames is
  loaded (pistols) or the single dual shot scripts do not use the pair frames,
  so nothing changes for them.

## Decisions

Taken by the user 2026-12-07.

| | Question | Options | Decision |
|---|---|---|---|
| D1 | Which dual bursts fire in pairs | **A** only where the loaded dual file has the pair frames: two SMGs (SMG class file); **B** every dual burst, ordinary pistols too; **C** (user) two SMGs and two machine pistols (`M_PISTOL` class file: today's pistol graphics plus pair frames), ordinary pistols not | **C** |
| D2 | How a longer class file is allowed | **A** `"extraFrames": N` for the file in `weapon-class-animations.json`, checked; **B** any class file with more frames per direction than its base is accepted | **A** (a wrong file is still caught) |
| D3 | The flash in the pair frames | **A** the flash pixels of the base frames (right-hand shot and left-hand shot), each moved to its new muzzle; **B** a flash picture next to the weapon JSON (`"flash"`), placed at each muzzle | **A** (same look as today's flashes); B later if a weapon needs its own |
| D4 | Pair frames of which pose | **A** both copies from the right-hand firing frame (frame 17), the second with a smaller flash (the flash fading); **B** frame 17 then frame 21 (the arms recoil in turn) | **A** (both guns still, both flashing) |
| D5 | Muzzle points of the single-hand frames 17-18 / 21-22 | **A** the firing gun's muzzle (bullets of a single-hand block leave the firing gun); **B** the middle of the two, as decided for the two-SMG files | **A** |
| D6 | Mixed guns: an SMG in one hand, a machine pistol in the other (both drawn as the main hand's gun) | **A** pairs only when both guns have the same type (two SMGs or two machine pistols), a mixed pair takes turns as today; **B** pairs for any mix of SMG and machine pistol, drawn as the main hand's gun | **A** |
| D7 | Speed | **A** the pair block at the speed of today's dual burst; **B** slower, one pair per two ticks | **A** |
| D8 | Bodies | **A** the regular male first (`s_dblsht`, `sw_dblsht`, then `sc_dblsh`, `s_db_prn`), big male and female as data later | **A** |

## Stages

### Stage 1 - the tool makes the pair frames

- `--pair-frames` in `make_class_file.py` (D3, D4), the muzzle points (D5),
  `--keep-weapon` for the machine pistol files, `extraFrames` written to the
  output summary; Python unit tests; README.
- Previews of `s_dblsht_smg`, `sw_dblsht_smg` and the machine pistol files
  (`s_dblsht_mpistol`, `sw_dblsht_mpistol`) with the pair frames, sent to the
  user for a visual check.

### Stage 2 - the game loads and plays them (done 2026-12-07)

Done: a file entry `{ "file": ..., "extraFrames": N }` (schema, model,
`WeaponClassFileUsable()`, `AnimationSurfaceExtraFrames()`); the "both hands"
block at `DUAL_BURST_PAIR_BLOCK` (`DUAL_BURST_PAIR_BLOCK_SIZE` 11, then
`DUAL_BURST_END_BLOCK`); `DualBurstBlock()` and `DualBurstInPairs()`
(`Animation_Control.cc`) used by `NextDualBurstBlock()`; the SMG class's and
the new `M_PISTOL` class's `s_dblsht` / `sw_dblsht` files; unit tests
`AnimationScripts.dualBurstScripts`, `AnimationControl.dualBurstBlock`,
`WeaponClassAnimations.dualBurstPairs`.

- `weapon-class-animations.json` `extraFrames` (schema), the check in
  `WeaponClassFileUsable()` (D2).
- The "both hands" block in the three `DUAL_BURST_*` scripts of
  `animation-scripts.json`; `NextDualBurstBlock()` chooses it (D1, D6: both
  guns of the same type and pair frames loaded); the `M_PISTOL` class entries;
  the block constants; unit tests (script layout, the choice of the block with
  and without pair frames, a mixed pair, a hand dropping out).
- Game check by the user: two SMGs and two machine pistols, Short, Long and
  Full bursts standing and in water, all 8 directions, a jam and an empty gun
  in the middle of a burst, bullets from both muzzles; an SMG with a machine
  pistol takes turns; two ordinary pistols and a single dual shot unchanged.

### Stage 3 - more files and docs

Done 2026-12-07 for the regular male: `sc_dblsh` and `s_db_prn` of the SMG
and `M_PISTOL` classes (`*_smg`, `*_mpistol`, 2 pair frames each, tool
commands in its README). Tool fix: with `--keep-weapon` a flash no longer
moves with the other gun where only one gun was found for both hands
(`moved_base()`; crouched direction 4, the left-hand shot). Known: in that
frame the muzzle point of the left-hand shot is the right gun's. Docs:
[dual-burst-plan.md](dual-burst-plan.md), [png-images.md](png-images.md)
("Extra frames of a weapon class file").

Big male and female (D8) done 2026-12-07: `m_dblsht`, `mw_dbl`,
`mc_dblsh`, `m_db_prn`, `f_dblsht`, `fw_dbl`, `fc_dblsh`, `f_db_prn` of the
SMG and `M_PISTOL` classes, same commands as the regular male's (`--anim
m_merc/...`, `f_merc/...`). Their frames match the regular male's (25 per
direction, prone 12; shots at frames 16 and 20, prone 4 and 8), so the
scripts serve all bodies. Tool fixes: a frame needs at least `FLASH_MIN` (3)
flash pixels to be a shot frame (`f_db_prn` has single yellow pixels of the
body); the big male's direction 7 and the female's direction 6 of the
standing and water files draw the flash in light grey (palette 190), now
recoloured to the flash colour in the shot frames (`grey_flashes()`) instead
of being taken for a gun. The regular male's files come out byte-identical.

- Crouched and prone dual files (`sc_dblsh`, `s_db_prn`), then big male and
  female (D8), each a data change.
- Docs: `dual-burst-plan.md` and `docs/png-images.md` (extra frames of a
  class file); status here.

Each stage: build + unit tests, then game verification by the user before
commit. No save compatibility work (project rule).

## Original look and a switch (2026-12-08)

In the original animations an SMG and a machine pistol share the short-gun
dual burst files, so the `M_PISTOL` class's 12 dual burst files (made with
`--keep-weapon`: the original pictures plus the 2 pair frames per direction)
fit both. Decisions (user, 2026-12-08):

- D9 = A: a fallback class `DUAL_BURST` in `weapon-class-animations.json`
  (`"fallback": true`, weapon types `SMG` and `M_PISTOL`, the `M_PISTOL`
  class's 12 files with `extraFrames` 2). A fallback class gives a file to a
  weapon type only where no enabled normal class of that type gives the same
  base file. With every class on it is not used; with
  `"enabled": false` (or `SMG` / `M_PISTOL` set to false) two SMGs or two
  machine pistols still fire at once, in the original look.
- D10 = A: the fallback class stays on with `"enabled": false`; its own entry
  `"DUAL_BURST": false` in `classes` turns it off. A new game.json switch
  `"dual_burst_simultaneous": true / false` turns the simultaneous burst off
  entirely (`DualBurstInPairs()` returns false): the guns fire in turn as in
  the original game, also with the class files.

Code: `WeaponClassAnimationModel::fallback` (a weapon type may be in one
normal and one fallback class), `enabledClasses()` returns the normal classes
first and the fallback ones after them, `InitWeaponClassAnimationSurfaces()`
maps a fallback file only for weapon types not mapped yet for that base file
and makes no surface when all are. Schemas: `fallback` in
`weapon-class-animations.schema.yaml`; `weapon_class_animations` and
`dual_burst_simultaneous` in `game.schema.yaml`.
