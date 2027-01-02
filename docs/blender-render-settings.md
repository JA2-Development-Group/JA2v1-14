# Rendering game graphics in Blender

> Since docs/four-tanks-plan.md stage 2 (2026-12-11) game.json `tank_layers`
> is gone: each tank's vehicles.json `"tank"` block says `"graphics":
> "layers"` or `"classic"`. Below, `tank_layers` true/false means that.

Settings for rendering vehicles (hulls, turrets) and other objects in Blender
so that they fit the game's isometric world. The camera and scale apply to
everything that stands in the world; only the number and order of directions
differ from file to file.

## 1. The game's projection

- A ground tile is 40 x 20 px: the 2:1 projection.
- Screen position of a world point (world units, 10 per tile; z in pixels):
  `sx = 2 (x - y)`, `sy = (x + y) - z`. World x grows to the east (screen down
  and right), y to the south (screen down and left), so north is screen up and
  right.
- This is an orthographic camera **30 degrees above the ground**, turned
  **45 degrees** from the world's axes: a horizontal length seen across the
  screen is shown twice as long as the same length seen into the screen
  (sin 30 = 0.5), as measured on the barrel of the classic tank (`TNK2_ROT`).

## 2. Camera

| Setting | Value |
|---|---|
| Type | Orthographic |
| Rotation (XYZ Euler) | X = 60, Y = 0, Z = 45 degrees |
| Location | any point on the line through the world origin in the camera's view direction, e.g. (10, -10, 8.165) for a distance of 16.33 |
| Shift X / Y | 0 (the world origin stays in the image's middle) |
| Orthographic scale | render width in px / pixels per metre (below) |

With this camera Blender's +X is the game's east (screen down right) and +Y
the game's north (screen up right).

**Two coordinate systems.** The game's y (section 1) grows to the south; a
Blender scene is built with +Y to the north, as on a map seen from above.
They are not the same axis: **Blender (X, Y, Z) = game (x, -y, z)**, so every
"+Y" below is Blender's, the game's north. Check with the game's formula: a
step to the north is game (0, -1), `sx = 2 (0 - (-1)) = +2`,
`sy = (0 + (-1)) = -1`: up and right on the screen, where the camera above
shows Blender's +Y. Blender's rotation Z grows anticlockwise seen from above
(from north towards west), so turning the object clockwise on the screen means
a falling Z.

## 3. Scale

- 1 Blender unit = 1 m = the width of one tile, measured along the tile's side.
- In the game, at 100 %: **28.28 px per metre** horizontally across the
  screen (40 / sqrt 2), **24.5 px per metre of height** (28.28 x cos 30),
  14.14 px per metre into the screen. A 1.8 m figure is about 44 px tall.
- Render 4 times larger and let the tool scale down by 0.25: **113.14 px per
  metre**. Orthographic scale = render width / 113.14, e.g. **9.051** for
  1024 px.
- Every file of the same vehicle (hull, turret, recoil frames, ...) must use
  the same resolution and orthographic scale.
- The classic tank is drawn smaller than a real one (about 4.7 m from its
  middle to the muzzle); a new vehicle's size is a design choice, but all its
  layers share one scale.

## 4. Object, origin and directions

- World origin (0, 0, 0) = the vehicle's middle on the ground. The hull is
  modelled around it, standing on z = 0. The turret stays where it sits on the
  hull and turns about its own vertical axis (its origin on that axis).
- Model the vehicle with its front (the barrel) along Blender's **+Y** (the
  game's north, game -y; see section 2).
- Keep the camera and the lights still and turn the object: **32 directions,
  frame k (0-31): rotation Z = 45 - k x 11.25 degrees**.
  - frame 0: barrel straight up on the screen, game north-west (Z = 45)
  - frame 4: up right, game north (Z = 0)
  - frame 8: straight right, game north-east (Z = -45)
  - frame 12: down right, game east (Z = -90)
  - frame 16: straight down, game south-east (Z = -135)
  - frame 24: straight left, game south-west (Z = -225)
  Check with the formula: game north-east is (1, -1), `sx = 2 (1 + 1) = 4`,
  `sy = 0`: straight right, frame 8.
- Save the frames in that order. Frame 0 = first file.
- The hull (ubHiResDirection) and the turret (ubTurretDirection) use the same
  32 directions.
- Characters and other 8-direction files use a different order of their own:
  check the file type before rendering one.

## 5. Light

- Lights belong to the world, not to the turning object. Otherwise the shading
  turns with the vehicle.
- Use one light setup for every layer of a vehicle and for every vehicle, so
  that they match each other.
- Render no ground shadow: the game computes the vehicle's shadow
  (docs/vehicle-code-shadow-plan.md).

## 6. Render output

| Setting | Value |
|---|---|
| Film | Transparent |
| Colour management, View Transform | **Standard** (Filmic / AgX make the colours dull and dark) |
| Look | None |
| Output | PNG, RGBA, 8 bit |
| Resolution | 1024 x 1024 (4 x the game size), 100 % |
| Motion blur, depth of field | off |
| Every frame | the same canvas and camera, never cropped by hand |

The tools (`tools/tank_placeholders/turret_from_views.py`) cut the alpha at
128, scale down and place the frames on the game's anchor.

## 7. Check before use

- The barrel's end must lie on an ellipse twice as wide as high around the
  axis: barrel straight up/down is half as long on the screen as barrel
  straight left/right (ratio 0.50).
- Barrel straight up in frame 0, with no sideways offset.
- The axis is on the same pixel in every frame.

## 8. The tools: render and pack a tank

`tools/blender/render_tank_32.py` sets all of the above in Blender (run in the
background, the .blend files are only read) and renders the hull and the
turret in 32 directions; `tools/blender/pack_frames.py` makes the game's files
from the frames.

```
blender -b Tank_Hull.blend -P tools/blender/render_tank_32.py -- --turret Tank_Turret.blend --out RENDER_DIR
python tools/blender/pack_frames.py RENDER_DIR OUT_DIR --palette TNK2_ROT.STI --sti <Data>/Anims/VEHICLES/tnk3_tur.sti --preview preview.png
python tools/tank_placeholders/turret_flashes.py OUT_DIR/tnk3_tur.sti OUT_DIR --preview flashes.png
```

`--palette TNK2_ROT.STI` makes the PNGs palettised in the classic tank's
palette: each rendered shade becomes the colour the original uses at the same
place of its brightness distribution, so the tank has the original's olive
browns and the game shades it at night and in light like everything else (a
full colour PNG keeps its colours at night). Without it the PNGs are full
colour.

`--sti` also writes `tnk3_tur.sti`: the turret in the palette of the given
STI, the game's fallback and the input of `turret_flashes.py`, which writes the
cannon's and the machine gun's flashes (`tnk3_tur_fla.sti`, `tnk3_tur_mgf.sti`)
at the new barrel's end and `tnk3_tur.muzzle.json`. All of them go to
`Data/Anims/VEHICLES`; the game shows the layered tank with game.json
`"tank_layers": true` (since 2026-12-10, the Blender tank).

- `RENDER_DIR`: `hull_00.png` ... `hull_31.png` (the hull alone),
  `turret_00.png` ... `turret_31.png` (the turret alone, its axis on the
  world's origin at the height where it sits on the hull), 1280 x 1280 at 4 x
  the game's size, and `render.json` (scale, turret offsets).
- `OUT_DIR`: `tnk3_rot.png` + `.png.json` (hull), `tnk3_tur.png` + `.png.json`
  (turret) and `tnk3_tur.offsets.json`: the turret ring's place on the hull per
  hull frame, in game pixels. Frames are scaled to the game's size, their alpha
  cut at 128 and cropped, each with its offset from the anchor (the vehicle's
  middle on the ground).
- Size: `--muzzle-reach 4.7` (metres from the vehicle's middle to the muzzle,
  the turret forward) scales the model like the classic tank; the barrel's
  smoke trail starts there too (`TANK_MUZZLE_REACH`).
- The model's own values are in `MODELS` at the top of the script (`--model`,
  default `parts`), measured in
  `Tank_Hull.blend` / `Tank_Turret.blend` (2026-12-10): both meshes are
  normalised to about 1.9 units; the hull's front and the barrel point along -X;
  the hull's turret ring has its middle at (0.087, 0.001), its rim's top at
  z 0.256 and an outer radius of about 0.30; the turret's axis is the middle of
  its bottom ring (0.4775, 0.0012), radius 0.328, so the turret is scaled by
  0.30 / 0.328 to the hull. The barrel lies 0.056 units beside the turret's
  axis (as modelled): its line is parallel to the direction, so the muzzle is
  about 2 degrees beside the axis's line in every frame.
- `--model entire` (2026-12-10): `entire_tank.blend`, one model cut in two in
  the same coordinates (`tank_hull_from_entire.blend`,
  `tank_turret_from_entire.blend`: the turret is everything above z 0.045
  within |y| < 0.30, in front of x -0.23 only the barrel). The turret's axis
  is the middle of the empty circle in the hull's deck, (0.1612, -0.0020),
  r 0.230; the turret keeps its own height and size; the vehicle's middle is
  the hull's bounding box middle (0.1725, 0); 4.18 metres per unit.
- `--model realistic` (2026-12-11): `tank_realistic.blend` (a T-55 like
  tank, one mesh of 2.9 M vertices) cut the same way by
  `E:/ToBeMerged/Animations/VEHICLES/tank_realistic/split_script_used.py`: the
  turret is every face above the deck (z 0.012) within 0.42 of its axis and in
  front of x 0.47, in front of x -0.2 only the gun; a small deck plate in front
  of the turret stays on the hull. The deck's hole is egg-shaped; the axis is
  the middle of its rear arc (0.172, 0), r 0.278; the hull's middle (0.2224,
  0); the roof anti-aircraft gun's muzzle (-0.074, 0.106, 0.254); 4.00 metres
  per unit.
- `pack_frames.py --scale 2` packs the frames at twice the game's size (the
  render is 4 times, so 2 x supersampled): `<turret>.offsets.json` is scaled
  with them and `render_scaled.json` holds the roof gun's muzzle points at that
  size for `turret_flashes.py --mg-points`. The game's z-strips allow frames up
  to 600 pixels wide (32 strips of 20, `VObject.h`), since the realistic tank
  at twice the size (hull frames up to 355 pixels).
- The realistic tank's size: 1.5 times the game's (`--scale 3/2`,
  game-verified 2026-12-11; 2 times was tried first), then **1.3 times**
  (`--scale 13/10`, 2026-12-12, user: 1.5 was too big next to the mercs and
  the surroundings; 1.4 tried, 1.3 chosen; the classic tank stays as it
  is). The pictures, flashes (`--flash-scale 13/10`) and shadows
  (`pack_shadows.py --scale 13/10`) repacked from the same renders into
  `tank_realistic/game_files_x1_3_colour` (widest turret frame 208,
  `muzzle_reach` 61; 1.4 in `game_files_x1_4_colour`); the footprint
  `TNK3_ROT.JSD` now 9 x 3 (27 tiles, `--half-width 1`; the hull is about
  7.5 x 3.7 tiles). Backups: 1.5 times in
  `E:/JA2_Release1/backup_tank_t55_x1_5_before_x1_4_2026-12-12`, the 9 x 5
  footprint in `E:/JA2_Release1/backup_tank_t55_9x5_footprint_2026-12-12`.
  Everything around it follows the size:
  - `pack_frames.py` with a scale other than 1 writes `"muzzle_reach"` (47 x
    the scale, 70) into `<turret>.offsets.json`: the barrel's end from the
    tank's middle in world units, where the shell's smoke trail starts (the
    game's `TANK_MUZZLE_REACH`, 47, without it);
  - `turret_flashes.py --flash-scale 3/2` makes the classic cannon flash
    (`--flash-from TNK2_SHT.STI`) 1.5 times bigger, grown from its pixel
    nearest to the gun; the roof machine gun's flash keeps a merc's size;
  - the footprint `TNK3_ROT.JSD` was 9 tiles long and 5 wide (45 tiles) at 1.5 times, now 9 x 3 (`--half-width 1`):
    `tools/structure_jsd/make_vehicle_jsd.py TNK2_ROT.JSD TNK3_ROT.JSD --front
    4 --rear 4 --half-width 2` (the classic tank's is 6 x 3, made by
    `make_tank_jsd.py`). Only the layered tank uses it: the classic one
    (`tank_layers` false) keeps `TNKPL_NS.JSD` and `TNK2_ROT.JSD`.
- The realistic tank's colours (2026-12-11): not the palette of `TNK2_ROT`
  (it maps by brightness alone, so the model's green came out brown) but one
  palette of the frames' own colours for the hull and the turret, matched to
  a photo of the tank (`E:/ToBeMerged/Animations/VEHICLES/tank_realistic/colour_reference.webp`,
  each channel's mean and spread, then the saturation 1.6, chosen of 1.0 /
  1.3 / 1.6):
  `pack_frames.py RENDER OUT --own-palette ja2 --match-colours colour_reference.webp --saturation 1.6 --sti <ref tnk3_tur.sti> --scale 3/2`;
  the flashes as above (they keep the shot's and the aim file's palettes).
  Then a quarter darker (`--brightness 0.75`: the palette's colours times
  0.75, the same pixels), 2026-12-11. Since game.json `tank_brightness`
  (docs/tank-night-darkening.md, section 3) the pictures in the game are the
  undarkened ones (`--brightness` 1) and the game darkens them (day 0.75).
- **The realistic tank's running gear** (2026-12-23, as the T-90's, the Paladin's and the
  Msta's; work files `E:/ToBeMerged/Animations/VEHICLES/tank_realistic/b3*`):
  - `b3_fit.py`: the wheels' centres fitted on both sides, which agree to 0.001 unit;
    `b3_running_gear.py` cuts the wheels and the tracks out of the hull and sets one clean
    wheel of the model on every axle, a sprocket (13 teeth) and an idler (10 spokes) made of
    equal sectors, and a new track; its upper run lies on the wheels as the model's does and
    is seen under the fender;
  - the road wheel has five arms, so no quarter of a turn closes (as the howitzers' does):
    one cycle is **a whole turn, 16 phases** = 18 of the 84 track links (130 mm each, the
    real one 137). The track moves 0.5846 unit in a cycle, a wheel's rim 0.5831: 0.3% apart.
    vehicles.json `"trackLink": 2.33`;
  - `b3_phase_check.py`: no wheel's centre moves over the phases;
  - the marks: dust on one side of each wheel, three dusty stretches of the track a cycle
    (LIGHT 0.5, DARK 0.3, TRACK 0.3), the dust darker and more olive than the howitzers',
    the track's brown measured on the tank's earlier pictures (BASE 1.2);
  - `render_tank_32.py --model realistic --gear 16` on `b3/t55_gear.blend`, then
    `pack_gear.py b3/render OUT --hull tnk3_rot --palette-from <installed tnk3_rot.png>
    --match-colours colour_reference.webp --frames-from render --saturation 1.6 --scale 13/10`:
    `tnk3_rot` (the hull without its running gear) and `tnk3_rot_trk`, in the palette the
    turret, its flashes and its recoil already have, so those files stay.
- Another model: measure these values again (the hull ring's middle and rim
  height, the turret's bottom ring, the barrel's end) and add them to `MODELS`.

- Steering front wheels (the M923A2): `--steer=-30,...,30` with `--gear` renders the wheels on `kingpin_*` as their own layer
  `<hull>_str` (docs/m923a2-pipeline-plan.md, section 11).

## 9. A roof turret alone (the Hummer)

`tools/blender/render_turret_32.py` renders one turret model in 32 directions
with the same camera, scale and light. Its axis is found in the model: the
middle of a circle fitted to its lowest vertices (the bottom ring); the turret
turns about it, its lowest point on z = 0, so the ring's middle lies on the
anchor in every frame. The turret's place on the vehicle per hull frame stays
the existing `<turret>.offsets.json` (measured from the classic hull frames).

```
blender -b turret_hummer_blender.blend -P tools/blender/render_turret_32.py -- --out RENDER_DIR [--metres-per-unit 1.1] [--front -X]
python tools/blender/pack_frames.py RENDER_DIR OUT_DIR --hull "" --turret hummer2_tur --palette HUMMER2.STI --sti <Data>/Anims/VEHICLES/hummer2_tur.sti --preview preview.png
python tools/tank_placeholders/turret_flashes.py OUT_DIR/hummer2_tur.sti OUT_DIR --mg-at-end
```

- `turret_hummer_blender.blend` (2026-12-10): one mesh normalised to 1.9
  units, the gun along -X and on the axis; the bottom ring's middle at
  (0.259, 0.008), radius 0.538. `--metres-per-unit 1.1` makes the shield
  1.46 m wide (the classic Hummer sprite is drawn at the real size, 4.6 m).
- `--hull ""` packs the turret alone; `--palette HUMMER2.STI` gives it the
  classic Hummer's colours and the game's shading at night.
- The machine gun in blacks: `render_turret_32.py --mask-part 2` also renders
  `mask_00.png` ... `mask_31.png`, the model's 2nd largest loose part (the gun
  with its mount and ammunition box; 1 the shield, 3 the ring) white and the
  rest holding it out where it stands in front; `pack_frames.py --black-mask`
  then puts the masked pixels on 12 greys from 14 to 72 (their rendered
  brightness spread over them); `--black-range LO,HI` sets the greys, e.g.
  `40,122` for middle greys. With `--palette` each grey becomes the nearest
  grey colour the palette already has (max - min <= 10): the game draws a
  turret layer with the hull's shade tables, so colours written into other
  palette slots would show as the hull palette's colours there (HUMMER2.STI
  has greys of about 35-120 only, and black in its unused slots).
- Files for `Data/Anims/VEHICLES`: `hummer2_tur.png` + `.png.json`,
  `hummer2_tur.sti` (fallback, flash tool input), `hummer2_tur_mgf.sti` and
  `hummer2_tur.muzzle.json` (the flash and the muzzle at the gun's end).

## 10. A vehicle of one layer (the chopper)

A vehicle without a turret (e.g. the chopper motorbike with its rider,
`K:\JA2v1-14_Data\VEHICLES\chopper\chopper_male.blend`) is rendered by
`tools/blender/render_vehicle_32.py` with the same camera, light, output and
frame order as the tank:

```
blender -b chopper_male.blend -P tools/blender/render_vehicle_32.py -- \
    --out OUT_DIR --length 2.4 [--front -X]
python tools/blender/pack_frames.py OUT_DIR GAME_DIR --hull chopper_m_rot --turret '' \
    [--palette ORIGINAL.STI] [--preview PNG]
```

- All visible meshes are the vehicle; its origin is the middle of their
  bounding box, on the ground.
- `--length` is the real length in metres along the front axis; the model is
  scaled to it (the chopper: 2.4 m, the rider then 1.6 m tall seated, about
  50 px in the game, as a merc).
- `--front` is the axis the model's front points along (the chopper: -X).
- `pack_frames.py --turret ''` packs the hull frames alone; without
  `--palette` they stay in full colour (the game can't shade them by night).

## 11. The shadow of a layered tank

The game draws the shadow of a vehicle made in Blender from pictures
rendered for it (docs/vehicle-code-shadow-plan.md, S1 D): the colour frames
carry no shadow (section 5).

```
blender -b HULL.blend -P tools/blender/render_tank_32.py -- --turret TURRET.blend --out SHADOW_DIR --model realistic --shadow
python tools/blender/pack_shadows.py SHADOW_DIR OUT_DIR --scale 3/2 --preview preview.png --game-dir <Data>/Anims/VEHICLES --classic K:/JA2v1-14_Data/UNSLF/Anims/VEHICLES/TNK2_ROT.STI
```

- `--flat-shadow` with `--shadow`: no Cycles, the parts flattened onto the ground
  along the light; the same outline, much faster for heavy models (the 2S19).
- `--shadow`: Cycles, a shadow-catcher ground, the hull (then the turret)
  invisible to the camera but casting its shadow, no world light, a hard sun
  (angle 0). Writes `hull_shd_KK.png` and `turret_shd_KK.png`, the same
  size and anchor as the colour frames; the alpha is the shadow. About 15
  minutes for the realistic T-55's 64 frames.
- The sun: `--shadow-vector SX,SY`, the screen pixels a shadow moves per
  metre of height at the game's size. Default `-9,1` (chosen by the user
  2026-12-11, variant A): measured on the mercs' shadows (`S_R_STD.STI`, a
  1.6 m merc's head's shadow about 15 px left, 2 px down); the classic
  tank's barrel shadows agree. `-18,2` (twice as long) was tried.
- The turret's shadow is rendered with the turret over the origin, as its
  colour frames, and is drawn at the turret's offset
  (`<turret>.offsets.json`): over flat ground in parallel light a shadow
  moves with the ground point under the turret, so it needs no offsets of
  its own.
- `pack_shadows.py` writes `<hull>_shd.png` and `<turret>_shd.png` (+
  `.png.json`): cut at half alpha, palette index 254 (the game's shadow
  index) where the shadow is; the same `--scale` as the colour pictures.
  `--preview` draws the installed colour pictures over the shadows (turret
  straight and turned), `--classic` the classic tank beside them.
- Copy both files next to the vehicle's pictures in `Data/Anims/VEHICLES`:
  the game finds them by name (game.json `vehicle_code_shadow` true), joins
  the hull's and the turret's shadows (the turret's at its offset on the
  hull) and darkens the ground with them before the hull is drawn
  (docs/vehicle-code-shadow-plan.md stages 2-3). A hull without them is
  drawn without a shadow.
- In the game now: the T-55 (tnk3_rot_shd, tnk3_tur_shd) and the M1A2,
  tank 3 (tnk4_*_shd, docs/m1a2-abrams-pipeline-plan.md). Tank 4 gets its
  own with its art (a T-90, model not ready yet).
