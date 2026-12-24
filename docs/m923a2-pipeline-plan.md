# M923A2 5-ton cargo truck: pipeline plan

Date: 2026-12-23. Branch: `Additional_Animations`. Status: **decided by the user 2026-12-23:
T1-T8 all A** (section 6); the front wheels steer, ahead of a turn (variant C, section 3); the wheel marks
standard from the start. **All stages done 2026-12-23, checked in the game by the user 2026-12-24.**

The road from the generated model `E:/ToBeMerged/Animations/VEHICLES/trucks/M923A2.blend` to an unarmed
three axle truck in the game, in the layers and look of the M1025 and the Tigr-M
(docs/tigr-m-pipeline-plan.md). Only the running gear is animated: all six wheels turn, the two front ones
also steer.

Work folder: `E:/ToBeMerged/Animations/VEHICLES/trucks/m923/`.

**The main findings**

- **The steering is one more layer.** The 32 hull directions stay as they are. The front wheels move from the
  running gear's picture to their own, chosen by the hull's direction, the steering angle and the phase.
- **It has to start before the turn.** A vehicle turns on one tile in 4 steps, about 0.2 s by the code. Steering
  only then would be a flash. The path is known, so the wheels can start one or two tiles earlier.
- **The truck has no turret, and today the layers and the shadow hang on one.** The shadow, the wheels and the
  lamps are drawn only over a hull listed with a turret. This is the second real code change.
- The model is clean: the six wheels stand free, the proportions are right.

## 1. The model (measured 2026-12-23)

| | |
|---|---|
| Objects | one mesh `Mesh_0`, 4.8 million faces, one material, textures 4096, 2048, 4096 |
| Size | 1.902 x 0.699 (with the mirrors; the body 0.607) x 0.731 units; front -X, up Z |
| Wheels | axles at x -0.683, 0.268, 0.597, z -0.222 (front) and -0.221; tyre radius about 0.140, outer side at y 0.289 |
| Exhaust | an upright stack on the right, behind the cab, about x -0.18, y 0.26, its mouth near z 0.34 |
| Other | a spare wheel behind the cab (gets no mark), a canvas cover, two mirrors, thin mirror arms |

The points and radii come from the 700 000 face trial copy; they are fitted again on the work file in B1.

**Real vehicle:** about 7.80 x 2.49 x 2.95 m
([Diesel Army](https://www.dieselarmy.com/features/military-monthly-m923a2-franken-cab/), one vehicle), empty
21 740 lb (9.9 t), load 10 000 lb across country and 20 000 lb on roads
([TM 1-1240-154B](https://www.nsndepot.com/Library/TM/TM-1-1240-154B)), 55 mph for the series
([Wikipedia](https://en.wikipedia.org/wiki/M939_series_5-ton_6%C3%976_truck)). To be checked against the
operator's manual before E1.

**Scale:** 4.10 real metres a unit from the length; the body is then 2.49 m wide and the truck 3.0 m high, so no
proportions need correcting.

**The size in the game** with the vehicles' common ratio 0.9025: 3.70 game metres a unit, packed at 1.3. The
truck is then about 260 px long seen from the side, and about 9.2 x 2.9 tiles, so probably a **9 x 3** footprint,
computed in B2. The trials of 2026-12-23 were rendered without the ratio: they show the truck about 12% too big.

## 2. The wheels

- Each wheel is cut out, its pivot on the fitted centre of its rim, the tyre made round (as the Tigr-M's B3), so
  it only turns and does not shake.
- Marks A + B + C + D of docs/wheel-marks-standard.md on all six, each starting at another angle.
- 16 phases = a whole turn. `trackLink` = 0.1405 x 3.70 x 2 pi = **3.27 m** (the tyre radius of B1). A game step of 3/13 m is
  25.5 degrees of the wheel.

## 3. The steering front wheels

Trial: `E:/ToBeMerged/Animations/VEHICLES/trucks/steer_trial/` (stills in 8 directions, the manoeuvre at about the
game's tempo and 3 times slower), 7 angles, one phase. Pixels changed by more than 16 of 255, on sand:

| Hull direction (32) | 0 (up) | 4 | 8 | 12 | 16 (down) | 20 | 24 | 28 |
|---|---|---|---|---|---|---|---|---|
| 30 degrees right | 202 | 515 | 716 | 696 | 521 | 609 | 652 | 673 |
| 30 degrees left | 229 | 603 | 638 | 587 | 585 | 658 | 719 | 618 |

At the truck's proper size about a fifth fewer. Driving up the screen the body hides most of it.

### 3.1 Pictures

| Layer | Frames | Content |
|---|---|---|
| `<hull>_trk` | 32 x 16 = 512 | the four rear wheels |
| `<hull>_str` (new) | 32 x 7 x 16 = **3584** | the two front wheels |

- Frame = direction x 112 + angle x 16 + phase. Angles -30, -20, -10, 0, 10, 20, 30 degrees; the inner wheel turns
  a little more than the outer one.
- The pivot is the wheel's inner side (y about 0.19), not its middle: the tyre swings as on a real axle. The hull's
  body is a holdout, so the fender covers the wheel correctly in every angle.
- Both layers use the hull's palette; the dust colours get their places before the packing.
- Estimated 2-3 MB for `_str`; all present running gear pictures together are 14 MB. The PNG limit of 2^26 pixels
  is far away (about 13 million).
- What is behind a turned front wheel (the wheel arch, the axle) becomes visible: checked and closed in B1.

### 3.2 The rule in the game

New vehicles.json `effects` block, only for a vehicle with a `_str` picture:

```json
"steer": { "angles": 7, "stepMs": 55, "ahead": 2 }
```

1. **Target.** From the path (`ubPathingData`) the turns within the next `ahead` tiles and the one being made are
   added up. Clockwise gives right, anticlockwise left, zero straight on. Two opposite turns close together cancel
   out, so the wheels do not flap on a zigzag path.
2. **Angle.** It moves one position (10 degrees) towards the target every `stepMs`, never jumps: from straight to
   full in about 165 ms, near one tile of driving. A turn of 45 degrees or more steers fully.
3. **Hold and return.** Held while the hull turns; then one position at a time back to straight, also when the
   truck has just stopped.
4. **Reversing.** The hull turning clockwise while driving backwards needs the wheels to the left: the sign is
   changed.
5. **A turn at the start.** With no driving before it, the wheels begin to steer together with the hull.
6. **The phase** still comes from the distance driven, the same number for both layers: the wheels roll while they
   steer.
7. In turn-based combat the hull moves twice as fast; the wheels' step is halved too.
8. The state lives beside the running gear's (`VehicleTrackState`), not in the savegame: after loading, straight.

The rule is a function of its own (path, direction, reverse -> target), tested without the game: right, left,
90 degrees, zigzag, reverse, return, the end of the path, a missing picture.

**What it does not change:** the hull still turns about its middle on one tile, so the front tyres slide a little
sideways. Driving along an arc would mean new pathing and collision and is left out.

The same layer will fit the Tigr-M and the M1025 later, each with its own render.

## 4. What is reused, what is new

| Part | From | Work |
|---|---|---|
| Decimation, preview, matt paint | the Tigr-M's B1 | paths, about 700 000 faces |
| Render | `render_tank_32.py` | a `MODELS` entry; a steering pass for the `_str` layer |
| Wheels, marks | the Tigr-M's B3, `wheel_marks.py` | six wheels, kingpins for the front two |
| Packing | `pack_frames.py`, `pack_gear.py`, `pack_shadows.py`, `pack_wreck.py` | `pack_gear.py`: more than one angle a direction |
| Lamps, exhaust, dust | `vehicle_points.py` | the empties; the stack's height |
| Wreck | the Tigr-M's `e2_tigr_wreck.py` | six wheels, the cover burnt off to its bows (T7) |

**In the game**, new entries at the ends of the lists: body `M923A2`, vehicle type `M923_CAR`, profile **241**
`PROF_M923` (free, as 242-255), corpse `M923_DEAD`, files `m923*`. The known places are those of the Tigr-M (its plan,
section 3 and E1): the per-body tables, Soldier_Create, the panels, the map screen, Quests, Interface_Dialogue, the
editor, enums.lua, the schemas, unit tests, the A9 testing placement.

**New code:**

1. **Layers without a turret.** Today `gTurretLayers` pairs a hull with a turret; the shadow
   (`GetVehicleHullShadow`), the wheels and the lamps (RenderWorld) ask for the pair. The hull's own layers get
   their own list; the turret, gun and flash stay with the armed ones. The present vehicles must draw exactly as before.
2. **The truck is not a Hummer.** `IsModelCarBody` now means both "3D model" and "Hummer rules with a roof gunner".
   They are split: the truck gets the first (brightness, wreck, files), not the second (roles, turret, gun).
3. **The steering layer and its rule** (section 3.2).

A new game is needed (a new profile and vehicle type).

## 5. Stages

Every stage ends with previews; the game is checked by the user; commits on request.

| Stage | Content |
|---|---|
| **B1** done 2026-12-23 | decimation, matt paint, the wheels cut out and their centres fitted, what lies behind them closed; beside the Tigr-M at the game's size |
| **B2** done 2026-12-23 | hull and shadow in 32 directions, colours (T2), palette with the dust, empties, footprint |
| **E1** done 2026-12-23 | the truck in the game: body, type, profile, data, seats and cargo; the layers without a turret; schemas, tests |
| **B3** done 2026-12-23 | the rear wheels (512) and the steering front wheels (3584), checked wheel by wheel before the full render |
| **E2** done 2026-12-23 | the steering rule, `"steer"` in vehicles.json, tests; a test drive in sector A9 |
| **B4** done 2026-12-23 | lamps' glow, exhaust and dust points |
| **E3** done 2026-12-23 | wreck, final data, docs |

**Machine time:** `_str` about 1.5-2.5 hours in the background, from the trial's pace (3 renders at once, about 7 s a
frame each); smaller frames with only the front wheels should be quicker. The rest as the Tigr-M's.

**Checks in B3:** a wheel's middle fixed over the phases for every angle; the kingpin fixed over the angles; the
angle 0 of `_str` with `_trk` gives the same picture as all six wheels rendered together; no gap between wheel and
fender.

## 6. Decisions

**Decided by the user 2026-12-23: T1-T8 all A.**

**T1. Size.** A: from the real length with the vehicles' common ratio, about 260 px from the side *(recommended:
right beside the M1025 and the tanks)*. B: a tenth smaller, easier to drive between buildings.

**T2. Colours.** A: the model's NATO camouflage in two versions, its own and a brighter one, chosen on previews
after B2 *(recommended, as the Tigr-M)*. B: only its own.

**T3. Steering angles.** A: 7, in steps of 10 degrees, 3584 frames *(recommended: smooth)*. B: 5, in steps of 15
degrees, 2560 frames.

**T4. Seats.** A: 10, the engine's most *(recommended: carrying people is what a truck is for)*; the panels and the
squad limit are checked for more than 6. B: 6, as the other cars.

**T5. Cargo.** A: the Hummer's 16 slots, each holding twice as much (`slotLimitMultiplier` 8 against 4; 100 items a slot
stays the limit) *(recommended: no new panel, the best carrier in the game)*. B: exactly the Hummer's.

**T6. Drive and armour.** A: a truck's: slower across the screen and on the map than the M1025, more fuel, weak
armour as the ice cream truck's: `moveSpeed` 0.8, 40 minutes a sector, fuel 10 a minute, 350 a 100 tiles, `FLAK_JACKET_Y`
*(recommended; all in vehicles.json, tuned later)*. B: the M1025's values.

**T7. The wreck.** A: grey, the cover burnt away, its bare bows left *(recommended)*. B: grey, with the burnt cover
still on: less work, a plainer shape.

**T8. Shooting from inside.** A: as the ice cream truck: the passengers may shoot *(recommended: no new rule)*. B: nobody
shoots from under the cover.

## 7. Risks

- **The long hull on narrow maps:** 9 x 3 tiles, as the biggest tanks; it needs room to turn. Tried in E1 before
  the long render of B3.
- **The front wheel swinging out** beyond the fender may differ from the still shadow (rendered with straight wheels):
  a few pixels, looked at in B3.
- **Splitting the 3D car question** touches the M1025 and the Tigr-M: their tests stay and both are looked at in the game.
- **The bows and mirror arms** are thin and may flicker when turning: looked at in B2, thickened or removed.
- The soft edge (docs/downscale-standard.md, S1) is not decided yet; the truck is packed as the others, and packing it
  again later needs no new render.

## 8. B1 results (2026-12-23)

Work file `m923_work_b1c.blend` (from the trial's 700 000 face copy); scripts `b1_fit.py`, `b1_work.py`, `b1_close.py`,
`b1_check.py`, `b1_view.py`, `b1_preview.py`, `b1_side.py`; pictures in `b1/`.

- **Paint** matt as on the other vehicles (roughness 0.85, metallic 0).
- **Axles**, fitted on the turned rim (x, z): FL -0.6835, -0.2222; FR -0.6838, -0.2222; ML 0.2683, -0.2217;
  MR 0.2682, -0.2217; RL 0.5973, -0.2216; RR 0.5973, -0.2217. y+ is the truck's right side.
- **Six wheels** `wheel_FL` ... `wheel_RR` cut out of `Hull`. The tyres' outlines ran 0.141-0.146 about the rims'
  centres; all are now 0.1405 within 0.0012, which is about a tenth of a pixel.
- **Steering:** `kingpin_FL`, `kingpin_FR` at y 0.19, turned by the property `steer` of the empty `running_gear`
  (degrees, + = right); `phase` 0..1 is a whole turn. At 30 degrees the inner wheel turns 32.6, the outer one 27.7.
- **Clearance:** between tyre and body at least 0.024 units (about 2 pixels) at full lock, 0.05 straight: nothing touches.
- **Behind the wheels** the model has a real axle, springs and frame, so little had to be closed: the cut ends of the
  axles and the wheels' inner sides, and one scrap of tyre removed.
- **Size in the game:** 258 px long from the side, 96 px wide with the mirrors from the front; the Tigr-M beside it is
  about 185 px long. Wheels straight, without marks; the colours are those of the model (B2 sets them).

## 9. B2 results (2026-12-23)

Scripts `b2_hull.py`, `b2_run.sh`, `b2_pack.sh`, `b2_sheet.py`, `b2_check.py`; everything in `b2/`; nothing is installed in
the game yet.

- **Tool:** `render_tank_32.py --model m923` works without `--turret`; a model without a turret gives its hull, shadow,
  `--gear` and `--lights`. Checked on the Tigr-M that a model with a turret renders as before.
- **Points:** `exhaust` at the mouth of the stack (-0.172, 0.243, 0.335); four dust points at the tyres; `lamp_L/R` on
  the head lamps (|y| 0.172, z 0), `tail_L/R` on the rear lamps (|y| 0.217, z 0.013), with their lenses.
- **Pictures:** hull and shadow in 32 directions at 13/10, the widest 265 x 199 px. The wheels stay on the hull, straight
  and unmarked, until B3.
- **Colours (T2):** matched to the photo `M923A2.png`, saturation 1.2. `game_dark` (brightness 1.0) has the photo's mean:
  82, 81, 68 against 85, 85, 73; the cover's top 143, 140, 117 against 142, 141, 123. `game_bright` (1.2): 98, 97, 82.
  **Decided by the user: both go into the game** (`m923` own, `m923_bright`), the final choice after the check there.
- **Footprint: 9 x 3** (`b2/M923.JSD`), byte for byte that of the T-90, M109A6 and 2S19 (9.2 x 2.9 tiles measured).

## 10. E1 results (2026-12-23)

A new game is needed. **Checked in the game by the user 2026-12-24.**

- **Entries:** body `M923A2` (39), surface `M923_BASIC`, vehicle type `M923_CAR` (the 15th vehicles.json entry),
  profile 241 `PROF_M923` "M923A2 Cargo Truck" / "M923A2", the per-body tables, enums.lua, the schemas, the editor
  ("M923A2").
- **Layers without a turret:** a row of `gTurretLayers` with no turret; `IsTurretlessHull()` asks for it. RenderWorld
  draws such a hull with its shadow, wheels and lamps; the vehicles with a turret go through the same lines as before. The name
  and the bars stand above the truck's cover.
- **The 3D car question split:** `IsModelCarBody` / `IsModelCarType` stay the two armed cars (roles, turret, gun);
  `IsModelVehicleBody` / `IsModelVehicleType` / `IsModelVehicle` (before: `IsModelCar`) add the truck: brightness, map light,
  footprint, the name in the panel.
- **Seats (T4):** 10, since 2026-12-24 20 (docs/vehicles-current-implementation.md, section 23), no role but the Driver. The team panel shows seven windows and scrolls to the others, with a slot for each
  of them while game.json `squad_size` is at least as many (ours: 100); with less, those without a slot do not show.
- **Cargo (T5):** the Hummer's panel, 16 + 2 slots, `slotLimitMultiplier` 8.
- **Drive (T6):** as decided; `repairPointsDivisor` 10 as the Hummer's; the sound as the Tigr-M's.
- **Passengers (T8)** shoot by the ice cream truck's rule; everyone aboard looks from the cab, 2.1 m up.
- **Points:** `vehicle_points.py`, raised by 0.35 m: the tool takes the ground from the hull's lowest point, which is above
  the tyres here. So the exhaust and the dust are in the data already; the lamps' cone too, their glow comes in B4.
- **The refuelling and "vehicle present"** quest checks count the truck.
- **Colours (T2):** vehicles.json `"hull"`: `m923.sti` (its own, set) or `m923_bright.sti`; then restart the game. Installed in
  `Data/Anims/VEHICLES`, the footprint in `Data/Anims/STRUCTDATA/M923.JSD`.
- **Testing:** `CARS_IN_A9_FOR_TESTING` puts it in A9; a civilian with profile 241 has to be placed there in the map
  editor, with 9 x 3 tiles free.
- **Not there yet:** turning and steering wheels (B3, E2), the lamps' glow (B4), its own wreck (E3; now the M1025's).

## 11. B3 results (2026-12-23)

**Checked in the game by the user 2026-12-24.** The game's code is unchanged.

- **Marks:** `wheel_marks.py --rim 0.078 --radius 0.1405` on all six wheels, the A + B + C + D standard
  (docs/wheel-marks-standard.md).
- **Tools:** `render_tank_32.py --gear 16 --steer=-30,-20,-10,0,10,20,30` renders the wheels on `kingpin_*` alone, with the
  hull and the other wheels as holdouts (`str_KK_AA_PP.png`), and leaves them out of `trk_`. `pack_gear.py` then writes
  `<hull>_str` beside `<hull>_trk`; frame = direction x 112 + angle x 16 + phase. Without `--steer` nothing changes: the
  Tigr-M packed again gives the same files.
- **Render:** 32 + 512 + 3584 pictures, about 1.35 s each. Three Blenders at once were slower than one on this card.
- **Colours:** the wheels share the hull's palette; 24 of its places went to the dust (a hull colour changes by at most
  3.2 of 255).
- **Checks, both colour versions:**
  - Trial, side view: a wheel's middle moves by at most 0.32 px over a turn, at -30, 0 and 30 degrees.
  - All frames: a wheel layer's box edge moves by at most 1 px over a turn, but for eight groups of 16 phases (two rear, six
    front). There 1 to 7 single pixels at an edge come and go; the axles do not move.
  - Seen from straight behind (direction 0) the front wheels are hidden up to 10 degrees (0 to 6 pixels) and show from 20
    degrees on (about 110 and 190 pixels). In the other seven directions tried a 10 degree step changes at least 200 pixels.
  - Hull + `_trk` + `_str` at 0 degrees against the B2 picture with its wheels on: 1 to 16 edge pixels missing, at most 5 extra.
- **Installed:** the hulls without wheels, and `m923_trk`, `m923_bright_trk` with **all six wheels**, the front ones straight,
  because the game does not draw `_str` yet. So the wheels turn in the game now, and steer from E2.
- **For E2:** replace those two by the real `_trk` (rear wheels only) and add `_str`; both wait in
  `trucks/m923/b3/game_dark` and `game_bright`. Installing `_str` over the six-wheel `_trk` would draw the front wheels
  twice. A hidden frame is one empty pixel.

## 12. E2 results (2026-12-23)

**Checked in the game by the user 2026-12-24.** Built, all 412 tests pass (new: `VehicleParticles.steering`). No new game needed: the
position of the wheels is not saved, after loading they are straight.

- **Data:** vehicles.json `effects` `"steer": { "angles": 7, "stepMs": 55, "ahead": 2 }` for the truck, with the limits in
  vehicles.schema.yaml: `angles` odd 3-15, `stepMs` 1-1000, `ahead` 0-5 tiles. Without `"steer"` nothing changes.
- **The rule** (`VehicleSteerTurn`, `VehicleSteerStep`, `UpdateVehicleSteering` in Vehicle_Particles.cc) is section 3.2's. Settled
  while writing it:
  - The turn being made counts whole until its last 1/32, so on a zigzag the wheels do not flap in the middle of a turn.
  - The path counts only while the vehicle drives and has the AP to go on; turning on the spot steers without a path.
  - It runs each frame by the game's clock, as a turret does, so the wheels also go straight when the truck stands.
- **Drawing:** `<hull>_str` over `<hull>_trk`, under the lamps' glow; the same shade, brightness and z-strips as the hull. The
  frame's phase is the rear wheels'. A picture whose frames do not fit `angles` is not drawn.
- **Files that go together:** ja2.exe, vehicles.json with `"steer"`, `m923_trk` with the rear wheels only and `m923_str` (the same
  for `m923_bright`). The new `_trk` with an old exe or without `"steer"` shows no front wheels.
- **To tune in the game:** `ahead` 1 if the wheels turn too early, `stepMs` for the pace.

## 13. B4 results (2026-12-23)

Pictures only, no code and no data changed. **Checked in the game by the user 2026-12-24.** Scripts in the work folder: `b4_look.py`,
`b4_run.sh`, `b4_check.py`.

- **The lamps' glow** `<hull>_lgt.png`: 32 frames, widest 72 px, `render_tank_32.py --lights` from `b3/m923_wheels.blend`. The two
  round head lamps beside the grille, white, and the outer pair of the four round tail lamps, red. The turn signals and the lamps
  on the cargo bed's corners stay dark. Exactly from the side (directions 8 and 24) no lamp is in sight.
- **Checked:** on the model close up, the lenses lie on the lamps; in the 13 directions from the front the white spots lie within
  1 pixel of vehicles.json's `lampPoints`, so the glow and the light cone start in the same place.
- **One picture for both colour versions** (full colour, no palette): installed as `m923_lgt` and `m923_bright_lgt` in
  `Data/Anims/VEHICLES`.
- **The exhaust and dust points** of E1 drawn on the pictures in six directions: the exhaust at the stack's mouth, the dust behind
  the rear and before the front tyres on the ground. Nothing to correct.
- **In the game:** SHIFT+H switches the head lamps.

## 14. E3 results (2026-12-23), the last stage

**Checked in the game by the user 2026-12-24.** Scripts `wreck/e3_wreck.py`, `wreck/run.sh`, `wreck/compare.py` in the work folder.

- **The wreck (T7 A):** the tyres burnt off, the body sunk onto the rims and tilted (2 degrees to the left, 0.8 to the rear); the
  cargo cover cut away. The model is hollow under it, so the bed got a floor, the boards an inner side and thickness, and six
  bows stand where the cover had its seams, a little bent, the fourth sagging. The cab's canvas roof is burnt through as well:
  the cab's inside is on the model. The spare wheel keeps its tyre, sooty: it cannot be cut out cleanly behind the stack.
- **Colour:** the Tigr-M's burning (ash, soot, rust), packed with saturation 0.15 and brightness 0.9. Two differences: the dark
  texture is burnt black only at the cab's windows, else the camouflage's black patches turned into holes; more ash
  (0.72), so the camouflage shows faintly. `--black` is not needed. Mean grey 38 (Tigr-M 34, M1025 31, 2S19 40, all measured the
  same way, with their shadows).
- **One grey wreck for both colour versions.** 8 directions, widest 286 px with the shadow. Installed:
  `Data/Anims/CORPSES/m923_wreck.png` (+ `.json`), the footprint `Data/tilecache/M923_WRECK.jsd` (= `M923.JSD`).
- **Code:** corpse `M923_DEAD`, dying surface `M923_DIE`; its brightness by day and night the live truck's.
- **Data:** as set in E1 (T3-T6, T8), nothing changed; to be tuned after the game check.
- docs/vehicles-current-implementation.md section 15.
