# Vehicle crew experience plan

Status: **COMPLETE 2026-12-15**: D1-D8 all A; stages 1-2 checked in the game by the user. Branch `Additional_Animations`.

## 1. The request

When a player's tank or turret Hummer kills an enemy, only its Gunner gets anything. The user
wants the rest of the crew to earn experience from the vehicle's kills too: in a tank the
Commander, the Driver and the Loader, in a turret Hummer its Driver.

## 2. How it works now

`ShooterFor` (`Vehicles.cc`) turns an armed player vehicle (`IsPlayerArmedVehicle`: the four
tanks, both turret Hummers) into its Gunner wherever the game credits an attack:

| Credit | Amount | Who gets it | Code |
|---|---|---|---|
| Marksmanship for a shot | +3 a shot, +3 a hit, more for a hard target, by the target | Gunner | `Weapons.cc`, `UseGun` |
| Experience for a kill | 10 x the victim's level | Gunner | `Overhead.cc`, `HandleNPCTeamMemberDeath` |
| Experience for an assist | 5 x the victim's level | Gunner (if he hit it earlier) | `Overhead.cc` |
| Kill and assist counters | +1 | Gunner's profile | `Soldier_Ani.cc` |
| Shots fired / hit counters | +1 | Gunner's profile | `LOS.cc` |

The amounts are chances (`StatChange`), not points: each chance may raise the stat's
subpoints. `StatChange` already skips anyone below CONSCIOUSNESS, vehicles and robots.

Nobody else aboard gets anything, though without a Commander and a Driver the tank cannot
move, and the cannon is the crew's work. Without a Gunner the credit goes to the vehicle
itself and is lost (`StatChange` skips vehicles); a vehicle without a Gunner does not fire.

## 3. The proposal

The Gunner keeps all he gets now. On a kill or an assist by the vehicle, every other able
crew member aboard at that moment gets a share of its experience, and some roles also get a
small chance at their role's stat.

## 4. Decisions

**D1. Who shares the kill and assist experience**
- **A (recommended)**: every other crew member aboard (tank: Commander, Driver, Loader;
  turret Hummer: Driver), conscious, in the vehicle when the enemy dies.
- B: only the Commander (tanks) and the Driver (Hummers).
- C: the whole crew including the Gunner splits the Gunner's experience (the Gunner gets
  less than now).

**D2. The share's size**
- **A (recommended)**: half of the Gunner's: a kill 5 x the victim's level, an assist 2 x
  (rounded down from 2.5), each crew member in full (not divided between them).
- B: the same as the Gunner (10 x / 5 x).
- C: a quarter (2 x / 1 x).

**D3. Role stats beside experience (chances on the vehicle's kill)**
- **A (recommended)**: Commander +Leadership (2 x the victim's level), Loader +Strength
  (2 x, tanks only, the cannon's shells), Driver nothing extra (driving skill is a separate
  topic, section 6).
- B: none, experience only.

**D4. The kill counters (profile kills / assists)**
- **A (recommended)**: unchanged, only the Gunner counts the kill; the crew get no counter.
- B: every crew member counts an assist.

**D5. The Marksmanship per shot**
- **A (recommended)**: the Gunner only, as now (the crew do not shoot).
- B: the Commander gets a quarter (he spots the targets).

**D6. Which kills count**
- **A (recommended)**: every kill credited to the vehicle (`attacker` is the vehicle): its
  cannon, its machine guns, the cannon's blast; also when the vehicle's Gunner is down and
  the credit falls to the vehicle (then the crew still get their share).
- B: only kills of the cannon / the turret machine gun.

**D7. Auto-resolve**
- **A (recommended)**: tactical only; auto-resolve credits vehicles as it does now.
- B: auto-resolve too.

**D8. Switch**
- **A (recommended)**: game.json `"vehicle_crew_experience": { "kill_share": 50,
  "role_stats": true }` (kill_share in percent of the Gunner's, 0 = off).
- B: no switch.

## 5. Stages (if all A)

1. game.json `vehicle_crew_experience`; `CreditVehicleCrew(vehicle, victim, kill)` in
   `Vehicles.cc`, called in `HandleNPCTeamMemberDeath` beside the killer's and the
   assister's experience when the attacker is an armed player vehicle: the share of
   experience for every other able crew member (D1, D2, D6). Test: a tank kill raises the
   Commander's, Driver's and Loader's experience subpoints; a Hummer kill the Driver's.
2. Role stats (D3): the Commander's Leadership, the Loader's Strength on the same kill.
3. Docs: `docs/vehicles-current-implementation.md` section on the crew's experience, plan
   complete.

## 6. Outside this plan

The Driver's own skill from driving (Agility or Dexterity for tiles driven in combat) would
be a separate small plan if wanted.

Progress: stage 1 (game.json vehicle_crew_experience, CreditVehicleCrew on the vehicle's kills and
assists) c7f9776a6 pushed, checked in the game. Stage 2 (role_stats: on a tank's kill the
Commander gets 2 x the victim's level chances of Leadership, the Loader of Strength; none on an
assist) 302bb133c pushed, checked in the game (2026-12-15). Stage 3 (docs:
`docs/vehicles-current-implementation.md` section 18) done 2026-12-15 - plan COMPLETE.
