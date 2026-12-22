# 2S19 Msta-S: pipeline plan

Date: 2026-12-22. Branch: `Additional_Animations`. Status: **all stages done,
checked in the game by the user 2026-12-22; decisions N1-N8 all A** (the user, 2026-12-22, section 4), with two additions: the wreck in grey
and in **dark green**, and the running gear's marks in **both strengths**.

The road from the generated model `E:/ToBeMerged/Anims/VEHICLES/Artillery/
2S19 Msta-S.blend` to a second self-propelled howitzer in the game, the same in
its layers, rules and look as the M109A6 Paladin
(docs/m109a6-paladin-pipeline-plan.md, docs/m109a6-paladin-indirect-fire-plan.md).

**The main findings**

- **The game needs no new mechanism.** The gun layer, the recoil, the flash, the
  travel lock, the arc, the scatter and the sounds are driven by vehicles.json,
  game.json and the pictures' json files, and kept per turret. New code is only the
  known entries of one more tank: body, profile, vehicle type, wreck.
- The model suits it better than the Paladin's did: the gun lies level (0.1
  degrees), the mantlet is a clean round cover in an open slot, the wheels stand free.
- **The model's gun is too short, by about 2 m** (section 1). The T-90's had the same
  fault and was lengthened (N1).
- A trial on the uncut model (`Artillery/2s19/plan/trial.png`) shows the gun
  lengthened and raised to 30 and 72 degrees. Under the raised gun the slot between the
  turret's cheeks is open: the cover has to go on downwards there, as the wall made for
  the Paladin (B2).
- No new photos are needed for the flash: its recipe is in
  `render_tank_32.py --gun-fire` (style `howitzer`).

## 1. The model (measured 2026-12-22)

| | |
|---|---|
| Objects | one welded mesh `Mesh_0`, 4 353 986 faces, 2 176 439 vertices; no empties |
| Textures | one material, packed 4096 (colour), 2048, 4096 (normal), as the Paladin |
| Size | 1.902 x 0.699 x 0.788 units; front -X, up Z (`hull_front_deg` 90) |
| Hull | x -0.420 ... 0.949 (1.369 units, with the mudguards and the log); real 7.15 m, so **5.22 real metres a unit** |
| Proportions | width 3.65 m against 3.58 m with skirts (+2 %); height to the roof 3.07 m against 2.99 m: no correction needed |
| Gun | the bore at y 0, z 0.067, level; the muzzle at x -0.953; tube radius 0.019-0.025, the fume extractor 0.029 (x -0.63 ... -0.48), the brake 0.033 |
| Gun's overhang | 0.533 units = 2.8 m ahead of the hull; real 11.92 - 7.15 = **4.8 m** |
| Cradle | a sleeve of radius 0.028 from x -0.30 to the turret; above it two recoil cylinders to x -0.18, held by a band at x -0.10 |
| Mantlet | a round cover, its arc's centre about x 0.155, z 0.07-0.08 (radius about 0.12): the trunnion lies on the bore; measured finally in B2 |
| Travel lock | two legs hinged on the front plate at x -0.13, y +-0.115, z -0.09; the clamp holds the gun at x -0.11 |
| Running gear | 6 road wheels a side, r 0.072, **unevenly spaced** (x -0.179, 0.003, 0.180, 0.344, 0.498, 0.655; z -0.294); idler at the front, sprocket at the rear; the skirts hide the track's upper run |
| To remove | the whip antenna and the two thin rods on the commander's cupola |
| Kept | the loading arm at the turret's rear (turns with the turret), the log on the hull |

Real data: 42 t, elevation -4 to +68 degrees, 360 degrees traverse, 152 mm L/47, the
OF-45 shell 43.56 kg, a crew of 5
([Wikipedia](https://en.wikipedia.org/wiki/2S19_Msta-S),
[FAS](https://man.fas.org/dod-101/sys/land/row/2s19.htm)). How the lock folds was not
found in a source.

**The size in the game**: 4.71 game metres a unit (the other tanks' ratio of 0.9025),
packed at 1.3. The hull is then about as long as the T-90's (6.45 against 6.50 game
metres), so probably its **9 x 3** tiles; computed in B2.

## 2. What is reused

| Part | From | Work |
|---|---|---|
| Decimation, cut, empties, colours | Paladin B1, B2 | the scripts with this model's numbers |
| Running gear | T-90 / Paladin B3 | six wheels; **the wheels' pivots at their fitted centres from the start** (`centre_wheels.py`, the T-90's bob of 2026-12-21); worn wheels and dusty links in **two strengths** for comparison in the game (the user, 2026-12-22: on a woodland camouflage the choice may differ) |
| Gun, 32 x 19 elevations, and its shadow | B4 | `--gun 0,72,4`, model entry `'2s19'` |
| Travel lock, 32 x 8 phases | B4 | `--lock` |
| Recoil, 32 x 10 x 8 | B5 | `--gun-recoil 0,72,8` |
| Flash, 32 x 10 x 12 | B5 | `--gun-fire 0,72,8`, the same puffs, times and size **in game metres**: `flash_scale` 0.85 x 4.41 / 4.71 = 0.80 |
| Roof machine gun flash | T-90, Paladin | `--mg-fire` |
| Exhaust, dust, smoke, headlights, lamp glow | all tanks | empties + vehicles.json |
| Arc, scatter, unseen penalty, ARC / DIRECT | E5 | vehicles.json `"gunArc"`, `"gunAim"`: the Paladin's; game.json is common |
| Wreck, grey and dark green | E6 | `pack_wreck.py`, two colours for comparison in the game; dark green as the camouflage instead of the Paladin's brown (the user, 2026-12-22) |

## 3. What is different

- **The gun is longer.** From the turret's axis to the muzzle about 8 game metres
  (the Paladin's 5.5). An elevation step of 4 degrees moves the muzzle about 16 px
  (11), and the gun's frames are up to about 1.4 times as long. `--resolution 1920` may be
  too small for the raised gun: measured before the full render.
- **The travel position is level**: `"gunRest"` 0, `"clear"` 8. The game's rules take
  any step; the unit test gets this case.
- **The recoil**: the tube slides into the cradle's sleeve, the sleeve, the two
  cylinders and the mantlet stay. 0.9 m = 0.172 units; between the sleeve's end and the
  fume extractor there are 0.18 units in the model, more after the lengthening.
- **The lock** has a V shaped splash board in front of it on the plate. Whether it folds
  forward over that or back under the gun is tried in B4 and shown to the user.
- **The exhaust** has an opening in the hull's side at x 0.41, z -0.09, in the model on
  both sides. The real vehicle's engine is the T-72's, with one on the left: the smoke
  comes from the left one.
- **Memory**: only flash sheets of the last two elevations stay loaded, for each
  howitzer. With both in one sector up to four sheets of about 60 MiB.
- **Disk**: the Paladin's work folder takes 7.6 GB, E: has 17 GB free. The full size
  pictures of a finished stage are the first to go if it runs short, after asking.

## 4. Decisions

**Decided by the user 2026-12-22: N1-N8 all A.** Besides: the wreck in two versions, grey
and dark green (not brown); the wheels' and tracks' marks in two strengths, subtle and
stronger, as the Paladin's were.

**N1. The gun's length.** A: lengthened by 2 m to the real one, in the plain parts of the
tube on both sides of the fume extractor, as the T-90's *(recommended: the long gun is
what this vehicle is known by)*. B: as in the model.

**N2. Which vehicle it is.** A: a sixth tank, body TANK_PLAYER6, vehicle type TANK6_CAR,
profile 239, files `2s19_*` *(recommended)*. B: in place of the classic tank 2.

**N3. Elevations.** A: the Paladin's 0-72 in steps of 4, firing at every 8 *(recommended:
the same arcs, range and tests; 4 degrees over the real 68)*. B: 0-68, firing up to 64:
the arcs for near targets need values of their own.

**N4. Ammunition.** A: its own 152 mm shell and calibre, `HE_SHELL_152MM` and
`HOWITZER_152MM`, with the Paladin shell's values (damage 130, radius 12, price 1 500)
*(recommended: the shells are not interchangeable, the weights nearly equal)*. B: the same
155 mm shell for both.

**N5. Colours.** A: the model's green, tan and black camouflage in two versions, its own
and JA2-graded, chosen on previews after B2 *(recommended, as H9)*. B: the desert colour of
the Paladin.

**N6. Crew.** A: 4 seats and the tanks' four roles, as the Paladin *(recommended)*.
B: 5, as the real one: a new role in the crew panel.

**N7. Drive and armour.** A: fuel, travel time, armour and turret speed as the Paladin
*(recommended for full consistency)*. B: by the real weight, 42 t against 29: more fuel
(800 per 100 tiles, 12 a minute), the rest the same.

**N8. The shot's sound.** A: the Paladin's shot, gun motor and lock *(recommended)*.
B: a shot of its own, a little deeper, made by the same script.

The other decisions are the Paladin's, H2-H8 and I1-I10: a 0.9 m recoil, the full lock
that closes when it drives, no firing on the move, no AP for elevating, ARC and DIRECT.

## 5. Stages

Every stage ends with previews; the game is checked by the user; commits on request.

| Stage | Content |
|---|---|
| **B1** | work copy, 600 000 faces, antenna and rods removed, the gun lengthened (N1), beside the Paladin and the T-90 |
| **B2** | the cut: Hull, Turret, Mantlet with the cradle, Gun, Lock; trunnion, inner wall, empties; checked at 0, 40, 72 degrees from 8 directions; hull, turret, shadows, colours (N5), footprint |
| **E1** | the sixth tank in the game: body, profile, vehicle type, 152 mm gun and shell, data, schemas, tests. All layers but the gun, lock and tracks |
| **B3** | running gear with fixed axles, marks in two strengths, checked wheel by wheel over the 8 phases before the full render |
| **B4** | gun and shadow, lock |
| **B5** | recoil, machine gun flash, the gun's flash |
| **E2** | all layers installed and set in vehicles.json: elevation, lock, recoil, flash, arc |
| **E3** | wreck (grey, dark green), sounds, final data, docs |

**B1 done 2026-12-22** (`Artillery/2s19/`: `b1_decimate.py`, `b1_clean.py`,
`b1_preview.py`; the source .blend untouched):

- 4 353 986 -> 600 000 faces (80 s); 598 302 after the cleaning: `2s19_work_b1.blend`;
- the whip antenna and the two rods with what hung between them removed; the highest
  point is now 0.289 (was 0.405); the short stub on the roof's rear stays;
- the gun lengthened by 0.38 units: the muzzle at x **-1.333**. Two plain parts are
  stretched (x -0.830 ... -0.640 twice, -0.465 ... -0.315 2.27 times); the brake, the fume
  extractor and the cradle keep their shape. The camouflage's spots on the tube are longer,
  without a visible fault;
- beside the Paladin and the T-90 at the game's scale the sizes fit
  (`b1_previews/compare.png`);
- no baked sunlight in the colours (`unlit.png`): the texture is used as it is.

**B2 done 2026-12-22** (`Artillery/2s19/`: `b2_split.py`, `b2_parts.py`,
`b2_export.py`, results in `b2/`):

- cut into Hull 476 125, Turret 99 458, Mantlet 8 235, Gun 6 086, Clamp 3 275 and Lock
  2 355 faces. The trunnion lies on the bore at (0.155, 0.0672), the turret's ring at x 0.226;
- closed with new faces: an inner drum and a shield behind the round cover, the tube under
  the clamp, the sleeve's end, and the deck under the turret (the model has a hole and
  unpainted strips there). Checked at 0, 40 and 72 degrees from 8 directions and with the
  turret turned: no holes;
- the deck plates are joined into the Hull: as objects of their own they stayed in the
  turret's frames (seen and corrected);
- render_tank_32.py has the model `'2s19'` (4.71 m a unit) and is run with
  `--resolution 1920`: the long gun leaves the 1280 px frame;
- new option `--flat-shadow`: the parts flattened onto the ground along the light instead of
  Cycles, which took 40 s a frame here. Direction 9 compared with Cycles at the game's
  size: 12 pixels of 14 248 (hull) and of 8 119 (turret) differ;
- packed at 13/10: `2s19_rot` (widest 260 px), `2s19_tur` (383 px) and their shadows, the
  turret's shadow also without the gun;
- colours: `b2/game_own` (A, the model's, `--saturation 1.0`), `b2/game_own_bright` (A2,
  `--saturation 1.2 --brightness 1.25`), `b2/game_ja2` (B, JA2-graded: the green turns
  brown); `b2/compare_colours.png` beside the Paladin and the T-90;
- footprint `b2/2S19_ROT.JSD` 9 x 3, the same file as `M109_ROT.JSD`;
- nothing installed in the game yet (E1).

**Decided N5 (user, 2026-12-22): both A2 (brighter) and A (darker) go into the game**, the
final choice after the check there. A2 is installed as `2s19_rot` / `2s19_tur`, A as
`2s19_dark_rot` / `2s19_dark_tur`, switched by `"hull"` and `"turret"` in vehicles.json.

**E1 done 2026-12-22**, a new game is needed:

- body `TANK_PLAYER6` (37), surfaces `TANKPL6_*`, vehicle type `TANK6_CAR` (the 13th
  vehicles.json entry), profile 239 `PROF_2S19` "2S19 Msta-S" / "Msta-S", the per-body
  tables, enums.lua, the body-type schema, the editor ("Player Tank 6");
- items 2211 `HOWITZER_152MM` and 4017 `HE_SHELL_152MM` with the calibre
  `HOWITZER_152MM`; values, icons and sound are the Paladin's; the shell is sold by Bobby
  Ray from the same progress. The two howitzers do not take each other's shells;
- armour, fuel, travel, turret speed and seats as the Paladin (N6, N7);
- the exhaust, track and lamp points from the empties (`vehicle_points.py`),
  `muzzleUp` 2.1; the roof machine gun's points in `2s19_tur.muzzle.json`;
- **two colour versions installed**, 10 files each in `Data/Anims/VEHICLES`: `2s19_rot*`,
  `2s19_tur*` (A2, brighter, set) and `2s19_dark_rot*`, `2s19_dark_tur*` (A, darker);
  vehicles.json `"hull"` and `"turret"` together, then restart the game.
  `Data/Anims/STRUCTDATA/2S19_ROT.JSD`;
- `TANK_IN_A9_FOR_TESTING` puts it in A9; the civilian with profile 239 has to be placed
  in the map editor;
- the crew's sight point 2.4 m up, the highest vehicles.json allows (the real cupola is
  higher); 408 unit tests pass, not checked in the game;
- not there yet: the elevating gun and the high arc (E2; until then it fires straight), the
  turning wheels (B3), the lock (B4), the flashes (B5), its wreck (E3; now the classic tank's).

**B3 done 2026-12-22** (work files `Artillery/2s19/b3*`):

- `b3_fit.py`: the wheels' centres fitted on both sides, which agree to 0.001 unit (under
  0.1 px); the axles stand there from the start. `b3_running_gear.py` makes every road
  wheel, the sprocket (14 teeth) and the idler of equal sectors of the model's own wheel, so
  the cycle closes exactly; the track is new, its upper run hidden by the skirts;
- one cycle of 8 phases = four links (136 mm each, the real one 137) = a quarter of a turn
  of a road wheel, 2/7 of the sprocket's, 3/8 of the idler's; `"trackLink": 0.54`;
- **no bob**: `b3_phase_check.py`: no wheel's centre moves over the phases; in the packed
  frames a direction's outline changes by 9 px at most (`b3_check.py`), the hull is where it
  was in E1;
- **two strengths of the marks in both colours**, the hull names in vehicles.json `"hull"`:

  | | subtle (LIGHT 0.45, DARK 0.3, TRACK 0.2) | stronger (0.8, 0.5, 0.42) |
  |---|---|---|
  | brighter, turret `2s19_tur` | `2s19_rot` (set) | `2s19_strong_rot` |
  | darker, turret `2s19_dark_tur` | `2s19_dark_rot` | `2s19_dark_strong_rot` |

- `render_tank_32.py --gear 8` in two halves at a time, then `pack_gear.py` with the
  hull's `--match-colours`; new option `--brightness` as in `pack_frames.py`.

**B4 done 2026-12-22** (work files `Artillery/2s19/b4*`, packed in `b4/game`, `b4/game_dark`):

- the gun, 32 directions x 19 elevations (0 ... 72 by 4), and its shadow, rendered with
  `--resolution 2240`: at 1920 the raised gun is cut off. Smallest margin 99 px;
- **the lock folds forward** onto the V shaped splash board (110 degrees; further it would
  go into the board). Its clamp is an open fork, so nothing opens: the gun rises out of it
  from 0 to 8 degrees, then the frame comes down. Phases 0-2 are therefore the same
  picture. How the real one folds was not found. `b4_lock.py` removes the shreds of the
  gun's skin from the fork; the clamp is empty in 7 frames, hidden behind the turret or gun;
- `pack_gun.py`: `--match-colours`, `--frames-from`, `--saturation`, `--brightness` as in
  `pack_gear.py`; without them the Paladin's lock comes out byte for byte the same;
- both colours: `2s19_gun` / `2s19_dark_gun` (widest 239, tallest 238 px), the turret
  without the gun, the lock for all four hull names;
- checks (`b4_final.py`): turret + gun at 0 degrees against B2's whole turret: the outline
  differs by 4 px at most, the shadow's by 2; the muzzle points lie within 1 px of the
  gun's end in all 608 frames; one palette with the hull;
- **not installed**: the turret without the gun needs E2's settings: `"gunRest"` 0,
  `"gunLock"` with `"clear"` 8.

**B5 done 2026-12-22** (work files `Artillery/2s19/b5*`, packed in `b5/game`, `b5/game_dark`):

- **the recoil**: 32 directions x 10 elevations x 8 frames, `--resolution 2240`, the tube
  slides up to 31 px back into the sleeve, the mantlet and the two cylinders stay;
- **the gun's flash**: the Paladin's own (`--gun-fire 0,72,8 --resolution 4608 --samples 8`),
  12 frames in 10 sheets; at the same pose 212 x 162 px against its 211 x 161. The user's
  photos were not needed again. Full colour, so the same for both colours of the vehicle;
- **the machine gun's flash**: 32 x 4 frames, widest 40 px;
- the times of all three are the Paladin's;
- **the recoil's sheet was too big for the game**: 13851 x 6477 = 89.7 million pixels, and
  `PNG.cc` refuses more than 67.1. `pack_gun.py` now lays a sheet over the limit out by the
  frames' height (8000 x 4349, half the limit), and stops if that is not enough. The
  Paladin's sheets, packed again, are byte for byte the same;
- checks (`b5_final.py`, `b5_edge.py`): no empty or cut frame of 6 528, the flash begins at
  most 4.5 px from the muzzle, the last recoil frame's box within 2 px of the gun at rest;
- **not installed**: with E2, as B4's files.

**E2 done 2026-12-22** (checked in the game):

- vehicles.json: `"gun"` 2s19_gun with the Paladin's `"gunStepMs"`, `"gunAim"`, `"gunArc"`
  and sounds; `"gunRest"` 0 and `"gunLock"` `"clear"` 8 are its own. No code was needed;
- installed in both colours: the turret without the gun (E1's pictures in
  `2s19/e2/backup_e1_turret`), the gun with its shadow, recoil and ten flash sheets, the
  machine gun's flash, the lock for the four hull names. The darker colour is set by
  `"hull"`, `"turret"` **and `"gun"`** together (`2s19_dark_*`);
- unit tests: the settings, and the lock's way there and back with rest 0 and clear 8.

**Chosen after the check in the game (user, 2026-12-22)**: the **brighter** colours
(`2s19_rot`, `2s19_tur`, `2s19_gun`), the **subtle** marks on the running gear (`2s19_rot`)
and the **grey** wreck (`2s19_wreck`). These were already set in vehicles.json; the other
variants stay available as files.

**E3 done 2026-12-22** (checked in the game; the last stage):

- **the wreck** (`2s19/wreck/e3_2s19_wreck.py`, made from the Paladin's; `run.sh`, `pack.sh`):
  the charges in the turret's rear burnt, the roof over them blown off, a black inside; the
  turret turned 24 degrees, the gun sunk to -3 degrees; tracks on, wheels' rubber black.
  `--resolution 2240`, the shadow with `--flat-shadow`;
- in two colours to compare in the game (the user, 2026-12-22): **grey** `2s19_wreck` (set)
  and **dark green** `2s19_wreck_green`, whose paint is left green in the material itself.
  Both `--match-colours b2/base_colour.png --brightness 1.0`, saturation 0.15 and 1.6;
  vehicles.json `"wreck"` chooses. Footprints `tilecache/2S19_WRECK.jsd`,
  `2S19_WRECK_GREEN.jsd` (= 2S19_ROT.JSD);
- code: corpse `MSTA_DEAD`, dying surface `MSTA_DIE`;
- the sounds are the Paladin's (N8) and the data as in E1 and E2 (N7): nothing to change;
- docs/vehicles-current-implementation.md section 21.

Shorter than the Paladin's: its stages E2 to E5 are code that is there already.

After E1 a new game is needed, and the user places the civilian with profile 239 in A9 in
the map editor, as for the other tanks.

## 6. Risks

- **The cut round the mantlet**: one welded skin, nothing behind it; the slot between the
  turret's cheeks opens under the raised gun (seen in the trial) and above it, so the cover
  must reach both ways.
- **The lock's clamp and the cylinders' band** are welded together at x -0.10: the
  cut there needs new faces.
- **Camouflage on the lengthened tube**: the pattern is stretched there; checked in B1.
- **Dark colours**: the model is darker than the Paladin; the wheels' marks must stay visible
  in shadow (`brightness`, judged in B2 and B3).
- **Render time**: the Paladin's flash took 38 minutes, and only without shadows; look
  for ERROR in the log after every render.
- **Testing switches**: `TANK_IN_A9_FOR_TESTING` and `CARS_IN_A9_FOR_TESTING` back to 0
  before the merge.
