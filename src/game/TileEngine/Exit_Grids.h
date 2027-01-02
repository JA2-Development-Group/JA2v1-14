#ifndef __EXIT_GRIDS_H
#define __EXIT_GRIDS_H

#include "JA2Types.h"
#include "WorldDef.h"

struct EXITGRID //for exit grids (object level)
{ //if an item pool is also in same gridno, then this would be a separate levelnode
	//in the object level list
	GridNo usGridNo; //sweet spot for placing mercs in new sector.
	SGPSector ubGotoSector;
};

BOOLEAN	ExitGridAtGridNo( GridNo usMapIndex );
BOOLEAN	GetExitGrid( GridNo usMapIndex, EXITGRID *pExitGrid );

void AddExitGridToWorld( INT32 iMapIndex, EXITGRID *pExitGrid );
void RemoveExitGridFromWorld( INT32 iMapIndex );

void SaveExitGrids( HWFILE fp, UINT16 usNumExitGrids );

void LoadExitGrids(HWFILE);

// One exit grid of a map file, where the grid numbers have two bytes. Returns its tile.
GridNo ReadMapExitGrid(HWFILE, EXITGRID&);

void AttemptToChangeFloorLevel( INT8 bRelativeZLevel );

extern EXITGRID gExitGrid;
extern BOOLEAN gfOverrideInsertionWithExitGrid;

// Finds closest ExitGrid of same type as is at gridno, within a radius.  Checks
// valid paths, destinations, etc.
GridNo FindGridNoFromSweetSpotCloseToExitGrid(const SOLDIERTYPE* pSoldier, GridNo sSweetGridNo, INT8 ubRadius);

GridNo FindClosestExitGrid( SOLDIERTYPE *pSoldier, GridNo sGridNo, INT8 ubRadius );

#endif
