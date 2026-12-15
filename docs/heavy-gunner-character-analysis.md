# A new heavy minigun character: analysis of the art pipeline

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **analysis only**,
no code or data changed.

The request (user, 2026-12-12): a new soldier character, set up like the
Elite Heavy enemy and the Elite Heavy militia (`SOLDIER_CLASS_ELITE_HEAVY`,
`SOLDIER_CLASS_ELITE_HEAVY_MILITIA`), always the `BIGMALE` build, armed only
with the M134 minigun (item 2005), with its own minimal animation set made
by our Blender pipeline (prone throw, tanks): walk, idle and firing in 8
directions; no run, crouch, prone, crawl, jump, throw or hit reactions; its
death made of existing pictures (`ZGRAV_C.sti` + `BOD_BLOW.STI`); as big as
the engine allows; a massive armoured suit, a big ammunition backpack, the
minigun held level at the hips with both hands, optionally an ammunition
belt from the backpack to the gun.

The question: how to make the model and its animations (variant A: one
complete model; B: independent layers as the tanks; C: something else).

## 1. Facts from the engine and from earlier work

### Size: about 1.3 times a big male, at most

The earlier analysis in this chat (the bullet heights) found:

- A soldier's body for bullets is its structure file (JSD) of the stance: at
  most one storey, 4 levels of 64 units (256 units). The engine has no
  soldier structure taller than one storey on one tile.
- The heights a bullet flies at and the hit zones are constants for all
  human bodies (`LOS.h`, `LOS.cc`): standing head 175, torso 127, legs 47;
  above 159 a hit is the head, below 95 the legs.
- So **about 1.3 times a big male's height (head about 228 units) still fits
  under 256** and needs only data: the bigger pictures plus, for correct hit
  zones, the body's own head / torso / legs / eye heights (a small table per
  body type, e.g. in JSON) and a taller standing JSD. Above that (2 times:
  about 380 units) it is a deep engine change (structures, line of sight,
  roofs).
- Big male's pictures today (`M_R_STD.STI`, `M_R_WALK.STI`): 62-74 pixels
  high with the shadow, 26-42 wide; at 1.3 times about 80-96 pixels high.
  The minigun and the backpack make the frames wider, which costs nothing.
- Without the per-body heights the character still works: it is hit as a
  big male (a head shot lands at its upper chest). Acceptable for a first
  version, the table is the second step.

So the recommendation stays **1.3 times** (the same factor the tanks
settled on, 2026-12-12), from the model's height at render time.

### A body type with few animations already exists: the robot

`ROBOTNOWEAPON` maps only 10 animation states (`Animation_Control.cc`
2364-2373: breath, walk, hit, die, shoot, burst) and 48 `AM_A_ROBOT` checks
keep it out of stances, running, climbing and the like. The new character
follows the same pattern:

- its own body type (appended, as the four tanks were: enums, body schema,
  AP table, walk speed, surfaces, corpse, switch cases, editor);
- `gubAnimSurfaceIndex[new][state]` only for STANDING (idle), WALKING and
  the shooting states; every other state the game may ask for (running,
  stance changes, hits, falls, doors, pick up, climbing) is either refused
  before it starts (the robot's checks) or redirected to idle / walk;
- the AI must never plan what the body can't do (run, crouch, take cover
  prone, climb, throw): the same guards, plus the Elite Heavy's rule of
  firing its one weapon like a gun and not scavenging.

This engine work is **the same for every art variant**: the choice of A, B
or C changes only how the pictures are made.

### Death from existing pictures

`BODYEXPLODING` (`bod_blow.sti`, corpse `EXPLODE_DEAD`) already exists for
the human bodies; `ZGRAV_C.sti` is a tile-cache explosion. Death = start the
explosion tile animation at the character's tile and play `BODYEXPLODING`
(or only the explosion and the exploded corpse). No new pictures.

### The pipeline we already have (proven in the game)

- Characters (prone throw, 2026-12-11): rig.py (decimate, 19-bone
  armature, automatic weights), classify.py (palette zones), render with
  the game's camera at 4 times, pack to PNG + mask + png.json, shadow pass.
- Vehicles (tanks, 2026-12-12): one model cut into parts, separate passes
  (hull, turret, flash, recoil, running gear, lights, shadow), packers that
  share one palette, `.muzzle.json` muzzle points for bullets and flashes.

### One aiming zone, "Body" (user's question, 2026-12-12)

Can the whole character be one target, the cursor always showing "Body",
bullets flying high enough to hit the middle of the bigger body, and the
damage that of a torso hit? **Yes, with small changes keyed to the new body
type; every other body works as now.** The engine already has such an
exception: a crow always shows one hit text and is always aimed at one part
(`UI_Cursors.cc`).

Today one value, the aim location, decides four things at once; for the
new character they are separated:

| | Today (head) | The new character |
|---|---|---|
| Cursor text | Head | **Body**, anywhere on the figure |
| Height the bullet flies at | 175 (head) | its own height (see below) |
| Chance to hit | head penalty (3 % per 10 tiles) | **as the torso, no penalty** |
| Part hit | from the bullet's height (above 159: head) | **always the torso** |
| Armour and damage | helmet, head multipliers | **vest, torso damage** |
| Head-only effects | exploding head, harder criticals | none |

Copying the head aim's logic as it is would bring the head's chance-to-hit
penalty along and make the big figure harder to hit. So: aim at the torso
(no penalty, vest, torso damage) and only **raise the bullet's height** for
this body.

The height: instead of a fixed 175, the body's own value in the data (e.g.
game.json), the middle of its torso at its picture's scale: 127 x 1.3 =
about 165 at 1.3 times, about 190 at 1.5 times; it must stay under 256 (one
storey). So the bullets hit the middle of the torso at any scale of the
pictures.

The changes:

1. `UI_Cursors.cc`: for this body the aim is always the torso, the text
   "Body" (a new string in every language).
2. `LOS.cc`, the target height of a torso shot: the body's own height
   instead of the usual torso height.
3. `LOS.cc`, the part hit: always the torso for this body, whatever the
   bullet's height.
4. `Weapons.cc`, the AI's choice of a head shot: always the torso against
   this body, so the AI plays by the player's rules.

Each is a short condition on the body type. Best done in stage 1 (the
engine skeleton with placeholder art), so the bullets' height can be checked
in the game on the enlarged figure at once.

This also changes the size question of section 1: with one zone and its own
bullet height the hit zones no longer limit the picture's size; what is
left above 1.3 times is visual only (a sprite taller than a storey can show
over roofs and upper floors and overlap tall objects badly, the eyes stay
at a big male's height): 1.4-1.5 times is an acceptable compromise, about
2 times is not without engine work.

## 2. The three variants

### A: one complete model (body, suit, backpack, gun and belt welded)

- An image-to-3D generator (Meshy) or a sculpt gives one mesh with the gun
  fused into the hands and the backpack into the back.
- Rigging such a mesh is the hardest case: automatic weights spread the
  gun's and the backpack's vertices over the arm and spine bones, so the
  gun bends and stretches with the wrists while walking, the backpack
  wobbles with the shoulders. Fixing it means painting weights by hand
  (the gun 100 % to one bone) on a mesh of 100-200 k triangles.
- Auto-riggers (Mixamo, Meshy's own) fail or misplace joints when the hands
  are closed round an object in front of the hips; they expect open hands
  away from the body (our own model requirement, 2026-12-11).
- Rendering is simple: one render per frame, correct occlusion.
- Changing anything later (another gun, a bigger backpack) means a new
  model and a new rig.

### B: independent layers in the game (body, suit, gun with backpack)

- Three models, three sets of renders, drawn over each other by the game,
  as the tank's hull, turret and running gear.
- The tank's layers work because they are **rigid parts turning about one
  axis**: the turret's place is one offset per direction. A walking body is
  not: every frame of every direction needs the gun's and the backpack's
  place, and their order in depth changes by direction and by frame (the
  backpack is behind the body facing the camera, in front of it facing
  away; the gun crosses the legs and the arms cross the gun).
- A suit as a layer over a body is the worst part: two skinned meshes on
  one rig always pierce each other at the joints, and drawn as two sprites
  the body shows through the suit's edges. A suit that covers the body
  should simply be the body.
- The engine draws soldiers as one picture (one Z value, one shadow, one
  hit rectangle for the cursor). Layered soldiers would need new drawing
  code with per-frame depth order: the tank layer code does not cover it.
- Its only gain, changing a layer without the others, buys nothing here:
  the character has one fixed weapon and one look.

### C (recommended): separate source models, rigged once, rendered as one

The best of both: the parts stay separate **in Blender**, the game gets one
finished picture per frame, as for every other soldier.

1. **Body in its suit**: one mesh, the armoured suit is the body (no man
   under it), A-pose, open hands, no gun, no backpack. This is the only part
   that is rigged and weighted, and it is the easy case for rig.py or an
   auto-rigger (Mixamo / Meshy give walk and idle motions for free, which
   can be retargeted to our armature).
2. **Backpack**: a rigid model parented to the spine bone (Child Of), no
   weights.
3. **Minigun M134**: a rigid model parented to a "gun" bone (or an empty)
   at the hips; the hands follow it by IK (two hand targets on the gun's
   grips), so whatever the walk does, the hands stay on the gun and the gun
   stays level. The barrel cluster is its own object: it spins in the firing
   animation by a simple rotation.
4. **Ammunition belt** (optional): a curve between a hook on the backpack
   and a hook on the gun's feed, with an array of link meshes along it; it
   follows both ends by itself, no animation work.
5. **Animations**: idle = a slow breath on the spine and a small sway of
   the gun bone (8-12 frames, looping); walk = a heavy, short-step walk
   (retargeted or keyed, 10-12 frames as big male's 12); firing = the idle
   pose braced, the gun bone shaking with the recoil, barrels spinning,
   muzzle flash (6-8 frames, looping while the burst lasts).
6. **Render**: one pass per frame with everything, 8 directions at the
   game's camera (our character camera: ortho 60/45 degrees, 4 times, scale
   1.3), plus the shadow pass and a flash pass (the flash as its own layer
   or baked in, see below), the muzzle points per frame into a
   `.muzzle.json` (bullets from the muzzle, as for the weapon class files).
7. **Pack**: as the prone throw (PNG + png.json; one own palette for the
   character, no palette zones: it never changes skin or clothes colours).

Why C is the simplest:

- **Model**: three simple, separate models instead of one hard welded one;
  each can come from a generator or a store, and the gun and the backpack
  can be replaced at any time without touching the rig.
- **Rigging**: only the body, in the easiest pose (A-pose, open hands);
  rigid parts need no weights at all.
- **Synchronisation**: none to do: Blender's parenting and IK keep the
  parts together in every frame; occlusion and shadows are right by
  construction.
- **Quality**: one render of the whole scene per frame, the same lighting
  on every part, anti-aliasing across the parts' edges.
- **Engine**: one picture per frame, the soldier drawing as it is; only the
  new body type, its states and its AI limits (needed in every variant).

## 3. Comparison

| | A: one welded model | B: layers in the game | C: separate models, one render |
|---|---|---|---|
| 3D models | One, hardest to get right (gun and hands fused) | Three, plus their fit to each other | Three simple ones (body+suit, backpack, gun), each replaceable |
| Rigging | Hard: hand-painted weights to keep the gun rigid | Body and suit both skinned, pierce each other | Easy: only the body, A-pose; props parented, hands by IK |
| Synchronisation | Not needed | Per frame and direction: place and depth order of each layer | Not needed (Blender keeps the parts together) |
| Quality | Good, if the weights are right | Risk of seams and wrong order at the layers' edges | Best: one lit scene per frame |
| Engine | One picture: as any soldier | New layered soldier drawing (does not exist) | One picture: as any soldier |
| Changes later | New model and rig | Swap a layer (no gain here) | Swap a prop, render again |
| Work (art) | High | Highest | Lowest |

## 4. Recommendation and stages

**Variant C.** Proposed stages (each checked in the game, as before):

1. **Engine skeleton with placeholder art**: the new body type (BIGMALE
   based, its own surfaces), its classes (enemy and militia, as Elite
   Heavy), the M134 only, the robot-like limits of states and AI, the
   death (ZGRAV_C + body explosion); placeholder pictures scaled from big
   male's standing / walking / firing files at 1.3, so the rules can be
   tested before the art exists.
2. **Model requirements** (for the user's or a generator's models): body in
   the suit, A-pose, open hands, one closed mesh 50-200 k triangles, plain
   materials; the M134 and the backpack as separate models with marked
   grips, feed and hook points; sizes in metres.
3. **Blender**: rig the body (rig.py), parent the props, IK hands, the belt
   curve; key or retarget the three animations; a preview of all 8
   directions.
4. **Render and pack**: the three animations x 8 directions at 1.3, shadow,
   flash, muzzle points; install and replace the placeholders.
5. **Hit heights per body** (optional, the first analysis's table): head /
   torso / legs / eye heights for the new body and a taller standing JSD.
   With the one "Body" zone (section 1) only the eye height and the JSD are
   left of it; the zone itself belongs to stage 1.

### Size tests in the game, 1.3 to 2.0 times

Once the 3D models exist, the size is chosen in the game as the tanks' was
(1.5 -> 1.4 -> 1.3, 2026-12-12): render once, pack many times.

1. Render the animations once with room for the biggest size tried: 4
   times the biggest version (for 2.0 times: 8 times big male's size), so
   every version is scaled down, never up, and 2.0 is as sharp as 1.3.
2. Pack the same render at 1.3, 1.5, 1.7 and 2.0 (`--scale`), minutes each,
   no Blender; each version in its own folder, so going back takes a
   minute.
3. Each version in the game: replace the files, restart.

What follows the size: the "Body" bullet height (section 1) in game.json,
set to the torso's middle for each scale (about 165 at 1.3, about 190 at
1.5, at most 255 at 2.0; one number and a restart); the muzzle points
(scaled by the packing, as the tanks'); the structure stays one storey
(256 units), which blocks nothing with one zone. No engine limit stops 2.0:
about 125-150 pixels high, and a soldier's frame is drawn whole (no depth
strips as the tanks' layers have). The visual limits of section 1 (over
roofs and floors, overlapping tall objects) are what these tests show.

Even earlier, in stage 1: big male's present pictures enlarged 1.3 to 2.0
times as the placeholders (blurred, but enough to judge the proportions
against buildings before the models exist).

Open decisions for the user before stage 1: the character's name; enemy
only or also militia (and how it is obtained: promotion, purchase, a
progress level); its stats and price; whether the muzzle flash is drawn in
the frames or as a separate layer (in the frames is simpler, a layer allows
a long, bright, modern flash as the tanks have).
