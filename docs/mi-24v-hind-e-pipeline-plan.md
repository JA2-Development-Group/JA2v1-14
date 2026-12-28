# Mi-24V Hind-E: analysis and pipeline plan, the second helicopter

2026-12-26, branch `Additional_Animations_Airplanes`. The Apache's work is the base: docs/helicopter-standard.md (steps, files, data),
docs/ah-64d-apache-pipeline-plan.md (reasons), docs/helicopter-panel-plan.md (panel, landing, soldiers down ropes). This plan
holds only what is different or has to be decided. No game code exists for the Mi-24 yet.

## 1. The answers in short

| Question | Answer |
|---|---|
| Wheels | about 15 % too large, main and nose wheels alike; shrink them to 0.87 (M1) |
| Rotor | the main rotor is about 11 % too short: 15.3 m by the fuselage's scale instead of 17.3 m; lengthen the blades (M2) |
| Boom in front of the cabin | not a refuelling probe (the Mi-24 has none), but the air data boom of the gun sight; taken off, its root closed with a smooth cover |
| Gun variants | A is hard to see; B is clear but stubby; **C keeps the look of a long four-barrelled gun** (W1) |
| YakB-12.7 | right: the Mi-24V's own gun |
| 9M120 Ataka | right for the end of the 1990s; the 9M114 Shturm is the more typical one (W2) |
| 4 or 8 missiles | both are real: 4 is the usual load, 8 the larger one (W3) |
| 8 seats | nothing new in the code: Pilot, Gunner, 6 soldiers; `"dropsSoldiers": true` |
| New code | little: wheels folded in the air, soldiers' ropes drawn with this helicopter, list entries |

## 2. The model (measured)

`E:\ToBeMerged\Animations\Vehicles\helicopters\Mil Mi-24V Hind-E.blend`: one mesh, 1,460,764 triangles, one material (colour and
normal 4096). Nose -X, right +Y, up Z; the machine's middle plane is at y = -0.034. The user's file is never changed; the work is in
`helicopters/mi24/`. Quality is good: five blades, three tail blades, camouflage sand and green over light blue, dark panes.

Scale by the fuselage: 1.806 units = 17.51 m, so 9.695 m a unit, 8.75 in the game (x 0.9025).

| | Model | Real | |
|---|---|---|---|
| main wheel, across | 0.82 m | 0.72 m | +14 % |
| nose wheels, across | 0.555 m | 0.48 m | +15 % |
| wheelbase | 4.88 m | 4.39 m | +11 % |
| track | 2.83 m | 3.03 m | -7 % |
| wing span | 7.3 m | 6.5 to 6.66 m | +11 % |
| main rotor | 15.3 m | 17.3 m | -11 % |
| tail rotor | 3.88 m | 3.91 m | right |

Wheelbase, track and wings are left alone: moving them would cut the hull, and nobody sees 10 % there. Wheels and blades
are separate parts anyway, so they cost nothing.

**Size in the game:** the hull without boom and gun is under the 600 px limit, the rotor of 17.3 m about 575 px. The gun is a layer
of its own, so its length does not count. The boom would have gone over the limit.

## 3. The trial (done, `helicopters/mi24/`)

- `b1_try.py`: 700,000 faces, middle plane on y = 0, boom cut at its root (x -0.819) and closed by a low dome in its own paint; on the
  Apache the aerial on the fin was taken off and closed the same way. The paint smeared on the windscreen beside the root goes when the
  pane is replaced by a clean one (B1).
- The gun cut off at its mount (x -0.8485) as one piece: mount, barrels, clamps, muzzle. **A** as it is; **B** twice as thick; **C** twice as
  thick, 1.5 times as long. The rest of the helicopter is the same in all three.
- `guncmp.py`: `try/cmp_1x.png` (game size), `try/cmp_3x.png` (nose enlarged), `try/cmp_real.png` (wheels and rotor as in the model and real).

## 4. Weapons, checked

- **YakB-12.7:** four barrels, 12.7 x 108 mm, chin turret USPU-24, 1,470 rounds, 4,000 to 5,000 a minute, 60 degrees to each side, 20 up, 60
  down. The game already has the calibre `AMMO127_108` (the OSV-96's); a belt for it is missing.
- **Missiles:** the Mi-24V was built for the 9M114 Shturm-V (1976). The 9M120 Ataka is its successor for the same launcher and guidance; in
  Russian service since 1996 by most sources. Tubes and carriage look the same.
- **Number:** two tubes on each wing tip = 4. With two more on each outer pylon in place of the outer rocket pods = 8. Up to 16 was tested.
  The place on the outer pylon comes from secondary sources.
- The launch tubes stay on the wing after the shot, unlike the Hellfires.

## 5. What is taken from the Apache

Everything of docs/helicopter-standard.md, section 1: engines, flight, heights, shadows, order of drawing, gun and arc, missiles, flashes, damage,
fall, repairs, Waldo, fuel, flight between sectors, refused landing, the box above enemies. Tools: `render_tank_32.py` (entry `mi24` added),
`pack_helicopter.py`, `pack_gear.py`, `pack_shadows.py`, `pack_wreck.py`, `paint_materials.py`, `wheel_marks.py`. The helpers now inside the
Apache's scripts (cutting, closing, cleaning the paint, glass, lamps) are now one shared file, `helicopters/heli_parts.py`,
for this and later machines; the finished Apache's own scripts stay as they were run.

Values: `blades` 5, 608 degrees a second, smear 36, 64 phases; tail `repeatsAfter` 120; height 200 px; `gunArc` 60; seats 8.

**Really new:**

1. `_air`: hull with the wheels folded, drawn while it flies (the switch is at the end of the take-off, in the dust).
2. Soldiers on ropes are drawn with Skyrider's helicopter now; the Mi-24 has to hover there itself.
3. One blade copied five times, for an even pitch (the model's are 70 to 78 degrees apart).
4. The rotor turns clockwise seen from above (Apache: the other way). Confirmed in B1 by the light
   stripe on the blades' leading edges.

## 6. Decisions

First letter = recommended. **The user chose A everywhere on 2026-12-26**, W3 changed the same day: **eight
missiles**, each visible: the pair of tubes on each wing tip is copied once more under its own clamps, the rocket pods stay.
Checked at the game's size: the two pairs are told apart in all directions, the outline hardly changes. The lower ones go first.

| | Question | A | B | C |
|---|---|---|---|---|
| **M1** | wheels | real size, x 0.87 | as in the model | |
| **M2** | main rotor | real 17.3 m | as in the model | |
| **M3** | wheels in flight | fold, as the real ones | stay out | |
| **M4** | colours | the model's own camouflage, gloss as the Apache | camouflage darkened to the other vehicles | |
| **W1** | gun | **2 x thicker, 1.5 x longer (variant C)** | 2 x thicker (variant B) | original (variant A) |
| **W2** | missile | 9M120 Ataka | 9M114 Shturm | |
| **W3** | number | 4, the model unchanged | 8: two tubes on each outer pylon, its rocket pod goes | |
| **W4** | fired missiles | the tube stays, its front open | the tube vanishes, as the Hellfires | |
| **S1** | ropes | the Mi-24 hovers and lets them down | Skyrider's picture | |
| **P1** | panel | the Apache's picture until there is one of its own | a new one from the start (picture from the user) | |

**Settled without asking:** dark glass, height 200 px, wreck on its belly with the tail torn off, gun flash "jets", missile flash "flame",
price of a landing $0 as the Apache, rocket pods are decoration, Pilot in the rear seat and Gunner in front.

## 7. Stages

Each ends with previews or a build with unit tests, then the user's check in the game; commits on request.

| Stage | Content | To see |
|---|---|---|
| **B1** | shared helpers; repairs, cover, parts, wheels, blades, gun, clean panes, finish, marks, points | previews at the game's size |
| **B2** | hull, `_air`, shadow, wheels, missiles, lamps in 32 directions; footprint | sheet of all directions |
| **B3** | main and tail rotor with smears | film |
| **B4** | gun with its elevations, flashes | previews |
| **G1** | type, body, profile, data, 8 seats, panel; ground, engines, take-off, flight | drives and flies beside the Apache |
| **G2** | YakB-12.7, belts, missiles | shoots from the ground and the air |
| **G3** | soldiers down ropes from the Mi-24, flight between sectors | the box above enemies with all buttons |
| **G4** | being hit, crash, wreck | shot down |

The Apache needed nine game stages; the mechanisms exist, so four are enough. A new body and type raise `SAVE_GAME_VERSION`: new game.

**B2 done 2026-12-27** (`mi24/b2/game`, not yet in the game; scripts `b2_air.py`, `b2_run.sh`, `b2_pack.sh`, `b2_check.py`):

- `mi24`, `mi24_shd`, `mi24_trk` (16 phases), `mi24_lgt`, `mi24_msl` (8 states), all in 32 directions, one palette for
  all layers, the rotors and the gun included. The hull is 580 px at the widest, its shadow 588 (limit 600).
- `mi24_air`, `mi24_air_shd`: the hull without wheels and struts, the wells stay. It has a point at the wheels' height,
  so it hangs at the same place as `mi24` and the change at take-off shows no jump. Packed by `pack_gear.py --hull-only`.
- Footprint `b2/MI24.JSD`: 68 tiles straight, 70 across the corners (Apache 62 and 60).
- The tail rotor needs `--resolution 2240`: the tail reaches out of the usual frame.
- A rest of a tyre between the nose wheels was cut out of the hull.

**B3 done 2026-12-27** (`b2_run.sh rotor tail`, `b2_pack.sh rotor tail`, film `b3_film.py`):

- `mi24_mro` (64 phases of a 72 degree pitch, 547 px at the widest), `mi24_mrs` (smears of 4.5, 9, 18 and 36 degrees x 16,
  574 px), `mi24_tro`, `mi24_trs` (32 x 16, three blades). The loops close without a jump.
- The pictures know no direction of turning, the order they are shown in does. **G1:** the main rotor turns clockwise, a new
  key in `"rotor"` of `vehicles.json` read by `TurnRotors()` (Apache unchanged); the angle stays 0..360 for the save.
- Data for G1: `blades` 5, `hub` [2.223, 0, 4.277], `degreesPerSecond` 608, `smear` 36 (at most half of the way between two blades); `tailRotor` `repeatsAfter` 120,
  `degreesPerSecond` 900 (the same share of a pitch per picture as the Apache's). The lower tail blade moves forward, as real.
- `b3_blades.py`: the cream stripe on the blades' leading edges is bare metal now (`b2/mi24_rotor.blend`); it looked white.
- In the film the wheels fold (`mi24_air`) from 40 px of height on.

**B4 done 2026-12-27** (`b4_missile.py`, `b4_run.sh`, `b4_pack.sh`, check `b4_check.py`; packed files in `mi24/b4/game`):

- Gun `mi24_gun`: 32 directions x 6 angles (0, 11, 22, 33, 44, 55 degrees down), widest 66 px, with
  `.offsets.json`, `.muzzle.json` and `mi24_gun_shd`. The chin turret turns with the barrels; no gap at the hull.
- Muzzle flash `mi24_gun_fla_00` ... `_55`, 4 frames each: **B**, three jets as on the Apache (the default,
  `b4/game`), and **A**, one flame (`b4/game_a`, same names), so both can be compared in the game.
- Ataka in flight `mi24_atk`: 32 directions x 7 angles (0 to 66) x 3 flame frames, widest 112 px. The missile is
  modelled for this (1.83 m, 130 mm, drawn 1.2 times thicker): the Hellfire's halves cannot be used for a tube.
- Launch flash `mi24_atk_fla`: 32 directions x 2 wings x 6 frames, from the rear of the tube.
- Data for G2, `rocketPoints`: [1.249, -3.426, 1.084], [1.249, 3.404, 1.086], [1.249, -3.125, 1.084],
  [1.249, 3.113, 1.087], [1.249, -3.426, 1.382], [1.249, 3.404, 1.383], [1.249, -3.125, 1.382], [1.249, 3.113, 1.384].
- `render_tank_32.py` got the object `flying_missile` (a whole missile for tubes). The Apache rendered with the old and
  the new script in one direction: no visible difference (at most 1 of 255).

**G1 done 2026-12-27**, verified in the game by the user (save version 124, a new game):

- Type `MI24_HELI`, body `MI24V` (42), profile 244 `PROF_MI24`, surfaces `MI24_BASIC`, `MI24_GUN`, `MI24_DIE`, corpse
  `MI24_DEAD`; its block in `vehicles.json` stands after the Apache's. All else is the Apache's code.
- New for every helicopter: `"rotor"` `"clockwise"`, and the layer `<hull>_air` with `<hull>_air_shd` (the hull with its
  wheels folded), shown from 40 pixels of height on and while it falls (`HELI_WHEELS_UP_HEIGHT`). Without that file, as on
  the Apache, the wheels stay out.
- Run in a game without a window (check in `mi24/g1`): 8 aboard, a ninth refused, driving, engines, take-off, flight in
  eight directions, saving and loading in the air, landing, engines off; the rotor turns clockwise, the Apache's the other way.
- Unarmed until G2: the flash B files are in the game's folder, but nothing shoots yet. Until G4 its wreck was the Apache's
  picture; the panel is the Apache's until it has its own.
- To see it in A9: a civilian with profile 244 placed with the map editor, then a new game.

**G2 done 2026-12-27**, verified in the game by the user (the save version stays 124; a new game for the weapons):

- `YAKB_127` (2214): bursts only, 25 / 50 / 100 rounds for 12 / 16 / 24 AP, 490 rounds, damage 48, range 700; belts
  `CLIP127_108_490_HE` (3088) and `_AP` (3089). Three belts are the real 1,470 rounds. The magazine calibre is the OSV-96's.
- `ATAKA_LAUNCHER` (2215) with eight `ATAKA_9M120` (4019): strength, blast and rules of the Hellfire. A launcher takes only
  its own helicopter's missiles. The tubes stay on the wing tips, open in front.
- Borrowed pictures: the M134's for the gun, the 7.62 belts' for its belts, the Hellfire's for launcher and missile. Not sold in shops.
- Code: only two small things. The offsets of a gun (`.offsets.json`) may be up to 400 pixels, before 200: the Mi-24's chin
  is 274 pixels from its middle, so its file was refused in G1 and the gun stood under the middle of the hull. The testing
  equipment gives the gun belts of its own size only.
- Run in a game without a window: bursts from the ground and at 200 pixels, eight missiles in turn, the refusals (too near,
  in motion, none left, loading in the air), loading on the ground, `CTRL+Q`; the Apache's gun beside it.

**G3 done 2026-12-27**, verified in the game by the user (the save version stays 124, no new game needed):

- The drop is drawn with the Mi-24 itself (S1 A). It flies over the first soldier's spot, goes down to a low hover broadside
  to the viewer, and the soldier comes down the rope from under the cabin door. Then it slides to the next one's spot. After
  the last it climbs back to 200 pixels and stays, with its two crew.
- No new pictures: the soldiers' rope animation (`HELIDROP`) has the rope in it and appears from behind an edge about 100 pixels up (86
  for women). The hull is drawn later and covers that edge. `HelicopterPlaceForDrop()` finds the tile and the height from
  `"ropePoint"` in vehicles.json, about 67 pixels over open ground, 50 more over a roof.
- Only two directions of the hull are used, facing right or left on the screen (`HELI_DROP_HULLS`, since the MH-47E `"dropDirections"` of vehicles.json), so that neither nose nor
  tail hides the soldier. It takes the nearer one, at the map's edge the one that keeps it on the map.
- During the drop it needs no AP, nobody sees or hears it, it does not land by itself. ESC puts the rest on the ground at
  once, so does the loss of the helicopter, or 45 seconds without getting over a spot (what the helicopter does then: helicopter-standard.md, section 1).
- Code: `HelicopterHoversForDrop()` / `HelicopterEndsDrop()` in Helicopter.cc, `HandleModelHelicopterDrop()` in Merc_Entering.cc. Skyrider's
  drop keeps his shadow and sound; both share sending a soldier down and the end of the run.
- The box above enemies needed nothing: `"dropsSoldiers"` turns its two drop buttons on.
- Run in a game without a window with real mouse clicks: Map Edges from two sectors, Anywhere on open ground and on a
  flat roof, men and women, ESC half way, flying and a turn of combat afterwards, Skyrider's kind of drop. Both entries at the map's
  edge were from the west; the other three edges were not tried.

**G4 done 2026-12-27**, verified in the game by the user (the save version stays 124, no new game needed):

- Its own burnt wreck `mi24_wreck` (8 directions, 586 px at the widest with its shadow) in `Anims/CORPSES`, footprint
  `Tilecache/MI24_WRECK.jsd` from the wreck's own shape (85 and 91 tiles, the hanging blades and the torn-off tail included).
  The user chose A, as the Apache's: on its belly, tail boom torn off, both wings on, blades bent down or broken; B had the
  left wing torn off, too.
- Made in `mi24/g4`: `g4_wreck.py` (from `b2/mi24_air.blend`, the wheels folded), `g4_run.sh`, then `pack_wreck.py` with
  `--match-colours standard-e --brightness 1.3 --saturation 1.3`. The burning is the Apache's; new is a black shell inside
  the hull, for this model is hollow and the ground was seen through the burnt holes.
- Code for the wreck itself: only the picture's name for `MI24_DIE` and `MI24_DEAD`. The hit, the fall, the crash place, the smoke and the
  people beneath are the Apache's rules (docs/ah-64d-apache-pipeline-plan.md, section 14).
- Run in a game without a window, from 200 px: hit by an enemy's rocket while hovering, down after 2.8 s, a mercenary beneath
  dead; over houses the wreck lies beside them; water all around (marked so for the check): it blows up and leaves no wreck.
  The counter of running attacks was back at 0 each time.
- **Walking through a wreck** (found by the user, cured for the Apache and all other vehicles' wrecks, too):
  - Paths went through it: the movement costs were counted anew only where an explosion destroys something, and only two
    tiles around. `AddRottingCorpse()` now does it for the whole footprint of every vehicle's wreck.
  - With one tile taken a wreck gets no footprint at all. The fall looked for the wreck's footprint by its path instead of its
    name (`HelicopterWreckFootprintName()`), found none and used the smaller one of the helicopter. On the ground nobody
    looked at all: `MakeRoomForHelicopterWreck()` finds the place now and pushes the living aside; whoever lies dying there
    is no obstacle.
  - Checked for every tile of the footprint: all of them taken and closed to walking, with people beside it, too.

## 8. Risks

- Fast rotor, four muzzle barrels: at the game's size single barrels are not seen turning; the gun does not spin.
- Eight people in a fall: all are hurt as in the Apache's rule; six soldiers lost at once is a heavy price, to be weighed in the game.
- Camouflage and packing to 256 colours: sand, green and light blue share one palette; checked in B1.
- Free disk space is about 7 GB: raw pictures are deleted after packing.

## 9. Sources

aerospaceweb.org (Mi-24), weaponsystems.net (Mi-24V, Mi-24 Hind), en.wikipedia.org (YakB-12.7), ru.wikipedia.org (Mi-24, Ataka, Shturm),
wiki.warthunder.com (Mi-24V), Aviatsiya i Kosmonavtika 2003/08 (search extract only).
