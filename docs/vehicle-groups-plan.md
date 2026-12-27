# Groups: boarding a vehicle together, driving several vehicles together

Tactical screen, real time only (as every group order of the mercs). Code:
`src/game/Tactical/Group_Orders.cc`. Nothing of it is saved, so the savegames do not change.

## 1. A group gets into a vehicle

- A single merc boards as before: the steering wheel over an empty vehicle, `CTRL` held over one with people in it.
- **`CTRL` no longer ends the group selection** (`HANDCURSOR_MODE` in `Handle_UI.cc`).
- With two or more mercs selected, a click on the vehicle with that cursor sends all of them (`OrderGroupToBoard()`):
  each gets a free tile of its own beside the vehicle, the others wait near it. They get in one after another, the
  nearest first, one each quarter of a second.
- **When the last seat is taken** the rest stays outside where it is, and a message says how many.
- One whom the others block waits for his turn. One who gets no nearer for 25 seconds gives up ("no path"), after
  8 seconds if he found no way to begin with. When the vehicle drives off, they go after it once it stops.
- **Getting in changes nobody else's selection** (`LeaveSelectionForVehicle()` in `Vehicles.cc`, for one merc, for a
  group and for the assignment menu). Whoever gets in leaves the selection, the others of the group stay selected and
  can be given orders. The vehicle is selected only when the one who got in was the last or the only one selected.
- Not taken along: mercs on a roof, collapsed ones, the robot without its controller.

An empty vehicle belongs to nobody. When the first person gets in, it changes sides, and `ChangeSoldierTeam()` makes a new
soldier of it. Whoever keeps an order for a vehicle must keep its number (`bVehicleID`), not the pointer.

## 2. Several vehicles selected together

- **Selecting:** the rubber band and `ALT` + click, as with mercs. A vehicle joins when it can be driven here and has
  a crew; helicopters too. Mercs and vehicles may be in one group. The key `=` still selects the squad's mercs only.
- **The order:** a click on the ground (`OrderVehicleGroupToMove()`). The group stays selected afterwards.
- **A place of its own for each** (`FindPlace()`): the nearest one to the click, up to 24 tiles, in the order of the way
  from it, so that a place behind a wall comes last. The vehicle's own footprint must fit, first with room to turn, then
  as it arrives; no water, no roof, and there must be a way for a vehicle of its size. The nearest vehicle chooses first.
- **Helicopters in the air** hover at least 9 tiles from one another.
- **In a mixed group** the 3 x 3 tiles at the click stay free for the mercs.
- **A vehicle that cannot drive** (no driver, no fuel, damaged, a helicopter on the ground) says why; the others go.
- **When one stands in another's way** it tries again every 0.7 seconds, looks for another place after 5 seconds and
  gives up after 25 ("no path").
- **An order ends** with a new one, with the stop key (`ESC`), on spotting an enemy, at the start of a combat and on leaving the
  sector. In turn-based combat every vehicle is driven alone, as before.

## 3. Vehicles that drive at once

Until now a vehicle's way went around those that stood there when the way was found. Two on the move could end up in
one another. `VehicleInItsWay()` in `Soldier_Tile.cc` looks before each tile, with the whole footprint of both, at where
the player's other vehicles are and at the tile they are about to enter. It waits for one that drives, and finds a way
around one that stands. While a vehicle turns, it has no structure in the world: `VehicleFootprintNow()` gives the
footprint then too.

A turn on the spot is not checked, as it never was against walls: a corner may then reach over 1 to 3 tiles of a vehicle
right beside it, mostly for a fraction of a second.

`ESC` stops helicopters in the air too. `StopSoldier()` took them for standing, because they fly in the stationary state.

## 4. Checked

By a test inside the game that used the mouse and the keys, not kept in the sources (A9):

| | Result |
|---|---|
| 8 mercs, M923A2 (20 seats); 18 mercs, Ural-4320 (30 seats) | all aboard |
| 8 mercs, Jeep (6 seats); 12 mercs, Mi-24V (8); 4 mercs, AH-64D (2) | full, the rest outside |
| One merc alone with `CTRL` | as before, only he gets in |
| Another merc selected and stopped while the group boards | he stays selected, the others get in |
| Six wheeled and tracked vehicles, five tanks, two helicopters in the air, a group with mercs | each at a place of its own |
| `ESC` on the way | all stop and stay there |

Not covered by the test: a combat that begins while a group is on its way.
