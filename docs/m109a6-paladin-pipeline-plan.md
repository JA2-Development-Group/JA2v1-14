# M109A6 Paladin: pipeline plan

Date: 2026-12-21. Branch: `Additional_Animations`. Status: **plan, decisions
H1-H10 all A** (the user, 2026-12-21, section 4). **Stages B1, B2, E1, B3,
B4, E2, E3, B5, E4 and E6 done** 2026-12-21 (colours: the JA2-graded variant, H9);
All checked in the game by the user 2026-12-21. E5 (own plan: docs/m109a6-paladin-indirect-fire-plan.md)
COMPLETE 2026-12-21, so the whole Paladin plan is **COMPLETE**.

The road from the generated model `E:/ToBeMerged/Anims/VEHICLES/Artillery/
M109A6 Paladin.blend` to a 155 mm self-propelled howitzer in the game, with
everything the M1A2 and the T-90 have (docs/m1a2-abrams-pipeline-plan.md,
docs/t90-pipeline-plan.md), the turning wheels and tracks of 2026-12-21, and
three new things: **a gun that elevates on its own**, **a deep recoil along the
elevated gun's axis**, and **the travel lock**.

**The main findings**

- The engine has no layer for an elevating gun, but all it needs is built from
  parts it has: the gun becomes a layer of its own, 32 turret directions x N
  elevations, drawn over a turret without a gun. The other tanks do not change.
- The recoil needs no geometry in the game: every frame is rendered with the
  gun moved back along its own bore, so it is right at any elevation and
  direction.
- The travel lock can be a small layer of its own that opens and folds down;
  nothing has to be cut away for good.
- A trial on the uncut model (`Artillery/m109a6/plan/mock.png`: 8, 30, 60, 75
  degrees from three sides, the lock folded) shows all three working from the
  game's camera angle.

## 1. The model (measured 2026-12-21)

| | |
|---|---|
| Objects | one welded mesh `Mesh_0`, 4 363 222 faces, 2 176 033 vertices, one connected part; no empties |
| Textures | one material, packed 4096 (colour), 2048 (metal / roughness), 4096 (normal), as the T-90 |
| Size | 1.901 x 0.682 x 0.847 units; front -X, up Z (as the T-90: `hull_front_deg` 90) |
| Hull | x -0.486 ... 0.783 (1.269 units); real 6.19 m, so **4.88 real metres a unit** |
| Proportions | width 3.33 m against 3.15 m (+6%); height with the machine gun about 3.3 m against 3.25 m: no correction needed |
| Game scale | 4.41 game metres a unit (the T-55's ratio), packed at 1.3: the hull about 205 px long across the screen, the T-55's **9 x 3** tiles |
| Running gear | 7 road wheels a side, the sprocket at the **front**, the idler at the rear, no return rollers: right for the M109 |
| Gun | the bore at y 0, z = 0.0210 - 0.1374 x: raised **7.8 degrees** (the travel position); the muzzle brake's end at x -0.951; tube radius 0.020-0.029, the fume extractor 0.038 (x -0.63 ... -0.51) |
| Mantlet | a bolted box around the tube at x about -0.05, a curved cover behind it that rolls into the roof |
| Travel lock | a frame hinged on the front plate at x -0.46, z -0.08; its cradle holds the tube at x -0.45; the upper clamp is a thin ring, r 0.031-0.044 |
| To remove | two whip antennas (as on the other tanks) |

Real data: elevation -3 to +75 degrees, 360 degrees traverse, a crew of 4 (the
game's tank crew). The recoil's length was not found in a source; section 3.2
proposes a value by eye.

## 2. What is reused and what is new

| Part | Work | New game code |
|---|---|---|
| Hull, turret, shadow, colours | the T-90's scripts with this model's numbers | none |
| Running gear with turning wheels and visible tracks | the T-90's B3 and `wheel_marks.py`, from the start; two strengths | none |
| Exhaust, dust, shot smoke / light, headlights, lamp glow, brightness | empties + vehicles.json | none; muzzle height follows the elevation (3.3) |
| Roof machine gun flash | as the T-90 | none |
| Wreck | as the other tanks (docs/tank-wrecks-plan.md) | its corpse type |
| A fifth tank: body, profile 238, vehicle type, name | as tanks 2-4 (docs/four-tanks-plan.md) | yes, known work |
| **Gun elevation** | new render pass | **yes** |
| **Deep recoil at any elevation** | new render pass | **yes, small** |
| **Travel lock** | new render pass | **yes** |
| **Indirect fire** (H6) | - | **yes, a stage of its own** |

## 3. The new parts

### 3.1 The elevating gun

Blender: the tube, the mantlet box and the curved cover become the object
`Gun` with its origin on the trunnion (the centre of the curved cover's arc,
to be measured in B2; about x 0.05 in the trial). The turret behind gets a dark
inner wall, so that no hole shows when the mantlet turns.

Files:

- `m109_tur.png`: the turret **without** the gun, 32 frames;
- `m109_gun.png`: the gun alone, 32 directions x **19 elevations** (0, 4, 8 ...
  72 degrees), the turret as holdout: from behind, the turret hides the gun
  correctly. 608 frames, each at most about 165 x 160 px. A step moves the
  muzzle about 11 px; a turret step of 11.25 degrees moves it about 32 px, so
  the elevation will look smoother than the turret's turning;
- `m109_gun_shd.png`: the gun's shadow, the same 608 frames.

The palette is the hull's (one shade table serves all layers).

Engine:

- state per vehicle: the elevation step, the wanted one, the lock's phase; saved
  (one byte each; the project's no-save-compatibility rule);
- a clock as the turret's (`TurnTankTurretOnItsOwn`), `gunStepMs` in
  vehicles.json, proposed 60 ms: 0 to 72 degrees in about 1.1 s;
- a shot waits for the turret **and** the gun: one more condition where
  `TurnSoldier` now waits for the turret;
- RenderWorld.cc draws the gun after the turret with its z-strips, shade and
  brightness;
- the mouse test (Soldier_Find.cc), the name above the vehicle (Interface.cc)
  and the joined shadow (`GetVehicleShadowMask`, its key and its 256-mask
  cache) take the gun into account;
- without a `"gun"` in vehicles.json everything is as now.

### 3.2 The recoil

`m109_gun_rcl.png`: the tube moved back along the bore; the mantlet box stays.
Proposed stroke 0.9 m, **three times the tanks' 0.3 m**: about 30 px side on.
The fume extractor is about 2.2 m ahead of the mantlet, so there is room. Eight
frames: 2 back (fast), 1 held, 5 returning slowly (`durations` in the json).

At all 19 elevations it would be 4 864 frames. The howitzer therefore
fires only at every second step (0, 8 ... 72: 10 elevations): **2 560 frames**,
packed in rows (a sheet side must stay under 65 535 px).

The vehicle's own push (game.json `tank_recoil`) is horizontal: multiplied by
the cosine of the elevation, so a steep shot rocks it less.

### 3.3 Flash, smoke, muzzle

The flash is moved to the muzzle by a table of 32 x 10 points
(`m109_gun.muzzle.json`), exact in the game's parallel projection. Its shape is
rendered for 3 elevation groups (low, middle, steep), 32 x 3 x 10 frames in full
colour: rendering all 10 elevations would take several times the memory for a
difference nobody sees in a fireball. (Changed in B5: a long fire, all 10
elevations, 12 frames.) The M109's muzzle brake throws gas
sideways: a flash with two side jets (its look and number of frames wait for the
user's reference photos, section 4). Smoke starts at the muzzle's height and
reach at that elevation; the ground dust gets weaker as the gun rises.

### 3.4 The travel lock

`m109_rot_lck.png`: 32 hull directions x 8 phases: the clamp opens, the frame
folds back onto the front plate (which way the real one folds is checked on
photos in B2).

- **Locked**: turret forward, gun at 8 degrees; the lock is drawn **over** the
  gun (rendered with hull, turret and gun as holdouts), so the clamp goes
  round the tube.
- **Unlocking**: the clamp opens, the gun rises to 16 degrees, the frame folds;
  only then may the turret turn. Locking is the reverse.
- While locked the turret must **turn with the hull**: today a tank's turret
  keeps its own direction when the hull turns, so this is a new rule. Aiming and
  the turret-turning key (L) unlock first.
- **Folded**: drawn **under** the turret, as its rear may stand over the front
  plate.

### 3.5 vehicles.json

```
"tank": {
    "body": "TANK_PLAYER5", "graphics": "layers",
    "hull": "anims/vehicles/m109_rot.sti", "turret": "anims/vehicles/m109_tur.sti",
    "gun": {
        "file": "anims/vehicles/m109_gun.sti",
        "elevationStep": 4, "travel": 8, "clear": 16, "gunStepMs": 60
    }, ...
```

The names may change in the code stage. Any later howitzer (`2S19 Msta-S.blend`
lies in the same folder) then needs only pictures and data.

## 4. Decisions

**Decided by the user 2026-12-21: H1-H10 all A.** The muzzle flash is left open
on purpose: **before the flash is made (stage B5) stop and tell the user**, who
will send reference photos then; the number of its frames (the default or more,
as the M1A2's) is decided at that moment too.

**H1. Which vehicle it is.** A: a fifth tank, body TANK_PLAYER5, profile 238,
files `m109_*` *(recommended: nothing existing is lost)*. B: in place of the
classic tank 2.

**H2. Elevation steps.** A: 4 degrees, 0-72, 19 positions *(recommended)*.
B: 3 degrees, 0-75, 26 positions (smoother, 37% more frames). C: 8 degrees, 10
positions (visible jumps).

**H3. Recoil stroke.** A: 0.9 m, about 30 px *(recommended)*. B: 0.6 m.
C: 1.2 m, for effect.

**H4. Travel lock.** A: the full lock, clamp opening and frame folding, a layer
of its own *(recommended)*. B: the clamp vanishes, the frame stays up. C: the
clamp removed from the model, the frame stays up. In B and C the gun cannot fire
low over the front: it would pass through the standing frame.

**H5. When it locks.** A: by itself when the vehicle is told to drive; aiming
unlocks it *(recommended)*. B: by a key. C: only when leaving the sector.

**H6. How it shoots.** A: in two steps: first the tank cannon's direct shot with
the elevation set by the distance, so that all the graphics can be checked; then
a stage of **indirect fire**, a shell on a high arc over walls and roofs, as the
mortar *(recommended)*. B: direct fire only, the elevation for looks. The
mortar's code takes the launch angle and finds the force for the range
(`FindBestForceForTrajectory`), so the shell can leave at the very angle of the
drawn gun: steeper for near targets. The mortar's minimum range is 15 tiles.

**H7. Firing on the move** (the tanks can). A: no, the howitzer must stand
*(recommended)*. B: yes, direct fire only.

**H8. AP for unlocking and elevating.** A: none, only the animation's time
*(recommended for the start)*. B: a cost in game.json.

**H9. Colours.** A: the model's desert tan and one JA2-graded variant,
chosen on previews after B2 *(recommended)*. B: the model's own at once.

**H10. Faces after decimation.** A: 600 k, as the T-90 *(recommended: the gun is
seen from close and at many angles)*. B: 400 k.

## 5. Stages

Every stage ends with previews; the game is checked by the user; commits on
request.

| Stage | Content |
|---|---|
| **B1** | work copy, decimation, antennas removed, scale checked, trial beside the T-90 |
| **B2** | the cut: Hull, Turret, Gun (tube + mantlet), Lock; trunnion measured, inner wall, empties; hull + turret + shadow rendered, colours (H9), footprint 9 x 3 |
| **B3** | running gear, 7 wheels, with wheel and track marks in two strengths; `trackLink` for a cycle that fits the wheels' pattern |
| **B4** | gun pass: 608 frames + shadows; lock pass: 256 frames |
| **B5** | recoil pass 2 560 frames, machine gun flash; **then stop: ask the user for the flash photos and the number of frames**, flash passes |
| **E1** | the fifth tank: body, profile, vehicle type, data, tests; the vehicle drives and turns with the gun at rest |
| **E2** | the gun layer: state, clock, drawing, mouse, name, shadow; a testing key to raise and lower it |
| **E3** | the lock: sequence, drawing order, rules of H5 |
| **E4** | recoil, flash and smoke at the elevation; direct fire (H6 step 1) |
| **E5** | indirect fire (H6 step 2): a plan of its own: [m109a6-paladin-indirect-fire-plan.md](m109a6-paladin-indirect-fire-plan.md) |
| **E6** | wreck, sounds (elevation motor, lock, the 155 mm shot), final data, docs |

Order: B1, B2, E1 (the vehicle is in the game early), B3, B4, E2, E3, B5, E4,
E6, E5. The tools grow by options, as before: render_tank_32.py `--gun`,
`--gun-recoil`, `--lock` and a model entry `'m109'`; a new `pack_gun.py`.

### B1 done (2026-12-21)

Scripts and files in `E:/ToBeMerged/Anims/VEHICLES/Artillery/m109a6/`, adapted
from the T-90's:

- `m109_work.blend`: the work copy (equal to the generated file, compared);
- `b1_decimate.py`: 4 363 222 -> 600 000 faces in 83 s, `m109_work_600k.blend`
  (H10). At the game's size the mean difference to the original is 2.0-3.2 of
  255 over four directions (mean 2.6; the T-90's 600 k: 2.8);
- `b1_clean.py`: the two whip antennas removed above z 0.155 (axes at x 0.5898,
  y 0.2922 and x 0.3093, y -0.2515; 939 vertices), their sprung bases stay:
  **`m109_work_b1.blend`, 598 088 faces, the model for B2**; its top is now the
  roof machine gun, z 0.264;
- scale 4.41 game metres a unit: beside the T-90 (4.06) the hull is shorter and
  the turret clearly higher, as in reality (`b1_previews/trial_vs_t90.png`);
- the base colour has no directional light baked in (`--unlit`, the sheet's third
  row): no de-lighting needed.

### B2 done (2026-12-21)

Scripts and files in the same folder; nothing installed in the game (that waits
for the fifth tank, E1).

- **Trunnion measured** as the middle of the curved cover's arc: x 0.160,
  z -0.001, radius 0.111 (the trial's guess was x 0.05). The bore passes through
  the same point.
- `b2_parts.py` (which face belongs to which part), `b2_split.py`: Hull 329 012
  faces, Turret 244 226 > Mantlet 7 254 > Gun 10 431, Lock 5 248 > Clamp 827.
  Added: a smooth curved wall behind the mantlet in the cover's colour (the torn
  skin there, about 1 000 faces, removed), the mantlet's back, the tube under the clamp and
  inside the mantlet; the empties, and lamp lenses hidden from the normal render;
- mantlet checked at 0, 40 and 72 degrees from 8 directions, no holes
  (`b2_views/mantlet_8_directions.png`, `mantlet_elevations.png`);
- turret ring (0.308, 0), the deck's hole x 0.0586..0.5562; exhaust = the black
  pipe on the right of the bow (-0.313, 0.344, -0.125); lamps (-0.462, +-0.274,
  -0.174), tail lights (0.716, +-0.300, -0.167), roof MG muzzle (0.1071, 0.1502,
  0.2322);
- `b2_export.py`: `b2/m109_hull.blend` (no lock), `m109_turret.blend`,
  `m109_lock.blend`;
- tools/blender/render_tank_32.py: model `'m109'` and two new options,
  `--elevation DEG` and `--no-gun`; one T-90 direction rendered again is
  pixel-identical;
- rendered in 32 directions: hull, turret with the gun at 7.8 degrees
  (`b2/render`), turret without the gun (`render_nogun`), the shadows of all
  three. Packed at 13/10 as `m109_rot` / `m109_tur`: hull up to 228 px wide,
  turret with gun 312 px. The turret without its gun is packed in B4, in the
  chosen variant's palette;
- two colour variants (H9): `b2/game_own` (A, the model's desert tan) and
  `b2/game_ja2` (B, JA2-graded, close to the M1A2), `b2/compare_colours.png`.
  **Chosen by the user 2026-12-21: B, `game_ja2`** (`--own-palette ja2`); every
  later layer is packed in its palette;
- footprint `b2/M109_ROT.JSD`, 9 x 3, equal to the T-90's.

Open: the search found that the real lock is remote controlled (it fits H5), but
not which way it folds; it stays forward onto the front plate, as in the trial,
to be judged in B4.

### E1 done (2026-12-21)

The fifth tank is in the game with its gun at rest, still a part of the
turret's picture (7.8 degrees). A new game is needed.

- Body `TANK_PLAYER5` (36, appended after `M1025`), surfaces `TANKPL5_*`,
  vehicle type `TANK5_CAR` (the 12th vehicles.json entry), profile 238
  `PROF_M109A6` "M109A6 Paladin" / "Paladin", the per-body tables, enums.lua,
  the schemas, the editor;
- **temporary ammunition (the user, 2026-12-21): the `MORTAR_SHELL`.** New
  item 2210 `HOWITZER_155MM`, weapon type CANNON with the calibre MORTAR_SHELL:
  it fires the mortar's shell **straight**, as a tank cannon, with the shell's
  own blast (damage 70, radius 8). Range 1000, the tank cannon's sound and icon.
  It is no mortar for the rules (`IsMortar`), so nothing of the mortar changes;
- vehicles.json tank block, two new optional keys: `"cannon"` (default
  TANK_CANNON) and `"fireOnTheMove"` (default true; false here: H7);
- `EquipPlayerTank` gives each tank its own cannon and, with the testing
  switch, the shells of that cannon;
- `TANK_IN_A9_FOR_TESTING` puts it in A9; the civilian with profile 238 has to
  be placed in the map editor, as for the other tanks;
- the points of the exhaust, tracks and lamps from the empties
  (`vehicle_points.py`), `muzzleUp` 2.5, the roof machine gun's muzzle points
  (`m109_tur.muzzle.json`);
- provisional until E6 (final below): armour, fuel, travel times, `turretStepMs` 150;
- not there yet: turning wheels (B3, done below), the muzzle and machine gun flashes (B5),
  its own wreck (E6; now the classic tank's);
- installed: `m109_rot*`, `m109_tur*` in `Data/Anims/VEHICLES`, `M109_ROT.JSD` in
  `Data/Anims/STRUCTDATA`; 403 unit tests pass.

### B3 done (2026-12-21)

`E:/ToBeMerged/Anims/VEHICLES/Artillery/m109a6/b3_running_gear.py` on
`b2/m109_hull.blend` (measured with b3_view.py and b3_grid2.py; previews
b3_compare.py):

- 7 road wheels a side (r 0.0655, x 0.5734 ... -0.2474, z about -0.338), the
  sprocket at the front with 12 teeth, the idler at the rear. Their steel discs
  are cut from the generated model; the tyres, the teeth and the track with
  its guide horns are made new (in the model they are grown into the track);
- **no skirts: the track's upper run is in sight** and sags onto the wheels
  as in the model; path 2.513 units, 80 links of 0.0314 units (0.14 m);
- the generated running gear removed from the Hull (241 680 faces); plates
  behind the holes its struts and axles left in the hull's side;
- worn patches on the wheels and dusty links from the start. **One cycle of 8
  phases = four links = a third of a turn of a road wheel** (they agree within
  9 %), `trackLink` 0.554 m; a phase is 0.069 m, about one step of the game
  (1/13 m). Six links and half a turn were tried: 0.75 link a phase would
  have made the links seem to run backwards;
- two strengths, chosen by vehicles.json tank 5 `"hull"` (restart the game):
  `m109_rot.sti` subtle (set; LIGHT 0.45, DARK 0.3, TRACK 0.2),
  `m109_strong_rot.sti` stronger (0.8, 0.5, 0.42); the same hull and shadow
  pictures under both names;
- `render_tank_32.py --gear 8`, `pack_gear.py --grade ja2 --scale 13/10` in
  the installed hull's palette: `m109_rot_trk.png` 256 frames, widest 223 px.
  The hull's former picture: `E:/JA2_Release1/backup_m109_rot_before_gear_2026-12-21`;
- `ExternalizedData.tankVehicleKind` expects the `trackLink`; 403 unit tests pass.

### B4 done (2026-12-21)

`render_tank_32.py --model m109 --gun 0,72,4` (with `--shadow` for the gun's
shadow) and `--lock`; packed by the new `tools/blender/pack_gun.py`, scale
13/10, graded, in the installed hull's palette. The files are in
`E:/ToBeMerged/Anims/VEHICLES/Artillery/m109a6/b4/game/` and are **not
installed**: this `m109_tur.png` has no gun, so it may replace the installed one
only together with the code of E2.

- `m109_tur.png` (32, no gun) and its shadow `m109_tur_shd.png`;
- `m109_gun.png`: 32 rows (directions) of 19 elevations, 608 frames, none empty,
  largest 167 x 168 px; `m109_gun_shd.png` the same, 181 x 87 px;
- `m109_gun.muzzle.json`: `framesPerDirection` 19, `elevations`, 608 muzzle
  points;
- `m109_rot_lck.png`: 32 rows of 8 lock phases, 256 frames, 37 x 47 px.

The lock's phases, and the gun's elevation each was rendered with:

| Phase | Frame folded | Clamp opened | Gun | Drawn |
|---|---|---|---|---|
| 0 (locked) | 0 | 0 | 8 | over the gun |
| 1 | 0 | 60 | 8 | over the gun |
| 2 | 0 | 115 | 8 | over the gun |
| 3 | 0 | 115 | 16 | over the gun |
| 4 | 22 | 115 | 16 | over the gun |
| 5 | 48 | 60 | 16 | over the gun |
| 6 | 74 | 0 | 16 | over the gun |
| 7 (folded) | 93 | 0 | any | under the turret |

All in degrees. Phase 2 stays while the gun rises from 8 to 16. Phases 0-6 are
right only with the turret forward, which rule H5 gives.

Notes for later stages:

- the gun's shadow is the gun flattened onto the ground along the light, not a
  Cycles pass (18 s a frame): 4-9 px of about 1 000 differ;
- the raised gun leaves the 1280 px frame: directions 0-8 and 24-31 (shadow:
  22-26) are rendered with `--resolution 1920`; the scale is the same. The
  recoil pass of B5 needs the same;
- the generated skin left shreds of the gun in front of the clamp: removed in
  `b4/m109_lock_clean.blend`, the lock's file from now on;
- the lock has no shadow of its own.

Checks (b4_final.py, b4_sil.py), at the game's size: the turret and the gun
layer at 8 degrees against B2's turret with its gun at 7.8: no pixel more than
1 px off in 32 directions, no difference away from the gun; all 608 muzzle
points lie within 1.5 px of the gun's picture. Preview: `b4/gun_and_lock.gif`.

### E2 done (2026-12-21)

The gun is a layer of its own over the turret. 404 unit tests pass; not checked
in the game yet.

- vehicles.json tank block, optional: `"gun"` (the pictures), `"gunStepMs"`
  (default 60: 0 to 72 degrees in about 1.1 s), `"gunRest"` (degrees, the
  Paladin's 8). Without `"gun"` everything is as before;
- the gun is loaded with the turret (`LoadTankGun`, Animation_Data.cc); its
  elevations come from `<gun>.muzzle.json`. A wrong file is an error in the log
  and the turret stays without a gun;
- SOLDIERTYPE `ubGunStep` (saved in the spare byte after bMovementDirection) and
  `ubGunDesiredStep`; `ResetTankTurret` puts the gun at rest when the vehicle
  is placed in a sector; `RaiseTankGunOnItsOwn` is its clock;
- a cannon shot waits for the turret and the gun (`TankTurretOnTarget`); a
  machine gun shot for the turret only;
- drawn after the turret, one Z step above it, with its shade and brightness;
  its shadow is joined to the hull's and the turret's (the cache's key holds
  the gun's frame too); the mouse finds the vehicle on the gun; the name is
  above the gun where it stands within 40 px of the vehicle's middle
  (`GetTankGunTop`);
- **testing key ALT+1** (cheats on): the selected howitzer's gun, or that of the
  vehicle the selected merc sits in, goes to 24, 48, 72, 0 and 8 degrees in turn;
- installed in the game data: `m109_tur` and its shadow without the gun,
  `m109_gun`, `m109_gun_shd`, `m109_gun.muzzle.json`. They need the new ja2.exe:
  an older one shows the turret without a gun. The former turret:
  `E:/JA2_Release1/backup_m109_tur_with_gun_2026-12-21`.

Not yet: aiming does not raise the gun, the shell, its smoke and dust start
where they did (E4); no lock is drawn (E3); no motor sound (E6).

### E3 done (2026-12-21)

The travel lock works by H5 A. 405 unit tests pass (`TankTurret.gunLock` plays the
whole sequence both ways and turned round at every moment); not checked in the
game yet.

- vehicles.json tank block, optional: `"gunLock": { "clear": 16, "stepMs": 120 }`;
  the travel elevation is `"gunRest"`. The pictures are `<hull>_lck` (32 x 8);
  without them there is no lock;
- placed in a sector, the vehicle stands locked;
- **driving locks it**: the vehicle doesn't wait, the turret turns to the hull's
  direction and the gun to 16 degrees on the way, then the frame rises, the gun
  lowers to 8 and the clamp closes. It goes on after the vehicle has stopped;
- **aiming, a shot and turning the turret (L) unlock it**, about a second; the shot
  waits for it. No AP of its own (H8). While it drives, L does nothing and
  costs nothing. After a shot it stays unlocked until the next drive;
- until the frame is folded the turret turns with the hull
  (`IsTankTurretHeld`, `VehicleTurretDirection`);
- the rules are two pure functions, `NextGunLockPhase` and `GunStepWithLock`
  (Soldier_Control.cc); the state `ubGunLockPhase`, `fGunLockWanted` is saved in the
  spare byte after bAIScheduleProgress;
- drawn over the gun, folded under the turret;
- ALT+1 (testing) unlocks first; driving locks again;
- installed: `m109_rot_lck` and the same file as `m109_strong_rot_lck`.

The sounds of the lock: E6 below.

### B5 (recoil and machine gun flash) done (2026-12-21)

- **The recoil** (`render_tank_32.py --gun-recoil 0,72,8`, `grc_KK_EE_FF.png`):
  the tube (`Gun`, already a part of its own since B2) slides back along its
  bore, the mantlet stays, the turret holds both out. Stroke 0.9 m = 0.202
  model units (`gun_recoil`), up to 34 px at the game's size. Eight frames,
  shares of the stroke 0.5, 0.88, 1, 0.85, 0.63, 0.40, 0.19, 0.06, times 20,
  25, 60, 90, 100, 110, 120, 125 ms (650 ms).
- Rendered at 1920 px, but only the rectangle round the gun (compared with
  the full picture on eight frames: the same but for the edges' smoothing).
  A render broken off goes on where it stopped.
- **Packed**: `pack_gun.py --gun-recoil DIR --gun m109_gun` ->
  `m109_gun_rcl.png`, 2 560 frames (32 directions x 10 elevations x 8), none
  empty, widest 165 px, sheet 9768 x 4628, 3.6 MB, the times in its json;
  `m109_gun.muzzle.json` gets `recoilElevations` (0, 8 ... 72). Frame =
  direction x 80 + elevation / 8 x 8 + recoil frame.
- **The machine gun's flash**: `--mg-fire --no-gun`, then `pack_fire.py --mg` ->
  `m109_tur_mgf.png`, 128 frames (4 a direction), widest 40 px, the recipe of
  the T-90 and the M1A2. The turret holds it out, the elevating gun does not:
  a flash behind the raised tube is drawn over it (0.11 s a shot).
- Checked: the layers put together at the game's size in four poses and
  a preview (`m109a6/b5/recoil.gif`); the last recoil frame against the gun at
  rest: the box differs by 2 px at most, in all 320 directions and elevations.
- Installed: the machine gun's flash (the game reads it with the turret). The
  recoil waits in `m109a6/b5/game` for the code of E4. The gun's shadow does
  not recoil.

### B5 (the gun's muzzle flash) done (2026-12-21)

The user's photos (two of a battleship's broadside) and decisions: **12 frames**;
**not a fireball but a long, wide block of fire with an irregular rectangle's
outline**, clearly unlike the tanks' flashes; it swells, changes its shape and
fades without turning; **size 0.85** (of 0.7, 0.85 and 1); **a flash of its own
for each of the 10 elevations**, not the three groups of section 3.3 (with
so long a fire the groups would show up to 12 degrees off the bore).

- **Measured in the photos**: about twice as long as wide, 0.75-0.95 of its
  greatest width over the middle 80 % of its length; dark orange with brown
  smoke at the muzzle, white hot from the middle to the far end.
- **`render_tank_32.py --gun-fire 0,72,8`** (style `howitzer`): about 150 ragged
  puffs, each with its own heat, life, growth and drift; along the bore the
  fire shoots out at once, across it swells more slowly; a swaying middle line
  makes the outline irregular; the last frames go as a veil of brown smoke. It
  rises against the ground, not against the gun. Times 25 x 6, 30, 30, 35, 35,
  40, 40 ms (360 ms). `flash_scale` 0.85 in the `m109` entry.
- **Speed**: with shadows EEVEE took 40-180 s a frame on the GTX 750 Ti and
  broke down (Vulkan DEVICE_LOST: empty frames, exit code 0). The fire only
  glows: without shadows and lamps, at 2 instead of 4 times the game's size
  and with 8 samples, 1.2 s; 3 840 frames in 38 minutes (two processes,
  `--resolution 4096 --samples 8`). **Look for ERROR in the log after a render.**
- **Packed**: `pack_gun.py --gun-flash DIR --gun m109_gun` -> ten full colour
  sheets `m109_gun_fla_00.png` ... `_72.png`, 384 frames each (32 x 12), widest
  275 px, tallest 276 px, about 20 MB a file (200 MB together) and 60 MiB in
  memory. **E4 must therefore load only the sheet of the elevation in use**
  (all ten: about 600 MiB).
- Checked: 3 840 frames, none empty, none cut by the render's rectangle; the
  fire begins at most 6 px from the muzzle, in all 320 directions and
  elevations; looked at in 32 directions (at 24 degrees) and 10 elevations.
  Aimed at the viewer (directions 14-18) the block is seen end on and is round.
- Not installed: waits with the recoil in `m109a6/b5/game` for E4.

### E4 done (2026-12-21)

The howitzer elevates for its target, its tube recoils, the flash and the smoke
come from the muzzle at that elevation. 407 unit tests pass; not checked in the
game yet.

- **The elevation by the distance**: vehicles.json tank block, optional `"gunAim":
  [[tiles, degrees], ...]`, straight between the points (`GunElevationForDistance`);
  the Paladin's `[[5, 0], [45, 72]]`. The shell still flies straight, as the
  tanks' (H6 step 1), so this is only the look, chosen to show every elevation in
  a sector; E5 brings the real arcs. Set when the cannon is aimed
  (`AimTankGun` in `SoldierReadyWeapon`), rounded to the nearest of the ten firing
  elevations (`"recoilElevations"` of `m109_gun.muzzle.json`). No AP (H8). The
  machine gun and L leave the gun where it is;
- **the recoil** `<gun>_rcl` (2 560 frames) is drawn instead of the gun for its
  650 ms; the gun doesn't move until then. The vehicle's own push (game.json
  `tank_recoil`) is multiplied by the cosine of the elevation;
- **the flash** `<gun>_fla_EE`: loaded when the gun is aimed, only the last two
  elevations stay in memory (two of about 60 MiB, not ten). Decoding a sheet takes
  0.5-0.8 s (measured in Python, not in the game): a possible short stop when
  aiming at a new elevation;
- **the smoke** starts at the muzzle's reach and height from the gun's points and
  goes on along the bore; the turret's place on the hull is counted in. The code's
  muzzle differs from the pictures' by at most 0.9 pixels in all 320 poses. The
  ground dust has fewer puffs as the gun rises (n x cosine squared, a tenth at 72
  degrees); the night light is on the ground under the muzzle;
- without the files: no recoil, no flash, the shot goes on. The other tanks do not
  change;
- installed: `m109_gun_rcl`, the ten `m109_gun_fla_EE`, the new `m109_gun.muzzle.json`.
  **vehicles.json with `gunAim` needs the new ja2.exe**: the schema is in the exe
  and an older one refuses the unknown field.

The sounds: E6 below. Not yet: indirect fire (E5).

### E6 done (2026-12-21)

The wreck, the sounds, the final data. 407 unit tests pass; not checked in the game yet.

- **The wreck** (`m109a6/wreck/e6_m109_wreck.py` on `b3/m109_gear_subtle.blend` and
  `b2/m109_turret.blend`, made from the M1A2's script -> `wreck/m109_wreck.blend`): the
  propellant charges in the turret's rear burnt: the roof over them blown off, a black
  inside, black round it; the turret turned 24 degrees and rolled 2.5, the gun sunk to
  -3 degrees over the bow's corner; the tracks on, the wheels' rubber black, soot and
  ash as the other tanks' wrecks; tilted 1.5 and 1 degrees. Rendered at
  `--resolution 1600`, packed (`wreck/pack.sh`) in two colours for comparison in the game
  (the user, 2026-12-21, as for the M1A2), both `--scale 13/10 --brightness 0.85`: **grey**
  (`--match-colours b2/base_colour.png --saturation 0.15`; 0.6 had a blue tint) and
  **strongly brown** (`--grade ja2`, as the M1A2's). Files `anims/corpses/m109_wreck.png`,
  `m109_wreck_brown.png`, `tilecache/M109_WRECK.jsd`, `M109_WRECK_BROWN.jsd` (=
  M109_ROT.JSD); vehicles.json `"wreck"` chooses: the strongly brown one, the user's choice after the check in the game (2026-12-21). Code: corpse `M109_DEAD`, dying surface
  `M109_DIE`, vehicles.json tank `"wreck"` now allowed for `TANK_PLAYER5`;
- **the sounds**, made by `m109a6/sounds/make_sounds.py` (synthetic; the shot is the game's
  own `tank_cannon.wav` lowered and lengthened, with a boom and a rolling tail):
  `sounds/weapons/howitzer_155mm.wav` (4.6 s; weapons.json item 2210),
  `sounds/m109_gun_motor.wav` (vehicles.json tank `"gunSound"`: while the gun moves, cut when
  it stops), `sounds/m109_gun_lock.wav` (`"gunLock"` `"sound"`: the clamp opening and closing,
  the frame coming down on the deck). Any of them can be replaced by a file of the same
  name; an empty name is silence;
- **the data**: `turretStepMs` 150 and `SPECTRA_VEST` (the T-55's) stay; fuel 700 per 100
  tiles and 10 per travel minute (the T-55: 800, 12), 45 minutes a sector (the M1A2's).
  The shell, its damage and the range come with E5;
- the gun's keys are described at the top of vehicles.json;
  docs/vehicles-current-implementation.md section 21.

## 6. Risks

- **The mantlet's cut** is the hardest Blender work: the model is one skin, and
  behind the box there is nothing. Checked first, in B2, at 0, 40 and 72 degrees
  from 8 directions, before any full render.
- **Memory and loading**: about 3 200 gun frames (608 + 2 560), 608 shadows and
  960 full-colour flash frames. Palettised frames are cheap, the flash is the
  largest part; measured in E2 and E4. If too much: fewer flash frames.
- **Thin tube at the game's size**: edges may shimmer between elevations;
  judged on the B4 preview.
- **Drawing order**: the gun is always over the hull; a barrel at 0 degrees over
  the front plate must be compared with the full render (B4).
- **Raised gun near walls and roofs**: the tall frame uses the hull's z-strips;
  checked in the game in E2 beside a building.
- **Testing switches**: the new tank would stand in A9 by
  `TANK_IN_A9_FOR_TESTING`; back to 0 before the merge.
