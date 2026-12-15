# Tank running gear and effects: technical analysis (before the M1A2 Abrams)

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **analysis
decided** by the user 2026-12-12 (section 11), no code changes.

The question: before the M1A2 Abrams is modelled, how should the following
be made, and at which step of our vehicle pipeline
(docs/blender-render-settings.md, `tools/blender`, the layered tank code)?

1. running gear: A rotating road wheels only, B road wheels and moving tracks;
2. exhaust smoke while driving, in all 32 hull directions;
3. dust raised by the tracks while driving;
4. dust raised around the tank by a cannon shot, in step with the flash and
   the recoil;
5. a new, realistic muzzle flash;
6. for each: pipeline step, Blender or game layer, reuse of the layered PNG
   system, assets and code, performance, reuse for other vehicles.

Related: docs/3d-model-support-analysis.md (on `3d_Model_Support`: stay with
layered PNG, automate it, variant D), docs/vehicle-code-shadow-plan.md,
docs/tank-recoil-plan.md, docs/tank-flash-frame-durations-plan.md,
docs/png-images.md.

## 1. Facts from the engine that decide the methods

- **One hull frame per direction.** The layered tank's hull surface
  (`TANKPL_READY`, `ANIM_DATA_FLAG_NOFRAMES`, 32 frames) shows frame =
  hull direction; driving does not change the frame (the `WALKING` script
  only moves the soldier). The turret offsets, the `_shd` shadow and the
  footprint are all per hull frame.
- **Layers over the hull already exist and are generic:** a layer of
  32 directions x N frames on the hull's anchor, with the hull's z-strips
  (`LoadTankTurretFlash`, `SetTankLayerZStrips`, `RenderTankTurret`): the
  turret, the flashes `_fla` / `_mgf`, the recoil `_rcl`; frame durations
  from png.json (`FrameDurationOr`); full colour RGBA PNGs allowed (blended,
  drawn unshaded for flashes).
- **World effects exist: animated tiles** (`CreateAnimationTile`,
  Tile_Animation.cc) with tile cache pictures (`tilecache/`), used for the
  shell's smoke trail (`msle_smk`), explosions, sparks, the helicopter's
  shadow. They stand at a world position (x, y, height), are drawn in the
  world's layers with Z, play once or loop, can be always translucent
  (`ANITILE_ALWAYS_TRANSLUCENT`), and may be **full colour PNGs** with alpha
  (docs/png-images.md: soft, translucent smoke and fire). Limitation: they are
  **not lit** (shown at full brightness, also at night).
- **Do not use `SmokeEffects.cc`**: it is gameplay smoke (blocks sight, gas);
  visual dust and exhaust must have no game effect.
- **Points from the model** are already exported per frame: the MG muzzle
  per turret frame (`render.json` `mg_muzzle`, `<turret>.muzzle.json`), the
  turret offset per hull frame. The same mechanism gives any point of the
  model (exhaust, track ends) per hull frame.
- **Terrain is known per tile** (`GetTerrainType`: grass, dirt road, paved
  road, sand, water...): dust can depend on the ground.
- **Scale:** the T-55 is drawn at 1.5x: about 42 px per metre across the
  screen. A road wheel of 0.8 m is about 34 px wide in side view but only
  about half as high; a track link (pitch about 0.15 m) is about 6 px.
  **The M1A2 has side skirts**: they hide the upper half of the road wheels;
  what stays visible is the lower wheel rims, the drive sprocket and idler at
  the ends, and the track's lower run and ends.

## 2. Running gear

### Shared method: a "running gear" layer

Re-rendering the whole hull per wheel phase (32 x N hull frames) would break
the one-frame-per-direction hull (offsets, shadow, footprint are per hull
frame) and multiply the biggest picture. Better: **a third layer** between
the hull and the turret:

- `<hull>_trk.png`: 32 directions x N phases, only the running gear's
  pixels, rendered with the hull as a **holdout** (the hull hides what it
  covers, as `render_turret_32.py --mask-part` cuts parts today), cropped
  per frame;
- drawn after the hull, before the turret, with the hull's z-strips (as
  `_rcl`); the hull's own picture keeps a static running gear underneath
  (seen when the layer is off);
- the phase from the **distance driven**: per tank an accumulator
  `phase += distance / pitch * N` updated from the soldier's position
  change each frame (also in real time and while turning in place: the
  track then moves too); stopped = phase kept;
- the shadow does not change (per hull direction, as now).

### Variant A: road wheels only

- **Blender:** each road wheel, sprocket and idler a separate object with
  its origin on its axle; rotation by a driver from one "phase" property;
  N phases per direction such that the pattern repeats (wheel with k bolts
  or holes: one cycle = 360/k degrees; 8 phases usually enough).
- **Work:** model preparation 0.5-1 day (separate the wheels, set origins),
  script `--running-gear` with phases and holdout 1-2 days, packing 0.5 day,
  game layer + phase 2-3 days. About **4-6 days** once, then about 0.5 day
  per vehicle.
- **Look:** at the game's size the wheels' bolts and holes are a few pixels;
  rotating wheels next to a **static track** read as "something moves" but
  the track standing still is the stronger visual cue. **On the M1A2 (and
  the T-90) the skirts hide most of the wheels: the effect is barely
  visible.** Fits trucks, the Hummer, the chopper (wheels in the open).
- **Sync:** exact (phase from distance), wheel radius known.

### Variant B: road wheels and moving tracks

- **Blender, the track:** two ways:
  - **texture scroll (recommended):** the track is a mesh band with a link
    texture (colour + normal map); its UV mapping offset is driven by the
    phase. One cycle = one link pitch, so N phases loop seamlessly. Cheap
    to make and enough at 6 px per link;
  - links as geometry (an Array of one link on a closed Curve, the curve
    offset driven): exact, heavier to model and render, no visible gain at
    the game's size.
  - The wheels as in A, their angle tied to the same phase:
    `angle = phase * pitch / r` (the same distance for wheel and track).
    One cycle of N phases is one link pitch: the wheels turn by pitch / r
    per cycle, not by a symmetric step of their pattern; at 1.5x the error
    is under a pixel (or choose N cycles that match both).
- **Work:** as A plus the track band and its UV scroll: about 1-2 days more
  in the model (if the bought / made Abrams model has tracks as one solid
  mesh, it must be rebuilt as a band; if as separate links, they can be
  replaced by the band). About **6-9 days** once, then about 1 day per
  tracked vehicle.
- **Look:** clearly better: the lower track run and its ends moving under
  the skirts is what the eye catches on a tank; this is what makes the M1A2
  read as driving.
- **Sync:** the same accumulator; the track and the ground move by the same
  distance, so the track looks "laid on the ground" (no slipping), provided
  pitch and the hull's scale match the render (both come from the model).
- **Turning in place:** both tracks really move in opposite directions; one
  layer cannot show that. Options: advance the phase on turning too (looks
  fine at this size), or two layers (left, right) with their own phase
  (double the work, little gain). Recommended: one layer.

**Recommendation: B with a texture-scrolled track, one layer, N = 8 phases.**
Model requirement for the M1A2 (decide before modelling): tracks as separate
objects (band with a link texture), wheels / sprocket / idler as separate
objects with axle origins, skirts as part of the hull.

## 3. Exhaust smoke

- **As world particles, not a layer on the tank.** A puff spawned at the
  exhaust stays where it was born while the tank drives away: a trail. A
  layer drawn with the tank would drag the smoke along. Animated tiles do
  exactly this, with Z, and a round puff needs **no 32-direction art**: only
  its spawn point depends on the hull direction.
- **Points:** an empty (Blender object) at each exhaust outlet; the render
  script exports its screen position and height per hull frame (as
  `mg_muzzle`) to `<hull>.points.json` (exhaust, plus the track points of
  section 4); the game converts it into a world position.
- **Pictures:** a puff flipbook, full colour PNG with alpha (e.g. 8-12
  frames, 24-48 px, growing, rising, fading), drawn with png.json durations;
  made once in Blender (a smoke volume or noise-textured sprite rendered with
  our camera) or from a licensed flipbook. Kinds per vehicle in its
  vehicles.json "tank" block: diesel (T-55, T-90: dark grey puffs, a black
  burst when starting off) or **turbine (M1A2: hot, nearly clear exhaust:
  a faint light-grey haze, at most)**.
- **Timing:** one puff every 150-300 ms while driving (more when starting
  off), none standing still (or a rare one idling), at most a few alive per
  tank.
- **Night:** animated tiles are not lit: a grey puff would shine at night.
  Needed: shade the puff by its tile's light (the RGBA shades used for
  characters), a small change in the animated tile drawing.
- **Work:** points export 0.5 day, puff art 1-2 days, game (spawner, points
  file, shading) 2-3 days. About **4-6 days**, then data only per vehicle.

## 4. Dust while driving

- The same particle system as the exhaust: puffs spawned at the **rear
  ends of both tracks** (2 points per hull frame, from empties in the
  model), every 100-200 ms while driving, more with speed.
- **Ground:** by `GetTerrainType` of the spawn tile: dirt / sand / dry
  ground = brown-yellow dust; grass = little or none; paved road = none or
  a faint grey; water = none (a splash could come later).
- **Pictures:** 1-2 dust flipbooks (low, wide, settling, 12-16 frames,
  alpha), drawn translucent; colour by terrain via two or three variants.
- **Work:** on top of section 3: 1-2 days art, 1 day code. Shared spawner.

## 5. Dust at the cannon shot

- At the moment of the shot (the same time as the flash and the recoil:
  `TankTurretFlashTime` gives ms 0 for all three) spawn a short **blast
  dust**:
  - a wide puff under the muzzle (the barrel's ground point, from the
    turret's muzzle point per turret frame, already exported), pushed in
    the firing direction;
  - and 4-6 smaller puffs around the hull (points on the footprint's
    edge), fading in 0.5-1 s.
- World particles again: they stay on the ground while the tank, pushed by
  the recoil, comes back; no per-direction art (puffs are round; a flipbook
  stretched along the barrel could come in 8 directions if wanted).
- Terrain dependent as in section 4 (no dust on asphalt, spray on water
  later).
- **Work:** 1 day art (shares section 4's dust), 1 day code.

## 6. New muzzle flash

What the current one is: the turret layer `<turret>_fla`, 32 directions x
6 frames cut from the classic `TNK2_SHT` (turret_flashes.py
`--flash-from`), palette STI, 60-80 ms per frame.

### Options

| Method | Quality | Work | Remarks |
|---|---|---|---|
| **Blender, rendered in the tank's scene** | high | 2-4 days | emissive fire shapes (cones / star, noise textures, animated over 6-10 frames) plus a short smoke volume, attached to the muzzle empty; rendered with the game camera in all 32 turret directions in one run; correct perspective and length per direction |
| Blender particle system | medium-high | 3-5 days | sparks / embers as particles; fine for sparks, poor for the fireball itself at this size |
| Mantaflow fire simulation | high but slow | 5+ days | simulation per direction or one simulation rotated; heavy to bake, hard to control at 40-80 px |
| Licensed 2D flipbook (VFX sprite sheet) or EmberGen | high | 1-2 days | a side view flipbook mapped onto 32 directions (rotated, foreshortened); good fire, weaker perspective for directions toward / away from the camera |
| Hand-drawn 2D | depends | 2-5 days | 32 directions by hand is the problem |

**Recommendation: Blender in the tank's scene**, as a separate render pass
of the turret (only the flash object visible, film transparent, emission
with EEVEE bloom off), packed as **full colour RGBA** `<turret>_fla.png`
with png.json durations (the existing flash layer already draws RGBA,
unshaded, with z-strips). Split the effect in two:

- **the flash** (fire, 100-200 ms) = the turret layer, moves with the turret
  and the recoil, perfect sync for free;
- **the muzzle smoke** after it (1-2 s) = world particles of section 3 at
  the muzzle point, so it stays in the air while the tank drives on (firing
  while moving).

Optionally sparks as a few particle frames in the same pass.

## 7. Where in the pipeline

| Element | Model (before modelling the M1A2) | Blender render (`tools/blender`) | Packing | Game code | Data |
|---|---|---|---|---|---|
| Running gear B | tracks as a UV-scrolled band, wheels / sprocket / idler separate with axle origins, a "phase" property driving all | `--running-gear N` pass, hull as holdout | `<hull>_trk.png` (32 x N) | running gear layer + phase accumulator | pitch, N in vehicles.json |
| Exhaust | empties at the outlets | export points per hull frame | `<hull>.points.json` | particle spawner, shaded anitiles | kind, rate in vehicles.json |
| Track dust | empties at the track ends | same export | same file | same spawner, terrain choice | rate, kinds |
| Shot dust | (muzzle empty exists) | turret muzzle points (exist) | (exists) | spawn at shot time | on/off, size |
| Muzzle flash | muzzle empty, flash object in the scene | flash pass, 32 turret dirs x frames | RGBA `<turret>_fla.png` + durations | none (layer exists) | durations in png.json |

**What must be decided before the M1A2 model is made:** the empties
(exhaust, track ends, muzzle, MG, turret ring), the tracks and wheels as
separate, rigged parts with a single phase property, and the flash object.
These fit the vehicle manifest of variant D (docs/3d-model-support-analysis.md):
the render scripts would read the empties from the .blend instead of the
values measured by hand in `MODELS` today.

## 8. Performance

- **Running gear layer:** one more blit per visible tank per frame (as the
  turret); a moving tank is redrawn every frame anyway. Memory: 32 x 8
  cropped frames of only the running gear, a few hundred KB per tank.
- **Particles:** each puff is a small RGBA blit (24-64 px) with alpha
  blending; with a cap of about 10-20 alive per tank the cost is far below
  one explosion. Their dirty rectangles add redraw area; cap the count and
  skip spawning off screen.
- **Muzzle flash RGBA:** blending instead of palette blit, only for 6-10
  frames per shot: negligible.
- **Shading the puffs at night:** a per-pixel colour scale, as for RGBA
  characters; cheap at this size.

## 9. Reuse for other vehicles

- The running gear layer + phase: every tank (T-90, Abrams, T-55 if
  re-rendered) and every wheeled vehicle (Hummer, trucks, the chopper:
  rotating wheels, variant A) by data.
- The particle spawner + points file: exhaust, dust and shot dust for any
  vehicle; puff pictures shared by all, kinds chosen per vehicle.
- The flash pass: every gun (the Hummer's MG has its own `_mgf` already).
- All of it hangs on the vehicle's look in vehicles.json, as the four tanks
  and the Hummer do now: no code per vehicle.

## 10. Summary and order of work (proposal)

1. **Before modelling the M1A2:** fix the model requirements of section 7
   (empties, separate wheels and track band, phase property, flash object).
2. Muzzle flash in Blender (no game code, quickest visible gain).
3. Particle system: exhaust + track dust + shot dust (one spawner, points
   export, shaded RGBA anitiles).
4. Running gear layer, variant B (texture-scrolled tracks), synced to the
   distance driven.
5. Then the M1A2 and the T-90 through the same pipeline; the T-55 can get
   the effects by re-rendering (its model has no separate wheels: the
   running gear needs model work there).

Effort in total about 3-4 weeks once (art and code), after which each new
tank needs about 1-2 days of extra work for all of it.

## 11. Decisions (user, 2026-12-12)

All as recommended ("1A, 2A, 3A, 4A, 5A, 6A, 7A"), together with the recoil
and headlight decisions of docs/tank-recoil-and-headlights-analysis.md
section 4:

1. **Running gear: variant B**, wheels and tracks: the track a band with a
   UV-scrolled link texture, wheels / sprocket / idler separate objects;
   the third layer `<hull>_trk.png`, 32 directions x 8 phases; the phase
   from the distance driven.
2. **Turning in place: one layer**, both tracks move together.
3. **Exhaust: world particles**, kind per vehicle (diesel dark puffs for the
   T-55 / T-90, a faint light haze for the M1A2's turbine), more when
   starting off, none standing still.
4. **Track dust by terrain**: dirt / sand yes, grass little, road / water
   none.
5. **Shot dust**: a big puff under the muzzle and 4-6 smaller ones around
   the hull, by terrain, at the flash's time.
6. **Muzzle flash from Blender** in the tank's scene (6-10 frames, 32 turret
   directions, RGBA), the smoke after it as world particles; the same pass
   renders the gun's recoil frames.
7. **Order**: model requirements and the M1A2's preparation in Blender ->
   muzzle flash with the gun recoil -> exhaust and dust (with the shot
   light) -> running gear -> headlights -> the M1A2 in the game.

Still open (for the plan): how lights make the tank easier to spot, whether
enemy vehicles use lights.
