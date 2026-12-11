# Player's tank: switch back to the classic graphics (plan)

> Since docs/four-tanks-plan.md stage 2 (2026-12-11) game.json `tank_layers`
> is gone: each tank's vehicles.json `"tank"` block says `"graphics":
> "layers"` or `"classic"`. Below, `tank_layers` true/false means that.

Status: decisions C1-C4 all A (2026-12-09); stage 1 implemented, waiting for the
game check. Branch: Additional_Animations.

## Goal

Until the final 3D art exists (32 hull directions, 32 turret directions, 32
cannon flash directions, the Hummer's 32 turret directions), the player's tank
can be shown with the original one-piece graphics again, as it was after
`docs/tank-rotating-hull-plan.md` stage 1 (886cd9f28): the turret turns in the
picture (`TNK2_ROT.STI`, 32 frames), the hull stays as it is, a cannon shot
plays the shot animation (`TNK2_SHT.STI`, 8 directions). A game.json switch
chooses between this classic system and the layered system
(`docs/tank-hull-and-turret-layers-plan.md`) without code changes.

## Facts (analysis 2026-12-09)

- The player's tank is body `TANK_PLAYER` (profile `PROF_TANK`,
  `mercs-profile-info.json`), surfaces `TANKPL_READY` (`tnk3_rot.sti`, the
  hull), `TANKPL_TURRET` (`tnk3_tur`), `TANKPL_SHOOT` (`tnk2_sht.sti`),
  `TANKPL_DIE` (`tk2_wrek.sti`); structure `TNK3_ROT.JSD` (a footprint that
  turns with the hull).
- Before the rotating hull (stage 1, 886cd9f28) the same body used the
  `TANK_NE` files: `tnk2_rot.sti`, `tnk2_sht.sti`, `TNK2_ROT.JSD` (one fixed
  footprint). The enemy's tanks still use the original files: `TANK_NW`
  (`tank_rot.sti`, `tank_sht.sti`, `TNK_SHT.JSD`), `TANK_NE` (`tnk2_*`).
- Everything of the layered system is switched on by one test:
  `HasTankTurret()` (`ubBodyType == TANK_PLAYER`) and through it
  `HasVehicleTurret()`: the turret layer and its own direction, the L key,
  turning before a shot, the turret flash, the recoil offset, bullets from the
  turret's muzzle. Without a turret the older paths are still in the code: the
  cannon's shot animation with its recoil codes 412/413, the machine gun
  firing with the tank standing (`IsPlayerTank`), the hull turning to the
  target.
- `game.json` is read before `InitAnimationSystem()` (it already reads
  `weapon_class_animations`), so the surface files and the structure file can
  be chosen there, at the game's start.

## Design

- game.json: `"tank_layers": false` (C3). `true` = the layered system as
  today; `false` = the classic graphics.
- `InitAnimationSystem()`: with the switch off, `TANKPL_READY` uses the
  classic rotation file and `TANK_PLAYER`'s structure the classic JSD (C1);
  `TANKPL_TURRET` is not loaded.
- `HasTankTurret()` also asks the switch, so every layered rule goes off with
  it; nothing else changes (crew roles, machine gun, cannon firing, driving,
  ammunition, the Armament box work the same).
- The switch is read at the start: changing it needs a restart, not a new
  game (the body stays `TANK_PLAYER`). No save format change.
- Docs: this plan, game.json schema, `docs/tank-hull-and-turret-layers-plan.md`
  note.

## Decisions (all A, 2026-12-09)

- **C1** the classic files:
  - A (recommended): `TANK_NE`'s, `tnk2_rot.sti` + `tnk2_sht.sti` +
    `TNK2_ROT.JSD`, as the player's tank had them before;
  - B: `TANK_NW`'s, `tank_rot.sti` + `tank_sht.sti` + `TNK_SHT.JSD`;
  - C: a choice in game.json (`"tank_classic_set": "TANK_NE" / "TANK_NW"`).
- **C2** the Hummer's roof turret:
  - A (recommended): its own switch, `"hummer_turret": true/false`; off = the
    original unarmed Hummer, its Gunner seat a passenger seat;
  - B: the same `tank_layers` switch turns it off too;
  - C: the Hummer keeps its turret always.
- **C3** the default value in game.json:
  - A (recommended): `false` (the classic graphics) until the final art is in
    the game, then `true`;
  - B: `true`.
- **C4** the cannon shot with the classic graphics:
  - A (recommended): as before the layers, `TNK2_SHT` shot animation, the tank
    first turns to the target (its picture's turret turns), its recoil codes;
  - B: no shot animation, the tank stays as it stands (like the machine gun).

## Stages

1. Switch, file choice at the start, `HasTankTurret()` (and C2); build + unit
   tests; game check: driving, turning, firing cannon and machine gun in both
   settings.
2. Docs and schema.

## Implementation (stage 1)

- `GamePolicy`: `tank_layers` (default `false`), `hummer_turret` (default
  `true`); `game.json` and its schema describe both.
- `InitAnimationSystem()`: with `tank_layers` false `TANKPL_READY` takes
  `TANKNE_READY`'s file (`tnk2_rot.sti`) and `TANK_PLAYER` takes `TANK_NE`'s
  structure files (`TNK2_ROT.JSD`).
- `HasTankTurret()` asks `tank_layers`; `HasVehicleTurret()` asks
  `hummer_turret` for the Hummer; `VehicleTurretSurface()` and the turret's
  loading with its hull ask the switch of their hull (`TurretLayerOn()`), so a
  switched-off turret is neither loaded nor drawn.
- Everything else follows from these: without the turret the tank turns to its
  target and plays the `TNK2_SHT` shot as before the layers (C4 A); the Hummer
  without its turret is not an armed vehicle, so it has no Gunner seat and no
  gun (C2 A).

## Status 2026-12-10

`"tank_layers": true` in game.json (user): the layered tank now has its art,
the hull and the turret rendered in Blender (docs/blender-render-settings.md,
section 8).
