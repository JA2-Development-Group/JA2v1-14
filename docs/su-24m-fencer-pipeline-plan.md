# Su-24M Fencer-D: analysis and pipeline plan, the first combat aeroplane

2026-12-30, branch `Additional_Animations_Airplanes`. Base: docs/helicopter-standard.md (steps, files, data) and
docs/mi-26-halo-pipeline-plan.md (wide pictures, large footprint). This plan holds what is different, new or has to be decided.
**All decisions of section 10 were taken on 2026-12-30: variant A everywhere, as recommended.** Stages as built: from section 11a on.

## 1. The answers in short

| Question | Answer |
|---|---|
| Can everything be done? | yes; nothing asked for is impossible |
| Model | very good and usable; the wings can be cut off and turned (tried). To correct: height +11 %, main tyres +36 %, **bomb 70 to 80 % too long** |
| Scale | true to the others: hull about 800 px at most, between the Chinook (528) and the Mi-26 (1,110) |
| Runways of A9 and B13 | long and wide enough: 120 x 12 and 93 x 12 tiles; the aeroplane is about 29 tiles long |
| **Estoni** | in the game's data its sector is **I6, not E6**; E6 is open country. Neither I6 nor N3 (Meduna) has a runway as wide as those two |
| Runway by terrain type | not enough alone, section 5; solved by looking for the runway in the loaded map |
| Crew of two, both needed | works already by data (`crewRoles`, `minCrew`) |
| Box, choice of the place, priority over everything | the helicopter drop's code, made general |
| Wholly new | the wing sweep, the take-off, the strike's flight, falling bomb, airfields, a sector loaded with nobody of the player's in it |

**The largest risk** is not a picture but the last point: a strike on a sector without any merc loads a battle map with nobody there, which the game
never does today (section 8).

## 2. The model (measured)

`Sukhoi Su-24M Fencer-D.blend`, folder `E:\ToBeMerged\Animations\Vehicles\helicopters\`; work in `su24/`. The user's file is never changed.
One welded mesh, 1,049,584 polygons, one material (colour 4096, normal 4096), nose -X, symmetrical, wings at 16 degrees.
Scale by the length: 12.96 m a unit.

| | Model | Real | |
|---|---|---|---|
| length over the probe | 24.43 m | 24.59 m | right |
| span at 16 degrees | 18.41 m | 17.64 m | +4 %, right after the cut |
| height | 6.89 m | 6.19 m | **+11 %, correct (M1)** |
| wheelbase | 8.70 m | about 8.5 m * | right |
| track | 3.58 m | about 3.3 m * | +8 % |
| main tyres | 1.06 m | about 0.95 m * | **+12 %, shrink (M1)** |
| Kh-29T, length | 4.19 m | 3.9 m | +7 % |
| KAB-1500L, length | **6.9 m** | 4.3 to 4.6 m by source | **shrink (M1)** |

\* From general knowledge, not confirmed by a page read. Looked at again in B1 against drawings.

- **Wing sweep, tried:** each wing is cut along a circle round its pivot and turned. Spans then: 17.6 / 15.9 / 14.5 / 10.1 m at 16 / 35 / 45 / 69 degrees,
  the real ones are 17.64 and 10.37 m at the ends. A round root inside the glove leaves no slot. Still to do: paint for the root.
- Nose wheel, main legs, both missiles, both bombs and pylons can be told apart by their place. The nozzles are round and have an inside.
- The outer pylons sit under the moving part of the wing. In reality they swivel, so the missiles stay parallel to the hull. So here too.
- No red stars were seen on wings and tail; looked at closely in B1. No political markings, as on all vehicles.
- The wings' underside has camouflage in place of light blue. It is visible only when the aeroplane banks; corrected in B1.

Trials in `su24/look/`: `wings.png` (four sweeps), `preview_A9_Omerta.png` and `preview_B13_Drassen.png` (on the two runways at true scale, 45 and 16 degrees).

## 3. The real machine

- Pilot and Navigator side by side. Four settings: 16 degrees for take-off and landing, 35 and 45 in cruise, 69 for the fast low flight.
- Kh-29T (AS-14 Kedge): some 660 to 690 kg, warhead about 320 kg, guided by television.
- KAB-1500L: about 1,500 kg, guided by laser, used by the Su-24M. Both in use in the 1990s.
- A Su-24 needs more than a kilometre to take off. A sector's whole map is about 100 m wide at this scale. So the take-off is shortened
  about ten times; it is made to look right by acceleration, not by distance.

## 4. The pictures

As the standard (32 directions, Lanczos, normal hard edge, one colour grade, shadows drawn by the game), with these differences.
Frame numbers are chosen for smoothness, as asked, not for size.

| Layer | Content | Pictures |
|---|---|---|
| `su24`, `_shd`, `_lgt` | hull with wings at 45 degrees, shadow, lamps | 32 |
| `_trk` | wheels turning | 32 x 16 |
| `_wpn` | each missile and bomb on its pylon, one by one | 32 x 4 |
| `_wps` | what each set of weapons adds to the hull's shadow; never overlaps `_shd` | 32 x 16 |
| `_noz` | small flame in both nozzles, engines running (loop) | 32 x 8 |
| `_swp_hul`, `_hsh` | hull without wings, its shadow | 4 |
| `_run_prt` | wheels turning, drawn between that hull and the wings | 4 x 16 |
| `_swp_prt`, `_psh` | both wings with their pylons, 45 to 16 degrees in steps of 0.25; what they add to the shadow | 4 x 117 |
| `_swp_wpn`, `_wsh` | each weapon for those steps; what it adds to the shadow | 4 x 117 x 4 |
| `_ign` | the afterburner lights up | 4 x 16 |
| `_abn` | afterburner on the ground (loop) | 4 x 16 |
| `_arot` | afterburner while the nose goes up | 4 x 49 |
| `_aup` | afterburner with the nose up (loop) | 4 x 16 |
| `_rot_...` | nose going up, 0 to 12 degrees in steps of 0.25, wings at 16, wheels turning; `_lgt` the lamps | 4 x 49 |
| `_gup_...` | wheels folding away in the climb | 4 x 61 |
| `_stk` | the strike: whole aeroplane at 45, sweeping to 69 as it leaves, slight bank | 2 x about 60 |
| `_kh`, `_kab` | missile and bomb in the air by angle of dive | as the Hellfire's |
| `corpses/su24_wreck` | burnt wreck | 8 |

- **Why only four directions for the sweep and take-off:** runways run along the map's two axes, so an aeroplane on one points in one of four directions.
  This is what makes a quarter-degree step affordable: at 4 seconds for 45 to 16 degrees it gives 29 pictures a second and
  the wing tip moves by about one pixel at a time.
- **Flames** are RGBA pictures with soft edges; the engine blends these already (docs/png-images.md). After the five reference pictures: white-yellow in the
  nozzle, orange-pink plume, blue-violet core. They flicker and give light at night. Heat haze is not possible in this engine; left out.
- **Memory:** 59 MB for the films of B3, 8 MB for the pictures of B2 (measured, section 11c); flames and strike still to come. The strike's
  pictures are loaded for the strike only.
- Turning on the ground goes in 32 steps of 11 degrees. On so long a hull the nose moves some 75 px a step, as on the Mi-26. See decision V1.

## 5. Airfields and runways

What the maps hold (measured from the map files):

| Sector | Runway | Tileset | Terrain type of its tiles |
|---|---|---|---|
| A9 (user's map) | 120 x 12 tiles | 17 AIRSTRIP | paved road |
| B13 (user's map) | 93 x 12 | 17 AIRSTRIP | paved road |
| B13 (original map) | two pieces of 30 x 6 and 22 x 6 | 17 | paved road |
| I6 Estoni (original) | only strips 6 wide, 81 and 70 long | 43 ESTONI | **dirt road** |
| N3 Meduna (original) | strips 6 wide, up to 73 long | 48 QUEEN'S AIRPORT | paved road |

- The terrain type says "paved road" for every street of ten tilesets (17, 19 and 48 among them), and "dirt road" in the
  others even for asphalt. So alone it would
  refuse I6, and would accept streets.
- **Proposed:** the sectors that are airfields stand in a data file (`airfields.json`: sector, name, repairs). In a loaded map of one of them the game
  looks for a runway itself: a straight strip of road tiles at least 70 long and 6 wide. No coordinates to write down; a runway drawn
  or moved in the map editor is found by itself. Works for every later aeroplane (its own least length and width in `vehicles.json`).
- A9 is in that file only for testing and goes out before a merge.
- The main wheels are 4 tiles apart, so 6 tiles are enough for them. The wings reach over the edge (21 tiles at 16 degrees); they are over 2 m
  up, so only high things beside the runway count: hangars, trees, other vehicles, helicopters.
- **For the user:** I6 and N3 need a runway drawn in the editor to look like an airport. For the game's rules the strips there may do; checked in G2.

## 6. On the ground and the take-off

**Ground.** Drives as the helicopters do on their wheels, but with **engines running** and wings at 45. The engines start with Page Up, stop with
Page Down. Needs both of the crew, and fuel. Weapons are loaded with the engines off, as the Hellfires. No weapon can be fired or aimed.

**The take-off** starts with Page Up while the engines run, or its button on the panel. Checked in this order, each with its own message:

1. both of the crew aboard and fit,
2. condition at least 50 %, as the helicopters,
3. no combat going on (decision T1),
4. at least one weapon: "Takeoff is not possible without armament.",
5. at least 85 % fuel: "Insufficient fuel. At least 85% fuel is required for takeoff.",
6. an airfield, standing on its runway, pointing along it (within one step of 11 degrees; it is then lined up by itself),
7. enough free runway ahead, nothing high beside it.

**The sequence**, about 11 seconds, no control by the player, camera follows, time and other orders locked as in a drop:

| Seconds | What happens |
|---|---|
| 0 to 4 | brakes on; wings 45 to 16 degrees; the flame grows |
| 4 to 5 | afterburner lights with its sound, hull shakes slightly, dust behind |
| 5 to 8 | the run, ever faster, 60 tiles |
| 8 to 9 | nose up, main wheels leave the ground, shadow parts from the hull |
| 9 to 11 | climbs, wheels fold away, over the map's edge |

It needs about 90 tiles in all with its own length, so it fits in B13 with nothing to spare; the run is shortened by data on shorter strips.

**Afterwards.** With other mercs in the sector the usual window comes (go to the map, or stay). Without, the strategic map. The aeroplane is then in the
air above its airfield and waits for a destination. It burns fuel while it waits, as a hovering helicopter.

## 7. The strategic map

Movement by air as the helicopters' (Helicopter_Travel): over everything, SAM sites with the same chance and damage, shot down the same way.
Different by data: minutes and fuel per sector. New:

- **Destination = strike.** One click on a sector is the order to attack it. The route goes there and back.
- **Fuel for both ways.** The way is refused if the fuel does not last there and back to the nearest free airfield. At 150 units a sector a
  tank of 85 % lasts for 56 sectors, so every sector of the map can be reached.
- **It never lands on its own in the open**, never holds a sector, never takes part in a battle's count. Groups on the ground see it as not there.
- Return as Skyrider's `MakeHeliReturnToBase`: to the nearest airfield without enemies, worked out again in each sector on the way.
- **None is free:** to the nearest one all the same, with damage of 50 to the aeroplane and both of the crew. The crew's wounds are bandaged: life goes down,
  bleeding stays 0, which the game draws as the violet part of the bar. Nobody dies of it (decision R1).
- Its airfield not loaded: it stands at the beginning of the runway, engines off. Loaded and on the screen: decision L1.

## 8. The air strike

**Order of things.** Arrival, sector loaded, box "Select Armament for Air Strike", place, flight, hit, the aeroplane leaves, others may enter.

- **Box:** "MISSILE - Kh-29T Kedge", "BOMB - KAB-1500L", "CANCEL". A weapon it does not have is grey. CANCEL is always active. The existing big box with
  a wide third button does just this.
- **Place:** the drop's mechanism (circle, scrolling, zoom, levels), with two changes: any tile may be aimed at, since buildings are the target, and
  the green area shows the real radius of the chosen weapon. A click fires; Esc goes back to the box.
- **Flight:** from the left or right edge to the other, wings at 45, afterburner and 69 degrees after the release. About 900 px a second, 4 to 5 seconds in all, 500 px
  up, shadow on the ground. Which side: from the edge of the map farther from the target (since 2026-12-30; before by chance, A2).
- **Missile:** drops from the pylon, its motor lights, dives. **Bomb:** falls in a curve with the aeroplane's speed. Both hit exactly the chosen place:
  they are guided weapons.
- **The explosion** is the game's own, so walls, vehicles, fuel, items, people and loyalty react as always:

| | Kh-29T | KAB-1500L | for comparison: 155 mm shell |
|---|---|---|---|
| damage | 180 | 250 (the limit of the field is 255) | 130 |
| radius, tiles | 8 | 16 | 12 |
| destroys buildings within | 6 tiles | 8 tiles | 4 tiles |

- The Kh-29T gets the Hellfire's explosion picture enlarged; the bomb a new, large one with smoke that stays.
- **One weapon a pass**, taken from its rack. Then home by itself.
- **25 % chance** of 10 % damage where enemies are or a battle goes on, as Skyrider's landing. On the way out, with a message.

**Priority.** `IsHeliDropGoingOn` and what hangs on it (nobody sees, no fight, no turn, no interrupt, the others stay locked) becomes a general "sequence going
on" that drop and strike share, so later aeroplanes have it too. Groups that arrive in the same minute wait outside until the
strike is over or cancelled, then arrive as usual. During somebody else's turn the strike waits for the player's, as the drop does.

**A sector without mercs (the risk).** Today a sector is loaded only with somebody in it. To be made and tested for itself, before any strike picture:

- no battle screen, no "sector lost" or "sector won", no change of owner while only the aeroplane is there,
- losses kept: enemies killed are gone from the strategic numbers, ruins stay in the sector,
- afterwards back to the strategic map, the sector left properly,
- if the strike kills the last enemy, the sector is **empty but still the enemy's** until somebody of the player's goes in.

## 9. Taken over unchanged, and lists

Unchanged: panel with weapons and SYSTEMS table, fuel and cans, armour, repairs, hits, damage rules, crash and wreck, colours,
wheel marks, dust, night darkening, sight, group boarding, speaker (the Pilot), SAM rules, Page Up and Page Down.

New entries, by the list of docs/helicopter-standard.md section 4: profile **247** `PROF_SU24` (already placed by the user in A9 and B13), a new vehicle type and
body, corpse type, surfaces; `kind: "aeroplane"` with its own block in `vehicles.json`; items KH29T and KAB1500L (explosives from 4020),
two racks for two each (weapons, as `HELLFIRE_LAUNCHER`); schemas; texts in all nine languages; save version **129** (a new game is needed).

The engine part goes into files of its own (`Aeroplane.h/.cc`, `Aeroplane_Strike.cc`, `Airfields.h/.cc`), with nothing asking for "Su-24" by name.

**Limits found:** vehicles in the game 27; pictures 1,240 px wide; footprint 255 tiles (hull and tail only, one walks under the wings); damage 255;
near the map's corners the aeroplane is outside the tile grid, so its picture is placed by pixels from the nearest tile.

## 10. Decisions

**A** is the recommendation.

| | Question | A | B | C |
|---|---|---|---|---|
| **S1** | size in the game | **true scale**, about 800 px | 85 %: easier on the maps, but smaller than it should be beside the Mi-26 | |
| **M1** | height, tyres, bomb | corrected to the real sizes | as in the model | |
| **V1** | turning on the ground | 32 directions as all vehicles, looked at in the game, more only if it jerks | 64 at once: twice the pictures and new code | |
| **P1** | runway | **found by itself** in the sectors listed as airfields | coordinates written by hand for each | terrain type only |
| **P2** | Estoni | **I6**, as in the game's data | E6: a new airfield on an open map, drawn by the user | |
| **T1** | take-off in combat | refused | allowed in the player's own turn | |
| **C1** | speed on the strategic map | **2 minutes a sector**, five times the helicopters | 1 minute | 3 minutes |
| **A1** | after a strike | home at once, as asked | box again while weapons are left, then home | |
| **A2** | side it comes from | by chance | from the side it came from on the map, if that is east or west, else by chance | |
| **A3** | strength | table in section 8 | weaker: 150 / 8 and 200 / 12 | |
| **A4** | last enemy killed from the air | sector stays the enemy's until somebody goes in | becomes the player's | |
| **R1** | "50 % damage" with no free airfield | 50 points off, never below 15: all survive | half of what is left | 50 points, death possible |
| **R2** | then, among enemies | a battle with the crew aboard, as for any group | they are left alone until the player acts | |
| **L1** | landing, sector on the screen | **own sequence**: 16 degrees, touch-down, nose down, rolls out | simply stands there | |
| **U1** | panel | the Apache's picture, its fields renamed | a new picture from the user | |

## 11. Stages

Each ends with something to see; code is built and tested, then checked in the game by the user before the next.

| Stage | Content | To see |
|---|---|---|
| **B1** | corrections, wings cut with root and paint, gear, weapons, markings, glass | previews at the game's size |
| **B2** | hull, shadow, wheels, weapons, lamps in 32 directions; footprint | sheet of all directions |
| **B3** | wing sweep, nose up, wheels folding; memory measured | film |
| **B4** | small flame and afterburner, variants to choose from | film on the runway |
| **G1** | type, crew, profile, engines, taxiing, loading of weapons, panel | taxis in A9 and B13 |
| **G2** | airfields, conditions with messages, take-off, window at the edge | takes off |
| **G3** | strategic flight, fuel both ways, SAM, return, no free airfield | flies there and back without a strike |
| **G4** | sector without mercs, box, place, priority; explosion without pictures of the flight | strike on empty and occupied sectors |
| **B5** | strike pictures, missile, bomb, explosion | film |
| **G5** | the flight of the strike, both weapons, damage of 25 % | whole strike |
| **G6** | landing; hits, wreck; `docs/aeroplane-standard.md` | shot down, lands |

## 11a. Stage B1, as built (2026-12-30)

Folder `su24/`: `base.py` (the user's file, transforms applied, `su24_base.blend`), `b1_work.py`, `b1_masks.py`, `finish.sh`, looks `b1.sh`,
previews `prev.sh`, `prev8.py`, `prevs.py`. Result `su24_wheels.blend`: Hull, wing_L/R with pylon_L/R and missile_L/R, bomb_L/R, six wheels,
`sweep` (its property `angle`, 16 to 69), `running_gear`. `render_tank_32.py` knows it as `--model su24`. The user's file is unchanged.

- **Corrected facts of section 2:** the model's main tyres were 1.06 m, not 1.29 m; its bomb is 6.9 m, the 7.82 m measured first included a fairing behind it.
- **Sizes now:** height 6.19 m, span 17.63 m at 16 degrees, main tyres 0.95 m, nose tyres 0.66 m, KAB-1500L 4.60 m, Kh-29T 3.91 m.
- **Wings:** cut exactly along the glove's rear edge, turned about one pivot each by `sweep`, any angle. A round root disc fills the gap that opens
  in front at 45 and 69 degrees; a panel closes the rear end of the slot in the fuselage. The wing's pylons turn back, so the missiles always point ahead.
- **Weapons:** each one built from its cleanest quarter, mirrored; separate objects, so each can be missing.
- **Paint:** undersides light blue, made greyer; the camouflage's green lifted, or the game's grade makes it nearly black; one black for the tyres,
  one grey for the bombs; specks of paint inside the panes are glass now. No national markings were in the model; small red stencils stay.
- **In the game's scale** the machine is about 645 px across in the diagonal directions and about 800 px seen from the side.
- **Left for B2:** a few loose pixels under the tail; the shadows in the previews are only a sketch, the real ones are rendered in B2.

## 11b. Stage B2, as built (2026-12-30)

`su24/`: `b2_hull.py` (parts, lamps, points), `b2_run.sh` (renders), `b2_pack.sh` (the game's files, `b2/game/`), `b2_check.py` (checks, sheets).
Nothing is in the game yet.

- **Layers:** `su24` 32, `_trk` 32 x 16, `_shd` 32, `_lgt` 32, `_wpn` 32 x 4, `_wps` 32 x 16; together 2.7 MB. Hull at most 811 px wide, shadow 846 px.
- **Weapons:** frame direction x 4 + weapon: 0 Kh-29T left, 1 Kh-29T right, 2 KAB-1500L left, 3 KAB-1500L right. What the hull hides is cut out already.
  They never cover each other in any direction, so they may be drawn in any order (checked: equal to all four rendered together).
- **Weapons' shadows:** `_wps` frame direction x 16 + set, bit i = weapon i. Added to `_shd` it gives the whole shadow; no pixel is darkened twice.
  Tools: `render_tank_32.py --missiles --each`, `pack_shadows.py --weapons 4`. The Mi-26's shadow comes out identical to before.
- **Lamps:** red left and green right on the fixed glove tips, so they stay in place at any sweep; white on the fin.
- **Footprint:** `b2/SU24.JSD`, 82 tiles diagonal, 83 straight: body, wheels, bombs. Wings, tailplanes and missiles hang higher than 1.65 m and are left out,
  so people walk under them. The wings may therefore pass over things standing beside the aeroplane; checked in G1 and G2.
- The loose pixels under the tail are gone.

## 11c. Stage B3, as built (2026-12-30)

`su24/`: `b3_hull.py` (moving parts, `b3/su24_film.blend`), `b3_run.sh` (renders), `b3_pack.sh` (the game's files, `b3/game/`), `b3_check.py`,
`b3_run_check.py`, `b3_mem.py` (memory), `b3_film.py` (films for looking at). Nothing is in the game yet.

- **Tools:** `render_tank_32.py --film "sweep.angle=45,16" --film-steps 117 --film-parts wing_,pylon_` moves any property of a control object in the
  file and renders only the rectangle round each part; `pack_film.py` makes the game's files. Both know nothing of this aeroplane, so the next one uses them as they are.
- **Films** (directions 4, 12, 20, 28, in this order; frame = direction x steps + step, weapons x 4 + weapon):
  `swp` 117 steps, `rot` 49, `gup` 61, `run` 16 wheel phases. Main wheels fold first the right, then the left, then the nose wheel; the doors close last.
- **Order of drawing:** `_hul`, `_run_prt` (only with `swp`), `_prt`, `_wpn`. Shadows `_hsh`, `_psh`, `_wsh` never overlap when added up; in the air the
  whole shadow moves away from the aeroplane like a helicopter's. `_gup_psh` is empty: the folding wheels' shadow lies wholly within the hull's.
- **Joints:** the last picture of a film against the first of the next: at most 12 pixels of outline and some 140 slightly different in colour, no jump.
- **Nose up:** 12 degrees leaves 0.10 m under the tail; at 13 it would strike the ground.
- **Memory** as the game keeps the pictures: `swp` 19 MB, `rot` 37 MB, `gup` 2 MB, together 59 MB; files 20 MB. While a sheet is being read, 50 MB more
  for a moment. Time of loading is measured in the game (G2); they need to be loaded only when a take-off begins.
- **A limit of the game:** `framesPerDirection` is at most 255, so the weapons' files give the number of steps there, not steps x 4.
- **For G2:** the wheels' phase must run on from `run` to `rot`, whose wheels start at phase 0.
- In direction 4 the wings catch the sun while the nose goes up and grow lighter smoothly. It is a real reflection of the scene's sun, left in.

## 11d. Stage B4, as built (2026-12-30)

`su24/`: `b4_run.sh STYLE NAME...` (renders), `b4_pack.sh STYLE NAME...` (the game's files, `b4/game_STYLE/`), `b4_film.py` (films for looking at).
Nothing is in the game yet.

- **Tool:** `tools/blender/jet_flames.py` builds the flames from glowing translucent tubes at the model's `exhaust_*` points, so they follow the
  nose up. Two controls: `power` (0 idling, 1 full afterburner) and `phase` (a whole number closes the loop). `render_tank_32.py --film-layers jet
  --jet-style STYLE` renders the flame alone, hidden by the hull where the hull is in front; `pack_film.py --jet` packs it with soft transparency.
  A new aeroplane needs only the radius and depth of its nozzles.
- **Chosen by the user 2026-12-30: B**, ragged orange with a blue-white core.
- **Three variants**, all with the fire inside the nozzles, all with the same files: **A** `lilac`, long and pale pink-lilac (photo 1);
  **B** `ragged`, ragged orange with a blue-white core (photos 3 and 5), recommended; **C** `golden`, golden yellow, as long as B (photo 2).
- **Files:** `noz`, `ign`, `abn`, `arot`, `aup` (section 4). The game shows them one after another in this order during a take-off.
- **Joints:** measured in all four directions and all variants; the change from one file to the next is no greater than about 1.3 times the greatest
  change between neighbouring pictures of the loop, so no jump is seen.
- **Memory:** A 79 MB, B 58 MB, C 58 MB; files 9 to 11 MB. Only `noz` (4 MB) is needed all the time, the rest from the beginning of a take-off.
- **For the G stages:** the flame is drawn after the aeroplane and is not darkened at night. The light it throws on the ground comes from the game's
  own lights and is not in the films.

## 11e. Stage G1, as built (2026-12-30)

The aeroplane is in the game: type `SU24_PLANE`, profile 247 `PROF_SU24`, body `SU24M`, save version 129 (a new game). It goes through the 3D
helicopters' machinery, so boarding, repairs, hits, fuel, colours, wheel marks, lamps, night and the panel are theirs. Everything it does otherwise is in
`src/game/Tactical/Aeroplane.h/.cc`, and nothing there names the Su-24M; the next aeroplane is a block of vehicles.json.

- **vehicles.json:** `"kind": "aeroplane"` with its own `"aeroplane"` block (engines, crew, minutes and fuel of a sector, two `racks`).
- **Engines:** Page Up starts them, Page Down stops them once it stands still, both with the Pilot and the Navigator in their seats. They run up and stop in 6 s.
  A sound of its own is still missing: it uses the M1A2's turbine.
- **Taxiing:** only with the engines run up (a helicopter is the other way round). A damaged one may taxy.
- **Pictures:** hull, wheels, lamps and shadow as a helicopter's, and three new layers: `_wpn` each hanging weapon, `_wps` the shadow of each set of them,
  `_noz` the flames in the nozzles while the engines run. A weapon taken away vanishes from the picture and the shadow, the left one of a pair first.
- **Weapons:** racks `KH29T_RACK` (2216) and `KAB1500L_RACK` (2217) with two each of `KH29T` (4020, 180/8) and `KAB1500L` (4021, 250/16). They are loaded on the
  ground with the engines off, as the Hellfires; nobody takes the racks out, swaps them or fires them.
- **Panel:** the Apache's picture. "Blades" reads "Wings", and in place of the landing options stand the conditions of a take-off. Texts in all nine languages.
- **Page Up while the engines run** checks the crew, the condition, combat, the weapons and the fuel in the plan's order and says what is missing; the runway and
  the take-off itself come with G2. Until G3 it does not leave its sector.
- **For testing only:** it stands in A9, with more of each weapon in its pockets (`CARS_IN_A9_FOR_TESTING`, 0 before a merge).
- **Still borrowed:** the panel's picture, the engines' sound, the items' pictures (the Ataka's). The wreck was the Mi-26's until G6.

## 11f. Stage G2, as built (2026-12-30)

The aeroplane takes off. The code is in `src/game/Tactical/Airfields.h/.cc` (the runway) and `Aeroplane_TakeOff.h/.cc` (the take-off); nothing there names the
Su-24M. The save format is unchanged.

- **airfields.json:** B13 Drassen, I6 Estoni, N3 Meduna, and A9 for testing only (out before a merge). The runway itself is found in the map: a straight strip of
  road tiles, 70 or longer and 6 or wider.
- **vehicles.json `"takeOff"`:** runway length and width, run (125 tiles, at least 45), lift-off speed (75 tiles a second), wing span, the afterburners' sound.
- **Start:** Page Up while the engines run, or the panel. After the checks of G1: an airfield, on its runway, along it, enough of it ahead, nothing high beside or
  beyond. Each refusal has its message. With less than 125 tiles ahead, but 45 or more, the run is shorter.
- **The sequence**, 11 s: wings 45 to 16 degrees, afterburners, run, nose up, climb, wheels in, over the map's edge. The camera follows by cells, not by tiles,
  so the aeroplane does not tremble. Time, orders and fights wait. The films are read in about 1 s and freed afterwards. Dust: the new particle `jet_blast`.
- **Afterwards** it is above its airfield (`HELI_HOLDS_ABOVE`) and burns 36 % of its fuel an hour. With mercenaries left in the sector a box asks "Map" or "Stay";
  with nobody left the strategic map opens. At 20 % fuel it is put back where it took off from, and lands there (G6). Flights to other sectors came with G3 (11g), where low fuel means a landing.
- **Drawing:** without a footprint an aeroplane is no longer "multi-tiled", so the mercenaries' layer drew it a second time under the films. It is left out there
  during a take-off. The code reads the same for helicopters in flight: their two pictures are alike, but their shadow may be drawn twice. Not checked, not changed.
- **Checked** in trial runs without a window: north and south in A9, at night, with others, with nobody left, "Map" and "Stay", saving and loading above the
  airfield, low fuel. Not checked: east and west, which A9's runway does not allow, and the sound.

**The maps**, places it can take off from (middle of the aeroplane):

| Map | Runway | Places | In the way |
|---|---|---|---|
| A9 | along y | 600 to the north, 600 to the south | nothing |
| B13 | along y | 138 to the north, 18 to the south (near 63,29) | a high building at x 76, y 15-31 |
| I6 | x 19-93, y 67-72 | none | high things at (56,61) (68,61) (86,77) (112,61), trees at (11,73) (12,72) (28,78) (32,75) (110,72) (111,72) |
| N3 | x 44-113, y 42-47 | none | posts at x 46, 59, 72, 84, 96, 108 on y 41 and 48, one at (117,45), many trees on y 32-37 |

I6 and N3 have to be cleared in the map editor before it can use them.

## 11g. Stage G3, as built (2026-12-30)

The aeroplane flies over the strategic map and comes home by itself. The code is in `src/game/Strategic/Aeroplane_Travel.h/.cc`; it names no type. It hangs on the
hooks of the 3D helicopters (`Helicopter_Travel.cc`), so the time, the fuel per sector and the SAM rules are theirs. The save format is unchanged.

- **Orders:** the way is planned on the map as for the others, over every sector. It is refused when the fuel does not last there and from there to the nearest
  airfield without enemies, when the aeroplane is too damaged, or when it has no weapons left (then only an airfield will do). Each refusal has its message.
- **Above the target** it said that there are no air strikes yet and flew home (until G4, section 11h).
- **Home** is the nearest airfield without enemies its fuel reaches; else the nearest it reaches; else the nearest. It is chosen again in every sector on the way,
  so an airfield lost meanwhile changes the destination, with a message.
- **Calling it back:** a cancelled way lets it wait above its airfield, or, away from it, fly home. Too much damage on the way makes it break off.
- **Landing at another airfield:** above one without enemies a box asks "Land there?". After "No" it waits; a click on its sector asks again; with little fuel it lands.
- **No airfield without enemies:** it lands among them. The aeroplane, pilot and navigator lose 50 points each, never below 15, and the wounds are bandaged. The battle
  begins with the crew aboard, without a retreat, as the aeroplane can't roll out of the sector.
- **Its place** after a landing is on the runway, with the longest run ahead, so it can take off again. Every lane of the runway is tried, the middle one first: in B13
  the middle one is blocked. With its sector on the screen the landing is seen (G6, section 11k).
- **Checked** in trial runs without a window: there and back; cancelling; B13 with "Yes" and "No"; the home airfield lost before the target and on the way home; no
  airfield left, up to the enemies' first turn; the refusals; SAM misses, hits and a loss; saving and loading in flight. Not checked: the same by mouse in the game.

## 11h. Stage G4, as built (2026-12-30)

The strike without the pictures of its flight: the weapon goes off where the player clicks. The code is in `src/game/Tactical/Aeroplane_Strike.h/.cc` and names no type.
No data file and no save format changed.

- **The choice of a place** is now one mechanism, `Place_Choice.h/.cc`, taken out of the helicopters' drop: green area, free map, radar map, Esc. The drop uses it too.
- **The box** comes when the target's map is there. A weapon that is missing is grey; CANCEL sends the aeroplane home with all its weapons. Esc during the
  choice of the place goes back to the box. The names of the weapons come from the racks' items.
- **The green area** is the explosion's real reach, on roofs too. The explosion is on the ground, so the building goes down; those on its roofs are hit as well.
- **A sector without mercs** is loaded as a watched militia battle is: no battle screen, no change of owner, not counted as visited. After 3 seconds of
  looking at the result the map is left and the strategic one comes back. The dead stay dead in the strategic numbers.
- **The last enemy killed from the air:** the sector stays the enemy's until somebody of the player's goes in. With somebody of the player's there it is won at once.
- **Priority:** the strike counts as a "sequence going on", as the drop does. Groups that would arrive meanwhile wait outside, a minute at a time. In turn-based
  combat it waits for the player's turn. If a battle goes on in another loaded sector, it waits until that one is over, with a message.
- **An airfield emptied by a strike** counts as one without enemies, so the aeroplane may land there although the sector is not the player's yet.
- **Texts on buttons of two lines** now break exactly where they should; before, "Kh-29T" was torn at its hyphen.
- **Checked** in trial runs without a window: missile and bomb; an empty sector, one with enemies, a town (walls within 8 tiles 168 -> 125), one with a merc in it;
  the last enemy with and without a merc there; CANCEL; Esc; a missing weapon; a group arriving in the same minute; saving and loading before the box;
  a strike due during the enemies' turn; the Chinook's drop with the shared choice of the place.
- **Not checked:** the same by mouse in the game; turn-based combat that goes on after the strike (in the trials it had ended by the game's own rule, as nobody
  saw anybody); the strike that waits for a battle in another sector.
- **Not there yet:** the flight, the weapons' pictures, the enlarged explosions and the 25 % chance of damage come with B5 and G5.

## 11i. Stage B5, as built (2026-12-30)

- **Work files** in `helicopters/su24/`: `b5_hull.py` (B3's aeroplane with `bank["angle"]`), `b5_run.sh`, `b5_weapon.py`, `b5_fly.sh`, `b5_merge.py`,
  `b5_pack.sh`, `b5_points.py`, `b5_check.py`, `b5_film.py`; the game's files in `b5/game/`. Nothing is in the game yet.
- **Which way it flies:** across the screen, to the right (direction 8) or to the left (24). Every sheet holds direction 8 first, then 24.
- **The aeroplane:** `su24_stk_prt`, `_wpn`, `_psh`, `_wsh`, `_lgt`, `_jet`, 121 steps a direction at 60 a second. Step 0 is the approach: level, 45 degrees, the wheels in,
  the engines without afterburner. The release starts the steps: the wings go to 69 degrees (steps 4-110), it banks 12 degrees towards the eye (0-100), the
  afterburner lights in 26 steps. No edge of the aeroplane moves more than a pixel between two steps.
- **Missile and bomb in the air:** `su24_kh_prt`, `su24_kab_prt` with their shadows (`_psh`): 61 pictures a direction, 0-60 degrees below the horizon by one degree, the
  weapon's middle on the anchor. `su24_kh_jet`: the motor's flame, frame = (direction x 6 + phase) x 61 + degrees, the phases a loop. Its trail is the
  Hellfire's (`vp_rocket_trail`).
- **Where they hang** at 45 degrees (`b5/points.json`; metres forward, right, up from the anchor): Kh-29T [-3.718, -4.194, 1.963] and [-3.718, 4.194, 1.963], KAB-1500L [-2.005, -2.346, 1.928] and [-2.005, 2.346, 1.928].
  One of these metres is 28.28 x 1.3 pixels. Placed by them, the flying weapon's edges are 0-4 pixels from the hanging one's.
- **The Kh-29T's explosion** `su24_kh_blast`: the Hellfire's `ZGRAV_A` 1.8 times as large (`tools/vehicle_particles/enlarge_blast.py`: Real-ESRGAN takes away the grain of
  256 colours), 66 frames of 40 ms, the last ones thinning out.
- **The bomb's** `su24_bomb` (`tools/vehicle_particles/make_blast.py`): some 2,000 puffs of fire, soot, earth and dust, moved in three dimensions; flash, ball of fire,
  a ring of dust about 12 tiles far, smoke that rises and stays, 9.4 seconds, 108 frames of 30 to 140 ms. The sheet just fits under the game's 2^26 pixels.
- **The strike as shown in the films** (G5 takes these over): 900 px a second, 500 px up. The bomb goes a second before the aeroplane is over the target and falls in
  a parabola (53 degrees at the end). The missile goes 1.45 seconds before, falls for 0.2, lights its motor and hits after 0.95 (32 degrees).
- **Memory:** 490 MB of pictures for both weapons, 268 of them the bomb's explosion; G5 loads them for the strike only, and of the weapons' only the chosen one's.
- **New in the tools:** `render_tank_32.py --film` takes `FROM,TO@FIRST:LAST` (softly between two steps) and films of a vehicle without separate parts;
  model `su24_weapon`.
- **Not checked:** the pictures in the game itself, how long the bomb's explosion takes to load, night.

## 11j. Stage G5, as built (2026-12-30)

- **New** `Aeroplane_StrikeFlight.h/.cc`: `AeroplaneStrikeCourse` says for any moment where the aeroplane and its weapon are (no game state, unit
  test), the rest loads the pictures, moves the view, plays the sounds and lists what to draw. `Aeroplane_Strike.cc` got two phases: `LOADS` (one
  sheet a frame, after the weapon has been chosen; about 2.5 seconds for the missile, 3 for the bomb) and `FLIES`. All of it is freed after the strike.
- **The flight:** from the edge of the whole map farther from the target, in the very middle by chance (the user's wish of 2026-12-30, in place of A2), one weapon a pass, the left one first; it leaves the rack when the place is chosen. The game's clock stands and
  the interface is locked till the weapon hits, then the fight goes on while the aeroplane leaves. Some 5.2 seconds from the click to its leaving.
- **The view** goes to the target in 1.1 seconds, so that aeroplane, release and target are all in it; a zoom of more than 100 % is reset. At the map's
  upper edge the view can't go further: the aeroplane flies lower there, down to 260 pixels. A target in the very first rows shows only the
  aeroplane's shadow, the end of the weapon's way and the explosion.
- **Drawing** (`RenderWorld.cc`): the shadows after the layer AIR, so that they lie on roofs and trees, the rest above everything. The missile's smoke has the
  aeroplane's shade, the explosions their own colours at night too.
- **Explosions:** `BLAST_KH29T` and `BLAST_KAB1500L` in `explosion-animations.json`. An explosion whose picture has frame times of its own keeps to them
  whatever the frame rate (`Tile_Animation.cc`).
- **Hit from the ground:** with enemies in the sector 25 %, once a strike, when it has left the view: 10 points of its condition and a message. It never falls below
  the 15 it needs to fly home.
- **Data** (`vehicles.json`, `aeroplane`): `flight` of each rack (pictures, seconds of the fall, the release, the motor) and `strike` (speed, height, sound), so another
  aeroplane needs no code for its strike. The racks' points are B5's exact ones.
- **New files of the game's data:** `anims/vehicles/su24_stk_*`, `kh29t_*`, `kab1500l_*`, `tilecache/blast_kh29t`, `blast_kab1500l`, `sounds/su24_strike.wav`
  (`tools/vehicle_sounds/make_flyby.py`). Without a picture the strike goes on and the log says which one is missing.
- **Tried in the game** (trial runs, 1920 x 1080): both weapons, both sides, day and night, the map's edge, a house in D13 (168 parts of walls before,
  129 after), mercs in the sector, a hit from the ground. After the flight the screen is the same as drawn anew, pixel by pixel. One frame of about
  0.1 second when the bomb's damage is worked out.
- **Not tried:** the sound by ear, a zoomed view, other resolutions.

## 11k. Stage G6, as built (2026-12-30)

The last stage: the landing to be seen, the wreck, and docs/aeroplane-standard.md for the next aeroplanes. The save format is unchanged.

- **New** `Aeroplane_Landing.h/.cc`: `AeroplaneLandingCourse` says for any moment where the aeroplane is and which picture it shows (no game state, two unit
  tests); the rest finds the way, reads the films, moves the view. What it shares with the take-off is now public in `Aeroplane_TakeOff.h`.
- **When:** its sector is on the screen, or is entered within 15 minutes of the game after the arrival. Later, in combat, or without a free way, it stands there at once.
- **The way:** the place on the runway stays G3's, the one with the longest run for the next take-off. It comes in over the other end, along the same lane, rolls 60 tiles
  (45 at least), stops there and turns round. Where it has no room to turn it stops up to 40 tiles earlier.
- **What is seen**, some 17 seconds: wings at 16 degrees, the wheels come out, touch-down with its nose up at 30 tiles a second and smoke from the tyres, the nose comes
  down, it rolls out, the wings go to 45 degrees, it turns round, the engines stop. The take-off's films run backwards; only two small
  sheets are new, `_irot` and `_iup`, the idle flames with the nose up. The films are read before it, about 1 s on an idle computer.
- **Meanwhile** time and orders wait and nobody sees anybody, as during the take-off. Until its landing is seen the aeroplane is not drawn, and it gives no smoke and no light.
- **Data:** `"landing"` in the `"aeroplane"` block (run, least run, speed, sound); the sound is made by `tools/vehicle_sounds/make_landing.py`.
- **The wreck** `corpses/su24_wreck`: burnt, on its belly, the left wing torn off, the tail broken, pieces round it. 8 directions, not the 32 first planned: the game's
  wrecks have no more. Its footprint is `SU24_WRECK.jsd`, 189 tiles. It smokes as the others.
- **Hits:** the rest was there already. Between sectors the SAM rules (G3), over the target 25 % (G5), on the ground as every vehicle.
- **I6 and N3:** nothing changed, their runways are still blocked (table in 11f), so it stands there at once until the maps are cleared.

- **At night** the light that everybody of the player's has goes along with the aeroplane, at the take-off too; it used to stay where it had stood, with its crew's.
- **Checked** in trials: B13 and A9, day and night, among enemies (the fight begins afterwards), entered late, low on fuel, after a cancelled strike, the next take-off
  from there, destroyed after the landing. In both sectors the place where it stands lies at the map's upper edge, so the view cuts off part of it there.
  Not tried: saving and loading between the arrival and the landing (it should stand there at once then).

## 11l. Orders from the strategic map (2027-01-02)

The user's request: the aeroplane gets its orders on the strategic map as the helicopters do, without the take-off by hand, which stays. The save format is unchanged.

- **From the ground:** `PlotAeroplanePath` no longer refuses an aeroplane on the ground. It asks `WhyAeroplaneCantTakeOff` (crew, condition, combat, weapon, fuel) and
  then checks the way's fuel as before. It need not stand on the runway: the order includes the taxiing. When the group sets out it is in the air (`AeroplaneLeavesByMap`),
  and from there on everything is the flight after a take-off by hand.
- **The mission** follows from the target when the order is given. An airfield without enemies: `AEROPLANE_MOVES`, no weapon needed, it lands there without a question.
  Any other sector, an airfield with enemies too: a strike. "Under enemy control" means that enemies are in the sector, as for the way home since G3.
- **The airfield is taken during a move**, noticed at the next sector or on arrival: back to the airfield where it took off, never a strike. If enemies are there too it
  lands among them with G3's rules (50 points, wounds bandaged). Only without the fuel for that airfield does it look for the nearest one, as always.
- **Cancelled** before it has left: it stands on the ground again, unhurt and without the landing's film. Cancelled before the next sector: it turns round and lands.
- **Kept in** `HelicopterState`: two bits with a second meaning while the aeroplane is in the air (`AEROPLANE_MOVES`, `AEROPLANE_JUST_LEFT`), and `target` as the
  strategic index of the airfield it took off from.
- **Verified in the game by the user 2027-01-02.**
- I6 and N3 are in the list of airfields already, so moves there work as soon as they are free of enemies. Their runways are still blocked (11f).

**The take-off's values are the user's since 2027-01-02:** runway and run 125 tiles (70 before), 75 tiles a second at lift-off (36 before), for the enlarged maps. A shorter
runway is not one for it: no take-off by hand there and no landing to be seen, while orders on the strategic map still work. The user's maps have enough: A9 228 tiles,
B13 171; move, landing and take-off tried in B13. The original maps and I6 and N3 (at most 75) do not.

## 12. Risks

- **Sector without mercs** (section 8): touches many old places. So it has a stage nearly to itself, G4, before the strike's pictures.
- **B13 is tight:** hangars and a fence near the runway, 29 tiles of aeroplane. If it cannot turn there, the taxi way on the map has to be freed or it
  must be placed on the runway from the start, as now. Checked in G1.
- **Groups arriving at the same time** come through several ways (event, reinforcement, helicopter). Each is tested with the strike.
- **Large explosion:** 16 tiles of radius is more than any now; time and correctness measured in G4.
- **Free disk space** is about 15 GB on E:. Enough for renders if intermediate pictures are deleted after packing.

## 13. Sources

- https://milavia.net/aircraft/su-24/su-24_specs.htm (dimensions, sweep settings)
- https://migflug.com/aircraft/su-24-fencer/ , https://aerocorner.com/aircraft/sukhoi-su-24mk/ , https://www.aerospaceweb.org/aircraft/bomber/su24/
- https://en.wikipedia.org/wiki/Kh-29 , https://www.globalmilitary.net/missiles/as-14-kedge/
- https://en.wikipedia.org/wiki/KAB-1500L , https://ausairpower.net/APA-Rus-GBU.html
- maps and tilesets: the game's own files, read on 2026-12-30
