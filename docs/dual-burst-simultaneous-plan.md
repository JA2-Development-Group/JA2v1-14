# Dual burst: both guns firing at the same moment

Status: plan written 2026-12-07 on `Additional_Animations`, on the user's
request (graphics variant A chosen: extra frames in the class file). Decisions
below are open (recommendations marked); nothing is implemented yet.

## Goal

A burst with two one-handed SMGs (`DUAL_BURST_*`,
[dual-burst-plan.md](dual-burst-plan.md)) looks like both guns firing at once:
both muzzles flash in the same frames and the bullets leave both muzzles,
instead of the right gun and the left gun taking turns. Two pistols, and all
single dual shots, stay as they are today.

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
- **Tool.** `make_class_file.py --two --pair-frames`: after redrawing the
  base frames, appends per direction two copies of the right-hand firing
  frame with the new weapons, the flash of the base frames' right-hand and
  left-hand shot moved to each new muzzle (D3), and their muzzle points;
  writes `framesPerDirection` 27 and the `extraFrames` note; previews show
  them.
- **Two pistols, pistol + SMG, single dual shots.** No class file with pair
  frames is loaded, so nothing changes for them.

## Decisions

| | Question | Options | Recommendation |
|---|---|---|---|
| D1 | Which dual bursts fire in pairs | **A** only where the loaded dual file has the pair frames (today: two SMGs, through the SMG class file); **B** every dual burst, pistols too (needs pair frames for the pistol files as well) | **A** |
| D2 | How a longer class file is allowed | **A** `"extraFrames": N` for the file in `weapon-class-animations.json`, checked; **B** any class file with more frames per direction than its base is accepted | **A** (a wrong file is still caught) |
| D3 | The flash in the pair frames | **A** the flash pixels of the base frames (right-hand shot and left-hand shot), each moved to its new muzzle; **B** a flash picture next to the weapon JSON (`"flash"`), placed at each muzzle | **A** (same look as today's flashes); B later if a weapon needs its own |
| D4 | Pair frames of which pose | **A** both copies from the right-hand firing frame (frame 17), the second with a smaller flash (the flash fading); **B** frame 17 then frame 21 (the arms recoil in turn) | **A** (both guns still, both flashing) |
| D5 | Muzzle points of the single-hand frames 17-18 / 21-22 | **A** the firing gun's muzzle (bullets of a single-hand block leave the right gun); **B** the middle of the two, as decided for the two-SMG files | **A** |
| D6 | A pistol in one hand, an SMG in the other | **A** as today (the class file follows the main hand's gun; pairs only if that file has the pair frames); **B** pairs only when both guns are SMGs | **B** (a pistol firing like an SMG would look wrong) |
| D7 | Speed | **A** the pair block at the speed of today's dual burst; **B** slower, one pair per two ticks | **A** |
| D8 | Bodies | **A** the regular male first (`s_dblsht`, `sw_dblsht`, then `sc_dblsh`, `s_db_prn`), big male and female as data later | **A** |

## Stages

### Stage 1 - the tool makes the pair frames

- `--pair-frames` in `make_class_file.py` (D3, D4), the muzzle points (D5),
  `extraFrames` written to the output summary; Python unit tests; README.
- Previews of `s_dblsht_smg` and `sw_dblsht_smg` with the pair frames, sent
  to the user for a visual check.

### Stage 2 - the game loads and plays them

- `weapon-class-animations.json` `extraFrames` (schema), the check in
  `WeaponClassFileUsable()` (D2).
- The "both hands" block in the three `DUAL_BURST_*` scripts of
  `animation-scripts.json`; `NextDualBurstBlock()` chooses it (D1, D6); the
  block constants; unit tests (script layout, the choice of the block with
  and without pair frames, a hand dropping out).
- Game check by the user: two SMGs Short, Long and Full bursts standing and in
  water, all 8 directions, a jam and an empty gun in the middle of a burst,
  bullets from both muzzles; two pistols and a single dual shot unchanged.

### Stage 3 - more files and docs

- Crouched and prone dual files (`sc_dblsh`, `s_db_prn`), then big male and
  female (D8), each a data change.
- Docs: `dual-burst-plan.md` and `docs/png-images.md` (extra frames of a
  class file); status here.

Each stage: build + unit tests, then game verification by the user before
commit. No save compatibility work (project rule).
