# AMN 233114 Tigr-M: pipeline plan

Date: 2026-12-23. Branch: `Additional_Animations`. Status: **all stages done
2026-12-23, checked in the game by the user 2026-12-24**; decided by the user 2026-12-23: R1-R8 all A, and for R2
both versions of the marks (section 4).

The road from the generated model `E:/ToBeMerged/Animations/VEHICLES/hummers/
AMN 233114 Tigr-M.blend` to a second armed car in the game, the same in its layers,
rules and look as the M1025 (docs/hummer-3d-pipeline-plan.md,
docs/m1025-separate-vehicle-plan.md, docs/hummer-wreck-plan.md). The user's two
additions: **four marks on each wheel**, about every 90 degrees, instead of two, and
wheel axes that stay fixed in every frame.

Work folder: `E:/ToBeMerged/Animations/VEHICLES/hummers/tigr/`.

**The main findings**

- **The game needs no new mechanism.** Turning wheels, the turret layer, shadows, lamps,
  exhaust, dust, the machine gun's flash and the wreck are driven by the pictures and
  vehicles.json. New code is only the known entries of one more vehicle, and the places
  that today ask for the M1025 alone (section 3).
- The model is clean: the four wheels stand free, the turret's ring is a full circle, the
  gun lies level, no light is baked into the colours.
- Its paint is too glossy: the sun leaves a white patch on the bonnet. The material is
  made matt (roughness 0.85, metallic 0); in the trial the patch is gone.
- Four identical marks repeat every quarter turn, which makes the turning harder to
  read. Two stronger and two weaker ones, alternating, keep four marks and repeat only every
  half turn (section 2).

## 1. The model (measured 2026-12-23)

| | |
|---|---|
| Objects | one mesh `Mesh_0`, 4 355 970 faces, 2 177 727 vertices, one material, packed textures 4096, 2048, 4096 |
| Size | 1.890 x 0.990 (with the mirrors; the body 0.854) x 1.078 units; front -X, up Z (`hull_front_deg` 90) |
| Wheels | axles at x -0.600 and 0.604, z -0.345; tyre radius 0.194, rim 0.1195; tyres' outer side at y 0.405 |
| Turret ring | a circle of radius 0.2075 about x 0.227, y -0.001, its seam about z 0.27-0.29 on the roof |
| Gun | the bore at y -0.001, z 0.480, level; the muzzle at x -0.440 |
| To remove | two whip antennas at x 0.834, y +-0.280, up to z 0.42 |

Real vehicle: 5.6 x 2.4 x 2.5 m, 6.6 t empty
([Rosoboronexport](https://roe.ru/eng/catalog/land-forces/armored-vehicles/asn-233115),
the related ASN-233115; the same for the 233114 in the press). Other sources give
5.7 x 2.3 x 2.3 m
([Army Recognition](https://armyrecognition.com/military-products/army/armoured-personnel-carriers/wheeled-vehicles/tigr-m-gaz-233114-russia-uk)).
From the length: 2.95 real metres a unit. The body is then 2.52 m wide and the roof 2.41 m
high, so no correction of the proportions is needed.

**The size in the game**: 2.66 game metres a unit (the vehicles' common ratio of 0.9025),
packed at 1.3. On the screen, seen from the front corner, about 182 px wide against the
M1025's 165. The hull is 6.5 x 3.0 tiles, so probably **7 x 3** as the M1025's; computed in B2.

## 2. The wheels

**The axes.** Each wheel is cut out and its origin put on the centre of a circle fitted to
its rim (the table above), before anything is rendered. Then it only turns. Checked wheel by
wheel over all phases before the full render: the outline must not move by a pixel. This was the
T-90's fault and is avoided from the start.

**The marks.** The game moves a vehicle 3/13 m a step, which turns the Tigr's bigger wheel by
25.6 degrees (the M1025's: 32). Trial of 16 pictures 11.25 degrees apart
(`wheel_test/`: `wt.py`, `phases.png`, `wheels.gif`), the mean difference of the front wheel's
picture from the first one, at the game's size:

| Marks | 22.5 degrees | 45 | 67.5 | 90 |
|---|---|---|---|---|
| two, as the M1025 | 14.4 | 25.0 | 32.4 | 33.8 |
| four identical | 25.2 | 33.9 | 25.0 | **6.9** |
| four, stronger and weaker in turn | 19.7 | 25.9 | 20.3 | 10.9 |

(A low number means the wheel looks as if it had not turned.) Four marks change more
from one step to the next than two do. Identical ones look the same again after a quarter turn,
which the alternating strength softens.

**The phases.** Half a turn a cycle, `trackLink` 0.194 x 2.66 x pi = 1.62 m. With 8 phases
(22.5 degrees each) a step is 1.14 phases: now and then one is skipped. With 16 a step is
2.28 phases, and the angle shown is never more than 11.25 degrees behind. The code takes any
number up to 255; the wheels' picture gets twice as many frames (512), about 0.5 MB.

## 3. What is reused, what is new

| Part | From | Work |
|---|---|---|
| Decimation, preview | `b1_decimate.py`, `b1_preview.py` | done for the trial: 600 000 faces |
| Antennas | `b1_clean.py` | their two places |
| Hull, turret | `b2_split.py`, `b2_export.py` | the cut along the ring; the holes under it closed |
| Render | `tools/blender/render_tank_32.py` | a `MODELS` entry `tigr` |
| Wheels | `b3_wheels.py`, `wheel_marks.py`, `centre_wheels.py` | the centres, four marks, 16 phases |
| Packing | `pack_frames.py`, `pack_gear.py`, `pack_shadows.py`, `pack_fire.py`, `pack_wreck.py` | none |
| Lamps, exhaust, dust | `vehicle_points.py` | the empties |
| Wreck | `w_b1_wreck.py` | the Tigr's wheels |

**In the game**: body `TIGR_M`, vehicle type `TIGR_CAR`, profile **240** `PROF_TIGR`, corpse
`TIGR_DEAD`, files `tigr*`. The body list is stored by number, so the new entries go at the end.
Places that ask for the M1025 alone and get the Tigr too: `IsHummerBody`, `IsModelHummer`,
`CorpseBrightness`, `HasVehicleTurret`, the `hull` key's rule, the turret layer table,
Soldier_Create, the panels (Interface_Panels, MapScreen), Quests, Interface_Dialogue, the editor,
the A9 testing placement; the schemas, `enums.lua` and unit tests. Where it makes sense, one question
"a car with a 3D model" replaces the list, so that the next car needs fewer places.

A new game is needed (a new profile and vehicle type).

## 4. Decisions

**Decided by the user 2026-12-23: R1-R8 all A.** For R2 both versions are made, alternating
and identical, to be compared in the game (as the M1025's subtle and strong wheels: two hull
file names, chosen by `"hull"` in vehicles.json).

**R1. Size.** A: from the real length, 2.95 m a unit *(recommended: about a tenth longer
than the M1025 on the screen, as in reality)*. B: smaller, 2.74 m a unit, the
M1025's length.

**R2. The wheels' marks.** A: four, two stronger and two weaker in turn *(recommended)*.
B: four identical ones.

**R3. Phases.** A: 16, smoother *(recommended)*. B: 8, as the M1025.

**R4. Colours.** A: the model's dark olive green in two versions, its own and a brighter one,
chosen on previews after B2 *(recommended: the own one is dark on grass)*. B: only its own.

**R5. The turret's gun.** A: as the M1025: the mounted MINIMI with its rules and ammunition,
the picture shows the Kord *(recommended for full consistency)*. B: a new gun, the 12.7 mm Kord,
with a 50 round belt of 12.7 x 108: new item, ammunition, icons and balance.

**R6. Drive, armour, seats.** A: the M1025's (6 seats, the same armour, fuel and travel time)
*(recommended)*. B: heavier: better armour, more fuel, slower on the map.

**R7. Antennas.** A: removed, as on the other vehicles *(recommended: thin lines flicker)*.
B: kept.

**R8. The wreck.** A: grey, as chosen for the 2S19
*(recommended)*. B: grey and brown, to compare in the game.

The rest is the M1025's: a turret half turn in 1.3 s, the day and night brightness rule, diesel
exhaust, dust behind the wheels, headlights, its sounds, its place in sector A9 for testing.

## 5. Stages

Every stage ends with previews; the game is checked by the user; commits on request.

| Stage | Content |
|---|---|
| **B1** | antennas removed, matt paint, beside the M1025 at the game's size |
| **B2** | hull and turret cut, holes closed, empties; hull, turret, shadows, colours (R4), footprint |
| **E1** | the vehicle in the game: body, type, profile, data, schemas, tests |
| **B3** | wheels with fixed axes and four marks, checked wheel by wheel, then the full render |
| **B4** | machine gun flash, lamps, exhaust and dust points |
| **E2** | wreck, final data, docs |

**B1 done 2026-12-23** (`tigr/`: `b1_decimate.py`, `b1_clean.py`, `b1_preview.py`; the
source .blend untouched):

- 4 355 970 -> 600 000 faces (80 s). At the game's size the picture differs from the
  original's by 0.5-0.9 of 255 on average (4 directions).
- The two antennas' masts removed from z 0.279 up (576 vertices), their round bases kept
  and both holes closed; 598 852 faces.
- The paint matt: roughness 0.85, metallic 0. The white patch on the bonnet is gone.
- `tigr_work_b1.blend`; beside the M1025 at the game's size: `b1/sheet.png`. From the
  corners 181 px wide against 164-165.
- Still to come: the own colours are dark, the rims hardly stand out from the tyres; R4's
  brighter version and the marks deal with that in B2 and B3.

**B2 done 2026-12-23** (`tigr/`: `b2_split.py`, `b2_export.py`, `b2_run.sh`, `b2_pack.sh`,
`b2_sheet.py`; the script's entry is `--model tigr`; nothing installed in the game yet):

- **Cut:** the turret is the round plate (r 0.2075 round (0.227, -0.0008)) with the whole weapon
  station, one piece of 70 607 faces; the hull keeps 528 293. The roof under the plate is closed by
  a flat disc in the roof's colour. Nothing of the roof turns with the turret.
- **Points:** `mg_tip`, `ring`, the four dust points at the tyres, the head and tail lamps with
  their lenses. The model has no exhaust pipe: the point is set as the M1025's, on the right before
  the rear wheel.
- **Pictures:** hull, turret and both shadows in 32 directions, packed at 13/10; the hull at most
  192 px wide, the turret 86 px. The wheels are still part of the hull until B3.
- **Colours (R4):** matched to the reference photo (`--match-colours`), because the model's own
  colour map came out grey; saturation 1.6. Two versions: `game_dark` (brightness 0.85) and
  `game_bright` (1.0). Mean of the hull's side: photo 65, 69, 54; dark 59, 64, 49; bright
  69, 75, 57.
- **Footprint: 7 x 3** (`b2/TIGR.JSD`), byte for byte the M1025's.

**E1 done 2026-12-23**, a new game is needed:

- body `TIGR_M` (38), surfaces `TIGR_BASIC` / `TIGR_TURRET`, vehicle type `TIGR_CAR` (the 14th
  vehicles.json entry), profile 240 `PROF_TIGR` "AMN 233114 Tigr-M" / "Tigr-M", the per-body
  tables, enums.lua, the body-type schema, the editor ("Tigr-M");
- one question for the 3D cars, `IsModelCarBody` / `IsModelCarType` / `IsModelCar` (before:
  `IsModelHummer`): the M1025 and the Tigr-M. `IsHummerBody` and `IsHummerVehicleType` ask it, so
  the Tigr-M has the M1025's roles, gunner, panel, cargo, day and night rule. The refuelling and
  the "vehicle present" quest check count it too;
- armour, fuel, travel, turret speed, seats and gun as the M1025 (R5, R6);
- the points from the empties (`vehicle_points.py`); the gunner looks from 2.4 m, the highest
  vehicles.json allows; the gun's muzzle in `tigr_tur.muzzle.json`;
- vehicles.json `"turret"` beside `"hull"`, for the two 3D cars only. **Two colour versions
  installed** in `Data/Anims/VEHICLES`: `tigr*` + `tigr_tur*` (brighter, set) and `tigr_dark*` +
  `tigr_dark_tur*` (darker); change both keys together, then restart the game.
  `Data/Anims/STRUCTDATA/TIGR.JSD`;
- `CARS_IN_A9_FOR_TESTING` puts it in A9; the civilian with profile 240 has to be placed in the
  map editor;
- not there yet: the turning wheels (B3; now a still part of the hull), the lamps' glow and the
  Blender flash (B4; now the original game's machine gun flash), its wreck (E2; now the M1025's).

**B3 done 2026-12-23** (`b3_wheels.py`, `b3_run.sh`, `b3_palette.py`, `b3_pack.sh`, `b3_dust.py`,
`b3_check.py`, `b3_axis.py` in the work folder):

- the four wheels cut out, each turning about its own rim's fitted centre. The model's tyres lay
  off those centres, the rear ones by 0.007 units (0.7 pixel), which would have shaken the outline
  as the T-90's did: every tyre is now round about its rim's centre (radius 0.1925), the rim untouched;
- 16 phases = half a turn, four marks a wheel, both versions of R2; 32 x 16 pictures each
  (replaced the same day by one dusty side, a whole turn: docs/wheel-marks-standard.md, section 6);
- checked on the packed pictures: seen from the side and the corners a wheel's middle moves by at
  most 0.4 pixel over all phases, an edge of the wheels' outline by 0 or 1 pixel (one edge of 128 by
  2: a tread lug). Two phases (about one step of driving) change the wheels' picture by 79 (alternating) and 101
  (identical), a whole quarter turn by 43 and 26;
- the game shades the wheels with the hull's palette, which had no dust colour: 24 nearly equal
  greens were joined (a colour changes by at most 3.5) and the places given to the dust. Hull,
  turret and wheels share that palette, so B4's and E2's pictures have to use `b3/pal_*`;
- installed: `tigr`, `tigr_equal`, `tigr_dark`, `tigr_dark_equal` with `_trk` and `_shd`,
  chosen by `"hull"`; the turret pictures in the new palette.

**B4 done 2026-12-23** (`b4_run.sh`, `b4_pack.sh`, `b4_preview.py`, `b4_points.py`), pictures only:

- the lamps' glow `<hull>_lgt.png` (32 frames, widest 68 px): the two round head lamps and the two
  tail lamps, checked close up on the model; none in sight exactly from the side;
- the machine gun's flash `<turret>_mgf.png`, the same flame as the M1025's and the tanks' (32 x 4
  frames, widest 40 px); it starts within 2.2 pixels of the muzzle in every direction and wins over E1's
  `_mgf.sti`, which stays as the fallback;
- both in full colour, so the same pictures serve every colour and mark version: installed for the
  four hull and the two turret names;
- E1's points of the exhaust, the dust, the lamps and the sight drawn on the pictures in six
  directions: each lies where it belongs. The exhaust is not modelled; its place is the M1025's.

**E2 done 2026-12-23**, the last stage:

- **the wreck** (`wreck/e2_tigr_wreck.py`, `wreck/run.sh`): the shape as the M1025's: the tyres
  burnt off, the body sunk onto the rims and tilted (2 degrees to the left, 1 to the rear), the
  turret straight ahead; the grey ash, soot and rust of the 2S19's. New: the windows and gaps, dark
  in the texture, burnt black, else the ash hid them;
- packed as the 2S19's, saturation 0.15, with `--black 28`, new in `pack_wreck.py`: the live Tigr-M's
  grade lifts the darkest colours, so the soot came out grey and flat; now its mean grey is 41
  (the M1025's wreck 38, the 2S19's 48);
- 8 directions, widest 207 px. Installed: `Data/Anims/CORPSES/tigr_wreck.png` (+ `.json`), the
  footprint `Data/tilecache/TIGR_WRECK.jsd` (= `TIGR.JSD`, as the M1025's);
- code: corpse `TIGR_DEAD`, dying surface `TIGR_DIE`, its brightness by day and night the live
  Tigr-M's;
- the data stay as in E1 (R5, R6), the sounds are the M1025's;
- docs/vehicles-current-implementation.md section 15.

## 6. Risks

- Dark green on dark ground: checked by day and at night on previews (R4).
- The marks could look like paint, not dirt, when too strong: the strength of the chosen
  "subtle" marks of the other vehicles is the start.
- The roof is lower in front of the ring: the turret's shadow and seam are checked in all 32
  directions.
