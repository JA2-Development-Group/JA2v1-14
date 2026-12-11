# Player's tank: classic graphics, a hull on two axes (plan)

> Since docs/four-tanks-plan.md stage 2 (2026-12-11) game.json `tank_layers`
> is gone: each tank's vehicles.json `"tank"` block says `"graphics":
> "layers"` or `"classic"`. Below, `tank_layers` true/false means that.

Status: decisions D1-D5 all A (2026-12-09); stages 1-3 implemented, waiting
for the game check. Branch: Additional_Animations. Builds on
[tank-classic-graphics-switch-plan.md](tank-classic-graphics-switch-plan.md)
(game.json `tank_layers` false).

## 1. Goal (the user's request, 2026-12-09)

The classic player's tank today uses only the `TANK_NE` set (`TNK2_ROT`,
`TNK2_SHT`, `TNK2_ROT.JSD`): its hull always lies on the screen's NE-SW axis,
so a route to the screen's NW or SE looks like the tank sliding sideways.
Wanted:

- hull on the NE-SW axis: the `TANK_NE` set (`TNK2_ROT`, `TNK2_SHT`,
  `TNK2_ROT.JSD`);
- hull on the NW-SE axis: the `TANK_NW` set (`TANK_ROT`, `TANK_SHT`,
  `TNK_SHT.JSD`);
- the tank drives only along these two axes, forwards or backwards, and
  switches its hull between them on its route (no sideways driving).

## 2. Findings

### 2.1 The two axes are the world's straight directions

JA2's world `NORTH` is the screen's up-right. So the screen's NE-SW axis is the
world's `NORTH`-`SOUTH`, the screen's NW-SE axis the world's `EAST`-`WEST`; the
diagonal world directions (`NORTHEAST` = screen right, `NORTHWEST` = screen up
...) are exactly the sideways moves. "Only along the two hull axes" = "only the
four straight world directions" - a rule a grid pathfinder can keep easily.

### 2.2 Pathfinding (`PathAI.cc`) can do it

- `FindBestPath()` tries 8 step directions per tile (`for (ubCnt ...)`), so
  skipping the 4 diagonal ones (odd `ubCnt`) for this tank is a one-line rule.
- Vehicles already have the multi-tile rules there: the footprint of the
  direction is checked on the next tile and on every direction passed while
  turning on the spot (`fContinuousTurnNeeded`, `OkayToAddStructureToWorld`),
  plus `VehicleFootprintTerrainOK()` (water, buildings). A route that needs a
  turn where the other axis' footprint does not fit is not taken.
- Without more, A* finds *a* shortest route in straight steps; many routes are
  equally short (every staircase from start to target), so it may switch the
  hull on every tile. A small extra cost for a step whose axis differs from the
  last step's axis makes it choose the route with the fewest turns (D2).
- A route to a diagonal target is longer: 5 tiles screen-up are 5 + 5 straight
  steps. AP and fuel follow the real route (as for any vehicle).

### 2.3 Pictures

- Both rotation files have 32 frames in the same order (frame `f` = 32
  direction `(f + 28) % 32`); in each the hull stays on its axis and the turret
  turns. So the frame keeps following `ubHiResDirection` (the turret, as today);
  only the file depends on the hull's axis.
- Both shot files have 8 directions, by `bDirection`, each with its own hull.
- New surfaces `TANKPL_READY_NW` (`tank_rot.sti`), `TANKPL_SHOOT_NW`
  (`tank_sht.sti`), `TANKPL_DIE_NW` (`tk_wrek.sti`, corpse `TANK1_DEAD`); the
  surface choice for `TANK_PLAYER` takes the hull's axis.
- The hull's axis is a new soldier field (`ubHullAxis`), changed only when the
  tank starts a step on the other axis. Turning to fire turns only the turret
  (the frame), never the hull. Save format changes: a new game (no save
  compatibility, project rule).

### 2.4 Footprint and the hull's centre - the one real problem

The two JSDs are off-centre and different:

| File | Tiles | Extent (x = world E, y = world S) | Centre |
|---|---|---|---|
| `TNK2_ROT.JSD` (NE hull) | 18 | x 0..2, y -2..3 | (1, 0.5) |
| `TNK_SHT.JSD` (NW hull) | 18 | x -3..2, y -1..1 | (-0.5, 0) |

Measured from the files (stage 1): both hull pictures are centred on the base
point (the hull pixels every frame shares: centroid -5,-2 for `TNK2_ROT`,
-8,+2 for `TANK_ROT`), so the pictures need no offset; only the north-south
footprint lies one tile east of its picture. Fix (D4 A): `TNKPL_NS.JSD`,
`TNK2_ROT.JSD` moved one tile west (x -1..1, y -2..3,
`tools/structure_jsd/shift_jsd.py --dx -1`); `TNK_SHT.JSD` (x -3..2, y -1..1)
stays. The two turn into each other by a quarter turn about the base tile, so
the hull switches in place without a jump.

### 2.5 What stays

Crew roles, cannon and machine gun, ammunition, Armament box, the enemy's
`TANK_NW` / `TANK_NE` tanks (their bodies and files are untouched), and the
layered system (`tank_layers` true).

## 3. Decisions (all A, 2026-12-09)

- **D1** the switch:
  - A (recommended): `tank_layers` false gives this two-axis tank (it replaces
    the one-axis classic tank);
  - B: a third mode, `"tank_mode": "layers" / "classic" / "two_axes"`.
- **D2** route shape:
  - A (recommended): the fewest hull switches (an extra cost per switch): an L
    or a few long legs;
  - B: any shortest route, a staircase like the user's picture 4 (a hull switch
    almost every tile).
- **D3** when the hull switches:
  - A (recommended): at once when the tank starts turning to the other axis,
    the turret then turns through its 32 frames to the new direction;
  - B: half-way through the turret's turn.
- **D4** centre and footprint:
  - A (recommended): centred footprints + per-axis pixel offset (2.4);
  - B: the original JSDs and pictures as they are (the tank jumps ~1.5 tiles
    when it switches).
- **D5** turret while driving:
  - A (recommended): faces the driving direction, forwards or backwards (as the
    classic tank now);
  - B: keeps pointing where it aimed (only along the axis would it look right;
    more code).

## 4. Stages

1. Surfaces + hull axis field + surface choice; per-axis offsets measured;
   new centred JSD; build + tests; game check: standing, turning on the spot.
2. Pathfinding: straight steps only for this tank, turn cost (D2), turning
   check with the other axis' footprint; game check: routes, narrow places,
   reverse driving.
3. Firing (shot file by axis), wreck by axis, docs.

## 5. Implementation

- Surfaces `TANKPL_READY_NW`, `TANKPL_SHOOT_NW`, `TANKPL_DIE_NW` (`tank_rot`,
  `tank_sht`, `tk_wrek`); `TankHullAxisSurface()` swaps `TANKPL_*` for them in
  `DetermineSoldierAnimationSurface()` when the hull lies east-west. Their
  structure is `TANK_NW`'s (`InternalGetAnimationStructureRef()`); the
  north-south hull's is `TNKPL_NS.JSD` when the file exists, else
  `TNK2_ROT.JSD`.
- `SOLDIERTYPE::ubHullAxis` (`TANK_HULL_NS` / `TANK_HULL_EW`), saved in the
  spare byte after `bCamo`. `EVENT_InternalSetSoldierDestination()` switches it
  to the axis of a straight step and reloads the surface and the structure
  (D3 A); the frame keeps following `ubHiResDirection`, so the turret then
  turns to the step's direction (D5 A).
- `FindBestPath()`: for `IsTwoAxisTank()` no diagonal steps, no turning sweep,
  each step checks the footprint of its axis on the tile it leaves and the tile
  it reaches; a step on the other axis costs `TANK_HULL_TURN_PATH_COST`
  (3 flat tiles) more (D2 A). `NewOKDestination()` accepts either axis'
  footprint, `NewOKDestinationAndDirection()` takes the direction's axis.
- The wreck: `TANKPL_DIE_NW` and corpse `TANK1_DEAD` for an east-west hull.
- Palette: the `TANK_*` files have their own palette (79 of 256 colours differ
  from `TNK2_*`; the shot flash's orange is black in the TNK2 palette), so a
  hull switch recreates the soldier's palettes (`CreateSoldierPalettes()`).
- Game data: `Data\Anims\STRUCTDATA\TNKPL_NS.JSD`.
