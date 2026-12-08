# Vehicle shadow drawn by the game code (plan)

Status: PLAN, 2026-12-08, decisions S1-S7 all A (user, 2026-12-08). Branch: Additional_Animations.

## Goal

The shadow of a vehicle is computed and drawn by the game from the vehicle's
own frames, not painted into the graphics. First for the tank with hull and
turret layers (docs/tank-hull-and-turret-layers-plan.md), later for the
Hummer turret (docs/hummer-turret-plan.md) and other vehicles.

Why:

- the hull and turret layers give 32 x 32 hull/turret combinations; the
  shadow of the barrel must turn with the turret, and painting it is not
  possible in the hull frames;
- today the hull frames (cut from `TNK2_ROT`) still hold the shadow of the
  barrel in the hull's direction, wrong whenever the turret is turned;
- new vehicle graphics (3D renders) need no shadow work.

## Facts (analysis 2026-12-08)

- A character's or vehicle's shadow is part of its frames:
  - STI: pixels with palette index 254, drawn by the
    `...TransShadow...` blitters as a darkening of the background (the shade
    table), not as a colour; in an exported PNG they look cyan, the palette
    colour of 254;
  - full colour PNG: black pixels with alpha below 255
    (docs/png-images.md), blended with the background.
- The game has no code-generated shadow.
- Structures have separate shadow images on the shadow layers
  (`TILES_STATIC_SHADOWS`, `TILES_DYNAMIC_SHADOWS` in `RenderWorld.cc`),
  drawn by the `Blt8BPPDataTo16BPPBufferShadowZ...` blitters: these darken
  every non-transparent pixel of a frame.
- The tank's turret (and its flash) is drawn by `RenderTankTurret()` right
  after the hull, at the hull's anchor plus the turret's offset, with the
  hull's z-strips; its own shadow pixels (if any) are drawn with it.
- `TANK_ROT` and `TNK2_ROT`: 32 frames, one per direction; the shadow lies
  on the ground below and to the side of the body, the barrel's shadow is a
  long thin line (exported 2026-12-08 to `tools/weapon_redraw/out/sti_png`).

## Design

### The shadow picture

At load, for every frame of a vehicle file that has a code shadow, the game
makes a **shadow mask** (1 bit per pixel, with its own offset):

1. the silhouette: every visible pixel of the frame that is not a shadow
   pixel (STI: index not 0 and not 254; RGBA: alpha 255);
2. projected on the ground with one fixed light (S1): a pixel at height `h`
   above the frame's ground line moves by `(h * lightX, h * lightY)`; the
   ground line and the height come from the frame's bottom edge per column
   (variant A) or from the structure data (variant B);
3. the shadow mask of the frame is the union of the projected pixels, with
   gaps of 1 pixel closed.

The turret's masks are made the same way from the turret file, using the
turret's height above the ground (its offset on the hull plus a height
value from the data), so that the barrel's shadow lands on the ground where
the barrel points.

### Drawing

- In the same place where the hull is drawn (`RenderWorld.cc`), before the
  hull: the hull's mask and the turret's mask for the current hull and
  turret frames are joined into one mask (no double darkening where they
  overlap) and drawn once with a shadow blitter: Z test against the vehicle's
  z (walls in front hide it), no Z write, the same darkness as the original
  shadow pixels (S4).
- The joined masks are cached per (hull frame, turret frame), at most 1024
  per vehicle file, built on first use.
- The dirty pass registers the shadow's rectangle as for the turret.
- With the code shadow on, the shadow pixels inside the frames are not drawn
  (S3): at load they are turned to transparent, both in STI (index 254) and
  in RGBA (alpha below 255).

### Data

- A switch in game.json (S5):
  `"vehicle_code_shadow": { "enabled": true, "darkness": ... }`.
- Per animation file a `<name>.shadow.json` next to it (like `.muzzle.json`,
  `.offsets.json`): light direction, ground line source, height of the
  turret, and an on/off value; a file without it keeps its own shadow pixels.
- The tool `tools/weapon_redraw` gets a preview mode: it renders the frames
  with the computed shadow into a sheet PNG, so the values can be chosen
  before the game is started.

## Decisions (all A, user 2026-12-08)

- **S1** how the height of a pixel above the ground is found:
  - A (recommended): per column, from the frame's lowest visible pixel of the
    body (the ground line), height = distance up from it; simple, works for
    any picture;
  - B: from the structure data (`.jsd` footprint) as the ground shape, the
    body above it; more exact, but only for files with structure data;
  - C: a separate height map image per file, painted or rendered; most exact,
    needs extra graphics.
- **S2** which vehicles:
  - A (recommended): files with a `.shadow.json` only, first the tank's hull
    and turret, then the Hummer turret;
  - B: every vehicle at once.
- **S3** the shadow pixels already in the frames, with the code shadow on:
  - A (recommended): removed by the game at load (the graphics stay as they
    are);
  - B: the graphics must be delivered without shadow.
- **S4** darkness:
  - A (recommended): the same as the original shadow (the shade table of
    index 254), the same look as the other characters' shadows;
  - B: a darkness value in game.json.
- **S5** the switch:
  - A (recommended): game.json `vehicle_code_shadow` true / false plus the
    per-file `.shadow.json`;
  - B: per vehicle in `vehicles.json`.
- **S6** the light direction:
  - A (recommended): one fixed direction, measured from the original shadows
    of `TNK2_ROT` so the new shadow matches the rest of the game;
  - B: a value per `.shadow.json` file.
- **S7** the shadow's edge:
  - A (recommended): hard edge, like the original shadows;
  - B: soft edge (RGBA blending), only with full colour files.

## Stages

1. Measure the light direction and the shadow shape from `TNK2_ROT`
   (offline, tools/weapon_redraw); tool preview of the computed shadow for
   the hull and turret frames; the user chooses the look.
2. Game: `.shadow.json` reading, shadow masks at load, shadow pixels removed
   from the frames; the hull's shadow drawn (turret still without).
3. The turret's shadow joined with the hull's (cache per hull and turret
   frame); dirty rectangles.
4. game.json switch and schema; docs (png-images.md, this plan); unit tests
   for the mask projection.
5. Later: the Hummer turret and other vehicles (S2).

Each stage: build + unit tests, then game verification by the user before
commit. No save compatibility work (project rule): only pictures, nothing is
saved.
