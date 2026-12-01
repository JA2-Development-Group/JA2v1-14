# Throwing items of their own - plan

Status: plan written 2026-12-01, decisions R1-R6 decided 2026-12-01: R1-R4 and R6 A, R5 B. COMPLETE, game-verified 2026-12-01.

| Stage | Commit | State |
|---|---|---|
| 1 - the bloody pair in the data | - | done, game-verified 2026-12-01 |
| 2 - a throw keeps its item | - | done, game-verified 2026-12-01 |
| 3 - range and sound of the item thrown | - | done, game-verified 2026-12-01 |

New throwing items (`internalType` `THROWINGBLADE`) of the Weapons branch:
`COMBAT_THROWING_KNIFE` / `BLOODY_COMBAT_THROWING_KNIFE` (2501/2502) and
`THROWING_AXE` / `BLOODY_THROWING_AXE` (2503/2504), next to the original
`THROWING_KNIFE` / `BLOODY_THROWING_KNIFE` (38/62). They can be thrown already, but what
lands after the throw, the next item taken in hand, the range and the sound are coded for the
original knife only.

## 1. Current state (code facts)

Throwing itself goes by the item class (`IC_THROWING_KNIFE`, from `THROWINGBLADE`): the
cursor, the AP cost (`Points.cc`), the chance to hit (`CalcThrownChanceToHit`), the bullet
(`BULLET_FLAG_KNIFE`, `LOS.cc`), the damage (the thrown item, `pBullet->usWeapon`), the AI's
choice of a throwing item (`FindAIUsableObjClass`), dealers and Bobby Ray. All of this works
for the new items.

Fixed to the original pair:

| What | Where | Today |
|---|---|---|
| The item left in the target's pocket (or at its feet) after a hit | `LOS.cc` `BulletHitMerc` (1846) | always `BLOODY_THROWING_KNIFE` |
| The item on the ground after a miss | `Weapons.cc` `StructureHit` (2059) | always `THROWING_KNIFE` (a thrown bloody knife comes back clean) |
| The item at a wall or window | `LOS.cc` (4118-4120) | `BLOODY_THROWING_KNIFE` if the bullet is "bloody", else `THROWING_KNIFE` |
| "Bloody" bullet | `LOS.cc` `FireBullet` (3344) | only when `BLOODY_THROWING_KNIFE` is thrown |
| The next item taken in hand after a throw | `Weapons.cc` (1230-1231) | `BLOODY_THROWING_KNIFE`, else `THROWING_KNIFE` |
| Range for the player's cursor | `Weapons.cc` (2325) | `CalcMaxTossRange(soldier, THROWING_KNIFE)` |
| Range for the AI | `TacticalAI/Attacks.cc` (237) | `CalcMaxTossRange(soldier, THROWING_KNIFE)` |
| Throw sound | `Soldier_Ani.cc` (2177, animation code 709) | the sound of `THROWING_KNIFE` |

`CalcMaxTossRange()` takes the item's weight and the thrower's strength:
`2 + strength / (5 + weight)` tiles, then breath and the Throwing trait. The item's own
`usRange` is not used for throws. Weights today: the knives 1, the axes 3.

The enemy drop limit after a throw (`ApplyEnemyDropProgressLimit`) is checked on the item
created there, so today on the original knife instead of the item thrown.

Data notes: the three bloody items have `enemyUseUnlockAtProgress` (10, 20, 30), so the
equipment choice may give enemies a bloody knife or axe to start with.

## 2. The proposal

**Data**: a clean throwing item names its bloody one,
`"bloodyItem": "BLOODY_COMBAT_THROWING_KNIFE"` (in `weapons.json`, only on `THROWINGBLADE`
items); the content manager builds the way back (bloody -> clean). Load check: the named item
exists, is a `THROWINGBLADE`, is named by one clean item only and names none itself. The
original pair gets the field too (`THROWING_KNIFE` -> `BLOODY_THROWING_KNIFE`), so nothing is
left hard-coded.

**Code** (`ItemModel`/`WeaponModel`: `getBloodyItem()`, `getCleanItem()`):
- a hit leaves the bloody item of the one thrown (a bloody one stays itself);
- a miss leaves the clean item of the one thrown (R2);
- a wall or window: the item thrown as it was (bloody stays bloody, clean stays clean);
- the "bloody" bullet flag goes, the bullet's `usWeapon` already names the item;
- the next item in hand: R3;
- the range of the cursor and of the AI: the item in hand, `CalcMaxTossRange(soldier, item)`;
- the sound: the thrown item's own `sound`;
- the drop limit after a throw: on the item that lands.

## 3. Decisions

**R1 - how the pair is written** -- decided: A
- A. one field on the clean item, `"bloodyItem"`; the way back is worked out at start
  (recommended: one place to edit, no two fields to keep in step)
- B. two fields, `"bloodyItem"` on the clean and `"cleanItem"` on the bloody one

**R2 - a thrown bloody item that misses** -- decided: A
- A. lands clean, as the original knife does today (recommended: no change of behaviour)
- B. lands as it was thrown (bloody)

**R3 - the next item taken in hand after a throw** -- decided: A
- A. the same item, else the other of its pair, bloody first like today; never another kind
  (a merc throwing axes doesn't go on with knives) (recommended)
- B. the same item, else its pair, else any other throwing item

**R4 - the range** -- decided: A
- A. the formula of today with the thrown item's own weight (an axe, weight 3, flies less far
  than a knife, weight 1) (recommended: no new rule)
- B. also capped by the item's `usRange` from `weapons.json`

**R5 - bloody items in the enemies' equipment** -- decided: B
- A. left as the data says (they have `enemyUseUnlockAtProgress` today)
- B. the bloody items lose `enemyUseUnlockAtProgress`, enemies start with clean ones only
  (recommended: enemies of the original game never start with a bloody knife)

**R6 - an item without a pair** -- decided: A
- A. allowed: it lands as itself after a hit and a miss (recommended: a stone or a dart
  could be a throwing item one day)
- B. every `THROWINGBLADE` must have a pair, else the game stops at start

## 4. Stages

### Stage 1 - the bloody pair in the data
- `weapons.json`: `"bloodyItem"` on `THROWING_KNIFE`, `COMBAT_THROWING_KNIFE`,
  `THROWING_AXE`; the schema; R5 if B.
- `WeaponModel` reads it; the content manager resolves both ways after all items are loaded
  and checks them (R1, R6); unit tests of the load and of the refusals.

### Stage 2 - a throw keeps its item
- `LOS.cc` (hit, wall/window), `Weapons.cc` (miss, next item in hand R3), the bullet flag gone,
  the drop limit on the item that lands.
- Unit tests where the code allows it (the item that lands for each case, the next item in
  hand).

### Stage 3 - range and sound of the item thrown
- `Weapons.cc` (cursor range), `TacticalAI/Attacks.cc` (AI range), `Soldier_Ani.cc` (sound).
- In the game: throw each of the four new items at a soldier, past him, at a wall; throw
  until the hand is empty with mixed items in the pockets; an enemy with throwing axes.

## 5. Not part of this plan

- Cleaning a bloody item (no such action in the game today).
- New animations or sounds.

## 6. Implementation notes (2026-12-01)

- `WeaponModel`: `bloodyItemName` (the JSON field), `bloodyItem` / `cleanItem` (links),
  `itemAfterHit()` / `itemAfterMiss()`. `ResolveBloodyItems()` (`WeaponModels.cc`) links the
  pairs after loading (`DefaultContentManager::loadGameData`) and refuses: an unknown item, the
  item itself, an item that is not a `THROWINGBLADE`, an item named by two, a bloody item that
  names one itself. `"bloodyItem"` on any other weapon type stops the load too.
- A hit (`LOS.cc` `BulletHitMerc`): `itemAfterHit()` of the bullet's `usWeapon`. A miss
  (`Weapons.cc` `StructureHit`): `itemAfterMiss()`. A wall or window: the bullet's `usWeapon`
  as it was. `BULLET_FLAG_BLOODY` is gone (bit 0x0100 left free).
- The next item in hand (R3): `ThrowingItemsToTakeInHand()` (`Weapons.cc`): the pair, bloody
  first (as the original knife did, also after a clean one is thrown), else the item itself.
- Range: `InRange()` uses the item in hand, the AI (`TacticalAI/Attacks.cc`) its attacking
  weapon. Sound (animation code 709): the attacking weapon's `sound`, `THROWING_KNIFE`'s when
  the attacking weapon is not a throwing item.
- R5: `enemyUseUnlockAtProgress` removed from the three bloody items.
- Unit test `WeaponsTest.ThrowingItemPairs`.
