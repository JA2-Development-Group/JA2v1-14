# Tank recoil and headlights: technical analysis

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **analysis
decided** by the user 2026-12-12 (section 4), no code changes (written in
Remote Control mode).

Two questions before the M1A2 Abrams pipeline is planned:

1. the recoil at a cannon shot: keep it in the game code, or render it in
   Blender?
2. headlights: game lighting of the tiles in front of the vehicle, a picture
   layer rendered in Blender, or both?

Each with: realism, work, performance, sync with the new muzzle flash and
the shot dust (docs/tank-running-gear-and-effects-analysis.md), the step of
our pipeline, reuse for other tanks and vehicles, all 32 hull directions.

## 1. Recoil

### What the game does now (docs/tank-recoil-plan.md)

- At a cannon shot the hull, turret and flash are drawn pushed away from the
  barrel: `TankRecoilOffset` (Soldier_Control.cc) from the shot's time
  `gTurretFlashStart`, the curve `TankRecoilDistance` (out in `back` ms,
  held `hold` ms, back in `return` ms, eased), the direction from the
  turret's direction (`TankRecoilScreenOffset`); game.json `tank_recoil`
  `{ "distance": 3, "back": 60, "hold": 40, "return": 300 }`.
- The barrel itself recoils in its own frames `<turret>_rcl` (32 directions
  x N frames, png.json durations), drawn instead of the turret while they
  last; made by `tools/tank_placeholders/turret_recoil.py`.
- The flash, the recoil and the barrel frames all start from the same
  moment (`TankTurretFlashTime`): they are in step by construction. The
  shadow moves with the tank (docs/vehicle-code-shadow-plan.md, S8).

### What a real tank does

- The **gun** recoils inside the mantle (the M1A2's 120 mm about 30 cm) and
  runs back out: this is the clearly visible part.
- The **hull rocks** on its suspension: the side facing the barrel lifts,
  the opposite side squats, a degree or two, then it settles in about a
  second with a little bounce. The tank does not slide back on the ground.
- The **turret** rocks with the hull.

### Options

| | A: in the game code (now) | B: baked in Blender | C: hybrid (recommended) |
|---|---|---|---|
| What | the whole tank drawn shifted 3 px from the barrel + `_rcl` barrel frames | the hull and turret rendered rocking: frames per phase | Blender renders what only a model can show (the gun sliding back, the hull's pitch), the game keeps the timing and the shift |
| Realism | medium: a sliding tank, not a rocking one; the barrel frames are good | high for the hull's rock and the gun | high where it shows, at a small cost |
| Frames | none extra (`_rcl` 32 x N) | the hull's rock depends on the **turret's** direction, not the hull's: 32 hull x 32 turret directions x N phases = thousands of frames, plus the turret tilted with the hull: **not practical** | `_rcl` from the model (32 x 6-8); optionally a hull "rock" layer of 32 hull directions x 3-4 phases for the 8 main firing sides (see below) |
| Work | done | very large (render time, sheet sizes, code for the combinations) | `_rcl` from Blender 1 day; rock layer 3-5 days (optional) |
| Performance | nothing | big sheets, memory | as now plus a few small frames |
| Sync with flash / dust | exact: one start time, game.json tempo | exact only if every effect is baked at the same frame rate; changing the tempo means re-rendering | exact: the game starts all of them at the same time; Blender only gives the frames |
| Reuse | any vehicle with a turret, by data | per model | any vehicle; the rock layer only where wanted |

### Recommendation: C, in this order

1. **Keep the game's timing and shift** (game.json `tank_recoil`), but tune
   it toward a rock instead of a slide: a shorter distance (1-2 px) with a
   vertical part (the far side lifting reads as a rock at this size), and a
   small bounce on the way back (one more term in `TankRecoilDistance`).
   Cheap, universal, all 32 turret directions by formula.
2. **Render the gun's recoil in Blender** instead of `turret_recoil.py`:
   the gun as a separate object in the model (already in the model
   requirements: turret and gun cut apart), slid back along its axis over
   6-8 frames, rendered in all 32 turret directions in the same pass as the
   new muzzle flash, packed as `<turret>_rcl.png` with png.json durations.
   The flash and the gun frames come from one Blender timeline, the game
   starts both at the shot.
3. **Optional later:** a hull rock layer (`<hull>_rck`, hull pitched back
   and forward by 1-2 degrees in 3-4 phases, 32 hull directions), the game
   choosing the pitch from the angle between the hull and the turret
   (cos/sin of the difference: firing over the front = the front lifts,
   over the side = roll, shown as the nearest of the rendered tilts). Only
   if step 1 does not look good enough.

The dust at the shot (world particles, the effects analysis, section 5) is
spawned at the same moment and stays on the ground while the tank rocks:
nothing to sync beyond the start time.

**Pipeline step:** model preparation (gun separate, pivot at the trunnion),
the Blender flash pass (gun recoil frames rendered with the flash), game.json
tuning. No code for B.

## 2. Headlights

### What the engine offers

- **Lights are tile lighting.** Light templates (`.LHT` files, Lighting.cc)
  are rays cast from an origin; walls and structures stop them; the light
  raises the shade level of the tiles it reaches (`LightSpriteCreate`,
  `LightSpritePosition`, `LightSpritePower`). Mercs carry such a light at
  night (`CreateSoldierLight`, "Light2"..."Light4", moved with the merc);
  a gun's muzzle flash briefly creates `L-R03.LHT` one tile ahead
  (Soldier_Ani.cc, code 441); explosions `L-R04.LHT`.
- **Light matters to the game:** the light level of a tile changes how far
  and how well it is seen at night. A lit area in front of the tank shows
  enemies there to the crew, and a tank with its lights on is easy to see.
- Only round (omni / elliptical) templates are built in code today
  (`LightCreateOmni`, the ray casts in Lighting.cc); a cone is not, but the
  same ray casting can build one (rays only within an angle).

### Options

| | A: game lighting only | B: Blender picture layer only | C: hybrid (recommended) |
|---|---|---|---|
| The ground ahead | lit by a cone light (tiles, rays), stopped by walls, lights mercs, items and walls in it | a painted bright cone over the ground: not stopped by walls, drawn over things it should not cover, does not light mercs or objects, wrong on slopes and roofs | the cone light of A |
| The lamps on the vehicle | not visible (the tank itself is only shaded) | glowing lamps, correct in each of 32 directions, hidden when facing away | the lamp glow from Blender of B |
| Game effect | yes: visibility at night, realistic | none (only a picture) | yes, as A |
| 32 directions | the cone's direction by angle (32 templates, built at start and kept) | 32 frames | both |
| Work | cone template + vehicle light + on/off: 3-5 days | lamp pass 1 day, layer drawing 1 day; the ground cone gives a poor result | about 5-7 days together |
| Performance | a light moved per step, as a merc's light; the tiles it changes are redrawn; one or two cones per vehicle is fine | one small blit | both, small |

### Recommendation: C

- **The lamps' glow: Blender.** Empties at the headlights (and tail
  lights) in the model; a "lights" pass renders only the glowing lamp lenses
  and a small halo (emission, hull as holdout, so a lamp facing away is
  hidden), 32 hull directions, one frame each, packed as RGBA
  `<hull>_lgt.png`; drawn like the flashes: on the hull's anchor, with the
  hull's z-strips, **unshaded** (they shine at night), only while the lights
  are on. The same pass can render brake / tail lights.
- **The light on the ground: the game's lighting.** A cone light template
  built in code from the existing ray casting: origin at the lamps' tile
  (from the exported lamp points per hull frame), direction = the hull's
  direction (32 angles), length about 8-12 tiles, half-angle about 20
  degrees, intensity falling with distance; one template per direction,
  built once and kept. The vehicle owns a light sprite (as a merc's light),
  moved and turned with the hull, switched on and off.
- **Optional:** a faint RGBA beam in the air (dust in the light) as another
  Blender frame set; at this size probably not worth it.
- **Switching:** a key or a button in the vehicle's panel, the state saved
  with the vehicle (a save format change = a new game, no compatibility
  work); automatically off by day (as the merc lights use
  `MIN_AMB_LEVEL_FOR_MERC_LIGHTS`). A game.json switch to turn the whole
  feature off.
- **Gameplay:** decide whether lights make the tank easier to spot (realistic,
  a trade-off for the player) and whether enemy vehicles use them.

**The shot's flash of light:** the tank's cannon shot should light the
surroundings briefly as a merc's shot does (`L-R03`), bigger (`L-R04` or a
new template), at the muzzle, at the shot time: one call next to the flash
start; in step with the muzzle flash, the recoil and the dust by the same
start time.

**Pipeline step:** model requirements (lamp empties, lamp lens objects
with an emissive material), the Blender "lights" pass next to the flash
pass, packing (`<hull>_lgt.png`, lamp points into `<hull>.points.json`),
then the game (cone templates, vehicle light, toggle, drawing the lamp
layer, the shot light).

## 3. Summary

| Element | Blender | Game code | Universal |
|---|---|---|---|
| Recoil, gun | `_rcl` frames from the model with the flash pass | exists (timing) | every turreted vehicle |
| Recoil, hull | optional rock layer | tune game.json curve: shorter, vertical part, bounce | every vehicle, by data |
| Headlight lamps | `<hull>_lgt` lamp glow, 32 directions | draw the layer while on, unshaded | every vehicle with lamps |
| Headlight beam | — | cone light templates (32), vehicle light, toggle | every vehicle |
| Shot light | — | a light at the muzzle at the shot | every gun |

Both additions fit the requirements already listed for the M1A2 model
(docs/tank-running-gear-and-effects-analysis.md, section 7) with three more
items: the gun as a separate object with its pivot, lamp empties, and
emissive lamp lens objects. Everything else is data in the vehicle's
vehicles.json entry and the files next to its pictures, as the layers and
the shadow are today.

## 4. Decisions (user, 2026-12-12)

- **Recoil: C without the hull rock layer.** Keep the game's timing; tune
  game.json `tank_recoil` and `TankRecoilDistance` toward a rock (1-2 px,
  a vertical part, a small bounce); the gun's recoil frames `<turret>_rcl`
  rendered in Blender in the flash pass (the gun a separate object, pivot
  at the trunnion). The hull rock layer `<hull>_rck` is not planned.
- **Headlights: the full hybrid.** Lamp glow from Blender (`<hull>_lgt.png`,
  32 hull directions, unshaded, only while on); the beam as cone light
  templates in the game's lighting (32 directions), a vehicle light sprite
  moved with the hull, a key / panel toggle, saved with the vehicle (new
  game), off by day, a game.json switch; plus a light at the muzzle at a
  cannon shot.
- **Lights make the tank easier to see: yes.** A tank with its lights on is
  lit for the enemy's sight at night (realistic); how exactly (the tank's
  own tile lit, or a sight bonus for the enemy) is settled in the plan.
