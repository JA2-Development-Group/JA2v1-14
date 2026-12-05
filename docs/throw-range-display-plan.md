# Throw range of throwing knives, grenades and rocks in the interface: plan

Status: **COMPLETE** (2026-12-05), branch `Explosives` (planned on `Weapons`). Decisions D1-D4 made (section 4).
Stage 1 32c54b5a1, stage 2 (positions accepted after the preview, section 3.4) checked in the game.
Related: `docs/throwing-items-plan.md` (R4: the weight of the item in hand),
`docs/throws-ap-plan.md`.

## 1. Goal

The player sees how far a merc can throw a throwing knife, a hand grenade or a rock: in the
item description box and in the range message (the F key). The number is the one the game itself uses.
No game rule changes: range, chance to hit, damage and AP cost stay as they are.

## 2. Now

- The range depends on the thrower, `CalcMaxTossRange()` (Weapons.cc), in tiles, every step
  rounded down:
  1. `2 + EffectiveStrength / (5 + weight)`, the weight from the data (`ubWeight`);
  2. minus up to 1/2 for missing breath: `range * (100 - breath) / 200`;
  3. `+12%` per level of THROWING;
  4. at least 1.

  `EffectiveStrength` is lowered by wounds; bandaged wounds count half. Dexterity,
  marksmanship, morale, shock and alcohol have no influence on the range.
- Grenades (`IC_GRENADE`) have another first step:
  `2 + ((2 * EffectiveStrength + 100) / 3) / min(3 + weight / 3, 4)`; steps 2-4 are the same.
  Rocks (`IC_THROWN`) use the formula of the knives.
- Grenades and rocks use the box of ordinary items, which has no range line.
- `CalcThrownChanceToHit()` uses this range: +50 at no distance, 0 at half of it, -50 at the
  full range; beyond it the penalty grows and the result is halved.
- **Description box** (`RenderItemDescriptionBox()`, Interface_Items.cc): the range line (`ids[2]`)
  is drawn for `IC_GUN | IC_LAUNCHER` only, so a throwing knife has an empty place there.
- **F key** (`DisplayRangeToTarget()`, DisplayCover.cc): shows `usRange / 10` of the weapon,
  for a throwing knife a number that is not its throw range. The "out of range" warning next
  to it uses `InRange()`, which is right (`CalcMaxTossRange()`), so the two can contradict.
- `usRange` of a throwing knife is not the throw range. It stays in the data: other code,
  such as the flight of the projectile, still uses it.

## 3. Change

### 3.1 Description box

For `IC_THROWING_KNIFE`, label and value on the range line that guns use (`ids[2]`), in
every weapon box layout (map, map big, tactical, tactical big). Label: the existing
`gWeaponStatsDesc[3]`, so no new texts and no translations.
Value: `CalcMaxTossRange(gpItemDescSoldier, obj.usItem, TRUE)`, in tiles, not divided by 10
(guns: `usRange / 10`, also tiles).

The value is not stored, so every redraw shows the current one. On the map the box is redrawn
every frame. In tactical it is redrawn when the panel is dirty; whether that covers every change
of breath and health is to be checked during the work (section 6, test 2).

### 3.2 Whose range

The merc the box was opened for, `gpItemDescSoldier`:

| Where | Merc |
|---|---|
| Merc's inventory (tactical, map) | that merc |
| Sector inventory on the map | the merc selected on the map (`GetSelectedInfoChar()`) |
| Local dealer, also the dealer's goods | the merc who talks to the dealer (`gpSMCurrentMerc`) |
| No merc, a vehicle, or `bLifeMax` 0 | none: see D1 |

`CalcMaxTossRange()` divides by `bLifeMax` and reads the soldier, so the last row must be
checked before the call. A small function holds the check, for the box and the tests:
`GetThrowRangeForDisplay(SOLDIERTYPE const*, UINT16 item)`, an empty optional when there is none.
With no number, the label is not drawn either (D1).

Bobby Ray's page does not use this box and has no range line for knives: no change.

### 3.3 Range message (F key)

`DisplayRangeToTarget()`: with a throwing knife in hand the weapon range in the message is
`CalcMaxTossRange(s, item, TRUE)`. Then it always agrees with the warning.

The same for hand grenades and rocks (D3): the message gets their throw range. Hand grenades
have no range in it now. The "out of range" warning stays for guns and knives only.

With a gun the message uses `GunRange()`, so attachments count, as in the box (D4).

### 3.4 Grenades and rocks in the description box (D3)

| Item | Range line |
|---|---|
| Hand grenade (`IC_GRENADE` without a calibre), break light included | yes |
| Rock (`IC_THROWN`) | yes |
| Grenade for a launcher (`IC_GRENADE` with a calibre), mortar shell | no: the range belongs to the launcher |
| Bombs, mines and all other items | no |

The value is `CalcMaxTossRange(s, item, FALSE)`, the same merc rules as for knives (3.2).
The label is `gWeaponStatsDesc[3]`.

Slot `[2]` of the item tables is unused, so the new position goes there. First proposal, one
line above Status; to be checked with the interface preview tool against the attachment slots
and the box graphics, and accepted by the user before the code is final:

| Table | Status now | Range, proposal |
|---|---|---|
| `gGenericItemStats` (tactical) | 273, 100 | 273, 83 |
| `gMapGenericItemStats` | 273, 100 | 273, 83 |
| `gMapGenericItemStats_Big` (map and tactical big) | 317, 151 | 317, 130 |
| `gMapWeaponStats` (the shared map box) | - | its own range place, `[2]` |

Checked with the interface preview tool (2026-12-05): 83 and 130 land outside the dark boxes.
Accepted by the user, variant B in both boxes:

| Table | Range, final |
|---|---|
| `gGenericItemStats` (tactical) | 273, 19, in the top box (only keys use it, never a thrown item) |
| `gMapGenericItemStats` | 273, 19, likewise |
| `gMapGenericItemStats_Big` (map and tactical big) | 317, 193, the third line, 10 px below Weight |
| `gMapWeaponStats` (the shared map box) | its own range place, `[2]` |

## 4. Decisions

All decided by the user, 2026-12-03.

| No. | Question | Decision |
|---|---|---|
| D1 | No merc for the box | B: the line stays empty |
| D2 | Highlighting of a long range | A: none |
| D3 | Grenades and other thrown items | B: a range line there too, at new positions |
| D4 | F key with a gun shows `usRange` without attachment bonuses, the box shows `GunRange()` | A: use `GunRange()` in both |

## 5. Stages

1. `GetThrowRangeForDisplay()` with unit tests, the box of the knives, the range message (with D4).
2. The range line of grenades and rocks: preview of the positions, then the code.
3. Check in the game; status here.

No savegame change, no data change, no schema change.

## 6. Tests

Unit tests of `GetThrowRangeForDisplay()`, strength 80, weight 1, no THROWING unless given:

| Case | Range |
|---|---|
| healthy, breath 100 | 15 |
| healthy, breath 50 | 12 |
| half life, not bandaged | 12 |
| half life, bandaged | 13 |
| healthy, breath 100, THROWING 1 level | 16 |
| grenade of weight 1, healthy, breath 100 | 30 |
| grenade of weight 3 or more, healthy, breath 100 | 23 |
| launcher grenade, mortar shell, bomb | none |
| no soldier; `bLifeMax` 0 | none |

In the game:

1. The same knife at a strong and a weak merc: different ranges.
2. The box stays open (tactical and map) while breath changes: the value follows.
3. All box layouts, with and without "Show Large Icons": the number is on the range line.
4. Sector inventory with no merc selected, and a dealer: no crash.
5. F key with a knife: the same number as in the box; the warning appears just beyond it.
6. Hand grenades and rocks: the line is there in every item box and covers nothing; launcher
   grenades, bombs and other items look as before.
7. F key with a gun that has a range attachment: the same number as in its box.
8. Guns, launchers and plain knives look as before in the box.
