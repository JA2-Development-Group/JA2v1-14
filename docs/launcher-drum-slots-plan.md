# One attachment slot per grenade in a launcher's drum: plan

Status: **stage 1 implemented and checked in the game** (2026-12-05), branch `Explosives`. Decisions D1-D6: all A (the user, 2026-12-05).
Related: `docs/explosives-plan.md` (E3 drums, stage 8 H3 enemy drums),
`docs/weapon-attachments-plan.md` (W4: free placement in 20 positions).

## 1. Goal

The MGL-140 (drum of 6) and the HAWK (drum of 12) hold their 40mm grenades in the
attachment slots of the item box, one grenade per slot. Today the whole drum is one slot.
The player sees every grenade, its status and its kind.

## 2. Now

- `OBJECTTYPE` has `MAX_ATTACHMENTS` = 20 slots (`usAttachItem[]`, `bAttachStatus[]`).
- A drum launcher (`LauncherDrumSize()` > 1, from `"ubMagSize"` of a `LAUNCHER`) keeps the
  loaded kind as **one** attachment. The count is in `ubGunShotsLeft`
  (`LaunchablesInLauncher()`). One kind at a time; another kind is refused until the drum
  is empty (`LoadLauncherDrum()`).
- The status is the attachment's one `bAttachStatus`, so all grenades share it.
- Firing (`Points.cc`, `DeductAmmo()`): `ubGunShotsLeft` - 1; the last shot removes the
  attachment.
- Taking it off (`RemoveAttachment()`): up to one inventory stack of grenades comes out;
  the rest stays in the drum.
- The reload key looks for more of the kind in the drum (`FindAmmoToReload()`).
- AI: a drum with grenades needs no loading (`Attacks.cc`). Enemies get a drum filled with
  one kind (`FillEnemyLauncherDrum()`).
- The inventory slot shows the number in the drum (`Interface_Items.cc`).
- Single-grenade launchers (`GLAUNCHER`, underbarrel launchers) and mortars are not
  affected and stay as they are.

## 3. Change

- **A grenade per slot.** Every grenade in the drum is its own attachment, with its own
  status. The count is the number of launchable attachments
  (`LaunchablesInLauncher()` counts the slots). `ubGunShotsLeft` is no longer the drum
  count.
- **Loading** (`LoadLauncherDrum()`): a stack dropped on the launcher fills free slots,
  one grenade each, up to the drum size and up to the free slots (other attachments, such
  as a scope, keep theirs). In combat each grenade costs the reload AP, as now.
- **Firing**: the grenade that fires is the next one by the order of D2; its slot becomes
  free.
- **Taking off**: clicking a grenade takes that one grenade out (as any attachment).
- **Display**: the item box draws each grenade in its slot; the inventory count stays.
- **Data, savegame**: no data change. The savegame layout stays (the slots already
  exist), but an old drum (one slot + count) is not converted; no save compatibility
  (project rule).

## 4. Decisions

| No. | Question | Options |
|---|---|---|
| D1 | Different kinds in one drum | **A: allowed** (e.g. HE and smoke together); B: one kind at a time, as now |
| D2 | Which grenade fires next | **A: the first slot in slot order** (position 1, 2, ...); B: the one loaded first (needs a loading order kept per slot) |
| D3 | Unloading the whole drum at once | **A: no, one grenade per click** (as other attachments); B: a "take all" also, with the old one-stack behaviour |
| D4 | Enemy drums (stage 8 H3) | **A: one kind, as now**; B: mixed kinds |
| D5 | Reload key with a mixed drum | **A: the kind of the grenade that fires next, else any grenade of the calibre**; B: always the most numerous kind in the pockets |
| D6 | Drum size vs. free slots: a HAWK with 9 other attachments has 11 free slots | **A: the drum holds min(drum size, free slots)**; B: grenades may not be loaded while other attachments block their slots |

Decided by the user, 2026-12-05: **all A**.

## 5. Stages

1. Model: one grenade per slot (`LaunchablesInLauncher()`, `LoadLauncherDrum()`, firing,
   `RemoveAttachment()`), the next grenade by D2, reload key (D5), AI and enemy drums
   (D4), unit tests.
2. Interface: the item box with many grenades (positions of the 20 slots), the count in
   the inventory slot; check in the game.
3. Status here.

## 6. Tests

Unit tests (`WeaponsTest.LauncherDrums`, rewritten):

- a stack of 8 HE grenades on a HAWK: 8 slots, each with its own status; 12 on an MGL-140:
  6 slots, 6 stay in the stack;
- with D1 A: smoke grenades join HE in the free slots; with D1 B: refused;
- firing takes the grenade by D2 and frees its slot; the last shot empties the drum;
- other attachments keep their slots, the drum fills only the free ones (D6);
- an enemy drum is filled (D4); a single-grenade launcher behaves as before.

In the game:

1. Load an MGL-140 and a HAWK: one icon per grenade in the item box.
2. Fire: the grenade by D2 goes, its slot is empty.
3. Take a grenade out by clicking; reload with the key.
4. Mixed kinds (if D1 A), in combat with AP for only some grenades.
5. An enemy with a drum launcher fires all its grenades.
