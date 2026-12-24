# Ural-4320 6x6 truck: pipeline plan

Date: 2026-12-24. Branch: `Additional_Animations`. Status: **decided by the user 2026-12-24:
U1, U2, U4-U7 A; U3: 30 seats** (section 5). Nothing is in the game yet.

The road from the generated model `E:/ToBeMerged/Animations/VEHICLES/trucks/Ural-4320.blend` to the second unarmed
truck in the game, by the M923A2's process (docs/m923a2-pipeline-plan.md) in its last, corrected form: the common
colours (docs/vehicle-colour-standard.md), the wheel marks (docs/wheel-marks-standard.md), the present downscaling
(docs/downscale-standard.md).

**The front wheels do not steer** (the user, 2026-12-24). The truck turns as the other vehicles, the whole hull through the
32 directions; all six wheels only roll. So there is no `_str` picture and no `"steer"` in vehicles.json.

Work folder: `E:/ToBeMerged/Animations/VEHICLES/trucks/ural/`.

## 1. The model (measured 2026-12-24)

| | |
|---|---|
| Objects | one mesh `Mesh_0`, 4.29 million faces, one material, textures 4096, 2048, 4096; a copy of 700 000 faces made |
| Size | 1.902 x 0.675 (with the mirrors; the body 0.66) x 0.740 units; front -X, up Z |
| Wheels | axles about x -0.642, 0.269, 0.604, z -0.219; tyre radius 0.150, outer side at y 0.305; all six stand free |
| Other | a spare wheel upright behind the cab, a canvas cover, two mirrors on thin arms, a search lamp on the left, an air intake on the right |
| Exhaust | under the frame; its mouth is looked for in B1 |

The fit of the rims is a first one, from the 700 000 face copy; they are fitted again in B1.

**Real vehicle:** 7.366 x 2.50 m ([Wikipedia](https://en.wikipedia.org/wiki/Ural-4320)), about 2.8 m high
([Deagel](https://deagel.com/armies/ural-4320/a002606), rounded).

**Scale:** 3.87 real metres a unit from the length; the body is then 2.56 m wide and the truck 2.87 m high, so no
proportions need correcting. The model is the older cab, with the lamps in the fenders: right for the 1990s.

**The size in the game** with the vehicles' common ratio 0.9025: 3.495 game metres a unit, packed at 1.3: about 244 px long
from the side (the M923A2 258). About 8.7 x 3 tiles, so probably the same **9 x 3** footprint, computed in B2.
`trackLink` = 0.150 x 3.495 x 2 pi = about **3.29 m**, a step of the game 25 degrees of the wheel.

## 2. What went wrong before and is done right from the start

| Found on | Fault | Here |
|---|---|---|
| Tigr-M, M923A2 | one matt roughness (0.85) made the paint flat | the model's own roughness map, `paint_finish.py` in B1 |
| Tigr-M, M923A2, 2S19 | colours matched to a picture: grey, cool | `standard-c`, no picture |
| T-90 | a wheel jumped by a few pixels | pivots on the rims' fitted centres, tyres made round, checked over all phases |
| Tigr-M, M1025 | marks like a propeller | A + B + C + D on one side, a whole turn in 16 phases, six starting angles |
| M1025 | dust lost on rims of the hull's colour | the rims' contrast is checked at the game's size before the full render |
| T-90, M1A2 | white glare on flat plates | `--highlights` if the bonnet or the cab's roof needs it |
| M923A2 | dust and exhaust points too low by the tyres' depth | the ground is taken from the tyres |
| M923A2 | three renders at once slower than one | one Blender at a time |

**New here: three materials.** The generated map gives cover, paint and rubber nearly the same finish. In B1 they are told apart by
place and get their own:

- **metal** (cab, bonnet, fenders, boards, frame): the map's middle at about 0.5, soft reflections on edges and roof ribs;
- **canvas:** about 0.85, no shine, the normal map stronger so that folds and seams read; its lighter, browner green stays;
- **rubber:** about 0.9, no shine; only the dust marks stand out.

## 3. What is reused, what is new

| Part | From | Work |
|---|---|---|
| Wheels cut out, closed, pivots | M923A2 `b1_*.py` | new numbers, no kingpins |
| Finish | `paint_finish.py` | the three materials |
| Marks | `wheel_marks.py` | radii |
| Render | `render_tank_32.py` | a `MODELS` entry; `--gear 16` without `--steer`: `_trk` with all six wheels, 512 frames |
| Packing | `pal.py`, `pack_gear.py`, `pack_shadows.py`, `pack_wreck.py` | one palette for hull and wheels |
| Wreck | M923A2 `wreck/e3_wreck.py` | bows, floor, cab |

**In the game**, new entries at the ends of the lists: body `URAL4320`, vehicle type `URAL_CAR`, profile **242** `PROF_URAL`
"Ural-4320 Cargo Truck" / "Ural-4320", surfaces `URAL_BASIC`, `URAL_DIE`, corpse `URAL_DEAD`, files `ural*`. The places are those that name
the M923A2 now (about 30). Where they ask for the M923A2 as "the truck" they get one common question
(`IsModelTruckBody` / `IsModelTruckType`), so a third truck will need less. The present vehicles must behave and draw as before.

A new game is needed (a new profile and vehicle type).

## 4. Stages

Every stage ends with previews; the game is checked by the user; commits on request. Fewer than the M923A2's seven: no steering,
and the final wheels are ready before the truck enters the game, so nothing is installed twice.

| Stage | Content |
|---|---|
| **B1** | wheels cut out and fitted, gaps closed, three materials, marks; previews at the game's size beside the M923A2 |
| **B2** | hull, shadow, wheels (512), lamps' glow; packed; points, footprint; checks wheel by wheel |
| **E1** | the truck in the game: code, data, schemas, tests, files installed |
| **E2** | wreck, final data, docs |

**Machine time:** B2 about 600 pictures at the M923A2's 1.35 s each, some 15 minutes.

## 5. Decisions

**Decided by the user 2026-12-24: all A but U3, which is B: 30 seats** (its benches stood otherwise, up to 30 soldiers fitted
on the bed).

**U1. Size.** A: from the real length with the common ratio, about 244 px, a little shorter than the M923A2 *(recommended)*.
B: exactly as long as the M923A2.

**U2. Colours.** A: one version, the model's Soviet green in `standard-c` *(recommended: the grade is settled, two versions
are not needed any more)*. B: also a brighter second one to choose from in the game.

**U3. Seats.** A: 20, as the M923A2 *(recommended: the two trucks equal)*. B: 30, the engine's most.

**U4. Cargo.** A: as the M923A2, 16 slots holding twice the Hummer's *(recommended)*. B: as the Hummer's.

**U5. Drive and armour.** A: the M923A2's values: `moveSpeed` 0.8, 40 minutes a sector, fuel 10 a minute, 350 a 100 tiles,
`FLAK_JACKET_Y`, passengers may shoot *(recommended; all in vehicles.json, tuned later)*. B: a little slower and thirstier than it.

**U6. The wreck.** A: warm burnt grey as the other vehicles', the cover burnt away, bare bows left *(recommended)*. B: with the burnt
cover still on.

**U7. The rims.** A: the model's green, faintly dusty on one side *(recommended: true to the photo)*; darkened only if the turning is
hard to see on the B1 previews. B: dark olive from the start, as the M1025's.

## 6. Risks

- **Thin mirror arms and the search lamp** may flicker when turning: looked at in B1, thickened if needed.
- **The spare wheel** stands free behind the cab: it must not be cut out with the others, and gets no mark.
- **Telling the canvas from the metal** by place can miss at the cover's lower edge with its ropes: checked close up in B1.
- **The mud flaps** hang close behind the wheels: their clearance is measured when the tyres are made round.

## Results of stage B1 (2026-12-24)

Work folder `E:/ToBeMerged/Animations/VEHICLES/trucks/ural/`; the whole chain is `b1/finish.sh`.

- **Wheels** (`b1_work.py` -> `ural_work.blend`): six wheels cut out, each turning about its own fitted rim centre, no
  steering; all tyres round, radius 0.151 (`trackLink` 0.151 x 3.495 x 2 pi = 3.316). Nothing of the hull is nearer to
  a tyre than 0.0229 units; the hull and the wheels are closed where they were cut.
- **Three materials** (`b1_masks.py`, new tool `tools/blender/paint_materials.py` -> `ural_finish.blend`), as roughness,
  spread, normal, contrast: metal 0.5, 1.4, 3, 1.4; canvas 0.85, 0.6, 5, 1.5; rubber 0.88, 0.5, 2, 1.3 (the spare wheel
  too).
- **Marks** (`wheel_marks.py --rim 0.077 --radius 0.151` -> `ural_wheels.blend`): A + B + C + D, 16 phases a turn.
- **Render**: the model `ural` in `tools/blender/render_tank_32.py`; one direction with all 16 phases takes about 35 s.
- **Colours**: `standard-c` beside the M923A2: its levels fit, its saturation 1.6 turns the brownish cover rusty. 1.3
  proposed, to be chosen by the user. Previews are from 8 directions, before the palette.
- **Exhaust**: the model has a muffler under the frame (x about -0.17, y about 0) but no pipe's mouth; the place of the
  smoke is chosen in stage B2.

## Results of stage B2 (2026-12-24)

- **Two colour versions** at the user's wish, to compare in the game: `ural` with the saturation 1.3
  (`--match-colours standard-c@1.3`) and `ural_warm` with the common 1.6 (`standard-c`). Each has its hull (32 pictures),
  `_trk` (32 x 16), `_lgt` and `_shd`; `"hull"` in `vehicles.json` chooses. **The user chose 1.3 (`ural`)** after comparing
  them in the game (2026-12-24); `ural_warm` stays as a spare.
- **Chain**: `b2_hull.py` (empties, lamp lenses) -> `b2_run.sh` (render) -> `b2_pack.sh` -> `b2_check.py`.
- **Checked** over all directions and phases: a wheel layer's box moves by 1 px at most, its middle too; the wheels turn
  forwards; the white light lies within 2.6 px of the lamps' points. The widest hull is 255 px.
- **Straight from behind** (direction 0) the turning is hardly seen, only the treads show.
- **Points**: `vehicle_points.py` takes the hull's lowest vertex as the ground, and the hull ends 0.35 m above the tyres'
  ground: 0.35 m added to every height. Exhaust low on the left, between the fuel tank and the middle wheel.

## Results of stage E1 (2026-12-24)

- Body `URAL4320` (40), type `URAL_CAR`, profile 242 `PROF_URAL`, surface `URAL_BASIC`, footprint `URAL.JSD` (9 x 3, the
  M923A2's: 8.64 x 3.07 tiles). Thirty seats, the other values as the M923A2's; no `"steer"`.
- New common questions `IsModelTruckBody` / `IsModelTruckType` for both trucks.
- Until stage E2 the wreck was the M923A2's.
- Built, 415 unit tests pass. Checked in the game by the user 2026-12-24; a new game is needed (new profile).

## Results of stage E2 (2026-12-24)

Scripts `wreck/e2_wreck.py`, `wreck/run.sh`, `wreck/pack.sh`, `wreck/compare.py` in the work folder.

- **The wreck (U6 A)**: the tyres burnt off, the body sunk onto the rims and tilted (2 degrees to the left, 0.8 to the
  rear), the cover burnt away. The model is hollow under it: the bed got a floor, the boards an inner side; five bows
  stand under the cover's seams, a little bent, the fourth sagging. New: the irons of three rows of benches, along both
  sides and in the middle. The metal cab keeps its roof, its windows are black, the spare wheel stays, sooty.
- **Colour**: the Tigr-M's burning with occlusion, light edges and dark seams from the mesh, as the M1025's; packed in
  `standard-c`, saturation 1.3, brightness 1.2 (mean 37, lightest 114; the others 37-39, 111-127).
- **One wreck** for both colour versions, 8 directions, widest 268 px. Installed: `Data/Anims/CORPSES/ural_wreck.png`
  (+ `.json`), `Data/tilecache/URAL_WRECK.jsd` (= `URAL.JSD`).
- **Code**: corpse `URAL_DEAD`, dying surface `URAL_DIE`; its brightness by day and night the live truck's. Built, 415 unit
  tests pass. Checked in the game by the user 2026-12-24.
- **Data**: as set in E1, nothing changed. **All stages are done.**
