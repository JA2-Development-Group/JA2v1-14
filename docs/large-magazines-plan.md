# Magazines above 254 rounds - plan

Status: plan written 2026-11-28, decisions L1-L6 decided 2026-11-28: L1 C (10000 rounds),
L4 B (the graphics and fields made wider for the longer values), the rest A.

| Stage | Commit | State |
|---|---|---|
| 1 - two-byte round counters | this commit | game-verified 2026-11-28 |
| 2 - the interface | - | list of places done 2026-11-28; the graphic and the code postponed to the work on the final game interface |
| 3 - test data and checks | - | test mod `E:\Release1\mods\large-magazines-test` (TEST_BELT762N_300 3900, TEST_BELT762N_5000 3901, M134 ubMagSize 300, both belts at Bobby Ray); Bobby Ray's last ammo page "Over 100" takes every magazine above 100; game-verified 2026-11-28 |

Let a magazine (and a gun's magazine) hold more than 254 rounds, e.g. a 300- or
500-round belt for the M134, without changing anything for the magazines we have.

## 1. Current state (code facts)

The magazine's own size is already wide enough; what holds the rounds is not:

| Where | Field | Type | Limit |
|---|---|---|---|
| `magazines.json`, schema, `MagazineModel` | `capacity` | `uint16_t` | 65535 |
| a magazine object (`OBJECTTYPE`, `Item_Types.h`) | `ubShotsLeft[MAX_OBJECTS_PER_SLOT]` | `UINT8` | **255** |
| a gun object | `ubGunShotsLeft` | `UINT8` | **255** |
| `weapons.json`, schema, `WeaponModel` | `ubMagSize` | `UINT8` | **255** |
| `FindAmmo()` (`Items.cc`) | `ANY_MAGSIZE` | `UINT8` 255 | 255 means "any size" |

- `ubShotsLeft[100]` is a branch of the `OBJECTTYPE` union, the same bytes as
  `bStatus[100]` (and the gun branch with `bGunUnitStatus[]`). It alone sets the union's
  size (100 bytes): `static_assert(sizeof(OBJECTTYPE) == 172 ...)`.
- `OBJECTTYPE` is written field by field to the save (`LoadSaveObjectType.cc`:
  `EXTR_U8A`/`INJ_U8A` for `ubShotsLeft`, `EXTR_U8`/`INJ_U8` for `ubGunShotsLeft`) and
  in the frozen vanilla layout for map files (`ExtractLegacyObject`,
  `LEGACY_MAX_STACK`). Save version: `SAVE_GAME_VERSION` 116 (`GameVersion.h`).
- About 20 files read the counters (`ubShotsLeft` 44 uses, `ubGunShotsLeft` 70,
  `ubMagSize` 59, `->capacity` 24), several through one-byte locals or casts, which
  would cut a larger value without an error:
  - `Items.cc`: `ReloadGun` (`UINT8 ubBulletsToMove`, `std::min` of mixed types),
    ammo merging, `FindAmmo`, magazine condition in percent (`UINT8 capacity`);
  - `ArmsDealerInvInit.cc` (`UINT8 mag_size1/2`), `Arms_Dealer_Init.cc`
    (`AddAmmoToArmsDealerInventory(..., UINT8 ubShotsLeft)`);
  - `EditorItems.cc` (`UINT8 mag_size`), `Item_Statistics.cc` (`(UINT8)i`);
  - `Soldier_Control.cc`, `UI_Cursors.cc`, `Weapons.cc` (`std::min` of the burst
    length and `ubGunShotsLeft`);
  - `Interface_Items.cc`, `Interface_Utils.cc`, `Personnel.cc`, `ShopKeeper_Interface.cc`,
    `BobbyRGuns.cc`, `MapScreen.cc`, `Map_Screen_Interface_Map_Inventory.cc`,
    `Auto_Resolve.cc`, `Strategic_Event_Handler.cc`, `Points.cc`, `Handle_Items.cc`,
    `Soldier_Ani.cc`, the AI (`AIUtils.cc`, `DecideAction.cc`, `CreatureDecideAction.cc`,
    `FindLocations.cc`, `Attacks.cc`).
- A burst never fires more than 100 rounds (250 since 2026-11-28, docs/burst-modes.md) (`GunShotsPerBurst`: the spread locations
  `SOLDIERTYPE::sSpreadLocations` and the burst animation loop). A Full burst defaults to
  `ubMagSize`, so a 300-round belt would fire 100.
- `bBulletsLeft` (`SOLDIERTYPE`, `INT8`) counts the rounds of the burst in flight, at
  most 100: not a magazine counter, no change.
- Merc profiles (`mercs-profile-info.json`) give an inventory item a status byte;
  for a magazine that is its rounds, so a merc can't start with more than 255.

### Found when starting stage 1 (2026-11-28)

`ubShotsLeft[i]` and `bStatus[i]` are the same byte today, and the generic stack code
moves a magazine's rounds through `bStatus[]` (comments say so, e.g. `CreateItems`:
"the status value might actually be a # of rounds of ammo"). With two-byte counters
`bStatus[i]` (i > 0) no longer matches `ubShotsLeft[i]`, so every per-unit loop must
treat magazines apart, as `UnitStatus()`/`SetUnitStatus()` already do for guns
(docs/gun-stacking-plan.md). Places found (stage 1 must cover them all, with unit tests
of each on a magazine stack):

- `Items.cc`: `UnitStatus`/`SetUnitStatus` (so `RemoveObjFrom`, `RemoveObjs`),
  `GetObjFrom` (1184), `StackObjs` (1227, 1233), the cursor swap/merge (1327-1356),
  ammo merging (2046-2056), 2886, 2900, `CreateItems` (3208), `CreateItem` for ammo;
- `ShopKeeper_Interface.cc` 2518, 5393-5445 (a gun's ammo written through `bStatus[0]`);
- `Arms_Dealer_Init.cc` 1378 and the per-unit condition of dealer stock;
- `Map_Screen_Interface_Map_Inventory.cc` 2587-2625, 2746; `Assignments.cc` 1745;
  `Interface_Utils.cc` 300.

Reads of `bStatus[0]` still see the counter's low byte (little endian), so index-0
code keeps working for magazines up to 255 rounds; only the loops above break.

## 2. The proposal

Two bytes for every round counter, a limit checked at start, nothing else changes:

- `UINT16 ubShotsLeft[MAX_OBJECTS_PER_SLOT]`, `UINT16 ubGunShotsLeft`,
  `UINT16 ubMagSize` (the names keep their `ub` prefix, like `capacity` keeps its
  name, to keep the change small - see L2).
- `ANY_MAGSIZE` becomes a value no magazine can have (`UINT16` 0xFFFF), or `FindAmmo`
  takes `std::optional<UINT16>`.
- A load check: `capacity` and `ubMagSize` at most 10000 (L1), else the game stops
  with the item's name (`DataError`).
- The save writes the counters as two bytes, `SAVE_GAME_VERSION` 117, older saves are
  refused (the project rule: a save format change means a new game).
- Map files keep the vanilla layout: a magazine placed in a map holds at most 255;
  the editor writes a larger one as 255, with a warning in the log.

### Memory and save size

`ubShotsLeft[100]` doubles to 200 bytes, so the union grows from 100 to 200 bytes and
`OBJECTTYPE` from 172 to about 272 bytes. Every object in every inventory, sector
inventory, vehicle cargo and dealer stock grows by 100 bytes: a sector with 1000 items
takes about 100 KB more in memory and in the save.

## 3. Decisions

**L1 - the largest magazine** -- decided: C, 10000 rounds
- A. 999 rounds (three digits, fits every place that prints the rounds today) (recommended)
- B. 65534 (the full two bytes, minus the "any size" value)
- C. another limit: **10000** (five digits, fits in `UINT16`)

**L2 - the field names** -- decided: A
- A. keep `ubShotsLeft`, `ubGunShotsLeft`, `ubMagSize` with their old prefix (recommended: a
  smaller change, `git blame` stays readable)
- B. rename them to `usShotsLeft`, `usGunShotsLeft`, `usMagSize`

**L3 - the Full burst of a large magazine** -- decided: A
- A. keep the 100-round limit of a burst; a 300-round belt fires Full bursts of 100
  (recommended: no change to the burst code, which is tied to 100 spread locations)
- B. raise the burst limit as well (its own plan: spread locations, animation loop, AP)

**L4 - the room for more digits** -- decided: B (the user adapts the graphics)
- A. check every place that prints rounds for three digits (L1 A); nothing needs more
  room today, as 100-254 already have three (recommended)
- B. widen the places that print the rounds for five digits ("10000", and
  "10000/10000" in the item description): the user makes the graphics wider, the code
  moves and widens the text fields to match

**L5 - merc profiles and map files (one byte each)** -- decided: A
- A. leave them at 255; a larger magazine only comes from the item files (dealers, Bobby
  Ray, enemies, the editor's own item properties) (recommended)
- B. widen them too (the profile JSON could, the vanilla map layout can't)

**L6 - test data** -- decided: A
- A. a test magazine in a test mod (e.g. a 300-round M134 belt), not in the game data,
  until you add the real ones (recommended)
- B. add real large magazines to `magazines.json` in this work

## 4. Stages

### Stage 1 - two-byte round counters

- `Item_Types.h`: the three fields to `UINT16`; the union and `static_assert` updated;
  `bGunUnitStatus[]` keeps its length (it lies inside the larger union).
- `WeaponModels.h/.cc`, `weapons.schema.yaml`: `ubMagSize` `uint16`; the load check of L1
  for `ubMagSize` and `capacity` (`MagazineModel`).
- `LoadSaveObjectType.cc`: two bytes for the counters in our save; the legacy map
  layout keeps one byte (clamped on writing). `SAVE_GAME_VERSION` 117 and the refusal
  of older saves.
- Every reader of the counters (section 1): one-byte locals, parameters and casts to
  `UINT16`/`int`; `std::min` with matching types; `ANY_MAGSIZE`.
- `ubShotsPerFullBurst` defaults to `min(ubMagSize, 100)` (L3 A; 250 since 2026-11-28); the "Up to N" line
  shows that value.
- Unit tests: a 300-round magazine object loads, saves and reloads with 300; reload
  into a gun moves all 300; merging two part-used belts; `FindAmmo` with any size;
  the load check refuses capacity above L1; the save round trip.

### Stage 2 - the interface

- Every place that prints rounds gets room for five digits (L4 B): the inventory slot
  of a gun and of a magazine, the item description ("10000/10000"), the weapon boxes
  ("Up to N", "...(N)"), Bobby Ray, the dealers, Personnel, the sector inventory and the
  editor's item properties (its input field takes up to 10000).
- First a list of these places with their boxes and the room each needs (rendered with
  `tools/interface_preview`), for the user to make the graphics wider; then the code
  moves and widens the text fields to the new graphics.
- Magazine condition in percent (`100 * ubShotsLeft / capacity`) in `int`.

#### The places that print rounds (measured 2026-11-28)

Widths with the game fonts (`tools/interface_preview/text_preview.py metrics`), today's
longest text against the five-digit one. The bursts' "Up to N" and "...(N)" stay at most
100 (L3), so the weapon boxes need nothing. Since bursts may have 250 shots (2026-11-28) they still have three digits.

| Place | Code | Font | Room now | Today | Five digits | Needs |
|---|---|---|---|---|---|---|
| Eject Ammo button of the weapon description, "loaded/magazine" | `Interface_Items.cc`, `INFOBOX_bullets.STI` frames 1-12 (50x15), text area `ITEMDESC_AMMO_TEXT_WIDTH` 40 px from x 4 | TINYFONT1 | 40 px | "100/100" 43 px (already 3 px too wide) | "10000/10000" 67 px | **graphic**: frames 1-12 at least 76x15 (4 + 67 + 5); code: text area 68 px. The button sits at the bottom left of the weapon picture box (133 px wide on the small boxes, 280 on the big one), so 76 px fits everywhere |
| Magazine description, "Amount: n/capacity" | `Interface_Items.cc`, `gGenericItemStats`, `gMapGenericItemStats`, `gMapGenericItemStats_Big`, `gMapWeaponStats`, index [1] | BLOCKFONT2 / FONT12ARIAL | 72 / 75 px after "Amount:" | "100/100" 39 / 36 px | "10000/10000" 63 / 60 px | nothing (English); a longer label in another language may meet the value |
| Rounds in a gun, on every inventory slot | `INVRenderItem` (`Interface_Items.cc`), over the item picture, no box | TINYFONT1, FONT_MAPINV_BIG_COUNT, FONT_SEC_INV_BIG_COUNT | the slot | "100" 18 / 16 px | "10000" 30 / 28 px | nothing; on a small pocket it covers more of the picture |
| Personnel (laptop), "rounds of the stack/capacity of the stack" | `Personnel.cc` | FONT10ARIAL | 96 px, cut with "..." | "100/100" 36 px | "10000/10000" 60 px | nothing (a stack of many large magazines is cut) |
| Bobby Ray, a gun's "Magazine: N rnds" | `BobbyRGuns.cc` `DisplayMagazine`, right-aligned in 60 px | FONT10ARIAL | 60 px | "100 rnds" 38 px | "10000 rnds" 50 px | nothing |
| Bobby Ray, the ammo pages by magazine size | `BobbyRGuns.cc` `IsInAmmoClass` | - | - | the last page takes 101-250 | - | **code**: the last page takes 101 and more, else a larger magazine is on no page |
| Map editor, a gun's rounds | `Item_Statistics.cc`, 3 digits | - | - | - | - | nothing: a map stores at most 255 (L5) |

### Stage 3 - test data and checks

- The test mod of L6 with a 300-round belt for the M134 (`E:\Release1\mods\...`).
- In the game: buy it, load it, fire every burst mode, reload a part-used belt, sell it,
  merge two belts, save and load, the enemy with the belt (its ammo and drop).

## 5. Not part of this plan

- Bursts above 100 rounds (L3 B) -- done later on its own: up to 250 (docs/burst-modes.md).
- Ammo crates or loose rounds (a different item kind).
