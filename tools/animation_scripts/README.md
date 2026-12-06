# Animation scripts export

`export_ja2bin.py` writes the animation scripts of the characters
(`BinaryData/ja2bin.dat`, inside `Binarydata.slf`) as
`assets/externalized/animation-scripts.json`, with state names and action
names instead of bare numbers (docs/animation-scripts-json-plan.md, stage 1).
Since stage 2 the game reads only the JSON; `ja2bin.dat` is needed only to export
again.

    python -I tools/animation_scripts/export_ja2bin.py --data E:/JA2_Release1/Data --check

| Option | Default | Meaning |
|---|---|---|
| `--data` | `E:/JA2_Release1/Data` | game data directory: `BinaryData/ja2bin.dat` or `Binarydata.slf` |
| `--out` | `assets/externalized/animation-scripts.json` | the JSON written |
| `--check` | off | read the JSON back and compare code by code with `ja2bin.dat` plus the scripts the game built in code before stage 2 |
| `--checksum` | off | only print the number of scripts and the checksum of the JSON (`--out`) as the game loads it, for the unit test `AnimationScripts.wholeTable`; writes nothing |

**Without `--checksum` the tool writes the JSON again from `ja2bin.dat`**: every
change made to `animation-scripts.json` since is lost. The format and how to add
an animation: docs/animation-scripts.md.

Inputs from the repository:

- `src/game/Tactical/Animation_Control.h`: the `AnimationStates` enum, the
  state names in row order;
- `assets/externalized/animation-script-codes.json`: the names of the action
  codes (a code missing there is written as `CODE_<n>`).

The scripts that `BuildDualBurstScripts()` and `BuildAdditionalScripts()` built in
code before stage 2 are written too; the extended-burst patches
(`AddLastBurstShotEnd`, `EvenLastBurstShot`) stay in the game's code.

## Format

```json
"SHOOT_ROCKET": ["ATTACKER_BUSY", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                 "CHECK_WEAPON_SHOT", "FIRE", 13, 14, 15, 16, "SHOT_END",
                 17, 18, 19, 20, "ATTACKER_FREE", "TO_STATIONARY", "END"]
```

| Item | Code in ja2bin.dat | Meaning |
|---|---|---|
| number | 1-398 | frame to show (1-based, within one direction) |
| `"NAME"` | 400-499, 700-799 | action, see `animation-script-codes.json` |
| `{"loop": n}` | 501-598 | jump to position n of the same script (0-based) |
| `{"goto": "STATE"}` | 600-699, 800-998; 414 + state for states from 299 on | go on with another state's script |
| `"END"` | 999 | end of the script |
