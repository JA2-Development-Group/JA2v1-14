# Item index blocks from 1001 to 9000: plan

Status: **done** (2026-12-05) on branch `Explosives` (the user's choice; planned for `Weapons`).
Changes the blocks of `docs/item-limits-plan.md` (D1, D2).

## 1. Goal

Every block of new items starts one number later, so it starts at x001 and ends at x000.

| Now | New | Items | File |
|---|---|---|---|
| 0-350 | 0-350 | items of the original game | any |
| 351-999 | 351-1000 | reserved, rejected by the loader | - |
| 1000-2999 | 1001-3000 | weapons | `weapons.json` |
| 3000-3999 | 3001-4000 | magazines | `magazines.json` |
| 4000-4999 | 4001-5000 | explosives, grenades | `explosives.json` |
| 5000-5999 | 5001-6000 | armour | `armours.json` |
| 6000-6999 | 6001-7000 | the rest: medical kits, kits, quest items | `items.json` |
| 7000-7999 | 7001-8000 | weapon attachments (`ITEM_ATTACHMENT`) | `items.json` |
| 8000-8999 | 8001-9000 | keys (`IC_KEY`) | `items.json` |

The user's table gave no description for 8001-9000; keys are assumed, as now.

## 2. No item has to move

Checked on 2026-12-03 in the repo and in `E:\Release1\externalized`:

| File | New items | Indices |
|---|---|---|
| `weapons.json` | 60 | 1001-2504 |
| `magazines.json` | 85 | 3001-3085 |
| `explosives.json`, `armours.json`, `items.json` | 0 | - |

No new item uses a round index (1000, 2000, ...). Check again before the change.

## 3. Changes

1. `Item_Types.h`: the `FIRST_NEW_*` / `LAST_NEW_*` constants as in section 1,
   `FIRST_NEW_ITEM` 1001, `MAXITEMS` 9001 (the number of items, so the highest index is 9000),
   and the comment above them. The `static_assert` stays true.
2. Nothing else in the game code: the loader, its error messages, the attachment check and
   the shops use these constants.
3. Tests: the numbers in `ItemIndexBlocks_unittests.cc`, the comment and the list of indices in
   `ShopSave_unittest.cc` (add 1000). The test items at 7000 in
   `EnemyEquipmentProgress_unittests.cc`, `ItemTexts_unittests.cc` and
   `WeaponAttachmentFamily_unittests.cc` move to 7001, so they stay in a valid block.
4. Docs: the block numbers in `item-limits-plan.md`, `magazine-size-variants-plan.md` and
   `weapon-attachments-plan.md`.

No change in the data files or schemas.

## 4. Effects

- **Saves:** the format does not change. The shop tables are stored sparsely, with the
  index, so `MAXITEMS` 9001 should load existing saves and `SAVE_GAME_VERSION` stays 118.
  To be checked in the game.
- **Old test mods** (`item-limits-test` and the mods based on it) use 1000, 2000, 3000 ...:
  these indices are then in the wrong block and the game stops at start with an error.
  Disable or renumber them.

## 5. Tests

Unit tests, for every block: the first and the last index are accepted, the ones just outside
are rejected; 1000 and 9001 are rejected for every file.

In the game:

1. The game starts with the current data.
2. An existing save loads; new weapons, magazines and the shops are as before.
3. A temporary weapon at 1000: the game stops with an error that names 1001-3000.

## 6. Done (2026-12-05)

- Checked again before the change, in the repo and in `E:\Release1\externalized`: no item
  on a round index; the items added since (2201-2209, 4001-4015, 6001) already fit.
- `Item_Types.h` blocks as in section 1, `MAXITEMS` 9001; the tests as in section 3, plus
  1000 rejected for weapons and the explosives block edges; the test items 7000 -> 7001.
- Docs: the block table and decisions in `item-limits-plan.md`, the block ranges in
  `magazine-size-variants-plan.md` and `weapon-attachments-plan.md`.
- The test mods in `E:\Release1\mods` (`item-limits-test` and its variants) still use
  1000, 2000 ...; they are not enabled (`ja2.json` `"mods": []`). Enabled, they stop the
  game at start until renumbered.
