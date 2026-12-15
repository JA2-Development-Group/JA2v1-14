# Classic tank: the M1A2's effects without Blender (plan)

Date: 2026-12-14. Branch: `Additional_Animations`. Status: **plan**, the user
chose A (plan, then stage 1; 2026-12-14), then asked for stage 2 too.
Stages 1 and 2 CODED, not verified in the game yet.

Which of the effects made for the M1A2 Abrams (docs/m1a2-abrams-pipeline-plan.md,
docs/vehicle-particles-plan.md, docs/tank-recoil-plan.md) the classic player's
tank (tank 2, vehicles.json `"graphics": "classic"`, profile 234, the original
one-piece pictures `TNK2_ROT` / `TANK_ROT` on two hull axes,
docs/tank-two-axis-driving-plan.md) can get with no Blender: by data measured
on its 2D pictures and small code changes.

## 1. Findings

| Effect | Classic tank today | Way |
|---|---|---|
| Recoil push + lift + bounce (G2) | works (`TankRecoilOffset` in the classic branch of RenderWorld.cc) | - |
| Shot smoke, ground dust, night light (particles stage 4) | works (`StartTankTurretFlash` -> `StartVehicleShotEffects`), defaults: reach 47 units, muzzle 1.5 m up | data: `muzzleUp` |
| Exhaust smoke, track dust (particles stages 2-3) | no data | data + the hull's direction (stage 1) |
| Headlights cone, SHIFT+H, LIGHTS ON/OFF, saved (G4.1, G4.3) | no data | data + the hull's direction (stage 1) |
| Lamp glow in the picture (G4.2, `_lgt` layer) | no layer drawing for the one-piece picture | script-painted glow + an overlay like the classic flash (stage 2) |
| Barrel recoil frames (`_rcl`) | - | not planned: in a one-piece picture the moved barrel leaves a hole in the hull |
| Running gear (`_trk`, G3) | - | not possible: the tracks are painted into the one-piece picture |
| Code shadow (`_shd`) | painted shadow (index 254) | not needed |
| Night darkening (`tank_brightness`) | the game's shading | not needed |

### 1.1 The one obstacle: the classic tank's direction is its turret's

`Vehicle_Particles.cc` places every point (exhaust, tracks, lamps) and decides
"driving backwards" by `ubHiResDirection`. For a layered tank or the Hummer that
is the hull; for the classic tank (`IsTwoAxisTank`) it is the turret (the
picture's frame shows the turret, docs/tank-two-axis-driving-plan.md 2.3), the
hull lies on `ubHullAxis`. Its points would turn with the turret.

### 1.2 The hulls' fronts (read from the pictures)

The M48-like hull has a rounded front (glacis) and a stepped rear deck:

- `TNK2_ROT` (`TANK_HULL_NS`, screen NE-SW): front at the screen's NE = the
  world's `NORTH` (32-step direction 0);
- `TANK_ROT` (`TANK_HULL_EW`, screen NW-SE): front at the screen's NW = the
  world's `WEST` (32-step direction 24).

The hull never turns round on its axis (it drives forwards or backwards), so
the direction is fixed by the axis.

### 1.3 Points measured on the pictures

Ground positions from the pixels (screen x = 2 (dx - dy), y = dx + dy, world
units, 10 a tile) at `unitsPerMetre` 10 (the classic scale: one "metre" = one
tile); checked by drawing them back on frames of both files (both agree):
hull ground ends -2.6 .. +2.5 forward, sides about +-2.1.

| Point | [forward, right, up] |
|---|---|
| exhaust (rear deck corners) | [-2.5, -1.1, 1.0], [-2.5, 1.1, 1.0] |
| tracks' rear ends | [-2.5, -1.6, 0], [-2.5, 1.6, 0] |
| tracks' front ends | [2.45, -1.6, 0], [2.45, 1.6, 0] |
| lamps (front fender corners) | [2.45, -1.5, 0.9], [2.45, 1.5, 0.9] |
| muzzle height (`muzzleUp`) | 1.2 (barrel tip about 30 px up) |

The muzzle's reach stays `TANK_MUZZLE_REACH` (47 units = 4.7 m; measured
about 4.55).

## 2. Stages

1. **Hull direction + data.** `VehicleHullDirection(s)`: for the classic tank
   0 (`TANK_HULL_NS`) or 24 (`TANK_HULL_EW`), else `ubHiResDirection`; used for
   the exhaust, the track dust (and "backwards"), the running gear's distance
   and the headlights' cone. vehicles.json tank 2 `"effects"`: diesel exhaust
   and the points above. Unit tests: the hull direction of each axis, the
   classic tank's effects in vehicles.json.
   Game check: exhaust at the rear deck, driving forwards and backwards on both
   axes, turning the turret makes no smoke; dust behind the tracks; SHIFT+H at
   night, the cone forward of the hull on both axes; cannon shot smoke at the
   muzzle.
2. **Lamp glow.** A Python script paints a small glow
   at the two lamps in each of the 32 frames of `TNK2_ROT` and `TANK_ROT`
   (`tnk2_rot_lgt.sti`, `tank_rot_lgt.sti`; the lamps stand still in a file,
   the turret may cover them in some frames), the game draws it over the
   classic picture while the headlights burn, as it draws the classic flash.

## 3. Implementation

Stage 1 (2026-12-14, CODED, not verified in the game yet):

- `Vehicle_Particles.cc/.h`: `TwoAxisHullDirection(axis)`,
  `VehicleHullDirection(s)`; `UpdateVehicleParticles`, `UpdateVehicleTrack`
  and `UpdateVehicleHeadlights` take the hull's direction instead of
  `ubHiResDirection` (no change for the layered tanks and the Hummer).
- `assets/externalized/vehicles.json`: tank 2 `"effects"`.
- Tests: `VehicleParticles.twoAxisHullDirection`,
  `ExternalizedData.tankVehicleKind` (tank 2's effects).

Stage 2 (2026-12-14, CODED, not verified in the game yet; the user asked for
it before stage 1's game check):

- `tools/tank_placeholders/classic_lamp_glow.py VEHICLES_DIR OUT_DIR
  [--radius 5] [--preview PNG]`: `tnk2_rot_lgt.png` / `tank_rot_lgt.png` +
  `.png.json` (32 frames, RGBA, a 5 px soft warm-white glow) from vehicles.json's
  lamp points at each file's hull front; a lamp the turret or the barrel covers
  in a frame (fewer than 15 of the 25 pixels around it as most frames have
  them) has no glow there; a point just off the hull's edge moves onto it
  (`TANK_ROT`'s far lamp, 2 px). Installed in
  `E:\JA2_Release1\Data\Anims\vehicles` (new files).
- `Animation_Data.cc`: `LoadClassicTankFlashes` also loads `<hull file>_lgt`
  with the hull axis' z-strips; `GetTankHullLights` asks it first, so the
  classic surfaces get theirs.
- `RenderWorld.cc`: the classic tank's branch takes the glow while its
  headlights burn, frame = the picture's frame (`usAniFrame`); drawn as the
  layered tanks' glow (unshaded, over the picture, under the flash). Not
  during the shot animation (`TNK2_SHT` / `TANK_SHT`, a fraction of a second).
- Test: `HullLightsFileName` of the classic picture.

Game check: at night SHIFT+H on the classic tank: the two lamps glow at the
front fender corners on both axes, a lamp under the barrel or the turret does
not shine through it; off with SHIFT+H again.
