# 3D model support: analysis of the options

Date: 2026-12-12. Branch: `3d_Model_Support` (cut from `ja2master` 30abb4fb2).
Status: **analysis only**, no code changes.

The question: in the long run, is it faster and more efficient to keep
developing the current layered PNG animation system (variant A), or to extend
the engine once with native 3D model support (variant B)? Hybrid options are
included.

The analysis takes into account the engine's current architecture and
everything done on `Additional_Animations` (131 commits beyond `ja2master`,
about 5.3k lines in `src/` and 9k lines in `tools/`).

## 1. How the engine actually renders (decisive for the outcome)

- **Software, 16-bit rendering.** The world is composed in an RGB565 buffer by
  the blitters in `src/sgp/VObject_Blitters.*`. The GPU (`SDL_Renderer`,
  `src/sgp/Video.cc`) only presents the finished frame, scales it and crops it
  for the mouse wheel zoom.
- **The Z buffer is not real 3D depth.** It is 16-bit, but its values are
  isometric levels derived from the tile position (`sZLevel`, z-strips, Z
  sublayers). On top of that come special rules: burning through walls (the
  obscured blitter), shadows that write no Z, dirty rectangles and saved
  backgrounds.
- **Lighting is per tile.** Each tile has a shade level 0-15; objects are
  darkened by shade tables. There is no light direction, no normals, no sun.
- **Game logic never looks at the graphics.** Line of sight, collisions and
  a vehicle's footprint come from JSD structures. Animations are frames driven
  by scripts (`animation-scripts.json`) with events such as "fire at frame N".

Conclusion: a natively rendered 3D model would have to behave exactly like a
sprite: write the same Z values, burn through walls, register dirty
rectangles and use the same shade tables. The engine has no 3D layer that
could simply be switched on.

## 2. What already exists on `Additional_Animations` (investment already made)

- **Camera and scale settings** (`docs/blender-render-settings.md`): the 2:1
  projection, camera 30/45 degrees, 28.28 px per metre.
- **Blender scripts** in `tools/blender/`: `render_tank_32.py`,
  `render_turret_32.py`, `render_vehicle_32.py`, `pack_frames.py`,
  `pack_shadows.py`, plus the tools for flashes, recoil, palette and colour
  matching.
- **In the engine:**
  - hull and turret as two layers, z-strips from the hull's anchor
    (`docs/tank-hull-and-turret-layers-plan.md`),
  - flashes with frame durations from png.json
    (`docs/tank-flash-frame-durations-plan.md`),
  - recoil: the whole tank pushed back plus `_rcl` barrel frames
    (`docs/tank-recoil-plan.md`),
  - the shadow drawn by the game from `_shd` masks
    (`docs/vehicle-code-shadow-plan.md`),
  - day/night darkening (`tank_brightness`, mode "light",
    `docs/tank-night-darkening.md`),
  - the vehicle's look described in `vehicles.json`: four tanks and the
    Hummer share the same code (`docs/four-tanks-plan.md`,
    `docs/hummer-turret-plan.md`).

So the most expensive part of variant A, the engine code, is **already written
and generic**. The first T-55 was expensive because the whole infrastructure
was being built. The next vehicle is mostly art work and running the scripts.

## 3. Comparison

| Criterion | A: layered PNG | B: native 3D |
|---|---|---|
| **Programming effort** | Vehicle code practically done. Left: extras such as tracks, damage, new states. | Very large: model loading, rasterisation, skeletons, Z buffer compatibility, burning through walls, dirty rects, mouse picking, map editor, saves. Roughly **3-6+ months**, high risk. |
| **Time per new vehicle** | Today about 2-5 days (model preparation, render, offsets, JSD, JSON entry). After automation 1-2 days. | A few hours per vehicle, but only after the whole system is built. |
| **Time per new character** | Very expensive: about 150 animation scripts x 8 directions x body types x weapon classes. The SMG alone produced 144 files. | Very cheap in code: the weapon attaches to the hand bone. But it needs a complete rig and **all** JA2 animations in 3D: huge art work. |
| **Engine changes** | Local: `RenderWorld.cc`, `Vehicles.cc`, `vehicles.json`. Already done. | Deep: either a new GPU path next to the software renderer, or a software rasteriser. Touches the renderer, blitters, zoom and the editor. |
| **Animation** | Every new state (open hatch, wreck, spinning wheels) is a new render. Directions are fixed (32), but game logic uses 8 movement and 32 turret directions anyway. | Any state and smooth rotation without re-rendering. |
| **Lighting** | Baked in Blender, plus shade tables and `tank_brightness`. Consistent with the rest of the world, which is baked too. | Full lighting would be **inconsistent** with tiles that only know levels 0-15. In practice it would have to be reduced to the same tables anyway. |
| **Shadows** | A Blender mask, fixed sun direction, like the shadows baked into tiles. Works, game-verified. | Dynamic shadows add nothing: the world has no sun direction. A purely visual gain at the cost of consistency. |
| **Performance and hardware** | The cheapest possible: blitting ready frames. Memory of a few hundred KB to a few MB per vehicle (e.g. `tnk3_rot.sti` about 430 KB, the turret about 150 KB). | GPU: negligible rendering cost, but expensive data transfer between GPU and CPU (the buffer and Z live on the CPU). Software rasteriser: about 1-5 ms per model on every change; a problem with many moving units without a cache. |
| **Visual quality** | Fits JA2 best: rendered 4x larger and scaled down, palette and colours matched by hand, game-verified. | Risk of a foreign look: sharp edges, different colour grading. Pixel-art shaders and palette quantisation would be needed, i.e. redoing what the scripts do today. |
| **Further development** | Scales linearly with the number of assets. Limit: the number of combinations (states x directions x layers). | Best flexibility, but the engine becomes a 2D/3D hybrid, harder to maintain and to merge with upstream. |

## 4. Hybrid options

### C: sprites baked at run time (runtime impostors)

- The engine loads a glTF model (e.g. the light single-header cgltf library).
- On first use of a direction or frame it renders the model on the CPU with
  our 30/45 degree camera into an RGBA buffer with a mask; the result goes
  into a cache.
- Drawing then goes through the **existing** blitters
  (`Blt32BPPDataTo16BPPBufferShadeZStrips`), with the same z-strips, shade
  tables, shadow mask and darkening.
- The rest of the engine and the game logic stay unchanged. It is our current
  PNG path with the render moved from Blender into the game.
- **Cost:** vehicles (rigid parts: hull, turret, wheels) about **4-8 weeks**.
  Skeletal characters: more weeks, plus art work.
- **Gain:** any states (hatches, tracks, damage) and the weapon in hand
  attached to a bone. The quality is lower than Blender's Cycles/EEVEE, since
  a simple rasteriser has no comparable lighting or AO; baking AO and lighting
  into textures works around that.

### D: automated variant A (the most cost-effective now)

- One manifest file per vehicle: model, scale, parts, cannon and MG points,
  palette and colours, brightness.
- One command `.blend -> PNG -> sheets -> shadows -> JSD -> vehicles.json
  entry`, plus an automatic preview for checking.
- **Cost:** about **1-2 weeks**. The next vehicle drops to about 1 day.
- A cheap addition: a normal map pass rendered from Blender. The blitter could
  then light the vehicle directionally from flares and explosions: part of the
  benefits of 3D without rasterisation.

## 5. Cost-effectiveness (break-even)

- The extra cost of C over D: about 25-35 working days.
- C saves about 0.5-1.5 days per vehicle against a well-automated A.
- **Break-even at about 20-40 new vehicles.** With a few to a dozen planned
  vehicles (T-90, Abrams, Hummer versions, trucks) C does not pay off.
- Characters differ: there are many times more combinations (animations x
  directions x body types x weapon classes), so C could pay off there. The
  condition is a ready, rigged merc model with the full set of JA2 animations.
  That is a decision to change the look of the whole game, not a technical
  one; note that assault rifles deliberately keep the original animations.
- Full variant B does not pay off in any realistic scenario: it costs the
  most, breaks the consistency of lighting and shadows with the 2D world and
  moves the project furthest from upstream.

## 6. Recommendation

1. **Now:** stay with A and implement D (automation and a vehicle manifest).
   It cuts the cost of every next vehicle fastest and risks nothing that
   works.
2. **Later, conditionally:** if 3D characters or vehicles with many moving
   parts (tracks, hatches, damage) appear, build a C prototype for one
   vehicle, behind a `game.json` switch. Measure frame time, look and work
   cost before deciding.
3. **Do not** implement full variant B.

## 7. Prerequisite

`3d_Model_Support` was cut from `ja2master` without the work on
`Additional_Animations`. Both D and C need the layer and shadow code, so
`Additional_Animations` must be merged into `ja2master` (on the user's
command, per the workflow) before any implementation here.
