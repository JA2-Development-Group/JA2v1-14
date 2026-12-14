# The 3D Hummer's wreck

Status: PLAN, **decided by the user 2026-12-14: W1-W8 all A** (as recommended);
W-B1 approved by the user 2026-12-14; W-B2 and W-G1 done 2026-12-14, **not checked
in the game yet** (W-G2). Written 2026-12-14 in Remote Control mode,
after docs/hummer-3d-pipeline-plan.md (all its stages done, not checked in the
game yet).

**Game-verified 2026-12-14. Since then the wreck is the M1025's**
(docs/m1025-separate-vehicle-plan.md): `HUMMER3D_DEAD` -> `M1025_DEAD`,
`HUMVEE3D_DIE` -> `M1025_DIE`, `hummer2_wreck` -> `m1025_wreck`,
`HUMMER2_WRECK.jsd` -> `M1025_WRECK.jsd`; `VehicleWreckType` and
`VehicleDieSurface` are gone (the body's own rows choose). The text below
keeps the old names.

## 1. Today

When the player's Hummer is destroyed:

1. its animation `VEHICLE_DIE` plays the surface `HUMVEE_DIE`
   (`anims/vehicles/hm_wrek.sti`, 2 directions, Animation_Data.cc), over the
   explosion;
2. it leaves a corpse of type `HUMMER_DEAD` (`gubAnimSurfaceCorpseID[HUMVEE]
   [STANDING]`, Animation_Control.cc): `anims/corpses/hm_wrek.sti`, an
   animated tile in the tile cache with the structure of the same name,
   **2 directions** (`gb2DirectionsFrom8`, Rotting_Corpses.cc
   `GetCorpseStructIndex`); its roof gun stays in the wreck, the cargo is
   dropped beside it (Vehicles.cc).

The classic wreck is a small painted picture of the old Hummer: beside the
new 3D Hummer (1.3 times, 32 directions, desert tan, the GPK turret) it
looks like another vehicle, of another size, and turned to one of 2
directions.

A precedent: the helicopter's wreck `anims/vehicles/heli_wreck.sti` has **8
directions** (the corpse's own `bDirection`) and its own footprint
`tilecache/HELI_WRECK.jsd`. A PNG in place of an STI works for corpses too
(`GCM->getPNGReplacement` in `CreateImage`).

The tanks' wrecks are classic too (`TANK2_DEAD` = `tk2_wrek.sti` for every
player's tank): once the Hummer's wreck works, the same tools can make the
T-55's, the M1A2's and the T-90's (a later plan).

## 2. The wreck from the model

Made in Blender from the stage H-B3 files (`b3/hummer_hull_wheels.blend` +
`b2/hummer_turret.blend`, joined, the turret straight ahead):

- **burnt**: the base colour darkened and greyed under a noise mask of soot
  (black-brown patches, the tan left in spots, more on the roof and around
  the engine), rust brown on the hottest parts;
- **tyres burnt off**: each wheel's tyre removed, the rim (darkened) on the
  ground, the body **sunk** by the tyres' height, a slight tilt (one side
  lower);
- **glass gone**: the windows' dark glass faces removed (the interior seen
  black);
- the turret's shields and the M2 stay (the gun stays in the wreck in the
  game); the bonnet a little lifted (optional, W3);
- its **shadow baked in** (palette index 254, as the classic corpses: a
  corpse gets no code shadow);
- rendered at the game's camera and 1.3 times as the live Hummer (2.319 m a
  unit, `--scale 13/10`), packed in its own palette.

## 3. Code

- A new corpse type `HUMMER3D_DEAD` (Rotting_Corpses.h, its file
  `anims/corpses/hummer2_wreck.sti` / `.png`, struct `tilecache/
  HUMMER2_WRECK.jsd`), used when the Hummer is drawn from its 3D pictures
  (`IsModelHummer`, H-G2); the classic Hummer keeps `HUMMER_DEAD`.
- Its directions by W1 (8: the corpse's `bDirection`, as the helicopter's).
- The dying animation (W6): a new surface `HUMVEE3D_DIE` with the wreck's
  picture, chosen for the 3D Hummer.
- Its brightness by W8.
- Unit tests: the corpse type's file and structure names, its direction
  index, the 3D Hummer's corpse type.
- No save compatibility (project rule): a new corpse type needs a new game
  only for saves with a wreck of it.

## 4. Decisions for the user

**W1. Directions of the wreck.**
- A: 8 (the corpse's own direction, as the helicopter's wreck; the 32
  direction Hummer snaps to the nearest 8th, hidden by the explosion)
  *(recommended)*.
- B: 32 (exactly as the Hummer stood; the corpse saves its 32 direction: a
  new field, more code).
- C: 2 (as the classic wreck).

**W2. Its look.**
- A: burnt out (soot, tyres burnt off, rims on the ground, glass gone, body
  sunk) *(recommended: the game's destroyed vehicle always explodes)*.
- B: shot up only (holes, flat tyres, the paint kept).

**W3. Extra damage of the shape.**
- A: none beyond W2 (the shape of the model kept) *(recommended: at the
  game's size the soot and the sunk body read as a wreck)*.
- B: also the bonnet lifted and a door hanging open.

**W4. Smoke over the wreck.**
- A: none (the explosion's smoke only, as today) *(recommended for now)*.
- B: a thin smoke column for some minutes of game time (world particles of
  docs/vehicle-particles-plan.md, small code).

**W5. Its footprint.**
- A: the live Hummer's 7 x 3 in 8 directions (`HUMMER2.JSD` saved as
  `tilecache/HUMMER2_WRECK.jsd`) *(recommended)*.
- B: the classic wreck's.

**W6. The dying animation.**
- A: the new wreck's picture (a new surface, 8 directions) for the 3D Hummer
  *(recommended)*.
- B: the classic `hm_wrek.sti` for a moment, then the new corpse.

**W7. The tanks.**
- A: the Hummer only now; the tanks' wrecks a later plan with the same tools
  *(recommended)*.
- B: the T-55, M1A2 and T-90 wrecks in this plan too (about 2 days more).

**W8. Brightness by day and night.**
- A: the wreck drawn as the live Hummer (game.json `tank_brightness`, the
  night rule) *(recommended: else at night the wreck stays as bright as the
  live Hummer by day)*.
- B: the game's usual corpse shading (the picture darkened by 0.75 when
  packed, not darker at night).

## 5. Stages

Scripts in `E:/ToBeMerged/Anims/VEHICLES/hummer/wreck/`, previews to the
chat; installed early in `E:/JA2_Release1/Data` (new files, nothing
replaced).

### W-B1: the wreck model (1 day)
Join the hull, the wheels and the turret; the soot material (W2), the tyres
removed and the rims kept, the body sunk and tilted, the glass removed, W3;
close previews and the game's size; **the user approves the look** before
the render.

**Done 2026-12-14, waiting for the user's approval of the look**
(`E:/ToBeMerged/Anims/VEHICLES/hummer/wreck/w_b1_wreck.py` ->
`wreck/hummer_wreck.blend`, 440 058 faces): the lenses and empties removed;
each wheel's faces beyond r 0.097 of its axle (the tyre; the rim's edge at
0.095) removed, about 39 k a wheel, the rims (11 k) kept, their drivers
cleared; the turret appended straight ahead; all joined; tilted 2 degrees
to the left and 1 to the rear about the middle; the soot over both
materials' base colour (the hull's and the turret's): the texture scorched
(saturation 0.25, value 0.28), rust (0.20, 0.085, 0.035) by a noise (scale
9, ramp 0.55-0.66), black soot (0.030, 0.026, 0.022) by a noise (scale 5,
ramp 0.36-0.54), matt (metallic 0, roughness 0.95). The first try (value
0.5, the turret's own material missed) read as a grey camouflage: darkened.
The windows' glass is kept (dark under the soot). Previews `wreck/prev`,
`wreck/prev_sheet.png`, `wreck/prev_game_size.png`.

### W-B2: render and pack (half a day)
render_tank_32.py: a `--wreck` mode (the joined model as one hull, no
turret layer; the shadow pass merged in as index 254); 8 frames in the
corpse's direction order (W1); pack_frames.py `--own-palette ja2
--match-colours b2/base_colour.png --scale 13/10` (the soot keeps its own
colours); `hummer2_wreck.png` for `anims/corpses` and the dying surface;
the footprint (W5).

**Done 2026-12-14**: no new render mode was needed: render_tank_32.py
`--model hummer --only hull --frames 0,4,8,12,16,20,24,28` on
`wreck/hummer_wreck.blend` (the joined model is the hull; the turret file
given only as the script wants one) and again with `--shadow`; the new
`tools/blender/pack_wreck.py` packs them: 32 direction frame 4 i is the
corpse's frame i (OneCDirection order, as ExtOneCDirection), scaled and
cut as pack_frames.py does, the colours graded by the live Hummer's grade
(`--match-colours b2/base_colour.png --frames-from b2/render --saturation
1.0`, the same render-to-game grade, so the soot stays soot), an own
palette of 253 colours, the shadow pass's pixels outside the picture as
index 254. `wreck/game/hummer2_wreck.png` (+ .json): 8 frames, widest 172
px, preview `wreck/prev_packed.png`. The footprint: HUMMER2.JSD copied as
`tilecache/HUMMER2_WRECK.jsd` (its 8 structures are in the same
OneCDirection order).

### W-G1: game code (half a day - 1 day)
The corpse type, its file and structure, its directions, the dying surface
(W6), the brightness (W8), W4 if B; unit tests; build and tests.

**Done 2026-12-14**: Rotting_Corpses.h `HUMMER3D_DEAD` (after HELI_DEAD),
its file `anims/corpses/hummer2_wreck.sti` in both corpse tables (a PNG
replaces it, no STI needed); Animation_Data `HUMVEE3D_DIE` (the same
picture, 8 directions, ANIM_DATA_FLAG_NOFRAMES, full colour);
`IsModelHummer()` now public, `VehicleWreckType()` (HUMMER_DEAD ->
HUMMER3D_DEAD for the 3D Hummer when the wreck's PNG exists) used by
TurnSoldierIntoCorpse() and the unloaded sector's corpse
(Tactical_Save.cc), which keeps its 8 directions as the helicopter's;
`VehicleDieSurface()` (HUMVEE_DIE -> HUMVEE3D_DIE) in
DetermineSoldierAnimationSurface(); `CorpseBrightness()` (the Hummer's
vehicles.json day/night brightness by VehicleBrightnessAt(), 1 for any
other corpse) darkens the corpse's shade table in RenderWorld.cc (W8; in
the night mode "light" a corpse already takes its ground's light). Unit test
`AnimationData.HummerWreck`; build ok, 387 tests passed.
Game data installed in `E:/JA2_Release1/Data`: `Anims/corpses/hummer2_wreck.png`
(+ .json), `tilecache/HUMMER2_WRECK.jsd` (all new, cmp ok).

### W-G2: install and check (in the game, by the user)
Destroy the Hummer (cheats ALT+A/B/Q spawn enemies with heavy weapons): the
dying picture, the wreck's direction and size, the footprint (walking
around it), the roof gun and the cargo beside it, by day and at night.

| Stage | Days |
|---|---|
| W-B1 wreck model | 1 |
| W-B2 render, pack | 0.5 |
| W-G1 code | 0.5-1 |
| **Total** | **about 2-2.5 days** (W7 B: +2) |

## 6. Risks

- The corpse is an animated tile of the tile cache: a frame over 280 px or
  an 8 direction file in the wrong order shows the wrong picture; checked by
  a preview of the 8 frames in the corpse's order before the install.
- A sunk body on rims changes the wreck's height in the footprint: the
  classic tiles' shapes are kept (W5 A), only the ground plan follows the
  picture.
