# Weapon class animations plan

Status: plan written 2026-12-06 (ee5b03519); decisions A1-A9 taken by the user
as recommended ("reszta wedle rekomendacji"), A9 changed: work on
`Additional_Animations`. Stage 1 implemented and game-verified by the user (2026-12-06, 67d0b51b4).
Stage 2 implemented and game-verified by the user (2026-12-06): `tools/weapon_redraw/make_class_file.py`
(the example SMG drawn into `s_n_shot`, shown in the game instead of the pistol).

## Goal

Characters hold and fire the weapon of its class: an SMG looks like an SMG, a
sniper rifle like a sniper rifle, and the weapons can have their own colours.
Today every two-handed gun is the same grey rifle painted into the character
animations. New classes must be addable later without new code and without
redrawing whole characters by hand.

Classes wanted: SMG, shotgun, rifle, sniper rifle, LMG (pistols stay as they are).

## Facts (analysis 2026-12-06)

- **One palette per character** (`CreateSoldierPalettes`, `Soldier_Control.cc`):
  taken from the standing animation (`s_r_std.sti`); only the hair, skin, vest
  and pants ranges change (`ja2pal.dat`). All character STIs share that layout,
  so the weapon pixels can only use its fixed colours: greys and black. That is
  why every gun is grey.
- **Full colour characters already work**: a full colour PNG with a colour mask
  (`name.mask.png`, docs/png-images.md). Mask index 0 = the colour of the PNG
  (any colour, e.g. the weapon), the replacement ranges = the character's colours.
- **One sprite per character**: the renderer (`RenderWorld.cc`) draws one frame of
  one animation file per character, with one z level; the shadow is part of the
  frame (index 254).
- **The file is chosen by state and hand item** (`DetermineSoldierAnimationSurface`,
  `Animation_Control.cc`): two-handed gun = the rifle files (`gubAnimSurfaceIndex`),
  one-handed gun or nothing = `gubAnimSurfaceItemSubIndex`, two pistols =
  `gDoubleHandledSub`, water files apart. Weapon type of a gun: `ubWeaponType`
  (`GUN_SMG`, `GUN_RIFLE`, `GUN_SN_RIFLE`, `GUN_AS_RIFLE`, `GUN_LMG`, `GUN_SHOTGUN`, ...).
- **The rifle shooting files** per body set (regular male `s_merc/s_`, big male
  `m_merc/m_`, female `f_merc/f_`), frames per direction, 8 directions:

| File | Frames | States using it |
|---|---|---|
| `*_sr_aim.sti` | 21 | READY/AIM/SHOOT/END_RIFLE_STAND, STANDING_BURST, FIRE_STAND_BURST_SPREAD, STANDING_SHOOT_UNJAM |
| `*_cr_aim.sti` | 18 | READY/AIM/SHOOT/END_RIFLE_CROUCH, CROUCHED_BURST, CROUCH_SHOOT_UNJAM |
| `*_r_prn.sti` | 29 | PRONE, CRAWLING, PRONE_DOWN/UP, READY/AIM/SHOOT/END_RIFLE_PRONE, PRONE_BURST, ... |
| `*_shtlo.sti` | 8 | FIRE_LOW_STAND, FIRE_BURST_LOW_STAND, STANDING_SHOOT_LOW_UNJAM |
| `sw_sr_aim.sti` (water) | 21 | the standing shots in water |

  Shooting of one class: 4 files x 3 body sets = 12 files, 608 frames per body
  set, about 1800 frames (+ about 500 in water).
- Scripts (`animation-scripts.json`) refer to frame numbers; the structure data
  (`anims/structdata/*.jsd`) belongs to the size of the figure.
- `tools/weapon_redraw` (prototype): finds the weapon in each frame, measures
  its axis, erases it and draws another shape in its place; tried on
  `s_r_std.sti`, writes previews only.

## Two approaches compared

| | (a) whole character animations per class | (b) separate weapon layer drawn by the game |
|---|---|---|
| Frames per class | about 1800 (shooting, 3 body sets) | about the same number of weapon frames (one per body frame and direction, per body set), smaller pictures |
| One-time work | small: class choice of the file, table class -> files | very large: every armed body animation redrawn without the rifle (else the old rifle shows under a smaller gun), second draw per character in the renderer |
| Reuse | whole files copied, only the weapon changed; scripts, `.jsd`, timing unchanged | in theory one body for all weapons, in practice only after the redraw above |
| Fits the engine | yes: as rifle / pistol today, with more cases | no: one sprite per character; a second layer needs the same z level, lighting shades, enemy glow, translucency behind walls, its own shadow, draw order |
| Technical limits | memory and disk (full colour PNGs are larger) | a held weapon is partly **in front of** the arm and partly **behind** the torso: one layer above or below the body cannot show it (two layers or a per-pixel depth mask per frame); anchor data per frame, direction and body set |
| Synchronisation | none needed (one frame, one file) | at run time none (weapon frame = body frame), the work is placing it right in every frame |

## Decisions

- **A1** In the game approach **(a)**: own animation files per weapon class,
  chosen by the weapon in hand; no weapon layer drawn at run time.
- **A2** Production approach **(b) offline**: the weapon is drawn as a separate
  layer and a tool (from `tools/weapon_redraw`) puts it into the body frames
  (erasing the old rifle, in front of / behind the arm by a mask) and writes
  finished files; the game sees only whole frames.
- **A3** Graphics: **full colour PNG + colour mask** (docs/png-images.md), so the
  weapons have their own colours; the characters' colours keep working.
- **A4** Replacement **per animation file**, not per state: "for class X use
  `s_sr_aim_smg` instead of `s_sr_aim`". Every state using the file gets it
  (e.g. a new `*_r_prn` also changes lying and crawling, which is wanted: the
  weapon looks the same in every prone animation).
- **A5** **Fallback**: a class without a file for a body set, state or water
  uses today's rifle file; classes can be added file by file. A missing or
  wrong file is logged, not an error.
- **A6** Data in JSON: `weapon-class-animations.json` in `assets/externalized`
  with a schema: the classes (name, weapon types), and per class the
  replacement files (base file -> class file). A new class or file = data
  only, no code.
- **A7** Classes and weapon types: SMG = `GUN_SMG`; shotgun = `GUN_SHOTGUN`;
  rifle = `GUN_RIFLE`, `GUN_AS_RIFLE` (today's files, nothing to do); sniper
  rifle = `GUN_SN_RIFLE`; LMG = `GUN_LMG`. Pistols, launchers, rocket
  launchers unchanged. A weapon can name its class in `weapons.json` later
  (an override), not in the first stages.
- **A8** A class file has the **same frames as its base file** (count and
  meaning), so scripts, structure data and timing stay; the loader checks the
  count. Other frame counts (own states and scripts in `animation-scripts.json`)
  only later, if a class really needs them.
- **A9** First the **shooting files** (the 4 files above); walking, running,
  standing still with the weapon, hits, deaths keep the rifle until later
  (same mechanism, data only). Work on the branch `Additional_Animations`
  (changed by the user 2026-12-06; first a new branch `Weapon_Class_Animations`
  after the merge into `ja2master` was planned).

- **A10** (user, 2026-12-06) A **two-handed SMG** (THOMPSON, TYPE85) always
  has today's long gun animations, as before: the SMG class files are for the
  one-handed SMGs and replace the **pistol files** (one hand: `s_n_shot` standing,
  `s_n_c_ai` crouched, `s_n_prne` prone and crawling, the low shot); the game
  never gives a two-handed SMG an SMG class file (`HandWeaponType`).

## Stages

### Stage 1 — the game chooses files by weapon class

- `weapon-class-animations.json` + schema; loaded by the content manager.
- The class files become additional animation surfaces after the built-in
  ones (`gAnimSurfaceDatabase` today is a fixed table by enum: it gets a
  dynamic part for the data files), with the structure data, flags and
  profile of their base file.
- `DetermineSoldierAnimationSurface`: after the choice by hand item, a
  two-handed gun of a class with a replacement for the chosen file gets the
  class file (also in water, if the class has a water file). Enemies and
  militia the same.
- Load check: the file exists, the same number of frames per direction as the
  base (A8); else log and fallback (A5).
- Test with a placeholder class file (e.g. the rifle file with a tinted
  weapon, by the tool of stage 2 or by hand); unit tests for the JSON, the
  choice and the fallback.

Done (game-verified 2026-12-06: a one-handed SMG shows the orange test weapon):
- `WeaponClassAnimationModel` (`src/externalized/tactical`) + schema
  `weapon-class-animations.schema.yaml`; the content manager loads
  `weapon-class-animations.json` (`getWeaponClassAnimations()`). Errors: an
  unknown weapon type, a weapon type in two classes, a class twice, a path
  longer than 49 characters, a base file twice in a class.
- The data: classes SMG (`s_merc/s_n_shot.sti` -> `s_merc/s_n_shot_smg.sti`,
  the one-handed standing shot, A10), SHOTGUN, SNIPER_RIFLE, LMG (no files yet).
- `gAnimSurfaceDatabase` has 512 more places after the built-in surfaces
  (`NUM_ANIMATION_SURFACES`); `InitWeaponClassAnimationSurfaces()` (at
  `InitAnimationSystem`) makes one class surface per built-in surface of a base
  file: a copy of it with the class file. `BaseAnimationSurface()` gives the
  built-in one for the special cases keyed by surface (colours of a PNG, the
  palette of a full colour file, the prone z-strip start frame).
- The check at start (A5, A8): both files are read (animation data only); a
  class file that is missing, cannot be loaded (e.g. a full colour PNG without
  its mask) or has other frames is logged and not used.
- `DetermineSoldierAnimationSurface()` ends with `WeaponClassAnimationSurface()`:
  the hand weapon's type (guns and grenade launchers, not rocket launchers)
  with a class surface for the chosen surface gets it, in water too.
- Unit tests: `WeaponClassAnimationModel.deserialize` / `.errors`,
  `WeaponClassAnimations.choiceByWeaponClass` / `.gameData`.
- A two-handed SMG gets no class file (A10).
- The start check found an old bug of the STI reader (`STCI.cc`): reading the
  application data alone (without the pictures) skipped the picture data but
  not the subimage structures of an ETRLE file, so the data came from the
  wrong place (0 frames per direction) and the first game test rejected the
  SMG file. Fixed; unit test `PNGLoadTest.stiApplicationDataOnly`. A class file
  used is logged at start (INFO: "Weapon class SMG: ... instead of ...").
- Test file for the game: `s_n_shot_smg.png` + `.png.json` + `.mask.png` in the
  game data (`Data/Anims/S_MERC`): `s_n_shot` as full colour with an orange
  weapon (pixels of indices 197-202), made by `sti_tool.py png-sheet --mask` and
  a recolouring; not part of the repository.

Found in stage 1: 11 of the 13 SMGs of `weapons.json` are one-handed (only
THOMPSON and TYPE85 have `bTwoHanded`): they use the pistol files
(`gubAnimSurfaceItemSubIndex`, e.g. `s_merc/s_n_shot.sti` for the standing shot), not
`s_sr_aim`. Their SMG look needs SMG versions of the pistol files too (the
same mechanism: the pistol file as base file in the SMG class), or making
SMGs two-handed (a game rule, not graphics). Decided: A10 (the one-handed
SMGs get SMG versions of the pistol files, the two-handed keep the long gun
files). Not yet covered: two one-handed SMGs at once (the two pistols files,
`gDoubleHandledSub`), later by data the same way.

### Stage 2 — the tool writes class files

- `tools/weapon_redraw` grows from preview to output: for one base file and
  one weapon (picture of the weapon per direction, full colour, with its grip
  point and axis), every frame: find and erase the rifle, place the weapon
  along the measured axis at the hands, in front of / behind the arm (mask from
  the frame, per direction), keep the shadow (index 254) with the new outline.
- Output: full colour PNG + `name.mask.png` + `png.json` with the `animation`
  section (as `sti_tool.py png-sheet --mask`), named for the JSON of stage 1.
- Preview sheets and an animated GIF per direction for checking, before the
  files go to the game data.

Done (`tools/weapon_redraw`, see its README):
- `make_class_file.py --anim s_merc/s_n_shot.sti --class SMG --weapon
  weapons/smg_example.json` writes `anims/s_merc/s_n_shot_smg.png` +
  `.mask.png` + `.png.json` (the name from `weapon-class-animations.json`), all
  frames of the base file, and `preview/<name>.dirs.png` (one frame per
  direction, original | new) and `preview/<name>.anim.gif` (every frame, 8
  directions).
- The weapon: one full colour side view picture (muzzle right, game scale) +
  JSON with the grip pixel (the axis is its row), optional scale and own
  pictures per direction. `weapons/smg_example.*`: a made-up 16 x 9 SMG.
- Placement: the old weapon is the grey group held in the hand (a pistol is
  small and the body has other greys; frames with a much longer weapon than
  their direction's median are cut to the hand); the picture's grip at the
  hand, along the old axis, top up on the screen, shortened along the axis by
  the direction's median old length over the longest direction's; skin and
  hair over it, `--behind` directions only on empty pixels; the frame grows
  where the weapon sticks out (offsets moved).
- Output: body pixels in the base palette's colours, the replaceable ranges
  in the mask, the shadow black with alpha 110, the weapon in its own colours.
- Python unit tests `tools/weapon_redraw/tests` (synthetic frames, output files,
  names, the whole `s_n_shot` run with the game data).
- Not done: the shadow keeps the old weapon's shape (the shadow pixels stay
  shadow, the new outline is not projected into it); a weapon pointing at /
  away from the viewer is only shortened.

### Stage 3 — first class in the game

- SMG (one-handed, A10), regular male body set (`s_merc`), standing shot
  `s_n_shot` only; check in the game: aiming, single shot, burst, all 8 directions, lighting,
  enemy glow, behind walls, other mercs of the same body set (stocky male uses
  `s_merc` too).
- Fixes of the tool from what the game shows.

Work (2026-12-06), from the review of all 168 frames of `s_n_shot`: in the
directions where the pistol is over the body (4, 7) the muzzle side jumped
from frame to frame, a few frames had a wrong axis, and in direction 7 a grey
patch at the hip (touching the other hand) was taken instead of the pistol in
some frames. The tool now takes the same weapon through the frames (a chain
of the grey groups with the most pixels and the smallest jumps of the hand),
one muzzle side per direction and the neighbours' direction for a frame
turned far from them; the previews outline the weapon taken. Python unit
tests for the three rules. Game-verified by the user (2026-12-07): the SMG works in the game.

User remark after the game test (2026-12-07): the SMG is held too high (the
old pistol is drawn raised) while the bullets fly level, and it swings up and
down too much while firing. The tool now levels and steadies the aimed
weapon (`level_weapons`, `--level` 0.8, `--steady` 0.75): in the aiming frames
of a direction the mean angle turns most of the way to the screen direction
of a level shot and each frame keeps only a quarter of its own turn; the
frames with the arm hanging stay. Game test (2026-12-07): the up-down movement is right;
the user asked for the shot to the right on the screen ("3 o'clock") exactly
level: `--level-dir` (a level per row). The user's question about the
direction numbers found a mistake: the rows of an animation file are world
direction + 1 (`OneCDirection()`), so row 0 is NORTHWEST (up), row 2
NORTHEAST (right, 3 o'clock); the tool's table of shot directions was one row
off (it levelled the weapons towards the neighbouring direction) and is fixed;
the file is made with `--level-dir 2=1`. Game-verified by the user (2026-12-07): the weapon is right in every
direction.

### Stage 4 — the rest by data

- The other files of SMG (the one-handed `s_n_c_ai`, `s_n_prne`, low shot,
  water, two SMGs at once), then the other
  body sets (`m_merc`, `f_merc`), then the other classes; each a data change.
- Later, as wanted: walking / running / standing files with the weapon,
  weapon override per gun in `weapons.json`, own frame counts (A8).

Done 2026-12-07: standing at rest (`s_r_std`) and crouched at rest
(`s_r_c`) for SHOTGUN, RIFLE, SNIPER_RIFLE and LMG (`*_shotgun`, `*_rifle`,
`*_sniper`, `*_lmg`), so a merc holding such a gun no longer shows the
original long gun when not aiming. Tool options in its README
(`--level 0 --steady 1`: the gun keeps the old one's angle, without the
frame-to-frame jumps of the breathing).

Done 2026-12-07: walking (`s_r_walk`) and sneaking (`s_r_swat`) for the
same four classes. `--hidden-weapon` now also drops a run of up to 3 frames
whose greys lie far from the hand (`s_r_walk` direction 0: two frames took
the belt while the rifle stood behind the head); the approved LAW files
were kept (regenerated, `s_r_swat_law` would differ by one pixel in one
frame).

Done 2026-12-07: running (`s_r_run`) for the same four classes
(`--hidden-weapon 1`: in direction 1 the rifle stands behind the head and
in some frames only its tip shows).

Done 2026-12-07: walking in water (`sw_r_walk`) for the same four classes,
options as for walking.

Done 2026-12-07: standing in water at rest (`sw_r_std`) for the same four
classes. New tool option `--one-angle ROWS` (`one_angle()`): in rows 0, 3
and 4 the long gun is mostly hidden and its axis came out different in
each frame of the breathing; every frame there takes the row's median
direction.

Each stage: build + unit tests, then game verification by the user before
commit.

## Switch in game.json (2026-12-08)

The user can turn the class animations on and off in `game.json`. The
decision was B: one switch for all classes, plus one per class.

```json
"weapon_class_animations": {
  "enabled": true,
  "classes": { "SMG": true, "M_PISTOL": true, "SHOTGUN": true, "RIFLE": true,
               "SNIPER_RIFLE": true, "LMG": true, "LAW": true }
}
```

- `"enabled": false` uses no class at all: the original animations.
- A class set to `false` is off; a class left out of `"classes"` is on.
- `true` or `false` alone, instead of the object, works too.
- A name that is no class of `weapon-class-animations.json` stops the start with
  an error.
- It takes effect at the next start of the game, when the animation surfaces are
  set up.

How it works:

- `WeaponClassAnimationModel::enabledClasses()` filters the classes before
  `InitWeaponClassAnimationSurfaces()`.
- A class that is off has no surfaces, so every state takes the base file as
  before.
- The dual burst pair frames need a file's extra frames; without them the
  alternating burst is used.
- The LAW in the hands falls back to the empty hands.
- The bullet start falls back to the original, because the base files have no
  muzzle file.
- Savegames are not touched: it is only pictures.

Fallback classes (2026-12-08, docs/dual-burst-simultaneous-plan.md D9, D10): a
class with `"fallback": true` (today `DUAL_BURST`, the dual burst files of two
SMGs or machine pistols in the original look) is used for a weapon type only
where no enabled normal class gives the same base file, and stays on with
`"enabled": false`; `"DUAL_BURST": false` in `classes` turns it off. The
separate switch `"dual_burst_simultaneous": false` brings back the burst in
turn.
