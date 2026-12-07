# Tank placeholders

`make_tank_placeholders.py` draws the placeholder graphics of the player's tank drawn
as two layers (docs/tank-hull-and-turret-layers-plan.md, stage 1), so the code
stages can be tested before the final art exists:

| File | Contents |
|---|---|
| `tnk3_rot.sti` | the hull without a turret: a box 6 tiles long and 3 wide, red strip at the front |
| `tnk3_tur.sti` | the turret with its barrel, at the height of the hull's top |
| `tnk3_tur.offsets.json` | the turret's offset per hull frame, all `[0, 0]` |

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
