# The standard for helicopters

How the next helicopter gets into the game, made with the AH-64D Apache (docs/ah-64d-apache-pipeline-plan.md, where the
reasons and the measurements are). It needs **a model, a few points, data and its entries in the lists**; what a helicopter does is
written once, for all of them.

A helicopter here is a vehicle of the player's with `"kind": "helicopter"` in vehicles.json. Skyrider's is another
thing with a code of its own, and `IsHelicopter()` means his alone; ask for the new ones by `IsModelHelicopter...()`.

## 1. What is common and needs no work

| | Where |
|---|---|
| engines, take-off, hover, landing, flight, fuel, crew, gun, fall | `src/game/Tactical/Helicopter.cc` |
| missiles | `src/game/Tactical/Helicopter_Rockets.cc` |
| flight between sectors | `src/game/Strategic/Helicopter_Travel.cc` |
| rotors, shadows, order of drawing | `RenderWorld.cc`, pass `RENDER_DYNAMIC_AIR` |
| being seen and hit in the air | `TARGET_LEVEL_AIR`, `HelicopterHullAt()` |
| panel, weapons' switch, cargo, wheels, lamps, particles | as the tanks and the other 3D vehicles |

Rules the player meets, the same for each: drives only with its engines off and its rotors still; people get in and out on
the ground; lands only on a free, level and dry place.

**The crew:** the first seat is the Pilot's, the second the Co-Pilot's (Gunner). `"minCrew"` people fit for it (2 for both
machines) must be in the first seats, or it does not fly; passengers never replace them.

- **On the ground** the engines don't start and it doesn't take off; the message names the seat.
- **In the air** it accepts no order to fly on or climb and lands by itself at the nearest free place; an able Pilot may
  land it himself. It drives on the ground, lands and stops its engines with the Pilot alone.
- **On the strategic map** no route can be given and it does not leave its sector, over the map's edge neither. A sleeping
  crew is no obstacle there, as for every vehicle. On its way it stops in the next sector.
- **With the crew alone** nobody goes down the ropes: Map Edges and Anywhere are greyed out.
- In the code: `WhyHelicopterCrewCantFly()` (Vehicles.cc), empty when it may fly; `CarCanTravel()` asks it too.

**Inventories while the place of a drop is chosen** (the green circle, decided 2026-12-29):

- The helicopter's inventory and any merc's open and close as usual. A click on the panel never chooses a place.
- TAB changes between the ground and the roofs whosever inventory is open, also where the panel's own level button is off (a vehicle, a merc
  aboard).
- With an item on the cursor, or an item's box, a stack or the key ring open, there is no circle and no place can be clicked.
- The click that begins the drop closes the inventory: orders are locked until the last soldier is out.
- In the code: `FitHeliLandingRegionToPanel()` (Map_Screen_Helicopter.cc), the same for Skyrider and every helicopter; a new one needs nothing.

**A drop comes before everything else** (2026-12-29, every helicopter, Skyrider too, ropes and ramp):

- `IsHeliDropGoingOn()` (`Map_Screen_Helicopter.cc`) holds from the loading of the sector, through the choice of the place, the
  flight there and the drop itself, until the last one is down, or ESC. Before, it began only with the click on the place.
- Meanwhile nobody sees or hears anybody (`IsSoldierValidForSightings()`, `OppList.cc`) and no fight begins: `EnterCombatMode()`
  and `DisplayHiddenTurnbased()` only note which team wanted it.
- `HelicopterRunFinished()` ends it, also after ESC: everybody looks around at once, and a fight that was put off begins.
- In a battle that goes on already, the drop waits for the player's turn (the mouse is locked in the others'). Until then only the
  helicopter and those aboard are left out of the sight (`IsPartOfHeliDropAhead()`).
- A drop that finds nobody to put down for 100 frames is called off, so that the sight never stays switched off.

**ESC during a drop** (decided 2026-12-28, "variant B"; 45 seconds without getting to the place do the same):

- **Before the first soldier gets out**, on the way or on the way down, the helicopter is at its place at once, then the soldiers, each on his
  own free tile. It is as after a whole drop: over its place at its flight height, or landed with its engines on if the drop goes over the ramp on
  the ground; the hull turned as for the drop, the door shut. The way it did not fly takes its fuel. Before, it flew on to a place where
  nobody was left to drop.
- **Later** it hangs or stands there already and only the soldiers left aboard are put on the ground. One that flies to the spots of the next
  ones is there at once too.
- In the code: `HelicopterIsThereAtOnce()` (Helicopter.cc), called by `EndHelicopterRunAtOnce()` (Merc_Entering.cc). The place comes from
  the same data as the drop itself, a new helicopter needs nothing for it. Not saved.
- Run without a window: the Mi-24V and the MH-47E, ropes and ramp, ground and a roof, ESC in the first frame, on the way, on the way down and
  half way through the drop.

## 2. The model and the pictures

1. **Look at the model first:** one model for all parts, real length, number of blades, holes and garbled letters to repair.
   The common ratio is 0.9025. **A picture is at most 600 px wide**, hull and rotor alike.
2. **Cut it apart:** hull, wheels, main rotor (blades with the arms of its head, the mast stands still), tail rotor, gun turret and
   barrel, each missile, panes of dark glass. Pivots on fitted axes, not on the middle of a part.
3. **Previews at the game's size** before the full render: colours `standard-e` or the machine's own camouflage, finish and
   gloss (docs/vehicle-colour-standard.md), wheel marks (A+B+C+D).
4. **Render** with `tools/blender/render_tank_32.py`, one Blender at a time, and pack with `pack_helicopter.py`,
   `pack_shadows.py` and, for the wreck, `pack_wreck.py`.

| File, next to the hull's | Content | Frames |
|---|---|---|
| `name` | hull without all the parts below | 32 |
| `name_shd` | its shadow | 32 |
| `name_trk` | all wheels | 32 x 16 |
| `name_air`, `name_air_shd` | the hull with its wheels folded and its shadow (only where they fold), from 40 pixels of height on | 32 |
| `name_mro`, `name_mrs` | main rotor, sharp and smeared | 64 of one blade pitch; 4 levels x 16 |
| `name_tro`, `name_trs` | tail rotor, sharp and smeared | 32 x 16 each |
| `name_msl` | missiles still on the wings | 32 for each number left |
| `name_dor` | sliding door open, cabin and winch, over the hull, only while soldiers go down ropes (only with such doors) | 2 directions (4, 20) x 16 phases |
| `name_rmp` | a ramp in the tail instead of doors: upper door, ramp, hold; only while soldiers go down ropes | the 2 `dropDirections` x 16 phases |
| `name_rmh`, `name_rop` | with it: the hull without the shut tail, instead of the hull; the operators and hooks at the ropes | 2 each |
| `name_rmx` | with it: the extensions from the ramp's end to the ground, for those who walk out | the 2 `dropDirections` x 8 phases |
| `name_cld`, `name_cln` | clamshell doors, the far and the near one; open before the ramp (docs/mi-26-halo-pipeline-plan.md, 9d and 9f) | the 2 `dropDirections` x 16 phases |
| `name_pyl` | what of the hull stands over the main rotor, once more over it (only with a second main rotor) | 32 |
| `name_rro`, `name_rrs` | the second main rotor, as `_mro` and `_mrs` | 64; 4 levels x 16 |
| `name_lgt` | lamps | 32 |
| the gun, its `.muzzle.json` and `_fla_00` to `_fla_55` | gun under the hull, its muzzle, its flash by the barrel's step | 32 for each step |
| the missile in flight | | 32 x its angles down |
| `corpses/name_wreck` | burnt wreck | 8 |

A file that is missing is not drawn: a machine without missiles simply has no `_msl`. A gun's `.offsets.json` holds at most 400
pixels each way; a file beyond that is refused with a warning in the log, and the gun stands under the middle of the hull.

**Rotor:** the speed shown is at most a fifth of the blade pitch a picture at 40 pictures a second, or the eye sees it turn
backwards: 760 degrees a second for four blades, about 608 for five. Smear 45 degrees.

## 3. The data (vehicles.json)

The head of the file describes every key. A block to begin with is the Apache's; what differs from machine to machine:

| Key | What to put there |
|---|---|
| `"rotor"` | `blades`, `hub`, `radius`, `degreesPerSecond`, `smear` (at most 180 / blades), `clockwise` (seen from above; default false) |
| `"tailRotor"` | `repeatsAfter` (180 for four blades in two pairs or two, 120 for three), `degreesPerSecond` |
| `"rearRotor"` | instead of it a second main rotor: its `hub`; the same blades and speed the other way, always between the first one's |
| `"sideGuns"` | a gun in a window of each side: `side`, `picture` (32 directions x angles, with the files of a gun under a nose); no `"turret"` then. With `item` (a gun of weapons.json; both or none, then no `"gunItem"` and `"rockets"`) they fire: `arc` 60 degrees to the nose and tail from straight out, `gunner` the seat of the one who fires it (2 = Co-Pilot) |
| `"flightHeights"` | one height, 200 px; more in a list work |
| `"gunItem"`, `"gunArc"` | the gun of weapons.json; without it the machine is unarmed |
| `"rockets"` | launcher, a point for each missile, pictures; without it there are none |
| `"minutesPerSector"`, `"fuelPerSector"` | the flight between sectors: 10 and 600; the tank holds 10000 |
| `"minCrew"` | how many of the first seats must be manned to fly: 1 to the seats, 2 when left out |
| `"crewRoles"` | the names of these seats, as many as `minCrew`; when left out, Pilot and Co-Pilot (Gunner) |
| `"rampWay"` | soldiers may walk out over the ramp: the way of one file, [forward, right, up] in metres, 2 to 8 points from the hold backwards to the ground (up 0); the other file is its mirror image. **The last point must lie behind the footprint** (Mi-26: an extra point), or the soldiers wait for tiles that are never free. Without a `ropePoint`: the ramp is the only way out |
| `"rampDoors"` | clamshell doors behind the ramp: [front, back, side] in metres, the space they need free of walls, trees and roofs on the ground, of high trees at a roof; pictures `name_cld`, `name_cln`, `name_rmh` |
| `"seats"`, `"sightPoint"`, brightness, exhausts, lamps | as every 3D vehicle |

Points are metres `[forward, right, up]` from the vehicle's middle on the ground (`vehicle_points.py`).

Weapons, magazines and missiles are ordinary entries of weapons.json, magazines.json and explosives.json. **A weapon of a
vehicle never gets `enemyUseUnlockAtProgress`**: enemies would carry it.

## 4. Its entries in the lists

Search the sources for `AH64`; every place found needs the new machine beside it. The ones that matter:

| File | Entry |
|---|---|
| mercs-profile-info.json, mercs-profile-names-eng.json | profile |
| `Vehicles.h` | vehicle type; `IsModelHelicopterType()` in Vehicles.cc |
| `Animation_Data.h` | body type, `IsModelHelicopterBody()`; the hull's, gun's and wreck's surfaces |
| `Animation_Data.cc`, `Animation_Control.cc` | the surfaces' files, the body's row of structures, its animations |
| `Rotting_Corpses.h/.cc` | corpse type and its picture |
| `Soldier_Create.cc`, `Soldier_Control.cc`, `EditorMercs.cc`, `Quests.cc`, `Interface_Dialogue.cc`, `Interface_Panels.cc` | body and type in their lists |
| `enums.cc`, `body-type.schema.yaml`, `enums.lua` | the body's name |
| translation-*.json | the vehicle's names |
| `Tilecache/NAME.JSD`, `NAME_WRECK.jsd` | footprints by the shape: `vehicle_plan.py`, then `make_shape_jsd.py`; at most 255 tiles |

New types go to the **end** of their lists. A new body or type changes the saves: raise `SAVE_GAME_VERSION`, start a new game.

## 5. The strategic map

Nothing to do for a new machine, the rules hold for every helicopter:

- **Always by air, by Skyrider's rules**, over any terrain and over any sector with enemies; never by road, never by a car's rules.
  The drawn route is blue. Airspace under an enemy SAM site is shaded red while the way is chosen; the way goes round it
  where it can and through it where it can't.
- **Flown over is not visited:** no battle, no control taken. Only the last sector counts.
- **In enemy airspace** the site has one shot at it in each sector it reaches, with Skyrider's chance (33 % at most) and damage (25).
  Below 50 it lands in that sector, below 25 it is shot down.
- **Condition below 50:** no take-off, and it stays in its sector. Repairs only on the ground; Waldo in Drassen by its check box.
  Details: docs/helicopter-panel-plan.md, section 7.
- **"Allow landing in enemy sectors" is off in a new game**, for every helicopter and Skyrider. Off, and enemies in its last sector:** it stays above the sector, no battle, the Pilot says he
  refuses the order (quote 36, every merc has it) and the player sends it elsewhere. Details: docs/helicopter-panel-plan.md, section 6.
- **The same on:** it waits above and a box asks: soldiers down ropes at the map's edges or anywhere, cancel, or enter and hover at
  the edge. `"dropsSoldiers": true` turns the two drops on (a transport helicopter, more seats than its crew's, somebody aboard beyond the crew); without it only
  cancel and the last one can be chosen. Details: docs/helicopter-panel-plan.md, section 8.
- **The ropes** need one point: `"ropePoint"`, [forward, right, up] in metres, the lower edge of the hull under the cabin door, on its
  middle line and clear of the wings. The rope's top must be covered by the hull; look at it with both hull directions, over ground and roof.
  With sliding doors (`_dor`) it is the hook of the winch over the right door, and `"doorway"` says where the opening is.
  Details: docs/mi-24v-sliding-doors-plan.md, section 6.
- **Several ropes:** `"ropePoints"`, up to three hooks, so many soldiers go down at once; `"dropDirections"`, the two directions of the hull
  for it (default 4 and 20, broadside; with a ramp 0 and 24). With armed `"sideGuns"` all of them cover the soldiers, flash and
  sound only. Details: docs/mh-47e-chinook-pipeline-plan.md, G3.
- **The camera during a drop** is the player's, from the flight to the chosen place until the last soldier is out: arrow keys, the
  screen's edges, the wheel, and the radar map where the panel shows it. Everything else stays locked, and nothing moves the camera by itself
  meanwhile (tracking mode, slides to a soldier). It holds for every helicopter, Skyrider's shadow too, with no key in the data:
  whoever drops through `StartHelicopterRunAt()` has it. Code: `ScrollWorld()` asks `IsHelicopterRunActive()`; `LockedUIMouse()` in Handle_UI.cc.
- **Arrives** hovering at the map's edge if enemies are there or the sector is on the screen, otherwise it has landed.
- **Leaves** in the air over the map's edge, in combat too.
- **Fuel** by the sector; an order beyond the tank is refused. Gas cans only, from its fuel fields while it stands on the ground.

## 5a. Its own panel on the tactical screen

One key: `"panel"`, a 1920x284 picture in the interface folder with the blocks in the same places as
`apache_tactical_inv_1920x1080.png`; the texts, slots and check boxes come from the code. Without the key it borrows the tank's
panel (the Hummer's, if it has no rockets). Prices of a drop among enemies: `"landingCostMapEdges"`, `"landingCostAnywhere"`.
Details: docs/helicopter-panel-plan.md.

## 5b. Shot down in the air

Nothing to do for a new machine. When its points are gone (below 15, as every vehicle's) it explodes once in the air and falls. The
explosion is in the middle of its `"exhaustPoints"` (`"effects"`), the places it smokes from, and burns on there while the hull turns and
falls; the smoke begins 0.4 s later. It is a picture (`BLAST_2`, `zgrav_c`), a sound and a light at night only: the damage comes from the
impact. A machine destroyed on the ground has no such explosion. Code: `BlastFallingHelicopter()` in Vehicle_Particles.cc.

## 6. What to check in the game

1. All 32 directions: no gap between the layers, the shadow in its place, wheels without a jump.
2. Engines on and off, take-off, landing beside a wall, over water, on a slope (refused).
3. Gun and missiles, from the ground and the air, at levels 0 and 1 (TAB), near and at the limit of the arc.
4. Enemies shoot at it, people walk beneath it, it is shot down over free ground, a house and water; the wreck.
5. Between sectors: through free and through enemy airspace, over enemies (towns, roads, wilderness), into a battle, over the map's edge, an empty tank, refuelling; with landing
   among enemies off: it waits above, flies on, and lands when the enemies are gone or the fuel is; with it on: every
   button of the box, ESC, the check box off and on again, a load while it waits, a sector where the battle goes on.
   ESC in a drop: right after choosing the place, on the way down, with some of them out.
   The camera in a drop: scroll away and back and zoom in every phase; no order is taken meanwhile.
6. Save and load on the ground, in the air, on the way between sectors.
7. Condition: 40 and take-off, a mechanic on the ground and while it hovers, landings among enemies, Waldo in Drassen. CTRL+H (cheats) hits what is
   under the cursor, a helicopter in the air too, also the selected one (`FlyingHelicopterAtCursor()`).
