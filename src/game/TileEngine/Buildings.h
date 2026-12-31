#ifndef BUILDING_H

#define BUILDING_H

#include "JA2Types.h"
#include "WorldDef.h"
// for what it's worth, 2 bytes, we use roof climb spots as 1-based
// so the 0th entry is always 0 and can be compared with (and not equal)
// NOWHERE or any other location
#define MAX_CLIMBSPOTS_PER_BUILDING 21

// similarly for buildings, only we really want 0 to be invalid index
#define NO_BUILDING 0
#define MAX_BUILDINGS 31


struct BUILDING
{
	GridNo			sUpClimbSpots[MAX_CLIMBSPOTS_PER_BUILDING];
	GridNo 		sDownClimbSpots[MAX_CLIMBSPOTS_PER_BUILDING];
	UINT8			ubNumClimbSpots;
};

extern UINT8 gubBuildingInfo[ WORLD_MAX ];

BUILDING * FindBuilding( GridNo sGridNo );
void GenerateBuildings( void );
GridNo FindClosestClimbPoint( GridNo sStartGridNo, GridNo sDesiredGridNo, BOOLEAN fClimbUp );
BOOLEAN SameBuilding( GridNo sGridNo1, GridNo sGridNo2 );

#endif
