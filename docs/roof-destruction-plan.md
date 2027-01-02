# Roof destruction - analysis and plan

Branch `Additional_Animations_Airplanes`, 2026-12-30. Status: decisions
D1-D10 all A (2026-12-30); stage 1 done, verified in the game by the user 2026-12-30;
stage 2 done, verified in the game by the user 2026-12-30; stage 4 done,
verified in the game by the user 2026-12-30; stage 3 done, verified in the
game by the user 2026-12-31. All stages are done.

Wanted: explosions destroy roofs as they destroy walls, by their strength and reach,
whatever caused them (charges, shells of tanks and howitzers, rockets of helicopters,
bombs of aeroplanes); a roof whose walls are gone falls down; collisions, sight,
movement, people and items follow.

## 1. The four questions

| Question | Answer |
|---|---|
| Are roofs left out of the destruction on purpose? | Yes, by the code's own conditions (section 2). Not an error in the map or in the weapons. |
| Can the engine destroy single parts of a roof? | Yes. A flat roof is one node and one structure per tile. A slanted roof is made of pieces of 4 tiles, so the smallest part is one piece. |
| Can the existing destruction be extended to roofs? | Yes, in one place, `SpreadEffect()`, which every explosion passes. |
| Can roof parts without support be removed? | Yes, but the engine has no notion of support; it is a new calculation (section 4). |

## 2. Why roofs hang in the air today

All in `src/game/TileEngine/Explosion_Control.cc`:

1. `ExplosiveDamageGridNo()` damages only structures of the ground level
   (`sDesiredLevel = STRUCTURE_ON_GROUND`); roof tiles have the cube offset of the roof.
2. `ExplosiveDamageStructureAtGridNo()` returns at once for `level > 0`: an explosion on
   the roof damages no structure at all, not even the roof it lies on.
3. Nothing looks at the roof after a wall is gone.

Bullets that bring down a wall (`Weapons.cc`, `DamageStructure()`) do not look at it either.

## 3. What the data and the engine allow

Measured on the 202 sector maps of `Maps.slf` (surface maps, main versions):

| Fact | Number |
|---|---|
| flat roof tiles | 28,775 |
| slanted roof pieces | 3,347 |
| high roofs (`FIRSTHIGHROOF`, `SECONDHIGHROOF`) in the map layers | 0 |
| flat tiles with a wall or door within 2 tiles (square distance) | 79% |
| ... within 4 tiles | 95% |
| farthest flat tile from a wall | 9 tiles (halls: H14, D5, G2, N5, P3 ...) |

So a fixed "a roof holds at most N tiles from a wall" would bring down intact halls. The
rule must compare with the state before the explosion (section 4).

| Limit | Consequence |
|---|---|
| flat roofs have 0, 5 or 9 hit points in the tileset files | useless as strength: every blast would do. The strength needs its own value (D2) |
| flat roofs have no picture of rubble; the pictures are whole tiles, 11 per roof type: 8 edges and corners, 3 centres | a hole can get a clean raised rim from the existing pictures (as the editor's `RebuildRoof()` does), not a torn one, unless new pictures are drawn (D6) |
| a tile can have rims on two sides at most | single tiles and strips one tile wide look wrong: they fall too (section 4) |
| slanted roofs: 4-tile pieces with 100-153 hit points, most with a rubble partner; gable walls (`AFRAME`) and the ceiling picture live in the roof layer too | a separate stage |
| `RemoveRoof()` deletes the picture's node only, not its structure | the invisible roof would go on stopping bullets and grenades: `DeleteStructureFromWorld()` first |
| the map's change file has codes for roofs (`SLM_ROOF`, `SLM_REMOVE_ROOF`), nobody writes them and their loading is empty | to be filled in; the format does not change |
| `gBuildings` (where the AI climbs up and down) is made once, when the map loads, before the saved changes are applied | must be made again after a change of a roof and after loading |
| structure damage is passed as `UINT8` | **an existing error**, see below |

**Existing error found on the way.** `DamageStructure()` takes the damage as `UINT8`, and
the explosion passes an `INT16`. Above 255 the number wraps around: 256 becomes 0. A blast
does 1 to 2 times its base damage, so the strongest weapons are the ones that suffer: at
the centre the KAB-1500L (250) wraps for almost every roll, the Kh-29T (180) for more than
half, the 155/152 mm shells (130) for the few highest. Walls next to a direct hit can
therefore survive. Limiting the value to 255 cures it (D9).

**Another old error, found in the trials of stage 1.** `structuralDamageDivisor` of
`explosives.json` (3 for the hand, 40 mm, mini, stun and TNT grenades and the creature
cocktail) was never read: the code asked for the key `structuralDamageDisivor`. Grenades
therefore did three times the intended damage to walls, and a hand grenade could break a
roof. The key is read correctly since stage 1; the table in section 4 assumes it.

## 4. Proposed mechanism

New files `src/game/TileEngine/Roof_Destruction.{h,cc}`. Two steps for each explosion with
a blast effect, called from `SpreadEffect()`; nothing depends on the weapon.

**Step 1 - the blast.** For each tile that the blast's rays reach, up to the distance at
which it destroys walls today (`max(1, damage / 30)` tiles), the damage already calculated
there (with fall-off and `structuralDamageDivisor`) is compared with the roof's strength.
At least the strength: the tile is destroyed. Calculated with strength 40 (100% = always):

| Explosive | At the centre | 1 tile | farther |
|---|---|---|---|
| hand grenade, 40 mm grenade, TNT grenade | 0% | 0% | - |
| shaped charge | 100% | 40% | - |
| TNT | 100% | 77% | - |
| LAW, C1, mortar, RDX, C4, RPG-7 | 100% | 100% | 100% at 2 tiles |
| tank shell | 100% | 100% | 100% up to 3 tiles |
| 155/152 mm, Hellfire, Ataka | 100% | 100% | 100% up to 4 tiles |
| Kh-29T | 100% | 100% | 100% up to 6 tiles |
| KAB-1500L | 100% | 100% | 100% up to 8 tiles |

(Values as they should be, without the wrap-around of section 3.) To avoid a drawn circle,
tiles of the outermost ring survive at random, half of them. Rays stopped by a wall do not
reach the roof behind it, as with everything else. An explosion on the ground works on the
roof above it and one on the roof on the roof under it (D3).

**Step 2 - the support.** For the roof area touched by the explosion:

- a support is a standing wall or door of full height, on either side of the tile (walls
  stand on the south and east edges, so those of the north and west neighbours count);
- the distance of a roof tile is the number of steps to the nearest support **through roof
  tiles that still exist**;
- the distances are taken before the explosion and after it. A tile falls when its new
  distance is greater than **both** the reach (D1) and its distance before.

An intact hall, however wide, never falls by itself: its distances have not changed. No
record of the original map is needed either: what has survived was within the rule. When
all walls are gone, everything falls. Tiles with fewer than two existing neighbours that
have no wall of their own fall as well, and the calculation is repeated until nothing
changes.

**The hole.** Edge tiles are re-shaped from their neighbours to the existing rim pictures.

**What follows each removed tile:**

| Thing | What happens |
|---|---|
| Collisions, bullets, throws | structure deleted; these read the map live |
| Movement | costs of both levels recompiled for all changed tiles (today only radius 2) |
| AI's climbing places | `GenerateBuildings()` again; people already on their way to climb choose again |
| Sight | one sight check for everybody at the end of the explosion queue; the room under the hole is revealed only when somebody sees it |
| Light | the floor under the hole gets the light of the open air; lights carried on the roof change level |
| Person on the tile | falls straight down (D4), to the nearest free tile if the place is taken; lies on the ground |
| Person under the tile | hurt by the rubble (D5) |
| Items, bodies, planted bombs | come down to the ground on the same tile; a planted bomb stays armed |
| Smoke, blood on the roof | removed |
| Things standing on the roof (chimneys etc.) | removed with the tile |
| Helicopters | a drop place on a roof that no longer exists is refused by the present checks |
| Saving | written to the map's change file: roof removed, rim piece added; no change of the save format |

## 5. Decisions

| # | Question | A (recommended) | B | C |
|---|---|---|---|---|
| D1 | How far may a roof reach beyond the last support? | 2 tiles | 4 tiles | any distance, it falls only with no support at all |
| D2 | Strength of a flat roof | 40, the same for all; value in `game.json` | 60: TNT and weak charges rarely break it | by roof type (4 values) |
| D3 | Which explosions break the roof? | on the ground and on the roof, same strength | only those on the roof | - |
| D4 | Person falling with the roof | 15-30 damage, lies down, 30 breath points lost | the present fall from a roof, nearly always deadly | no damage |
| D5 | Person under falling rubble | 5-15 damage, reduced by the helmet | none | - |
| D6 | Look of the hole | existing rim pictures, dust (existing puffs), rubble on the floor from existing debris pictures | as A, plus new pictures of torn edges, drawn later | tiles simply vanish |
| D7 | When does the unsupported part fall? | about half a second after the blast, with dust and sound | in the same moment | - |
| D8 | Slanted roofs | yes, as the last stage, whole 4-tile pieces, by their own hit points | not at all | - |
| D9 | The error with damage above 255 | cure it in stage 1 | leave it | - |
| D10 | Walls brought down by gunfire or by vehicles | also check the support | explosions only | - |

## 6. Stages

| Stage | Content |
|---|---|
| 1 | flat roofs broken by the blast, rim pictures, collisions, movement, sight, light, saving and loading, D9 |
| 2 | support: unsupported parts fall, delay, dust, rubble, D10 |
| 3 | people, items, bodies, bombs, smoke on and under the roof; AI's climbing places |
| 4 | slanted roofs |

People and items of stage 3 are handled in the simplest way (moved to the ground without
damage) already in stage 1, so that no stage leaves anybody standing in the air. Every
stage: build, unit tests, a trial in the game, then the user's check in the game.

**Stage 1, trials at Drassen airport (B13), the house of 120 roof tiles:** hand grenade 0
tiles, TNT 6, C4 13-18, KAB-1500L 106. Each time every roof tile left has its structure
and no removed one keeps it, the upper level can't be walked on where the roof is gone, a
person, a body and items came down to the ground (the person to the next tile where
somebody stood below), and the hole was the same after saving, loading and coming back to
the sector. After the KAB single tiles still hang in the air: that is stage 2.

**Stage 2, as built.** `SpreadEffect()` takes the distances to the supports before a blast
does anything (`RememberRoofSupport()`, 0.2 ms for the whole map) and starts a clock of half
a second after it; further blasts in the pause start it again and keep the first distances.
Then `UnsupportedRoofs()` finds what falls and it goes the same way as the roofs broken by
a blast. Three waves of the vehicles' shot dust, the sound of a collapsing cave, dark
stones (`FIRSTEXPLDEBRIS` 22-24) on half of the tiles under every hole, also under one made
by the blast itself. Saving the sector in the pause lets the roof fall at once, without the
show. The tiles with too few neighbours fall only if they have lost one.

*D10:* found while writing it: no wall in this engine is brought down by bullets (they
never lower a structure's hit points) or by vehicles. Only explosions do it, and that
includes explosive rounds, cannon shells, rockets and barrels set off by a shot. All of
them pass through `SpreadEffect()`, so nothing else had to be connected.

*Limit:* a piece that was already hanging in the air in a saved game from stage 1 had no
support before the next blast either, so it does not fall by the rule.

Trials at B13, 120 tiles: all walls removed 120 fall; those of the eastern half 57; C4 at
the corner 5 to 6 by the blast and 5 to 6 more by the collapse; KAB-1500L in the middle 104
and 6 (10 stay, on four corners still standing); KAB at the corner 50 and 2. Save, load,
leave and return: the same roof.

**Stage 4, as built** (before stage 3, chosen by the user). The roofs of the hangars
(`h-roof.sti`, tilesets 17, 19 and 48) are slanted roofs for the engine too, so both work
the same way.

- *Blast:* every tile of a piece that is hit takes the damage from the piece's hit points
  (100-153), as with any structure of several tiles. At zero the whole piece of four tiles
  goes, with the chimney, items, smoke and the see-through ceiling. Damage that did not
  break it stays and is kept in the map's file of changes.
- *Collapse:* a piece holds if a wall stands on any of its four tiles, or if a held
  neighbour of the same slope is at most two pieces away. The other slope does not hold it.
  The single piece at the end of a slope needs no neighbours. Half a second, dust, sound
  and rubble are those of stage 2.
- *Gables:* the triangle over the end wall is a picture without a structure, on the tile
  beside the base of its piece (342 of 343 in all maps). It goes together with that piece.
- *No new pictures:* the holes have straight edges; the slope left behind shows its timber.

Trials: hangars at B13, a house with a slanted roof at C13. C4 at the long wall: 5 pieces
go, the rest is held by the walls; three more charges in the same hole change nothing. C4
at the end: 3 pieces and their gable. KAB-1500L or all walls removed: nothing hangs. All
the walls of one long side of the hangar removed: 6 pieces in the middle of that slope
fall, its ends hang on the end walls. Four hand grenades: no piece lost. Save, load, leave
and return, saving in the pause and a person inside: right each time, no structure without
its picture and no gable alone. The flat roofs fall as before.

**Stage 3, as built.** Everything here works for a blast and for a collapse, for flat and
for slanted roofs.

- *Falling with the roof (D4):* 15-30 damage and 30 breath points, on the same tile or the
  nearest free one. It is a hit like any other (`EVENT_SoldierGotHit()` with
  `FIRE_WEAPON_ROOF_FALL_SPECIAL`), so the animation, bleeding, death and morale are the
  game's own and a turn waits for its end. The person falls down as after a blast and gets
  up afterwards; armour does not help, the equipment stays whole.
- *Rubble (D5):* 5-15 damage for everybody on the ground under a tile that went, once per
  explosion. The best helmet takes 75% of it, others less by their protection and
  condition. It makes them flinch, it knocks nobody down. Vehicles and their crews are not
  hurt. Whoever the blast itself has just hurt is not hit by the roof it broke, only by a
  part that falls later.
- *Who did it:* the owner of the latest blast answers for deaths and for the reaction of
  civilians and militia.
- *Items, bodies, charges:* on the same tile on the ground. An armed charge stays armed.
- *Smoke:* a cloud whose middle was on the lost roof goes on on the ground with the time it
  has left; other smoke over the hole goes.
- *Blood:* traces on the lost roof go, those on the ground below stay.
- *AI:* `GenerateBuildings()` runs after every change of a roof and after loading a changed
  sector. An enemy on the way to a climbing place that no longer leads anywhere chooses
  again, and nobody starts to climb where there is no roof. The outline of a building is
  followed around holes, and the search has an end for outlines that never close.
- *Saving in the half second before a collapse:* the roof falls at once, and the damage
  leaves everybody at least at 15 life points, so that nobody dies in the middle of saving.
  It is the only case in which the fall is milder.

Trials at B13 with people above and below: all walls removed, C4, KAB-1500L, half of the
walls; an armed TNT charge (came down and went off by its signal), a smoke cloud, a helmet,
a person with 16 life points (died of the fall), enemies on the roof and on the way to it,
saving in the pause, save, load, leave and return, and turn-based combat over three turns.
Nobody stayed in the air, the turns went on, and no climbing place led to a missing roof.

*Limit:* the look of the animations was not judged in the trials, only their course.

## 7. Tests

- Unit tests without the game: support distances (hall wider than the reach stays, one wall
  gone, all walls gone, hole in the middle, two buildings side by side), rim piece from
  neighbours, strength table, damage above 255.
- Trials in the game: the house at Drassen airport (B13) with each kind of source; a person
  and items on the roof and below; save, load, leave and come back.

## 8. Risks

| Risk | Answer |
|---|---|
| Quests: buildings that must stay (prison in I13, SAM sites, Meduna) | roofs only follow what already happens to walls; the I13 check of the prisoners' way out is run again after the change. Checked per place in the trials |
| Buildings made without full walls (sheds, roofed yards) | their distances before the explosion protect them |
| Enemies on roofs lose their place | intended; they fall under D4 |
| Many bombs at once (up to 40 in the queue) | the calculation covers only the touched building; `GenerateBuildings()` runs once, when the queue is empty |
