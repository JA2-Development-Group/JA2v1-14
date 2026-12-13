# Heavy minigunner: engine plan (stage 1)

Date: 2026-12-13. Branch: `Additional_Animations`. Status: **COMPLETE** (stages 1-6, game-verified,
2026-12-13; size 1.3), decisions D1-D8 all A (user, 2026-12-13). Follows docs/heavy-gunner-character-analysis.md (stage 1: the
engine skeleton) now that the art exists (tools/blender/heavy_gunner_*.py,
packed files in `E:\ToBeMerged\Anims\HEAVY_GUNNER\game\x1_3 .. x2`).

Goal of stage 1: the character in the game as an **enemy, called up by a
cheat key**, standing, walking, firing its minigun, hit as one "Body" zone,
dying in an explosion, never crouching, lying, running, climbing or
throwing; its size switchable (1.3-2.0 times) for the in-game size test.
Not in stage 1: militia, strategic placement (garrisons, attacks), its own
soldier class, name, portrait, price, autoresolve, eye height, a taller
structure (see section 6).

## 1. Facts from the code

- **Body types** are an appended enum (`Animation_Data.h`, after
  `TANK_PLAYER4`; maps and saves store the numbers). The four tanks showed
  every place a new body needs (docs/four-tanks-plan.md, stage 3): enums.cc,
  enums.lua, the body schema, walk speed, AP table, surfaces per body,
  corpse, editor, Soldier_Ani, Turn_Based_Input, Soldier_Create.
- **Surfaces** (`Animation_Data.cc`, `M(...)` rows) name an `.sti`; a `.png`
  of the same name is loaded in its place (PNG_Files), with its `.png.json`;
  the `.muzzle.json` beside it gives bullets their start
  (docs/bullet-muzzle-start-plan.md).
- **A body with few states exists: the robot** (`ROBOTNOWEAPON`): 10 surface
  rows (`Animation_Control.cc` 2364-2373), `RUNNING` substituted by its walk
  (2703-2713), its own shooting states `ROBOT_SHOOT` / `ROBOT_BURST_SHOOT`
  chosen in `Soldier_Control.cc` (~2320), and `AM_A_ROBOT` checks keeping it
  out of stances, climbing and the like (48 places).
- **Scripts that fit our frames as they are**: `STANDING` plays frames 1-8-1
  (our idle has 8 frames a direction), `WALKING` frames 1-12 with the
  footsteps (our walk has 12). Only shooting needs new scripts.
- **Death in an explosion exists**: `BODYEXPLODING` (bod_blow.sti, corpse
  `EXPLODE_DEAD`, mapped for the human bodies, `Soldier_Control.cc` ~3366);
  `BLAST_2` in explosion-animations.json is `tilecache/zgrav_c.sti`.
- **Hit zones**: the cursor sets `bAimShotLocation` from the picture's
  thirds (`UI_Cursors.cc` ~600, the crow is already an exception), the
  target height comes from `LOS.cc` (`HEAD_TARGET_POS` / `TORSO_` / `LEGS_`),
  the part hit from the bullet's height (`LOS.cc` ~1925), the AI's choice of
  a head shot in `Weapons.cc` (~818-870).
- **The cheat keys**: `HandleModAltCheats` (`Turn_Based_Input.cc`, active
  after CTRL+G): ALT+A/B/Q/P spawn an enemy class at the cursor through
  `I_NEW_BADMERC` / `UIHandleNewBadMerc` (`Handle_UI.cc`). **ALT+0 is free**
  (ALT+9 is the vehicle particle test, ALT+X quits the game).
- **The weapon**: M134 is item 2005 (LMG, AMMO762N, magazine 1000, bursts
  50/100/250); its belts are CLIP762N_1000_HP/AP/SUPER_AP (3074-3076).

## 2. The design

### 2.1 Body and pictures

- A new body type `HEAVYGUNNER`, appended after `TANK_PLAYER4`, set up as
  `BIGMALE` (stats, sounds, AP and walk speed tables, corpse table, editor
  list) except what follows.
- Three surfaces appended after `TANKPL4_DIE_NW`: `HG_IDLE`, `HG_WALK`,
  `HG_FIRE`, files `anims/heavy_gunner/<size>/hg_idle.sti` etc. (the PNGs
  load), structure: big male's standing JSD (one storey; enough with one
  "Body" zone).
- **The size test without copying files**: game.json
  `"heavy_gunner": { "graphics": "x1_3", ... }` picks the folder
  (`x1_3`, `x1_5`, `x1_7`, `x2`; all four installed side by side); change and
  restart (D4).
- Body rows: `STANDING` -> HG_IDLE, `WALKING` -> HG_WALK, the two new
  shooting states -> HG_FIRE, `BODYEXPLODING` -> BODYEXPLODE (corpse
  EXPLODE_DEAD).

### 2.2 States

- `RUNNING` (and every other move: sneak, swat) -> `WALKING`, as the robot.
- New states `HG_SHOOT` and `HG_BURST_SHOOT` (Animation_Control enum and
  `gAnimControl` rows copied from `ROBOT_SHOOT` / `ROBOT_BURST_SHOOT`,
  scripts in animation-scripts.json, the wholeTable checksum by
  tools/animation_scripts/export_ja2bin.py --checksum):
  - `HG_SHOOT`: frames 1-8 once, `FIRE` on frame 1;
  - `HG_BURST_SHOOT`: the 8 frames looping, `MUZZLE_FLASH` / `BURST_CHECK` /
    `FIRE` on every odd frame (the flash frames of the art), until
    `BURST_CHECK` ends the burst (to be checked: a long burst, 50-250
    rounds, must leave the loop at its last round, not after a fixed
    count as the robot's script does).
- The shooting state chosen in `Soldier_Control.cc` beside the robot's;
  ready / aim / end-aim states (`READY_RIFLE_STAND` and the like) fall to
  `STANDING` (it fires from its idle, as the robot).

### 2.3 What it never does

One helper `IsHeavyGunner(s)` (body `HEAVYGUNNER`), used where the robot's
`AM_A_ROBOT` refuses the same things, so the player's keys, the cursor and
the AI never ask for them:

- stance changes (crouch, prone, crawl), running, jumping, climbing roofs,
  fences and windows, throwing and lobbing, knife and punch attacks,
  picking up / swapping weapons, opening doors with a kick, swimming
  states (deep water: it does not enter);
- the AI: no stance changes for cover, no climbing, no grenades or other
  weapons, no scavenging, no running away to cover by crouching; it fires
  its one weapon like a gun (the Elite Heavy's rule) and walks.

### 2.4 Hits and death

- **Hit reactions: none.** A hit does its damage, blood and sound; the soldier
  stays in its current animation (no flinch, no fall, no knock-back from
  explosions, no `CHARIOTS_OF_FIRE`).
- **Death**: a visual `BLAST_2` (zgrav_c.sti) on its tile, **no damage**
  (D6), and `BODYEXPLODING` (bod_blow.sti, corpse `EXPLODE_DEAD`) whatever
  killed it. bod_blow.sti is a normal-sized merc's picture: the soldier's
  last frame is replaced by a smaller exploding body inside the blast
  (accepted as the analysis says: existing graphics).

### 2.5 One "Body" zone

As in the analysis (section "One aiming zone"):

1. `UI_Cursors.cc`: the aim is always `AIM_SHOT_TORSO`, the text "Body" (a
   new string in every language).
2. `LOS.cc`, the torso target height: game.json
   `"heavy_gunner": { "bullet_height": ... }` instead of the usual torso
   height (D7: by default 127 x the size, at most 255).
3. `LOS.cc`, the part hit: always the torso.
4. `Weapons.cc`: the AI never aims at its head.

### 2.6 The cheat key: ALT+0

After CTRL+G (cheats on), **ALT+0 spawns one heavy minigunner at the
cursor**, the fastest way for every test:

- through `I_NEW_BADMERC` as ALT+P does: an enemy of the Elite Heavy class
  (D2), counted in the sector as an elite (so the strategic counts stay
  right), then:
- body `HEAVYGUNNER`; kit replaced: the M134 in the hand loaded with a
  1000-round belt (CLIP762N_1000_AP), one spare belt, Spectra helmet and
  vest (as the Elite Heavy), nothing else (no knife, grenades, other
  guns);
- in the permanent cheat list, beside ALT+A/B/Q/P (the user's rule: spawn
  keys stay for good).

### 2.7 Game data

- The packed files into `E:\JA2_Release1\Data\anims\heavy_gunner\x1_3`
  .. `x2` (new folders, `cp -n`, every copy checked by cmp).
- game.json (repo and, after comparing, Release1):
  `"heavy_gunner": { "graphics": "x1_3", "bullet_height": 0 }`
  (0 = from the size).

## 3. Stages (each built, tested and checked in the game)

1. **Body, pictures, cheat key**: the body type in every table, the three
   surfaces, the game.json size switch, ALT+0. Check: it appears, stands
   and walks (running substituted) in 8 directions at every size.
   DONE (2026-12-13, game-verified): body `HEAVYGUNNER`
   (enums.cc, enums.lua, body schema, AP table, walk speed, editor name,
   palette: none), surfaces `HG_IDLE` / `HG_WALK` / `HG_FIRE`, their folder
   from game.json `"heavy_gunner": { "graphics": "x1_3" }`
   (InitAnimationSystem), the big male's structure; every state copies the
   big male's surfaces (so a state without its own pictures shows a big
   male, never a missing picture) and STANDING / WALKING / RUNNING take
   HG_IDLE / HG_WALK; RUNNING and SWATTING are substituted by WALKING;
   `TacticalCreateHeavyGunner()` (Soldier_Create.cc: Elite Heavy class, the
   kit of 2.6); ALT+0 (`gfNewBadMercHeavyGunner`, UIHandleNewBadMerc). The
   four sizes installed in `E:\JA2_Release1\Data\Anims\heavy_gunner`.
   Until stage 2 it fires with the big male's pictures.
2. **Shooting**: the two states, scripts and checksum, the shooting state
   choice, the muzzle points. Check: single shots and long bursts, bullets
   from the muzzle, the flash, the barrels turning.
   DONE (2026-12-13, game-verified): states `HG_SHOOT`
   (100 ms a frame) and `HG_BURST_SHOOT` (40 ms a frame), scripts in
   animation-scripts.json: the single shot on frame 1 (the art's flash) and
   2; the burst four shots on the flash frames 1, 3, 5, 7, each followed by
   the next frame, burst check and shot end. A longer burst loops at the
   last shot's SHOT_END (case 477) back to the table's first MUZZLE_FLASH,
   not only its last shot, so the barrels go on turning and every round is
   checked (length, ammunition, jam). `SelectFireAnimation` picks them for
   the body; like the robot it has no ready animation (it fires once
   turned) and ends a burst in STANDING. A 250-round burst takes about
   20 s (500 frames at 40 ms).
   MAX_ANIMATIONS (the script table's rows) raised from 320 (ja2bin.dat's)
   to 400 for the new states.
3. **Limits and AI**: `IsHeavyGunner` in the stance / climb / throw / run
   paths and in the AI. Check: fights with it in turns and in real time
   (no stance changes, no climbing, no grenades, no running, no picture
   missing in any state it reaches).
   DONE (2026-12-13, game-verified), at three narrow
   gates instead of every robot check:
   - stances: `InternalIsValidStance` (beside the robot) and
     `ChangeSoldierStance` itself refuse every stance but standing, so no
     path of the AI or the game (cover, hits, shots) makes it crouch or lie;
   - movement: the AI's `DetermineMovementMode` always gives WALKING (and
     the animation substitutes RUNNING / SWATTING, stage 1); fences and
     water are refused to it as to every body that is not a merc's
     (PathAI);
   - decisions: `HeavyGunnerMayDo` at the end of `DecideAction` turns
     into AI_ACTION_NONE what it never does: a stance change but to
     standing, climbing (to / on roofs, down a level), throwing, knives,
     lowering the gun, cowering, aid, picking up / dropping items,
     detonators, panic triggers. Doors stay allowed (the AI's way through
     a building): opening one still shows a big male until its pictures
     exist. Unit test DecideAction.heavyGunnerMayDo.
4. **One "Body" zone**: the cursor text, the bullet height, the part hit,
   the AI's aim. Check: bullets hit the middle of the figure at 1.3 and 2.0.
   DONE (2026-12-13, game-verified):
   - the cursor always aims at the torso and shows "Body"
     (`BODY_HIT_LOCATION_STR`, appended to TacticalStr in the 9
     translation files: Body, Ciało, Körper, Corps, Corpo, Lichaam, Тело,
     身体; TacticalStr_SIZE 140 -> 141);
   - `CalculateSoldierZPos`: its head, legs and target positions are its
     torso's, and a standing one's torso height is game.json heavy_gunner
     "bullet_height"; 0 (the default): 127 x the size read from the
     graphics folder name (x1_3 1.3, x2 2.0), **at most 175** -- D7 said
     255, but a standing soldier's structure (the big male's JSD) ends at
     191, a bullet above it flies over the soldier; higher needs the
     taller structure of a later stage. So 1.3 gives 165, 1.5-2.0 give 175;
     a game.json number must be 31-191;
   - every hit on it is a torso hit (LOS.cc, the part hit);
   - `GetTargetWorldPositions` (Weapons.cc): every shooter, the AI included, aims at its
     torso, whatever aim it chose;
   - unit tests: DecideAction.heavyGunnerBulletHeight (size and height),
     EnemyEquipment.eliteHeavyOnInGameJson (game.json values).
5. **Hits and death**: no hit animations, the blast and the body explosion.
   Check: killed by a gun, by a grenade, by a knife.
   DONE (2026-12-13, game-verified):
   - `EVENT_SoldierGotHit`: after the damage, sound and noise, the
     heavy minigunner plays no hit animation (no flinch, fall, knock-back,
     flying back or burning, whatever the weapon): its attacker is
     released at once as at a hit animation's end, and it goes on with what
     it did (walking, a burst);
   - below OKLIFE it dies (no dying on the ground): `HeavyGunnerDies()`
     puts BLAST_2's animation (tilecache/zgrav_c.sti, explosion-animations
     id 2) and one of its sounds on its tile as a plain animation tile --
     no explosion, so it hurts nobody (D6 A) -- and starts BODYEXPLODING
     (bod_blow, corpse EXPLODE_DEAD); once only;
   - `SoldierCollapse` (bleeding, gas, out of breath): below OKLIFE the
     same death, else it gets its breath back (it never falls);
   - `CheckForAndHandleSoldierDyingNotFromHit` (death by bleeding, gas,
     electricity): the same death;
   - unit test: its BODYEXPLODING surface and corpse.
6. **Docs and the size choice**: the plan's status; the user picks the size
   in the game.
   DONE (2026-12-13): the user keeps **1.3** (`x1_3`, game.json's default,
   bullets at 165). The other sizes stay in the game data for later tests.

## 4. Decisions

- **D1 Working name**: A `HEAVYGUNNER` body, "Heavy Gunner" in texts (the
  final name later, a text change); B another name now.
- **D2 Soldier class**: A the Elite Heavy class with the new body (stage 1
  needs no class: counts, AI and kit rules exist); B a new soldier class now
  (needed later for militia and strategic placement: stage 7+).
- **D3 Cheat key**: A ALT+0 (free, beside ALT+9); B another key.
- **D4 Size test**: A all four sizes installed, game.json picks one
  (restart); B one size copied over the files at a time.
- **D5 Muzzle flash**: A drawn into the fire frames (as packed now);
  B a separate layer (engine drawing work, later).
- **D6 Death blast**: A visual only, no damage; B a real explosion that
  hurts the soldiers around (a backpack of ammunition going up).
- **D7 Bullet height**: A from the size (127 x size, at most 255), game.json
  may override; B always the game.json number.
- **D8 Hit reactions**: A none (the request); B a short flinch made of the
  idle frames later.

Recommended: all A. **Decided: all A (user, 2026-12-13).**

## 5. Risks

- The long burst script (2.2) is new: the robot's burst has a fixed number
  of shots; a 250-round burst at 8 frames a loop takes many loops (its
  speed is the animation tick; may need a faster tick for this state).
- The `AM_A_ROBOT` places are a guide, not the full list: a missed path
  can start a state the body has no pictures for (the game falls back to a
  default surface and may show a wrong picture or assert). Stage 3 checks
  them with the AI in real fights.
- bod_blow.sti is smaller than the soldier (2.4).

## 6. Later stages (not in this plan)

Its own soldier class and strategic placement (garrisons, attacks, by game
progress), militia (promotion or purchase, price), name and portrait,
autoresolve strength, eye height and a taller structure (the analysis's
stage 5), a separate flash layer if D5 B, the walk speed tuned to the
animation's step (feet not sliding).
