# The player's tank darker at night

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
"tank_night_darkening": { "mode": "clock", "from_hour": 21, "to_hour": 7, "brightness": 0.333 }
```

- `mode` `clock`: in the hours from `from_hour` (included) to `to_hour` (not
  included), across midnight when `from_hour` is the later; `off`: the game's
  rule above. Without the entry: the values above.
- `brightness`: times the pictures' own; the T-55's pictures are 0.75 of the
  model, so 0.333 gives 0.25 of the model.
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

## 2. By the map's light (to do)

The tank's shade taken from its tile's light as the ground's (not lighter than
the scene): it darkens with the world at dusk and is lit by lamps, flares and
fire. A `mode` `light` of the same entry.
