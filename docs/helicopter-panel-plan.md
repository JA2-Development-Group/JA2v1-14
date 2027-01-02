# The helicopters' own tactical panel, from Skyrider's (analysis and plan, 2026-12-26)

Asked by the user: the AH-64D Apache gets a panel of its own on the **tactical** screen, built from what Skyrider's helicopter
already has, with a new block for its weapons and fuel, eight big slots, landing among enemies for $0 and no free fuel. It has to
serve every later helicopter. Graphic: `Interface/APACHE_TACTICAL_INV_1920x1080.png` (1920x284).

**Decided by the user (2026-12-26): P1 to P6 all A.** The weapons' and fuel's block is called **SYSTEMS**, and the fourth box from
the left becomes **VEHICLE DETAILS**: Specifications, as on the tank's panel, and Who Can Repair, which takes the place of
MAINTENANCE. **Stages 1 to 3 are written** (sections 5, 7 and 8). Changed by the user the same day: with "Allow landing in enemy sectors" off it
flies there, does **not** land and the Pilot refuses, as Skyrider does (section 6). That replaces the "off" of P1 A.

## 1. What can be used

**The panel: nearly everything.** Measured on the graphic, in panel coordinates:

| Block | Same as | Moved by |
|---|---|---|
| UPGRADES (262,97, three boxes 130x52) | the tank's | 0 |
| SYSTEMS: weapon fields 453,136 and 453,198; fuel fields 652,136 and 652,198 | the tank's Armament and Fuel boxes | 0; new is the common title bar 437,66 300x25 |
| FLIGHT OPERATIONS, both boxes and the check box | Skyrider's | 304 to the right |
| VEHICLE DETAILS, bar 1240,66 381x25: Specifications | the tank's | 487 to the right |
| VEHICLE DETAILS: Who Can Repair and Waldo's check box | Skyrider's MAINTENANCE | 517 to the right, 2 up |
| 8 big slots, x 1648 and 1781, rows 52 + 55 i | big pockets 1-8, which the Apache has already | new places |

`DrawHeliInventoryTexts()` moves its blocks by a shift already (for the map), so the same function draws both machines. Weapons,
their switch, missiles, cans and cargo work today on the tank's panel, which the Apache borrows; only their places change.
Preview with the game's fonts: `tools/interface_preview/layouts/apache_tactical_inv_1920x1080.json`; every text fits.

**The rules: they are tied to Skyrider's one machine** (`iHelicopterVehicleId`, `GetHelicopterSoldier()`, his money and speech).
They have to be made to take a vehicle:

| Function | Skyrider today | The Apache today |
|---|---|---|
| Upgrades | three labels, **nothing behind them** | the same |
| Landing among enemies | check box; "Map Edges" $1,000 or "Anywhere" $2,500; passengers on a rope; 25 % risk of -10 condition | always arrives hovering at the edge, no choice, no risk |
| SAM sites | he may cross enemy airspace; a hit costs 25 | never plans through it (S1 A), so never hit |
| Condition | below 50 no flight, 25-49 forced return, below 25 crash | flies at any condition, falls at 0 |
| Waldo in Drassen | 3 points an hour for $200 | not for it |
| Mercenaries | mechanics, landed only | mechanics; **also while it hovers**, to be corrected |
| Free fuel | he uses none | Drassen and Estoni (S7 A) |

## 2. Follows from the request, without a question

- **Free fuel goes, in Drassen and in Estoni** (S7 changes from A to B). Gas cans only: a full can is 5000 of the tank's 10000,
  about 8 sectors at 600. Cans left in the fuel fields top the tank up on the ground before a flight between sectors, so that a
  flight is not refused with full cans aboard.
- **$0 for both places.** Prices become data of the machine, default 0; Skyrider keeps his. The Apache can't be bought in the
  game yet: it stands in A9 by a testing switch. Whoever has it, has it as his own.
- **Universal:** which graphic a helicopter shows is a key in vehicles.json; the panel's weapon fields follow
  `"gunItem"` and `"rockets"`. The check boxes are saved for each machine on its own.
- **Skyrider's panel, prices and speech stay as they are.**
- **The strategic screen** keeps the panel of today for the Apache; the same slots are there.
- **Screens narrower than 1920** keep today's panel too: the graphic does not fit there.
- The panel is 1920 wide, the others 1366: its mouse area and the ground it covers must follow the machine shown.
- S1 A stays: no planned way through enemy airspace.

## 3. Decisions

| | Question | Recommended | Others |
|---|---|---|---|
| **P1** | check box "Allow landing in enemy sectors" | A: on: it goes in, with the choice of the place; off: it does not enter a sector with enemies, it stops in the last sector without them, message. On in a new game | B: off: goes in as today, at the edge, without the choice |
| **P2** | "Anywhere" | A: the place is chosen on the paused map with Skyrider's circle; the Apache appears **hovering** above it, the player lands it | B: it lands there by itself at once; only free, level, dry places can be chosen |
| **P3** | risk of damage on landing among enemies | A: as Skyrider's, 25 % for -10, never below 1 | B: none: enemies really shoot at the Apache, Skyrider's is not shot at |
| **P4** | condition (Flight Status) | A: below 50 no take-off and no flight between sectors, one in the air may still land; a site that starts to work during a flight shoots once with Skyrider's chance: 25 points, then below 50 it lands at once, below 25 it crashes with its crew | B: only the limit of 50; no shot, the panel leaves the lines on SAM, return and crash out |
| **P5** | Waldo | A: one mechanic, one machine at a time, Skyrider's first; $200 and 3 points an hour as now; each machine has its check box | B: works on both at once, $200 for each |
| **P6** | upgrades | A: the three fields as at Skyrider's now; what they do is a stage of its own, then for every helicopter | B: worked out now, before the panel |

With P4 A the line "Forced return to base" reads "Forced landing" for the Apache, which has no base.

P1 and P2 were decided anew on 2026-12-26: the choice is a box as Skyrider's with one more button, section 8.

## 4. Stages

1. **The panel:** graphic, texts, 8 slots, weapons and fuel in their fields, check boxes; free fuel goes. Check in the game.
2. **Condition and repairs:** P3 to P5, no repairs in the air.
3. **Landing among enemies:** P1, P2, $0.
4. docs/helicopter-standard.md: the panel and the new keys.

Each stage: build, unit tests, a check in the running game, then the user's. New texts go into all 9 translation files.

## 5. Stage 1 as it is

- **Keys in `"helicopter"`** (vehicles.json): `"panel"`, the picture's file in the interface folder; `"landingCostMapEdges"` and
  `"landingCostAnywhere"`, dollars, default 0. A helicopter with a `"panel"` counts as one with the tank's panel
  (`HasTankPanel()`): two weapon fields, two fuel fields, eight big pockets.
- **When it is shown:** `ModelHeliPanelOf()` in Interface_Panels.cc: the big panel, a screen at least 1920 wide and the file
  present. Otherwise the tank's panel, as before.
- **One surface** for all such machines (`guiSMPanelModelHeli`), drawn anew for another type or a changed check box.
- **Values** are the machine's own: speed by air from `"minutesPerSector"`, the prices from the keys above. Specifications show
  the minutes of a sector and the sectors of a full tank by air (since 2026-12-27; before by road).
- **Check boxes** belong to each machine (`IsHelicopterChecked()`, kept in the game's states under
  `HeliInventory::enemyLanding::<vehicle>` and `HeliInventory::waldo::<vehicle>`). In stage 1 they only show or hide their lines.
- **Fuel only from gas cans** (`HelicopterTakesFuelFromCans()`): when a can is put into a fuel field, when the machine touches
  down and when it arrives on the ground. Skyrider's sites give it nothing; he himself is not touched.
- **A narrower panel after the wide one** has the ground beside it cleared (`gfSMWidePanelShown`).
- **Under the weapon's description** (1366 wide) the whole wide panel goes, also its part to the right of that box
  (`gfSMPanelUnderItemDesc`); the check boxes are shown or hidden after the change of the one shown, never before it.
- **A large stack's window** reaches over the panel's upper edge; `DeleteItemStackPopup()` clears its boxes there.
- **Checked in the running game** (2026-12-26): texts, check boxes, moving things, cans, the boxes of weapons, ammunition and
  stacks, the change to a merc, to the team panel, to the map screen and back, take-off with the panel open. Not scripted: the
  change straight to a tank or a Hummer. Verified in the game by the user the same day.

## 6. "Allow landing in enemy sectors" off

Written after stage 1, verified in the game by the user (2026-12-26). For every helicopter of this kind.
Since 2026-12-27 off is the default, as at Skyrider, and none of them goes by road any more (docs/ah-64d-apache-pipeline-plan.md, end of section 15).

- **Its last sector has enemies:** it stays above it on the strategic map (`HELI_HOLDS_ABOVE` in the flags of its flight, saved).
  Time stops, a message, and the Pilot says `QUOTE_REFUSING_ORDER` (no. 36). He always notices them, Skyrider may not.
- **While it waits** it is no part of the sector: no battle, nothing taken or visited, nobody gets out, boards or sleeps, and the
  sector can't be entered through it. It can be sent on at once.
- **Waiting burns the hovering fuel.** Below two sectors' worth the Pilot refuses once more and time stops.
- **It goes down by itself** when the enemies are gone (with the option switched on it asks, section 8); and it must, among the enemies and into a battle, when
  the fuel is not enough for one more sector or nobody can fly it. A message says why. The same
  holds if that is so when it arrives.
- **Code:** `HelicopterWouldHoldAbove()`, `HelicopterBeginsToHold()`, `HelicopterHoldsAbove()` and `SoldierHoldsAbove()` in
  Helicopter_Travel.cc; the arrival in `GroupArrivedAtSector()`.

## 7. Stage 2 as it is: condition and repairs

Verified in the game by the user (2026-12-26). For every helicopter of this kind. The numbers are Skyrider's own constants (Map_Screen_Helicopter.h), which the panel shows.

- **Below 50** (`HelicopterTooDamaged()`): no take-off, and it leaves its sector in no way (decided by the
  user, 2026-12-26): not from the map, not over the sector's edge. The message
  gives its condition and the 50 it needs. Retreating from the battle screen of the strategic map is not blocked.
  One in the air may fly within its sector and land, it is not forced down there.
- **A hostile SAM site** has one shot in each sector the machine reaches in its airspace (`HelicopterReachesAirspace()`,
  `HELI_SHOT_AT`), as at Skyrider: chance `SamHitChance()`, at most 33 %, 25 points. A miss is reported too. Then: 50 and more, it
  flies on; 25 to 49, it lands in that sector, among enemies if need be; below 25, `HelicopterCrashesOnMap()`: the crew dies, the
  cargo is lost, no wreck on a map, and it stays in the team list as destroyed. Not shot at: one that hovers, above a sector or in
  the loaded one.
- **Landing among enemies:** each time it touches down in a sector with enemies, 25 % for -10, never below 1. Not in an
  auto-resolved battle, where nothing lands.
- **Repairs on the ground only,** by hand and as an assignment; neither can it be refuelled by hand in the air.
- **Waldo:** one machine at a time, Skyrider's first, then the others in the order of the vehicle list; its own check box, on the
  ground in B13, the airport the player's. His paid hour belongs to one machine (`HeliWaldo::worksOn`, saved) and counts at once
  when that one takes off or leaves.
- **An old fault, for every vehicle:** a repair begun by hand in the sector was given the number of the vehicle's soldier instead
  of the vehicle's. Cured in `EVENT_SoldierBeginRepair()`.
- **A way cancelled before it left** (a right click on DEST): the crew's path was cleared first, the vehicle's only after the group
  had "arrived" in the sector it never left. The helicopter saw its old way there and flew on along it: between the sectors without
  an aim, gone from the sector, a sector's fuel paid. Only by air, so never with a damaged one, which then went by road. Now the vehicle's
  path goes first (`CancelPathForCharacter()`), a group without waypoints never flies on (`NextOnHelicopterPath()`), it stands on
  the ground afterwards, and no vehicle pays fuel for a way it never began.
- **Checked in the running game** by a script: all of the above except Skyrider's place before the others at Waldo's (he was not
  in that game) and loading a saved game after a crash.

## 8. Stage 3 as it is: the box on arrival among enemies

With "Allow landing in enemy sectors" on, a 3D helicopter that reaches a sector with enemies in the air waits above it, as with
the box off (section 6), and the player is asked, as at Skyrider's:

| Select a Drop Zone for the Soldiers | | |
|---|---|---|
| Map Edges | Anywhere | CANCEL |
| **Enter Sector and Hover at Map Edge** | | |

- **What a type can do is data:** `"dropsSoldiers"` in its `"helicopter"` block (vehicles.json, default false, needs more than
  the crew's 2 seats). Without it, as at the Apache, Map Edges and Anywhere are greyed out. With it they are
  offered while someone can go down (the soldiers aboard; never one of the crew's two) and the money is enough for `"landingCostMapEdges"` /
  `"landingCostAnywhere"`; a price above 0 is shown on the button.
- **The wide button** works for every helicopter: it goes into the sector hovering at the edge it came over, straight on to
  tactical, as after Skyrider's box. If the player's battle goes on there already, it joins it.
- **Cancel, or ESC** (always, for every type): it stays above, the Pilot refuses as with the check box off, the player
  sends it elsewhere. It does not ask again there, unless the check box is switched off and on.
- **The drop** enters in the same way; then the soldiers go down ropes by Skyrider's functions (Map_Screen_Helicopter.cc,
  `HeliDropHere`): at the edge, or in the circle at the chosen place. The helicopter itself is
  drawn: it hovers low over each soldier's spot in turn, then climbs back and stays. The first type that uses it is the
  Mi-24V (docs/mi-24v-hind-e-pipeline-plan.md, G3).
- **One with a ramp** (`"rampWay"`, docs/mh-47e-chinook-pipeline-plan.md, G4) asks once more when the place is known: Ropes, Ramp or Cancel.
- Nobody is asked when it can't fly on (little fuel, condition below 50): it goes in at once, as before.
- Skyrider's own box is as it was.
- **Two old faults found on the way.** A passenger who had crouched when he got aboard never came down the rope and the run waited
  for him forever, at Skyrider too: he stands up first now (`HandleHeliDrop()`). A vehicle that joined a battle in the loaded
  sector from the map screen left the game paused and locked, since the arrival quote was given to the vehicle, which has no
  face: now to the first merc (`HandleArrivalOfReinforcements()`).
- **Checked in the running game** (2026-12-26) by a script with real mouse clicks: every button, greyed ones too, ESC, the check
  box off and on again, a load while it waits, a battle that goes on already; both drops with vehicles.json changed for the
  check to 6 seats, `"dropsSoldiers"` and Skyrider's prices.

In the code: `AskForHelicopterLanding()` and `HandleHelicopterEntersSector()` in Helicopter_Travel.cc, the box
`MSG_BOX_FLAG_GENERIC_CANCEL_WIDE` in MessageBoxScreen.cc. The wide button is pictures 6 and 7 (270x40) of
`interface/popupbuttons.sti`, the user's; without them it is drawn with the big buttons' 4 and 5. The state is in flags the saves
already have, the drop in the game's states: no new save version.
