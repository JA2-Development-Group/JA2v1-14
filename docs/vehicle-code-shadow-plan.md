# Vehicle shadow drawn by the game code (plan)

Status: stages 1-3 done in code for the T-55 (tank 1), game-verified by the user
2026-12-12; stage 4 docs done, tanks 3 and 4 postponed (2026-12-12, see stage 4);
stage 5 later. First version 2026-12-08 (S1-S7 all A);
updated 2026-12-11 to the current state (the Blender T-55, four tanks) and
decided again by the user 2026-12-11: S1 D, S3 B, S5 B, S8 A, S9 A; S2, S4,
S6, S7 stay A.
Branch: Additional_Animations.

## Goal

The shadow of a vehicle is drawn by the game, not painted into its
pictures. First for the layered tanks (hull + turret,
docs/tank-hull-and-turret-layers-plan.md), later for the Hummer turret
(docs/hummer-turret-plan.md), the chopper and other vehicles.

Why (2026-12-11):

- **the vehicles made in Blender have no shadow at all**: the T-55 (tank 1,
  tnk3_*), tanks 3 and 4 (tnk4_*, tnk5_*, copies of the T-55), the chopper
  (chopper_m_rot) and the Hummer's turret (hummer2_tur). Their palette PNGs
  hold no shadow colour (index 254: 0 pixels, checked in the game data
  2026-12-11): docs/blender-render-settings.md section 5 says "render no
  ground shadow, the game computes it", and tools/blender/pack_frames.py
  leaves index 254 out. As this plan is not done yet, they stand without a
  shadow;
- the hull and turret turn on their own (32 x 32 combinations): the
  barrel's shadow must turn with the turret, which no painted hull frame
  can show.

(The first version's reason, the hull frames cut from TNK2_ROT holding the
barrel's shadow in the hull's direction, is gone: that hull was replaced by
the Blender renders on 2026-12-10/11.)

## Facts

- Original shadows are part of the frames:
  - STI: pixels with palette index 254, drawn by the `...TransShadow...`
    blitters as a darkening of the background (the shade table), not as a
    colour;
  - full colour PNG: black pixels with alpha below 255 (docs/png-images.md).
- The game has no code-generated shadow. Structures have separate shadow
  images on the shadow layers (`TILES_STATIC_SHADOWS`,
  `TILES_DYNAMIC_SHADOWS`), drawn by the `Blt8BPPDataTo16BPPBufferShadowZ...`
  blitters, which darken every non-transparent pixel of a frame.
- Which vehicle has which shadow now:

  | Vehicle | Pictures | Shadow now |
  |---|---|---|
  | Tank 1 T-55, tanks 3, 4 (vehicles.json `"graphics": "layers"`) | Blender, palette PNG | none |
  | Tank 2 (`"graphics": "classic"`) | original TNK2_ROT / TANK_ROT | painted (index 254), barrel in the picture's direction |
  | Hummer | original HMMV hull + Blender turret | hull painted, turret none |
  | Chopper | Blender, palette PNG | none |
  | Enemy tanks, other cars | original | painted |

- The layered tank today (docs/four-tanks-plan.md,
  docs/blender-tank-art.md in memory): each tank's hull, turret and
  footprint named in its vehicles.json `"tank"` block; 1.5x the old size,
  frames up to 600 px wide, 32 z-strips; the turret drawn by
  `RenderTankTurret()` at the hull's anchor plus the turret's offset
  (`<turret>.offsets.json`, per hull frame), with the hull's z-strips;
  recoil moves hull, turret and flash by a render offset
  (docs/tank-recoil-plan.md); its brightness by day and night is a shade
  table change (game.json `tank_brightness`, `tank_night_darkening`,
  docs/tank-night-darkening.md).
- The renders come from a 3D model with a fixed camera
  (tools/blender/render_tank_32.py, docs/blender-render-settings.md): the
  ground plane, the light and every part's height are known there.

## Design

### The shadow pictures (S1: rendered in Blender)

The shadow is rendered from the model, not guessed from the picture:

- `render_tank_32.py` (and `render_vehicle_32.py`) get a shadow pass: the
  sun from the game's light direction (S6), a shadow-catcher ground plane,
  the model itself invisible to the camera; per direction one frame of the
  **hull's shadow** and, for the turret, one frame of the **turret's and
  barrel's shadow** with the turret over the ground point under its ring;
- `pack_shadows.py` packs them as `<hull>_shd.png` and `<turret>_shd.png`
  (one colour: the shadow, hard edge, S7, palette index 254); the turret's
  shadow is drawn at the turret's own offset (`<turret>.offsets.json`): over
  flat ground in parallel light it moves with the ground point under the
  turret, so it needs no offsets of its own;
- a preview sheet (hull + turret + shadows for chosen directions) to judge
  the look before the game.

### Drawing

- In `RenderWorld.cc`, before the hull: the hull's shadow frame and the
  turret's shadow frame (at the hull's anchor plus the shadow offset of the
  hull frame) are joined into one mask, so that where they overlap the
  ground is darkened once, and drawn with a shadow blitter: Z test against
  the vehicle's z (walls in front hide it), no Z write, the darkness of the
  original shadow (S4).
- The joined masks are cached per (hull frame, turret frame), at most
  32 x 32 per tank, built on first use (4 tanks: up to 4096 small masks;
  only the frames shown are built).
- The dirty pass registers the shadow's rectangle as for the turret.
- Recoil (S8): the shadow moves with the hull and turret.
- Brightness (S9): the shadow is a darkening of the ground, it does not take
  the tank's `tank_brightness` or night darkening.

### Data and switch (S5)

- Found by name next to the pictures, as `_fla`, `_mgf`, `_rcl` and
  `.offsets.json` are: a vehicle with `<hull>_shd` (and for a turret
  `<turret>_shd`) gets the code shadow; without them it is drawn as now.
- game.json `"vehicle_code_shadow": true/false` switches all of them off for
  comparison.
- The classic tank (tank 2) and the other original pictures keep their
  painted shadow: they get no `_shd` files.

## Decisions

Kept from 2026-12-08 (A):

- **S2** which vehicles: first the layered tanks (1, 3, 4), then the Hummer
  turret, the chopper, others.
- **S4** darkness: the same as the original shadow (the shade table of
  index 254).
- **S6** light: one fixed direction, measured from the original shadows of
  `TNK2_ROT`, so the new shadow matches the rest of the game (also the
  Blender sun of the shadow pass).
- **S7** edge: hard, like the original shadows.

Reopened and decided again 2026-12-11 (user: as recommended):

- **S1** how the shadow's shape is made:
  - A (decided 2026-12-08): projected by the game from each frame, the
    height of a pixel taken from the frame's lowest pixel per column; an
    approximation, wrong for overhangs (the barrel, the turret's sides);
  - B: from the structure data (footprint) as the ground shape;
  - C: a height map rendered in Blender per frame, projected by the game;
  - **D (decided 2026-12-11)**: rendered in Blender as separate shadow
    pictures (hull, turret) by the real light and model; the game only
    joins and draws them. Exact, no projection code; needs a render pass
    (about the hull and turret renders' time again) and works only for
    vehicles made in Blender, which are the ones without a shadow.
- **S3** shadow pixels already in the frames:
  - A (decided 2026-12-08): the game removes them at load;
  - **B (decided 2026-12-11)**: nothing to remove: the Blender pictures have
    none, and the original pictures keep their painted shadow and get no
    code shadow.
- **S5** where a vehicle's code shadow is switched on:
  - A (decided 2026-12-08): game.json switch plus a `<name>.shadow.json`
    per file;
  - **B (decided 2026-12-11)**: by the shadow files' names next to the
    pictures (`<hull>_shd`, `<turret>_shd`, the turret's offsets in
    `<turret>.offsets.json`) plus the game.json switch; works for every
    vehicle, the tanks and the Hummer / chopper alike;
  - C: a `"shadow"` entry in each tank's vehicles.json `"tank"` block (only
    tanks have one).

New 2026-12-11 (decided A):

- **S8** recoil: **A (decided)** the shadow moves with the hull and turret;
  B it stays.
- **S9** the tank's brightness: **A (decided)** the shadow ignores
  `tank_brightness` and the night darkening (it darkens the ground as every
  shadow); B it follows them.

## Stages

1. Light direction measured from `TNK2_ROT`'s shadows (offline); the
   Blender shadow pass in `render_tank_32.py`, packing to `_shd` files;
   preview sheet for the T-55; the user chooses the
   look.
   IN PROGRESS (2026-12-11): render_tank_32.py --shadow and
   tools/blender/pack_shadows.py written (docs/blender-render-settings.md
   section 11); light = the mercs' (shadow vector -9,1), variant A chosen by
   the user over -18,2; the turret's shadow uses the turret's offsets (no
   "shadow" offsets needed); T-55 shadows rendered in
   E:/ToBeMerged/Animations/VEHICLES/tank_realistic/render_shadow.
2. Game: the `_shd` surfaces loaded with a tank's hull and turret; the
   hull's shadow drawn (Z test, no Z write, dirty rectangle); game.json
   `vehicle_code_shadow` and schema.
   DONE in code (2026-12-11, not game-verified yet):
   - `GetVehicleHullShadow(hull surface)` (Animation_Data.cc) loads
     `<hull>_shd` (`VehicleShadowFileName`, the PNG wins over the STI) when
     first wanted, for the hulls with a turret layer switched on; it must be
     a palette picture with the hull's number of frames, else an error in
     the log and no shadow; freed in `DeInitAnimationSystem`;
   - `RenderVehicleShadow` (RenderWorld.cc) draws the hull frame's shadow
     right before the hull at the hull's anchor (recoil included, S8) with
     `Blt8BPPDataTo16BPPBufferShadowZNBClip`: the ground darkened by the
     shade table as the characters' shadows (S4), only where the Z buffer
     is below the tank's Z (things in front hide it), no Z write; the dirty
     pass registers its rectangle;
   - game.json `"vehicle_code_shadow": true` (optional, default true) and
     game.schema.yaml; unit test `ExternalizedData.vehicleShadowFileName`;
   - game data: `tnk3_rot_shd.png` (+ `.png.json`) of the T-55 installed in
     Data/Anims/VEHICLES (the turret's shadow `tnk3_tur_shd` waits for
     stage 3; tanks 3 and 4 for stage 4).
3. The turret's shadow joined with the hull's (cache per hull and turret
   frame); recoil; unit tests (offsets, joining).
   DONE in code (2026-12-12, not game-verified yet):
   - `GetVehicleTurretShadow(turret surface)` loads `<turret>_shd` (32
     frames, a palette picture) with the turret;
   - `GetVehicleShadowMask` joins the hull frame's and the turret frame's
     shadows (the turret's at its offset on the hull) into one bitmap
     (`DecodeShadowFrame`, `JoinShadowMasks`): where they overlap the ground
     is darkened once; kept per hull surface, hull frame and turret frame,
     at most 256 per hull surface (then the cache starts again); the
     turret's direction frame is used also while the barrel recoils;
   - `RenderVehicleShadow` draws the bitmap (clipped, Z test against the
     tank's Z, no Z write, the shade table) instead of the hull's shadow
     picture; recoil moves it with the tank (stage 2);
   - unit test `ExternalizedData.vehicleShadowMasks`;
   - game data: `tnk3_tur_shd.png` (+ `.png.json`) installed.
4. Tanks 3 and 4 (copies of the T-55's `_shd` files until their own art);
   docs (png-images.md, blender-render-settings.md, this plan).
   DONE as docs only (2026-12-12): the user decided not to give tanks 3 and
   4 the T-55's shadow: they will be other tanks, a T-90 and an Abrams
   M1A2, whose 3D models are not ready yet. When their art is made in
   Blender, their shadows are rendered and packed with it
   (docs/blender-render-settings.md section 11: `render_tank_32.py
   --shadow`, `pack_shadows.py --hull tnk4_rot --turret tnk4_tur` or the
   names in their vehicles.json "tank" block) and copied next to their
   pictures; no code change is needed (S5 B: found by name). Until then
   they are drawn without a shadow (their placeholder pictures have none).
   Docs: docs/png-images.md (a vehicle's shadow picture),
   docs/blender-render-settings.md section 11 (the game's side),
   docs/vehicles-current-implementation.md section 14, this plan.
5. Later: the Hummer turret (its turret's shadow over the painted hull
   shadow: join or not, decided then), the chopper (`render_vehicle_32.py`),
   others.

Each stage: build + unit tests, game verification by the user before
commit. No save compatibility work (project rule): only pictures, nothing is
saved.
