# Animation scripts (`animation-scripts.json`)

The scripts that drive the animations of the characters: which frame of the
animation file is shown next, when the gun fires, when a thrown item leaves the
hand, where the animation goes on. Until stage 2 of
[animation-scripts-json-plan.md](animation-scripts-json-plan.md) they were the
binary `BinaryData/ja2bin.dat`; now the game reads only these files from
`assets/externalized`:

| File | Content |
|---|---|
| `animation-scripts.json` | one script per animation state |
| `animation-script-codes.json` | the names of the action codes used in the scripts |

Both have a schema (`rust/stracciatella/src/schemas/yaml/animation-scripts.schema.yaml`,
`animation-script-codes.schema.yaml`). A mistake in them stops the game at start with
an error naming the state and the position of the item.

## A script

```json
"SHOOT_ROCKET": ["ATTACKER_BUSY", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                 "CHECK_WEAPON_SHOT", "FIRE", 13, 14, 15, 16, "SHOT_END",
                 17, 18, 19, 20, "ATTACKER_FREE", "TO_STATIONARY", "END"],
"START_AID":   [1, 2, 3, 4, "NONINTERRUPT_DONE", {"goto": "GIVING_AID"}]
```

- The key is the name of an animation state, as in the `AnimationStates` enum
  (`src/game/Tactical/Animation_Control.h`). A state left out has no script.
- The items run in order, one per animation tick:

| Item | Meaning | Code in the game |
|---|---|---|
| number 1-398 | the frame to show, 1-based within one direction of the animation file | the number |
| `"NAME"` | an action of `animation-script-codes.json` | 400-499, 700-799 |
| `"CODE_<n>"` | an action code without a name (only `CODE_755`, which does nothing) | n |
| `{"loop": n}` | jump to item n of the same script (0-based) | 501 + code position |
| `{"goto": "STATE"}` | go on with the script of another state | 600-699 / 800-998; 414 + state from state 299 on |
| `"END"` | end of the script | 999 |

- At most 100 codes per script, the end included; a goto to a state from 299 on
  takes two codes.
- Many scripts end with a goto, a loop or an action that changes the state
  (`"TO_STATIONARY"`, deaths, ...) instead of `"END"`. A script must never end with
  a frame: the game would run into the empty codes after it.

Frequent actions (all in `animation-script-codes.json`, each with a comment):

| Name | What it does |
|---|---|
| `FIRE` | shoots the gun |
| `MUZZLE_FLASH` | shows the muzzle flash |
| `BURST_CHECK`, `BURST_END` | burst length, ammo and jam; end of the burst |
| `SHOT_END` | end of one shot |
| `THROW_RELEASE` | the thrown item leaves the hand |
| `ATTACKER_BUSY`, `ATTACKER_FREE` | the attack begins / ends (the game waits for it) |
| `NONINTERRUPT_DONE` | a script that cannot be interrupted signals done |
| `TO_STATIONARY` | go to the standing / crouched / prone stationary animation of the current height |
| `END_AID` | end of first aid (the medic stays in his position) |

An action name only names a code: what it does is in the interpreter,
`AdjustToNextAnimationFrame()` in `src/game/Tactical/Soldier_Ani.cc`. A new action
needs code there and a new entry in `animation-script-codes.json`.

## Adding an animation

1. Code: a new state at the end of `AnimationStates` (`Animation_Control.h`), its
   row in `gAnimControl` (`Animation_Control.cc`: name, speed, flags, heights), its
   name in `Internals::getAnimationName` (`src/externalized/internals/enums.cc`), the
   animation files in `Animation_Data.cc` and the body types that have them
   (`InitAnimationSurfacesPerBodytype`), and the place in the game that starts it.
   See the crouched throw in [additional-animations-plan.md](additional-animations-plan.md).
2. Data: its script in `animation-scripts.json`, for example a copy of a similar
   state's script with the frames of the new file.
3. Unit tests: `AnimationScripts.wholeTable` (`Animation_Control.cc`) holds a
   checksum of the whole table and the number of scripts; after a wanted change
   of the JSON print the new values with

       python -I tools/animation_scripts/export_ja2bin.py --checksum

   and write them into the test.

Changing an existing script is step 2 (and 3) only.

## The export tool

`tools/animation_scripts/export_ja2bin.py` wrote `animation-scripts.json` from
`ja2bin.dat` once (stage 1). Run without `--checksum` it **writes the JSON again
from `ja2bin.dat`**, which loses every change made to the JSON since; see its
README.
