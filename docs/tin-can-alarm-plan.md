# String tied to a tin can: plan

Status: **COMPLETE, checked in the game** (2026-12-05), branch `Explosives`. Decisions D1-D6: all A (the user, 2026-12-05).
Related: `docs/trip-flare-klaxon-plan.md` (the other trip alarms).

## 1. Goal

`STRING_TIED_TO_TIN_CAN` works as the player's door alarm. A merc hangs it on a door. When
an enemy opens that door, the can rattles loudly, and the mercs who hear it learn of it.

## 2. Now

- The item comes from `STRING` + `TIN_CAN` (an easy merge). Its cursor is `TINCANCURS`;
  pointing at a door shows the path and `AP_ATTACH_CAN` (5).
- Using it (`HandleItem()`, `Handle_Items.cc`):
  - Not next to the door: the merc walks there; the pending action `MERC_ATTACH_CAN` then
    calls `EVENT_SoldierBeginAttachCan()`. That function sets `DOOR_HAS_TIN_CAN` in the
    door status, plays `ATTACH_CAN_TO_STRING` and deletes the item from the hand.
  - Already next to the door: **the code calls `EVENT_SoldierBeginTakeBlood()`** (a
    copy of the blood-from-corpse block). The merc says "nothing" and no can is hung.
- `EVENT_SoldierBeginAttachCan()` deducts no AP.
- When the door opens (`DoorOpeningNoise()`, `OppList.cc`), the volume is
  `DOOR_NOISE_VOLUME` × 3 = 6 instead of 2. A merc or enemy who passes the stealth check
  (`MovementNoise()`) makes no noise at all, can or not.
- The flag stays for good. It works on everyone: the player's mercs, the militia and the
  enemies. There is no message and no marker, and no way to take the can down.

### Defects

| No. | Defect |
|---|---|
| T1 | Next to the door the action is "take blood"; the can is not hung. |
| T2 | No AP deducted for hanging the can. |
| T3 | A stealthy opener silences the can. |
| T4 | Volume 6: almost nobody hears it. |
| T5 | No message when it is hung or when it rattles; the player can't tell which doors have one. |
| T6 | It rattles for the player's mercs and the militia too, every time. |

## 3. Change

- T1: the adjacent case calls `EVENT_SoldierBeginAttachCan()`.
- T2: hanging the can deducts `AP_ATTACH_CAN`.
- T3, T4: an opener the can works on always makes the can's noise (D1, D2); the stealth
  check still applies to the door's own creak.
- T5: messages (D4); new strings in all language files (English until translated).
- T6: by D3 and D5.
- Savegame: `DOOR_STATUS::ubFlags` already holds `DOOR_HAS_TIN_CAN`; no format change.

## 4. Decisions

| No. | Question | Options |
|---|---|---|
| D1 | The can's noise | **A: always, a stealth check does not silence it**; B: as now (stealth silences it) |
| D2 | The volume | **A: 15 (about a klaxon's third, heard a few rooms away)**; B: 10; C: as now, 6 |
| D3 | Who sets it off | **A: everyone but the player's mercs and the militia (they know their cans, like mines)**; B: everyone |
| D4 | Messages | **A: "Tin can hung on the door." when hung, "A tin can rattles!" when it goes off and a merc hears it**; B: no messages |
| D5 | After it rattles | **A: one use: the can falls, the flag goes, a `TIN_CAN` and a `STRING` lie at the door**; B: one use, nothing left; C: stays for good |
| D6 | Taking a can down / seeing which doors have one | **A: not in this plan (the D4 message is the feedback)**; B: the door's tooltip shows "tin can", and the door's menu gets "take the can down" |

## 5. Stages

1. T1, T2 and D1-D5: the attach fix, AP, the noise, the owner rule, the messages, the fall
   of the can; unit tests where the logic allows (the noise rule by opener's team).
2. Check in the game; status here.

## 6. Tests

Unit tests: the can's noise for an enemy, a stealthy enemy, a merc and a militia man (D1,
D3), its volume (D2).

In the game:

1. Hang a can from next to the door and from a distance: the can goes, AP are deducted,
   the message (D4).
2. An enemy opens the door, sneaking or not: the rattle, the noise locator for mercs in
   earshot, the message; the can falls (D5).
3. A merc and militia open the door: no rattle (D3).
4. Save and load with a can on a door: it is still there.
