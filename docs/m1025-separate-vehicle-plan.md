# The M1025: the 3D Hummer as a vehicle of its own, beside the classic Hummer

Status: COMPLETE (M-1 to M-5 done, game-verified 2026-12-14); PLAN written 2026-12-14 (Remote Control mode); **decided by the user
2026-12-14: D1 B (as specified below), D2-D8 A**.
After docs/hummer-3d-pipeline-plan.md and docs/hummer-wreck-plan.md (all
their stages coded, not checked in the game yet).

## 1. Goal

Two Hummers in one game, each with its own profile number, both able to be
in the game at the same time:

- the **classic Hummer**: the original JA2 vehicle (profile 160
  `PROF_HUMMER`, the quest Hummer of L10, the 2D pictures `hummer2.sti`);
- the **M1025**: the 3D Hummer made in Blender (its pictures, roof turret
  with the M2, turning wheels, lamps, exhaust and dust, shadow, burnt
  wreck), with a new profile **237 `PROF_M1025`**.

## 2. How it is now (why there is only one Hummer)

- **One vehicle type**: `HUMMER` (src/game/Tactical/Vehicles.h) has one
  profile in vehicles.json (`PROF_HUMMER` = 160). The profile is the
  vehicle's identity in the strategic layer (sector, OKUseVehicle,
  inventory), so two vehicles of one type would share it: each Hummer must
  be its own vehicle type (as each of the four tanks, docs/four-tanks-plan.md).
- **One body**: `HUMVEE`. Its surfaces `HUMVEE_BASIC` (`hummer2.sti`),
  `HUMVEE_TURRET` (`hummer2_tur.sti`), `HUMVEE_DIE` (`hm_wrek.sti`), the new
  `HUMVEE3D_DIE`, the footprint `HUMMER2.JSD` (HMMV.JSD as the fallback),
  the turret layer row `{ HUMVEE_BASIC, HUMVEE_TURRET, HUMVEE }`.
- **The pictures share names**: the 3D files `hummer2.png`, `hummer2_tur.png`
  (+ `_trk`, `_lgt`, `_shd`, `_tur_shd`, `_tur_mgf`) lie next to the classic
  `hummer2.sti`; a PNG always replaces the STI of its name, so today the
  classic Hummer's pictures are gone from the game.
- **The rules ask for profile 160 or body HUMVEE** in these places:
  - turret and 3D look: `HasVehicleTurret` (Soldier_Control.cc),
    `IsPlayerTurretHummer`, `IsTurretHummer` (Vehicles.cc),
    `VehicleTurretSurface`, `IsModelHummer`, `CorpseBrightness`
    (`getVehicle(HUMMER)`) (Animation_Data.cc); game.json `hummer_turret`;
  - strategic and quests: `OKUseVehicle` (`FACT_OK_USE_HUMMER`),
    `FACT_VEHICLE_PRESENT` (Quests.cc), `NPC_ACTION_FILL_UP_CAR`
    (Interface_Dialogue.cc);
  - panels: `IsHummerSoldier`, the Hummer's details texts
    (Interface_Panels.cc `DrawHummerDetailsTexts(..., HUMMER)`), the big team
    panel's rank, the map screen's inventory panel (MapScreen.cc);
  - body tables: AP maximum, the height table, the animation surfaces and
    corpse, Soldier_Create.cc (body -> vehicle type, the vehicle bodies),
    Scheduling.cc, Soldier_Control.cc, Rotting_Corpses.cc (2 directions),
    Vehicles.cc (cars with a cargo), the editor (body list and name), the
    test cheat in Turn_Based_Input.cc.

## 3. The design (recommended)

### 3.1 Vehicle type, profile, body

| Vehicle    | Type          | Profile          | Body      | Look                               |
|------------|---------------|------------------|-----------|------------------------------------|
| Hummer     | `HUMMER`      | 160 `PROF_HUMMER`| `HUMVEE`  | classic 2D (D1)                    |
| M1025      | `M1025_CAR`   | 237 `PROF_M1025` | `M1025`   | the 3D model, turret, wheels, wreck |

- `M1025_CAR` appended at the END of the vehicle type enum and vehicles.json
  (the order is stored in saves); the body `M1025` appended at the end of
  the body enum (maps store body numbers: append only).
- Profile 237 is free (vehicles use 230-236). Its entry in
  mercs-profile-info.json like `PROF_TANK4`'s, with its name (D8), and in
  enums.cc / scripts/enums.lua.
- The M1025's vehicles.json entry takes over everything the 3D work put
  into the Hummer's: `turretStepMs`, `effects` (diesel exhaust, wheel dust,
  `trackLink`, lamps), the brightness rule, armour, seats, fuel. The classic
  Hummer's entry goes back to its original values (no effects, D1).

### 3.2 Own files (the pictures stop hiding each other)

The M1025's files get their own names, so `hummer2.sti` shows again:

| Today                                   | M1025                                  |
|-----------------------------------------|----------------------------------------|
| `anims/vehicles/hummer2.png` (+ .json)  | `anims/vehicles/m1025.png`             |
| `hummer2_trk`, `_lgt`, `_shd`           | `m1025_trk`, `m1025_lgt`, `m1025_shd`  |
| `hummer2_tur.png` (+ `.sti`, offsets, muzzle, `_shd`, `_mgf`) | `m1025_tur.*`  |
| `anims/corpses/hummer2_wreck.png`       | `anims/corpses/m1025_wreck.png`        |
| `anims/STRUCTDATA/HUMMER2.JSD`          | `anims/STRUCTDATA/M1025.JSD`           |
| `tilecache/HUMMER2_WRECK.jsd`           | `tilecache/M1025_WRECK.jsd`            |

New surfaces `M1025_BASIC`, `M1025_TURRET`, `M1025_DIE` (the wreck picture,
8 directions; `HUMVEE3D_DIE` is renamed to it), a turret layer row
`{ M1025_BASIC, M1025_TURRET, M1025 }`, the footprint row for `M1025`, the
corpse `HUMMER3D_DEAD` renamed `M1025_DEAD`. The hull layers (`_trk`,
`_lgt`, `_shd`) are found by the surface's file name, so they follow by
themselves. The classic Hummer: `HUMVEE` back to `HMMV.JSD`, its wreck
`hm_wrek.sti` (2 directions), the test for a "model Hummer" removed (the
M1025 is the model by its body).

In the game data: the installed `hummer2*.png` / `hummer2_tur*` files are
copied under the new names, then the 3D ones moved out of
`E:/JA2_Release1/Data/Anims/VEHICLES` to a backup folder (the classic
`hummer2_tur.sti` etc. come back from `backup_hummer_before_3d_2026-12-14`
if D1 is B).

### 3.3 Rules by body, not by profile 160

- A helper `IsHummerBody(body)`: `HUMVEE` or `M1025`; used where the rule
  is "a Hummer-like car" (AP, height, cargo, 2-direction corpses for the
  classic one only, scheduling, editor).
- The turret, the 3D look, the wreck and its brightness: by body `M1025`
  (and the classic Hummer's turret only if D1 is B).
- `IsHummerSoldier` / the panels: the M1025 uses the Hummer's panels,
  Armament box and inventory layout (driver + gunner roles as now); its
  name in the panel is its profile's name (as the tanks').
- Quests and dialogue (D4, D5).

### 3.4 Where they are

- Classic Hummer: as in the original game (L10, after its quest,
  `FACT_OK_USE_HUMMER`).
- M1025: its profile's start sector (D3). Testing switch
  `CARS_IN_A9_FOR_TESTING`: both Hummers in A9, each on its own grid number
  so their footprints (7 x 3) do not overlap; its placement added in code
  as the tanks' are.

### 3.5 Saves

No save compatibility (project rule): new vehicle type, body and profile
mean a new game.

## 4. Decisions for the user

**D1 - the classic Hummer's look**
- A: the original JA2 Hummer: `hummer2.sti`, no turret, unarmed, `HMMV.JSD`,
  its old wreck (the M1025 is the armed one). **(recommended)**
- B: the original pictures with the 2D roof turret from
  docs/hummer-turret-plan.md (files in `backup_hummer_before_3d_2026-12-14`),
  game.json `hummer_turret` keeps switching it.

**D2 - the body**
- A: a new body type `M1025` with its own surfaces and footprint (as the
  tanks; the engine ties pictures to bodies). **(recommended)**
- B: one body `HUMVEE`, pictures chosen by profile at every lookup (a second
  lookup in every place that reads the body tables; more risk).

**D3 - the M1025's start sector in the campaign**
- A: for now only the A9 testing switch; its campaign place decided later
  (its profile sector left empty). **(recommended)**
- B: a sector given now (please name it).

**D4 - may mercs get into the M1025 at once?**
- A: yes, as the Jeep and the tanks (no fact). **(recommended)**
- B: only after the Hummer's quest (`FACT_OK_USE_HUMMER`) as the classic one.

**D5 - quests that ask "is the Hummer here?"** (`FACT_VEHICLE_PRESENT`,
the NPC's "fill up the car")
- A: the classic Hummer, the ice cream truck and the M1025 all count.
  **(recommended)**
- B: only the classic Hummer and the ice cream truck (as the original).

**D6 - the file names**
- A: `m1025*` as in 3.2. **(recommended)**
- B: other names (please give them).

**D7 - the tools and docs**
- A: the scripts' defaults and the docs' file names updated to `m1025`
  (render_tank_32.py model stays `hummer`; the docs keep their history, a
  note says where the files went). **(recommended)**
- B: leave the tools and docs as they are.

**D8 - the M1025's name in the game**
- A: "M1025". **(recommended)**
- B: "M1025 HMMWV" or another (please give it).

### The user's decisions (2026-12-14)

- **D1 B**, in the user's words: the classic Hummer keeps its look as it is
  (the original pictures with the 2D roof turret of
  docs/hummer-turret-plan.md) and becomes a vehicle of its own with **all the
  functions it has today**: the roof turret and its M2/MINIMI, the Driver and
  Gunner roles, the Armament box, turret control and firing with flashes,
  game.json `hummer_turret`. Read as also keeping the effects it has today
  by data (exhaust, dust, head lamp cones): their points are measured again
  on the 2D pictures, as for the classic tank (docs/classic-tank-effects-plan.md);
  the picture-only layers (turning wheels, lamp glow, shadow, the burnt wreck,
  the day/night brightness) stay the M1025's, made from the model. The classic
  turret's files come back from `backup_hummer_before_3d_2026-12-14` as
  `hummer2_tur.*`.
- D2-D8: A (new body `M1025`; only the A9 testing switch for now; mercs may
  get in at once; the M1025 counts for the quests; files `m1025*`; tools and
  docs updated; name "M1025").

So both Hummers have a roof turret: the turret rules go by "a Hummer body with
a turret file" (`HUMVEE` + `hummer2_tur`, `M1025` + `m1025_tur`), two turret
layer rows.

## 5. Stages

### M-1: vehicle type, profile, body (half a day)
`M1025_CAR`, `PROF_M1025` 237 (mercs-profile-info.json, enums), body
`M1025` (body enum, editor list and name, Soldier_Create.cc body <-> type,
AP and height tables), vehicles.json: the M1025 entry with the 3D values,
the Hummer's entry back to the original; A9 testing placement; unit tests
(the entry, the profile, the type by body); build and tests.

**Done 2026-12-14** (not checked in the game): body `M1025` appended
(Animation_Data.h, enums.cc, enums.lua 35, body-type schema, editor list and
name "M1025", walk speed and AP tables, footprint row `HUMMER2` for now, the
Hummer's surfaces and corpse copied to it at the start until M-2), helper
`IsHummerBody()` (HUMVEE or M1025) in the vehicle-body lists (Soldier_Create
twice, Scheduling, Soldier_Control, Vehicles.cc IsDrivingVehicleBody,
Rotting_Corpses, the JSD fallback); vehicle type `M1025_CAR` appended
(Vehicles.h; Soldier_Create body -> type); profile 237 `PROF_M1025`
(mercs-profile-info.json, names "M1025"); vehicles.json: the M1025 entry with
the 3D values (effects, turret speed, the brightness rule), the classic
Hummer's entry keeps its turret speed, its effects left out until M-3;
`CorpseBrightness()` reads the M1025's entry; CARS_IN_A9_FOR_TESTING puts the
M1025 in A9. Unit tests (profiles 237/160, turret speeds, the effects now the
M1025's, the body's footprint, IsHummerBody); build ok, 387 tests passed.
Until M-2/M-3 the M1025 shows the same pictures as the classic Hummer and has
no turret (the turret rules still ask for profile 160).

### M-2: own files and surfaces (half a day)
The surfaces and footprint of 3.2, the turret layer row, the corpse
`M1025_DEAD` and dying surface; the classic Hummer back to `HMMV.JSD` and
`hm_wrek.sti`, its 2D turret files back from the backup (D1 B); the game data copied under the
new names, the 3D `hummer2*` files moved to a backup (check with cmp); unit
tests; build and tests.

**Done 2026-12-14** (not checked in the game): surfaces `M1025_BASIC`
(`anims/vehicles/m1025.sti`, a PNG), `M1025_TURRET` (`m1025_tur.sti`) and
`M1025_DIE` (`anims/corpses/m1025_wreck.sti`; was HUMVEE3D_DIE), all full
colour; the turret layer row `{ M1025_BASIC, M1025_TURRET, M1025 }` (always on;
game.json hummer_turret switches only the classic Hummer's); the M1025's
own surface rows (stand, walk, shots, VEHICLE_DIE -> M1025_DIE) and corpse
`M1025_DEAD` (was HUMMER3D_DEAD) in the tables, so VehicleWreckType() and
VehicleDieSurface() are gone; footprints: HUMVEE back to `HMMV.JSD`, M1025
`M1025.JSD` (HMMV without the file); `IsModelHummer()` is now "body M1025"
(the day/night brightness, the map light rule, the wreck's brightness);
the hull layers `_trk`, `_lgt`, `_shd` follow the file name by themselves.
Unit tests `AnimationData.HummerStructure`, `AnimationData.M1025Files`,
`AnimationScripts.hummerSurfaces`.
Game data (`E:/JA2_Release1/Data`): every 3D `hummer2*` file copied under
the `m1025` name (`Anims/VEHICLES/m1025*.png/.json/.sti`, `m1025_tur.*`,
`Anims/STRUCTDATA/M1025.JSD`, `tilecache/M1025_WRECK.jsd`,
`Anims/corpses/m1025_wreck.png`), the old names moved to
`E:/JA2_Release1/backup_hummer2_3d_before_m1025_2026-12-14` (all cmp ok),
the classic turret `hummer2_tur.*` (png, sti, offsets, muzzle, `_mgf.sti`)
back from `backup_hummer_before_3d_2026-12-14`. The classic Hummer now
shows `hummer2.sti` from the game's archive with its 2D turret.
Until M-3 the M1025 has no turret (the rules still ask for profile 160).

### M-3: rules (half a day)
The places of section 2 by body (3.3), both Hummers' turrets (D1 B), the
quests (D4, D5), the panels' names; the classic Hummer's effect points
measured on its 2D pictures (D1 B); unit tests; build and tests.

Done (2026-12-14, not checked in the game yet):
- `HasVehicleTurret`: the classic Hummer (body `HUMVEE`, profile 160) by
  game.json `hummer_turret` as before, the M1025 always when its
  `M1025_TURRET` pictures load; `VehicleTurretSurface` for both bodies.
- `IsHummerVehicleType` (`HUMMER` or `M1025_CAR`) for the turret, roles,
  tactical driving and `IsHummerSoldier`; the Hummer panel is built for the
  selected type (`UpdateHummerSMPanelSurface`), the map inventory's Hummer
  panel likewise; the M1025 ranks with the Hummer in the big team panel and
  shows its profile's nickname.
- Quests: `FACT_VEHICLE_PRESENT` also true with the M1025 on the team, and
  `NPC_ACTION_FILL_UP_CAR` fills the M1025 when no Hummer or ice cream truck
  needs it; `OKUseVehicle` lets the M1025 be used at once (D4).
- The classic Hummer's effects: the M1025's points scaled to HUMMER2.STI's
  footprint, fitted on its 32 frames (4.15 x 2.1 tiles against 5.55 x 2.5),
  `unitsPerMetre` 10, and a new `"effects"` field `pictureShift` [-4, 4]
  (screen pixels: the 2D picture's ground middle lies off the vehicle's
  place), added to every exhaust, dust, lamp and shot point; checked by
  drawing the points on the frames (dust at the tyres, lamps in the grille).
- Tests: effects parsing (`pictureShift`), the classic Hummer's effects,
  `IsHummerVehicleType`; 388 pass.

### M-4: tools and docs (an hour)
D7; this plan's "done" notes.

Done (2026-12-14): `pack_wreck.py` usage and help name `m1025_wreck`;
`render_tank_32.py` model `hummer` stays, its comment says to pack as
`m1025*`; notes at the top of docs/hummer-3d-pipeline-plan.md and
docs/hummer-wreck-plan.md list where the files went (their text keeps the
history); docs/vehicles-current-implementation.md section 15 describes both
Hummers. The classic turret's docs (docs/hummer-turret-plan.md,
docs/blender-render-settings.md section 9) keep `hummer2_tur`: it is the
classic Hummer's turret.

### M-5: check in the game (the user)
Done: game-verified by the user 2026-12-14 (both Hummers, the M1025's
turret and effects, its wreck).

A new game, both Hummers in A9: the classic one with its old pictures, the
M1025 with the 3D ones; drive both, the M1025's turret, lamps (SHIFT+H),
dust and exhaust, the wrecks of both; the classic Hummer's quest in L10 if
wanted.

About 1.5-2 days of work.

## 6. Risks

- Many small places know "the Hummer" (section 2): a missed one shows as the
  M1025 behaving as a plain car (no turret, wrong panel); the unit tests
  check the tables, the game check the rest.
- Sector maps store body numbers: `M1025` is appended, no original map holds
  it; it is placed by code (testing) or by the editor later.
- The classic Hummer's look has not been seen since the 3D files went in:
  its pictures must be checked again (D1).

## 7. Later: desert palette (2026-12-14, the user: variant A)

The user asked for a browner, desert look like a photo of a tan HMMWV, the
palettes only (no change of contrast, light or pattern). The Humvee cut
out of the photo (`K:/JA2v1-14_Data/VEHICLES/hummer/m1025_colour/
m1025_photo.png`, mean colour 108,91,74; the M1025's hull + turret pixels
108,99,83): channel gains that move the M1025's mean chromaticity to the
photo's, (1.062, 0.974, 0.946), applied to every palette entry of
`m1025.png`, `m1025_trk.png` and `m1025_tur.png` (not 0, 254, 255), each
entry then scaled back to its own luminance, so every pixel keeps its
brightness; the pixels (indices) are unchanged. Variants A (the full
gains), B (60 %), C (180 %): `m1025_colour/compare.png`; **A chosen**,
installed in `E:/JA2_Release1/Data/Anims/VEHICLES` (the old files in
`E:/JA2_Release1/backup_m1025_before_palette_2026-12-14`). The shadow,
lamp glow, MG flash, wreck and the fallback `m1025_tur.sti` unchanged.
Checked in the game by the user 2026-12-14.

Then (the user, same day): the classic Hummer's colours. From the 130
colours HUMMER2.STI's pixels use (mean 67,50,16, luminance 51 against the
M1025's 100), from the original files of the backup: D the classic tint at
the M1025's brightness, E each entry the classic colour of the nearest
luminance, F the classic colours with their brightness (each entry by its
luminance's percentile among the M1025's hull + turret pixels to the
classic colour at the same percentile of the classic pixels):
`m1025_colour/compare_classic.png`. **F chosen** and installed over A (A
stays in `m1025_colour/P100`, F in `m1025_colour/F_classic_exact`).
Checked in the game by the user 2026-12-14.

## 8. Later: the wheels seen turning (2026-12-21)

**Not checked in the game yet.** The wheels turned but looked still: a plain
black tyre, a rim alike on every side, and the phases in a bad rhythm: the
cycle was a quarter turn (`trackLink` 0.645), the car drives 3/13 m a step, so
the game showed 0, 2, 5, 0, 3, 6. As for the tanks
(docs/m1a2-abrams-pipeline-plan.md, docs/t90-pipeline-plan.md):

- (replaced 2026-12-23 by docs/wheel-marks-standard.md, section 6: 16 phases, a whole turn)
- the 8 phases are now **half a turn** of a wheel, `trackLink` 1.29: 0, 1, 2,
  4, 5, 7;
- ragged patches of dry dust on the tyres, light wear on the rims, the same
  after half a turn, each wheel at its own angle; the wheels' size, the body
  and the colours (variant F of section 7) kept;
- two variants by the new optional `"hull"` of the M1025 in vehicles.json
  (restart the game): `anims/vehicles/m1025.sti` subtle (set),
  `anims/vehicles/m1025_strong.sti` stronger; the same hull, lamps and shadow
  pictures under both names. Only the M1025 takes a `"hull"` (a tank's is in
  its `"tank"` block); without it `m1025.sti` (`InitAnimationSystem`);
- made by `K:/JA2v1-14_Data/VEHICLES/hummer/wheel_marks/wheel_marks.py` on
  `b3/hummer_hull_wheels.blend` (TYRE 0.45 / 0.85, LIGHT 0.25, DARK 0.4),
  `render_tank_32.py --model hummer --gear 8`, `wheel_marks/pack.py`; the
  former `m1025_trk` in
  `E:/JA2_Release1/backup_m1025_trk_before_wheel_marks_2026-12-21`.
