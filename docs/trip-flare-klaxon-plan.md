# Trip flare and trip klaxon: plan

Status: **COMPLETE, checked in the game** (2026-12-05), branch `Explosives`. Decisions D1-D5: all A (the user, 2026-12-05).
Related: `docs/explosives-plan.md`.

## 1. Goal

`TRIP_FLARE` and `TRIP_KLAXON` work as trip alarms for the player. A merc plants one; when
an enemy steps on it, the player learns of it. The trip items of the maps (placed in the
editor, the enemy's alarms) keep working as before.

## 2. Now

- Both are explosives of class `BOMB`, `"isPressureTriggered": true`, cursor `BOMB`. A merc
  plants one like a mine; it is armed at once (`ArmBomb()`, `BOMB_PRESSURE`).
  `ubBombOwner` > 1 marks a bomb planted by a soldier; the map items have 0 or 1.
- An enemy (or a creature) that steps on it sets it off (`SetOffBombsInGridNo()`). Mercs
  and militia ignore the player's bombs.
- The effect (`HandleExplosionQueue()`, `Explosion_Control.cc`), for an explosive without
  blast, stun or smoke:
  - noise (`TRIP_KLAXON`, `"noise": 50`): the sound `KLAXON_ALARM` and
    `CallAvailableEnemiesTo()`: **every enemy team is called to the spot**;
  - light (`TRIP_FLARE`, `"lightEffect"` radius 5, 5 turns): `NewLightEffect()`, the item
    is taken away.

### Defects

| No. | Defect |
|---|---|
| F1 | The player's klaxon calls the enemies to the spot (the logic of an enemy alarm from the original game); the player gets no message. |
| F2 | After a flare goes off, the blue flag of the player's mine and the "mine here" map flags stay; the AI keeps avoiding the tile. |
| F3 | The klaxon stays on the ground, armed, with its flags: it rings again at every step on the tile. |
| F4 | Neither tells the player anything; in daylight a flare does nothing visible. |
| F5 | The klaxon makes no noise through `MakeNoise()`: mercs who could hear it get no "heard a noise" message. |

## 3. Change

- **The player's trip items** (`ubBombOwner` > 1, planted by a merc):
  - a message: "<item> set off!" (new strings, all languages; English text in the other
    files until translated);
  - the klaxon makes a real noise (`MakeNoise()`, its `"noise"` volume, so mercs in
    earshot hear it, as any noise) instead of calling the enemies (D1);
  - the tile is cleaned up like after a mine (blue flag, map flags) when the item goes
    away (F2, F3).
- **The trip items of the maps** (`ubBombOwner` 0 or 1): as now (the klaxon calls the
  enemies), but the flare's tile is also cleaned up (F2).
- No data change except the new strings. No savegame change.

## 4. Decisions

| No. | Question | Options |
|---|---|---|
| D1 | The player's klaxon and the enemies | **A: a real noise (`MakeNoise()`): enemies within its volume hear it like any loud noise, the rest are not called**; B: no effect on enemies at all; C: as now, all enemies are called |
| D2 | The klaxon after it rings | **A: one use, taken away like the flare**; B: stays armed, rings at most once per turn |
| D3 | Showing the enemy who set it off | **A: the existing "heard" locator of the noise (the mercs who hear it see where); the flare lights the tile at night as now**; B: also make that enemy visible to the player for one turn (new code in the sight lists) |
| D4 | The message | **A: one line in the message log, "Trip klaxon set off!" / "Trip flare set off!"**; B: no message |
| D5 | The flare in daylight | **A: only the message (D4) and the light as now**; B: the flare also makes a small noise (like a hissing flare) so mercs nearby hear it |

## 5. Stages

1. The tile clean-up (F2, F3 by D2), the player's klaxon by D1, the message (D4), D3/D5 as
   decided; unit tests where the logic allows (owner rule, clean-up).
2. Check in the game; status here.

## 6. Tests

Unit tests: the effect chosen for a player's and a map's trip item (a helper deciding
"player's alarm" by `ubBombOwner`), and the clean-up of the flags.

In the game:

1. Plant a klaxon and a flare; an enemy steps on them: the message, the sound, the noise
   locator (D3), the flare's light at night.
2. The enemies far away are not drawn to the klaxon (D1 A).
3. After it went off: no blue flag left, the AI walks over the tile; the klaxon is gone
   (D2 A).
4. A map with the enemy's trip items (if any): as before.
