#ifndef LOADSAVESOLDIERTYPE_H
#define LOADSAVESOLDIERTYPE_H

#include "JA2Types.h"
#include "Overhead_Types.h"

// Bytes of one saved SOLDIERTYPE (InjectSoldierType()/ExtractSoldierType()):
// 8580 (8604 in the Stracciatella Linux format) with the original 148
// soldiers, plus one byte per soldier more -- bOppList has an entry for
// every soldier (MAX_NUM_SOLDIERS, grown with PLAYER_TEAM_SIZE).
#define SOLDIER_TYPE_SAVED_SIZE              (13362 + (MAX_NUM_SOLDIERS - 148)) // +302: bBulletsLeft and bDoBurst two bytes, sSpreadLocations 250 (docs/burst-modes.md) // +3900: 39 items, +100 each (docs/large-magazines-plan.md) // +580: 290 grid numbers of four bytes (docs/variable-map-size-plan.md)
#define SOLDIER_TYPE_SAVED_SIZE_STRAC_LINUX  (13386 + (MAX_NUM_SOLDIERS - 148))


void ExtractSoldierType(const BYTE* Src, SOLDIERTYPE* Soldier, bool stracLinuxFormat, UINT32 uiSavedGameVersion);

void InjectSoldierType(BYTE* Dst, const SOLDIERTYPE* Soldier);

#endif
