# The PNG format and PNG animations in the game

How the game reads PNG files, what the file next to them (`name.png.json`) says,
and how still sheets of frames become animations: characters, explosions,
smoke, muzzle flashes, running gear, rotors, whole take-off films. Checked
against the code and the installed game data on 2026-12-31.

[png-images.md](png-images.md) is the shorter guide for preparing a single
replacement image, with the lists of files that may be full colour. This
document describes the whole mechanism.

## 1. In short

- A PNG is always a **still sheet**. All frames of an animation lie side by side
  in one ordinary PNG. Animated PNG (APNG) is not supported: only its first
  picture would be read.
- A second file, **`name.png.json`**, says where each frame lies, where it is
  drawn (its offset), how many frames one direction has and, optionally, how
  long each frame lasts.
- `name.png` next to `name.sti` or `name.pcx` **replaces** it, without any change
  in code or data. If the PNG can't be used, the original is loaded and the log
  says why.
- There are two kinds, and the game keeps them apart to the end:
  - **palettised** (colour type 3): works exactly as an STI, the palette indices
    unchanged;
  - **full colour** (everything else): 32 bit RGBA with soft edges.
- **The PNG does not always set the pace.** Frame times are used by effects,
  flashes, recoil and the advertisements. Characters go by their animation
  script, wheels by the distance driven, doors and ramps by how far they are
  open. Section 7 has the table.

```
name.sti asked for
   |
   +-- 1920x1080 version of a 1366x768 interface file? --> that PNG
   +-- name.png in the same or a higher layer? ----------> decode the PNG
   |                                                          + name.png.json  (frames, offsets, times)
   |                                                          + name.mask.png  (people in full colour)
   |                          any error: log, go on           |
   +-- otherwise the STI / PCX itself                         v
                                                  palettised: palette + ETRLE frames
                                                  full colour: RGBA rows + outline or colour mask
                                                              |
                                                              v
                                                  SGPVObject (drawn, frame by number)
```

## 2. Which file is loaded

All images go through `CreateImage()` (`src/sgp/HImage.cc`), in this order:

1. **The 1920x1080 interface.** On the 1920x1080 strategic screen a file whose
   name contains `_1366x768` is replaced by the same name with `_1920x1080` and the
   extension `.png`, if it exists (`FullHDInterfaceFile()`, `UILayout.cc`).
2. **A PNG next to the original** (`DefaultContentManager::getPNGReplacement()`).
   It must lie in the same or a higher layer of the virtual file system. Highest
   first: home directory, mods, `externalized`, `Data`, SLF files. So a loose PNG
   in `Data/Interface` beats an STI in `Interface.slf`, but not an STI of a mod.
   The answer is remembered for each path until the game is closed: a PNG added
   while the game runs may not be noticed.
3. **The named file itself**, by its extension: STI, PCX, PNG or TGA.

Notes:

- The original does not have to exist. A PNG alone is enough, although the code or
  data asks for `.sti`. Most vehicle pictures are installed this way.
- Data files may name a `.png` directly (`items.json`, `weapons.json`,
  `explosion-animations.json`, ...). Then there is nothing to fall back to, and an
  error stops loading that image.
- `"image_png_override": false` in `ja2.json` turns off step 2. Names ending in
  `.png` still work. Pictures that exist only as PNG are then missing.
- **Tilesets are the exception:** they need the STI's own auxiliary data, so their
  tiles are never replaced by a PNG.

## 3. The PNG file

### 3.1 What is accepted

| | Palettised | Full colour |
|---|---|---|
| PNG colour type | 3 | 0 grey, 2 RGB, 4 grey + alpha, 6 RGBA |
| Bits | 1, 2, 4, 8 | any PNG allows, up to 16 a channel, cut down to 8 |
| Interlaced (Adam7) | yes | yes |
| Decoded by | our own code, so that no index changes | `stb_image` |
| In memory | palette of 256 + run-length encoded frames, as an STI | 4 bytes a pixel, + 1 for the outline or colour mask |

**Limits:** 65,535 pixels on each side and 2^26 (67,108,864) pixels in all; 1 to
65,535 frames. The pixel limit is reached in practice: the large bomb's sheet
`blast_kab1500l.png` has 15,756 x 4,259 pixels.

Colour profiles and gamma stored in the file are ignored. Checksums of
chunks are not checked in palettised files. An index outside the palette is
an error.

### 3.2 Palettised

- **Index 0 is transparent**, always. An index whose `tRNS` alpha is below 128 is
  transparent too. Alpha 128-254 is drawn opaque, with a warning in the log:
  there are no half transparent pixels here.
- **Index 254** is the game's shadow in characters, vehicles, corpses and tiles:
  it darkens what is under it. In item pictures it is the outline.
- A palette of fewer than 256 entries is filled up with black.
- The order of the palette matters wherever the game changes colours: hair, skin,
  vest and trousers of people, creatures, fonts. An editor that "optimises" the
  palette breaks these. For a vehicle, whose colours don't change, any palette
  will do, as long as 0 and 254 keep their meaning.

### 3.3 Full colour

- Alpha 0 is not drawn, 255 is drawn as it is, values between are blended with the
  background.
- Alpha 128 is the border for everything that needs a yes or no: writing the
  Z buffer, the outline, being hit by the mouse, the shadow layer.
- In **characters, vehicles and corpses** a black pixel with alpha below 255 is
  *shadow*: it is not lit or highlighted. Soft dark edges can become
  shadow by accident; the packing tools therefore cut the edges of a vehicle hard.
- The screen has 16 bits (RGB565). Fine gradients can show steps. Vehicle
  particles, explosions and the full colour layers of helicopters and aeroplanes
  are dithered against this; other pictures are not.

### 3.4 Where a full colour PNG is refused

Where the game works through the palette, a full colour PNG is skipped and the
original loaded: portraits and faces, IMP pictures, fonts, cursors, the radar map
with its panel and bar, `mapcursr`, `smfaces`, the generic button graphic, and
the adult creatures with their corpses. **People** and their corpses can be full
colour only together with a colour mask (section 5.3). A vehicle's shadow picture
(`_shd`) must be palettised too.

### 3.5 Backgrounds

Pictures loaded as a surface (loading screens, laptop, maps) are no sheets: the
`.png.json` is not read. A palettised PNG gives an 8 bit surface with the same
indices, a full colour one 16 bits, alpha below 128 being transparent where the
game uses transparency. Screen sized versions (`name_1280x720.png`) are described
in [png-images.md](png-images.md).

## 4. `name.png.json`

The name is the PNG's full name plus `.json`: `vp_dust.png.json`. Without the
file the whole image is one frame, offset 0, with an outline.

### 4.1 A list of frames

What all our tools write. Each frame has its own size, so it can be cropped
to its pixels.

```json
{
  "animation": { "framesPerDirection": 8 },
  "frames": [
    { "x": 0,  "y": 0, "w": 23, "h": 40, "offsetX": -11, "offsetY": -166, "duration": 20 },
    { "x": 23, "y": 0, "w": 30, "h": 53, "offsetX": -14, "offsetY": -175, "duration": 25 },
    { "x": 53, "y": 0, "w": 33, "h": 56, "offsetX": -15, "offsetY": -177, "duration": 30 }
  ]
}
```

(The beginning of the T-55's cannon flash, `tnk3_tur_fla.png.json`; the whole
file has 256 frames.)

### 4.2 A grid

For cells of equal size, read from left to right and top to bottom:

```json
{
  "animation": { "framesPerDirection": 4 },
  "grid": { "w": 64, "h": 64, "count": 4 },
  "offsets": [ [-32, -50], [-32, -52], [-32, -54], [-32, -56] ],
  "durations": [80, 80, 120, 200]
}
```

### 4.3 All keys

| Key | Value | Without it |
|---|---|---|
| `outline` | true / false; only for full colour | true |
| `animation.framesPerDirection` | 1-255, not more than the frames | no animation data; an error where they are needed (4.5) |
| `frameDuration` | ms, for frames without their own time | 0 |
| `frames` | list of frames; not together with `grid` | one frame, the whole image |
| `frames[].x`, `y`, `w`, `h` | the frame's rectangle, inside the image | required |
| `frames[].offsetX`, `offsetY` | -32768 to 32767 | 0 |
| `frames[].duration` | ms | `frameDuration` |
| `grid.w`, `grid.h` | cell size | required with `grid` |
| `grid.count` | number of frames | all cells |
| `offsets` | `[x, y]` for every frame; only with `grid` | 0, 0 |
| `durations` | ms for every frame; only with `grid` | `frameDuration` |

Times are whole numbers from 0 to 65535. **0 means "use the game's own time"**, not
"no time at all".

Any mistake in this file (a frame outside the image, a list of the wrong length, a
fraction in a time) rejects the whole PNG, not only that frame.

### 4.4 Offset and anchor

The game draws a frame at **anchor + offset**, the offset being the frame's top
left corner:

```
           offsetY < 0
      +-----------+
      |   frame   |        screen x = anchor x + offsetX
      |     .     |        screen y = anchor y + offsetY
      +-----*-----+
            anchor = the point on the ground where the character or vehicle stands
```

So frames of one animation may have any size and position on the sheet, and
still fit together on the screen. Moving a frame on the sheet changes only `x`
and `y`; cropping it differently changes `w`, `h` and the offset together.

What the anchor is depends on the picture: the character's or vehicle's place on
the ground, the place of an explosion, the middle of a puff of smoke, the hub of a
rotor, the axis of a turret.

### 4.5 `animation`

An STI carries hidden data for animated pictures: how many frames one direction
has. `framesPerDirection` gives the game the same. It is **required** for
characters, vehicles and all their layers, tile cache effects, corpses and
cursors, even when there is only one frame (`"framesPerDirection": 1`). Interface
pictures, item pictures and fonts don't need it.

## 5. How a frame is drawn

### 5.1 Palettised

As an STI. The light of the place chooses one of the ready-made shade tables
of the palette, so night, lamps and highlights work without anything
added.

### 5.2 Full colour

There is no palette, so the same change of colour is calculated for each
pixel (`RGBAShade`, `src/sgp/Shading.h`): brightness and colour of the light, the
red highlight of an enemy, the grey of an unseen one, the white flash. The
formulas are those the shade tables are made with, so both kinds look alike side
by side.

| Picture | Lit by the place? |
|---|---|
| characters, vehicles, corpses, wrecks | yes |
| vehicle particles (exhaust, dust, smoke) | yes, by the ground under them; those that burn themselves are not |
| muzzle flashes, lamps, nozzle flames | no, they shine |
| explosions, other tile cache effects | no |
| interface, items | no |

The **outline** of full colour items is made by the game, on the transparent
pixels touching opaque ones (alpha 128 or more) at the left, right, top or bottom.
Leave a transparent margin of one pixel. `"outline": false` turns it off and
saves a byte a pixel; use it for every effect.

### 5.3 The colour mask: people in full colour

`name.mask.png`, next to `name.png`, is a palettised PNG of the same size. It
uses the frames of `name.png.json` and has no JSON of its own. Its indices say
which pixels change with the character:

| Index in the mask | The pixel gets |
|---|---|
| 0 | its colour from the full colour PNG |
| 205-219 trousers, 220-234 vest, 235-244 skin, 245-250 hair | the character's own colour of this range, at the same brightness |
| any other | exactly this entry of the character's palette |

Shadow pixels stay as they are. Without a mask, or with one of another size, the
original STI is loaded.

### 5.4 Depth

Each picture has a depth in the Z buffer, so that it disappears behind walls.
Vehicles and other large pictures are drawn in vertical strips with their own
depth. This works for both kinds of PNG; full colour pixels write their depth from
alpha 128 up.

## 6. Order of the frames

The game knows a frame only by its **number**, its place in the list. Where it
lies on the sheet does not matter.

**One direction after the other:**

```
number = direction x framesPerDirection + step        (both counted from 0)
```

**8 directions** (characters, corpses, older vehicles): 0 north-west, 1 north,
2 north-east, 3 east, 4 south-east, 5 south, 6 south-west, 7 west, in the game
world. North-west is straight up on the screen, north-east to the right.

**32 directions** (new vehicles): 0 is straight up on the screen, then clockwise
by 11.25 degrees; 8 is right, 16 down, 24 left. Every fourth one is one of the 8
directions above.

**More than two dimensions** are put one inside the other, the last one changing
fastest:

| Picture | Number |
|---|---|
| steering wheels `_str` | ((direction x angles) + angle) x phases + phase |
| recoil of an elevating gun | ((direction x elevations) + elevation) x steps + step |
| weapons of a film `_swp_wpn` | ((direction x steps) + step) x 4 + weapon |

`framesPerDirection` cannot be more than 255. In the weapon films it is the number of
steps, not of frames. The layers of vehicles are therefore checked by their
**total** number of frames.

## 7. Who sets the pace

| Animation | Pace | Time of a frame without its own | When the game is late |
|---|---|---|---|
| characters | the animation script (`animation-scripts.json`, [animation-scripts.md](animation-scripts.md)); times in the PNG are ignored | - | as with an STI |
| corpses, cursors | the game; times in the PNG are ignored | - | - |
| tile cache effects (smoke, splashes) | PNG | the effect's delay | one frame a step, the lost time is not made up |
| explosions | PNG | `blastSpeed` of `explosion-animations.json` | with own times up to 100 ms are carried over; no frame is skipped, as damage hangs on a frame |
| vehicle particles | PNG x `animation_speed` | 80 ms | frames are skipped, the whole keeps its length |
| smoke of the aeroplane's strike | PNG | 60 ms | frames are skipped |
| cannon flash `_fla` | PNG | 60 ms | frames are skipped |
| machine gun flash `_mgf`, flash of a helicopter's gun, launch of its missile | PNG | 40 ms | frames are skipped |
| barrel recoil `_rcl` | PNG | 40 ms | frames are skipped |
| advertisements on the AIM pages | PNG | 150-300 ms, by the advertisement | frames are skipped |
| running gear `_trk` | the distance driven | - | - |
| steering wheels `_str` | the angle of the wheels | - | - |
| rotors | their speed; blurred pictures when fast | - | - |
| doors, ramps, travel lock | how far they are open | - | - |
| missiles, hanging weapons | how many or which are left | - | - |
| lamps `_lgt` | on or off | - | - |
| films of the aeroplane | the course of the flight | - | - |

A flash or recoil is not "played": for each picture of the game the frame is
worked out from the time since the shot (`TankTurretFlashFrame()`). With the
times 20, 25, 30, ... the first frame shows until 20 ms, the second until 45 ms,
the third until 75 ms, and after the last one nothing is drawn. A slow computer
sees fewer frames, but the flash lasts just as long.

A time shorter than one picture of the game (25 ms at 40 pictures a second) can
mean that the frame is not seen at all.

## 8. The animations, kind by kind

### 8.1 Characters (`anims/`)

- Directions x `framesPerDirection` must equal the number of frames, with as many
  directions as the game's table gives the animation. The numbers must match the
  original's, as the scripts name frames by them.
- Pace: the script only.
- `name.muzzle.json` gives the muzzle's place in each frame, for bullets that leave
  the barrel (`bullet_from_muzzle`). Weapon class files may have extra frames.
  Both are described in [png-images.md](png-images.md).
- Example: `anims/heavy_gunner/x1_5/hg_walk.png`, full colour with a mask, 8
  directions of 12 frames = 96.

### 8.2 Corpses and wrecks (`anims/corpses/`)

8 frames, one a direction, `framesPerDirection` 1; nothing moves. The shadow
is in the picture (index 254). The footprint comes from
`tilecache/<NAME>.jsd`. Example: `m1a2_wreck.png`.

### 8.3 Effects and explosions (`tilecache/`)

One row of frames without directions, so `framesPerDirection` is the number of
all frames, at most 255. If there is a `.jsd` of the same name, it must have as
many frames.

An explosion's entry in `explosion-animations.json` names the picture and two
frames: `damageKeyframe`, when the damage is done, and `transparentKeyframe`, from
which on it is drawn see-through. **Inserting frames moves them:** correct both
numbers.

A full colour picture may name its PNG directly:
`"graphics": "tilecache/blast_kab1500l.png"` (108 frames; 30 ms each while it
bursts, then 72, 104 and 140 ms while the smoke hangs).

### 8.4 Vehicle particles (`tilecache/vp_*.png`)

Small full colour pictures, made in the code for each puff:

| File | Frames x ms | What |
|---|---|---|
| `vp_diesel` | 14 x 70 | diesel exhaust |
| `vp_turbine` | 12 x 70 | turbine exhaust |
| `vp_dust` | 16 x 80 | dust from tracks and wheels |
| `vp_shot_dust` | 16 x 90 | dust thrown up by a cannon shot |
| `vp_muzzle_smoke` | 16 x 110 | smoke at the muzzle |
| `vp_rocket_trail` | 14 x 90 | trail of a missile |
| `vp_rocket_launch` | 16 x 80 | launch of a missile |
| `vp_wreck_smoke` | 26 x 110 | a burning wreck |
| `vp_jet_blast` | 20 x 85 | the engines' blast on the runway |

(The frames and times are those of the installed files.) `vehicle_particles` in
`game.json` switches them, limits their number and scales their pace:
`animation_speed`, in percent for each kind. A puff can drift, and is deleted after
its last frame.

### 8.5 Vehicles: layers

A vehicle is not one animation but **several pictures drawn over one another**,
each with its own frames. The names come from the picture of the hull or turret
in the game's table: name without extension + suffix. For the hull
`tnk3_rot` the running gear is `tnk3_rot_trk.png`.

- A layer that does not exist is not drawn; nothing breaks.
- A layer with a wrong number of frames is not used, and the log says so.
- Every layer needs the `animation` section.
- A frame of a layer may be at most 1,240 pixels wide.
- Hull and turret normally share one palette.

**On the hull**

| Suffix | Content | Frames |
|---|---|---|
| (none) | the hull | 32 (or 8) |
| `_shd` | its shadow, palettised | as the hull |
| `_trk` | running gear | 32 x phases (8 or 16) |
| `_str` | steering wheels | 32 x angles x phases |
| `_lgt` | glow of the lamps, full colour | 32 |
| `_lck` | travel lock of a howitzer | 32 x 8 |

**On the turret**

| Suffix | Content | Frames |
|---|---|---|
| (none) | the turret | 32 |
| `_shd` | its shadow, palettised | 32 |
| `_fla` | cannon flash | 32 x N |
| `_mgf` | machine gun flash | 32 x N |
| `_rcl` | the turret with the barrel moving back | 32 x N |
| `_stg` | glow of the T-90's Shtora | 32 |

Two files without a picture go with a turret: `<turret>.offsets.json`, 32 points
`[x, y]` telling where it sits on the hull in each direction (at most 400
pixels each way), and `<turret>.muzzle.json`, the muzzle in each direction. When a tank
fires, the whole vehicle also rocks back; that is a shift made by the code, no
picture.

**An elevating gun** (howitzers) is a layer of its own, named by `"gun"` in
`vehicles.json`: 32 directions x elevations, e.g. 19 for `m109_gun.png` = 608
frames. The elevations in degrees are in `<gun>.muzzle.json`. Its flash is a file for
each elevation, `<gun>_fla_00` ... `_fla_72`; it is loaded when the gun is aimed,
and the last two are kept. Its recoil `<gun>_rcl` is 32 x 10 elevations x 8 steps
= 2,560 frames.

**Helicopters** ([helicopter-standard.md](helicopter-standard.md))

| Suffix | Content | Frames |
|---|---|---|
| `_mro` / `_mrs` | main rotor, sharp / blurred (full colour) | 64 / 16 for each blur level |
| `_tro` / `_trs` | tail rotor, sharp / blurred (full colour) | 32 x phases / 32 x levels x phases |
| `_rro` / `_rrs` | rear rotor of a tandem | as the main rotor |
| `_pyl` | rear pylon, over the rotor | 32 |
| `_air` | hull with its wheels folded | 32 |
| `_msl` | missiles, by the number left | 32 x number |
| `_dor` | sliding door | 2 directions x 16 |
| `_rmp`, `_cld`, `_cln` | ramp, far and near clamshell door | 2 x 16 |
| `_rmh`, `_rop` | hull with the ramp open, operators at the ropes | 2 |
| `_rmx` | extensions of the ramp | 2 x 8 |

The **gun of a helicopter** is its turret picture with more frames: 32 directions x
angles down, 6 in the installed ones = 192, the angles in degrees in
`<gun>.muzzle.json`. Its flash is a file for each angle, `<gun>_fla_00` ... `_fla_55`. The
**missile in flight** is a picture of its own, 32 directions x angles down.

The main rotor has no directions: it is level, so one set serves all. Its 64 frames
cover the way from one blade to the next, after which the picture repeats. Above a
certain speed the sharp frames would seem to stand still or turn backwards, so the
game changes to the blurred ones.

**Aeroplanes** ([aeroplane-standard.md](aeroplane-standard.md)): `_wpn`, 4 hanging
weapons in 32 directions (128); `_wps`, the shadow of each of the 16 sets of them
(512); `_noz`, the flames in the nozzles, full colour (32 x 8).

### 8.6 Films

Where the shape changes too much for layers, the Su-24M has whole films: a long row
of rendered steps, for 4 directions on the runway and 2 in a strike. They are
loaded when needed and freed afterwards. The number of frames must be exact.

| Film | What | Steps |
|---|---|---|
| `_swp_` | wings swing | 117 x 4 directions |
| `_run_prt` | wheels roll | 16 x 4 |
| `_rot_` | the nose goes up | 49 x 4 |
| `_gup_` | the wheels go in | 61 x 4 |
| `_ign`, `_abn`, `_arot`, `_aup` | afterburner: lighting up, burning, nose up, in the air | 16, 16, 49, 16, each x 4 |
| `_irot`, `_iup` | small flames of the landing | 49, 16, each x 4 |
| `_stk_` | flight through the sector in a strike | 121 x 2 |

A film is split into parts drawn over one another: `hul` (what does not move), `prt`
(what does), `wpn` (each weapon alone, x 4), their shadows `hsh`, `psh`, `wsh`, and
`lgt` or `jet` for the light. The landing shows the take-off's films backwards.

### 8.7 Cursors and interface

- **Cursors** must be palettised and have the `animation` section, 1 for a still one.
- **Item pictures, buttons, fonts** are sheets without animation; the game picks a
  frame by number. A font has one frame for each letter.
- **The advertisements on the AIM pages** are animated by frame times. Their files
  and default times are in [png-images.md](png-images.md).

## 9. Making an animation

### 9.1 Tools

| Tool | Makes |
|---|---|
| `tools/sti_editor/sti_tool.py png-sheet` | a sheet from an STI, with indices, offsets, `animation`; `--mask` also the colour mask |
| `tools/sti_editor/sti_tool.py png-assemble` | a sheet from separate pictures |
| `tools/blender/render_tank_32.py` | the renders of a vehicle and its layers |
| `tools/blender/pack_frames.py`, `pack_gear.py` | hull and turret; running gear, steering wheels, lamps |
| `tools/blender/pack_fire.py`, `pack_gun.py` | flash and recoil; elevating gun |
| `tools/blender/pack_helicopter.py`, `pack_film.py` | rotors, missiles, weapons; films |
| `tools/blender/pack_shadows.py`, `pack_wreck.py` | shadows; wrecks |
| `tools/vehicle_particles/make_puffs.py`, `make_blast.py`, `enlarge_blast.py` | particles; explosions |
| `tools/weapon_redraw/make_class_file.py` | weapon class animations with mask and muzzle points |

Camera, scale and directions of a render: [blender-render-settings.md](blender-render-settings.md).

### 9.2 Example: a smoother explosion from single pictures

1. Put the pictures into one folder, `000.png`, `001.png`, ..., all the same size.
2. Join them:

   ```
   py -3 tools/sti_editor/sti_tool.py png-assemble explosion --out zgrav_d.png --duration 40
   ```

3. Add to `zgrav_d.png.json` what the tool can't know:
   `"animation": { "framesPerDirection": <number of frames> }` and
   `"outline": false`. Set each frame's `offsetX`, `offsetY` so that the place of the
   explosion is at 0, 0.
4. Copy both files to `Data/tilecache/`, next to or above the original's layer.
5. Correct `damageKeyframe` and `transparentKeyframe` in
   `explosion-animations.json` if the number of frames has changed.
6. Start the game and look for `Cannot use` in the log.

### 9.3 Example: another pace, the same picture

Only the JSON changes. The T-55's flash twice as slow: double every `duration` in
`tnk3_tur_fla.png.json`. One time for all: remove them and write
`"frameDuration": 40`. The game must be started again.

### 9.4 Rules of thumb

- Crop every frame and let the offset do the rest.
- Leave one pixel between frames if the sheet will be edited by hand. The game
  doesn't need it.
- A looped animation (tracks, wheels, rotor) must not contain the first picture
  again at its end.
- Palettised for whatever stands in the world and has hard edges, full colour for
  fire, smoke, light and blur.
- Full colour costs memory: 1,000 x 1,000 pixels are 4 MB, 5 MB with the outline.

## 10. When something is wrong

The log is the first place to look. Messages about a replacement begin with
`Cannot use <png> instead of <original>, loading the original:`

| Message contains | Reason |
|---|---|
| `needs "animation": { "framesPerDirection": N }` | the `animation` section is missing |
| `this image is used with its palette, so it must be a palettised PNG` | full colour where the game needs a palette |
| `a full colour PNG needs its colour mask` | a person without `name.mask.png` |
| `the colour mask must have the size of the image` | the mask was scaled or cropped |
| `frame N (...) is not inside the ... image` | wrong rectangle, often after the sheet was cropped |
| `"offsets" has X entries for Y frames` | one entry for each frame; the same for `"durations"` |
| `"framesPerDirection" is X, but there are only Y frames` | the frames were not all listed |
| `palette index N out of range` | an editor cut the palette |
| `unknown critical chunk` | a file outside the PNG standard; save it again |
| `image too large` | more than 2^26 pixels or 65,535 on a side |
| `Tank turret: ... not loaded: N frames, a ... has 32 x N` | a layer (of any vehicle) with a wrong number of frames |
| `Tank turret: ... frame N is W pixels wide, at most 1240` | a frame of a layer is too wide; crop it |
| `Vehicle shadow: ... not loaded: X frames, expected Y` | the shadow doesn't match its hull or turret |

No message, but still wrong:

| What is seen | Usual reason |
|---|---|
| the old picture | the PNG lies in a lower layer, or `image_png_override` is off, or the game was not started again |
| the picture jumps | an offset does not match the crop |
| wrong direction or step | the order of the frames (section 6) |
| the times do nothing | an animation that has its own pace (section 7) |
| wrong clothes or skin | the palette was reordered |
| dark see-through edges on a vehicle | half transparent black pixels, taken for shadow |
| a line round an effect | `"outline": false` is missing |
| damage too early or late | `damageKeyframe` after a change of the number of frames |

## 11. In the code

| File | What |
|---|---|
| `src/sgp/PNG.cc`, `PNG.h` | decoder, `ParsePNGMetadata()`, conversion to images, colour mask |
| `src/sgp/HImage.cc`, `HImage.h` | `CreateImage()`, the flags `IMAGE_*` |
| `src/externalized/DefaultContentManager.cc` | `getPNGReplacement()` |
| `src/sgp/VObject.cc`, `VObject.h` | `SGPVObject`: frames, outline and colour mask, `FrameDurationOr()` |
| `src/sgp/VObject_Blitters.cc` | drawing, `Blt32BPPDataTo16BPPBuffer...` for full colour |
| `src/sgp/Shading.h` | `RGBAShade`, `RGBARecolour` |
| `src/game/Utils/FrameAnimation.cc` | frame times on interface pages |
| `src/game/TileEngine/Tile_Cache.cc`, `Tile_Surface.cc` | loading effects and corpses |
| `src/game/TileEngine/Tile_Animation.cc` | `UpdateAniTiles()`, `AdvanceAniTileByClock()` |
| `src/game/TileEngine/RenderWorld.cc` | drawing characters, effects and vehicle layers |
| `src/game/Tactical/Animation_Data.cc` | loading characters, `GetAnimationSurfaceColours()`, all vehicle layers |
| `src/game/Tactical/Vehicle_Particles.cc` | particles |
| `src/game/Tactical/Aeroplane_StrikeFlight.cc` | films of the strike |
| `src/game/Tactical/Rotting_Corpses.cc` | corpses, `GetCorpseImageColours()` |

Tests: `ja2 -unittests`, groups `PNG`, `PNGLoadTest`, `FrameAnimation`,
`ScreenBackgroundTest` and `AnimationData`; their pictures come from
`tools/generate_png_unittest_data.py`.
