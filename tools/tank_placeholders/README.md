# Tank placeholders

`make_tank_placeholders.py` draws the placeholder graphics of the player's tank drawn
as two layers (docs/tank-hull-and-turret-layers-plan.md, stage 1), so the code
stages can be tested before the final art exists:

| File | Contents |
|---|---|
| `tnk3_rot.sti` | the hull without a turret: a box 6 tiles long and 3 wide, red strip at the front |
| `tnk3_tur.sti` | the turret with its barrel, at the height of the hull's top |
| `tnk3_tur.offsets.json` | the turret's offset per hull frame, all `[0, 0]` |
| `tnk3_tur_fla.sti` | the cannon's muzzle flash at the barrel's end, 32 x 4 frames (stage 5) |
| `tnk3_tur_mgf.sti` | the machine gun's flash at the turret's front right, 32 x 2 frames |
| `tnk3_tur_rcl.sti` | the turret with the barrel recoiling, 32 x 4 frames (`turret_recoil.py`, docs/tank-recoil-plan.md) |
| `tnk3_tur.muzzle.json` | the machine gun's muzzle per turret frame, where its bullets start |

A full colour `tnk3_tur_fla.png` / `tnk3_tur_mgf.png` next to the STI replaces
it: 32 directions x any number of frames, each frame may be cropped to the
flash with its own offset, and `frameDuration` / `duration` in its `png.json`
set the tempo (docs/tank-flash-frame-durations-plan.md).

```
python tools/tank_placeholders/make_tank_placeholders.py <...>/Anims/VEHICLES/TNK2_ROT.STI OUT_DIR
```

The files go to `Data\Anims\VEHICLES`. Both STIs have the palette and frame data of
`TNK2_ROT.STI`, 32 frames on the same 240x160 canvas (frame offset -120, -90). Frame
`f` shows half direction `(f + 28) % 32`: frame 0 north-west (up the screen), then
clockwise in 11.25 degree steps. The point of rotation is the anchor of the soldier
(6 px to its left, as in the Hummer's frames); the hull reaches 3 tiles ahead of it
and 2 behind, as its footprint `TNK3_ROT.JSD` (`tools/structure_jsd`).

The final art replaces the two STIs (or PNGs next to them, `docs/png-images.md`)
under the same names; `tnk3_tur.offsets.json` then holds the turret's place on each
hull frame, `[x, y]` in screen pixels, if the turret ring isn't on the point of
rotation.

## The turret cut out of the original tanks

`extract_turret.py` cuts the turret (with the barrel's shadow on the ground) out of
an original tank file whose hull stands still while the turret turns, `TANK_ROT.STI`
or `TNK2_ROT.STI`: a pixel with the value it has in most of the 32 frames is the
hull, what differs is the turret; holes are filled, strands of the hull cut off
and the barrel kept.

```
python tools/tank_placeholders/extract_turret.py <...>/VEHICLES/TNK2_ROT.STI tnk3_tur.sti --preview preview.png
```

The frames keep the source's order (frame 0 the barrel up the screen, then
clockwise, as the turret file wants), palette and anchor, on one canvas (TNK2:
300x200, offset -159, -105). `--shift DX DY` moves the turret; `--open` and
`--core-max` tune the cut.

`--hull HULL.STI` also writes the hull alone (one frame): each pixel's most common
value over the frames the turret doesn't cover it, the part under the turret
filled from around.

## A trial hull in 32 directions

`hull_3d.py` turns that one hull picture into 32 directions: the hull is taken as
a box (measured off the picture, `BOX`), the picture projected onto it as a
texture (top, east side, south end; the hidden side and end mirrored), the box
turned around the anchor and drawn per pixel in the game's projection, with its
shadow in a fixed light. An approximation for testing, not final art: slopes and
details flatten, the front end shows the rear's texture.

```
python tools/tank_placeholders/extract_turret.py <...>/TNK2_ROT.STI turret.sti --hull hull.sti
python tools/tank_placeholders/hull_3d.py hull.sti <...>/TNK2_ROT.STI tnk3_rot.sti --preview preview.png
```

## Flashes

For a finished turret (e.g. the one cut out above) `turret_flashes.py` makes the
flashes and the machine gun's muzzle points from the turret itself: the barrel's
end is the turret pixel farthest in the frame's direction, the machine gun a bit
right of the barrel near the turret.

```
python tools/tank_placeholders/turret_flashes.py <...>/VEHICLES/tnk3_tur.sti OUT_DIR --preview preview.png
```

The flash files lie on the turret's canvas (same size and offset), N frames per
direction, direction after direction in the turret's order; the game shows each
frame for 60 ms (cannon) or 40 ms (machine gun) after a shot, over the turret. A
file left out means no flash. `tnk3_tur.muzzle.json` (`{"framesPerDirection": 1,
"muzzle": [[x, y], ...]}`, 32 points from the anchor, as `docs/bullet-muzzle-start-plan.md`)
moves the start of the machine gun's bullets to its muzzle when game.json
`bullet_from_muzzle` is 1.

### The classic tank's flashes (`--hull`)

The classic tank (game.json `tank_layers` false) has no turret layer: its
`TNK2_ROT.STI` / `TANK_ROT.STI` are whole tanks whose hull stays while the
turret turns from frame to frame. `--hull` puts their cropped frames on one
canvas and takes as the turret only what differs from the frames' common
picture, so the barrel's end is found as above
(`docs/tank-firing-while-moving-plan.md`, K2):

```
python tools/tank_placeholders/turret_flashes.py tnk2_rot.sti OUT_DIR --hull --preview tnk2.png
python tools/tank_placeholders/turret_flashes.py tank_rot.sti OUT_DIR --hull --preview tank.png
```

`tnk2_rot_fla.sti` and `tank_rot_fla.sti` (each in its file's palette) go to
`Data/Anims/VEHICLES`; the game draws them over the classic tank after a
shot, the frame by its turret's direction. The `_mgf.sti` files written too
are left out: the classic tank's machine gun has no flash.

The cannon's flash made this way is the tool's own (an ellipse, as for the
layered turret). The classic tank's own fire comes with `--flash-from`, the
shot file of the same hull: its flash frames (0-5 of each of 8 directions, as
`TANK_SHOOT` shows them, the
pixels that differ from frame 7, the hull lit by the flash left out) are put at
the barrel's end of every one of the 32 frames, in the shape of the nearest
direction; the game shows them at the `TANK_SHOOT` tempo (200 ms times
game.json `game_durations_multiplier`, 80 ms with 0.4). Every
flash frame is cropped to its pixels (the game takes a layer frame at most 280
pixels wide):

```
python tools/tank_placeholders/turret_flashes.py tnk2_rot.sti OUT_DIR --hull --flash-from tnk2_sht.sti --preview tnk2.png
python tools/tank_placeholders/turret_flashes.py tank_rot.sti OUT_DIR --hull --flash-from tank_sht.sti --preview tank.png
```

## Barrel recoil frames

`turret_recoil.py` makes trial recoil frames from a finished turret: the
barrel (found from its end, as the flashes' muzzle) moved back by 4, 3, 2 and
1 px, 32 x 4 frames on the turret's canvas, written as `<name>_rcl.sti`. The
game draws them instead of the turret after a cannon shot, 40 ms each (or
the durations of a `<name>_rcl.png` next to it), then the turret again.

```
python tools/tank_placeholders/turret_recoil.py <...>/VEHICLES/tnk3_tur.sti OUT_DIR --preview preview.png
```

## Hummer roof turret

`hummer_turret.py` makes a trial roof turret for the Hummer
(docs/hummer-turret-plan.md): `hummer2_tur.sti` (a ring with a shield and a
machine gun, 32 frames, the ring's middle on the anchor) and
`hummer2_tur.offsets.json` (the roof's middle per hull frame, measured from
the hull's highest pixels). `turret_flashes.py --mg-at-end` then makes its
flash and muzzle points: the gun is the barrel, so the flash and the bullets'
start sit 2 px past the barrel's end, and no cannon flash is written.

```
python tools/tank_placeholders/hummer_turret.py <...>/VEHICLES/HUMMER2.STI OUT_DIR --preview preview.png
python tools/tank_placeholders/turret_flashes.py OUT_DIR/hummer2_tur.sti OUT_DIR --mg-at-end --preview preview.png
```

The files the game reads, in `Data\Anims\VEHICLES` (the Hummer's hull stays
`HUMMER2.STI`, its 32 frames unchanged):

| File | Contents | Without it |
|---|---|---|
| `hummer2_tur.sti` | the turret, 32 frames on one canvas, frame `f` = half direction `(f + 28) % 32` as the tank's turret, the ring's middle on the anchor | no turret: the Hummer is the original car, unarmed |
| `hummer2_tur.offsets.json` | `{"offsets": [[x, y], ...]}`, 32 points: where the turret's anchor goes on each hull frame, screen pixels from the hull's anchor | the turret on the hull's anchor |
| `hummer2_tur_mgf.sti` | the gun's flash, 32 directions x N frames on the turret's canvas (40 ms each) | no flash |
| `hummer2_tur.muzzle.json` | `{"framesPerDirection": 1, "muzzle": [[x, y], ...]}`, the barrel's end per turret frame, from the turret's anchor | bullets start from the Hummer's middle |

Own art: replace these under the same names. A full colour PNG next to the
STI (`hummer2_tur.png`, `hummer2_tur_mgf.png`, `docs/png-images.md`) is taken
instead of it; a PNG flash may crop each frame and set its tempo in its
`png.json` (docs/tank-flash-frame-durations-plan.md). After a new turret
picture run `turret_flashes.py --mg-at-end` on it again (or draw the flash
and write the muzzle points by hand), and measure the offsets on the new
hull if the hull changes too.

## A turret from rendered views

`turret_from_views.py` makes the game's turret from the user's own pictures:
`1.png` ... `8.png` (or 32) in a folder, clockwise, `1.png` with the barrel
towards the game's north (up and right on the screen). It writes
`<name>.png` with `<name>.png.json` (32 frames, each view standing for 4 of
them with 8 views), which the game loads instead of `<name>.sti`. Each view
is scaled (`--scale`, `--view-scale K=F` for one view drawn at another
size), its alpha cut at 128, and placed so that its ring's middle (the body
without barrel and rails, a quarter of its width above its bottom) is the
reference turret's in every frame. `--sti` also writes the frames in the
reference's palette as `<name>.sti`, only for `turret_flashes.py` /
`turret_recoil.py` to find the barrel; the game draws the PNG.

```
python tools/tank_placeholders/turret_from_views.py "<...>/Tank Turret" <...>/VEHICLES/tnk3_tur.sti OUT_DIR --scale 0.7 --view-scale 2=1.53 --sti --preview frames.png
python tools/tank_placeholders/turret_flashes.py OUT_DIR/tnk3_tur.sti OUT_DIR/fx --preview preview.png
```

Copy `tnk3_tur.png`, `tnk3_tur.png.json` and from `fx` the flashes and
`tnk3_tur.muzzle.json` to `Data\Anims\VEHICLES`; leave the STI there (the
PNG wins while `image_png_override` is on). Old `tnk3_tur_rcl.sti` and
`tnk3_tur_fla.png` belong to the old turret: move them away or remake them.

The views may also come as one sheet: `--grid 8x4` reads the PNG given as
the views as 8 x 4 cells (32 views), `--grid-first F` names the turret frame
of its first cell (default 4: the barrel towards the game's north; 0 up, 16
down, clockwise) and `--grid-ccw` says that the sheet turns anticlockwise
from cell to cell. `--pivot same` (the default for a sheet: a fixed camera
keeps the turret's axis in place) takes the same point of every cell, the
median of their ring middles; `--pivot each` measures it in each picture, as
for single views.
