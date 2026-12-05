# Explosives and heavy weapons plan

Branch `Explosives` (from `ja2master` 40bb82ad0), 2026-12-05. Status: decisions E1-E10
all A (2026-12-05); stages 0-7 done and committed (2026-12-05); stage 8 ("Stage 8
plan" below): decisions H1-H8 all A (2026-12-05), done and committed. All stages COMPLETE.

The user's new data (`weapons.json`, `explosives.json`, `items.json`, `magazines.json`,
`bobby-ray-inventory-new.json`, `strings/item-texts-eng.json`) adds heavy weapons
2201-2209, explosives 4001-4015 and `DISCARDED_JAVELIN` 6001, and asks for these
behaviours (numbers are the user's points):

| # | Item | Wanted behaviour |
|---|---|---|
| 4, 5 | `GP30_OBUVKA`, `FN_EGLM` | 40mm launchers like `UNDER_GLAUNCHER`, as a weapon attachment |
| 6, 7 | `RPG7`, `CARLGUSTAF_M3` | like the LAW (`ROCKET_LAUNCHER`), but reloaded after each shot with `RPG7_WARHEAD` / `CARLGUSTAF_M3_WARHEAD` |
| 8 | `ROCKET_LAUNCHER` | its explosion is `ROCKET_LAUNCHER_EXP` (was `C1`) |
| 9 | `JAVELIN` | single use like the LAW, explosion `JAVELIN_EXP`, becomes `DISCARDED_JAVELIN` |
| 10, 11 | `MILKOR_MGL140`, `HAWK_MM1` | like `GLAUNCHER`, with a drum of 6 / 12 40mm grenades |
| 12 | enemy and militia tanks | own `TANK_CANNON_ENEMY` firing `TANK_SHELL_ENEMY` |
| 13 | `CREPIT_GRENADE` | like the tear gas grenade, but blinds for 5 turns instead of breath loss |
| 14 | `SLEEP_GRENADE` | like the tear gas grenade, but unconscious for 5 turns; a gas mask protects |
| 15 | `FLAME_GRENADE` | exactly like `MUSTARD_GRENADE` |
| 16 | `TNT_GRENADE` | like `HAND_GRENADE` |
| 17 | `GL_MUSTARD/CREPIT/SLEEP/FLAME/FLARE_GRENADE` | 40mm launcher ammunition, effect as named |
| 18 | new graphics | `E:\ToBeMerged\Tilecache`: `*_EXP`, `*_GAS`, `*_END` |
| 19 | `FLAMETHROWER` | make it work; graphics in the same folder; damage and effect from `FLAMETHROWER_EXP` |

Not in the list but in the data: `MORTAR_M224` (2206), a second mortar (E9).

## What the code does today

- **Explosives, gases, explosion animations** are data: `explosives.json`,
  `smoke-effects.json`, `explosion-animations.json`, `explosive-calibres.json`. A new
  explosion animation is data only. A new gas is not: `SmokeEffectID` is an enum
  (SMOKE, TEARGAS, MUSTARDGAS, CREATUREGAS) and every gas has a bit in the map's
  `ubExtFlags` (`UINT8`, all 8 bits used: WorldDef.h) and a `HIT_BY_*` flag.
- **Launchers** (`LAUNCHER`) fire any explosive of their explosive calibre
  (`40MM_GRENADE`, `MORTAR_SHELL`), so new 40mm grenades are launchable already. One
  grenade is loaded, as an attachment. The item ids `GLAUNCHER`, `UNDER_GLAUNCHER` and
  `MORTAR` are hard-coded in about 45 places (cursor, AP, ready time, interface, AI,
  physics, animations, enemy equipment).
- **LAW** (`ROCKET_LAUNCHER`, type `LAW`): no ammunition, `ubGunShotsLeft` 1, a
  missile "bullet"; on impact `IgniteExplosion(..., C1)`; after the shot it becomes
  `DISCARDED_LAW`. The id is hard-coded in about 40 places (`EXPLOSIVE_GUN`, LOS,
  Weapons, Soldier_Control, AI, interface, enemy equipment).
- **Tank cannon** (type `CANNON`, calibre `TANK_SHELL`): the explosion is always
  `TANK_SHELL`; `EquipTank()` gives every non-player tank `TANK_CANNON` + `TANK_SHELL`.
  About 20 hard-coded places.
- **Blinding** exists: `bBlindedCounter` (creature spit in the eyes), counts down at
  every turn start, crossed-out eye on the portrait, `QUOTE_BLINDED`.
- **Sleep** exists only as the sleep dart: all breath taken (`bBreathMax * 100`), the
  soldier collapses and wakes when breath comes back; no turn counter.
- **Flamethrower**: `BULLET_FLAG_FLAME` exists, the trail uses `msle_smk.sti` as a
  stand-in (the original `flmthr2.sti` never existed), the hit is plain bullet damage;
  magazine `CLIPFLAME` (`AMMO_FLAME`, 5). The weapon is reachable only by cheat (`w`).
- **Enemy equipment**: heavy weapons are given by id (`GLAUNCHER`, `ROCKET_LAUNCHER`,
  `MORTAR`, Elite Heavy: `MORTAR`/`ROCKET_LAUNCHER`). The main gun is drawn from every
  `IC_GUN` with `enemyUseUnlockAtProgress` - the LAW type is `IC_GUN`, so the new data
  would hand LAW, RPG-7, Carl-Gustaf, Javelin and flamethrower out as main guns (E8).

## Decisions

The user's answers (2026-12-05): E1-E10 all A. Also decided:
- light effects may have a radius up to 10 (`GL_FLARE_GRENADE`): radii 1-6 keep the
  game's templates `Light1`-`Light6`, 7-10 get an omni light made like the map
  editor's (`LightSpriteCreateOmni()`, intensity radius / `LIGHT_DECAY`); schema
  maximum 10;
- `FLAMETHROWER_EXP` only carries the flamethrower's damage: no enemy use, drop and
  shop `"blocked"`, `bNotBuyable`;
- no `enemyUseUnlockAtProgress` for `ROCKET_LAUNCHER`, `RPG7`, `CARLGUSTAF_M3`,
  `JAVELIN`, `FLAMETHROWER` (E8 later stage decides enemy heavy weapons);
- `TANK_SHELL` weight and Bobby Ray stock of the new grenades and warheads: the user
  changes them later.

- **E1 - underbarrel launchers.** A: every launcher of the attachment family
  `UNDER_GLAUNCHER` works as today's `UNDER_GLAUNCHER` (one function
  `FindUnderbarrelLauncher()` replaces the ~25 `FindAttachment(..., UNDER_GLAUNCHER)`);
  `GP30_OBUVKA` and `FN_EGLM` get `"attachmentFamily": "UNDER_GLAUNCHER"` with a level,
  no `bTwoHanded`, and the weapons that take them list them in `attachmentsAllow` (the
  family has no weapon types). B: a new family per launcher.
- **E2 - launchers by calibre instead of id.** A: "grenade launcher" = a standalone
  `LAUNCHER` of `40MM_GRENADE`, "mortar" = a `LAUNCHER` of `MORTAR_SHELL`; no new data
  field. B: a new `weapons.json` field `launcherKind`.
- **E3 - drum of MGL-140 / HAWK.** A: `"ubMagSize"` for a `LAUNCHER` (default 1); the
  drum holds grenades of one kind at a time, like a magazine (`ubGunShotsLeft` +
  `usGunAmmoItem`), filled one grenade per reload AP cost by dropping grenades on it;
  a different kind only after unloading. B: mixed kinds, each grenade as one of the 20
  attachment positions, fired in order.
- **E4 - reloadable rocket launchers (RPG-7, Carl-Gustaf).** A: type `LAW` with an
  explosive calibre (new `explosive-calibres.json` entries `RPG7_WARHEAD`,
  `CARLGUSTAF_84MM`; the warheads get that `calibre`); loaded like a launcher (one
  warhead as attachment); the shot fires a missile, the explosion is the loaded
  warhead; the launcher stays, empty. B: the warhead as a one-round magazine
  (`magazines.json`) and the explosion from a weapon field.
- **E5 - single-use rocket launchers (LAW, Javelin).** A: two optional weapon fields:
  `"impactExplosive"` (LAW `ROCKET_LAUNCHER_EXP`, Javelin `JAVELIN_EXP`; left out:
  `C1`, the old rule) and `"discardedItem"` (LAW `DISCARDED_LAW`, Javelin
  `DISCARDED_JAVELIN`). Also used for the misfire explosion. B: per-id code.
- **E6 - enemy tanks.** A: `EquipTank()` gives `TANK_CANNON_ENEMY` + `TANK_SHELL_ENEMY`
  to every tank that is not the player's (enemy and militia); the cannon checks become
  "weapon type `CANNON`"; the explosion is the shell the cannon fires (found by
  calibre: `TANK_SHELL` / `TANK_SHELL_ENEMY`); the player's tank keeps `TANK_CANNON`.
  B: the enemy cannon fires `TANK_SHELL` and only its stats differ.
- **E7 - new gases.** A: `SmokeEffectID` gains `CREPITGAS`, `SLEEPGAS`, `FLAMEGAS`;
  the map flags become `UINT16` (`ubExtFlags`, no save compatibility needed);
  `smoke-effects.json` gets three entries with new optional fields:
  - `"blindTurns": 5` (CREPITGAS): `bBlindedCounter` is set to at least 5 (each
    exposure refreshes it, it never adds up), `QUOTE_BLINDED` once, no breath loss;
  - `"sleepTurns": 5` (SLEEPGAS): a new soldier counter `bSleepGasCounter`; while it
    runs, the soldier's breath is held at 0 at every turn start, so he stays down;
  - FLAMEGAS: a copy of MUSTARDGAS (damage 15, breath 40) with its own graphics.
  A gas mask protects from all three like from tear and mustard gas (it wears out the
  same way). The AI avoids and flees them like tear/mustard gas. B for sleep: like the
  dart (all breath at once, wakes up when breath returns, no 5-turn counter).
- **E8 - enemies and the new heavy weapons.** A: now, in this branch: heavy weapons
  (`LAW`, `LAUNCHER`, `CANNON`, flamethrower) never enter the main gun pool; the old
  hard-coded givers stay. Later stage (own decision): enemies get a launcher /
  rocket launcher / mortar of their kind by `enemyUseUnlockAtProgress` tiers with
  matching ammunition, and the AI fires them. B: do the later stage now.
- **E9 - `MORTAR_M224`.** A: works like `MORTAR` (follows from E2-A). B: leave it out.
- **E10 - flamethrower.** A: the flame bullet keeps today's flight (range 100, spread
  2), the trail uses `FLAMETHROWER_SHOT.sti`; where it hits a soldier, a structure or
  the ground it detonates `FLAMETHROWER_EXP` (FLAMEGAS cloud, radius from the data)
  instead of bullet damage; one `CLIPFLAME` = 5 shots; heavy weapons trait helps like
  for the LAW. B: also a small blast on impact.

## Stages

0. **Data fixes** (no code): the blocking errors listed under "Data review" below, the
   new explosive calibre `TANK_SHELL_ENEMY`, three explosion animations
   `CREPIT_EXP`, `SLEEP_EXP`, `FLAME_EXP` (graphics from E:\ToBeMerged\Tilecache), and
   the 6 unit tests that check old example values. The new gas types stay disabled
   until stage 5 (temporarily `TEARGAS`/`MUSTARDGAS`) so the game starts.
1. **Underbarrel launchers** (E1): GP-30, FN EGLM.
2. **Launchers by calibre** (E2, E9): MGL-140, HAWK, M224 as single-shot first.
3. **Drums** (E3): `ubMagSize` for launchers, loading, unloading, interface count.
4. **Rocket launchers** (E4, E5): LAW explosion, Javelin, RPG-7, Carl-Gustaf.
5. **Gases** (E7): blinding, sleep, flame gas, the new grenades 4001-4009.
6. **Enemy tanks** (E6).
7. **Flamethrower** (E10).
8. **Enemy heavy weapons by progress** (E8 later stage) - only if decided.

Each stage: build, unit tests, game check by the user, commit after the user's OK.

## Stage 0 - done 2026-12-05

- Code: light radius up to 10 (`LightEffects.cc`, `Lighting.cc/.h`, schema).
- Data: the blocking errors 1-4 and 7 below fixed; `TANK_SHELL_ENEMY` in
  `explosive-calibres.json`; `CREPIT_EXP` (id 9), `SLEEP_EXP` (10), `FLAME_EXP` (11,
  12 frames, damage keyframe 10) in `explosion-animations.json`;
  `TANK_CANNON_ENEMY` pictures `md_new_guns.sti` 1209 / `NEW_GUNS` 1209; the user's
  points above (`FLAMETHROWER_EXP`, enemy use, typos).
- Temporary until stage 5: `CREPITGAS` and `SLEEPGAS` are written as `TEARGAS`,
  `FLAMEGAS` as `MUSTARDGAS` in `explosives.json` (CREPIT/SLEEP/FLAME grenades, their
  GL versions, `FLAMETHROWER_EXP`). Stage 5 puts the real names back.
- Tests: 6 tests take the new example values (grenade candidates and tiers, enemy use
  progress, ready and cannon AP, throw AP 10, reload AP 10 / flamethrower 15).
  333 of 333 pass.
- Assets copied to the game (`E:\JA2_Release1\Data`): the 16 files of
  `E:\ToBeMerged\Tilecache` to `Tilecache` (`SLEPP_GRENADE_CHZE.sti` as
  `SLEEP_GRENADE_CHZE.sti`), `FLAMETHROWER.WAV` to `Sounds\Weapons`.

## Stage 1 - done 2026-12-05

- Code: an underbarrel launcher is any launcher (`IC_LAUNCHER`) of the attachment
  family `UNDER_GLAUNCHER` (`IsUnderbarrelLauncher`, `FindUnderbarrelLauncher`,
  `UnderbarrelLauncherOf` in `Items.cc/.h`). The places that asked for the item
  `UNDER_GLAUNCHER` ask for the family: attaching a grenade, moving and removing the
  launcher, gun stacks, the attached weapon mode, its AP and ready time, the cursor,
  the chance to hit, the flight (`Physics.cc`). The grenade is checked against the
  attached launcher's own calibre (`ValidLaunchable`).
- Data: `GP30_OBUVKA` and `FN_EGLM` have `"attachmentFamily": "UNDER_GLAUNCHER"`,
  `"attachmentLevel": 1` and no longer `bTwoHanded`.
- The family `UNDER_GLAUNCHER` has `"weaponTypes": ["ASRIFLE"]`: every assault rifle
  takes M203, GP-30 and EGLM (user decision 2026-12-05); other weapons only by
  `"attachmentsAllow": ["UNDER_GLAUNCHER"]` or, for the M203, the old flag
  `attachment_UnderGLauncher`; `attachmentsDeny` takes it away from a rifle. One
  level per family: an attached launcher blocks the other two ("already attached").
- Tests: `WeaponsTest.UnderbarrelLaunchers` (helpers, ready time, one launcher per gun,
  every assault rifle), `AttachmentFamilies.originalWeaponsKeepTheirAttachments` counts
  the family weapons. 334 of 334 pass.

## Stage 2 - done 2026-12-05

- Code: `IsGrenadeLauncher()` (a standalone launcher of `40MM_GRENADE`: GLAUNCHER,
  MGL-140, HAWK) and `IsMortar()` (a launcher of `MORTAR_SHELL`: MORTAR, M224) in
  `Items.cc/.h` replace the ids `GLAUNCHER` and `MORTAR` in: room to set up a mortar
  (`Handle_Items.cc`), the mortar animation (`Soldier_Control.cc`), the minimum
  mortar range (`Weapons.cc`), no AP for a new target (`Points.cc`), the AI (firing at
  unseen targets, saving shells, no proximity bonus, room for the mortar), the flight
  start height and angle (`Physics.cc`).
- Range: a launched grenade or shell flies as far as the soldier's own launcher, the
  one in the hand or, in the attached mode, under the barrel (`LauncherOfLaunchable()`
  in `CalcMaxTossRange()`). Before, it took the first launcher of the calibre
  (GLAUNCHER 40 tiles, MORTAR 50): now M224 100, HAWK 35, MGL-140 40, M203 / GP-30 30,
  EGLM 35.
- MGL-140 and HAWK still hold one grenade; their drums are stage 3.
- Enemy equipment still gives GLAUNCHER / MORTAR by id (stage 8).
- Tests: `WeaponsTest.LaunchersByCalibre`. 335 of 335 pass.

## Stage 3 - done 2026-12-05

- Data: `"ubMagSize"` of a `LAUNCHER` is its drum (missing, 0 or 1 = one grenade, as
  before): `MILKOR_MGL140` 6, `HAWK_MM1` 12 (schema text).
- The drum keeps the loaded kind as the launcher's grenade attachment and the count in
  its `ubGunShotsLeft` (launchers never stack, so the bytes are free):
  `LauncherDrumSize()`, `LaunchablesInLauncher()` in `Items.cc/.h`.
- Loading (`LoadLauncherDrum()`, from `AttachObject()`: dropping grenades on the
  launcher or in its description box, the reload key): as many as fit; one kind at a
  time, another kind is refused with "can't use X and Y together" until the drum is
  unloaded; in combat every grenade costs the launcher's reload AP (10), so a turn
  loads as many as the AP pay for. The reload key looks for the kind in the drum.
- Firing takes one grenade (`DeductAmmo()`), the last one empties the drum.
- Unloading: taking the grenade out of the description box gives all of them in one
  stack. They share one condition, the first grenade's.
- The inventory slot shows the number of grenades in the drum.
- AI: a drum with grenades needs no loading (`LoadWeaponIfNeeded()`); enemies get no
  drum launchers before stage 8.
- Tests: `WeaponsTest.LauncherDrums`. 336 of 336 pass.

## Stage 4 - done 2026-12-05

- A rocket launcher is any weapon of type `LAW` (`IsRocketLauncher()`, the ~40 checks of
  the id `ROCKET_LAUNCHER` and `EXPLOSIVE_GUN` use it: animations, AP, chance to hit,
  interface, shops, AI).
- Single use (E5-A): new `weapons.json` fields `"impactExplosive"` (the rocket explodes
  as it, default `C1`) and `"discardedItem"` (what the launcher becomes after the shot;
  `ROCKET_LAUNCHER` without it: `DISCARDED_LAW`). Data: LAW `ROCKET_LAUNCHER_EXP` +
  `DISCARDED_LAW`, Javelin `JAVELIN_EXP` + `DISCARDED_JAVELIN`. Also the misfire
  explosion. `ResolveRocketItems()` checks the names when the game loads.
- Reloadable (E4-A): a `LAW` with an explosive `"calibre"`: new
  `explosive-calibres.json` entries `RPG7_WARHEAD` and `CARLGUSTAF_84MM`; RPG-7 and the
  warhead `RPG7_WARHEAD`, Carl-Gustaf and `CARLGUSTAF_M3_WARHEAD` have them. A warhead
  is loaded like a grenade into a launcher (dropped on it, the description box, the
  reload key: one, the reload AP), the shot fires it, the launcher stays, empty. An
  empty one says "out of ammo".
- The rocket's bullet carries its explosive (`BULLET::usExplosive`, set when it is
  fired), so the warhead that left the launcher explodes where it hits a soldier, a
  structure or the ground.
- Enemies don't get the rocket warheads and mortar shells as bombs any more (launcher
  ammunition is no bomb).
- Tests: `WeaponsTest.RocketLaunchers`. 337 of 337 pass.

## Stage 5 - done 2026-12-05

- `SmokeEffectID` gains `CREPITGAS`, `SLEEPGAS`, `FLAMEGAS`; `smoke-effects.json` has
  them in this fixed order (checked when loading, schema 7 entries). Graphics:
  `tilecache/<name>_gas.sti` (cloud), `_end.sti` (dissipating), `_chze.sti` (static).
- The map's `ubExtFlags` are `UINT16`: new bits `MAPELEMENT_EXT_CREPITGAS` 0x100,
  `SLEEPGAS` 0x200, `FLAMEGAS` 0x400; `MAPELEMENT_EXT_HARMFUL_GAS` = tear, mustard and
  the three new ones. Soldier flags `HIT_BY_CREPITGAS/SLEEPGAS/FLAMEGAS`
  (`HitByGasFlag()`).
- New optional `smoke-effects.json` fields:
  - `"blindTurns": 5` (CREPITGAS): `bBlindedCounter` is set to at least 5 (never adds
    up), `QUOTE_BLINDED` when it starts, no breath loss;
  - `"sleepTurns": 5` (SLEEPGAS): all breath at once and the soldier collapses; the
    sleep dart's counter `bSleepDrugCounter` is set to at least 5, which keeps a
    collapsed soldier down without AP and stops him getting up until it runs out.
    (The plan named a new counter `bSleepGasCounter`; the existing one does exactly
    this, so no new soldier field and no save layout change.)
  - FLAMEGAS: like mustard gas (damage 15, breath 40), its own graphics.
- A working gas mask (at least 70%) keeps blinding and sleep out; a leaking one doesn't.
- The AI avoids all harmful gases (`InGas()`) and doesn't throw a gas grenade into a
  harmful gas.
- Data: the grenades and `FLAMETHROWER_EXP` use their real gases again (stage 0 had
  them as TEARGAS / MUSTARDGAS).

## Stage 6 - done 2026-12-05

- A tank cannon is any weapon of type `CANNON` (`IsTankCannon()` in `Item_Types.h`,
  also in `EXPLOSIVE_GUN`), in place of the id `TANK_CANNON`: shot animation, recoil,
  hand regions of the tank panel, ammo count display, loading, ammo check and
  deduction, bullet flag, tank penalties to hit, AI (out-of-ammo check, cannon slot
  `FindTankCannon()`).
- The explosion is the shell the cannon fires, found by calibre (`CannonShell()`):
  `TANK_CANNON` - `TANK_SHELL`, `TANK_CANNON_ENEMY` - `TANK_SHELL_ENEMY`; used where the
  round hits a soldier and a structure, and for the shells of the player's tank in its
  cargo.
- `EquipTank()` gives every created tank (enemy, militia) `TANK_CANNON_ENEMY` and a
  stack of `TANK_SHELL_ENEMY`; the player's tank keeps `TANK_CANNON` / `TANK_SHELL`
  (`EquipPlayerTank()`). Enemy shells stay endless as before.
- No data change.

## Stage 7 - done 2026-12-05

- A flame gun is a gun of the calibre `AMMOFLAME` (`IsFlameGun()`), in place of the id
  `FLAMETHROWER`; its bullet keeps the flame flag and flight (range 100, falls after
  its range).
- `weapons.json` `"impactExplosive"` is allowed on a flame gun too (still not
  `"discardedItem"`; any other weapon with it is a loading error): `FLAMETHROWER` has
  `FLAMETHROWER_EXP`. The bullet carries it (`BULLET::usExplosive`, `FlameExplosive()`);
  where the flame hits a soldier, stops on a structure or lands on the ground it
  explodes as it (the FLAMEGAS cloud of `FLAMETHROWER_EXP`), no bullet damage. A flame
  gun without the field keeps bullet damage.
- `CLIPFLAME` has `AMMO_FLAME` (was `AMMO_BUCKSHOT`, which fired 9 pellets, each its own
  flame): one flame per shot, 5 shots. Because of that the flamethrower spread table
  (spread 2) is not used any more: one flame, no pellets.
- The trail is `tilecache/flamethrower_shot.sti`; the shot sound
  `sounds/weapons/flamethrower.wav`.
- Chance to hit: like the LAW (dexterity, marksmanship, wisdom, level; heavy weapons
  trait bonus).

## Stage 8 plan - enemy heavy weapons by progress (2026-12-05, H1-H8 all A)

### What the code does today

- **The roll.** `ChooseWeaponForSoldierCreateStruct()` (Inventory_Choosing.cc): a
  regular or elite soldier with a great equipment rating gets a "special weapon" in
  1 of 5 cases. The roll picks a kind: grenade launcher (regular: level 3+), LAW
  (regular: level 4+) or mortar (level 5+ for regulars, at most one per team, not
  underground). Elite militia share the elite branch.
- **The items are fixed ids.** `GLAUNCHER`, `ROCKET_LAUNCHER`, `MORTAR` (around line
  990). The new launchers (MGL-140, HAWK, M224), RPG-7, Carl-Gustaf and Javelin never
  reach an enemy.
- **Ammunition.** The launcher's grenades and the mortar's shells already come by
  calibre and `enemyUseUnlockAtProgress` tiers (`EnemyGrenadeCandidates()`,
  `ValidLaunchable()`), so 40mm gas, flare and flame grenades already work. A LAW gets
  nothing more: it is its own single shot.
- **Main gun pool.** `SelectEnemyGunByProgress()` takes every `IC_GUN` with
  `enemyUseUnlockAtProgress`. The rocket launchers (type LAW, `IC_GUN`) and the
  flamethrower have no such value, so they stay out. The `IC_LAUNCHER` items have 80
  but are never in this pool.
- **Elite Heavy.**
  - `EquipEliteHeavyEnemy()` gives a mortar with 3 shells or 3 LAWs.
  - The Elite Heavy militia gets a mortar or LAWs, as many as its weight limit allows.
  - The D15 test kit (`GiveEnemyOnlyHeavyWeapon()`) gives LAWs or a mortar.

  All of these use fixed ids.
- **The AI.**
  - `CheckIfTossPossible()` takes any `IC_LAUNCHER` (so every launcher by calibre
    already works).
  - For rocket launchers it asks only `FindObj(ROCKET_LAUNCHER)`, so an RPG-7,
    Carl-Gustaf or Javelin is never fired.
  - `LoadWeaponIfNeeded()` loads a launcher or a reloadable rocket launcher with a
    matching round from the pockets, without AP. A drum counts as loaded while it has
    grenades.
- **Underbarrel launchers.** Enemy attachments are taken only from `IC_MISC`, so an
  enemy never gets M203, GP-30 or EGLM.

### Decisions

- **H1 - which weapon of the rolled kind.**
  - A: the kind stays from the old roll; the weapon is picked among all weapons of
    that kind by `enemyUseUnlockAtProgress` tiers (`PickEnemyItemByProgress()`, like
    guns and grenades):
    - grenade launcher = `IsGrenadeLauncher()`: GLAUNCHER, MGL-140, HAWK;
    - rocket launcher = `IsRocketLauncher()`: LAW, RPG-7, Carl-Gustaf, Javelin;
    - mortar = `IsMortar()`: MORTAR, M224.

    The rocket launchers get `enemyUseUnlockAtProgress` (proposal: `ROCKET_LAUNCHER`
    50, `RPG7` 60, `CARLGUSTAF_M3` 75, `JAVELIN` 90; the user tunes them). The
    launchers keep their 80 or get their own values. Below the lowest tier of a kind
    the soldier gets nothing of that kind.
  - B: fixed ids as today, only the data changes.
- **H2 - how often.**
  - A: the old roll unchanged (rating, 20%, experience level, one mortar per team).
  - B: a new `game.json` table of chances per kind and soldier class.
- **H3 - ammunition.**
  - A:
    - grenade launcher: the grenades as today; a drum launcher gets its drum filled
      with one kind (by tiers) and the rest of the grenades in the pockets;
    - reloadable rocket launcher (RPG-7, Carl-Gustaf): one warhead loaded and 1-2 in
      the pockets, by calibre and tiers;
    - single-use one (LAW, Javelin): one shot, nothing more;
    - mortar: shells as today.
  - B: like A, but the single-use ones also get 1-2 more launchers of the same kind,
    as the Elite Heavy gets LAWs.
- **H4 - underbarrel launchers.**
  - A: not in this stage (enemies keep their gun without one).
  - B: when the roll gives "grenade launcher" and the soldier's gun takes the family
    `UNDER_GLAUNCHER`, one of M203/GP-30/EGLM (by tiers) is attached instead of a
    standalone launcher, with the same grenades.
- **H5 - Elite Heavy and the D15 kit.**
  - A: the rocket launcher and the mortar are picked by tiers (H1-A) and loaded or
    given ammunition by H3. The Elite Heavy keeps "3 rocket launchers" for single-use
    ones; a reloadable one gets 1 loaded + 2 warheads.
  - B: they keep `ROCKET_LAUNCHER` and `MORTAR`.
- **H6 - the AI fires every rocket launcher.**
  - A: `CheckIfTossPossible()` takes any rocket launcher that is loaded
    (`RocketLauncherLoaded()`) or that `LoadWeaponIfNeeded()` can load. An empty
    single-use one (discarded) is never chosen.
  - B: no other choice really (without it the new ones are dead weight); listed for
    completeness.
- **H7 - the flamethrower for enemies.**
  - A: none (it stays a drop/shop item, `enemyUse` missing).
  - B: a fourth kind in the special weapon roll for elites from a progress value,
    with 2-3 `CLIPFLAME`, fired like a gun.
- **H8 - drops.**
  - A: unchanged: a heavy weapon is droppable by the usual rules
    (`MakeOneItemOfClassDroppable`, `enemyDropUnlockAtProgress`). Loaded warheads and
    drum grenades drop with it.
  - B: heavy weapons never drop.

### Decided

The user's answer (2026-12-05): H1-H8 all A.

### Work (with all A)

1. Data: `enemyUseUnlockAtProgress` for the four rocket launchers (H1). The schema
   needs no change.
2. Inventory_Choosing: pick the weapon of the rolled kind by tiers (H1), ammunition
   by H3, drum filling, warhead loading; Elite Heavy enemy/militia and the D15 kit by
   H5.
3. AI: `CheckIfTossPossible()` by `IsRocketLauncher()` (H6).
4. Unit tests: candidates per kind and tier, drum and warhead loading of a created
   soldier, Elite Heavy with a reloadable launcher, the AI's choice.

## Stage 8 - done 2026-12-05

- `HeavyWeaponKind` (grenade launcher, rocket launcher, mortar),
  `EnemyHeavyWeaponCandidates()`, `PickEnemyHeavyWeapon()` and `HeavyWeaponAmmo()`
  (Inventory_Choosing). The special weapon roll stays as it was (H2). The weapon of the
  rolled kind comes by tiers (H1); below the kind's lowest tier the soldier gets none.
  A missing launcher turns its grenades into hand grenades; a missing mortar means no
  shells.
- The grenades come by the actual launcher's calibre. A drum launcher (MGL-140, HAWK)
  is filled from the biggest grenade stack, one kind. A reloadable rocket launcher is
  loaded with a warhead by tiers, and gets 1-2 more in the pockets; a single-use one
  has its one shot (H3).
- Elite Heavy enemy and militia, and the D15 test kit (H5): the rocket launcher or the
  mortar by tiers, the lowest one below them. The ammunition by `HeavyWeaponAmmo()`:
  more single-use launchers, or warheads (one loaded), or shells.
- The main gun pool leaves out rocket launchers, tank cannons and flame guns
  (`InEnemyGunPool()`).
- Data: `enemyUseUnlockAtProgress` for `ROCKET_LAUNCHER` 50, `RPG7` 60,
  `CARLGUSTAF_M3` 75, `JAVELIN` 90 (the user tunes them). The launchers keep their 80,
  so before progress 80 (soldier's P) no grenade launcher or mortar is rolled any more
  (the old code always gave `GLAUNCHER` / `MORTAR`).
- AI (H6): `CheckIfTossPossible()` takes any rocket launcher that is loaded, or a
  reloadable one with a warhead in the pockets. An empty one is loaded as the AI
  considers it (`LoadWeaponIfNeeded()`, no AP, as before the shot).
- H4, H7, H8 A: no underbarrel launchers or flamethrowers for enemies; drops unchanged.

## Data review (2026-12-05)

Checked on a copy in `_bin` with the blocking errors fixed: 327 of 333 tests pass, the
6 failures only expect old example values. The copies in `E:\Release1\externalized`
are identical to the repo.

Blocking (the game does not start):
1. `items.json` `DISCARDED_JAVELIN`, `explosives.json` `ROCKET_LAUNCHER_EXP`,
   `JAVELIN_EXP`: `"enemyUseUnlockAtProgress": "blocked"` - only the drop and shop
   fields take `"blocked"`; for enemy use leave the field out (= never).
2. `RPG7_WARHEAD`, `CARLGUSTAF_M3_WARHEAD`: the three progress fields are text `"80"`,
   must be the number 80.
3. `GL_FLARE_GRENADE`: light radius 10, the maximum is 6.
4. `item-texts-eng.json`: comma missing after the 3085 entry, comma after the last
   entry.
5. Explosive calibre `TANK_SHELL_ENEMY` unknown (stage 0 adds it).
6. Gas types `CREPITGAS`, `SLEEPGAS`, `FLAMEGAS` and animations `CREPIT_EXP`,
   `SLEEP_EXP`, `FLAME_EXP` unknown (stages 0 and 5).
7. `JAVELIN`, `MORTAR_M224`, `MILKOR_MGL140`: small picture path
   `interface/md_new_guns.png` - the file is `md_new_guns.sti`.

To check:
- `TANK_CANNON_ENEMY`: small picture `mdguns.sti` 209 and ground tile `NEW_GUNS` 209,
  the other new heavy weapons use 1201-1208 of the new files; 1209 intended?
- `FLAMETHROWER_EXP` is a thrown grenade (cursor TOSS) with enemy/shop progress 80 and
  price 50: enemies would throw it and shops sell it. The other `*_EXP` items are
  blocked and not buyable.
- `CARLGUSTAF_M3_WARHEAD` `shortName` ends with a space; `DISCARDED_JAVELIN` `name`
  "Discarded Jeavelin"; no texts for `ROCKET_LAUNCHER_EXP`, `JAVELIN_EXP`,
  `TANK_SHELL_ENEMY`, `FLAMETHROWER_EXP`.
- `TANK_SHELL` weighs 300 (30 kg) - also the player tank's shells.
- The new grenades 4001-4009 and the warheads are not at Bobby Ray.

## Assets needed

All delivered by the user (2026-12-05) and copied in stage 0: explosion, gas, end and
static (`*_CHZE`) pictures for the three gases and the flamethrower, and
`sounds/weapons/flamethrower.wav` (stage 7 sets it as the flamethrower's `sound`).
`FLAMETHROWER_GAS.sti` and `FLAMETHROWER_SHOT.sti` are the same size and look like
copies, and `FLAME_GRENADE_EXP` has 12 frames (the others 20).
