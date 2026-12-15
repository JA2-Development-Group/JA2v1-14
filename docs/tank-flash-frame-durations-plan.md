# Tank turret flashes: frame durations from the PNG

Status: plan written 2026-12-08 (user on Remote Control, no code changes yet);
decision D1 = A (the user, 2026-12-08). Branch: `Additional_Animations`.
Follows [tank-hull-and-turret-layers-plan.md](tank-hull-and-turret-layers-plan.md) (stage 5, the flashes).

## Goal

A smooth, full colour muzzle flash of 20-30 frames per direction (a PNG next to
`tnk3_tur_fla.sti`) plays in its own tempo: each frame shows for the time the
PNG's metadata gives, not a fixed 60 ms.

## Facts (analysis 2026-12-08)

- **Third layer already works.** `RenderWorld.cc` draws the hull, then the
  turret (`ubTurretDirection`, the hull frame's turret offset), then the flash
  (`<turret>_fla.sti` for the cannon, `<turret>_mgf.sti` for the machine gun)
  over the turret, at hull z + 2, unshaded. The flash frame is
  `turret frame x frames per direction + step`, so the flash follows the
  turret and is independent of the hull.
- **A PNG works now.** `LoadTankTurretFlash()` (`Animation_Data.cc`) loads
  through `CreateImage()`, so `tnk3_tur_fla.png` next to the STI replaces it.
  A full colour PNG is drawn with `Blt32BPPDataTo16BPPBufferShadeZStrips()`,
  which blends partly transparent pixels (`VObject_Blitters.cc`).
- **No frame limit to raise.** Frames per direction = frame count / 32 (any N);
  frame indices are `UINT16`; a PNG may hold up to 65535 frames.
- **Size limit.** `PNG.cc` rejects an image over 2^26 pixels (about 67 million).
  960 whole-canvas frames of about 324 x 224 px would pass it and use about
  280 MB: each frame must be cropped to the flash, with its own
  rectangle and offset in `tnk3_tur_fla.png.json` (`frames` list).
- **Fixed tempo today.** `step = ms since the shot / TURRET_FLASH_CANNON_MS`
  (60) or `TURRET_FLASH_MG_MS` (40) (`Animation_Data.h`); 30 frames would take
  1.8 s. Durations of the PNG metadata (`frameDuration`, `durations`, kept by
  `SGPVObject::FrameDuration()` / `FrameDurationOr()`) are not read here.
  The step comes from the clock, so a slow screen skips frames, it never
  stretches the flash.

## Decision

| | Question | Options | Decision |
|---|---|---|---|
| D1 | Where the frame tempo comes from | **A** the flash PNG's metadata (`frameDuration` for all frames or `durations` per frame), frames without one keep 60 ms (cannon) / 40 ms (machine gun); **B** one total time in `game.json`, frames spread evenly | **A** |

## Design

- A helper `TankTurretFlashFrame(vo, turret_frame, per_dir, ms, default_ms)`
  (in `Animation_Data.cc`, unit tested): walks the frames of the turret's
  direction, `turret_frame * per_dir` to `turret_frame * per_dir + per_dir - 1`,
  adding `vo->FrameDurationOr(i, default_ms)` until the sum passes `ms`; returns
  that frame, or none when `ms` is past the last one (the flash is over).
- `RenderWorld.cc` uses it instead of `ms / TURRET_FLASH_*_MS`.
- Durations are per frame of the whole file: `durations` lists all
  32 x N frames, or `frameDuration` gives one value for all of them.
- STI flashes (no durations) keep the timing they have now.
- Redraw during the flash: check that the tank's tile is redrawn often enough
  for a 10-20 ms tempo (today the 60 ms steps are drawn); if not, mark it
  dirty while a flash lasts.
- Check that the turret's z-strips (`AddZStripInfoToVObject`) are right for
  cropped frames with their own offsets (today every flash frame is on the
  turret's canvas).
- README of `tools/tank_placeholders` and `docs/png-images.md` (the table of
  animations with durations): the tank flash added.

## Stages

1. **Code** (at the PC): the helper + unit tests (no durations = old
   timing; `frameDuration`; `durations`; past the end = none), `RenderWorld.cc`,
   the redraw and z-strip checks, docs. Build + tests; game check by the user
   with a test PNG (e.g. 20 frames x 15 ms), then commit.
2. **The user's flash** (any time, no code needed for the pictures):
   20-30 frames per direction, 32 directions in the turret's order; the
   frames cropped to the flash, offsets from the turret's anchor (a
   conversion to the cropped PNG + `png.json` can be done with the tools);
   the durations in `tnk3_tur_fla.png.json`.

## Stage 1 done (2026-12-08)

- `TankTurretFlashFrame(first, per_dir, ms, duration)` (`Animation_Data.cc`,
  unit test `AnimationData.TankTurretFlashFrame`): the frame of the turret's
  direction whose time span holds `ms`, each frame lasting
  `FrameDurationOr(i, 60 / 40 ms)`; -1 past the last one.
  `RenderWorld.cc` uses it instead of the fixed `ms / TURRET_FLASH_*_MS`.
- Z-strips of cropped frames: `AddZStripInfoToVObject()` makes one strip set
  per hull structure (direction) from the first frame of each block of
  frames, right only when every frame shares the canvas. The strip
  calculation is now `FillZStripInfo(DB_STRUCTURE, ETRLEObject, ZStripInfo)`
  (`Structure.cc`, unchanged), and `RenderTankTurret()` calls
  `SetTankLayerZStrips(vo, frame, z_index)` before each turret or flash
  blit: the strips of the hull's structure from that frame's own offset and
  width (for canvas frames the same result as before).
- Redraw: the tank is a character on the dynamic layer, redrawn every frame
  of the screen, so short frame durations need no extra dirty marking.
- Test flash: `tnk3_tur_fla.png` + `.png.json` made from the STI by
  `tools/weapon_redraw/out/flash_test/make.py` (untracked): 32 x 20 frames
  cropped to the flash, alpha fading from 255 to 60, `frameDuration` 15 ms.
