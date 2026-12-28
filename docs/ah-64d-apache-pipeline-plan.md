# AH-64D Apache Longbow: analysis and pipeline plan, the first helicopter

Date: 2026-12-24. Branch: `Additional_Animations_Airplanes`. Status: **decided by the user on
2026-12-24 (section 10): as recommended, but dark glass, the rotor's smear of 22 and of 45 degrees both, and four flight
heights to compare in the game.** Stages B1-B3 and G1-G3 are written. **The user compared them in the game on 2026-12-25
and chose 200 px, 45 degrees and the gun twice as large; the rotors' speed looks natural.** The flight to another
place, G4, and the gun, B4 and G5, are done too, checked in the game by the user on 2026-12-25; of its two flashes the
user chose B, the flame with two side jets. The Hellfires, G6, are done and checked in the game by the user on
2026-12-26; of their two launch flashes the user chose B, the motor's long flame. What came out otherwise than planned
is in section 13. The hits in the air, G7, are done and checked in the game by the user on 2026-12-26. The crash and
the wreck, G8, are done and checked in the game by the user on 2026-12-26 (section 14); so is G9, the strategic map (section 15).

The road from the generated model `E:/ToBeMerged/Animations/VEHICLES/helicopters/AH-64D Apache Longbow.blend` to a
helicopter that drives on its wheels with the rotors standing, starts its engines, takes off, hovers, flies, shoots
a 30 mm gun and Hellfires from the ground and from the air, and lands.

**Made as the common standard for helicopters** (section 8): states, height, shadow, layers, weapons and data know
nothing of the Apache. The `Mi-24V Hind-E.blend` in the same folder is the check of it.

Used as they are: the vehicles' colours (docs/vehicle-colour-standard.md), wheel marks (docs/wheel-marks-standard.md),
downscaling (docs/downscale-standard.md), code shadow, particles, and the last truck's process
(docs/ural-4320-pipeline-plan.md).

Work folder: `E:/ToBeMerged/Animations/VEHICLES/helicopters/ah64/`. Previews in its `trial/`:

| File | Shows |
|---|---|
| `kabina_porownanie.png`, `kabina_A_przyciemnione_4x.png`, `kabina_B_przezroczyste_4x.png` | both cabins, in the render's size and the game's |
| `start_i_ladowanie.mp4`, `start.gif` | engines start, take-off, hover, landing, engines stop: put together from layers, in the game's size |
| `porownanie_rozmycia.mp4`, `rozmycie.png` | the turning rotor with different smears |
| `wysokosci.png` | on the ground, 80, 100 and 130 px up |

## 1. The answers in short

| | Question | Answer |
|---|---|---|
| 1 | Running gear | the present wheel layer, 16 phases, marks A+B+C+D; no steering; new only a second small layer for the tail wheel |
| 2 | Cabin | both variants work in the game's size; chosen: dark glass (L2) |
| 3 | Rotors: one layer or two | **two.** One would be over the PNG limit (82 of 67 Mpx) and force one speed on both |
| 4 | Driving only with standing rotors | kept, as a rule of the game. With separate layers it saves **no** frames (section 3.7) |
| 5 | A third level | **no.** The helicopter gets a height of its own, 100 to 200 px; the shadow can already be drawn anywhere |
| 6 | Take-off and landing | smooth, with **no** extra pictures: shown by the film |
| 7 | Weapons | the gun = the present turret layer drawn under the hull; Hellfires = the present rocket with eight rounds; switched as in the tanks; the barrel can be set exactly level; the gun twice as large (section 13) |
| 8 | Shooting on the ground with turning rotors | allowed: no extra frames, nothing to synchronise, less code than a ban |
| 9 | TAB, level 0 or 1 | works already, from the ground and from the air; the hit chance and the muzzle's height need small changes |
| 10 | Look | all present standards; brightness by day and night in vehicles.json |
| 11 | Cost | about 1950 small renders, **about an hour** of machine time once, some 60 MB of pictures |

## 2. The model (measured 2026-12-24)

| | |
|---|---|
| Object | one connected mesh, 1.21 million faces, one material, textures 4096, 2048, 4096; nose -X, up Z |
| Main rotor | 4 blades at 90 degrees, turns anticlockwise from above; axis at (-0.178, 0); the radar dome above it does not turn |
| Tail rotor | left of the fin, hub (0.751, -0.048, 0.103), two scissor pairs, repeats after 180 degrees |
| Wheels | two main ones, radius 0.0398 (24 px across in the game); a tail wheel, 0.0218 (13 px) |
| Stance | on its three wheels the hull stands 4.13 degrees nose up, as the real one |
| Gun | trunnion (-0.459, 0, -0.247); the barrel rises 9.85 degrees |
| Hellfires | four on **each** side, eight in all, yellow bands; the reference shows one side only |

**The raised barrel is not a mistake:** the real gun is stowed 11 degrees up
([TM 1-1520-238-10](https://apachehelicopter.tpub.com/TM-1-1520-238-10/css/TM-1-1520-238-10_271.htm)). It is a part of
its own after the cut and is turned down 14 degrees (its own 9.85 and the hull's 4.13): then it is exactly level. Checked.

**The 1990s:** the first production AH-64D was delivered in March
[1997](https://aerocorner.com/aircraft/boeing-ah-64d-apache-longbow/); the older sights in the nose are right for it.

**To be repaired in B1:** a hole where the aerial stood, garbled words for "UNITED STATES ARMY", a fifth blade of the tail
rotor (removed), a ragged rim of the front roof pane and a slot behind it, white leading edges of the blades. All panes
are cut out and replaced by clean ones, whichever cabin is chosen.

**Size** with the vehicles' common ratio 0.9025 (8.213 game metres a unit, packed at 1.3):

| | Real | In the game |
|---|---|---|
| Fuselage | 14.7-15.1 m by source ([aerospaceweb](https://aerospaceweb.org/aircraft/helicopter-m/ah64/): 14.68) | 508 px at most, **18 tiles** (the Ural 244 px, 8.7 tiles) |
| Main rotor | [14.63 m](https://aerospaceweb.org/aircraft/helicopter-m/ah64/) | 480 x 242 px, 17 tiles across |
| Tail rotor | 2.79 m ([migflug](https://migflug.com/afterburner/aircraft/ah-64-apache/), from a search extract) | about 90 px |

The widest hull frame has 508 px, the limit of a layer is 600.

## 3. Layers and pictures

### 3.1 What is drawn

Every layer has its own frame number and its own clock. All are placed by one common point, the hull's middle on the ground.

| Layer | Frames | Frame, px | Memory | Render |
|---|---|---|---|---|
| Hull, without everything below | 32 | up to 508 x 315 | 3 MB | 2 min |
| Shadow of the hull | 32 | up to 523 x 255 | 2 MB | 1 min |
| Main wheels | 32 x 16 | 100 x 65 | 3 MB | 11 min, both wheels |
| Tail wheel | 32 x 16 | 20 x 20 | 0.2 MB | with the main ones, cut in packing |
| **Main rotor** with the dome | 32 sharp, 64 smeared | 480 x 242 | 3 + 30 MB | 1.5 min |
| **Tail rotor** | 32 x (16 sharp, 16 smeared) | up to 71 x 95 | 12-20 MB | 11 min |
| Gun and its shadow | 32 x 4 elevations | up to 70 x 44 | 0.5 MB | 2 min |
| Gun's flash | 32 x 4 x 3 | small | 3 MB | 8 min |
| Hellfires left on the pylons | 32 x 8 | about 120 x 60 | 2 MB | 6 min |
| Lamps | 32 | small | 0.3 MB | 1 min |
| Wreck, 8 directions | 8 and shadows | as the hull | 1 MB | 7 min |

About 1950 renders, 51 minutes, and 6 for the paint's finish; some 60 MB (the Ural 23, the M923A2 92, the T-90 124). Hull,
shadow and rotors were timed in the trial (1.3-3.6 s a picture); wheels, gun, flash, missiles, lamps and wreck are
estimated from it.

### 3.2 The running gear

As the trucks': the wheel layer over the hull, its picture by the distance driven, one-sided dust on tyre, rim and tread
(A+B+C+D), rims lighter than the tyres. No steering; the hull turns through the 32 directions.

- Main wheels: `trackLink` **2.054 m**. A step of the game (3/13 m) turns them 40 degrees, a ninth of the pattern:
  clear of the half where the eye cannot tell the way.
- The tail wheel is smaller and turns 1.83 times as fast. It takes the same frame number and makes two turns in the 16
  phases: 9.5 % too fast, which nobody sees, and no second counter. A layer of its own, because one frame round all
  three wheels would be ten times as large.

### 3.3 The main rotor

- **One set for all 32 directions.** From the game's camera a level rotor looks the same whichever way the hull points. It is
  only moved to the hub's place. That is what makes it cheap: 64 renders, a minute and a half.
- The mast's top and the dome are drawn **with** the rotor: no gaps, no question which is in front.
- **32 sharp phases of one blade pitch.** One hull step (11.25 degrees) is then exactly as many phases as the rotor has
  blades (4 here, 5 on the Mi-24V), so standing blades turn with the hull while it drives.
- **Smeared phases** are the mean of 4, 8, 16 and 32 neighbouring ones of the 64 (5.6, 11, 22.5 and 45 degrees), 16 of
  each, with real transparency. They are computed when packing, nothing more is rendered. The true share of a blade is
  too faint on dark ground, so it is made stronger: 1.05, 1.2, 1.7 and 2.8 times.
- **The full speed's smear is chosen in vehicles.json,** 45 degrees since the comparison in the game (L3); the weaker ones
  belong to starting and stopping.
- **Speed shown: about 760 degrees a second,** not the real 1734. At the game's 40 pictures a second the real one
  moves 43 of the 90 degrees between two pictures, near one half, where the eye sees it stand or turn backwards (the
  wheels' rule). 760 is a fifth of the pitch and stays right down to about 20 pictures a second. **Both rotors' speeds
  are numbers in vehicles.json** (L3), to be tried in the game.

### 3.4 The tail rotor

It stands upright, so it needs all 32 directions, but its pictures are tiny. A second clock turns it, about 1350
degrees a second, a fifth of its own repeat. It is drawn over the main rotor when the tail points to the viewer
(directions 25-31 and 0-7), under it otherwise.

### 3.5 One rotor layer or two

| | One common layer | Two layers |
|---|---|---|
| Pictures | every direction with every phase: 512 sharp ones are 82 Mpx, over the limit of 67; with smears 348 Mpx, 1.4 GB | 80 and 1024 small ones, some 40 MB |
| Speed | one for both, the tail rotor looks too slow | each its own |
| Depth | one | the tail rotor before or behind the main one |
| Drawing | 0.16 Mpx a picture | 0.12 and 0.007 Mpx |
| Code | one clock | two clocks, the same function |

Two are better on every count that matters.

### 3.6 The states

Not a list of animations but **two numbers and one order**:

- `rotor speed` 0-1, rises and falls in 4.5 s; smear and sound follow from it;
- `height` 0-1, rises and falls in 2.6 s, softly at both ends;
- `order`: engines off, engines on, in the air. The numbers move to what was ordered, by the clock, also in turn-based
  combat.

| State | Drives | Flies | Shoots | In and out |
|---|---|---|---|---|
| Engines off, rotors standing | **yes** | - | yes | yes |
| Starting, running, stopping on the ground | **no** | - | yes | yes |
| Taking off, landing | no | no | no | no |
| In the air | - | yes | yes | no |

Stopped blades come to rest at the nearest sharp phase and stay there.

### 3.7 What the driving rule saves

| | Rotors may turn while driving | Only standing rotors |
|---|---|---|
| Everything in one picture | 32 x 16 x 16 = 8192 whole helicopters, 743 Mpx, 8 hours | 1024 |
| **Separate layers** | 32 + 512 + 80 + 1024 small ones | **the same** |

So the rule brings no frames, but it is worth keeping: clear states, one condition in one place
(`CanVehicleDriveInTactical`), and it is true to life. The same count shows that shooting on the ground needs no such
rule.

### 3.8 The cabin

**Chosen: dark glass** with soft reflections and nothing seen inside. One layer less, and an empty helicopter needs no
empty seats. The panes are clean ones, cut in anew, so the model's painted ones are gone.

The clear cabin was tried and works too: the gunner's helmet (about 10 px) reads as a person at 100 %. A later
helicopter may use it with the crew as a layer of its own, a man a seat.

### 3.9 What keeps the pictures few

1. No layer multiplies another. 2. One set of the main rotor for all directions. 3. Smears computed, not rendered. 4.
The rotor's shadow is its own picture, moved. 5. Take-off, flight and landing move the same hull picture. 6. States
are speeds, not pictures. 7. All wheels in one render.

## 4. Height

### 4.1 Why no third level

`bLevel` is 0 or 1 in about a thousand lines of over a hundred files: map data (`gubWorldMovementCosts[..][..][2]`),
structures, path search, line of sight, AI, saves. A third value touches all of them, for one kind of unit. And a
helicopter in the air stands on nothing: it has no floor, no walls, no stairs, which is all a level is for.

### 4.2 A height of its own

- `bLevel` stays 0. The height goes to `dHeightAdjustment` / `sHeightAdjustment`, which the game has for jumps and
  crows: drawing, picking with the mouse, the muzzle and saves already use it. It is set directly, not by
  `SetSoldierHeight()`, which would change the level.
- One function answers "how high is it" for sight and shots: `CalculateSoldierZPos()` adds the height there. The original had
  such a case already, for a strafing plane.
- **Chosen in the game: 200 px**, 1024 units, four storeys. Four heights were compared there (L4), a list in
  vehicles.json: **100, 130, 160 and 200 px**. 100 px = 512 units = two storeys: over every one-storey roof and the
  people on it. The next two are 666 and 819 units. Sight and shots use the true height, so the picture and the hits
  agree at each of them.
- What a tile does to those who enter it is skipped in the air: water, mines, doors, fences, dust.

### 4.3 Order of drawing

| | Drawn |
|---|---|
| On the ground: shadow, gun, hull, wheels, missiles, lamps | where vehicles are drawn now |
| Rotors on the ground; the whole helicopter in the air | in a **new pass** after the soldiers, the roofs and the people on them |

The new pass is needed because smeared blades are transparent: what is drawn after them would cover them. In the air the
helicopter's Z lies above roofs and trees.

### 4.4 The shadow

The present shadow gets its place, its mask and its depth separately, so it can be drawn anywhere: **no new
pictures.** For every pixel of height it moves 0.367 px to the left and 0.041 px down from the point under the
helicopter: 37 and 4 px at 100, 73 and 8 px at 200.

- The gap between hull and shadow tells the eye that it flies; on the film it is unmistakable.
- **The rotor's shadow needs no pictures either:** the shadow of a level rotor is the rotor's own picture, moved by
  (-45, +127) px for its own height and further with the flight. Standing blades go into the hull's mask; turning ones
  darken by their transparency (a small new function).
- In the air the shadow also falls on roofs, trees, vehicles and people. It is always placed as on the ground: over a
  roof the exact place would be 18 px to the right and 52 px higher, but moving it there at once would make it jump at
  every edge of a roof. If the plain way disturbs in the game, the shadow is raised softly by the share of roof under
  the helicopter.

### 4.5 Take-off and landing

The film shows them, put together from the layers: one hull picture all the time; its height, the shadow's distance
and the rotor's clock change smoothly. In the hover it sways by 1.6 px. New are only two particle sheets, dust and
spray blown out in a ring, by the ground's kind.

Landing first checks the place under the helicopter (L9) and reserves it, so that nobody walks in. Taking off frees it
at half height.

## 5. Weapons and aiming

**5.1 The 30 mm gun** in the first hand. The layer for tank turrets does it all: 32 directions of its own, offsets,
muzzle, flash, turning time. New is only that it is drawn **before** the hull. Tested in 8 hull directions with 5 gun
angles each: no pixel of the gun that should be seen is lost. It turns up to 90 degrees from the nose (the real one at
least 86); beyond that the hull turns first. Ammunition: explosive rounds by the present `AMMO_HE` (a small explosion
where they hit) and armour-piercing ones.

**5.2 Hellfires** in the second hand, switched as a tank's weapons. The present rocket launcher gives the missile, its
smoke trail and the explosion. New: more than one round (the grenade launchers' drum, made wider), the missile starts
at the pylon, the hull turns to the target, a fired missile vanishes from its pylon. For the flash of the launch the
user proposed the ball of fire, the third of the gun's previews (2026-12-25).

Decided by the user on 2026-12-25 from previews: **R1** both launch flashes, A the ball of fire and B the motor's long
flame, to compare in the game (B chosen there on 2026-12-26); **R2** the missile in flight as large as on its pylon;
**R3** a light, unbroken trail of its own; **R4** it speeds up, 12 tiles in about 0.6 s; **R5** the largest blast,
`ZGRAV_A.sti` (in the game's data, used by nothing before); **R6** damage 120, radius 8; **R7** loaded on the ground
with the engines off, each missile an item. Range as the Javelin, AP of a shot as a tank's cannon.

**5.3 On the ground with turning rotors:** allowed.

| | |
|---|---|
| Pictures | none more |
| Control | rotor by its speed, gun by its turning time, flash by the shot's start: three clocks |
| Synchronising | none; they share only the place |
| Code | a ban would need a condition and a message, no ban needs nothing |
| Speed of the game | 0.12 Mpx of transparency a picture, some 5 Mpx a second; measured in G2 |

**5.4 TAB.** Nothing between the key and the shot looks at the shooter's own level, so level 0 and 1 can be chosen
from the ground and from the air today. To change: the bonus for shooting from above, the muzzle's height, the tanks'
blind spot (none in the air). TAB itself moves the view by one storey (`ChangeInterfaceLevel`); looked at with the
helicopter at 200 px in G5. A roof stops a shot from above at someone inside, as it should.

**5.5 Being hit in the air.** Sight and bullets know two bands of height, ground and roof, four cubes each. A third
one, "air", from the helicopter's own height upwards (cubes 8-11 at 100 px, 16-19 at 200), lets it keep its own
footprint up there: some eight places in `LOS.cc` have the same few lines and get one common helper. Ground
explosions, people below and other vehicles must not find it: `WhoIsThere2()` keeps to its two levels and the
helicopter is asked for by a function of its own. The movement costs look only at the two old bands, so people walk
under it freely.

## 6. The look

**Colours:** `standard-e` since 2026-12-25, American drab: an ash grey olive (docs/vehicle-colour-standard.md, section 8).
Planned and first packed was `standard-c`, saturation 1.8, which ran into green in the game.
Brightness by day and by night in vehicles.json, as the others.

**Materials.** The generated map gives paint, glass, rubber and metal nearly one finish. In B1 they are told apart:

- **paint:** the model's own roughness map, its middle about 0.55, through `paint_finish.py`: local contrast, lighter
  edges, soft dust;
- **glass:** dark and smooth, a soft reflection, no mirror of the sky;
- **blades:** dull, their leading edges toned down;
- **rubber** about 0.9, **bare metal** of the hubs, mast and pylons about 0.45;
- **missiles:** their yellow bands must survive the palette; looked at in the game's size.

**What went wrong before and is done right from the start:**

| Found on | Fault | Here |
|---|---|---|
| Tigr-M, M923A2 | one matt roughness (0.85) made the paint flat | the model's own map, finish in B1 |
| Tigr-M, M923A2, 2S19 | colours matched to a picture: grey, cool | `standard-c`, no picture |
| T-90 | a wheel jumped by a few pixels | pivots on fitted centres, checked over all phases; the same for both rotors |
| Tigr-M, M1025 | wheel marks like a propeller | one-sided dust, a whole turn in 16 phases |
| M1025 | dust lost on rims of the hull's colour | the rims' contrast checked at the game's size first |
| T-90, M1A2 | white glare on flat plates | looked at on the stub wings; `standard-e` softens the lights by a third only, the round hull needs its shine |
| T-55, T-90 | the flash rolled about the barrel | no roll, it only grows and fades |
| M923A2 | exhaust and dust too low by the tyres' depth | the ground is taken from the tyres |
| tank parts | hull and turret from two models never matched | everything from this one model, one light |
| M923A2 | three renders at once slower than one | one Blender at a time |

## 7. What exists, what is extended, what is new

| Ready | Extended | New |
|---|---|---|
| 32 hull directions, driving, footprint | drawing range past the screen's edge | rotor speed, height, order: the states |
| wheels in 16 phases, marks | tail wheel layer | rotor layers, their smears and shadow |
| shadow with a free place | shadow over roofs in the air | pass for rotors and flying helicopters |
| height of a soldier in drawing, picking, muzzle, saves | sight, shots and hit chance with that height | take-off, landing, place check |
| turret layer, muzzle, flash, turning time, elevation by distance | drawn under the hull, limited arc | straight flight at any angle |
| rocket with trail and explosion, drum of rounds, exploding bullets | eight Hellfires, start at the pylon | third height band for hits |
| switching two weapons, crew seats, Driver's AP, fuel, cargo, lamps, exhaust | "armed vehicle" also means a helicopter; Pilot and Gunner | rotor wash, crash |
| AIR as a way to travel, enemy airspace | an ordinary group may fly | `"kind": "helicopter"` in the data |
| TAB, choice of level; 3D wrecks | | |

Skyrider's helicopter stays as it is: another vehicle type with its own strategic code. The new kind does not use it, and its
checks do not catch the Apache.

## 8. The standard for helicopters

**A new helicopter needs a model, a handful of points and data, no code** beyond its entry in the lists (profile,
body, type).

`vehicles.json`, as written in G1-G3:

```
"kind": "helicopter",
"hull": "anims/vehicles/ah64.sti",
"turret": "anims/vehicles/ah64_gun_x2.sti",
"helicopter": {
    "rotor":     { "blades": 4, "hub": [2.05, 0, 3.74], "radius": 6.6, "degreesPerSecond": 760, "smear": 45 },
    "tailRotor": { "repeatsAfter": 180, "degreesPerSecond": 1350 },
    "spinUpMs": 4500, "spinDownMs": 4500, "climbMs": 5200,
    "flightHeights": [200], "hoverSway": 1.6,
    "engineAp": 10, "takeOffAp": 10, "landingAp": 10,
    "rotorSound": "sounds/heli1.wav"
}
```

Each later stage brings its own keys. G4: `"flightSpeed"` 10 (tiles a second), `"flightApPerTile"` 0.5,
`"flightFuelPer100Tiles"` 600, `"hoverFuelPerMinute"` 60 (the tank holds 10000); without them these values hold. G5
`"gunItem"` (a gun of weapons.json; without it the machine is unarmed), `"gunArc"` 90 (degrees to each side). G6 one
block, `"rockets"`: `"item"` (their launcher in weapons.json, whose calibre names the missile), `"points"` (one for each
missile, in the order they leave), `"picture"` and `"angles"` (the missile in flight, and the degrees down it is
rendered at), `"flash"`, `"startSpeed"` and `"acceleration"` (tiles a second, and that a second); without it the machine
has none.

Points are metres [forward, right, up] from the vehicle's middle, as today. With one height in the list there is one
flight height. AP, fuel and flight speed are first values, to be balanced in the game.

**Pictures by name**, next to the hull: `_shd`, `_trk` (all wheels), `_lgt` as now; new `_mro` and `_mrs`, the main
rotor sharp and smeared, `_tro` and `_trs`, the tail rotor sharp and smeared, `_msl` the missiles still on their pylons; later the optional
`_crw`, a crew behind clear glass, and `_air`, another hull for the flight. A missing one is simply not drawn.

**Rules:** 64 sharp phases to a blade pitch (a hull step is twice as many of them as there are blades); four smears of 16 phases, 1/16, 1/8, 1/4 and 1/2 of the pitch, 1.05, 1.2,
1.7 and 2.8 times stronger; speed shown at most a fifth of the pitch a picture; the rotor level and drawn without the
hull; one model for all parts; pivots on fitted axes.

**Checked on paper with the Mi-24V:**

| Mi-24V | Covered by |
|---|---|
| five blades | one hull step = 10 of the 64 phases; about 608 degrees a second |
| 17.5 m long: hull and rotor each about 580 px at the common scale (reckoned, not measured) | just inside the limit of 600 px a layer |
| tail rotor of three blades | `repeatsAfter` 120 |
| wheels fold in the air | `_air` |
| gun in a turret under the nose | the gun layer |
| rocket pods and missiles under the wings | `"rockets"`, `_msl` |
| camouflage; clear cabin with crew | nothing new; `_crw` |

**Tools:** `render_tank_32.py` has the passes for rotors, missiles and the gun under the belly, `pack_helicopter.py` makes
their files, `vehicle_plan.py` with `make_shape_jsd.py` the footprint by the shape.

## 9. Risks

| Risk | Answer |
|---|---|
| **18 tiles long:** tight on the ground, hard to turn among trees, longer path search | flight is the normal way to move; the footprint follows the shape (wide nose, thin tail); search time measured in G1 |
| A vehicle is drawn only while its middle is less than 40 px outside the screen (read in the code): over 200 px of an Apache would vanish at once | a wider range for the passes that draw vehicles; helps all of them |
| In the air it hides up to 500 x 300 px of the ground, and at 200 px of height its own target place lies far below it | people and vehicles under the cursor are picked before the flying helicopter |
| Rotor seems to stand or turn backwards | speed limited as above, taken from the clock; checked on film and in the game |
| The generated model: letters, holes, panes | repaired in B1, previews before the full render |
| Layers do not fit by a pixel | one model, one camera, fitted axes; compared with the whole render in every direction |
| Hits, sight and explosions around a flying target | a stage of its own (G7) with unit tests; done, section 13 |
| Enemies do not know helicopters | they shoot at what they see, as at a man on a roof; no new tactics in this plan |
| Too strong: sees and shoots over everything | AP, fuel, few Hellfires, loud engines, thin armour; all in data |
| Transparent rotor costs time in every picture | measured in G2 on this PC; the smeared layer can be made smaller |

New save version (121); a new game is needed, as after every new vehicle.

## 10. Decisions

Taken by the user on 2026-12-24.

| | Decided | Not chosen |
|---|---|---|
| **L1** size | A: the vehicles' common ratio, 508 px, 18 tiles | three quarters, 381 px |
| **L2** cabin | **A: dark glass** | partly clear with the crew |
| **L3** turning rotor | **both smears, 22 and 45 degrees,** chosen in vehicles.json, with the speed of both rotors; **45 after the game check of 2026-12-25**, the speeds kept | 11 degrees |
| **L4** flight height | **four heights to compare in the game: 100, 130, 160 and 200 px**; the user picks after flying them: **200 px (2026-12-25)** | 80 px |
| **L5** flight path | A: a straight line at any angle; the hull turns, then flies | tile to tile in 8 directions |
| **L6** barrel in the air | A: lowered by the target's distance, 0, 11, 22 or 33 degrees; level at rest | always level |
| **L7** Hellfires | A: eight, as on the model | four |
| **L8** keys | A: Page Up and Page Down and the panel's stance buttons. Up: engines on, take-off, the next height. Down: the height below, landing, engines off | a key with a menu |
| **L9** landing place | A: footprint free, level and dry | also no tree in the rotor's circle |
| **L10** shot down | A: falls turning and smoking, explodes, leaves a 3D wreck | explodes at once |
| **L11** strategic map | A: a group of its own, 10 minutes a sector as Skyrider, not through airspace held by enemy SAM sites | without the SAM rule; on roads |
| **L12** crew | **two people, Pilot and Gunner, roles as in the ground vehicles**: anyone may take either seat, the Gunner takes over if the Pilot cannot | chosen mercs only |

**Settled:** the gun turns within 90 degrees of the nose; fired Hellfires vanish from the pylons; colours
`standard-c`, saturation 1.8, as on all previews; the tail wheel turns; hover sway 1.6 px; the times of section 3.6;
nobody able to fly or no fuel: it lands by itself on the nearest free place; rocket pods are only decoration; it
arrives in a sector as it left the last one, in the air or on its wheels.

**Later, not in this plan:** nose down in fast flight (32 more hull pictures, `_air`), rockets of the pods, enemy
helicopters.

## 11. Stages

Every stage ends with previews or a build with unit tests; the game is checked by the user; commits on request.

| Stage | Content | To see |
|---|---|---|
| **B1** | repairs; hull, wheels, rotors, gun and missiles cut apart; dark panes; barrel levelled; finish, marks, stance, points | previews at the game's size |
| **B2** | hull, shadow, wheels, missiles, lamps in 32 directions; footprint by the shape | sheet of all directions |
| **G1** | the Apache on the ground: kind, data, schema, profile 243, body 41, seats, cargo, driving, standing rotors, drawing range | drives beside the other vehicles |
| **B3** | main and tail rotor, `pack_rotor.py`, both smears | film |
| **G2** | rotor speed, layers, new pass, sound, driving rule, keys, saves; speeds and smear in the data | starts and stops its engines |
| **G3** | four heights, shadow, take-off, hover, landing, place check, dust | takes off, changes its height, lands: **the comparison of L4** |
| **G4** | flight: path, AP, fuel, noise, no getting out, sight from above, landing by itself | flies over houses |
| **B4** | gun with its elevations, flash | previews |
| **G5** | gun, calibre, ammunition, arc, TAB, hit chance | shoots from the ground and the air |
| **G6** | Hellfires, their launcher and calibre, pylons, vanishing missiles | fires all eight |
| **G7** | the air band: being seen and hit, explosions, enemies' fire | enemies shoot it |
| **G8** | crash, wreck (3D, burnt, as the others) | shot down |
| **G9** | strategic flight, airspace; `docs/helicopter-standard.md` with the steps for the next one | flies between sectors |

After G3 the look is proven, after G6 it is a weapon, after G8 a complete unit. G1 to G3 are common ground for every
later helicopter.

**Unit tests** for what needs no engine: the two numbers' course and the states, frame by speed and angle, hull step =
blades, the straight path's tiles, the gun's arc, the height bands, the data's limits.

## 12. Places in the code (read 2026-12-24)

| Stage | Place | What |
|---|---|---|
| G1 | the Ural's commit 8bad0c4dd | the list of about 30 places for a new vehicle |
| G1 | RenderWorld.cc 124-127, `CalcRenderParameters` 4843 | a wider range: about 270 px at the sides, 350 below, 70 above |
| G1 | RenderWorld.cc 2070-2109 | the vehicle's layers; the gun goes before the hull |
| G2 | RenderWorld.cc 139-158, 442-461, 567; RenderWorld.h 48-64 | the new pass after ONROOF, before TOPMOST; bit 0x00080000 is free; the row check uses `TILES_ALL_DYNAMICS` |
| G2 | `TurnTankTurretOnItsOwn` Soldier_Control.cc 4763, called from Overhead.cc 1130 | the pattern for a value that runs by the clock |
| G2 | `CanVehicleDriveInTactical` Vehicles.cc 1827, Turn_Based_Input.cc 3229 | the driving rule and its message |
| G2 | Turn_Based_Input.cc 1682, 1690; `GotoHigherStance` Handle_UI.cc 5230; Interface_Panels.cc 1738, 3880, 3930 | keys and stance buttons |
| G2 | `HandleVehicleMovementSound` Vehicles.cc 1914 | rotor sound |
| G3 | RenderWorld.cc 1217, 1307-1317; crows Soldier_Ani.cc 1019-1080 | height and Z in the air |
| G3 | `RenderVehicleShadow` RenderWorld.cc 393, 1591 | shadow by height; rotor's shadow |
| G3 | `EVENT_SetSoldierPosition` Soldier_Control.cc 1872 | what a tile does, skipped |
| G3 | `OkayToAddStructureToTile` Structure.cc 418, 723; WorldMan.cc 1066 | footprint in the air, landing check |
| G3 | Vehicle_Particles.cc 344, 440, 639 | no wheel dust in the air, rotor wash |
| G4 | Overhead.cc 1088-1118 (the old angle is still there as a comment), 1352; `MoveMerc` Soldier_Control.cc 6893 | straight flight; the step's end test asks for 8 directions |
| G4 | `FindBestPath` PathAI.cc 483, `NewOKDestination` Overhead.cc 3141 | a simple branch: the tiles under the line |
| G4 | Vehicles.cc 1130, 1158; `CrewSightPoint` Vehicle_Particles.cc 130; `CalculateSoldierZPos` LOS.cc 1322 | fuel, getting out, sight |
| G5 | Soldier_Control.cc 4405-4426; `IsPlayerArmedVehicle` Vehicles.cc 1586, `EquipPlayerTank` 1271 | turret, armed vehicle, weapons |
| G5 | Interface_Panels.cc 1441, Turn_Based_Input.cc 3550, Interface_Items.cc 2066 | switching weapons, their slots |
| G5 | Weapons.cc 458, 2797; LOS.cc 1598 | shooting down, blind spot |
| G6 | Soldier_Control.cc 2347 (asks for a rocket launcher before an armed vehicle), 2618; Weapons.cc 1223-1310; Items.cc 676-870 | launch, drum |
| G7 | LOS.cc 1010, 2802, 3660, 3681, 3918, 4114, 4355, 4548, 4673 | height bands |
| G7 | `WhoIsThere2` WorldMan.cc 1483; Handle_UI.cc 2167, UI_Cursors.cc 1152, Soldier_Control.cc 9295; Explosion_Control.cc 1076-1097 | who is where |
| G7 | TacticalAI: Attacks.cc 295-1275, AIUtils.cc 846-1128, FindLocations.cc 299-349 | enemies' targets |
| G9 | Strategic_Movement.cc 2224, Map_Screen_Helicopter.cc 2266 (`fEnemyAirControlled`) | travel, airspace |

## 13. What came out otherwise than planned (2026-12-25)

**The model and the pictures (B1-B3)**

- **Two sizes of the gun** (the user's wish of 2026-12-24): the barrel's mount, the barrel and the muzzle brake as on
  the model, `ah64_gun.sti`, and twice as large, `ah64_gun_x2.sti`; the turret under the belly is the same. In the
  game's size the original almost vanishes under the nose; the large one is clear from the front and the sides, its
  muzzle stands 14-15 px in front of the nose. vehicles.json `"turret"` chooses; **the user kept the large one after
  the game check of 2026-12-25.**
- **The barrel's lowest angle on the ground:** the large barrel touches the ground at about 15 degrees down, the
  original at 27. G5 must keep it above that; in the air there is no such limit.
- **The tail wheel** stays in one layer with the main wheels (`_trk`): the wheels' box is small enough, a file less.
- **The main rotor** got 64 sharp phases instead of 32 (steps of 1.4 degrees), so slow blades move evenly. The smeared
  phases are 16 a level.
- **The tail rotor** has 16 sharp and 16 smeared phases in each direction, the smeared ones over 90 degrees. Its
  shadow is left out: it is thin and falls on the fin's.
- **Lamps:** red, green and white position lamps on the wing tips and the fin, and the landing light under the nose.
  SHIFT+H as in every vehicle.
- **The panes** are part of the hull, dark, with a material of their own. Pockets behind the tail rotor's gearbox and in the
  fuselage, found when the parts were cut, are closed.
- **Colours** `standard-c`, saturation 1.8, at first; `standard-e` since 2026-12-25, the user's choice of three
  (docs/vehicle-colour-standard.md, section 8). The packed hull is darker than the other vehicles (mean 62 of 255,
  60 in `standard-e`, the trucks 82-89), so its `"brightness"` is 1.05 by day and 0.35 by night.
- **The footprint** has 62 tiles straight and 60 across the corners. The belly of the tail boom hangs under 1.2 m, so
  it is solid to the ground: nobody walks under it.

**The game (G1-G3)**

- All of the behaviour is in `src/game/Tactical/Helicopter.h/.cc`; docs/vehicles-current-implementation.md, section
  24, describes it.
- **On the ground** hull, wheels, missiles, gun and the tail rotor are drawn where the vehicles are, only the main
  rotor in the new pass. In the air everything is.
- **One flight height, 200 px,** since the comparison: Page Up takes off straight to it, Page Down lands from it. The climb
  takes 5.2 s (`"climbMs"`), as fast as between the four heights. More heights in the list work as before.
- **The border** between the two is one storey, 50 px (half of the lowest flight height if that is less): up to it the
  machine stands in the way, above it nobody meets it.
- **Climbing on** counts as a take-off for AP, each height below as a landing.
- **Engines on or off** is an order of its own: one press of Page Up starts them, the next one takes off (it waits for
  the full speed).
- **An empty machine in the air** or one with a Pilot unable to fly lands as soon as its place is free.
- **Entering a sector** it stands on the ground with its engines off; by air among enemies it hovers (G9, section 15).
- **Night sight** 8 tiles for both of the crew.
- **The mast:** only its tube and the radar dome stand still (`mast_top`, from 0.0275 units above the hub); the four arms
  of the rotor's head below them turn with the blades (`main_rotor`). The first cut had left the arms with the dome.
- **Pieces of the machine left on the ground** showed in the game check. It was an old fault of the engine that every
  vehicle had, the largest most of all; docs/vehicles-current-implementation.md, section 25, has the cause and the cure.
- **The wider range at the edges** (made for this machine in G1) now serves every vehicle and every wreck of one, each
  as far as it needs (`FarTiles` in RenderWorld.cc).

**The flight to another place (G4, 2026-12-25)**

- **The order** is the one every vehicle knows: a click on the map. In the air the whole map is only ground under it:
  no doors, items, exits or cliffs under the cursor, any visible tile will do. The way is marked with the
  usual footprints, on the roofs where a roof is seen.
- **Straight at any angle:** the hull turns to the course first (0.07 s for each of the 32 steps), then it speeds up,
  brakes softly and stops over the tile's middle. The last tile and a half it slides without turning. Sent elsewhere
  on its way it comes round in a curve.
- **It does not walk:** the soldier stays in his standing animation and the helicopter's own clock moves him
  (`AdvanceHelicopterFlight()`), always in steps of 5 ms, so the way does not depend on the frame rate. The path
  finder and the 8 directions are left out altogether.
- **AP** by the straight distance, rounded up, from the Pilot's: 20 tiles for 10 AP. In combat an order it has not
  enough AP for is refused as a whole, so it never hangs half way until the next turn. Each point is taken on its way.
- **Fuel** for each tile flown, and for each minute in the air out of combat.
- **Seen and heard:** each tile makes the noise of a driving vehicle (25) and its crew looks around. An enemy in sight
  stops it, as a merc on foot; it brakes within 3 tiles or so. An interrupt stops it too, and it flies on by itself
  when the interrupt was hidden.
- **What lies on the ground** does not reach it: mines, water, smoke, fences, smells.
- **Higher and lower ground** under it is evened out softly, the picture does not jump.
- **By itself:** nobody able to fly it, or no fuel: it lands where it is or, over a house, water or people, flies to
  the nearest free place first. On the ground without fuel its engines stop.
- **It lands** in one of the 8 directions its footprint is known in: the hull comes round to it on the way down.
- **Under the cursor** people and vehicles come before a helicopter in the air, and the selected one is not in its own
  way: its picture hides up to 500 x 300 px of the ground, a click there sends it there.
- **It stays in the sector:** no way out by air until G9.
- **Saves:** version 122 keeps the target, the speed and the AP not yet taken, so it flies on after a load.

Checked in the game by the user on 2026-12-25, and before that by a script inside the running game (sector A9, new game):
an order by the mouse, 33 tiles over the houses, sent elsewhere at full speed, saved and loaded in the middle of a
flight, stopped by an enemy in sight and by an interrupt and flown on after it, turns ended in combat (12 tiles took
7 AP of 25; a target too far refused), no landing on a roof, the Pilot fainted (it flew to a free place and landed),
fuel run out, driving again after the engines stopped. Found by it and cured: an order given on the ground with
the engines running made it drive; now it is refused until it is up in the air. In combat the first click shows the
way and its AP and the second one sends it, as for every merc; out of combat one click is enough.

The scripts are kept in `E:/ToBeMerged/Animations/VEHICLES/helicopters/refresh_check/flight_check/` (`on.py` puts the
check into the sources, `off.py` takes it out, `go.ps1` builds and runs a calm and a combat scene side by side).

**The gun's pictures (B4, 2026-12-25)**

- **Six steps of the barrel** instead of four: 0, 11, 22, 33, 44 and 55 degrees down. From 200 px a target 7 tiles away
  lies 49 degrees below, one 12 tiles away 34, one 30 tiles away 15. So the barrel lies on the bullet's line.
- **Its flash** is a picture of its own for each step, 32 directions of 4 frames, 110 ms. The barrel hides what is
  behind it. `render_tank_32.py --belly-fire` renders it.
- **Its shape, chosen by the user in the game on 2026-12-25:** `ah64_gun_b.sti`, a flame ahead and one out of each side of
  the muzzle brake (`--flash jets`). Version A, one long flame, is out of the game's data. The third of the previews, a
  ball of fire, is kept in mind for the Hellfires (5.2).

**The gun in the game (G5, 2026-12-25)**

- **The M230** is a weapon of weapons.json (2212), calibre 30x113 mm, belts of 300 rounds, explosive (3086) and
  armour-piercing (3087): single shots and bursts of 5, 10 and 20. It has no pictures of its own among the items yet: it borrows a
  machine gun's, its belts the 7.62 mm boxes'. Its numbers are first values, to be balanced in the game.
- **A vehicle's gun never gets `"enemyUseUnlockAtProgress"`.** The M230 had it at 0 for some hours, which put the cannon
  (164 kg) into the hands of enemies on foot: they fell from exhaustion after a short run and stayed lying. Cured the
  same day, with a guard in the code (docs/enemy-equipment-progress-plan.md, section 8).
- **Given as the turret Hummer's gun:** at creation and on boarding, not to be taken out or dropped. The Gunner's
  Marksmanship and experience count. While the cars stand in A9 for testing, a spare belt of each kind lies in the cargo.
- **It turns at its own pace** (`"turretStepMs"` 90 for each of the 32 steps) with the helicopter's clock, 90 degrees to each
  side, and never through the tail. To a target further round the hull turns first. After the last shot it stays on its
  target for 4 seconds, then it goes back ahead and level.
- **When it fires:** hovering or on the ground, there also with turning rotors. Not on its way, nor climbing or landing,
  and not beyond the arc on the ground with the engines on, where the hull cannot turn; a message says so.
- **On the ground the barrel stays level** (the target is as high as the gun), so it never touches the ground.
- **From the air** it fires down at both storeys, with the bonus for it and without the penalty for firing up at a roof.
- **The flash** is drawn under the hull or, turned to the viewer's side, over it.
- **The gun's mount** showed as dots through the hull on the ground: a layer that lies wholly beside the vehicle's middle
  began its depth with the middle's own. A layer under the hull now has the depth of its real distance
  (`FillZStripsAtDistance()`); the layers over a hull stay as they were.
- **The machine jumped down at each shot** (the user's film, 2026-12-25): for one to three pictures it was drawn on the
  ground, 200 px lower. Every vehicle that begins an animation without moving was put at height 0
  (`EVENT_InitNewSoldierAnim()`), and `UpdateHelicopter()` lifted it back later. A helicopter's height is now left alone there.

Checked by the user in the game on 2026-12-25 ("it works"). By a script inside the running game (sector A9): shots and bursts ahead, to both
sides, behind (the hull turned first), at 5 to 50 tiles and at a roof, on the ground with the engines off and on, and
from the air; two shots by the mouse and the Look key; the refusals (nobody aboard, climbing, on its way, beyond the arc
with the engines on); a burst with an order to fly given in the same moment; the reload; both flashes. In combat its
bursts hit, the AP came from the Gunner, and the turns ended and came back. The drawn height, compared with the
machine's own in every picture: 22 jumps before the cure above, none after it in the same shots and in ten fights. In 42
bursts at people the attack counter came back to 0 each time; in one fight before them it had stayed at 1 after a burst,
which did not come again and is not explained. The scripts are kept in
`E:/ToBeMerged/Animations/VEHICLES/helicopters/refresh_check/gun_check/`.

**The Hellfires (G6, 2026-12-26)**

- **Two items:** the launcher `HELLFIRE_LAUNCHER` (weapons.json 2213) in the second hand and the missile `AGM114_HELLFIRE`
  (explosives.json 4018), eight of them on the pylons, each a thing of its own as in the drums of the grenade
  launchers. They borrow the Javelin's and the Carl-Gustaf warhead's pictures. No dealer sells them yet.
- **Switched** as a tank's weapons: CTRL+Q or the weapon's box. With the missiles in hand the gun goes back ahead.
- **The panel is the tanks'** (`HasTankPanel()`): both weapons and eight big cargo pockets, one missile each, in place of
  sixteen small ones.
- **They leave one by one,** the lower ones first, left and right in turn, and vanish from their pylons (`_msl`).
- **The hull points at the target:** exactly in the air, to the nearest of its 8 directions on the ground. There with
  the engines on it cannot turn; a message says so.
- **The flight** is a bullet's, which hits what stands in its way, but `MoveHelicopterRocket()` moves it: 8 tiles a second
  at first and 32 more each second, 12 tiles in 0.73 s, 20 in 0.93 s. Its picture has 32 directions and 7 angles down, the
  nearest of them is shown, with the motor's flame. The trail's puffs are laid by the length of the way, not by the
  pictures a second, so it has no gaps; `game.json` `"particles"` sets it (`rocket_trail`, `rocket_launch`).
- **The trail looks pink at seven in the morning:** the game's own dawn light (231, 199, 199). By day it is light grey.
- **No nearer than 5 tiles from the air:** it would have to dive too steeply.
- **On the ground no target whose blast would reach the machine itself** (`HelicopterHurtsItself()`: the blast's radius
  counted from its own footprint, about 15 tiles ahead of its middle). Without this rule a missile 14 tiles away took 48
  of its 100 points once and destroyed it another time: the nose is 6 tiles ahead of the middle, and the old rule
  doubles wounds over 50 from explosions for vehicles that are no tanks.
- **From 400 pixels a missile burst under the machine instead of flying**, at most targets nearer than 15 tiles. The
  bullets count in numbers that end at 2047 height units, and 400 pixels, the most `flightHeights` allows, are 2048. The
  height of every line of sight and fire now ends at 2000 units (`HIGHEST_LOS_Z` in LOS.cc); the picture still leaves the
  rail. The gun and the crew's sight use the same height. From 200 pixels nothing changes.
- **One missile can destroy a parked vehicle** for the same reason, and that vehicle explodes in its turn: in the check a
  destroyed Paladin 14 tiles away took the standing Apache with it.
- **Two launch flashes** were compared in the game: A, a ball of fire (`--flash billow2`), and B, the motor's long flame.
  The user chose B on 2026-12-26: `ah64_hf_b.sti`, `'missile_flash': 'flame'` in render_tank_32.py.

Checked in the game by the user on 2026-12-26, flying at 300 pixels; the flight height here stays at 200, the user's
choice. Checked before by a script inside the running game (sector A9): eight shots from the air ahead, to both
sides, behind, at 6 to 30 tiles and at a roof; shots on the ground, with the engines off and on, and one by the mouse; the
refusals (too near from the air and on the ground, target not ahead with the engines on, no missile left); loading up to
eight, the ninth refused, refused with the engines on and in the air; both flashes in 8 directions; both weapons on the
panel. In combat three enemies died of one missile each, the 15 AP came from the Gunner, and the attack counter came
back to 0. From 400 pixels the same shots, three in combat and the gun's bursts. The scripts are kept in
`E:/ToBeMerged/Animations/VEHICLES/helicopters/refresh_check/rocket_check/`.

**The strategic map** came with G9 (section 15).

**G7, 2026-12-26: enemies see, choose and hit the flying machine.**

- **A target level of its own, 2 = air** (`TARGET_LEVEL_AIR`, `TargetLevelOf()` in Helicopter.h). A shot at level 0 or 1
  finds whoever stands there; only level 2 finds the helicopter above that tile (`FlyingHelicopterOver()`). The two
  levels of the map stay as they were.
- **Bullets hit the hull where it is:** on its footprint, between its lower and upper edge at its present height
  (`HelicopterHullAt()`), also while it climbs. A bullet for somebody beneath does not touch it. Bullets now fly on to
  the top of the highest helicopter instead of ending above the roofs, and steep shots are counted in shorter steps.
- **Explosions:** a rocket that hits it bursts at its height, without smoke, fire or water on the ground below. A blast
  on the ground does not reach it.
- **Enemies ignored it at first although they saw it.** Every vehicle but a tank with a crew is "neutral". A helicopter
  with a crew now counts like the tank (`IsFoughtWithCrew()` in Vehicles.cc); an empty one is neutral again. This holds
  for it on the ground, too.
- **Which weapons:** guns, single shots and bursts, and rocket launchers. No grenades, mortars, knives. A burst is not
  spread over neighbours. **Nobody shoots straight up** at a machine whose middle is above his own tile; he has to step
  aside first.
- **The people aboard are no targets of their own.**
- **One rocket (LAW) destroys it**, in the check from 100 points to 0. Shot down in flight it falls (G8, section 14).

Checked by a script inside the running game (sector A9), at 200 and at 300 pixels: an AK-74 from 14, 12, 6 and 2 tiles and
from a roof 21 tiles away, single shots and bursts, took 2 to 16 points of 100 a time; the merc beneath was never hit by
them; a grenade on the ground beneath did nothing to the machine. In turns the enemy with a rifle chose it by himself
and fired in every round he saw it. The older checks (flight, missiles, gun, combat) gave the same results as before.
Checked in the game by the user on 2026-12-26.

## 14. G8: the crash and the wreck (analysis and decisions, 2026-12-26)

**As it was:** at 0 points `HandleCriticalHitForVehicleInLocation()` (Vehicles.cc) destroys every vehicle at once: cargo
damaged, `GREAT_BIG_EXPLOSION` on the ground, wreck, crew dead. For a helicopter in the air this happens beneath it while
it vanishes above. The wreck is the Ural's (`URAL_DIE` / `URAL_DEAD`).

**As it is now:**

- Shot down in the air it is not destroyed yet: it gets a new order "falling" in `HelicopterState`. The attack counter is
  held meanwhile, so nobody acts before the impact, in turns either. The part of the code that destroys a vehicle becomes
  a function called at the impact. On the ground everything stays as it is.
- The falling order is saved, so `SAVE_GAME_VERSION` goes up: a new game is needed.
- The hull turns through its 32 pictures; no new pictures are needed for the fall. The smoke is a vehicle particle.
- Its own wreck: animation state and corpse type as the other model vehicles', 8 directions, own footprint file, the
  brightness of its living machine.

**The wreck's two looks** (`g8_wreck.py`, burnt like the other wrecks: soot, rust, black windows, ragged holes over the engines):

- **A, on its belly:** tail boom torn off and lying askew, rotor blades bent down to the ground or broken.
- **B, on its left side:** in one piece, lower wing and upper blades broken off, one blade lying loose beside it.

**Decisions:**

| | Question | Recommended | Others |
|---|---|---|---|
| **W1** | the wreck's look | A: on its belly, tail torn off | B: on its side |
| **W2** | the fall | A: about 2 to 3 seconds, turning faster and faster, smoking, drifting on the way it flew | B: straight down, about 1.5 seconds |
| **W3** | over houses, trees, water | A: it drifts to the nearest free place, at most 8 tiles; if there is none, it explodes there and leaves no wreck | B: always straight down, no wreck where it has no room |
| **W4** | people beneath | A: whoever lies under the machine dies, others are hurt by the explosion | B: only the explosion |
| **W5** | the crew | A: dies, as in the other vehicles | B: a small chance to survive, badly hurt |
| **W6** | the wreck smokes | A: for about a minute | B: no smoke |

**Decided by the user on 2026-12-26: all A.**

**What was made:**

- **The wreck:** `ah64_wreck` (8 directions, 526 px at the widest) in `Anims/CORPSES`, footprint `Tilecache/AH64_WRECK.jsd` from
  the wreck's own shape (71 and 76 tiles; the torn-off tail lies askew), `AH64_DIE` / `AH64_DEAD`.
- **The fall** (Helicopter.cc, `HELI_FALLING`): `StartHelicopterFall()` when its points are gone in the air,
  `HelicopterFallAt()` the course, by the clock and not by the frames. 2.4 seconds from 200 px, 2.9 from 300, the height falls with the
  square of the time. The hull turns clockwise, against the main rotor, about one and a half times, and is in one of the
  8 directions of the wreck when it hits the ground. It drifts on 0.9 seconds of its flight, 6 tiles at most.
- **The crash place** (`FindCrashPlace()`): the free place nearest to where it drifts, in any of the 8 directions, no farther
  than 8 tiles from where it was hit: level, dry, no roof over it, no vehicle there. If there is none it blows up where it drifts, on
  a flat roof at the roof's height, and leaves no wreck.
- **The impact:** whoever is on the wreck's tiles dies, credited to the one who shot it down; then `DestroyVehicle()` (Vehicles.cc)
  as for every vehicle: explosion, wreck, cargo, crew.
- **The smoke:** a new particle, `wreck_smoke` (`make_puffs.py`): out of both engines during the fall, over the wreck for 60
  seconds, thinner after 35. It is not saved. A machine destroyed on the ground smokes, too.
- **The explosion in the air** (2026-12-28, every 3D helicopter): one `BLAST_2` (`zgrav_c`) when the fall begins, in the middle of the engines'
  exhausts, moving with them; the smoke follows 0.4 seconds later. No damage and no attack of its own, see docs/helicopter-standard.md, section 5b.
- **Saves:** version 123, a new game is needed. A game saved during the fall goes on falling from the same height after a load.

**Checked in the running game** (2026-12-26, sector A9, 200 px unless said otherwise):

| Case | Result |
|---|---|
| hovering, an enemy's rocket (LAW), a mercenary beneath | down after 2.6 s (300 px: 3.1 s), wreck where it hovered, the mercenary dead, another 24 tiles away unhurt, the turn comes back to the player |
| flying at full speed, real time and turn-based | drifts on 6 tiles, wreck there |
| over a house | wreck beside it, 4 tiles away, not in its walls |
| water all around (marked so for the check) | explosion with the game's column of water, no wreck, nothing hangs |
| at 35 px, taking off | down after 1 s |
| on the ground, engines running | blows up at once as before, with its own wreck and smoke |

Every time the counter of running attacks was back at 0. The save and load during the fall is checked by a unit test only.

## 15. G9: the flight between sectors (analysis and decisions, 2026-12-26)

Written from the code before anything was changed; what was made is at the end of the section.

**How it is today**

- The Apache is a `CAR` on the strategic map: roads only, 40 minutes a sector (5 through a town), fuel 10 a minute, so 400
  a sector and 25 sectors on a full tank (10000).
- It can't leave a sector while it flies (`SoldierOKForSectorExit()`), and it enters every sector on the ground with its
  engines off (`ResetHelicopter()`, called when a soldier is placed).
- Every sector on the way counts as entered (`GroupArrivedAtSector()`): marked as visited, a battle with whoever is there,
  taken under the player's control. Right for a truck, wrong for a machine that only flies over.
- An order on the map already asks for a Pilot fit to fly, fuel and no enemies in the sector it leaves
  (`CanCharacterMoveInStrategic()`, `CarCanTravel()`).

**What exists and can be used**

- The movement type `AIR` crosses every kind of sector, except the map's edge, in 10 minutes
  (`GetSectorMvtTimeForGroup()`).
- `fEnemyAirControlled` says for each sector whether a working SAM site of the enemy covers it.
- Skyrider avoids such airspace but may cross it; a site then hits with a chance of up to 33 % in each sector and
  each hit costs 25 points of condition. His code is tied to the one `iHelicopterVehicleId`, with his prices, landing
  zones and speech. It is not to be widened: the Apache needs rules in the general vehicle code, for any vehicle with
  `"flight"`.
- The group's movement type is saved already, so a group may change between air and road.

**A finding that touches L11 (A).** In the airspace table (`strategic-map-sam-sites-air-control.json`) only **A9 and A10** are covered
by no SAM site. At the start of a game all four sites are the enemy's. With the rule "not through airspace held by
the enemy" the Apache can fly from A9 to A10 and nowhere else until the site in D15 is taken, which frees the north-east
with Drassen. Hence S1.

| | Question | Recommended | Others |
|---|---|---|---|
| **S1** | the way there | A: by air if the whole way leads through free airspace; otherwise by road as today, 40 minutes a sector; the drawn route shows which one before it is confirmed; no road either: refused with a message | B: by air only (from A9 just to A10 at first); C: as Skyrider, it may cross enemy airspace and the sites shoot at it |
| **S2** | the airspace turns hostile during the flight | A: it stops in the last free sector and lands, the time stops, a message | B: it flies on and is shot at; C: it returns to where it started |
| **S3** | sectors it only flies over | A: no battle, not visited, not taken; only the last sector counts | B: as a ground vehicle, stopped by enemies in each |
| **S4** | arriving | A: in the air at the map's edge when enemies are there or the sector is on the screen; otherwise it has landed, engines off | B: always on the ground; C: always in the air |
| **S5** | leaving a sector in the air | A: over the map's edge like every vehicle, in combat too, for its AP | B: only after landing |
| **S6** | fuel by air | A: 600 a sector (10 minutes of hovering), 16 sectors on a full tank; an order beyond that is refused | B: 300, 33 sectors; C: 100, 100 sectors |
| **S7** | refuelling | A: gas cans as every vehicle, and a full free tank after landing at Skyrider's two places, Drassen's airport (B13) and Estoni (I6, once its fuel is on offer, as for him), while the sector and its airspace are the player's | B: gas cans only (**chosen later**, 2026-12-26: docs/helicopter-panel-plan.md; the free fuel is gone) |
| **S8** | on the map | A: icon and destination as the other vehicles, the route by air in its own colour, enemy airspace shaded while its route is chosen | B: visible in the airspace mode only, as Skyrider |

**Follows without a question**

- 10 minutes a sector by air, over towns too (L11). The time and the fuel become optional keys in `"flight"` of
  vehicles.json, with these values as defaults, so an older vehicles.json keeps working.
- An order from the map while it stands in a sector needs no take-off by hand. With enemies in the sector it is
  refused, as for everybody; the way out is then S5.
- Arriving among enemies opens the usual battle screen. In an automatic battle its crew fights as that of every other
  vehicle; the machine's weapons do not count there.
- If the time is run forward on the map while it hovers, the fuel for it goes by the game's clock.
- Bloodcats and enemies met on the road (S1 A) are handled as today.
- How it arrived is saved in a free bit of the helicopter's flags: no new save version, no new game.

**Decided by the user on 2026-12-26: all A.**

**Changed by the user on 2026-12-27: S1 C, S2 B, as Skyrider.** With S1 A a way through enemy airspace went by road, by the rules of
a car: with enemies on the road the machine stopped, entered the sector and opened the battle screen, whatever "Allow landing in
enemy sectors" said. It looked like a matter of terrain, but free airspace against airspace under a SAM site decided it. Now no helicopter has a
way by road: it flies always, over every sector, avoids enemy airspace by Skyrider's path costs and is shot at in it by his
rules. An order beyond its fuel is refused, and without fuel for one sector it can't leave over the map's edge either. What is said
below about the road and about airspace that turns hostile is how it was before.

**Order of work:** the route and airspace (S1, S2, S3, S8), arriving and leaving (S4, S5), fuel (S6, S7), checks in the
running game, then `docs/helicopter-standard.md`. To check it, the site in D15 has to be the player's: a testing
switch or a prepared state, taken out again afterwards.

**What was made:** `src/game/Strategic/Helicopter_Travel.cc`; docs/vehicles-current-implementation.md, section 24, describes it,
docs/helicopter-standard.md what the next helicopter needs.

- **A turn back** costs the fuel of a whole sector, whatever part of it was flown.
- **Leaving over the map's edge**: how it goes is set once more at the moment it leaves; the cursor over another edge had changed
  it to "by road" (found in the check).
- **`SAM_D15_BROKEN_FOR_TESTING`** (Game_Init.cc) is 1: in a new game the site in D15 does not work. **0 before a merge**,
  with the two switches for A9.

**Checked in the running game** (2026-12-26, a build with check code, taken out again):

| Case | Result |
|---|---|
| A9 to B13 over 5 enemies in A11, D15 broken | 10 minutes and 600 fuel a sector, no battle, not visited; landed and refuelled in B13 |
| the same with D15 working | by road over B10 to B12; the route is brown, by air blue; enemy airspace red |
| fuel for 3 sectors, order for 5; no way at all | refused with the reason |
| D15 works again between B13 and B12 | lands in B12, 10 minutes; from there by road, 40 minutes and 400 fuel to B13 |
| airspace ahead turns hostile between A10 and A11 | turns back to A10 |
| A11 with 5 enemies as the last sector | battle screen; in the sector it hovers at the west edge |
| in the air at the east edge of A9 | leaves for A10 by air; into hostile airspace refused |
| back into the loaded A9 | hovers at the edge it came from; 10 minutes on the map cost 600 |
| saved and loaded on the way, and before the battle | goes on the same |

Not checked in the running game: leaving in combat, the automatic battle, Estoni.
