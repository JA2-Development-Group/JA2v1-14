# M1A2 Abrams: pipeline plan

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **plan,
decisions P1-P7 all A** (user, 2026-12-12, section 2). Written in Remote
Control mode: no code yet; the next step is stage B1 at the PC.

The whole road from the AI-generated model to the M1A2 in the game, with the
new effects. It follows the decisions already made:

- docs/tank-running-gear-and-effects-analysis.md section 11 (all A):
  running gear with tracks as a third layer, one layer when turning in
  place, exhaust / track dust / shot dust as world particles, muzzle flash
  from Blender, the order of the work;
- docs/tank-recoil-and-headlights-analysis.md section 4 (1B, 2A, 3 yes):
  recoil = game timing tuned to a rock + the gun's recoil frames from
  Blender (no hull rock layer); headlights = Blender lamp glow + a cone
  light in the game's lighting + a light at the shot; lights make the tank
  easier to see.

Everything new is made universal: per-vehicle data in vehicles.json and
files next to the vehicle's pictures, so the T-90, the T-55 (re-rendered),
the Hummer and other vehicles get the same effects later without new code.

## 1. The generated model (measured 2026-12-12)

`E:/ToBeMerged/Anims/VEHICLES/m1a2_abrams/m1a2_abrams.blend` (358 MB):

| | |
|---|---|
| Objects | **one mesh** `Mesh_0`, no parts, no empties |
| Size | 1.90 x 0.78 x 0.85 units (X long, Y wide, Z up), the same 1.9-unit normalisation as the T-55 models |
| Front | the gun points to **-X** (as the T-55: `hull_front_deg` 90 in render_tank_32.py fits) |
| Gun | x -0.95 ... about -0.57 (in front of the hull) |
| Hull | x about -0.57 ... 0.95 (1.52 units), deck and turret up to z about 0.19 |
| Thin vertical objects | z 0.19 ... 0.44, about 0.44 apart in Y: probably the two antennas |
| Mesh | 1 887 387 vertices, **3 775 261 faces** (far too many to edit and render 32 x N times) |
| Material | one Principled BSDF: base colour 4096², metallic+roughness 2048² (Separate Color), normal map 4096² |

Proportions against the real M1A2 (hull 7.93 m, width 3.66 m, height to
the turret roof 2.44 m, length with the gun 9.77 m): scaled by the hull's
length the model is about **4.1 m wide** (+11%) and about **3.1 m high**
(+25%, partly the roof sights and machine guns). The gun's overhang (0.25
of the hull) is right. To be checked against a side and a top drawing in
step B1.

## 2. Decisions

**Decided by the user 2026-12-12: P1 A, P2 A, P3 A, P4 A, P5 A, P6 A,
P7 A** (all as recommended): the tank's tile counts as lit while its lights
are on; player vehicles only; the M1A2 is tank 3 (profile 235, `tnk4_*`),
the T-90 later tank 4; the real size (about 1.23 x the T-55, footprint
about 11 x 6 tiles); proportions corrected in Blender; antennas removed;
the M1A2's renders installed early under tank 3's names for the checks in
the game.

**P1. How lights make the tank easier to see.**
- A: the tank's own tile and the ones next to it count as lit while its
  lights are on (the light sprite's origin on the tank), so the existing
  sight rules see it at night as a lit target; nothing else changes
  *(recommended: uses the existing rules, no new numbers)*.
- B: a sight bonus for the enemy against a tank with its lights on (a new
  number in game.json).

**P2. Enemy vehicles with lights.**
- A: not now; player vehicles only, enemy tanks later with their own
  rules *(recommended)*.
- B: enemy tanks switch their lights on at night as well.

**P3. Which slot the M1A2 takes.**
- A: tank 3 (profile 235, `tnk4_*` files, now a T-55 placeholder);
  the T-90 later as tank 4 (`tnk5_*`) *(recommended: the Abrams is the
  first model ready)*.
- B: tank 4; tank 3 waits for the T-90.

**P4. Size in the game.**
- A: the real size relative to the T-55 (hull 7.93 m against 6.45 m, about
  1.23 x the T-55), a bigger footprint (JSD about 11 x 6 tiles against the
  T-55's 9 x 5, checked in the game) *(recommended: realistic; narrow
  streets become a real limit)*.
- B: the same size as the T-55 (same footprint, easier movement).

**P5. Proportions of the generated model.**
- A: correct them in Blender against drawings (width and height scaled
  separately, about -10% / -20%) before the cut *(recommended)*.
- B: leave the model as generated.

**P6. The antennas.**
- A: remove them *(recommended: thin lines flicker in 32 small frames and
  push the frame's height up)*.
- B: keep them.

**P7. Testing the effects in the game before the M1A2's final stage.**
- A: the M1A2's renders are installed early under the chosen slot's file
  names (data only, as the placeholders now) so every stage is checked on
  the M1A2 in the game; the last stage then only finishes its data
  (name, values, sound, footprint, docs) *(recommended)*.
- B: the effects are checked on the T-55 only, the M1A2 goes into the game
  at the very end.

## 3. Stages

The order of decision 7A. Stages B are Blender work (tools/blender, the
user's .blend files); stages G are game code. Each stage ends with a check
(previews sent to the chat when away from the PC; in the game at the PC)
and a commit on request.

### Stage B1: model clean-up (1-2 days)

1. Keep the generated file untouched; work on a copy
   `m1a2_abrams_work.blend`.
2. Decimate: about 300-500 k faces (the render is about 1100 px wide at 4x
   supersampling; finer detail is lost), keep the UVs; the normal map keeps
   the small detail. Check side by side with the original at the render
   size.
3. Proportions (P5), antennas (P6).
4. De-light: compare the base colour texture with the render light; if the
   AI baked shadows / highlights into it, flatten them (a remove-lighting
   pass in the tool, or levels on the texture) so the shading is not
   doubled.
5. A trial render of 4 directions with render_tank_32.py settings (no
   cut yet) to see size, colours and night look; previews to the chat.

### Stage B2: the cut and the model requirements (2-3 days)

A script `m1a2_split.py` (like split_script_used.py for the T-55), kept in
the model's folder:

1. **Hull / turret / gun:** the turret = the faces above the deck within
   the ring's radius; the gun = the faces in front of the mantlet, a
   separate object with its origin on the trunnion (needed for the recoil
   frames); the cut faces closed (a ring disc under the turret, as the
   T-55's filled hull).
2. **Running gear removed** from the hull mesh up to the skirts: the
   generated tracks and wheels are one welded shape and cannot move.
3. **Empties** (named, parented to their part):
   `muzzle` (gun), `mg_commander`, `mg_loader` (turret roof; the M2 and the
   M240, if both are to fire later), `exhaust` (the rear turbine grille,
   one wide point), `track_L_front`, `track_L_rear`, `track_R_front`,
   `track_R_rear` (dust), `lamp_L`, `lamp_R` (headlights), `tail_L`,
   `tail_R`, `ring` (the turret's axis).
4. **Lamp lenses:** small separate objects at the lamps with an emissive
   material (off in the normal render, on in the lights pass).
5. A new entry `'m1a2'` in render_tank_32.py `MODELS` (front, ring,
   turret axis, muzzle reach) and the turret offsets; the hull and turret
   render (32 + 32), the shadow pass (docs/vehicle-code-shadow-plan.md),
   packing; installed under the slot's names if P7 A.

### Stage B3: the running gear model (2-3 days, before stage G3)

1. Seven road wheels, the drive sprocket at the rear, the idler at the
   front, per side, each a separate object with its origin on its axle
   (taken as instances of one modelled wheel, textured from the generated
   texture or a simple dark rubber / steel material).
2. The track: a band along a curve around the wheels (curve modifier),
   with a link texture whose U offset moves; one custom property `phase`
   (0-1) drives the texture offset and the wheels' rotation by drivers.
3. The skirts stay in the hull and hide the upper run, as on the real tank.

### Stage B4: muzzle flash and the gun's recoil (2-3 days) + G2 (1 day)

1. **Blender:** a flash object at the `muzzle` empty (emissive shapes with
   noise, 6-10 frames), the gun sliding back on its axis (about 0.3 m) and
   out again on the same timeline; rendered in all 32 turret directions,
   the hull as holdout; packed as RGBA `<turret>_fla.png` (flash) and
   `<turret>_rcl.png` (gun frames) with png.json durations.
2. **Game (G2):** the recoil curve tuned to a rock: game.json
   `tank_recoil` gets a vertical part and a bounce (new fields, defaults
   keep today's look until changed); TankRecoilDistance gets the bounce
   term. The flash, the gun frames, the recoil and (later) the shot dust
   start at the same moment (`TankTurretFlashTime`).

### Stage G1: world particles, exhaust and dust (5-7 days)

1. **Particles:** short-lived animated world sprites (RGBA PNG puffs from
   the existing animated tile system: world position, Z, a few frames,
   fading), **shaded by the tile's light** (new: animated tiles are not
   lit today), a cap per vehicle (about 10-20) and in total.
2. **Points:** `<hull>.points.json` from the empties, per hull frame (32),
   exported by render_tank_32.py; the game turns a point into a world
   position at the hull's direction.
3. **Exhaust:** vehicles.json per vehicle `"exhaust": "diesel" | "turbine"
   | "none"`; diesel dark puffs, the M1A2's turbine a faint light haze;
   more when starting off, none while standing.
4. **Track dust:** at the track ends while driving, by `GetTerrainType`
   (dirt / sand yes, grass little, road / water / floor none).
5. **Shot dust:** a big puff under the muzzle and 4-6 smaller around the
   hull at the shot, by terrain; the smoke after the shot at the muzzle.
6. **Shot light:** a short light sprite at the muzzle at the shot (as the
   mercs' `L-R03`, larger).
7. game.json switch for the particles; checked on the T-55 too (its points
   from the T-55 model's empties, added the same way).

### Stage G3: the running gear layer (3-4 days, after B3)

1. Blender: the running gear pass, the hull and the turret as holdouts,
   32 hull directions x 8 phases, packed as `<hull>_trk.png`.
2. Game: the layer drawn after the hull, before the turret, with the
   hull's z-strips (as `_fla` / `_rcl` today); the phase from a per-vehicle
   distance accumulator (moving and turning in place, decision 2A); not
   saved (it only shows the picture).

### Stage G4: headlights (5-7 days)

1. Blender: the lights pass (only the lamp lenses' glow and a small halo,
   the hull as holdout, so lamps facing away are hidden), 32 hull
   directions, RGBA `<hull>_lgt.png`; tail lights in the same pass.
2. Game: the lamp layer drawn unshaded while the lights are on;
   cone light templates built in code with the existing ray casting (32
   directions, about 8-12 tiles long, about 20 degrees each side of the
   axis, falling off with distance), one light sprite per vehicle moved and
   turned with the hull from the lamp points; a key and a button in the
   vehicle's panel; off by day; the state saved with the vehicle (a save
   format change: a new game, no compatibility code); game.json switch;
   the visibility rule of P1.

### Stage G5: the M1A2 in the game (2-3 days)

1. vehicles.json entry (slot of P3): name "M1A2 Abrams" by profile, armour,
   fuel (the turbine's high use), speed, seats 4, `exhaust` turbine,
   brightness day / night.
2. The footprint JSD (P4), made with tools/structure_jsd.
3. Sounds: a turbine engine sound instead of the diesel tracks (to be
   found or made; the existing sound until then).
4. Data copied to E:\JA2_Release1\Data and E:\Release1\externalized under
   the usual rules; docs updated (vehicles-current-implementation.md,
   four-tanks-plan.md, blender-render-settings.md).

## 4. Tools to extend (tools/blender)

| Tool | Change | Stage |
|---|---|---|
| render_tank_32.py | `'m1a2'` model entry; separate gun object; points export (`<hull>.points.json`); passes: flash + gun recoil, running gear (phases), lights | B2, B4, G1, G3, G4 |
| pack_frames.py | RGBA sheets with durations for `_fla`, `_rcl`, `_trk`, `_lgt` (most of it exists for `_fla`) | B4, G3, G4 |
| pack_shadows.py | unchanged (the M1A2's names only) | B2 |
| m1a2_split.py (model folder) | new: the cut, the empties, the lenses | B2 |
| particle puffs | a small Blender scene or a script making the puff sprites (smoke dark / light, dust light brown) | G1 |

## 5. Work and order

| Stage | Days |
|---|---|
| B1 clean-up | 1-2 |
| B2 cut, requirements, first install | 2-3 |
| B4 + G2 flash, gun recoil, rock | 3-4 |
| G1 particles, exhaust, dust, shot light | 5-7 |
| B3 + G3 running gear | 5-7 |
| G4 headlights | 5-7 |
| G5 the M1A2 in the game | 2-3 |
| **Total** | **about 4-6 weeks** |

After this the T-90 needs only B1, B2, B3 and the passes (about a week);
the T-55 gets the effects by adding its empties and re-rendering (the
running gear needs its wheels separated first).

## 6. Rules kept

- No save compatibility: the headlight state is a save format change, a
  new game.
- Every new data field or file the game needs is copied to
  E:\Release1\externalized (compared first, CRLF kept).
- The generated model and every installed picture are backed up before
  they are replaced.
- Commits only on request, after the user's check in the game.
