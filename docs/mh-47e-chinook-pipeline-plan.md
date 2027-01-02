# MH-47E Chinook: analysis and pipeline plan, the third helicopter

2026-12-28, branch `Additional_Animations_Airplanes`. Base: docs/helicopter-standard.md (steps, files, data),
docs/mi-24v-hind-e-pipeline-plan.md, docs/mi-24v-sliding-doors-plan.md, docs/helicopter-panel-plan.md. This plan holds only what is
different, new or has to be decided. No game code exists for the Chinook yet.

## 1. The answers in short

| Question | Answer |
|---|---|
| Can everything be done? | yes; nothing asked for is impossible, four things need new engine code: second rotor, second gun, ramp, three ropes at once |
| Model | good; rotor blades about 20 % too short, everything else within what can be left (M1) |
| Guns at the game's size | A can hardly be seen; **F (2 x thicker, 1.5 x longer) recommended**, the same as chosen for the Mi-24V; D is the slimmer choice (W1) |
| Crew of four | `"minCrew": 4` works already; new are the names of the seats and a gunner for each gun |
| 30 people | works: the Ural has 30 seats already; 4 + 26 (since 2026-12-28 34 seats: 4 + 30) |
| Two weapon slots | yes, the panel's section "Systems" has two fields; each gun gets its own |
| Ramp variant A and B | both, from the same new layers, only in two directions of the hull |
| Three soldiers at once | yes: the ropes hang about one tile apart, so the three come down on neighbouring tiles |
| Simulated covering fire | yes, pictures and sound only |

## 2. The models (measured)

Folder `M:\JA2v1-14-Data\Vehicles\Helicopters\` (moved there 2026-12-31); work in `mh47/`. The user's files are never changed. Each is one welded mesh with
one material (colour and normal 4096).

| File | Polygons | Use |
|---|---|---|
| complete machine | 1,224,572 | hull, wheels, rotors, guns; nose -X, right +Y as the others |
| rear part, ramp shut | 2,696,301 | detail of the shut door and ramp, only if the complete model's own is not good enough |
| rear part, ramp open | 6,389,389 | ramp, two extensions, hold, two operators, three ropes |

Scale by the fuselage: 1.207 units = 15.6 to 15.9 m, so about 13.0 m a unit, 11.73 in the game (x 0.9025, as the Mi-24V).

| | Model | Real | |
|---|---|---|---|
| distance between the hubs | 11.4 m | 11.86 m * | -4 %, left |
| rotor radius, front / rear | 7.1 to 7.8 m / 7.3 m | 9.14 m | **about -20 %, lengthen** |
| wheelbase | 7.6 m | 6.86 m * | +11 %, left |
| height, ground to rear hub | 6.2 m | 5.7 m | +8 %, left |
| wheels, across | 0.75 m | not confirmed | left unless a source is found in B1 |
| length with rotors turning | after the change 29.7 m | 30.1 m | right |

\* from general knowledge, not confirmed by a page read for this plan.

Other findings:

- The model has a refuelling tube low on **both** sides; the real one has one, on the right (M2).
- The blades stand unevenly and droop: one is copied three times, for both rotors, as on the Mi-24V.
- Gun windows are open holes one can look through: a dark inside is needed behind them.
- The open rear part does not match the complete model: other proportions, a cut hull. It cannot simply replace the tail. As with the
  Mi-24V's doors the opening is cut out of **our** hull along its own seams, and ramp, hold, extensions and hooks are fitted into it.
- The operators are too small for the opening, about 1.3 m by its scale: enlarged to a soldier's height.
- The real ramp has **three** movable extensions, the model two. Two are kept, as asked.

**Size in the game:** hull about 520 px (limit 600). One rotor of 18.3 m is about 580 px sharp and 605 smeared, just over the limit; see section 5.

## 3. The real machine

- Two three-blade rotors, turning against each other, partly overlapping, kept in step by shafts: their blades pass between each other. The
  front one turns anticlockwise, the rear one clockwise, seen from above *.
- Crew: two pilots, flight engineer, crew chief is the smallest tactical crew. The four seats asked for are right.
- Rear opening: the upper cargo door slides into the ramp when it goes down; the ramp opens backwards and down. It may be opened in
  flight; for take-off and landing it is at floor level or above.
- **Extensions:** hinged on the ramp's upper rear edge. For flight the manual gives two positions: stowed in the aircraft, or turned
  over **onto the ramp**. This confirms the user's note: they fold onto its surface, not into it.
- The MH-47D/E of the 160th had a fast-rope system. No source was found for how many ropes hang over the ramp; three as in the model.

## 4. The gun trial (done, `helicopters/mh47/`)

`b1_try.py` cuts both guns at the windows and makes seven sets of barrels, scaled about the mount along the barrels' own axis. The mount
keeps its size. The rest of the machine, light, camera, reduction and grade are the same in all seven; the grade is worked out from A alone.

| | Thickness | Length | At the game's size |
|---|---|---|---|
| A | 1 | 1 | a thin line, lost before the hull |
| B | 1.5 | 1 | seen, but short |
| C | 2 | 1 | clear, stubby |
| D | 1.5 | 1.5 | seen, slim, natural |
| E | 1.5 | 2 | too long for a Minigun |
| **F** | **2** | **1.5** | **clear in all directions, still in proportion** |
| G | 2 | 2 | the clearest, but looks like a cannon |

Pictures: `try/cmp_2x.png` (guns, twice enlarged), `try/cmp_1x_12.png`, `try/cmp_1x_20.png` (whole machine at the game's size).

## 5. What is new in the engine

All of it is data in `vehicles.json`, nothing asks for "Chinook" by name, so the next transport helicopters (a Mi-26 lies in the folder) use it too.

**Second rotor.** New optional key `"rearRotor"` (hub, own pictures `_rro`, `_rrs`); `"tailRotor"` becomes optional. Its angle is worked out
from the first one: opposite direction, half a pitch shifted. Nothing more to save, and the blades never meet.

- Order: front rotor, then the **rear pylon** as a small layer of its own (`_pyl`, 32 pictures; it is higher than the front rotor and has to
  cover it when the nose points away), then the rear rotor.
- The shadow takes both rotors. The search for pictures reaching into the screen (`RenderWorld.cc`, 400 px to the side) must reach about
  500 px, worked out from the data. The width limit is raised from 600 px so far that the smeared rotor fits, and the z-strips
  behind it are checked with it.

**Second gun.** `"gunItem"` becomes a list of mounts: item, point, side, arc, seat of its gunner, own pictures.

- Left gun = Crew Chief, right gun = Flight Engineer. The player chooses which one fires (CTRL+Q or a click on the weapon's window; until
  2026-12-28 the one on the target's side did by itself). If the target is beyond its arc, the hull turns first. One gun fires at a time, both use the same action points.
- Each has its own ammunition, condition, direction and place in "Systems". The M134 (item 2005, 7.62 x 51, belts of 1,000) exists.
- Flash: a single flame forward along the barrels, no side jets.
- A gun on the far side is drawn under the hull, the near one over it.

**Crew.** New key `"crewRoles"`: the names of the required seats. The message about a missing member names it. "Flight Engineer (Gunner)" is
used where it fits, otherwise "Engineer (Gunner)" (92 px in the panel's font). Without the key all works as today.

**Ramp.** New layers, drawn only during a drop, 2 directions of the hull:

| Layer | Content | Pictures |
|---|---|---|
| `_rmp` | upper door, ramp, hold behind them | 2 x 16 |
| `_rmx` | extensions unfolding from the ramp's surface | 2 x 8 |
| `_rop` | operators, hooks (variant B only) | 2 x 1 |
| `_rmh` | hull without the tail's lower part, instead of the hull while open (added in B5) | 2 x 1 |

The ropes are drawn by the game, as the Mi-24V's. So about 50 small pictures instead of new hull sets; shut, no layer is drawn.

**Direction for the drop.** The Mi-24V stands sideways (4 and 20). For the ramp these are wrong: in 20 it cannot be seen. A trial of the rear
part in six directions shows 4 and 28 as best: the tail points to the viewer's lower left or lower right, hold,
operators, ropes and extensions are all seen, and nobody is hidden by the hull. The two directions become data.

## 6. The two drops

**A, over the ramp.** It stands with the ramp's end at the spot. The ramp opens, the extensions unfold, the soldiers appear in the hold,
walk down in two files and step onto the tile. Then extensions and ramp go back. No ropes, no operators.

- On a **roof** it hovers one storey high, the ramp's end on the roof's edge, the hull outside the building.
- On the **ground** it has to stand on its wheels: hovering at 0 px it would stand in people and walls. It needs a free landing place there (D2).

**B, fast rope.** It hovers at the ropes' height, the ramp opens, the extensions stay folded on it, the operators stand at the outer ropes. Three
soldiers go down together, each on his rope; the next three follow when all three ropes are free. 30 soldiers are 10 rounds instead of 30.
The three spots are neighbouring tiles; if one is not free, the nearest free one is taken, or that rope is left out. The animation `HELIDROP`
is used as it is; what is new is that the game keeps three men and ropes instead of one.

**Choice:** if both are possible, two buttons in the box "Select a Drop Zone for the Soldiers"; what is impossible at the place is greyed.
ESC, a hit and the time limit end both as today.

**Covering fire (visual only).** While soldiers leave, the gun on the side towards the viewer fires short bursts to its side: flash and sound.
No ammunition, no bullets, no noise for the AI, no damage; not saved; it stops with the drop. It fires also if the gun has no belt (D4).

## 7. Taken over unchanged

Engines, take-off, flight, landing, heights, hover, hull shadow, wheels with marks, lamps, dust, 32 directions, damage, fall, repairs, Waldo, fuel,
flight between sectors, refused landing, box above enemies, group boarding, vehicle groups, colour and gloss standard, Lanczos with hard edge.
Fixed wheels, so no `_air` layer. No missiles. Wreck on its belly as the others, rear pylon broken off.

## 8. Decisions

First letter = recommended. **The user chose A everywhere on 2026-12-28.**

| | Question | A | B | C |
|---|---|---|---|---|
| **W1** | guns | **variant F**: 2 x thicker, 1.5 x longer | variant D: 1.5 x and 1.5 x | another of the seven |
| **M1** | rotors | real 18.3 m | as in the model | |
| **M2** | refuelling tube | right side only, as the real one | both, as in the model | |
| **M3** | colour | the model's dark grey-green; its brownish tint in the trial is taken out | dark olive | |
| **M4** | lettering "UNITED STATES ARMY" | stays | goes | |
| **D1** | who chooses the drop | the player, two buttons | the game: ramp on roofs and free ground, else ropes | |
| **D2** | variant A on the ground | lands, ramp opens, takes off again by order only | no variant A on the ground, roofs only | |
| **D3** | ropes | three at once | one by one | |
| **D4** | covering fire | always, also without a belt | only if the gun is manned and loaded | |
| **P1** | panel | the Apache's picture with two gun fields | a new picture from the user | |

## 9. Stages

Each ends with previews or a build with unit tests, then the user's check in the game; commits on request.

| Stage | Content | To see |
|---|---|---|
| **B1** | repairs, parts, blades, guns, window insides, glass, colours, marks | previews at the game's size |
| **B2** | hull, pylon, shadow, wheels, lamps in 32 directions; footprint | sheet of all directions |
| **B3** | both rotors with smears | film of both turning |
| **B4** | two guns with elevations, flash | previews |
| **G1** | type, body, profile, 30 seats, four crew names, two rotors; ground, flight | drives and flies |
| **G2** | two guns, two slots, belts | shoots to both sides |
| **B5** | ramp, hold, extensions, operators, fitted to our hull | film of the opening, both directions |
| **G3** | drop B with three ropes, covering fire | drop on ground and roof |
| **G4** | drop A over the ramp | drop on ground and roof |
| **G5** | being hit, crash, wreck | shot down |

**B1 done 2026-12-28** (scripts in the work folder: `b1_work.py`, then `finish.sh`; previews `prev.sh`, `prev.py`):

- one good blade of the front rotor with its third of the hub, three times; 18.3 m, chord 0.81 m, half of the droop; the rear rotor is its mirror
  image, so it turns the other way;
- guns variant F as parts of their own on a ball in the window, laid straight across; receiver and mount stay in the hull;
- left refuelling tube gone; rear wheels 0.11 m lower, all six tyres on one plane;
- panes of the cockpit and the round windows, also those the model has painted grey on the right side, are glass;
- paint multiplied by 0.96, 1.01, 0.93 (red, green, blue), tyres left; the blades' white edges toned to worn metal; finish as the Mi-24V.

**B2 done 2026-12-28** (`mh47/b2/game`, not yet in the game; scripts `b2_hull.py`, `b2_run.sh`, `b2_pack.sh`, `b2_plan.sh`, `b2_check.py`):

- the exhausts' pale rings are sooty metal, black inside (the user's wish; in `b1_work.py`);
- `mh47`, `mh47_shd`, `mh47_trk` (16 phases), `mh47_lgt` in 32 directions, one palette for all layers, the rotors and guns included.
  The hull is 528 px at the widest, its shadow 550 (limit 600);
- `mh47_pyl`: the rear pylon from the front rotor's height on (`render_tank_32.py --pylon`, `pylon_from` in its model table). Its pixels are the
  hull's own, so the game may always draw it after the front rotor, in any direction, without a rule of its own;
- lamps: red and green on the sponsons, white on the rear pylon, landing light under the nose;
- footprint `b2/MH47.JSD`: 97 tiles straight, 91 across the corners (Mi-24V 68 and 70).

**B3 done 2026-12-28** (`b2_run.sh rotor rear`, `b2_pack.sh rotor rear`, film `b3_film.py`):

- `mh47_mro`, `mh47_rro` (64 phases of a 120 degree pitch, 538 px at the widest) and `mh47_mrs`, `mh47_rrs` (smears of 7.5, 15, 30 and 60
  degrees x 16, 608 px). The rear one has pictures of its own (`--rotor-object rear_rotor`, `--rear-rotor`): a mirror image is lit wrongly.
- **Angles:** counted from the nose, anticlockwise seen from above, the rear rotor stands at minus the front one's angle. The centre lines of their
  blades then never come nearer than 1.9 m in plan (chord 0.81 m).
- Order in the film: hull, wheels, front rotor, `mh47_pyl`, rear rotor. Looked at in stills of 6 directions (0, 8, 12, 16, 20, 28).
- Data for G1: `blades` 3, `hub` [4.876, 0, 4.269], `radius` 8.25, `degreesPerSecond` 1013 (the same share of a pitch per picture as the
  Apache's), `smear` 60, not clockwise; `rearRotor` `hub` [-5.576, 0, 5.296].
- **G1:** `pbZChange` (VObject.h) from 32 to 40 strips and `MAX_TANK_LAYER_FRAME_WIDTH` from 600 to at least 640, or the smeared rotors are refused.

**B4 done 2026-12-28** (`b4_guns.py`, `b4_all.sh`, `b4_order.py`, check and film `b4_check.py`; packed files in `mh47/b4/game`):

- `mh47_gun_l`, `mh47_gun_r`: 32 directions of the barrels x 6 angles (0, 11, 22, 33, 44, 55 degrees down), widest 62 px, each with
  `.offsets.json` (by the hull's direction), `.muzzle.json`, `_shd` and `_fla_00` ... `_55` (4 frames, one flame forward, no side jets).
- **Arc:** 60 degrees to the nose and to the tail from straight out. There the barrels meet the hull at no angle; from 70 degrees
  towards the tail they do.
- **Order:** the right gun is drawn over the hull in its directions 1 to 17, the left one in 15 to 31, else under it. Measured on the model over
  the whole arc: at most 4 % of a gun wrong on average (worst single position 48 %, right gun in direction 1).
- Trunnions for G2 (forward, right, up): left [3.993, -1.419, 2.248], right [3.969, 1.419, 2.248].
- The guns are not in the hull's picture: G1 has to draw them too, at rest straight out to their side.

**B5 done 2026-12-28** (the user chose the brighter ramp, A; `mh47/b5`, packed files in `mh47/b5/game`, not in the game before G3 and G4):
`parts.py` takes ramp, hold, extension, operator and hook out of the open rear model (`parts.blend`), `ramp.py` cuts the opening out of our hull
and fits them, `run.sh` renders, `pack.sh` packs, `check.py` puts the layers together against the renders, `film.py` makes the film.

- The cut runs from the lip under the tail's cap down to the hinge; the upper door is the cap's lower part, the ramp's outer side our own belly.
- The ramp opens to 16 degrees below level, its extensions then reach the ground; operators are 1.5 m, about 48 px as a merc.
- `_rmp` 2 x 16 (113 px at the widest), `_rmx` 2 x 8, `_rop` 2 x 1, all as planned, each only what differs from the picture under it.
- **`_rmh`, new, 2 x 1:** the hull without the tail's lower part. Open, 252 pixels of the shut tail are gone, and no picture over the hull can take
  them away. While the ramp is not shut the game draws `_rmh` instead of the hull, then the wheels, `_rmp`, `_rmx` or `_rop`.
- Put together so, all 26 states in both directions have the render's outline but for 7 pixels at the most.
- **Directions:** the renders' frames 4 and 28 are the game's hull directions 0 and 24 (the Mi-24V's 8 and 24 are 4 and 20). Order in the files: 0, 24.
- **For G3:** the hooks are at forward -7.07, right -0.66, 0, +0.66, up 2.04 m. The ropes are 0.66 m apart, closer than tiles: the men have to
  come down on tiles beside each other all the same.
- `pack_helicopter.py`: `--layer` names the layer of `--doors`, `--cut-hull` makes the hull without what vanishes.

**G1 done 2026-12-28** (468 unit tests; checked in the game without a window by `mh47/g1`; the user's check is still to come):

- Type `MH47_HELI`, body `MH47E` 43, profile 245 `PROF_MH47`, corpse `MH47_DEAD` (the Mi-24V's picture until G5, its own since). A civilian with that profile has
  to stand in A9 (map editor), as for the other two.
- New for every helicopter, by data only: `rearRotor` (the `tailRotor` is optional then), `crewRoles`, `sideGuns`; layers `_pyl`, `_rro`, `_rrs`.
- All four of the crew have their role in the team panel, select the helicopter and look from the cockpit. If one name is too wide for the
  panel's font, the names of that crew are written in the smaller one, so "Flight Engineer (Gunner)" is there in full.
- The guns stick out at rest, with their shadows; they don't fire before G2, and nothing leaves by rope or ramp before G3 and G4.
- The rotors of helicopters on the ground are drawn before those in the air: a parked Apache's rotor lay over a Chinook flying above it.
- Pictures up to 760 px wide (`pbZChange` 40 strips), rotors searched for 520 px beside their tile.

A new body and type raise `SAVE_GAME_VERSION` (124 to 125): new game.

**G2 done 2026-12-28** (469 unit tests; all three helicopters checked in the game without a window by `mh47/g2`; the user's check is still to come):

- The list of mounts is `"sideGuns"` itself: each entry got `item`, `arc` and `gunner`. The nose gun keeps `"gunItem"`, so nothing changed in the
  data of the Apache and the Mi-24V.
- The gun in the first hand fires, the chance, the AP and the rounds shown are its own. For a target beyond its arc the helicopter turns that
  side to it. (At first the gun on the target's side came into the hand by itself; see "The player's gun" below.)
- "Systems": the left gun always in the upper box, the right one in the lower. CTRL+Q and the boxes change the gun.
- R loads the gun in hand, and when that one is full the other one. Both gunners pay the AP of each attack.
- Each gun has its own direction and angle; the one that waits swings back straight out. Each gunner looks his gun's way.
- On the ground with the engines on the helicopter can't turn: only targets within the arcs, else a message.
- Which gun is in hand is saved: `SAVE_GAME_VERSION` 126, new game.

**G3 done 2026-12-28** (470 unit tests; checked in the game without a window by `mh47/g3`; the user's check is still to come):

- By data only: `ropePoints` (1 to 3 hooks), `dropDirections` (hull directions 0 and 24), `doorway` (of a ramp: the way along it, its floor
  below the hooks); layers `_rmp`, `_rmh`, `_rop`. A ramp is a door that takes 2.4 s. The Mi-24V keeps its one rope and its code path.
- **A round:** the first rope hangs over the chosen spot, the others over the tiles beside it; one that is not free is replaced by the nearest
  free one beside it, else that rope stays empty. If fewer than three have room there, it hovers up to 6 tiles away where more have. They go
  0.22 s after each other; the next ones follow when all ropes are up. It waits 2.5 s at most for those before to walk off, then it moves.
- Before his rope a man comes along the ramp; what the tail hides of him is not drawn.
- **Covering fire:** both guns together, the second at most 0.2 s after the first
  (until 2026-12-28 only the one on the viewer's side), bursts of 0.55 to 1.1 s, pauses of 0.7 to 1.4 s, each a little elsewhere; only while
  the ramp is open for them. No round leaves its belt, no bullet flies, the AI hears nothing.
- ESC, a hit and the time limit put everybody on the ground at once, as before. Nothing of it is saved, `SAVE_GAME_VERSION` stays.

**After the user's check, 2026-12-28** (475 unit tests; verified in the game by the user):

- **Both guns cover** those who go down, together: the second gun's burst begins at most 0.2 s after the first's, each with its own sound and swing. The gun behind the helicopter is drawn
  before the hull and its flash with it, so the hull hides as much of them as lies behind it. Still a picture and a sound only.
- **The player's gun:** as the Apache's cannon and missiles, CTRL+Q or a click on the weapon's window changes from one gun to the other, and
  the chosen one stays. `Left` or `Right` in that window's top left corner says which one it is, in the row of LIGHTS ON/OFF. Each gun
  has its own rounds, and its own gunner fires it. On the ground with the engines on, where the helicopter can't turn, a message says so when the other gun
  reaches the target.
- **Everyone out:** the seat belt under a vehicle's portrait lets the passengers out first and the crew only when there are none aboard. This is
  every vehicle's rule, docs/vehicle-inventory-plan.md, "Everyone out at once".
- **The guns' proportions:** they were 1.5 times as long as the model's; they get the model's own length, and are thicker only. Of A (twice)
  and B (1.5 times), compared in the game, the user chose B. Made by `b6_guns.py` and `b6_all.sh`, pictures in `b6/b/game`; the burnt
  wreck has the same guns (`g5/g5_wreck_b6.py`, `g5/b6.sh`, `g5/game_b6`); it keeps its footprint, though the
  shorter barrels would need 1 to 3 tiles fewer: how far it finds room goes by their number.

**G4 done 2026-12-28** (473 unit tests; checked in the game without a window; the user's check is still to come):

- By data only: `"rampWay"` in vehicles.json, the way of one file from the hold over the ramp and its extension to the ground; the other
  file is its mirror image. Layer `_rmx`, the extensions: 2 x 8 phases, 1.2 s. The pictures need the ramp of G3, too.
- **The choice** comes when the place is known: after the click in "Anywhere", or on entering at the map's edge. A box with Ropes, Ramp and
  Cancel; Ramp is greyed where it has no room. Cancel or ESC goes back to choosing the place; at the map's edge it means the ropes.
- **On the ground** it lands with the ramp's end at the spot, or up to 6 tiles from it where there is room, hull 0 or 24. It stays there with its
  engines on until it is ordered off. A landing among enemies may damage it as any other one.
- **On a roof** it hovers 50 px high, one storey, the ramp's end on the roof, the hull outside the building.
- **The men** walk in two files, 0.65 s after each other, and are drawn with the helicopter until they step on the map behind its end. Then
  they walk off to a free tile some 5 tiles away, so the next ones have room. The hull hides what is in the hold.
- If the place is lost before it is there (somebody walked into it) another is looked for; if there is none, they go down the ropes.
- ESC, a hit and the time limit put everybody on the map at once, those on the ramp too, beside its end.
- On the ground the hull without its shut tail (`_rmh`) is drawn in the hull's place and as deep as that; the ramp a tile nearer, for the
  grass under it.
- Nothing of it is saved, `SAVE_GAME_VERSION` stays.

**G5 done 2026-12-28** (475 unit tests; checked in the game without a window; the user's check is still to come; no new game needed):

- Its own burnt wreck `mh47_wreck` (8 directions, 606 px at the widest with its shadow) in `Anims/CORPSES`, footprint
  `Tilecache/MH47_WRECK.jsd` from the wreck's own shape: 147 tiles, the hanging and lying blades and the torn-off pylon included.
  The user chose A: on its belly, the rear pylon broken off and lying beside it; B had the fuselage broken in two.
- Made in `mh47/g5`: `g5_wreck.py`, `full_a.sh`, then `pack_wreck.py` with
  `--match-colours standard-e --brightness 1.3 --saturation 1.3`.
- The hit, the fall, the smoke and the people beneath are the Apache's rules; for the wreck itself only the picture's name for
  `MH47_DIE` and `MH47_DEAD`.
- **A crash of the game cured:** `OkayToAddStructureToTile()` counted a structure's tiles in an INT8 when a wall stood by; past 127 it
  went below zero. The MH-47E's wreck is the first structure with more. A footprint may have 255 tiles now.
- **How far the wreck may lie** from where it was hit goes by its footprint, `HelicopterCrashTiles()`: 8 tiles up to 91 (Apache, Mi-24V,
  as before), a tile more for every 7 beyond: 16 for the MH-47E. Share of all places on the map from which it finds room:

  | Map | Mi-24V, 8 tiles | MH-47E, 8 tiles | MH-47E, 13 tiles | MH-47E, 16 tiles |
  |---|---|---|---|---|
  | A11 | 96% | 80% | 93% | 97% |
  | A10 | 69% | 39% | 63% | 75% |
  | A8 | 52% | 24% | 41% | 51% |

  From the others it blows up and leaves no wreck, as the Mi-24V does.
- Run in a game without a window: hit by an enemy's rocket while hovering and in flight, on the ground, over houses, over water (no wreck, as
  by rule), with people beneath and beside it; shot down with three men on the ropes and with four on the ramp. The four on the ramp lived.
  The three on the ropes lived in one run and died in another, where it came down on them: whoever is where it crashes dies (the rule of all
  helicopters). Each wreck had all its 147 tiles taken and closed to walking. The counter of running attacks was back at 0 each time.

**34 seats (2026-12-28).** A vehicle may have up to 84 seats now (30 before, `MAX_PASSENGERS_IN_VEHICLE`), the MH-47E has 34: its crew of four
and 30 soldiers. Save version 127, a new game is needed.
- Run with a full one, no window: the 31st soldier is refused, all 30 are down over the ramp in 40 s and down the ropes in 57 s.
- **Cured on the way:** when a drop ended at once (ESC, or shot down) those still aboard were put near the wanted spot by the game's own search,
  which ends 7 tiles from it; with the wreck there it found none and put them all on one tile (6 men in G5 already, 23 of 30 now). Each gets the
  nearest free tile of his own now, up to 12 tiles away, out of doors if there is any (`NearestFreeHeliSpot()`), for all helicopters with a model.
  Run with 30: ESC over the ropes and over the ramp, shot down over the ground and over a roof; with the Mi-24V: ESC.

## 10. Risks

- **Fitting the ramp** (B5) is the hardest art step: two models of different proportions. If the seams show, the opening gets a plain dark frame.
- **Rotors before a roof or trees:** the machine is about 965 px long with its rotors; at the map's edge there is often no room. The other
  direction is tried, then the nearest place, as with the Mi-24V.
- **Walking on the ramp** (G4): the soldiers are not on a tile there; they are drawn with the helicopter until they step off. New code, no example yet.
- **The gun list** touches code of both finished helicopters: Apache and Mi-24V are checked again in G2.
- The pictures of the second rotor and the pylon add memory; to be measured in B3.

## 11. Sources

- TM 1-1520-240-10, ramp, door, extensions, rotors: https://ch-47helicopters.tpub.com/TM-1-1520-240-10/css/TM-1-1520-240-10_321.htm,
  `_324.htm`, `_335.htm`, `_76.htm`
- https://en.wikipedia.org/wiki/Boeing_CH-47_Chinook
- https://www.boeing.com/defense/chinook-block-ii/
