# The player's tank darker at night

> Since docs/four-tanks-plan.md stage 2 (2026-12-11) game.json `tank_layers`
> is gone: each tank's vehicles.json `"tank"` block says `"graphics":
> "layers"` or `"classic"`. Below, `tank_layers` true/false means that.

User's request (2026-12-11): the realistic T-55 (docs/blender-render-settings.md,
section 8; its pictures already a quarter darker than the model) drawn at a
quarter of the model's brightness from 21:00 to 07:00. Two ways are to be
tested, the clock first, then the map's light.

## The game's rule

Characters are drawn lighter than the scene: `RenderWorld.cc` takes the shade
level of the soldier's tile less 2 and never darker than
`DEFAULT_SHADE_LEVEL`, so one's own units stay visible at night. The player's
tank is a character, so at night it kept nearly its day brightness (screenshots
2026-12-11: tank 74,63,38 by day, 66,62,45 at night; the ground 78,64,28 and
32,26,18).

## 1. By the clock (done)

game.json `tank_night_darkening`:

```json
"tank_night_darkening": { "mode": "clock", "from_hour": 21, "to_hour": 7 }
```

- `mode` `clock`: in the hours from `from_hour` (included) to `to_hour` (not
  included), across midnight when `from_hour` is the later; `off`: the game's
  rule above. Without the entry: the values above.
- The brightness there: `tank_brightness` `night` (section 3; first a
  `brightness` here, times the darkened pictures' own: 0.333).
- Only the player's tank drawn as layers (`TANK_PLAYER` with a turret layer,
  game.json `tank_layers` true); the classic pictures keep the game's rule.
- When drawing (`RenderWorld.cc`), after the soldier's shade is chosen and
  unless a forced shade (the white flash when hit) is on: the shade table
  (`DarkenShadeTable`, every colour times the brightness) and the full colour
  shade (`DarkenedRGBAShade`) are darkened. The hull, the turret and its
  recoil frames take that shade; the cannon's and the machine gun's flashes
  keep their own (they shine).
- The change is sudden at `from_hour` and `to_hour` (the world itself darkens
  from 20:57 to 21:15).
- Code: `IsNightHour()`, `TankNightBrightness()` (Animation_Data), unit test
  `TankNight.hours`.

## 2. By the map's light (done)

```json
"tank_night_darkening": { "mode": "light" }
```

- The tank's shade level is the ground's under it (the land node of its
  tile, the roof node on a roof), instead of the characters' rule (2 lighter,
  never darker than `DEFAULT_SHADE_LEVEL`): it darkens with the world from
  dusk on, gradually, and is lit by lamps, flares, fire and the like; by day
  nothing changes much (the tile's light is about the default then).
- Not its own (merc) node's light: at night every living unit of the player's
  team carries a fake light (option "mercs cast light", on by default;
  `CreateSoldierLight`, `PositionSoldierLight`, `LIGHT_FAKE`), the tank too,
  which lights characters but not the ground. The first version took the
  merc node's shade and so stayed as bright as by day (game screenshot
  2026-12-11: tank 71,68,47, the ground 26,23,17); the tank's fake light still
  lights the mercs near it.
- The characters' shade tables are a little brighter than the ground's at the
  same level (biased), so the tank may stay a little lighter than the ground.
- How dark it gets is the map's lighting, not a fixed number; `from_hour`,
  `to_hour` and `brightness` are not used.
- The same tanks as the clock way (the layered `TANK_PLAYER`); the flashes keep
  their own shade, a fade (dying, appearing) and the forced white flash stay.
- Code: `CharacterShadeLevel()` (the rule for characters and for the tank
  shaded by the map's light), `TankShadedByMapLight()` (Animation_Data),
  `RenderWorld.cc`; unit test `TankNight.hours`.

To compare the two, switch `mode` between `"clock"` and `"light"` (no new game
needed).

## 3. The brightness in game.json (done)

The T-55's pictures were made a quarter darker than the model (a palette
times 0.75), so every change of its brightness meant packing them again. Now
the pictures keep the original colours (the photo's, saturation 1.6,
`--brightness` 1) and the game sets the brightness, to the original:

```json
"tank_brightness": { "day": 0.75, "night": 0.25 }
```

- `day`: always (0.75: the look the user chose); with the mode `light` the
  ground's light on top of it.
- `night`: in the `clock` mode's night hours.
- 0.01-1.5: over 1 brighter than the original (the brightest colours may turn
  white). Read at the game's start: restart it to see a change, no new game.
- `TankBrightness()` (Animation_Data) gives the value for the layered
  `TANK_PLAYER` (1 for anything else); `RenderWorld.cc` multiplies the
  tank's shade by it (`DarkenShadeTable`, `DarkenedRGBAShade`, clamped at 255).
- `tank_night_darkening` no longer takes `brightness` (the game stops with a
  message if it is there).
- Each tank may have its own `"brightness": { "day", "night" }` in its
  vehicles.json `"tank"` block (docs/four-tanks-plan.md); a missing value
  takes game.json `tank_brightness`.
