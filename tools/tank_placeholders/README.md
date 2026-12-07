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
| `tnk3_tur.muzzle.json` | the machine gun's muzzle per turret frame, where its bullets start |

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

The flash files lie on the turret's canvas (same size and offset), N frames per
direction, direction after direction in the turret's order; the game shows each
frame for 60 ms (cannon) or 40 ms (machine gun) after a shot, over the turret. A
file left out means no flash. `tnk3_tur.muzzle.json` (`{"framesPerDirection": 1,
"muzzle": [[x, y], ...]}`, 32 points from the anchor, as `docs/bullet-muzzle-start-plan.md`)
moves the start of the machine gun's bullets to its muzzle when game.json
`bullet_from_muzzle` is 1.
