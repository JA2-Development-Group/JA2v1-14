# Structure (JSD) files

`make_tank_jsd.py` makes `TNK3_ROT.JSD`, the footprint of the player's tank, which
turns with its hull (docs/tank-rotating-hull-plan.md, stage 2). It reads the
original `TNK2_ROT.JSD` (from `Anims.slf`, `STRUCTDATA`) and writes 8 footprints,
one per world direction, in the order `OneCDirection()` reads them (NW, N, NE, E,
SE, S, SW, W):

- straight directions: the 18 tiles of the original, 3 across and 6 along (3 ahead
  of the base tile, 2 behind), shapes turned with the hull;
- diagonals: the same rectangle turned by 45 degrees (20 tiles).

```
python tools/structure_jsd/make_tank_jsd.py <...>/STRUCTDATA/TNK2_ROT.JSD TNK3_ROT.JSD --preview
```

`--preview` prints the 8 footprints (`B` base tile, `F` front). The result goes to
`Data\Anims\STRUCTDATA\TNK3_ROT.JSD`. The sizes (`FRONT`, `REAR`, `HALF_WIDTH`,
`MARGIN`) are constants at the top of the script, to be tuned in the game.

## shift_jsd.py

`shift_jsd.py` moves every tile of a structure file by whole tiles. It makes
`TNKPL_NS.JSD`, the north-south hull of the classic player's tank
(docs/tank-two-axis-driving-plan.md): `TNK2_ROT.JSD` moved one tile west, so its
3x6 footprint (x -1..1, y -2..3) is centred like `TNK_SHT.JSD`'s (the east-west
hull) and the two turn into each other about the base tile.

```
python tools/structure_jsd/shift_jsd.py <...>/STRUCTDATA/TNK2_ROT.JSD TNKPL_NS.JSD --dx -1 --preview
```

The result goes to `Data\Anims\STRUCTDATA\TNKPL_NS.JSD`; without it the game
uses `TNK2_ROT.JSD` itself.

## make_shape_jsd.py

`make_shape_jsd.py` makes a footprint by the vehicle's own shape instead of a
rectangle: `AH64.JSD`, the Apache with its wide nose, wings and thin tail
(docs/ah-64d-apache-pipeline-plan.md, stage B2). First
`tools/blender/vehicle_plan.py` measures the model from above in cells of a fifth
of a tile, then:

```
python tools/structure_jsd/make_shape_jsd.py PLAN.json <...>/STRUCTDATA/TNK2_ROT.JSD AH64.JSD --preview
```

A tile belongs to the vehicle when 30 % of it (`--share`) lies under the vehicle.
Where the vehicle's lowest point is less than 1.2 m (`--solid-under`) above the
ground the tile is solid down to the ground, under a higher part one shoots
through. The result goes to `Data\Anims\STRUCTDATA\AH64.JSD`; without it the game
uses the Eldorado's.
