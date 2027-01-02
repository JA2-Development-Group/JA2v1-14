#ifndef _SOLDIER_ADD_H
#define _SOLDIER_ADD_H

#include "JA2Types.h"


// Finds a gridno given a sweet spot
GridNo FindGridNoFromSweetSpot(const SOLDIERTYPE* pSoldier, GridNo sSweetGridNo, INT8 ubRadius);

// Ensures a good path.....
GridNo FindGridNoFromSweetSpotThroughPeople(const SOLDIERTYPE* pSoldier, GridNo sSweetGridNo, INT8 ubRadius);

// Returns a good sweetspot but not the swetspot!
GridNo FindGridNoFromSweetSpotExcludingSweetSpot(const SOLDIERTYPE* pSoldier, GridNo sSweetGridNo, INT8 ubRadius);

GridNo FindGridNoFromSweetSpotExcludingSweetSpotInQuardent(const SOLDIERTYPE* pSoldier, GridNo sSweetGridNo, INT8 ubRadius, INT8 ubQuardentDir);

// Finds a gridno near a sweetspot but a random one!
GridNo FindRandomGridNoFromSweetSpot(const SOLDIERTYPE* pSoldier, GridNo sSweetGridNo, INT8 ubRadius);


// Adds a soldier ( already created in mercptrs[] array )!
// Finds a good placement based on data in the loaded sector and if they are enemy's or not, etc...
void AddSoldierToSector(SOLDIERTYPE*);

void AddSoldierToSectorNoCalculateDirection(SOLDIERTYPE*);

void AddSoldierToSectorNoCalculateDirectionUseAnimation(SOLDIERTYPE*, UINT16 usAnimState, UINT16 usAnimCode);

// IsMercOnTeam() checks to see if the passed in Merc Profile ID is currently on the player's team
BOOLEAN IsMercOnTeam(UINT8 ubMercID);
// ATE: Added for contract renewals
BOOLEAN IsMercOnTeamAndInOmertaAlreadyAndAlive(UINT8 ubMercID);


GridNo FindGridNoFromSweetSpotWithStructData( SOLDIERTYPE *pSoldier, UINT16 usAnimState, GridNo sSweetGridNo, INT8 ubRadius, UINT8 *pubDirection, BOOLEAN fClosestToMerc );

GridNo FindGridNoFromSweetSpotWithStructDataFromSoldier(const SOLDIERTYPE* pSoldier, UINT16 usAnimState, INT8 ubRadius, BOOLEAN fClosestToMerc, const SOLDIERTYPE* pSrcSoldier);

void SoldierInSectorPatient( SOLDIERTYPE *pSoldier, GridNo sGridNo );
void SoldierInSectorDoctor( SOLDIERTYPE *pSoldier, GridNo sGridNo );
void SoldierInSectorRepair( SOLDIERTYPE *pSoldier, GridNo sGridNo );

BOOLEAN CanSoldierReachGridNoInGivenTileLimit( SOLDIERTYPE *pSoldier, GridNo sGridNo, INT16 sMaxTiles, INT8 bLevel );


#endif
