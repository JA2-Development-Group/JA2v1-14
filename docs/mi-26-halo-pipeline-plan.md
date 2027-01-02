# Mi-26 Halo: analysis and pipeline plan, the fourth helicopter

2026-12-29, branch `Additional_Animations_Airplanes`. Base: docs/helicopter-standard.md (steps, files, data) and
docs/mh-47e-chinook-pipeline-plan.md (crew of four, ramp, 84 seats). This plan holds only what is different, new or has to be
decided. **Decided 2026-12-29: all decisions A.** All stages, B1 to B4 and G1 to G3, are done (sections 9a to 9g).

## 1. The answers in short

| Question | Answer |
|---|---|
| Can everything be done? | yes; nothing asked for is impossible |
| Model | very good: 8 blades, 5 tail blades on the right side. It is **24 % too high**, its wheels stand too narrow and are too large; to be corrected (M1, M2) |
| Scale | true to the others: the hull is about **1,110 px** long at the game's size, twice the Chinook's 528; the rotor about 1,060 px |
| Crew of four | works already by data (`minCrew`, `crewRoles`) |
| 84 people | the vehicle, saves, squads and drop take them; the player's team has 100 slots, **shared with the vehicles** (section 6) |
| No weapons | nothing to do: no `gunItem`, no `sideGuns`, no missiles |
| One drop, over the ramp | the Chinook's, but the code still leans on the ropes in five places (section 5) |
| Doors and ramp | clamshell doors, ramp and extensions as three layers of their own, one after another |
| New engine code | wider pictures, clamshell doors, a machine with a ramp only, room for 80 people at its end |

The largest limit is not the code but the **room on the maps**: the machine is some 40 tiles long (section 6).

## 2. The models (measured)

Folder `M:\JA2v1-14-Data\Vehicles\Helicopters\` (moved there 2026-12-31); work in `mi26/`. The user's files are never changed. Each is one welded mesh with
one material (colour 4096, normal 4096), nose -X, right +Y.

| File | Polygons | What it is | Use |
|---|---|---|---|
| complete machine | 995,035 | whole helicopter, 8 even main blades, 5 tail blades | **hull, wheels, both rotors** |
| ramp closed | 1,133,936 | whole helicopter, but 6 bent blades | the seams of the shut doors and ramp |
| ramp open | 2,531,721 | whole helicopter, 6 bent blades, three intakes in place of two | **doors with their ribbed insides, ramp, extensions, hold** |

Unlike the Chinook's, all three are whole machines of nearly the same size (fuselage 1.61 to 1.65 units), with the same camouflage. So the
parts of the open one fit our hull much better than the Chinook's did.

Scale by the fuselage: 1.6525 units = 33.73 m, so 20.41 m a unit, 18.42 in the game (x 0.9025, as all vehicles).

| | Model | Real | |
|---|---|---|---|
| main rotor, diameter | 31.7 m | 32.00 m | right |
| tail rotor, diameter | about 6.9 m | 7.61 m | -9 %, lengthen with the blades' repair |
| height, ground to rotor head | 10.1 m | 8.15 m * | **+24 %, correct (M1)** |
| height of the other two models | 9.8 to 10.3 m | 8.15 m * | the same fault in all three |
| wheelbase | 10.0 m | 8.95 m | +12 % |
| track (middle of the pairs) | 4.8 m | 7.17 m * | **-33 %, widen (M2)**; the other two models have 5.9 to 6.6 m |
| main tyres | about 1.5 m | 1.12 m | **+30 %, shrink (M2)** |
| hull, width | 4.0 m | no source; the hold alone is 3.2 to 3.3 m wide | plausible |

\* The 8.145 m are given by the sources as the height without saying up to where; read here as the rotor head, since with the tail rotor the machine
is clearly higher. The track is from general knowledge, not confirmed by a page read. Both are looked at again in B1 against drawings.

Other findings:

- **1990s:** red stars (since removed, section 9h), brown and green over light blue, round windows, no modern fairings: right for that time.
- The blades droop evenly; one good blade is copied eight times, as on the others.
- The closed rear of the complete model has only faint seams; they are taken over from the other two.
- In the open model the hold is open right through to the cockpit; its windows are holes: a dark inside and glass, as on the Chinook.
- No loose operators, ropes or hooks anywhere in the model. The hold shows a floor, walls and a few chests; the chests go, they would stand in
  the soldiers' way.

**Trials (done, `mi26/try/`):** `p_height.png` the model as it is and with its height corrected; `p_scale.png` beside the Apache, Mi-24V,
Chinook and M923A2 at the game's size; `p_open.png` the open machine in the two directions of the drop.

## 3. The real machine

- Eight-blade main rotor, 132 rpm, clockwise seen from above; five-blade tail rotor on the right.
- Fixed wheels, twin tyres on all three legs. So no `_air` layer.
- Real crews are of five as a rule, some sources give four for the Mi-26T. The four asked for (two pilots, two flight technicians) are plausible.
- 80 to 90 soldiers by source. The 80 asked for are right. Unarmed.
- **The rear:** a lower door hinged at the bottom, with a folding ramp in one piece with it, and two clamshell doors above; shut, the three form the
  rear wall of the hold. Moved hydraulically.
- **Order of opening.** No page read gives it in words. It follows from the shape and the reference pictures: the clamshell doors lie over the
  edge of the lower door and swing out to the sides, so they go first:
  1. both clamshell doors swing outwards together,
  2. the lower door comes down as the ramp,
  3. its two extensions unfold to the ground.
  Shutting is the same backwards. If the user has a film or manual that says otherwise, only the order of the phases changes.

## 4. The pictures

As the standard, with these differences:

| Layer | Content | Pictures |
|---|---|---|
| `mi26`, `_shd`, `_trk`, `_lgt` | hull, shadow, wheels (three legs with twin tyres), lamps | 32 (`_trk` x 16) |
| `_mro`, `_mrs` | main rotor, 45 degrees from blade to blade; smears | 64 / 16 each |
| `_tro`, `_trs` | tail rotor, repeats after 72 degrees | 32 directions |
| `_cld` **new** | clamshell door on the far side, with its ribs | 2 x 16 |
| `_cln` **new** | clamshell door on the viewer's side | 2 x 16 |
| `_rmp` | lower door as the ramp, the hold behind it | 2 x 16 |
| `_rmx` | extensions | 2 x 8 |
| `_rmh` | hull without its shut rear | 2 x 1 |

- The two clamshell doors are layers of their own because **soldiers walk between them**: the far one is drawn before the soldiers, the near one after them.
- All of these only for the two directions of the drop, hull 0 and 24, as the Chinook's. In the trial both show the ramp, the extensions, one
  door's inside and the other's outside. The tail boom does not hide the ramp.
- **Smear:** at most 22.5 degrees (half of a pitch). The speed is 380 degrees a second, the same share of a pitch per picture as the Apache's and the Chinook's;
  with eight blades it looks calm, as the real one does.
- **Memory:** a picture of this rotor has about 3.2 times the Chinook's pixels. `_mrs` would need some 125 MB (Chinook 40). In B3 the number
  of smears is chosen so that it stays near 60 to 80 MB; seen at the game's size.
- Renders at 4,200 px or more; 3,600 cut the rotor off in the trial. The trials took under 10 s a picture, so each set of 32 is a matter of minutes.

## 5. What is new in the engine

All by data in `vehicles.json`, nothing asks for "Mi-26" by name. The other three helicopters keep their data and behaviour.

**Wider pictures.** Now 760 px at most (`pbZChange` 40 strips of 20 px, `MAX_TANK_LAYER_FRAME_WIDTH`). Needed: about 1,200. So 64 strips and
1,240 px, checked in all places that use them (Animation_Data, RenderWorld, Structure, VObject_Blitters). `RenderWorld.cc` looks for rotors 520 px beside
their tile; here it takes about 680, worked out from the data instead of a fixed number.

**Clamshell doors.** `_cld` and `_cln`; the door's phase, the ramp's and the extensions' run one after another. A helicopter without these files, the Chinook,
opens as before. Times: doors 2.0 s, ramp 2.4 s, extensions 1.2 s, together 5.6 s.

**A machine with a ramp only.** A `rampWay` and no rope point means: no ropes. Where the code leans on ropes today:

| Place | Today | For the Mi-26 |
|---|---|---|
| choice box | Ropes / Ramp / Cancel | no box, there is one way only |
| "Anywhere", no room at the place | Ramp greyed, ropes left | the tiles' circle shows no landing there and a click says "no room for the ramp" (D1) |
| "Map Edges", no room at the entry point | ropes | the nearest place with room, searched farther from the edge inwards (D1) |
| the place is lost on the way | falls back to ropes | another place is looked for, wider each time; if there is none, it hovers on and says so |
| ESC, time limit | puts them at the spot | the same, nobody is lost |

**Room for 80 people:**

- They walk off to free tiles in a square of 11 x 11 behind the ramp. That is about 100 tiles at best: too few on a real map. The square grows with
  the number aboard.
- At most 3 men in one file on the ramp. Its way is longer than the Chinook's, some 5 seconds, so that number is worked out from the length; else the gap
  between two men would be 0.9 s in place of 0.65.
- **How long:** 80 men in two files are out in about 55 to 60 s, with doors and ramp some 70 s. ESC ends it at once. The time limit of 45 s counts from
  the last man out, so it doesn't end the drop.
- For ESC and a crash the search for free tiles reaches 12 tiles; enough in the open, widened with the number as well.

**On the ground and on a roof** as the Chinook: on the ground it lands, the extensions on the ground; at a roof it hovers one storey high, the hull outside
the building. New: the tiles under the opened clamshell doors must be free of walls and trees, they stand out about 4 m from the middle.

**Type, body, profile:** `MI26_HELI`, `MI26` 44, profile 246 `PROF_MI26`, corpse `MI26_DEAD`. `SAVE_GAME_VERSION` 128: **a new game is needed**.

## 6. 84 people and the size: what was checked

| Mechanism | Limit in the code | Enough? |
|---|---|---|
| seats of a vehicle, saved vehicle | 84 | yes, exactly |
| squad | 100 | yes |
| people of a drop | 100 | yes |
| team panel (large) | scrolls, seats beyond the panel are filled in | yes; to be looked at with 84 in G1 |
| boarding with CTRL, two-step exit | all seats | yes |
| lists on the strategic map | 100 people + 27 vehicles | yes |
| **the player's team** | **100 slots, people and vehicles together** | with 84 people at most 16 vehicles |
| people to be hired | about 140 (105 A.I.M., 11 M.E.R.C., 18 recruits, 6 I.M.P.) | yes |

- There are 19 vehicle profiles, with the Mi-26 20. With all of them owned, as in the test in A9, at most 80 people fit into the team, so 76
  passengers. In a normal game this is no limit (T1).
- Not yet run: a drop with 80 men, the panel with 84. That is part of G1 and G4.

**Room on the ground.** A tile is 0.85 m of the machine, so it is about 40 tiles long; the rotor covers 38. By the model it touches 200 tiles, 136 to 156 of them
below 2 to 3 m; the tail boom is 3.9 m up. A footprint may have 255 tiles.

- Recommended: the boom is **not** part of the footprint on the ground (F1): one can walk under it, and it finds more places. About 155 tiles, Chinook 97.
- The **wreck** lies on the ground with its whole length: about 200 tiles and the wheels' and blades' pieces. The loose blades don't block, or 255 would be passed.
- By `HelicopterCrashTiles()` it may then lie some 23 tiles from where it was hit. The Chinook finds room from 97 % (A11), 75 % (A10) and 51 % (A8) of all places; the
  Mi-26 will find clearly less. From the others it blows up without a wreck, as the rule is. Measured in G1 and G5.
- In narrow sectors (towns, woods) there may be **no landing place at all**. Then nobody gets out by the ramp there, and there are no ropes. This is
  the price of the one variant; the order says so and the helicopter flies on.
- On a screen of 1366 x 768 it takes four fifths of the width.

## 7. Taken over unchanged

Preparation of model, materials and light, colour and gloss standard, Lanczos with hard edge, 32 directions, engines, take-off, landing, flight, heights,
hover, code shadow, wheels with marks, lamps, dust, damage, repairs, Waldo, fuel, inventory, flight between sectors, refused landing, box above enemies, group boarding, vehicle
groups, two-step exit, free camera and radar map in a drop, ESC, explosion in the air, smoke, fall, crash.

Fuel, first values: 1,000 a sector (Chinook 600; an estimate for a much heavier machine, to be tuned in the game), 10 minutes a sector as the Chinook (cruise 255 km/h).

## 8. Decisions

First letter = recommended; **all A were chosen on 2026-12-29.**

| | Question | A | B | C |
|---|---|---|---|---|
| **S1** | size in the game | **true scale**, hull 1,110 px | 85 %, hull 945 px: more room on the maps, but the Chinook then looks too large beside it | |
| **M1** | height | corrected to the real 8.15 m | as in the model, 24 % too high | half of it |
| **M2** | wheels | real tyres, track and wheelbase | as in the model | |
| **M3** | red stars | stay | go | first A, since 2026-12-29 **B: go** (section 9h) |
| **F1** | footprint on the ground | without the tail boom, one walks under it | with it | |
| **D1** | no room for the ramp | the nearest place with room; if there is none a message, all stay aboard | they are put on the map at once, without a picture | |
| **D2** | soldiers on the ramp | two files, about a minute for 80 | three files, about 40 s; new code | |
| **D3** | opening | one after another: doors, ramp, extensions; 5.6 s | overlapping, about 4 s | |
| **P1** | panel | the Apache's picture, its weapon fields empty | a new picture from the user | |
| **T1** | team of 100 slots | stays | 120, so that 84 people and all vehicles fit; more memory and larger saves | |

## 9. Stages

Each ends with previews or a build with unit tests, then the user's check in the game; commits on request.

| Stage | Content | To see |
|---|---|---|
| **B1** | height, wheels, one blade copied, tail rotor, glass, dark inside, colours, wheel marks | previews at the game's size |
| **B2** | hull, shadow, wheels, lamps in 32 directions; footprint | sheet of all directions |
| **B3** | main and tail rotor with smears, memory measured | film of both turning |
| **B4** | clamshell doors, ramp, extensions, hold, fitted to our hull | film of opening and shutting, both directions |
| **G1** | wide pictures, type, body, profile, 84 seats, four crew names, both rotors; ground, flight, strategic map | drives and flies, full with 84 |
| **G2** | clamshell doors and the drop over the ramp, on ground and roof, without ropes; 80 men; ESC | drop on ground and roof |
| **G3** | being hit, crash, burnt wreck (two variants to choose from) | shot down |

Seven stages in place of the Chinook's ten: no guns, no ropes. The rear (B4) can be made at the same time as G1.

Before G1: a civilian with profile 246 has to stand in A9 (map editor), with room for 40 x 10 tiles, as for the other three. That is the user's step.

## 9a. Stage B1, as built (2026-12-29)

Folder `mi26/`: `base.py` (the user's file turned, `mi26_base.blend`), `b1_work.py`, `b1_masks.py`, `finish.sh`, previews `prev.sh`, `prev8.py`;
all of it: `all.sh`. Result `mi26_wheels.blend`: Hull, main_rotor, tail_rotor, six wheels, `running_gear`. `render_tank_32.py` knows it as `--model mi26`.

- **Heights** x 0.839, the belly 0.85 m above the ground: rotor head at 8.2 m, tail rotor's top at 11.5 m. The plan's 0.803 was for the
  whole machine with its far too large wheels; with real wheels the hull needs less. The round windows and the stars are kept round.
- **Wheels:** tyres 1.12 and 0.90 m, wheelbase 8.95 m, 8.2 m over the main wheels. The model's thin struts can't be pulled apart by a metre,
  so both main legs are new: shock strut, beams above, struts below. The camouflage on the outer tyres is gone.
- **Main rotor:** the best blade with its eighth of the head, eight times, 32.0 m, half of the droop. **Tail rotor:** the best blade five times, 7.61 m.
- **Paint:** as the Mi-24V, the pale parts lowered; the light blue greyer, or it glares in the game's grade; the soot behind the exhausts lighter.
- **Not confirmed by a source:** the track (7.17 m) and that the 8.145 m are up to the rotor head. Two more searches found nothing. The overall width
  over the wheels (8.15 to 8.2 m) fits that track.
- With its rotor the machine takes up to 1,320 px across. Hull, rotor and tail rotor are separate pictures, so the limits of section 5 stand.

## 9b. Stage B2, as built (2026-12-29)

Packed files in `mi26/b2/game`, not yet in the game; scripts `b2_hull.py`, `b2_run.sh`, `b2_pack.sh`, `b2_plan.sh`, checks `b2_check.py`, `b2_night.py`.

| File | Frames | Widest | Highest |
|---|---|---|---|
| `mi26` | 32 | 1,119 px | 718 px |
| `mi26_shd` | 32 | 1,175 px | 565 px |
| `mi26_trk` | 32 x 16 phases | 360 px | 196 px |
| `mi26_lgt` | 32 | 936 px | 366 px |

- The limit of 1,240 px planned for G1 is enough. One palette for all, the rotors included.
- **Lamps:** red left and green right on the sides behind the cockpit, white on the fin, landing light under the nose. Their places on the real
  machine were not looked up.
- **Wheel marks:** one track a side, in the middle of each pair of main wheels.
- **Footprint** `b2/MI26.JSD`: 129 tiles across the corners, 131 straight (Chinook 91 and 97). What hangs higher than 2.5 m is left out, so one walks
  under the tail boom (F1). With all of it there would be 174 and 179.
- **Tools:** `render_tank_32.py --gear` renders only the part round the wheels in pictures over 3,000 px; `pack_gear.py --max-width`;
  `make_shape_jsd.py --leave-over`. The Chinook's footprint comes out byte for byte as before.
- Times at 4,200 px: lamps 8 minutes, shadow 6, hull and wheels 29, packing 8.
- Points for `vehicles.json` (exhausts, tracks, lamp, both hubs): `b2/log/points.txt`.

## 9c. Stage B3, as built (2026-12-29)

Packed into `mi26/b2/game` with `b2_pack.sh rotor tail`; `b3_all.sh` makes the stills and the film (`b3_film.py`, the layers moved as `Helicopter.cc` does).

| File | Frames | Widest | In memory |
|---|---|---|---|
| `mi26_mro` | 64 phases of 45 degrees | 1,061 px | palette, compressed (2.6 MB as PNG) |
| `mi26_mrs` | 3 levels x 16 | 1,063 px | 102 MB |
| `mi26_tro` | 32 x 16 phases of 72 degrees | 245 px | palette, compressed (2.2 MB as PNG) |
| `mi26_trs` | 32 x 8 | 254 px | 36 MB, and 9 MB for its outline |

- **Three levels of smear** (5.6, 11.25 and 22.5 degrees), chosen by the user on 2026-12-29 over two (68 MB) for a softer change from sharp
  blades; four would be 136 MB. The 60 to 80 MB aimed at in section 4 are given up for it. They begin at 18, 35 and 71 % of the full speed.
  The engine reads the number of levels from the file and needs no change.
- **No outline for `_mrs`:** the game keeps another byte a pixel for one, which the main rotor never uses; `"outline": false` saves 25 MB here.
  `pack_helicopter.py` now writes it for every `_mrs` and `_rrs`; the files of the other helicopters are as they were.
- **Tail rotor smeared in 8 phases** (`--tail-smear-phases 8`) in place of 16: half the memory; the engine counts them from the file.
- **For `vehicles.json` (G1):** `rotor` blades 8, hub [3.99, 0, 7.03], degreesPerSecond 380, smear 22.5, clockwise true;
  `tailRotor` repeatsAfter 72, degreesPerSecond 540.
- Seen in stills and in the film: spinning up, take-off, hover through all 32 directions, landing, stopping. Drawing speed is measured in G1.
- Times at 4,200 px: main rotor 11 minutes, tail rotor 20, packing 8.

## 9d. Stage B4, as built (2026-12-29)

Work folder `mi26/b4`: `rear.py` builds the mechanism on `b2/mi26_hull.blend` before `render_tank_32.py` runs, `run.sh` renders, `pack.sh` packs into
`b4/game`, `check.py` and `film.py` show it. Only the two directions of a drop are drawn (render frames 4 and 28).

| File | Frames | Widest | Shows |
|---|---|---|---|
| `mi26_rmh` | 2 x 1 | 824 px | the hull without its doors and ramp |
| `mi26_cld` | 2 x 16 | 69 px | the door on the far side |
| `mi26_cln` | 2 x 16 | 174 px | the door on the near side |
| `mi26_rmp` | 2 x 16 | 153 px | ramp and hold |
| `mi26_rmx` | 2 x 8 | 178 px | ramp, hold and extensions in one picture |

- **Mechanism:** the doors' outer skin is our own hull's, cut along its seams; their ribs, the deck, the extensions and the hold come from the user's
  open model. The doors swing out by 112 degrees (88 and 135 were tried: this shows both the ramp and the ribs of the far door). The ramp goes from
  11.3 degrees up to 15.4 degrees down, the extensions lie folded on it and turn over its edge. No ropes, no operators.
- **Order of drawing (G1, G2).** Everything shut: the plain hull. Doors moving (1 to 15): `_rmh`, `_rmp` 1, `_cld`, `_cln`. Doors open (16):
  `_cld` 16, `_rmp` (or `_rmx`, which takes its place), the soldiers, `_rmh`, `_cln` 16. The hull comes after the soldiers here: one still
  inside is hidden by it, and the near door covers a man on the ramp.
- **Times** (D3): doors 2.0 s, ramp 2.4 s, extensions 1.2 s; shutting in reverse.
- **Checked:** the packed layers put together differ from renders of the whole helicopter by at most 11 pixels (four states, both directions).
  Two faults found and mended: with the wheels hidden the helicopter stood a few pixels too low (the render stands it on its lowest visible
  part, so the wheels now stay in and are only not seen), and the opened doors glared in the sun (their skin is dull now).
- **Tool:** `pack_helicopter.py --doors` has `--alone` for parts rendered one by one, with a list of folders for each direction divided by `;`.
- Rendering takes about 36 s a state at 4,200 px, 35 minutes in all.
- Not confirmed by a source: that the real doors open before the ramp; it is derived from photographs.

## 9e. Stage G1, as built (2026-12-29)

**Type.** Vehicle type 19 `MI26_HELI`, body `MI26`, profile 246, 84 seats, `minCrew` 4, no weapons and no drop yet (G2). Save version 128:
a new game is needed. Its dead body showed the Chinook's wreck until G3. In A9 it stands where a civilian with profile 246 is placed in
the map editor; it needs room of about 40 x 10 tiles.

**Wide pictures.** Layers may be 1,240 px wide (`MAX_TANK_LAYER_FRAME_WIDTH`), `pbZChange` has 64 strips. How far around the view a
helicopter's tile is still looked for comes from its rotor's hub and radius (`HelicopterReach`); corpses and rockets keep the old reach.

**Drawing speed.** Its rotor and its shadow are some hundred thousand see-through pixels in each frame. `DitheredPixel` has a way with
shifts only for the usual 5-6-5 pixels, exactly the same result (test `PNG.ditheredBlendIsExact`). A full frame with the Mi-26 in the
middle, software renderer, no window: 40 ms before, 28 ms after. All helicopters gain.

**Turning beside obstacles (all vehicles).** The path finder accepts a turn on the tile to either side; the vehicle always turned to the
quicker one. With that side blocked the hull stopped askew, drove on sideways and lost its footprint. Now it turns to the side with
room (`VehicleTurnSide`). Seen with the Mi-26 because of its length; any vehicle could do it.

**Checked without a window:** refusal with one to three crew, 84 aboard, take-off, all eight directions, over houses, saving and loading
in the air (each of the 71 with a profile in the seat again), landing, 16 tiles driven between the other vehicles with two turns the
long way. Not checked: the strategic flight, night, 84 people with profiles.

## 9f. Stage G2, as built (2026-12-29)

**The drop.** One way out only, over the ramp, on the ground (landed, engines on) or on a flat roof (hovering at the ramp's
height). No ropes, no operators, no box that asks for the way. Order: clamshell doors 2.0 s, ramp, extensions; then two files
of soldiers; at the end the same backwards. 80 men are out 54 s after the first one walks.

**Data.** A `rampWay` without `ropePoint` = ramp only. `rampDoors` [front, back, side] is the space the clamshell doors need:
no wall, tree or roof edge may stand there. The Mi-26's footprint reaches over the ramp's end, so `rampWay` has a fifth point
(-5.5 m), the first tile behind the footprint. With its end inside the footprint every man waited 3 s for a tile that is
never free (150 s for 80), and no roof was ever accepted.

**Room (D1).** The nearest place with room is taken: first near the circle, at the map's edge up to the whole sector. None
near the chosen place: message, and the choice stays open. None in the whole sector: message, all stay aboard, the helicopter
waits as the player's own. At a roof the hull hangs one storey high and may be over any flat roof (section 9i). A full
roof sends the rest to the ground beside it; when no tile is left, the rest go back aboard with a message.

**Pictures.** `_cld` far door, `_cln` near door, `_rmh` hull with the open tail, `_rmp` ramp, `_rmx` extensions. The far door
is drawn before the open ramp, but after it while the doors move. Each of these layers lies one depth step before the one
drawn before it; at the same depth the near door was drawn as dots where it covers the ramp. Hull and near door hide the
men who walk in the hold.

**Checked without a window** (80 men each): ground, roof in A10, map edge, no room at the chosen place, no room in the whole
sector, ESC as the drop begins and ESC 28 s after it: always 80 men on 80 different tiles, or 80 aboard where there was no
room. The Chinook still drops six men over its ramp. Not checked: the look in the player's own game.

## 9g. Stage G3, as built (2026-12-29)

**The wreck.** `mi26_wreck` in `Anims/CORPSES`: 8 directions, 1,083 px at the widest with its shadow. The user chose A: on its belly, the
tail boom torn off and lying beside it, as the Apache's and the Mi-24V's; B had the fuselage broken in two behind the main legs.
The main legs are gone, their four wheels lie beside it, two pieces of blades and half of the stabiliser too. The engines, the hold's roof
and the sides have holes with a black shell behind them.

**Footprint.** `Tilecache/MI26_WRECK.jsd` from the wreck's own shape: 186 tiles in the straight directions, 198 in the others, the
hanging blades and the tail included; 255 is the most.

**Files.** `mi26/g3`: `g3_wreck.py` (model), `g3_run.sh VERSION FRAMES` (model, pictures, shadows; about 75 s a direction),
`g3_pack.sh` (picture and footprint, colours as the other wrecks).

**Code.** The hit, the fall, the explosion, the smoke and the people beneath are the common rules. For the wreck itself only its
name for `MI26_DIE` and `MI26_DEAD`.

**Two people on one tile, cured for all helicopters.** `HeliDropSpotIsFree()` knew the end of another one's way, but not the step he
was taking: one put on that tile shared it with him. `TileBesideWreck()`, which pushes people out from under a wreck, asks the same
function now.

**How far it may lie** from where it was hit: `HelicopterCrashTiles()` gives 21 to 23 tiles, by its direction. Share of all places
on the map from which it finds room (measured with 23):

| Map | 8 tiles | 16 tiles | 23 tiles |
|---|---|---|---|
| A9 | 89% | | 98% |
| A11 | 76% | 92% | 97% |
| A10 | 28% | 59% | 85% |
| A8 | 16% | 38% | 58% |

From the others it blows up and leaves no wreck, as the others do.

**Checked without a screen.** Shot down 25 s into the drop with 84 aboard: A11 and A8 80 alive on 80 tiles, A10 79 on 79 (one had
15 life and died in the blast); the crew dead every time. Shot at in the hover by an enemy with a rocket launcher, in flight, on the
ground, among houses and above people (those beneath die): the wreck lies there, all of its 186 tiles solid. Over water: no wreck. The
MH-47E shot down in its drop as before.

**Testing with a full team.** `MERCS_HIRED_FOR_TESTING` (Game_Init.h, 90 now, **0 before a merge**): a new game begins with 90 A.I.M. mercs
hired, for two weeks, free of charge and with their equipment, and Expert is chosen in its options. They land in A9 at 7:00 on ropes;
ESC puts them all down at once. Not 100: the vehicles share the team's 100 places, so 90 leave room for ten. With the team full nobody
can take another vehicle; it used to be a crash, now a message (`AddSoldierToVehicle()`).

## 9h. The red stars removed (2026-12-29)

The user's decision: no political or national markings on the Mi-26, so nobody can take them for a statement. There were four stars: both sides
of the hull and both sides of the fin. The small red marks at the doors are no symbols and stay.

- **In the texture**, not in the model: colour picture, normal map (the outline stood out in relief) and roughness map (it shone). The camouflage's
  two colours are continued from around each star; panel lines and grain are kept. The shape is unchanged.
- **Made again:** the hull's 32 pictures (`mi26`), the hull of the drop (`mi26_rmh`) and the wreck (`mi26_wreck`, where the outlines showed under the
  soot). Same size, offsets and palette. **Not touched:** rotors, shadows, wheels, lamps, ramp, doors, structures, code.
- **Tools** in `mi26/stars/`: `unstar.py` (the hull), `wreck.py` (the same texels in the wreck), `pack_rmh.py`, `pack_wreck_keep.py`,
  `final.sh` (renders, packing, checks). The grade is still worked out from the old renders, so no other colour moves. The model with stars is kept as `b2/mi26_hull_stars.blend`.

## 9i. Room at a roof, corrected (2026-12-29)

**The fault.** No circle came on 46 of the 139 flat roofs of all surface sectors (C13: the large roof not at all, the one in the west on
10 of 99 tiles). The game marks bushes and burnt stumps as trees too, and any tree below the hull refused the place, though the
hull hangs one storey (50 px) high. Only the Mi-26 showed it: the others have ropes. The number of soldiers has no part in it.

**The rule now**, for every helicopter with a ramp, at a roof only (on the ground nothing has changed):
- a tree is in the way only if its picture is higher than a storey,
- the hull may hang over flat roofs, the neighbours' and the one the soldiers walk to; all are one storey high,
- before the hinge a slant roof, things and people on a roof are still in the way; behind the hinge they are not, as before.

**Result:** 8 roofs without a circle are left (C4, I14, O4, D5, G1, B14, E9, H1): high trees, slant roofs, the edge of the map. Run
without a window with 80 men each: both roofs in C13 and one in C5 with the hull over the neighbour's roof: 80 men on 80 tiles.

## 10. Risks

- **Room on the maps** (section 6) is the greatest one; measured in G1 on several sectors before the drop is built.
- **Fitting the rear** (B4): cut along our hull's own seams. Easier than the Chinook's, since both models have nearly the same proportions, but the same
  height correction has to be made to both.
- **Wide pictures** touch the drawing of everything: Apache, Mi-24V, Chinook, tanks and wrecks are checked again in G1.
- **Depth:** a hull 40 tiles long before and behind houses and trees; the z-strips are checked at both ends.
- **Correcting the height** makes round things oval: wheels, rotor heads and stars are set right or exchanged in B1.
- **Speed:** a smeared rotor of 1,080 x 540 px in each picture; measured in G1 on the user's machine.

## 11. Where the other helicopters' files are

Since 2026-12-29 the Apache's and the Mi-24V's models and work folders (`ah64/`, `mi24/`) are in `F:\JA2v1-14-Data\Vehicles\`. The scripts of `mh47/`
import `game.py` from `ah64/` by its old path; the Mi-26's use the new one. Old scripts are only changed if they are run again.

## 12. Sources

- https://all-aero.com/2025/02/18/mil-mi-26-mi-27 (rotors, wheelbase, tyres, doors and ramp, crew)
- https://man.fas.org/dod-101/sys/ac/row/mi-26.htm (hold, tail rotor's side, no armament)
- https://en.wikipedia.org/wiki/Mil_Mi-26 (height, hold, 1983)
- the rotor's direction only from search results, not from a page read: https://skybrary.aero/aircraft/mi26
