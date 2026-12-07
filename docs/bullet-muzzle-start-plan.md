# Bullets drawn from the muzzle plan

Status: plan written 2026-12-07 on `Additional_Animations`, after the user's
question whether bullets always leave from the same distance from the
character. Decisions M1-M7 taken by the user as recommended (2026-12-07).
Stage 1 implemented (2026-12-07, 60f96e87e). Stage 2 implemented and game-verified by the user (2026-12-07, 1ca97ea6b);
`game.json` `bullet_from_muzzle` set to 1 (M1). Stage 3 (docs) done 2026-12-07:
COMPLETE; muzzle files for the old animations (M6 B) later, if wanted.
Requested by the user: a 0 / 1 switch to go back to today's system at once.

## Goal

A fired bullet is seen leaving the muzzle of the weapon drawn in the
animation (also the new class files of
[weapon-class-animations-plan.md](weapon-class-animations-plan.md)), instead of
appearing about one tile away from the middle of the character. Only the
picture changes: where the bullet really flies, what it hits and the chances
stay exactly as today. One switch in `game.json` turns it off (0 = today).

## Facts (analysis 2026-12-07)

- **Start point.** `FireBulletGivenTarget()` (`src/game/Tactical/LOS.cc`)
  starts every bullet at the centre of the firer's tile
  (`CenterX/CenterY(pFirer->sGridNo)`), at a height that depends only on the
  stance (`CalculateSoldierZPos(..., FIRING_POS)`, `LOS.h`): standing 175
  height units (about 34 pixels, `CONVERT_HEIGHTUNITS_TO_PIXELS`: 50 / 256),
  crouched 111 (about 22 px), prone 31 (about 6 px); in shallow water as
  crouched, in deep water as prone. The weapon, the direction, the animation
  and its graphics play no part.
- **First picture.** The start position gets one step (`qIncrX/Y/Z`) at once;
  `MoveBullet()` moves the bullet one tile per update (`ubTilesPerUpdate = 1`,
  every `ubBulletSpeed / 10` ms), and `UpdateBullets()` (`Bullets.cc`) draws it
  only after a move, as two level nodes (`BULLETTILE1` the bullet at
  `qCurrX/Y/Z`, `BULLETTILE2` its shadow on the ground), with
  `LEVELNODE_USEABSOLUTEPOS`: world cell coordinates and a height, not screen
  pixels. So the bullet shows up when it enters the next tile, at the fixed
  height.
- **Consequences.** The gap between the muzzle on the screen and the first
  bullet picture differs per direction (the muzzle is elsewhere relative to
  the tile centre in each direction) and with the length and pose of the
  weapon; the bullet height is fixed while the muzzle height is not. The
  levelling of stage 3 of the class animations made the bullet path parallel
  to the weapon, but not on its line.
- **Screen and world.** `FromCellToScreenCoordinates()`: screen x = (x - y) *
  half tile width, screen y = (x + y) * half tile height, minus the height in
  pixels. A world offset along (+1, -1) moves a point only sideways on the
  screen, a height offset only up and down: any screen offset of the muzzle
  can be turned into a world offset of the bullet picture without changing its
  depth on the screen.
- **Muzzle position.** The class file tool (`tools/weapon_redraw`) already
  places the weapon picture in every frame: the muzzle on the screen, relative
  to the frame's anchor (its offsets), is known for every frame and direction.
  The old base files (rifles, pistols) have no such data.
- **The firing frame.** The bullet is created by the script action `FIRE`
  (`animation-scripts.json`, `Soldier_Ani.cc`); the frame shown then is the
  firer's current frame of the current animation surface (class file
  included), one per bullet of a burst.

## Decisions

| | Question | Options | Decision (as recommended) |
|---|---|---|---|
| M1 | The switch | **A** `game.json` `"bullet_from_muzzle": 1` (0 = today's system everywhere, 1 = from the muzzle where muzzle data exists), read once by the game policy; **B** an in-game option (Options screen, saved per player) | **A**, as asked (0 / 1); the default in our `game.json` 1 once the game test is good, 0 until then |
| M2 | What changes | **A** only the picture of the bullet (an offset added when it is drawn); the flight, the line of fire, hits and chances unchanged; **B** the real start point moves to the muzzle (the first tile, cover right next to the firer, chance to hit can change) | **A** (no change of the rules; the switch only changes pictures) |
| M3 | Where the muzzle data is | **A** a file next to the graphic: `<name>.muzzle.json` (for `s_n_shot_smg.png`: `s_n_shot_smg.muzzle.json`), a point per frame relative to the frame's anchor, written by the tool; **B** a list in `weapon-class-animations.json`; **C** an extra field in `<name>.png.json` | **A** (made and copied together with the graphic, a mod can bring its own, also for a base STI) |
| M4 | From the muzzle to the real path | **A** the picture starts at the muzzle and its offset to the real position shrinks to 0 over the first 2 tiles (then the bullet is exactly where it is today); **B** the offset stays for the whole flight (a parallel path, the hit point off by the same offset); **C** the offset only on the first picture | **A** (a short visible start from the muzzle, the end of the flight and the hit unchanged) |
| M5 | The first picture | **A** with the switch on, the bullet is also drawn at its start (the muzzle) right when it is fired, before the first move; **B** as today, first after a tile | **A** (otherwise the bullet still appears a tile away) |
| M6 | Files without muzzle data (all old animations today) | **A** today's picture; **B** the tool also writes muzzle data for the base files (detected old weapon's far end) | **A** now; **B** later as a separate step, if wanted |
| M7 | The shadow (`BULLETTILE2`) | **A** the same sideways offset as the bullet, no height (it stays on the ground under it); **B** unchanged | **A** |

## Design (with the recommendations)

- **Data.** `<name>.muzzle.json` next to the animation file the game loads
  (`.sti` or its `.png`):

  ```json
  { "framesPerDirection": 21,
    "muzzle": [[12, -30], [13, -31], ...] }
  ```

  one `[x, y]` per frame of the file (all directions, in file order: row =
  world direction + 1), in screen pixels relative to the frame's anchor (as
  the frame offsets), `null` for a frame without a weapon. Checked at start
  like the class files: the frame count must match the graphic, else logged
  and not used.
- **Tool.** `make_class_file.py` writes `<name>.muzzle.json` with the class
  file: the weapon picture's muzzle (a new optional `"muzzle": [x, y]` in the
  weapon JSON, default the last opaque pixel of the grip row) mapped like the
  picture, plus the frame offsets. The previews mark it.
- **Game, loading.** With the switch on, the animation surface loader reads the
  muzzle file of each animation file it loads (class files included);
  `AnimationSurfaceType` keeps the points (or none).
- **Game, firing.** `FireBulletGivenTarget()` (real bullets only, not
  `fFake`), when the switch is on and the firer's current surface has a point
  for the current frame: the screen offset of the muzzle from where the
  bullet's start is drawn today (tile centre at the firing height) becomes a
  world offset: sideways along (+1, -1) cells and up / down in height units.
  The bullet keeps it (`BULLET`: two new fields, the offset and the distance
  over which it fades); the flight uses `qCurrX/Y/Z` as today.
- **Game, drawing.** `UpdateBullets()` adds the offset times (1 - covered
  distance / 2 tiles, not below 0) to the bullet's level node and the sideways
  part to its shadow; the first picture is made at the start (M5). Missiles,
  knives and flames unchanged at first (their own drawing).
- **Switch 0.** Nothing is read or added: today's code path exactly.
- **Saves.** Bullets in flight are saved (`LoadSaveBullet`); the new fields
  are not needed after loading (a loaded bullet is drawn as today). No save
  compatibility work (project rule).

## Stages

### Stage 1 — muzzle data from the tool

- Weapon JSON `"muzzle"`, `<name>.muzzle.json` written by
  `make_class_file.py`, marked in the previews; Python tests; README.
- The SMG file `s_n_shot_smg` again with its muzzle file.

Done (2026-12-07, not committed): the weapon JSON's optional `"muzzle"` (else
the middle of the rightmost opaque column of the picture);
`make_class_file.py` writes `<name>.muzzle.json` (`write_muzzle_file`, one
line per row, `null` without a weapon) and marks the muzzle in the direction
previews (yellow square); Python unit tests (the point is the weapon's far
pixel, the file, the whole `s_n_shot` run); README. The SMG file
`s_n_shot_smg` made again (`--level-dir 2=1`) with its muzzle file.

### Stage 2 — the game draws bullets from the muzzle

- `game.json` `"bullet_from_muzzle"` (0 / 1) in the game policy; muzzle files
  loaded with the animation surfaces (checked, logged); the offset at firing;
  drawing with the fading offset and the first picture; unit tests (the screen
  to world offset, the fading, a muzzle file with the wrong frame count).
- Game check by the user with 1 and with 0: SMG standing shot, single and
  burst, all 8 directions, zoom levels; other weapons unchanged.

Done (2026-12-07, game-verified by the user: bullets leave the SMG's muzzle):
- `game.json` `"bullet_from_muzzle"` (0 / 1, schema 0-1; our value 1 after the
  game check, M1), `GamePolicy::bullet_from_muzzle`.
- `Animation_Data.cc`: with the switch on, `LoadAnimationSurface()` reads
  `<name>.muzzle.json` of the surface's file (`MuzzleFileName()`, any loaded
  surface, class files included; `ParseMuzzlePoints()`: the frames per
  direction and the frame count must match, else logged at WARNING and not
  used; a used file is logged at INFO); `GetAnimationMuzzle(surface, frame)`.
- `Bullets.cc`: `SetBulletMuzzle()`, called by `FireBulletGivenTarget()` for
  real bullets (not missiles, knives, flames, spit, tank shells) with the
  firer's surface and `usAniFrame` (the frame shown when `FIRE` runs): the
  muzzle relative to where the bullet's start is drawn (the merc's anchor:
  `dXPos/dYPos` less tile height and `sHeightAdjustment`; the bullet: its cell
  position one `CELL_Y_SIZE` left less its height, `RenderWorld.cc`) becomes a
  world offset (`MuzzleScreenToWorld()`: sideways along (+1, -1) cells, up /
  down in height units, the screen depth unchanged). `BulletPicturePosition()`:
  the first picture at the muzzle, the second with half the offset, then the
  real position (`MUZZLE_FADE_PICTURES` 2, one picture per tile); the shadow
  under it. `BULLET`: the new fields, not saved (a loaded bullet is drawn as
  before).
- Unit tests `BulletMuzzle.screenToWorld`, `.pictureFades`, `.muzzleFile`.

### Stage 3 — docs and more files

- docs: the muzzle file format next to `docs/png-images.md`; status here.
- Later, if wanted (M6 B): muzzle files for the base animations made by the
  tool from the old weapon, so rifles and pistols get it too.

Done (2026-12-07): `docs/png-images.md`, section "Muzzle points:
`name.muzzle.json`" (the switch, what is drawn, the format, rows and anchor,
when the file is not used, which bullets); the tool's README links it. M6 B
not done (as decided: later, if wanted).

Each stage: build + unit tests, then game verification by the user before
commit.
