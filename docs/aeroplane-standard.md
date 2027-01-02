# The standard for combat aeroplanes

How the next combat aeroplane gets into the game, made with the Su-24M Fencer-D (docs/su-24m-fencer-pipeline-plan.md, where the reasons
and the measurements are). It needs **a model, a few points, films, data and its entries in the lists**; what an aeroplane does is written once,
for all of them, and names no type. What is not said here is as in docs/helicopter-standard.md.

An aeroplane is a vehicle of the player's with `"kind": "aeroplane"` in vehicles.json. Much of the helicopters' machinery carries it too
(boarding, repairs, fuel, wheels, lamps, panel, the way between sectors), so `IsModelHelicopter...()` is true for it as well; where it
does something of its own the code asks `IsPlayerAeroplane()`.

## 1. What is common and needs no work

| | Where |
|---|---|
| engines, crew, taxiing, racks and their loading, conditions of a take-off | `src/game/Tactical/Aeroplane.cc` |
| airfields and the runway found in the map | `src/game/Tactical/Airfields.cc`, `airfields.json` |
| take-off | `src/game/Tactical/Aeroplane_TakeOff.cc` |
| landing | `src/game/Tactical/Aeroplane_Landing.cc` |
| orders, way, fuel, the way home, an airfield lost, the landing's box | `src/game/Strategic/Aeroplane_Travel.cc` |
| the air strike: box, place, explosion, a sector without mercs | `src/game/Tactical/Aeroplane_Strike.cc`, `Place_Choice.cc` |
| the strike's flight | `src/game/Tactical/Aeroplane_StrikeFlight.cc` |
| drawing | `RenderWorld.cc` |

Rules the player meets, the same for each:

- **On the ground** it only taxies, is repaired, refuelled and armed; it never fires there. It taxies with the engines run up, a helicopter only with them off.
  Racks are loaded with the engines off. Both seats of the crew must be manned.
- **Take-off:** only on a runway, along it, with a weapon and 85 % of the fuel, condition 50 or more, not in combat. Each refusal has its message.
- **Orders on the strategic map** take it off from the ground too, without the take-off being seen and wherever it stands in the airfield's sector. The conditions are
  the same, only combat counts in its own sector alone. The take-off by hand is unchanged; afterwards both fly alike.
- **The mission follows from the target:** an airfield without enemies is a move (no weapon needed, it lands there by itself), everything else an air strike (a weapon
  needed). If enemies take the airfield during a move, it returns to where it took off; if they hold that one too, it lands among them. It never strikes instead.
- **Between sectors** it flies over everything, needs the fuel for the way there and to an airfield, and goes home by itself after the strike or when it is damaged.
- **A strike** comes before everything else, as a helicopter's drop: groups wait outside, no fight begins. With enemies in the sector 25 % for a hit of 10 points.
  It comes from the left or right edge of the whole map, the one farther from the target, so it is seen for longer (`StrikeTargetFromMiddle()`).
- **Landing** on the nearest airfield without enemies; without any it lands among them (50 points of damage to it and its crew).

## 2. The model and the pictures

1. **Look at the model first:** real length, height, tyres and weapons against the data of the real machine. No national markings.
2. **Cut it apart:** hull, wheels, each weapon, moving wings (if it has them) with a control object for their angle, gear legs and doors.
   Names of the parts and points as in `su24/b2_hull.py` and `b3_hull.py`.
3. **Previews at the game's size** first: colours `standard-e`, brightness and gloss as docs/vehicle-colour-standard.md. True to scale (0.9025 x 1.3).
4. **Render** with `tools/blender/render_tank_32.py`, one Blender at a time: 32 directions as a helicopter, films with `--film`, flames with `--film-layers jet`.
   Pack with `pack_helicopter.py`, `pack_shadows.py`, `pack_film.py`, `pack_wreck.py`.

**Always there**, as a helicopter's: `name`, `_trk`, `_shd`, `_lgt`, and:

| File | Content | Frames |
|---|---|---|
| `name_wpn` | each hanging weapon alone | 32 x 4 |
| `name_wps` | the shadow of each set of them | 32 x 16 |
| `name_noz` | the flames in the nozzles while the engines run | 32 x 8 |

**On the runway**, four directions (4, 12, 20, 28 of 32), read when needed and freed afterwards. The landing shows the same ones backwards:

| Films | Content | Steps |
|---|---|---|
| `_swp_` | wings from 45 to 16 degrees; for fixed wings one step would do, not tried yet | 117 |
| `_run_prt` | the wheels rolling | 16 |
| `_rot_` | the nose goes up | 49 |
| `_gup_` | the wheels go in | 61 |
| `_ign`, `_abn`, `_arot`, `_aup` | the afterburners: lighting up, burning, while the nose goes up, in the air | 16, 16, 49, 16 |
| `_irot`, `_iup` | the small flames of the landing: while the nose comes down, and with the nose up | 49, 16 |

The first three have the parts `_hul`, `_prt`, `_wpn` and the shadows `_hsh`, `_psh`, `_wsh`.

**In a strike**, two directions (right and left on the screen), 121 steps: `_stk_prt`, `_wpn`, `_psh`, `_wsh`, `_lgt`, `_jet`; each weapon in the air
`_prt`, `_psh`, for a missile `_jet`, 61 angles. **The wreck:** `corpses/name_wreck`, 8 directions.

- `framesPerDirection` is at most 255 and a sheet at most 65,535 pixels each way and 2^26 in all.
- The last picture of a film and the first of the next must show the same; check it, a jump there is seen at once.
- How far the nose may go up is measured on the model: 0.10 m must be left under the tail.
- **A file that is missing is not drawn**, and the log names it. The game goes on.

## 3. The data (vehicles.json)

The head of the file describes every key. Begin with the block of the Su-24M; what differs from machine to machine, in `"aeroplane"`:

| Key | What to put there |
|---|---|
| `spinUpMs`, `spinDownMs`, `engineSound` | the engines |
| `minutesPerSector`, `fuelPerSector` | the flight between sectors: 2 and 150; the tank holds 10000 |
| `crewRoles`, `minCrew` | the names of the seats; both needed |
| `takeOff` | the runway it needs, its run and the least one, its speed when it leaves the ground (tiles, tiles a second), wing span, sound |
| `landing` | its run from the touch-down and the least one, its speed then, a sound and how many seconds of it come before the touch-down. Without the block it stands there at once |
| `racks` | exactly two, missiles first: the rack's item, the points of the weapons on it, `flight` of the weapon |
| `strike` | speed and height of the pass, sound |
| `panel` | its own picture of the panel |

Weapons are entries of explosives.json (damage, radius, `BLAST_...` of explosion-animations.json), the racks of weapons.json. **None of them gets
`enemyUseUnlockAtProgress`**, or enemies would carry them. In `"effects"`: `exhaustPoints` the nozzles, `trackPoints` the main wheels (the tyres smoke there at the
touch-down), `lampPoints`, `sightPoint`.

Sounds are made by `tools/vehicle_sounds/`: `make_afterburner.py`, `make_flyby.py`, `make_landing.py`.

## 4. Its entries in the lists

Search the sources for `SU24`; every place found needs the new machine beside it. The list of section 4 of docs/helicopter-standard.md holds,
with `IsModelAeroplaneType()` and `IsModelAeroplaneBody()` in place of the helicopters' (theirs then hold for it too). The footprint of the hull holds what is lower than 1.65 m only, so people walk under the
wings; hull and wreck at most 255 tiles.

## 5. An airfield

A line in airfields.json, and in the map a straight strip of road tiles as long and wide as `takeOff` says. Nothing high may stand within the wings' reach beside
it or beyond its ends. The game's log says which tile is in the way. Decided in the editor, never in the code.

## 6. The landing

Seen when the player looks at the sector: on the screen already, or entered within 15 minutes of the game after the arrival. Otherwise, in combat, or where no
way is free, it stands there at once.

- **The way:** it lands on the lane where it will stand, comes in over the other end, rolls out and turns round, so that the whole runway lies ahead for the next
  take-off.
- **The film:** wings at 16 degrees, wheels out in the air, touch-down with smoke from the tyres, the nose comes down, the wings go back to 45 degrees, engines stop.
- **Meanwhile** the clock stands, orders are locked, nobody sees anybody, the camera follows. A fight that waits begins afterwards.

## 7. Shot down

On its way it is shot down by the SAM sites with the helicopters' rules: 25 points a hit, below 50 it breaks off, below 25 it is lost with its crew. On the ground it is a
vehicle: below 15 points it burns and leaves its wreck. It is never in the air of a sector where a fight could hit it, only in the films, so it has no fall.

## 8. What to check in the game

1. All 32 directions, with each set of weapons: layers, shadows, wheels.
2. Engines, taxiing beside a hangar, each refusal of a take-off.
3. Take-off in every direction the airfields allow, day and night, with a merc left behind and with nobody; the map's edge.
4. An order from the ground and from the air, a move and a strike, a move whose airfield is taken on the way, both airfields taken; one cancelled, one without the fuel for it; the home airfield lost on the way; no airfield left; SAM.
5. A strike with each weapon, from both sides, on an empty sector, a town, one with mercs, during a battle; CANCEL and Esc.
6. The landing with its sector on the screen, entered soon after, entered late, among enemies, at night; the next take-off from there.
7. The wreck. 8. Save and load on the ground, above the airfield, on the way, before the strike's box.
