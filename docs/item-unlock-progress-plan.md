# Item unlock progress - plan

Status: plan written 2026-11-28, decisions U1-U8 decided 2026-11-28: all A.

| Stage | Commit | State |
|---|---|---|
| 1 - three fields in the code | - | this commit, game-verified 2026-11-28 |
| 2 - the data | - | migrated with tools/migrate_unlock_progress.py (repo, E:\Release1\externalized in place, three test mods) |
| 3 - names everywhere else | - | done: cheat message, field order rule F3, notes in the older plans, code comments |

Split the item field `minDropProgress`, which today decides two things, and give all three
progress fields of an item one naming scheme:

| New field | Meaning | Today |
|---|---|---|
| `enemyUseUnlockAtProgress` | from this game progress on, enemies and militia may be equipped with the item | `minEnemyProgress` |
| `enemyDropUnlockAtProgress` | from this game progress on, a defeated enemy may leave the item behind | `minDropProgress` (first use) |
| `shopStockUnlockAtProgress` | from this game progress on, dealers and Bobby Ray may stock the item | `minDropProgress` (second use) |

The three are independent: none falls back to another.

## 1. Current state (code facts)

**Model** (`src/externalized/ItemModel.h/.cc`)
- `minEnemyProgress` (`uint8_t`, `NO_MIN_ENEMY_PROGRESS` 255 = never), read by
  `ApplyMinEnemyProgress()`: 0-100 in steps of 5, left out = never.
- `minDropProgress` (`uint8_t`, 0 = always) and `enemyDropBlocked` (bool), read by
  `ApplyMinDropProgress()`: 0-100, left out = 0, or `"blocked"` (never dropped by an
  enemy, even with the limits off; "mercs, militia and dealers treat it like 0").
- Both are applied when an item is registered (`DefaultContentManager.cc`, around line
  920), for the five item files.

**Who reads `minDropProgress`**
- Enemy drops: `ApplyDropProgressLimit()`, `ApplyEnemyDropProgressLimit()`,
  `EnemyDropBlockedByProgress()` (`Items.cc`), used by `Inventory_Choosing.cc` (2080),
  `Soldier_Control.cc` (5872), `Rotting_Corpses.cc` (793), `LOS.cc` (1844, 4149),
  `Weapons.cc` (2057, 2608). Switch: game.json `enemy_drop_progress_limits`.
- Dealers: `DealerStockBlockedByProgress()` (`ArmsDealerInvInit.cc` 155-183, 218, 297) and
  the order of Bobby Ray's stock (`ArmsDealerInvInit.cc` 568-570, "lower minDropProgress
  first"). Switches: game.json `dealer_stock_progress_limits`, `dealer_stock_progress_lead`.

**Who reads `minEnemyProgress`**: the enemy and militia equipment choice
(`Inventory_Choosing.cc`: guns, armour, plates, kits, grenades, the tiers), the start
warning `MissingLowEnemyTiers()`. Switch: game.json `enemy_equipment.by_progress`.

**Data** (`assets/externalized`)

| File | `minDropProgress` | `minEnemyProgress` |
|---|---|---|
| weapons.json | 124 | 94 |
| magazines.json | 133 | 0 |
| items.json | 151 | 16 |
| armours.json | 38 | 10 |
| explosives.json | 30 | 19 |

No item uses `"blocked"` today. Also: the schemas (`types/base-item.schema.yaml`,
`magazines.schema.yaml`, `game.schema.yaml`), game.json comments, the unit tests
(`Items_unittest.cc`, `EnemyEquipmentProgress_unittests.cc`, `Inventory_Choosing_unittest.cc`),
the test mods in `E:\Release1\mods` (`enemy-equipment-test`, `item-limits-test`,
`large-magazines-test`), eight plan documents, the field order rule
(docs/item-field-order-plan.md, F3) and the cheat message "Drop progress: N%"
(`GameSettings.cc`), which shows the game progress itself.

## 2. The proposal

**Fields** (every item file, the base-item schema):
- `enemyUseUnlockAtProgress`: 0-100 in steps of 5, left out = never (as `minEnemyProgress`).
- `enemyDropUnlockAtProgress`: 0-100, left out = always, or `"blocked"` (as `minDropProgress`).
- `shopStockUnlockAtProgress`: 0-100, left out = always.
- Order in an item entry: the three together where the two old fields are now (after
  `usPrice`): use, drop, stock.

**Code**: the model gets three fields with matching accessors (`getEnemyUseUnlockAtProgress()`,
`getEnemyDropUnlockAtProgress()` + `isEnemyDropBlocked()`, `getShopStockUnlockAtProgress()`);
the drop code reads the drop field, the dealer code the stock field, the equipment choice
the use field. `minDropProgress` and `minEnemyProgress` are gone from the code.

**Data**: a tool `tools/migrate_unlock_progress.py` rewrites the five item files: 
`minEnemyProgress` -> `enemyUseUnlockAtProgress`; `minDropProgress` -> both
`enemyDropUnlockAtProgress` and `shopStockUnlockAtProgress` with the same value, so nothing
changes in the game until you tune them apart. It keeps comments, line ends and the order.

## 3. Decisions

**U1 - the old names in data files (mods)** -- decided: A
- A. refused: the game stops at start, naming the item, the old field and its new names
  (recommended: the project keeps no compatibility, one name for each thing)
- B. still read, with a warning: `minDropProgress` fills both drop and stock

**U2 - the first values** -- decided: A
- A. drop and stock both take today's `minDropProgress`, use takes `minEnemyProgress`: the
  game plays exactly as now (recommended)
- B. stock takes today's value, drop is left out (always), to tune afterwards

**U3 - left out** -- decided: A
- A. as today: use = never, drop = always, stock = always (recommended)
- B. another default (say which)

**U4 - `"blocked"`** -- decided: A
- A. only for the drop field, as today (recommended: a never-sold item has `bNotBuyable`)
- B. also for the stock field

Changed on 2026-12-02: also for the stock field (B), see section 7.

**U5 - game.json switches** -- decided: A
- A. renamed to the new words: `enemy_drop_progress_limits` -> `enemy_drop_unlock_by_progress`,
  `dealer_stock_progress_limits` -> `shop_stock_unlock_by_progress`,
  `dealer_stock_progress_lead` -> `shop_stock_unlock_lead` (recommended)
- B. kept as they are

**U6 - the cheat message "Drop progress: N%"** -- decided: A
- A. "Game progress: N%", as it shows the game progress all three fields compare with
  (recommended)
- B. kept

**U7 - the field order rule** -- decided: A
- A. docs/item-field-order-plan.md F3 becomes: the three unlock fields together after
  `usPrice`, in the order use, drop, stock; a new item gets all three (recommended)
- B. no rule

**U8 - the older plan documents** -- decided: A
- A. left as history, each with one line at its top naming the new fields; the current
  rules live in this plan and in the schema descriptions (recommended)
- B. rewritten to the new names

## 4. Stages

### Stage 1 - three fields in the code

- `ItemModel`: three fields and accessors; `ApplyEnemyUseUnlock()`, `ApplyEnemyDropUnlock()`,
  `ApplyShopStockUnlock()` replace the two readers; U1 for the old names.
- Enemy drops (`Items.cc` and its callers) read the drop field; dealers
  (`ArmsDealerInvInit.cc`: the limit and Bobby Ray's order) the stock field; the
  equipment choice and `MissingLowEnemyTiers()` the use field.
- Schemas (`base-item`, `magazines`, `game`); game.json switches (U5), `GamePolicy`.
- Unit tests: the three fields read and refused (old names, wrong values, "blocked" only on
  drop); a drop limit no longer limits a dealer and the other way round; the existing tests
  renamed.
- The game data is changed in this stage too (stage 2's tool), or nothing would load.

### Stage 2 - the data

- `tools/migrate_unlock_progress.py` (U2) on the five item files, game.json comments.
- The copies in `E:\Release1\externalized` (compared before copying) and the three test
  mods in `E:\Release1\mods`.
- A check that every item kept its values: drop = stock = old drop, use = old use.

### Stage 3 - names everywhere else

- The cheat message (U6), the field order rule (U7), the older plans (U8), the comments
  in the code that still say `minDropProgress` / `minEnemyProgress`.

Stages 1 and 2 go into one commit (the game needs both); stage 3 may follow.

## 5. Not part of this plan

- New values: the tool keeps today's; tuning drop and stock apart is yours afterwards.
- The game progress itself (how it grows), docs/game-progress-plan.md.

## 6. How fast items sell out (2026-12-02)

Dealers and Bobby Ray pretend that other customers buy from them too. The bonus to that
chance now comes from `shopStockUnlockAtProgress` / 2 (was 5 x `ubCoolness`), for every item,
whatever `shop_stock_unlock_by_progress` says. The whole chance is then halved, and halved
again for used items, as before (`ChanceOfItemTransaction()`, `ArmsDealerInvInit.cc`).
`ubCoolness` set how often an item turns up at Bobby Ray, Tony and Devin, see section 8.

## 7. "blocked" for the shops (2026-12-02)

`"shopStockUnlockAtProgress": "blocked"` (U4 B): no dealer and not Bobby Ray ever orders the
item, also with `shop_stock_unlock_by_progress` off (`DealerStockBlockedByProgress()`). One
the player sold to a dealer goes as soon as possible. The optional guaranteed deliveries
(`dealer_guaranteed_deliveries`, off) don't ask for it, as they don't ask for the progress.

`"ubCoolness": 0` no longer keeps an item out of the shops; `bNotBuyable` and `"blocked"` do.
Of the items with coolness 0 only `GAS_CAN` is on a dealer list without `bNotBuyable`; it
keeps its rule: Jake's, after the Shank quest (docs/game-progress-plan.md).

## 8. ubCoolness has no influence on the shops (2026-12-02)

Bobby Ray, Tony and Devin compared `ubCoolness` with the progress of the original game
(`HighestPlayerProgressPercentage()`) to make older items rarer. With
`shop_stock_unlock_by_progress` on, every item that `shopStockUnlockAtProgress` allows is now
as likely as any other (suitability HIGH): the chance of a delivery is 75% at Bobby Ray, 50%
at Tony and Devin as at all other dealers; staple items keep 100%. With the switch off the
original windows apply (`GetCurrentSuitabilityForItem()`).

A simulation of the shops (30 days, 200 runs): old items sold out more slowly before, so
Bobby Ray holds up to about 19% fewer pieces and 6% fewer kinds late in the game, Tony about
the same, Devin up to 22% more pieces. The numbers of the dealer lists can be raised.

`ubCoolness` was then read only by the original rules behind switches that are off (enemy
equipment `by_progress`, `shop_stock_unlock_by_progress`); removed in section 9.

## 9. ubCoolness removed (2026-12-02)

The field is gone from the item files (496 entries), the schemas and the code. A mod that
still has it loads as before, the value is ignored.

- `shop_stock_unlock_by_progress: false` now means no progress limit: every item that is not
  `bNotBuyable` or `"blocked"` can be ordered, with the same chance (75% at Bobby Ray, 50% at
  the others, staple items 100%). The coolness windows are gone.
- `enemy_equipment.by_progress` is removed from game.json: the old choice needed `ubCoolness`,
  so enemies and militia always get their equipment by `enemyUseUnlockAtProgress`.
  `army-gun-choice-extended.json` stays as the reserve when no gun is found this way.
- Civilians get nothing chosen, as before (except the first aid or medical kit of the old rules).
