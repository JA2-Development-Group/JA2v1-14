# Animation scripts in JSON plan (on branch `Additional_Animations`)

Status: decisions S1-S5 made by the user 2026-12-06 (recommendations
accepted); plan committed a6335cafe; stage 1 implemented (not committed).

## Goal

The animation scripts of the characters (`BinaryData/ja2bin.dat`) become a
readable, editable JSON file `animation-scripts.json` in `assets/externalized`,
with names instead of bare numbers. This makes new animations (e.g. weapon
class animations) and changes of the existing ones simple text edits.

## What ja2bin.dat is

- 64000 bytes: one array `gusAnimInst[320][100]` of UINT16, read whole by
  `LoadAnimationStateInstructions()` (`Animation_Control.cc`).
- Row = animation state (order of the `AnimationStates` enum in
  `Animation_Control.h`), 308 of 320 rows have a script; at most 100 codes per
  script (the longest has 90).
- Codes, read by the interpreter in `Soldier_Ani.cc` (`AdjustToNextAnimationFrame`):

| Code | Meaning |
|---|---|
| 1-398 | frame to show (1-based, within one direction of the STI); max used: 70 |
| 400-498 | actions (fire 430, muzzle flash 441, release thrown item 460, ...) |
| 499 | go to the stationary animation of the current height |
| 501-598 | jump inside the script to position n - 501 (loops) |
| 600-699 | go to state n - 600 (0-99) |
| 700-799 | more actions (sounds, attacker busy 757 / free 753, ...) |
| 800-899, 900-998 | go to state n - 700 (100-199, 200-298) |
| 999 | end |

144 different action codes are used.

- Scripts built or patched in code today (they move to the JSON):
  `BuildDualBurstScripts()` (DUAL_BURST_*), `BuildAdditionalScripts()`
  (CROUCH_THROW_ITEM, CROUCH_SHOOT_ROCKET, *_AID_PRONE),
  `AddLastBurstShotEnd(STANDING_BURST)` and `EvenLastBurstShot(FIRE_BURST_LOW_STAND)`
  (only with `ENABLE_EXTENDED_BURST_FIRE`).

## Decisions

- **S1** JSON only: `ja2bin.dat` is no longer read (as `ja2set.dat` after
  `tilesets.json`); a missing or broken JSON stops the game at start with a
  clear error.
- **S2** Actions by name (`"FIRE"` instead of 430), from a dictionary based on
  the comments in `Soldier_Ani.cc`; a code without a clear meaning keeps a raw
  name (`"CODE_431"`), so nothing is lost.
- **S3** Jumps by name: `{"goto": "STATE_NAME"}` instead of 600-998 (no more
  limit to states 0-298, so no workaround like `ANI_CODE_GOTO_GIVING_AID_PRONE`
  414 for new states), `{"loop": n}` instead of 501-598 (n = position in the
  script, 0-based).
- **S4** The code-built scripts move into the JSON (one place for all scripts).
  The extended-burst patches stay conditional: the JSON keeps the original
  STANDING_BURST / FIRE_BURST_LOW_STAND and the code patches them as now when
  `ENABLE_EXTENDED_BURST_FIRE` is on (it's a game option, not data).
- **S5** Work on branch `Additional_Animations` (user's choice), a later base
  for weapon class animations.

## Format

```json
{
  "SHOOT_ROCKET": [
    "ATTACKER_BUSY", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
    "FIRE_ROCKET", "FIRE", 13, 14, 15, 16, "SHOT_END",
    17, 18, 19, 20, "ATTACKER_FREE", "TO_STATIONARY"
  ],
  "START_AID":  [1, 2, 3, 4, "NONINTERRUPT_DONE", {"goto": "GIVING_AID"}],
  "GIVING_AID": [4, 5, 6, 7, 8, 7, 6, 5, 4, "...", {"loop": 0}]
}
```

- Keys: state names as in the enum (`externalized/internals/enums.cc` gets the
  missing names: DUAL_BURST_*, the additional states); states without a script
  are left out.
- A number is a frame, a string an action, an object a jump. `999` (end) is
  written as `"END"`; it is added by the loader when the script ends without
  a jump.
- Names are mapped back to the same UINT16 codes, so the interpreter in
  `Soldier_Ani.cc` doesn't change; only the `goto` to a state above 298 needs
  a new internal code (an extra target table), replacing code 414.

## Stages

### Stage 1 — export tool and dictionary

- `tools/animation_scripts/export_ja2bin.py`: reads `ja2bin.dat` (from
  `Binarydata.slf` or a loose file), writes `animation-scripts.json` with state
  names from the enum and action names from the dictionary; `--check` reads
  the JSON back and compares code by code.
- Dictionary of the 144 action codes (name + short comment) in one place
  shared by the tool and the game (a table in C++, generated list in the tool,
  or both read from a small JSON; decided while implementing).
- The code-built scripts are added to the export (S4).

Done: `tools/animation_scripts/export_ja2bin.py` (+ README) and the code
dictionary `assets/externalized/animation-script-codes.json` (one file for the
tool and, in stage 2, the game): 152 named codes; the only code in the data
without a meaning is 755 (no case in `Soldier_Ani.cc`, does nothing), written
as `CODE_755`. Code 414 (`ANI_CODE_GOTO_GIVING_AID_PRONE`) is written as
`{"goto": "GIVING_AID_PRONE"}`. The export
`assets/externalized/animation-scripts.json`: 316 scripts (308 of ja2bin.dat
+ 8 code-built), `--check` gives 0 differences code by code. The game doesn't
read it yet (stage 2).

### Stage 2 — the game reads the JSON

- `animation-scripts.json` in `assets/externalized` with a schema
  (`readJsonDataFileWithSchema`), loaded by the content manager or directly in
  `LoadAnimationStateInstructions()`.
- Names -> codes into `gusAnimInst`; `goto` to any state; validation: unknown
  state / action, script longer than `MAX_FRAMES_PER_ANIM`, a frame above 398,
  a script without an end or jump.
- `BuildDualBurstScripts()` / `BuildAdditionalScripts()` and code 414 go away;
  the extended-burst patches stay (S4).
- `ja2bin.dat` no longer read (S1).

### Stage 3 — tests and docs

- Unit test: the JSON gives exactly the codes of `ja2bin.dat` + the formerly
  code-built scripts (a reference table in the test); every script ends;
  every `goto` names an existing state; the existing animation tests still pass.
- Short format description in `docs/` (codes, names, how to add a new
  animation script).

Each stage: build + unit tests, then game verification by the user before
commit (animations look and act as before: shooting, bursts, throwing, first
aid, climbing, deaths).
