#ifndef __SOLDIER_TILE_H
#define __SOLDIER_TILE_H

#include "JA2Types.h"


#define MOVE_TILE_CLEAR		1
#define MOVE_TILE_TEMP_BLOCKED		-1
#define MOVE_TILE_STATIONARY_BLOCKED	-2


void UnMarkMovementReserved(SOLDIERTYPE&);

BOOLEAN HandleNextTile( SOLDIERTYPE *pSoldier, INT8 bDirection, GridNo sGridNo, GridNo sFinalDestTile );

void HandleNextTileWaiting(SOLDIERTYPE* pSoldier);

bool TeleportSoldier(SOLDIERTYPE&, GridNo, bool force);

void SwapMercPositions(SOLDIERTYPE& s1, SOLDIERTYPE& s2);

void SetDelayedTileWaiting( SOLDIERTYPE *pSoldier, GridNo sCauseGridNo, INT8 bValue );

BOOLEAN CanExchangePlaces( SOLDIERTYPE *pSoldier1, SOLDIERTYPE *pSoldier2, BOOLEAN fShow );

#endif
