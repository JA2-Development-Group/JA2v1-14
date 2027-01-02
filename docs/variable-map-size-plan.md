# Tactical maps of variable size - analysis and plan

Analysed on `Additional_Animations_Airplanes` (5c9df3018), 2026-12-31. Status: decisions
M1-M9 all A (2026-12-31), branch `Variable_Map_Size`. All six stages are done and
verified in the game by the user: stage 1 on 2026-12-31, stages 2 to 6 on 2027-01-02.

Wanted: bigger tactical maps, first of all for airfields; the size chosen in the editor when a
map is made; sectors of different sizes in one campaign; the old maps stay as they are; an old
map can be enlarged towards a chosen side with everything on it kept.

Everything below was read from the code. Nothing was built or run for it: the memory figures are
calculated, the speed statements are reasoned, both are to be measured (stage 3).

## 1. The answer in short

| Question | Answer |
|---|---|
| Is there any mechanism for different sizes? | No. The map file does not hold a size either. |
| Are the dimensions hard-coded? | Yes: `WORLD_COLS`/`WORLD_ROWS` 160, `WORLD_MAX` 25600 (`WorldDef.h:12`), compile-time constants. |
| Is it easy to lift? | No single part is hard, but it goes through the whole engine. No rebuild of the engine: rendering, sight and pathfinding keep their methods. |
| Largest size without widening the grid numbers? | 181 x 181 tiles, 113% of each side. Not worth it. |
| Largest size after this plan? | 480 x 480 tiles, 300% of each side, as the engine's limit. |
| Must the 2:1 proportions stay? | No. The visible width and height can be chosen independently (section 3). |
| Different sizes in one campaign? | Yes. One sector is loaded at a time, so the size is a property of the loaded map. |
| Old maps? | Load unchanged, as 160 x 160. |
| Old saves? | No (project rule: a change of the save format is a new game). |

## 2. The limits found

Per side of the tile grid, in the order they are hit:

| Limit | Where | Largest grid | Way out |
|---|---|---|---|
| Compile-time size | `WORLD_*`, `MAXCOL`, `GRIDSIZE`, `MAPWIDTH`, `DirIncrementer`, about 950 lines | 160 | run-time size |
| Literal 160 / 161 | `Map_Edgepoints.cc` (32 lines), `Pits.cc` | 160 | `WORLD_COLS` |
| Fixed corners of the visible map | `gsTLGridNo` 13286 and three more, `Map_Edgepoints.cc:50` | 160 | computed |
| Fixed mirror position when walking to the next sector | 1520 and 3160, `SetupTacticalTraversalInformation()` | 160 | computed, in proportion |
| Fixed centre in pixels | `gsCY` 1625, `RenderWorld.h:114` | 160 | computed |
| "Revealed" bits | 3200 bytes, `SaveLoadMap.cc:25` | 160 | size / 8 |
| `GridNo` is INT16 | `JA2Types.h:7`; about 1,450 declarations hold a grid number in 16 bits, about 200 more casts | 181 | INT32 |
| Bullets and line of sight | `FIXEDPT` has 11 whole bits (up to 2047 cells), `LOS.h:13` | 204 | 64-bit numbers |
| Drawing depth | depth = height in pixels x 8 in INT16, `TOPMOST_Z_LEVEL` 32767 | about 250% of the height | unsigned 16 bits: over 500% |
| Pathfinding pools | 16,384 path records, 1,024 open ones, `PathAI.cc:67`; when they run out the answer is "no way" | long ways fail | bigger pools, 32-bit links |
| AI distance limit | `gubNPCDistLimit` UINT8 | 255 | 16 bits |
| Cell coordinates INT16 | `sX`, `sY`, ... | 3,276 | none needed |

So 480 is not a hard wall. It is where the plan stops, because nobody could fill or cross more.

Limits on the content, not on the size. They matter for bigger towns and stay as they are here:
250 rooms, 31 buildings with ways up to their roofs, 256 lights, 255 doors and 32 people per
team other than the player's.

## 3. Sizes and proportions

The player does not see the whole tile grid. The grid is a diamond on the screen, and the map is
the rectangle inside it: 3180 x 1540 pixels, about 12,650 of the 25,600 tiles.

Two consequences:

- **The proportions are free on the screen.** A rectangle W% wide and H% high needs a *square* grid
  of `160 x (W + H) / 200` tiles per side.
- **A grid with different numbers of columns and rows gives nothing.** The rectangle inside it would
  only be as big as its shorter side allows. The grid stays square inside; several places in the
  code that mix up columns and rows stay correct too.

| Visible W x H | Grid | Tiles | Usable tiles | Visible pixels |
|---|---|---|---|---|
| 100 x 100% | 160 | 25,600 | 12,650 | 3180 x 1540 |
| 125 x 125% | 200 | 40,000 | 19,800 | 3975 x 1925 |
| 150 x 150% | 240 | 57,600 | 28,500 | 4770 x 2310 |
| 200 x 100% | 240 | 57,600 | 25,300 | 6360 x 1540 |
| 200 x 150% | 280 | 78,400 | 38,000 | 6360 x 2310 |
| 200 x 200% | 320 | 102,400 | 50,600 | 6360 x 3080 |
| 300 x 300% | 480 | 230,400 | 113,900 | 9540 x 4620 |

The percentages are per side: 200 x 200% is four times the area.

**Runways.** They run along the grid, so slanting on the screen. The longest straight strip is about
`160 x the smaller of W and H`. A map of 300 x 100% is no better for a runway than today's; an
airfield needs both. The Su-24M needs 70 tiles. At 150 x 150% the longest strip grows from about
160 to about 240 tiles, and the room beside it for taxiways and hangars doubles.

## 4. The map file

`LoadWorldFromSGPFile()` reads version, flags, tileset and then 160 x 160 heights, layers and rooms
without any size. Entry points, exit grids, edge points, items, soldiers, doors and lights follow,
with grid numbers in 16 bits. The loader refuses versions above 6.

- A new major version 7: columns, rows, visible width and height, the offset of section 5, then the
  same data with 32-bit grid numbers.
- Versions 5 and 6 are read as now, as 160 x 160, their numbers widened while reading.
- A 160 x 160 map is still written in the old format, so other editors can open it.
- The three other readers of the file change with it: `EvaluateWorld()`, `Sector_Summary.cc` and the
  map utility that makes the minimaps.

## 5. Enlarging an existing map

A grid number is `row x columns + column`, so **every** number changes with the size, also of
things that do not move. Three groups:

1. In the map file: all of it is read, moved and written by the editor.
2. In the data: `strategic-map-sam-sites.json`, `script-records-NPCs.json`,
   `shipping-destinations.json`, `strategic-fact-params.json`, `tactical-npc-action-params.json`,
   `strategic-map-creature-lairs.json`, the original NPC files, Lua scripts.
3. In the code: about 60 numbers for certain sectors, for example the boxing ring, the statue of the
   ending, the prison of Alma, the first landing (4379).

Groups 2 and 3 are the danger: an enlarged Drassen or Meduna would quietly break quests. The answer
is to **store in the map where its original 160 x 160 part lies**, and to put one function in front of
these numbers: `MapGrid(sector, original number)`. The data and the code keep the original numbers, for
an old map the function changes nothing, and an enlarged one is right by itself.

Editor: "Enlarge the map", how much to add at the top, right, bottom and left (steps of 80 pixels
across and 40 down, so that everything moves by whole tiles). New land gets the ground texture of the
map before; buildings, items, people with their patrols, lights, doors, exit grids and entry points move
along. Edge points are made anew. The new land is empty: roads, runways and the old border have to be
drawn on by hand. Making a map smaller is not planned, it would cut things off.

## 6. The other mechanisms

| Mechanism | State | Work |
|---|---|---|
| Neighbouring sectors of different sizes | the place of entry is "mirrored" through fixed pixels, then the nearest edge point is taken | mirror in proportion: leaving at 30% of an edge enters at 30% of the next one |
| Exit grids, basements | number of a tile in the other sector | through `MapGrid()` |
| Unloaded sectors (bodies, items dropped there) | `RandomGridNo()` uses the size of the *loaded* map | needs the size of the sector meant |
| Temporary files of sectors, saves | 16-bit numbers in 13 save modules | 32 bits, save version 130, a new game |
| `NOWHERE` | 25601, one more than the map's size | one fixed value, independent of the size |
| Pathfinding | method is fine; cost grows with the area searched; a way is walked in parts of 30 steps already | bigger pools; clear only the used part; 32-bit numbers |
| AI of enemies and militia | searches for cover, items and attack places are local (up to about 25 tiles) and cost the same | roaming range follows the size by itself; the centre for reinforcements (13202) is computed; they walk longer from the edge |
| Sight, hearing | range in tiles, independent of the map | nothing except the 64-bit numbers |
| Lighting, smell, rooms | go over all tiles, on loading, at a change of light or once a turn | time in proportion to the area |
| Drawing | only the visible part is drawn | time per frame unchanged |
| Scrolling | the limits come from the map's edges | 32-bit pixels, centre computed |
| Zoom | the 50% level is allowed only when the map is bigger than the view | a gain: at 1920 x 1080 there is far more room for it; farther levels, down to the whole map, in section 15 |
| Minimaps | the point and the frame are scaled from the map's edges, so any size works; the pictures are fixed 2:1 | picture in the map's proportions with dark bands; new pictures from the map utility |
| Big overhead map, placement of mercs | scaled in the same way | the old 640 x 320 version draws at a fixed 1/5 and needs scaling |
| Ground vehicles | same pathfinding with a footprint | the same pools |
| Helicopters | drops, ropes and landings are placed around a tile | 32-bit numbers |
| Aeroplanes | the runway is found from the road tiles; take-off, landing and strikes already ask for the map's size | 32-bit numbers; the way in from the edge gets longer on a big map |
| Memory | about 7 MB for the tiles now | about 16 MB at 150%, 28 MB at 200%, 63 MB at 300% |
| Loading | proportional to the tiles | about 4 times the map part at 200%, 9 times at 300%; to be measured |

JA2 v1.13 took the same road for its big maps, with a wide grid number and the size in the file. That
is from general knowledge, not checked for this plan; its files are not a goal here.

## 7. Decisions

**M1. Sizes offered in the editor**
- **A (recommended).** Width and height chosen independently, 100-300% in steps of 5%, with ready
  buttons 100, 125, 150 and 200%.
- B. Only ready sizes with the present proportions.

**M2. Largest size**
- **A (recommended).** The engine is made for 300 x 300%; the editor offers up to 200 x 200% first, and
  300% after the measurements.
- B. 200 x 200% for good.
- C. 113% per side: no wide grid numbers and no change of the saves, but almost no gain.

**M3. Grid numbers**
- **A (recommended).** 32 bits with a sign everywhere.
- B. 16 bits without a sign, up to 255 x 255. "No tile" is often written as -1, which would break.

**M4. Memory of the map**
- **A (recommended).** Taken for the size of the loaded map.
- B. Always for the largest map.

**M5. File format**
- **A (recommended).** Version 7 only for maps of another size; 160 x 160 maps stay in the old format.
- B. Version 7 for every map saved.

**M6. A map whose size changed during a campaign**
- **A (recommended).** The size is kept with the sector's saved state. If it differs, the sector starts
  afresh from the map, with a message.
- B. The game refuses to load the sector.

**M7. Enlarging old maps**
- **A (recommended).** Any side, with the stored offset and `MapGrid()`.
- B. Any side, without the offset; the data of quests is corrected by hand for each map.
- C. No enlarging, only new maps.

**M8. Minimap of other proportions**
- **A (recommended).** True proportions in the same window, with dark bands.
- B. Stretched to the window.

**M9. Branch**
- **A (recommended).** An own branch `Variable_Map_Size` from the head of the present one, so that the
  aeroplanes and the airfield in A9 are there to be tested.
- B. From `ja2master`; the aircraft code is adapted later, at the merge.
- C. On the present branch.

## 8. Stages

Each one ends with a build, all tests and a check in the game.

1. **Grid numbers of 32 bits.** `GridNo`, about 1,650 places, the saves (version 130). The
   map files keep their two bytes. `NOWHERE` keeps its value here and moves to a fixed one in stage 2:
   code that reads the arrays at `NOWHERE` hits the entry just past them now, a far value would crash.
   The map stays 160 x 160 and the game must behave exactly as before. The largest and dullest stage.
2. **Size at run time.** The constants become values of the loaded map, the arrays are allocated, the
   literal numbers go, `NOWHERE` becomes one fixed value. Still 160 x 160, still no visible change.
   - `World_Size.h`: `SetWorldSize()` (160 to 480 tiles, a multiple of 4) and `TileArray`, an array with
     a value for every tile, allocated anew when the size changes. A number outside the map reads a
     spare element instead of foreign memory.
   - `NOWHERE` is 230401 (480 x 480 + 1), save version 131: a new game. The map files keep their 25601,
     converted when they are read and written.
   - Steps in tables written for 160 columns go through `GridStepFromClassic()`; the steps between the
     tiles of loaded structure files are recalculated when the size changes.
   - Not touched: the numbers of single tiles in quests and scripts (stage 5) and the overhead map (stage 4).
   - Measured on a 1920x1080 screen against the same code with a constant size in the busiest files:
     a full redraw 19.5 instead of 18.8 ms (+3-4%), a search for a way +11%, line of sight the same.
3. **The first bigger map.** Format 7, "New map" with a size in the editor, scrolling, drawing depth,
   64-bit line of sight, pathfinding pools. Loading, turns of the enemy and long ways are measured at
   100, 150, 200 and 300%.
   - `Map_File.h`: the header of version 7 (columns, rows, width, height, offset) and `WideMapFile`,
     under which the readers and writers of the map use 32-bit grid numbers. A map of 160 x 160 is
     still written in the old version.
   - Editor, tab Options: width and height in steps of 5%, buttons for 100, 125, 150 and 200% (300% since stage 6).
   - Save version 132: a new game (bullets hold 64-bit numbers now).
   - Cured on the way: `GenerateMapEdgepoints()` left its flag set on a map without entry points, and
     every search for a way answered "1 step" from then on. The drawn helicopter of Drassen and Estoni
     used a step of 800 tiles, five rows only on a classic map; a piece without room is now left out
     with a line in the log, it ended the game before.
   - Results: see section 10.
4. **Edges and maps.** Edge points, walking between sectors of different sizes, unloaded sectors,
   minimaps, overhead map, placement. Written 2027-01-02, after the decisions M6 A and M8 A:
   - Edges (`Map_Edgepoints`): who leaves at 30% of an edge comes in at 30% of the other map's edge
     (`PlaceAlongEdge()`, `EdgeEntryGridNo()`), whatever the two sizes are. The reserved entry tiles are
     as many as the team is big; there were 20.
   - State of a sector (`Tactical_Save`): the size of the map is saved with it. If the map has another
     size later, the sector starts afresh, people stay, and a message names the sector
     (`str_map_size_changed`, nine languages). If it is the sector a saved game was saved in, the game is
     not loaded and the error says why: everything in it stands on tiles of the old map.
   - Unloaded sectors: random places (battles fought without the map, things left behind) come from the
     size of that sector's map, not of the loaded one (`RandomGridNoOfSector()`).
   - Minimap, overhead map and placement show maps of other sizes whole, in true proportions in the same
     windows, with black bands (`FitMapInWindow()`). The pictures made by the map utility have the bands
     too. Classic maps are drawn by the old code.
   - Searches with a limit reach as far as the map (`gubNPCDistLimit` has 16 bits).
   - Save version 133: a new game.
   - A minimap picture belongs to one size: after a change of size make it anew with the map utility.
   - Left alone: in the big overhead map (from 1366x768) a click is taken 4 tiles above the pointer's
     tile. It has been so on classic maps before this stage, and it is the same at every size.
   - Results: see section 11.
5. **Enlarging.** The editor's tool, the offset, `MapGrid()` in the code and data. Written 2027-01-02:
   - `Map_Grid.h`: `MapGrid(number)` for the loaded map, `MapGrid(sector, number)` for any other (reads the
     start of its map file), and the inverse `FixedGrid()`. On a classic map both change nothing.
   - A tile of the new land has no number on the classic map. Its fixed number begins at 300000 and counts
     from the classic part, so that it stays right when the map is enlarged again. The editor shows it on
     the Options tab ("Number in data") for the tile under the pointer.
   - Exit grids hold the fixed number of the tile in the other sector, so enlarging that sector does not touch
     the maps that lead to it. In the editor one sees and types the tile as it is on the other map now.
   - The records of the NPCs, in the game and in the saves, hold fixed numbers as well. Lua has `MapGrid(number)`.
   - Editor, tab Options: top, bottom, left and right in steps of 5% of the classic size, and "Enlarge". The map
     is saved and loaded as one of the other size (`EnlargeWorld()`), so every tile number in the file moves at
     one place, `ReadMapFileGridNo()`. The limit is the one of new maps (200% a side, 300% since stage 6).
   - New land is the ground there is most of along the border of the map before, with its variants and a smooth
     seam. Under the ground it is the background the map was begun with, with a roof; in caves rock. What
     designers left out of sight (bits of buildings, trees) is not taken over, except three tiles along the old
     border and cliffs, which make the height of the land in sight.
   - To do by hand afterwards: the entry points move along with the land and so stand inside the map, set them
     at the new edges; roads and rivers have to be led on to the new border; the minimap picture is to be
     made anew; in caves the way to the new edge has to be dug.
   - Cliffs have to be led on too. Saving makes the heights of the land from the cliffs, row by row from the
     border, and a cliff that stops at the old border gives the rows behind it another height. The editor says
     so after enlarging. Nothing is lost: every saving makes the heights anew.
   - No change of the save format.
   - Numbers of every sector: section 12. Results: section 13.
6. **Aircraft and airfields.** A9 enlarged as the trial, then flights, strikes, drops and convoys on
   it; the 300% limit released if the measurements allow it. Written 2027-01-02:
   - Aircraft needed one change: a take-off may last longer on a bigger map before the aeroplane is taken
     away (`LONGEST`). Runways, flights, strikes, landings and drops work at 200 and 300% as they were.
   - Searches for a way (`PathAI.cc`): the estimate of the way left is nearer to the truth
     (`LeastCostOfWay()`), so a third of the tiles is looked at; a vehicle's footprint is tested once per tile
     and direction (`FootprintFits()`). The ways found are the cheapest ones, which a new unit test compares with
     a plain search of the whole map. On roofs, and where the way may end before its destination, the old
     estimate stays.
   - The queue of a search holds 8192 tiles instead of 1024. A full one ended a search without a way.
   - Order to a group of vehicles (`Group_Orders.cc`): the vehicles get their places and set off one after
     another over a few ticks. Before, a column of eight stopped the game for 3 to 12 seconds at 200%.
   - Editor: up to 300% a side (`EDITOR_MAX_MAP_PERCENT`), and a button for 300 x 300%.
   - Cured on the way: "New map" as the first thing done in the editor ended the program, at every size. The
     tiles had no shade tables until a map had been loaded.
   - The user's A9 was not changed. An enlarged one needs its entry points, roads and minimap by hand (stage 5).
   - No change of the save format.
   - Results: section 14.

After stage 4 new bigger maps can be used in a campaign; after stage 5 also the old ones enlarged.

## 9. Risks

- **A 16-bit number left somewhere.** It works on small maps and fails on far tiles of big ones. Against
  it: compiler warnings about narrowing for the changed files, tests with tiles above 32,767 and 65,535,
  and a trial that puts people, items and explosions in all four corners.
- **A quest number missed** in an enlarged sector. Against it: a list of all numbers per sector made in
  stage 5 (section 12), and enlarging first where there are none.
- **The enemy's turn** on big maps: failed searches for a way visit the whole map. To be measured in
  stage 3 before the limit is released.
- **Emptiness.** The number of enemies does not grow with the map, and mercs walk longer. That is a matter
  of map design; vehicles and helicopters help.
- **Merges.** Stages 1 and 2 touch most files, so other work should not run beside them on another branch.

## 10. Measurements of stage 3 (2026-12-31)

An i5-3470, 1920x1080, drawn in software without a window. The maps are B13 repeated over a bigger grid by
a script, not designed ones, with 12 enemies. Milliseconds, single runs: read them as orders of magnitude.

| | 100% | 150% | 200% | 300% |
|---|---|---|---|---|
| Side of the grid, tiles | 160 | 240 | 320 | 480 |
| Full redraw | 18-19 | 17 | 16-18 | 16-18 |
| A way of 50 tiles | 1.4 | 2.1 | 2.1 | 2.1 |
| A way from the middle to a corner | 2.4 | 5-8 | 11-15 | 31-38 |
| A search that fails (whole map) | 6-8 | 15 | 27-31 | 74-87 |
| Test of what can be reached | 3-4 | 8 | 14-17 | 39-50 |
| Movement costs anew | 3 | 6 | 11 | 25 |
| One line of sight | 0.001 | 0.001 | 0.001 | 0.001 |
| Longest frame in the enemy's turn | 89-98 | 111 | 104-147 | 114-197 |
| Loading a saved game | 200-420 | 290 | 200-430 | 380-480 |

- Drawing and sight do not depend on the size. Ways and whole-map searches grow with the area, as expected.
- The enemy's turn had at most one frame above 100 ms, so nothing was changed there. It was not measured with
  many enemies shut off from their target, the worst case for failed searches: at 300% each costs about 80 ms.
- The length of the enemy's turn is not compared: it depended on whether a fight broke out.
- Also run to the end: 105 x 105, 200 x 100 and 100 x 200%. People, items, blasts, saving, loading and coming back
  from a classic sector worked in all four corners. A map of 155 x 145% was made with the editor's
  buttons, saved and read back with an item on a far tile.

## 11. Trial runs of stage 4 (2027-01-02)

Maps made from B13 by the script of section 10, without enemies, at 1920x1080, 1366x768 and 1024x768. Three
mercs start in B13 at 30% of its western edge, walk to B12 and back to a B13 that has got another size
meanwhile; then the game is saved, B12 gets another size, and the game is loaded.

| B13, B12, B13 on coming back | Resolution | Place on the edge, from the north |
|---|---|---|
| 100%, 200%, 150% | 1920x1080 | 0.29, 0.29, 0.28 |
| 200 x 100%, 100%, 300% | 1366x768 | 0.29, 0.28, 0.27 |
| 100 x 200%, 150%, 200 x 100% | 1024x768 | 0.30, 0.29, 0.28 |
| the original B13, 100%, 100% | 1024x768 | 0.29, 0.28, 0.27 |

- The message came for B13 on the way back and for B12 on loading, and not in the run without a change; there
  the things in the sector were kept.
- With the map of the loaded sector changed, loading ended with the error message and not with a crash.
- In the old overhead map and placement window a tile's place leads back to the same tile, one tile off at most.
- The map utility gives exactly the same pictures of the original B13 as before this stage.
- Not tried: a fight on the way between sizes, the minimap of the sector inventory on the strategic screen,
  and a sector under the ground entered from a map of another size.

## 12. Fixed tile numbers per sector

All of them go through `MapGrid()`. A sector that is not listed has none of its own, except exit grids of
the sectors above and below it, and those are kept right as well. "Records" are the tiles in the original NPC
files and `script-records-NPCs.json`, which belong to the sector the person is in.

| Sector | What | Numbers |
|---|---|---|
| A9 | first landing, equipment of who leaves, mod "generous-rebels" | 4379, 4868, 7255 |
| A10 | entrance to the rebels' basement, its door and debris | 7887, 8207, 7567-8047 |
| A10, basement | arrival, people brought down, mod "generous-rebels" | 12722, 13362-13524, 11114, 13838 |
| B13 | helicopter, equipment, vehicles, deliveries, Father Walker and others | 9001, 10433, 10125, 10112, 8228, 8842 |
| C5 | Hans' place, people of the brothel | 13523, 13531 |
| D2, D15, I8, N4 | the computers of the SAM sites | 10196/10195, 11295/11135, 16080/15920, 11913/11912 |
| D5 | brothel doors, boxing ring | 11010, 11173-11177, 12290, 13413, 13414; 11073, 11233, 11237, 11393, 13250 |
| D13, H8, I14, H3 | way out of the creatures' lair, their attacks | 20700/20703, 13002/13005, 9085/9726, 9822/10303 |
| I6 | helicopter | 13067 |
| I13 | prisoners and their way out | 9208, 9688, 9215, 12246, 12406, 13046, 9381, 10482, 10492 |
| N3 | deliveries | 10959 |
| N7 | interrogation | 7756-7758, 12089 |
| O3 | statue and its stairs | 13669, 13670, 13829, 13830 |
| O3, basement | arrival | 13037 |
| P3 | meanwhiles, the queen, the alarm stairs | 4561, 5687, 11448, 12067 |
| P3, basement | the queen's flight | 16866 |
| Cambria | Joey sent home | 18326 |
| The sector of the person | actions of the NPCs, `tactical-npc-action-params.json`; facts; lost things | 10343, 10852, 12541, 14952, 16028, 18193, 19904; 9817; 6968, 10472 |
| Corpses found on the way | `Strategic_Movement.cc` | 9835, 11262, 14319 |

Not converted on purpose: the two hidden stores of lost and stolen deliveries (tiles 1 and 2, out of sight on
every map).

## 13. Trial runs of stage 5 (2027-01-02)

- All 261 maps in `Maps.slf` enlarged by 15% at the top, 25 at the right, 10 at the bottom and 20 at the left, and
  some of them once more. Compared tile by tile: what was in sight before is the same in land, objects, structures,
  roofs and rooms, and so are the items, people, patrols, schedules, doors, lights, entry points and exit grids with
  where they lead. Loading, enlarging and the edge points took 1 to 4 seconds a map.
- Maps whose cliffs have to be led on (number of tiles that would get another height on saving): A6 2236, A7 2025,
  A8 1374, D3 104, D4 92, D13 3364, E5 1854, F6 2815, G4 500, G5 1849, H3 961, H4 52, H5 1089, H6 9, H7 199, H8 260,
  I15 3721, I16 3025. It depends on the side: land added elsewhere may change nothing.
- In the editor, with clicks on its buttons: N7 and D13 enlarged to 125 x 125% and saved.
- In the game: D13 at 150 x 145% and its mine, once enlarged and once classic. Three mercs went down and up again and
  arrived at the tiles the exit grids name each time.
- Not tried: the quests of section 12 played on enlarged maps, and the mod "generous-rebels" on one.

## 14. Trial runs of stage 6 (2027-01-02)

The user's A9 (airstrip of 120 x 12 tiles) and D9, enlarged by the editor's tool to 200 x 200% and 300 x 300%, on
the computer of section 10, drawn in software.

| What | 100% | 200% | 300% |
|---|---|---|---|
| Su-24M: take-off, flight, strike in the far corner | works | works | works |
| Su-24M: way home, landing, standing on the runway | not run | not run | works |
| Flights to three corners of the map | not run | Mi-24V, Mi-26 | MH-47E |
| Drop at a chosen place | MH-47E | Mi-24V, ropes | MH-47E |
| Drop at the map edge | not run | Mi-26, ramp | not run |

- The drop "Map Edges" goes to the map's entry points. On a map that has only been enlarged they are still at the
  old border, so the helicopter came down inside the map: the entry points have to be set anew in the editor.
- Searches for a way, milliseconds, before and after this stage:

| | 100% | 200% | 300% |
|---|---|---|---|
| A vehicle across the map | 30-75, now 12-39 | 180-900, now 50-150 | 366-647, now 74-238 |
| A merc, mean of many ways | 1.8, now 0.7 | 8.5, now 3.1 | 23.7, now 8.2 |
| Order to a column of eight, longest stop | 810, now 66-86 | 3044-12233, now 142 | now 331 |

- 4578 ways of mercs were compared with the old search: none was dearer and none was missing.
- A search that fails still visits the whole map, as in section 10.
- In the editor, with clicks on its buttons: N7 enlarged to 300 x 300% with the same content, one step more
  refused with a message, a new map of 300 x 300% made and saved, and a new map as the first thing done.
- Not tried: a battle with many enemies at 300%, and strikes or drops on a map of two different percentages.

## 15. Zooming out to the whole map (2027-01-02)

Asked for by the user after the six stages: on an enlarged map the wheel stopped at 50%. Now it goes on, over 40,
33.33, 25, 20, 16.67 and 14.29% as far as the map is larger than the view, and ends with the whole map above the
team panel. Classic maps keep their levels. How it works: docs/viewport-layers.md, sections 4 and 5.

Trial runs at 1920 x 1080 with the user's A9, drawn in software on the computer of section 10. Milliseconds, in a
quiet moment; the upload comes on top of a full redraw.

| Map | Whole map at | Full redraw | Upload | Moving things, each frame |
|---|---|---|---|---|
| 100% | 66.67% (the last level, as before) | 26 | 7 | 4 |
| 200 x 200% | 27.08% | 110 | 62 | 17-20 |
| 300 x 300% | 18.14% | 216 | 52 | 43 |
| 300 x 100% | 19.79% | 173 | 44 | 29 |

- So at 300% the whole map is shown at about 20 frames a second, and scrolling at 25% (a full redraw of about
  150 ms for each step) is jerky. From 50% up nothing has changed.
- The larger buffers take about 380 MB at 300% and are given back at 50% and above.
- On a map much longer than wide the levels between 66.67% and the whole map are left out, as the view would be
  larger than the map's shorter side.
- The single-merc panel is higher than the team panel and covers a part of the map's bottom while it is open.
- SDL's software renderer (2.0.20) scales RGB565 textures wrongly with linear filtering; the trial runs used the
  nearest pixel instead. Direct3D was checked with the same rectangles and is right.
- Verified in the game by the user 2027-01-02. Not tried in the trial runs: a battle at these levels.
