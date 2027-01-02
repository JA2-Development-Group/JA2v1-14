#ifndef _GAME_VERSION_H_
#define _GAME_VERSION_H_

#include "Types.h"


//
//	Keeps track of the game version
//

extern const char g_version_label[];
extern const char g_version_number[16];


//
//		Keeps track of the saved game version.  Increment the saved game version whenever
//	you will invalidate the saved game file
//

// 107: 256 profiles (IDs 0-255, NO_PROFILE stays 200), each with a bMercOpinion table of 256 entries,
// the IDs of the friends and enemies of a profile are two bytes.
// 105: 200 instead of 170 profiles, each with a bMercOpinion table of 200 entries.
// 104: the nickname field of a saved merc profile grew from 10 to 13 chars
// (IMP nicknames up to 12 characters).
// Bumped for the OBJECTTYPE/WORLDITEM layout change (MAX_OBJECTS_PER_SLOT
// 8 -> 100, Item_Types.h) -- old saves have a different byte layout for
// every stored item and must not be loaded against this build.
// Bumped again for sSpreadLocations going from 10 to 100 entries (+180 bytes per soldier).
// 108: the player's team has 100 slots instead of 20 (PLAYER_TEAM_SIZE) -- every
// soldier ID from the enemy team on moved, older saves can't be loaded.
// 109: squads of up to PLAYER_TEAM_SIZE (squad_size 100): the squad info holds
// every squad's slots and its dead (before: 6 records a squad, 6 dead a squad in
// the general info); 108 saves still load.
// 110: a 4th militia rank (ELITE_HEAVY_MILITIA) in SECTORINFO, stored in a
// formerly unused byte; older saves get 0 there, so they still load.
// 111: militia recruitment counter in SECTORINFO (ubMilitiaRecruitedForLoyalty).
// From here on older saves are not supported any more: start a new game.
// 112: MAXITEMS 351 -> 9000 (docs/item-limits-plan.md): the Bobby Ray tables in
// the laptop info and the dealer inventories have an entry for every item index.
// 113: those tables are stored sparsely (only entries that are not empty, each
// with its slot or item index), so a later change of MAXITEMS keeps saves.
// 114: a Bobby Ray used-stock restock event marks the used stock with a flag
// (BOBBY_R_USED_ORDER_FLAG) instead of adding 1000 to the item index.
// 115: Bobby Ray sells no used items, his used stock table is not saved.
// 116: a gun stack keeps every unit's condition in the bytes after the gun
// fields (bGunUnitStatus[], docs/gun-stacking-plan.md).
// 117: two-byte round counters (ubShotsLeft[], ubGunShotsLeft), OBJECTTYPE 272 bytes
// (docs/large-magazines-plan.md).
// 118: bursts of up to 250 shots (MAX_BURST_SHOTS): sSpreadLocations has 250 entries,
// bBulletsLeft and bDoBurst two bytes (docs/burst-modes.md).
// 119: up to 27 vehicles instead of 10 (MAX_VEHICLES), each with its movement group.
// 120: up to 30 people in a vehicle instead of 10 (MAX_PASSENGERS_IN_VEHICLE), a byte each.
// 121: a 3D helicopter's engines, rotors and height (HelicopterState) with its soldier,
// a new vehicle type and body (docs/ah-64d-apache-pipeline-plan.md).
// 122: its flight to another place (its target, speed and the AP not yet deducted).
// 123: it may be falling (HELI_FALLING); its own wreck: the animation surfaces behind it
// (the weapon classes') have other numbers, a new corpse type.
// 124: the Mi-24V helicopter: a new vehicle type, body, corpse type and animation surfaces
// (docs/mi-24v-hind-e-pipeline-plan.md).
// 125: the MH-47E Chinook, the same (docs/mh-47e-chinook-pipeline-plan.md).
// 126: which of its two side guns a helicopter has in its first hand (the same plan, G2).
// 127: up to 84 people in a vehicle instead of 30: what follows them in its record has moved.
// 128: the Mi-26 helicopter: a new vehicle type, body, corpse type and animation surfaces
// (docs/mi-26-halo-pipeline-plan.md).
// 129: the Su-24M, the first aeroplane: a new vehicle type, body, corpse type and animation
// surfaces (docs/su-24m-fencer-pipeline-plan.md).
// 130: grid numbers of four bytes instead of two (docs/variable-map-size-plan.md).
// 131: "no tile" (NOWHERE) is 230401 for maps of any size, no longer 25601 (the same plan).
// 132: the place of a bullet in 64 bits instead of 32 (the same plan, stage 3).
// 133: the size of its map is kept with the state of a sector, the place on the edge a soldier
// leaves through in millionths of that edge (the same plan, stage 4).
constexpr UINT32 SAVE_GAME_VERSION = 133;

#endif
