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
