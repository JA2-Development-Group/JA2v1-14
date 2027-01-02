// Filename        :       pathai.c
// Author          :       Ray E. Bornert II
// Date            :       1992-MAR-15

// Skip list additions
// Author          :       Chris Camfield
// Date            :       1997-NOV

#include "AI.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "Buildings.h"
#include "English.h"
#include "GameSettings.h"
#include "Handle_Doors.h"
#include "Input.h"
#include "Interface.h"
#include "Helicopter.h"
#include "Isometric_Utils.h"
#include "Keys.h"
#include "Logger.h"
#include "Overhead.h"
#include "Overhead_Types.h"
#include "PathAI.h"
#include "Points.h"
#include "Random.h"
#include "Soldier_Control.h"
#include "Structure.h"
#include "TileDef.h"
#include "WorldDef.h"
#include "WorldMan.h"

// skiplist has extra level of pointers every 4 elements, so a level 5is optimized for
// 4 to the power of 5 elements, or 2 to the power of 10, 1024

//#define PATHAI_VISIBLE_DEBUG

//#define PATHAI_SKIPLIST_DEBUG

#ifdef PATHAI_VISIBLE_DEBUG
#include "JAScreens.h"
#include "RenderWorld.h"
#include "Video.h"

extern TileArray<INT16> gsCoverValue;
BOOLEAN gfDisplayCoverValues = TRUE;
static BOOLEAN gfDrawPathPoints = FALSE;
#endif

#include "Logger.h"

#include <algorithm>
#include <array>
#include <vector>

BOOLEAN gfPlotPathToExitGrid = FALSE;
BOOLEAN gfRecalculatingExistingPathCost = FALSE;
UINT8 gubGlobalPathFlags = 0;

UINT8 gubBuildingInfoToSet;

// The levels of the skip list
#define ABSMAX_SKIPLIST_LEVEL			6
#define MAX_SKIPLIST_LEVEL			6

// The records of a search on a classic map; a bigger one has more, as many times as it
// has more tiles (FitPathPoolsToMap())
constexpr INT32 MAX_TRAIL_TREE           = 16384; // steps tried in an ordinary search
constexpr INT32 MAX_TRAIL_TREE_WHOLE_MAP = 65536; // ... in one that marks every tile it can reach
constexpr INT32 MAX_PATHQ                = 8192;  // tiles waiting to be looked at (a full queue ends the search without a way)

static INT32 iMaxSkipListLevel = MAX_SKIPLIST_LEVEL;
static INT32 iMaxTrailTree;
static INT32 iMaxPathQ;
static bool  gfWholeMapSearch = false;

extern BOOLEAN gfGeneratingMapEdgepoints;

#define VEHICLE

#define TRAILCELLTYPE				INT32

// OLD PATHAI STUFF
/////////////////////////////////////////////////
struct path_t
{
	INT32   iLocation;
	path_t* pNext[ABSMAX_SKIPLIST_LEVEL];
	INT32   sPathNdx;
	TRAILCELLTYPE usCostSoFar;
	TRAILCELLTYPE usCostToGo;
	TRAILCELLTYPE usTotalCost;
	INT8    bLevel;
	UINT8   ubTotalAPCost;
	UINT16  usLegDistance;
};

struct trail_t
{
	INT32 nextLink;
	UINT8 stepDir;
	INT8  fFlags;
	GridNo sGridNo;
};

enum TrailFlags
{
	STEP_BACKWARDS = 0x01
};

#define EASYWATERCOST				TRAVELCOST_FLAT / 2
#define ISWATER(t)				(((t)==TRAVELCOST_KNEEDEEP) || ((t)==TRAVELCOST_DEEPWATER))
#define NOPASS					(TRAVELCOST_BLOCKED)

static std::vector<path_t> pathQ;
static UINT16 gusPathShown,gusAPtsToMove;
static INT32  queRequests;
static INT32  iSkipListSize;
static INT32  iClosedListSize;
static INT8   bSkipListLevel;
static INT32  iSkipListLevelLimit[9] = {0, 4, 16, 64, 256, 1024, 4096, 16384, 65536};

// The estimated cost must never exceed the real cost, otherwise you lose the
// guarantee that you're getting the least-cost path from start to goal. (issue #375)
#define LOWESTCOST				(EASYWATERCOST)

// What a way so many tiles long costs at least when no step on it is cheaper than that one
// (a diagonal one costs 14/10 of it). Two of its steps may cost nothing: the one onto its last
// tile, and the one down from a fence, which has been paid for with the fence. The nearer this
// is to the real cost, the fewer tiles are looked at, and the big maps have many.
static INT32 LeastCostOfWay(INT32 const dx, INT32 const dy, INT32 const step)
{
	INT32 const diagonal = step * 14 / 10;
	INT32 const both     = std::min(dx, dy);
	return std::max(0, diagonal * (both - 2) + step * (std::max(dx, dy) - both));
}

#define ESTIMATE0				( (dx>dy) ?       (dx)      :       (dy) )
#define ESTIMATE1				( (dx<dy) ? (dx+(dy*10)/14) : (dy+(dx*10)/14) )
#define ESTIMATE2				LOWESTCOST*( (dx<dy) ? (dx+(dy*10)/14) : (dy+(dx*10)/14) )
#define ESTIMATEn				((int)(LOWESTCOST * std::hypot(dx, dy)))
#define ESTIMATEC				( (dx<dy) ? (LOWESTCOST * (dx * 14 + dy * 10) / 14) : (LOWESTCOST * (dy * 14 + dx * 10) / 14) )
#define ESTIMATE				ESTIMATEC

#define MAXCOST				(9990)
//#define MAXCOST				(255)
//#define TOTALCOST(pCurrPtr)			(pCurrPtr->usCostSoFar + pCurrPtr->usCostToGo)
#define TOTALCOST( ptr )			(ptr->usTotalCost)
#define XLOC(a)				(a%MAPWIDTH)
#define YLOC(a)				(a/MAPWIDTH)
//#define LEGDISTANCE(a,b)			( abs( XLOC(b)-XLOC(a) ) + abs( YLOC(b)-YLOC(a) ) )
#define LEGDISTANCE(x1, y1, x2, y2)		(std::abs(x2 - x1) + std::abs(y2 - y1))
//#define FARTHER(ndx,NDX)			( LEGDISTANCE( ndx->sLocation,sDestination) > LEGDISTANCE(NDX->sLocation,sDestination) )
#define FARTHER(ndx,NDX)			( ndx->usLegDistance > NDX->usLegDistance )

#define SETLOC( str, loc )\
{\
	(str).iLocation = loc;\
}

static TileArray<TRAILCELLTYPE> trailCost;
static TileArray<UINT8> trailCostUsed;
static UINT8 gubGlobalPathCount = 0;

// What is known in this search about the footprint of a big one, a bit for each of its 8
// directions. Testing it takes most of the time of a vehicle's search, and the same tile and
// direction come up again and again: from every tile around it and when turning on it
struct FootprintTests
{
	UINT8 count;       // the search it belongs to (gubGlobalPathCount)
	UINT8 tested;
	UINT8 fits;        // no obstacle
	UINT8 terrain_bad; // (known when it fits) water or a building under it
};
static TileArray<FootprintTests> g_footprint_tests;

static bool FootprintFits(SOLDIERTYPE const& s, INT32 const g, UINT8 const level, STRUCTURE_FILE_REF const& file, UINT8 const index, INT16 const own_id, bool const on_terrain)
{
	FootprintTests& t   = g_footprint_tests[g];
	UINT8 const     bit = 1 << index;
	if (t.count != gubGlobalPathCount) t = FootprintTests{ gubGlobalPathCount, 0, 0, 0 };
	if (!(t.tested & bit))
	{
		DB_STRUCTURE_REF const& ref = file.pDBStructureRef[index];
		t.tested |= bit;
		if (OkayToAddStructureToWorld(GridNo(g), level, &ref, own_id))
		{
			t.fits |= bit;
			// a driving vehicle (driving plan, D4): its whole footprint stays out of water
			// and buildings
			if (s.uiStatusFlags & SOLDIER_VEHICLE && !VehicleFootprintTerrainOK(GridNo(g), ref)) t.terrain_bad |= bit;
		}
	}
	return t.fits & bit && !(on_terrain && t.terrain_bad & bit);
}

static std::vector<trail_t> trailTree;

static INT32 trailTreeNdx=0;

#define QHEADNDX				(0)
#define QPOOLNDX				(iMaxPathQ-1)

static path_t *pQueueHead;
static path_t *pClosedHead;


#define pathQNotEmpty				(pQueueHead->pNext[0] != NULL)
#define pathFound				(pQueueHead->pNext[0]->iLocation == iDestination)
#define pathNotYetFound			(!pathFound)

// Note, the closed list is maintained as a doubly-linked list;
// it's a regular queue, essentially, as we always add to the end
// and remove from the front

// pNext[0] is used for the next pointers
// and pNext[1] is used for prev pointers

/*
#define ClosedListAdd( pNew ) \
{\
	pNew->pNext[0] = pClosedHead;\
	pNew->pNext[1] = pClosedHead->pNext[1];\
	pClosedHead->pNext[1]->pNext[0] = pNew;\
	pClosedHead->pNext[1] = pNew;\
	pNew->iLocation = -1;\
	iClosedListSize++;\
}

#define ClosedListGet( pNew )\
{\
	if (queRequests<QPOOLNDX)\
	{\
		pNew = &pathQ[queRequests];\
		queRequests++;\
		std::fill_n(pNew->pNext, ABSMAX_SKIPLIST_LEVEL, nullptr);\
		pNew->bLevel = RandomSkipListLevel();\
	}\
	else if (iClosedListSize > 0)\
	{\
		pNew = pClosedHead->pNext[0];\
		pNew->pNext[1]->pNext[0] = pNew->pNext[0];\
		pNew->pNext[0]->pNext[1] = pNew->pNext[1];\
		iClosedListSize--;\
		queRequests++;\
		std::fill_n(pNew->pNext, ABSMAX_SKIPLIST_LEVEL, nullptr);\
		pNew->bLevel = RandomSkipListLevel();\
	}\
	else\
	{\
		pNew = NULL;\
	}\
}*/

// experiment 1, seemed to fail
#define ClosedListAdd( pNew ) \
{\
	pNew->pNext[0] = pClosedHead->pNext[0];\
	pClosedHead->pNext[0] = pNew;\
	pNew->iLocation = -1;\
	iClosedListSize++;\
}

#define ClosedListGet( pNew )\
{\
	if (queRequests<QPOOLNDX)\
	{\
		pNew = &pathQ[queRequests];\
		queRequests++;\
		pNew->bLevel = RandomSkipListLevel();\
	}\
	else if (iClosedListSize > 0)\
	{\
		pNew = pClosedHead->pNext[0];\
		pClosedHead->pNext[0] = pNew->pNext[0];\
		iClosedListSize--;\
		queRequests++;\
		std::fill_n(pNew->pNext, ABSMAX_SKIPLIST_LEVEL, nullptr);\
		pNew->bLevel = RandomSkipListLevel();\
	}\
	else\
	{\
		pNew = NULL;\
	}\
}

/*
#define ClosedListAdd( pNew ) \
{\
	pNew->pNext[0] = pClosedHead;\
	pNew->pNext[1] = pClosedHead->pNext[1];\
	pClosedHead->pNext[1]->pNext[0] = pNew;\
	pClosedHead->pNext[1] = pNew;\
	pNew->iLocation = -1;\
	iClosedListSize++;\
}

#define ClosedListGet( pNew )\
{\
	if (queRequests<QPOOLNDX)\
	{\
		pNew = &pathQ[queRequests];\
		queRequests++;\
		std::fill_n(pNew->pNext, ABSMAX_SKIPLIST_LEVEL, nullptr);\
		pNew->bLevel = RandomSkipListLevel();\
	}\
	else if (iClosedListSize > 0)\
	{\
		pNew = pClosedHead->pNext[0];\
		pNew->pNext[1]->pNext[0] = pNew->pNext[0];\
		pNew->pNext[0]->pNext[1] = pNew->pNext[1];\
		iClosedListSize--;\
		queRequests++;\
		std::fill_n(pNew->pNext, ABSMAX_SKIPLIST_LEVEL, nullptr);\
		pNew->bLevel = RandomSkipListLevel();\
	}\
	else\
	{\
		pNew = NULL;\
	}\
}*/

#define SkipListRemoveHead()\
{\
	pDel = pQueueHead->pNext[0];\
	for (iLoop = 0; iLoop < std::min(bSkipListLevel, pDel->bLevel); iLoop++)\
	{\
		pQueueHead->pNext[iLoop] = pDel->pNext[iLoop];\
	}\
	iSkipListSize--;\
	ClosedListAdd( pDel );\
}

#define SkipListInsert( pNew )\
{\
	pCurr = pQueueHead;\
	uiCost = TOTALCOST( pNew );\
	std::fill_n(pUpdate, MAX_SKIPLIST_LEVEL, nullptr);\
	for (iCurrLevel = bSkipListLevel - 1; iCurrLevel >= 0; iCurrLevel--)\
	{\
		pNext = pCurr->pNext[iCurrLevel];\
		while (pNext)\
		{\
			if ( uiCost > TOTALCOST( pNext ) || (uiCost == TOTALCOST( pNext ) && FARTHER( pNew, pNext ) ) )\
			{\
				pCurr = pNext;\
				pNext = pCurr->pNext[iCurrLevel];\
			}\
			else\
			{\
				break;\
			}\
		}\
		pUpdate[iCurrLevel] = pCurr;\
	}\
	pCurr = pCurr->pNext[0];\
	for (iCurrLevel = 0; iCurrLevel < pNew->bLevel; iCurrLevel++)\
	{\
		if (!(pUpdate[iCurrLevel]))\
		{\
			break;\
		}\
		pNew->pNext[iCurrLevel] = pUpdate[iCurrLevel]->pNext[iCurrLevel];\
		pUpdate[iCurrLevel]->pNext[iCurrLevel] = pNew;\
	}\
	iSkipListSize++;\
	if (iSkipListSize > iSkipListLevelLimit[bSkipListLevel])\
	{\
		pCurr = pQueueHead;\
		pNext = pQueueHead->pNext[bSkipListLevel - 1];\
		while( pNext )\
		{\
			if (pNext->bLevel > bSkipListLevel)\
			{\
				pCurr->pNext[bSkipListLevel] = pNext;\
				pCurr = pNext;\
			}\
			pNext = pNext->pNext[bSkipListLevel - 1];\
		}\
		pCurr->pNext[bSkipListLevel] = pNext;\
		bSkipListLevel++;\
	}\
}

#define REMQUEHEADNODE()			SkipListRemoveHead();

#define DELQUENODE(ndx)				SkipListRemoveHead()

#define REMAININGCOST(ptr)\
(\
	(dy = std::abs(iDestY-iLocY)),\
	(dx = std::abs(iDestX-iLocX)),\
	cheapest_step != 0 ? LeastCostOfWay(dx, dy, cheapest_step) : ESTIMATE\
)
/*
#define REMAININGCOST(ptr)\
(\
	(locY = (ptr)->iLocation/MAPWIDTH),\
	(locX = (ptr)->iLocation%MAPWIDTH),\
	(dy = std::abs(iDestY-locY)),\
	(dx = std::abs(iDestX-locX)),\
	ESTIMATE\
)*/

#define NEWQUENODE				ClosedListGet( pNewPtr )

#define QUEINSERT(ndx)				SkipListInsert( ndx )

#define GREENSTEPSTART				0
#define REDSTEPSTART				16
#define PURPLESTEPSTART				32
#define BLUESTEPSTART				48
#define ORANGESTEPSTART			64

UINT8   gubNPCAPBudget = 0;
UINT16  gubNPCDistLimit = 0;
BOOLEAN gfNPCCircularDistLimit = FALSE;
UINT8   gubNPCPathCount;

BOOLEAN gfPlotDirectPath = FALSE;
BOOLEAN gfEstimatePath = FALSE;
BOOLEAN gfPathAroundObstacles = TRUE;

static UINT32 guiPlottedPath[256];
UINT8  guiPathingData[256];
static INT32 giPathDataSize;
static INT32 giPlotCnt;

#define LOOPING_CLOCKWISE			0
#define LOOPING_COUNTERCLOCKWISE		1
#define LOOPING_REVERSE				2

#ifdef COUNT_PATHS
UINT32 guiSuccessfulPathChecks = 0;
UINT32 guiTotalPathChecks = 0;
UINT32 guiFailedPathChecks = 0;
UINT32 guiUnsuccessfulPathChecks = 0;
#endif


static INT8 RandomSkipListLevel(void)
{
	INT8 bLevel = 1;

	while( Random( 4 ) == 0 && bLevel < iMaxSkipListLevel - 1)
	{
		bLevel++;
	}
	return( bLevel );
}


// Room for a search on the loaded map
static void FitPathPoolsToMap()
{
	auto const scaled = [](INT32 const n)
	{
		return INT32(std::max<int64_t>(n, int64_t(n) * WORLD_MAX / (CLASSIC_WORLD_SIDE * CLASSIC_WORLD_SIDE)));
	};

	iMaxTrailTree = scaled(gfWholeMapSearch ? MAX_TRAIL_TREE_WHOLE_MAP : MAX_TRAIL_TREE);
	iMaxPathQ     = scaled(MAX_PATHQ);
	if (trailTree.size() < size_t(iMaxTrailTree)) trailTree.resize(iMaxTrailTree);
	if (pathQ.size()     < size_t(iMaxPathQ))     pathQ.resize(iMaxPathQ);
	pQueueHead  = &pathQ[QHEADNDX];
	pClosedHead = &pathQ[QPOOLNDX];
}


void InitPathAI(void)
{
	FitPathPoolsToMap();
}


void ShutDownPathAI( void )
{
	std::vector<path_t>().swap(pathQ);
	std::vector<trail_t>().swap(trailTree);
}


///////////////////////////////////////////////////////////////////////
//	FINDBESTPATH                                                   /
////////////////////////////////////////////////////////////////////////
// docs/tank-two-axis-driving-plan.md, D2: the path cost of the classic tank
// turning its hull to the other axis (a flat tile costs TRAVELCOST_FLAT)
#define TANK_HULL_TURN_PATH_COST (3 * TRAVELCOST_FLAT)

// Driving vehicles (driving plan, D4): no tile of the vehicle's footprint in
// water (shore, knee-deep, deep) or inside a building (under a roof); fences,
// walls, trees and the like already stop it as obstacles of its footprint, and
// the usual costs make bushes, rubble and grass slower than a road.
UINT8 LastPathDirection()
{
	return giPathDataSize > 0 ? guiPathingData[giPathDataSize - 1] : guiPathingData[0];
}


DB_STRUCTURE_REF const* VehicleFootprint(SOLDIERTYPE const& s, UINT8 const direction)
{
	STRUCTURE_FILE_REF const* sfr;
	if (IsTwoAxisTank(s))
	{
		if (direction & 1) return nullptr;
		sfr = TankHullAxisStructure(s.ubBodyType, TankHullAxisOf(direction));
	}
	else
	{
		UINT16 const surface = DetermineSoldierAnimationSurface(&s, WALKING);
		if (surface == INVALID_ANIMATION_SURFACE) return nullptr;
		sfr = GetAnimationStructureRef(&s, surface, WALKING);
	}
	return sfr ? &sfr->pDBStructureRef[OneCDirection(direction)] : nullptr;
}


DB_STRUCTURE_REF const* VehicleFootprintNow(SOLDIERTYPE const& s)
{
	if (!s.pLevelNode || HelicopterFlies(s)) return nullptr;
	if (s.pLevelNode->pStructureData) return s.pLevelNode->pStructureData->pDBStructureRef;
	return VehicleFootprint(s, s.bDirection);
}


bool VehicleFootprintTerrainOK(GridNo const base, DB_STRUCTURE_REF const& ref)
{
	DB_STRUCTURE const& db = *ref.pDBStructure;
	for (UINT8 i = 0; i != db.ubNumberOfTiles; ++i)
	{
		INT32 const g = base + ref.ppTile[i]->sPosRelToBase;
		if (g < 0 || WORLD_MAX <= g) return false;
		MAP_ELEMENT const& m = gpWorldLevelData[g];
		switch (m.ubTerrainID)
		{
			case LOW_WATER:
			case MED_WATER:
			case DEEP_WATER: return false;
			default:         break;
		}
		if (m.pRoofHead) return false;
	}
	return true;
}


INT32 FindBestPath(SOLDIERTYPE* s, GridNo sDestination, INT8 ubLevel, INT16 usMovementMode, INT8 bCopy, UINT8 fFlags)
{
	INT32 iDestination = sDestination, iOrigination;
	UINT8 ubCnt = 0 , ubLoopStart = 0, ubLoopEnd = 0, ubLastDir = 0, ubStructIndex;
	INT8  bLoopState = LOOPING_CLOCKWISE;
	//BOOLEAN fLoopForwards = FALSE;
	BOOLEAN fCheckedBehind = FALSE;
	INT32 iDestX,iDestY, iLocX, iLocY, dx, dy;
	INT32 newLoc,curLoc;
	//INT32 curY;
	INT32 curCost,newTotCost,nextCost;
	INT32 sCurPathNdx;
	INT32 prevCost;
	INT32 iWaterToWater;
	UINT8 ubCurAPCost,ubAPCost;
	UINT8 ubNewAPCost=0;
	#ifdef VEHICLE
		//BOOLEAN fTurnSlow = FALSE;
		//BOOLEAN fReverse = FALSE; // stuff for vehicles turning
		BOOLEAN fMultiTile;
		//BOOLEAN fVehicle;
		//INT32 ubLastDir, iPrevToLastDir;
		//INT8 bVehicleCheckDir;
		//UINT16 adjLoc;
		STRUCTURE_FILE_REF *pStructureFileRef=NULL;
		// the classic tank drives only straight, its footprint by the step's axis
		// (docs/tank-two-axis-driving-plan.md)
		BOOLEAN fTwoAxisTank = FALSE;
		STRUCTURE_FILE_REF const* pDirStructureRef = NULL;
		UINT16 usAnimSurface;
		//INT32 iCnt2, iCnt3;
	#endif

	path_t *pNewPtr;
	path_t *pCurrPtr;

	path_t *pUpdate[ABSMAX_SKIPLIST_LEVEL];
	path_t *pCurr;
	path_t *pNext;
	path_t *pDel;
	UINT32 uiCost;
	INT32 iCurrLevel, iLoop;

	UINT16 usOKToAddStructID=0;

	BOOLEAN fCopyReachable;
	BOOLEAN fCopyPathCosts;
	BOOLEAN fVisitSpotsOnlyOnce;
	INT32 iOriginationX, iOriginationY, iX, iY;

	//BOOLEAN fTurnBased;
	BOOLEAN fPathingForPlayer;
	INT32   iDoorGridNo=-1;
	INT32	iDoor2GridNo = -1;
	BOOLEAN fDoorIsObstacleIfClosed= 0; // if false, door is obstacle if it is open
	DOOR    *pDoor;
	BOOLEAN fDoorIsOpen = FALSE;
	StructureFlags  doorState{};
	StructureFlags  door2State{};
	BOOLEAN fNonFenceJumper;
	BOOLEAN fNonSwimmer;
	BOOLEAN fPathAroundPeople;
	BOOLEAN fGoingThroughDoor = FALSE; // for one tile
	BOOLEAN fContinuousTurnNeeded;
	BOOLEAN fCloseGoodEnough;
	UINT16  usMovementModeToUseForAPs;
	INT16   sClosePathLimit = -1; // XXX HACK000E

#ifdef PATHAI_VISIBLE_DEBUG
	UINT16 usCounter = 0;
#endif

	//fVehicle = FALSE;
	iOriginationX = iOriginationY = 0;
	iOrigination = (INT32) s->sGridNo;

	if (iOrigination < 0 || iOrigination >= WORLD_MAX)
	{
		SLOGE("Trying to calculate path from off-world gridno {} to {}",
			iOrigination, sDestination );
		return( 0 );
	}
	else if (!GridNoOnVisibleWorldTile( (GridNo) iOrigination ) )
	{
		SLOGE("Trying to calculate path from non-visible gridno {} to {}",
			iOrigination, sDestination );
		return( 0 );
	}
	else if (s->bLevel != ubLevel)
	{
		// pathing to a different level... bzzzt!
		return( 0 );
	}

	if ( gubGlobalPathFlags )
	{
		fFlags |= gubGlobalPathFlags;
	}

	//fTurnBased = (gTacticalStatus.uiFlags & INCOMBAT);

	fPathingForPlayer = ( (s->bTeam == OUR_TEAM) && (!gTacticalStatus.fAutoBandageMode) && !(s->uiStatusFlags & SOLDIER_PCUNDERAICONTROL) );
	fNonFenceJumper = !( IS_MERC_BODY_TYPE( s ) );
	fNonSwimmer = !( IS_MERC_BODY_TYPE( s ) );
	if ( fNonSwimmer )
	{
		if ( Water( sDestination ) )
		{
			return( 0 );
		}
	}
	fPathAroundPeople = ( (fFlags & PATH_THROUGH_PEOPLE) == 0 );
	fCloseGoodEnough = ( (fFlags & PATH_CLOSE_GOOD_ENOUGH) != 0);
	if ( fCloseGoodEnough )
	{
		sClosePathLimit = std::min(PythSpacesAway( (GridNo)s->sGridNo, sDestination ) - 1,  PATH_CLOSE_RADIUS);
		if ( sClosePathLimit <= 0 )
		{
			return( 0 );
		}
	}

	BOOLEAN const fConsiderPersonAtDestAsObstacle = fPathingForPlayer && fPathAroundPeople && !(fFlags & PATH_IGNORE_PERSON_AT_DEST);

	if (bCopy >= COPYREACHABLE)
	{
		fCopyReachable = TRUE;
		fCopyPathCosts = (bCopy == COPYREACHABLE_AND_APS);
		fVisitSpotsOnlyOnce = (bCopy == COPYREACHABLE);
		// make sure we aren't trying to copy path costs for an area greater than the AI array...
		if (fCopyPathCosts && gubNPCDistLimit > AI_PATHCOST_RADIUS)
		{
			// oy!!!! dis no supposed to happen!
			gubNPCDistLimit = AI_PATHCOST_RADIUS;
		}
	}
	else
	{
		fCopyReachable = FALSE;
		fCopyPathCosts = FALSE;
		fVisitSpotsOnlyOnce = FALSE;
	}

	gubNPCPathCount++;

	if (gubGlobalPathCount == 255)
	{
		// reset arrays!
		trailCostUsed.fill(0);
		g_footprint_tests.fill(FootprintTests{});
		gubGlobalPathCount = 1;
	}
	else
	{
		gubGlobalPathCount++;
	}

	// only allow nowhere destination if distance limit set
	if (sDestination == NOWHERE)
	{
		/*
		if (gubNPCDistLimit == 0)
		{
			return( FALSE );
		}*/
	}
	else
	{
		// the very first thing to do is make sure the destination tile is reachable
		if (!NewOKDestination( s, sDestination, fConsiderPersonAtDestAsObstacle, ubLevel ))
		{
			gubNPCAPBudget = 0;
			gubNPCDistLimit = 0;
			return( FALSE );
		}

		if (sDestination == s->sGridNo)
		{
			return( FALSE );
		}
	}

	if (gubNPCAPBudget)
	{
		ubAPCost = MinAPsToStartMovement( s, usMovementMode );
		if (ubAPCost > gubNPCAPBudget)
		{
			gubNPCAPBudget = 0;
			gubNPCDistLimit = 0;
			return( 0 );
		}
		else
		{
			gubNPCAPBudget -= ubAPCost;
		}
	}

#ifdef COUNT_PATHS
	guiTotalPathChecks++;
#endif

#ifdef VEHICLE

	fMultiTile = ((s->uiStatusFlags & SOLDIER_MULTITILE) != 0);
	if (fMultiTile)
	{
		// Get animation surface...
		// Chris_C... change this to use parameter.....
		usAnimSurface = DetermineSoldierAnimationSurface( s, usMovementMode );
		// Get structure ref...
		pStructureFileRef = GetAnimationStructureRef(s, usAnimSurface, usMovementMode);

		if ( pStructureFileRef )
		{
			//fVehicle = ( (s->uiStatusFlags & SOLDIER_VEHICLE) != 0 );

			fContinuousTurnNeeded = ( ( s->uiStatusFlags & (SOLDIER_MONSTER | SOLDIER_ANIMAL | SOLDIER_VEHICLE) ) != 0 );

			// the classic tank's hull switches its axis at once: no turning sweep,
			// each step checks the footprint of its axis where it starts and ends
			fTwoAxisTank = IsTwoAxisTank(*s);
			if (fTwoAxisTank) fContinuousTurnNeeded = FALSE;

			/*
			if (fVehicle && s->bReverse)
			{
				fReverse = TRUE;
			}*/
			/*
			if (fVehicle || s->ubBodyType == COW || s->ubBodyType == BLOODCAT) // or a vehicle
			{
				fTurnSlow = TRUE;
			}*/
			if ( gfEstimatePath )
			{
				usOKToAddStructID = IGNORE_PEOPLE_STRUCTURE_ID;
			}
			else
			{
				usOKToAddStructID = GetStructureID(s);
			}

		}
		else
		{
			// turn off multitile pathing
			fMultiTile = FALSE;
			fContinuousTurnNeeded = FALSE;
		}

	}
	else
	{
		fContinuousTurnNeeded = FALSE;
	}

#endif

	if (!fContinuousTurnNeeded)
	{
		ubLoopStart = 0;
		ubLoopEnd = 0;
		bLoopState = LOOPING_CLOCKWISE;
	}

	ubCurAPCost = 0;
	queRequests = 2;

	//initialize the path data structures; the other records when they are taken
	FitPathPoolsToMap();
	*pQueueHead  = path_t{};
	*pClosedHead = path_t{};
	pathQ[1]     = path_t{};
	trailTree[0] = trail_t{};

#if defined( PATHAI_VISIBLE_DEBUG )
	if (gfDisplayCoverValues && gfDrawPathPoints)
	{
		gsCoverValue.fill(0x7F7F);
	}
#endif

	bSkipListLevel = 1;
	iSkipListSize = 0;
	iClosedListSize = 0;

	trailTreeNdx=0;

	//set up common info
	if (fCopyPathCosts)
	{
		iOriginationY = (iOrigination / MAPWIDTH);
		iOriginationX = (iOrigination % MAPWIDTH);
	}

	iDestY = (iDestination / MAPWIDTH);
	iDestX = (iDestination % MAPWIDTH);

	// if origin and dest is water, then user wants to stay in water!
	// so, check and set waterToWater flag accordingly
	if (iDestination == NOWHERE)
	{
		iWaterToWater = 0;
	}
	else
	{
		if (ISWATER(gubWorldMovementCosts[iOrigination][0][ubLevel]) &&
			ISWATER(gubWorldMovementCosts[iDestination][0][ubLevel]))
		{
				iWaterToWater = 1;
		}
		else
		{
				iWaterToWater = 0;
		}
	}

	// The cheapest step there is. 0: not known (on roofs), or the way may end before its
	// destination: then the old, much lower estimate
	INT32 const cheapest_step =
		ubLevel != 0 || fCloseGoodEnough || iDestination == NOWHERE ? 0 :
		iWaterToWater ? EASYWATERCOST : std::min(TRAVELCOST_DIRTROAD, TRAVELCOST_PAVEDROAD);

	//setup Q and first path record

	SETLOC( *pQueueHead, iOrigination );
	pQueueHead->usCostSoFar = MAXCOST;
	pQueueHead->bLevel = iMaxSkipListLevel - 1;

	pClosedHead->pNext[0] = pClosedHead;
	pClosedHead->pNext[1] = pClosedHead;

	//setup first path record
	iLocY = iOrigination / MAPWIDTH;
	iLocX = iOrigination % MAPWIDTH;

	SETLOC( pathQ[1], iOrigination );
	pathQ[1].sPathNdx = 0;
	pathQ[1].usCostSoFar = 0;
	if ( fCopyReachable )
	{
		pathQ[1].usCostToGo = 100;
	}
	else
	{
		pathQ[1].usCostToGo = REMAININGCOST( &(pathQ[1]) );
	}
	pathQ[1].usTotalCost = pathQ[1].usCostSoFar + pathQ[1].usCostToGo;
	pathQ[1].usLegDistance = LEGDISTANCE( iLocX, iLocY, iDestX, iDestY );
	pathQ[1].bLevel = 1;
	pQueueHead->pNext[0] = &( pathQ[1] );
	iSkipListSize++;

	trailTreeNdx = 0;
	trailCost[iOrigination] = 0;
	pCurrPtr = pQueueHead->pNext[0];
	pCurrPtr->sPathNdx = trailTreeNdx;
	trailTreeNdx++;


	do
	{
		//remove the first and best path so far from the que
		pCurrPtr = pQueueHead->pNext[0];
		curLoc = pCurrPtr->iLocation;
		curCost = pCurrPtr->usCostSoFar;
		sCurPathNdx = pCurrPtr->sPathNdx;

		// remember the cost used to get here...
		prevCost = gubWorldMovementCosts[trailTree[sCurPathNdx].sGridNo][trailTree[sCurPathNdx].stepDir][ubLevel];

#if defined( PATHAI_VISIBLE_DEBUG )
		if (gfDisplayCoverValues && gfDrawPathPoints)
		{
			if (gsCoverValue[ curLoc ] > 0)
			{
				gsCoverValue[ curLoc ] *= -1;
			}
		}
#endif

#ifdef VEHICLE
		/*
		if (fTurnSlow)
		{
			if (pCurrPtr->pNext[0] == 0)
			{
				if (fReverse)
				{
					ubLastDir = OppositeDirection(s->bDirection);
				}
				else
				{
					ubLastDir = s->bDirection;
				}
				// start prev-to-last dir at same as current (could cause a problem)
				iPrevToLastDir = ubLastDir;
			}
			else
			{
				iPrevToLastDir = trailTree[trailTree[pCurrPtr->sPathNdx].nextLink].dirDelta;
				ubLastDir = trailTree[pCurrPtr->sPathNdx].dirDelta;
			}
		}*/
#endif

		if (gubNPCAPBudget)
		{
			ubCurAPCost = pCurrPtr->ubTotalAPCost;
		}
		if (fCopyReachable && prevCost != TRAVELCOST_FENCE)
		{
			gpWorldLevelData[curLoc].uiFlags |= MAPELEMENT_REACHABLE;
			if (gubBuildingInfoToSet > 0)
			{
				gubBuildingInfo[ curLoc ] = gubBuildingInfoToSet;
			}
		}

		DELQUENODE( pCurrPtr );

		if ( trailCostUsed[curLoc] == gubGlobalPathCount && trailCost[curLoc] < curCost)
			goto NEXTDIR;

		if (fContinuousTurnNeeded)
		{
			if (trailTreeNdx < 2)
			{
				ubLastDir = s->bDirection;
			}
			else if ( trailTree[pCurrPtr->sPathNdx].fFlags & STEP_BACKWARDS )
			{
				ubLastDir = OppositeDirection(trailTree[pCurrPtr->sPathNdx].stepDir);
			}
			else
			{
				ubLastDir = trailTree[pCurrPtr->sPathNdx].stepDir;
			}
			ubLoopStart = ubLastDir;
			ubLoopEnd = ubLastDir;
			bLoopState = LOOPING_CLOCKWISE;
			fCheckedBehind = FALSE;
		}

		//contemplate a new path in each direction
		//for ( ubCnt = ubLoopStart; ubCnt != ubLoopEnd; ubCnt = (ubCnt + iLoopIncrement) % MAXDIR )
		for ( ubCnt = ubLoopStart; ; )
		{

#ifdef VEHICLE
			/*
			if (fTurnSlow)
			{
				if (ubLastDir == iPrevToLastDir)
				{
					if (ubCnt != ubLastDir &&
							ubCnt != OneCDirection(ubLastDir) &&
							ubCnt != OneCCDirection(ubLastDir))
					{
						goto NEXTDIR;
					}
				}
				else
				{
					if ( ubCnt != ubLastDir )
					{
						goto NEXTDIR;
					}
				}
			}*/

			if ( bLoopState == LOOPING_REVERSE )
			{
				ubStructIndex = OppositeDirection(OneCDirection(ubCnt));
			}
			else
			{
				ubStructIndex = OneCDirection(ubCnt);
			}

			pDirStructureRef = pStructureFileRef;
			if (fTwoAxisTank)
			{
				// no diagonal steps (they would drive sideways); the footprint of the
				// step's hull axis
				if (ubCnt & 1) goto NEXTDIR;
				pDirStructureRef = TankHullAxisStructure(s->ubBodyType, TankHullAxisOf(ubCnt));
				if (!pDirStructureRef) goto NEXTDIR;
			}

			if (fMultiTile)
			{
				if ( fContinuousTurnNeeded )
				{
					if ( ubCnt != ubLastDir )
					{
						if (!FootprintFits(*s, curLoc, ubLevel, *pDirStructureRef, ubStructIndex, usOKToAddStructID, false))
						{
							// we have to abort this loop and possibly reset the loop conditions to
							// search in the other direction (if we haven't already done the other dir)
							if (bLoopState == LOOPING_CLOCKWISE)
							{
								ubLoopStart = ubLastDir;
								ubLoopEnd = ubCnt;
								bLoopState = LOOPING_COUNTERCLOCKWISE; // backwards
								// when we go to the bottom of the loop, iLoopIncrement will be added to ubCnt
								// which is good since it avoids duplication of effort
								ubCnt = ubLoopStart;
								goto NEXTDIR;
							}
							else if ( bLoopState == LOOPING_COUNTERCLOCKWISE && !fCheckedBehind )
							{
								// check rear dir
								bLoopState = LOOPING_REVERSE;

								// NB we're stuck with adding 1 to the loop counter down below so configure to accomodate...
								//ubLoopStart = (ubLastDir + (MAXDIR / 2) - 1) % MAXDIR;
								ubLoopStart = OppositeDirection(OneCCDirection(ubLastDir));
								ubLoopEnd = (ubLoopStart + 2) % MAXDIR;
								ubCnt = ubLoopStart;
								fCheckedBehind = TRUE;
								goto NEXTDIR;
							}
							else
							{
								// done
								goto ENDOFLOOP;
							}

						}
					}
				}
				else if ( pDirStructureRef )
				{
					// check to make sure it's okay for us to turn to the new direction in our current tile
					if (!FootprintFits(*s, curLoc, ubLevel, *pDirStructureRef, ubStructIndex, usOKToAddStructID, false))
					{
						goto NEXTDIR;
					}
				}
			}

#endif

			newLoc = curLoc + DirIncrementer[ubCnt];

			if ( newLoc < 0 || newLoc >= GRIDSIZE )
			{
				SLOGW("Path Finding algorithm tried to go out of bounds at {}, in an attempt to find path from {} to {}", newLoc, iOrigination, iDestination);
				goto NEXTDIR;
			}

			if ( fVisitSpotsOnlyOnce && trailCostUsed[newLoc] == gubGlobalPathCount )
			{
				// on a "reachable" test, never revisit locations!
				goto NEXTDIR;
			}


			//if (gpWorldLevelData[newLoc].sHeight != ubLevel)
			//ATE: Movement onto cliffs? Check vs the soldier's gridno height
			// CJC: PREVIOUS LOCATION's height
			if ( gpWorldLevelData[ newLoc ].sHeight != gpWorldLevelData[ curLoc ].sHeight )
			{
				goto NEXTDIR;
			}

			if (gubNPCDistLimit)
			{
				if ( gfNPCCircularDistLimit )
				{
					if (PythSpacesAway( (GridNo) iOrigination, (GridNo) newLoc) > gubNPCDistLimit)
					{
						goto NEXTDIR;
					}
				}
				else
				{
					if (SpacesAway( (GridNo) iOrigination, (GridNo) newLoc) > gubNPCDistLimit)
					{
						goto NEXTDIR;
					}
				}
			}

			// AI check for mines
			if ( gpWorldLevelData[newLoc].uiFlags & MAPELEMENT_ENEMY_MINE_PRESENT && s->bSide != 0)
			{
				goto NEXTDIR;
			}

			/*
			if ( gpWorldLevelData[newLoc].uiFlags & (MAPELEMENT_ENEMY_MINE_PRESENT | MAPELEMENT_PLAYER_MINE_PRESENT) )
			{
				if (s->bSide == 0)
				{
					// For our team, skip a location with a known mines unless it is the end of our
					// path; for others on our side, skip such locations completely;
					if (s->bTeam != OUR_TEAM || newLoc != iDestination)
					{
						if (gpWorldLevelData[newLoc].uiFlags & MAPELEMENT_PLAYER_MINE_PRESENT)
						{
							goto NEXTDIR;
						}
					}
				}
				else
				{
					// For the enemy, always skip known mines
					if (gpWorldLevelData[newLoc].uiFlags & MAPELEMENT_ENEMY_MINE_PRESENT)
					{
						goto NEXTDIR;
					}
				}
			}*/

			//how much is admission to the next tile
			if ( gfPathAroundObstacles )
			{
				nextCost = gubWorldMovementCosts[ newLoc ][ ubCnt ][ ubLevel ];

				//ATE:	Check for differences from reality
				if (nextCost == TRAVELCOST_NOT_STANDING)
				{
					// for path plotting purposes, use the terrain value
					nextCost = gTileTypeMovementCost[ gpWorldLevelData[ newLoc ].ubTerrainID ];
				}
				else if ( nextCost == TRAVELCOST_EXITGRID )
				{
					if (gfPlotPathToExitGrid)
					{
						// replace with terrain cost so that we can plot path, otherwise is obstacle
						nextCost = gTileTypeMovementCost[ gpWorldLevelData[ newLoc ].ubTerrainID ];
					}
				}
				else if ( nextCost == TRAVELCOST_FENCE && fNonFenceJumper )
				{
					goto NEXTDIR;
				}
				else if ( IS_TRAVELCOST_DOOR( nextCost ) )
				{
					fDoorIsObstacleIfClosed = IsDoorObstacleIfClosed(nextCost, newLoc, &iDoorGridNo, &iDoor2GridNo);
					doorState = GetDoorState(iDoorGridNo, fPathingForPlayer);

					if (iDoor2GridNo == -1)
					{ // this travel direction depends on the state of only one door structure
						if ( !(doorState & STRUCTURE_ANYDOOR) )
						{ // door destroyed?
							nextCost = gTileTypeMovementCost[gpWorldLevelData[newLoc].ubTerrainID];
						}
						else
						{
							fDoorIsOpen = doorState & STRUCTURE_OPEN;
							if (doorState & STRUCTURE_GARAGEDOOR && ubCnt & 1 && !fDoorIsOpen)
							{  // cancel diagonal pathfinding through a closed sliding door
								goto NEXTDIR;
							}
						}
					}
					else
					{ // ... or two door structures and it's always diagonal
						door2State = GetDoorState(iDoor2GridNo, fPathingForPlayer);
						if ( !(doorState & STRUCTURE_ANYDOOR) && !(door2State & STRUCTURE_ANYDOOR) )
						{ // both doors destroyed?
							nextCost = gTileTypeMovementCost[gpWorldLevelData[newLoc].ubTerrainID];
						}
						else if ( !(doorState & STRUCTURE_OPEN) || !(door2State & STRUCTURE_OPEN) )
						{ // cancel it if at least one of the doors is closed 
							goto NEXTDIR;
						}
						fDoorIsOpen = TRUE;
					}
					// now determine movement cost... if it hasn't been changed already
					if ( IS_TRAVELCOST_DOOR( nextCost ) )
					{

						if (fDoorIsOpen)
						{
							if (fDoorIsObstacleIfClosed)
							{
								nextCost = gTileTypeMovementCost[ gpWorldLevelData[ newLoc ].ubTerrainID ];
							}
							else
							{
								nextCost = TRAVELCOST_OBSTACLE;
							}
						}
						else
						{
							if (fDoorIsObstacleIfClosed)
							{
								// door is closed and this should be an obstacle, EXCEPT if we are calculating
								// a path for an enemy or NPC with keys
								if ( fPathingForPlayer || ( s && (s->uiStatusFlags & SOLDIER_MONSTER || s->uiStatusFlags & SOLDIER_ANIMAL) ) )
								{
									nextCost = TRAVELCOST_OBSTACLE;
								}
								else
								{
									// have to check if door is locked and NPC does not have keys!
									pDoor = FindDoorInfoAtGridNo( iDoorGridNo );
									if (pDoor)
									{
										if (!pDoor->fLocked || s->bHasKeys)
										{
											// add to AP cost
											if (gubNPCAPBudget)
											{
												fGoingThroughDoor = TRUE;
											}
											nextCost = gTileTypeMovementCost[ gpWorldLevelData[ newLoc ].ubTerrainID ];
										}
										else
										{
											nextCost = TRAVELCOST_OBSTACLE;
										}
									}
									else
									{
										nextCost = gTileTypeMovementCost[ gpWorldLevelData[ newLoc ].ubTerrainID ];
									}
								}
							}
							else
							{
								nextCost = gTileTypeMovementCost[ gpWorldLevelData[ newLoc ].ubTerrainID ];
							}
						}
					}
				}
				else if ( (nextCost == TRAVELCOST_SHORE || nextCost == TRAVELCOST_KNEEDEEP || nextCost == TRAVELCOST_DEEPWATER ) && fNonSwimmer )
				{
					// creatures and animals can't go in water
					nextCost = TRAVELCOST_OBSTACLE;
				}


				// Apr. '96 - moved up be ahead of AP_Budget stuff
				if ( ( nextCost >= NOPASS) ) // || ( nextCost == TRAVELCOST_DOOR ) )
						goto NEXTDIR;

			}
			else
			{
				nextCost = TRAVELCOST_FLAT;
			}

			// if contemplated tile is NOT final dest and someone there, disqualify route
			// when doing a reachable test, ignore all locations with people in them
			if (fPathAroundPeople && ( (newLoc != iDestination) || fCopyReachable) )
			{
				// ATE: ONLY cancel if they are moving.....
				const SOLDIERTYPE* const tgt = WhoIsThere2(newLoc, s->bLevel);
				if (tgt != NULL && tgt != s)
				{
					// Check for movement....
					//if (fTurnBased || tgt->sFinalDestination == tgt->sGridNo || tgt->fDelayedMovement)
					//{
						goto NEXTDIR;
					//}
					//else
					//{
					//	nextCost += 50;
					//}
				}
			}

#ifdef VEHICLE
			if (fMultiTile)
			{
				// vehicle test for obstacles: prevent movement to next tile if
				// a tile covered by the vehicle in that position & direction
				// has an obstacle in it

				// because of the order in which animations are stored (dir 7 first,
				// then 0 1 2 3 4 5 6), we must subtract 1 from the direction
				// ATE: Send in our existing structure ID so it's ignored!

				// (nor where it has already got to for no more than this step would cost
				// at least: that needs no test)
				if (trailCostUsed[newLoc] == gubGlobalPathCount)
				{
					INT32 least = newLoc == iDestination ? 0 :
						iWaterToWater || gfPlotDirectPath ? std::min<INT32>(nextCost, EASYWATERCOST) : nextCost;
					if (ubCnt & 1) least = least * 14 / 10;
					if (curCost + least >= trailCost[newLoc]) goto NEXTDIR;
				}

				if (!FootprintFits(*s, newLoc, ubLevel, *pDirStructureRef, ubStructIndex, usOKToAddStructID, true))
				{
					goto NEXTDIR;
				}

				/*
				// vehicles aren't moving any more....
				if (fVehicle)
				{
					// transmogrify pathing costs for vehicles!
					switch(nextCost)
					{
						case TRAVELCOST_THICK:
							nextCost = TRAVELCOST_GRASS;
							break;
						case TRAVELCOST_SHORE:
						case TRAVELCOST_KNEEDEEP:
						case TRAVELCOST_DEEPWATER:
						//case TRAVELCOST_DOOR:
						case TRAVELCOST_FENCE:
							nextCost = TRAVELCOST_OBSTACLE;
							break;

						default:
							break;
					}
				}
				*/
			}
#endif

			// NEW Apr 21 by Ian: abort if cost exceeds budget
			if (gubNPCAPBudget)
			{
				switch(nextCost)
				{
					case TRAVELCOST_NONE:
						ubAPCost = 0;
						break;

					case TRAVELCOST_DIRTROAD:
					case TRAVELCOST_FLAT:
						ubAPCost = AP_MOVEMENT_FLAT;
						break;
					//case TRAVELCOST_BUMPY:
					case TRAVELCOST_GRASS:
						ubAPCost = AP_MOVEMENT_GRASS;
						break;
					case TRAVELCOST_THICK:
						ubAPCost = AP_MOVEMENT_BUSH;
						break;
					case TRAVELCOST_DEBRIS:
						ubAPCost = AP_MOVEMENT_RUBBLE;
						break;
					case TRAVELCOST_SHORE:
						ubAPCost = AP_MOVEMENT_SHORE; // wading shallow water
						break;
					case TRAVELCOST_KNEEDEEP:
						ubAPCost = AP_MOVEMENT_LAKE; // wading waist/chest deep - very slow
						break;

					case TRAVELCOST_DEEPWATER:
						ubAPCost = AP_MOVEMENT_OCEAN; // can swim, so it's faster than wading
						break;

					//case TRAVELCOST_DOOR:
					//	ubAPCost = AP_MOVEMENT_FLAT;
					//	break;

					case TRAVELCOST_FENCE:
						ubAPCost = AP_JUMPFENCE;

						/*
						if ( sSwitchValue == TRAVELCOST_FENCE )
						{
							sPoints += sTileCost;

							// If we are changeing stance ( either before or after getting there....
							// We need to reflect that...
							switch(usMovementMode)
							{
								case RUNNING:
								case WALKING :

									// Add here cost to go from crouch to stand AFTER fence hop....
									// Since it's AFTER.. make sure we will be moving after jump...
									if ( ( ubCnt + 2 ) < iLastGrid )
									{
										sPoints += AP_CROUCH;
									}
									break;

								case SWATTING:

									// Add cost to stand once there BEFORE....
									sPoints += AP_CROUCH;
									break;

								case CRAWLING:

									// Can't do it here.....
									break;

							}
						}*/

						break;

					case TRAVELCOST_OBSTACLE:
					default:
						goto NEXTDIR; // Cost too much to be considered!
				}


				// don't make the mistake of adding directly to
				// ubCurAPCost, that must be preserved for remaining dirs!
				if (ubCnt & 1)
				{
					ubAPCost = (ubAPCost * 14) / 10;
				}

				usMovementModeToUseForAPs = usMovementMode;

				// ATE: if water, force to be walking always!
				if ( nextCost == TRAVELCOST_SHORE || nextCost == TRAVELCOST_KNEEDEEP ||
					nextCost == TRAVELCOST_DEEPWATER )
				{
					usMovementModeToUseForAPs = WALKING;
				}

				// adjust AP cost for movement mode
				switch( usMovementModeToUseForAPs )
				{
					case RUNNING:
					case ADULTMONSTER_WALKING:
						// save on casting
						ubAPCost = ubAPCost * 10 / ( (UINT8) (RUNDIVISOR * 10));
						//ubAPCost = (INT16)(((DOUBLE)sTileCost) / RUNDIVISOR );break;
						break;
					case WALKING:
					case ROBOT_WALK:
						ubAPCost = (ubAPCost + WALKCOST);
						break;
					case SWATTING:
						ubAPCost = (ubAPCost + SWATCOST);
						break;
					case CRAWLING:
						ubAPCost = (ubAPCost + CRAWLCOST);
						break;
				}

				if (nextCost == TRAVELCOST_FENCE)
				{
					switch( usMovementModeToUseForAPs )
					{
						case RUNNING:
						case WALKING :
							// Here pessimistically assume the path will continue after hopping the fence
							ubAPCost += AP_CROUCH;
							break;

						case SWATTING:

							// Add cost to stand once there BEFORE jumping....
							ubAPCost += AP_CROUCH;
							break;

						case CRAWLING:

							// Can't do it here.....
							goto NEXTDIR;
					}
				}
				else if (nextCost == TRAVELCOST_NOT_STANDING)
				{
					switch(usMovementModeToUseForAPs)
					{
						case RUNNING:
						case WALKING :
							// charge crouch APs for ducking head!
							ubAPCost += AP_CROUCH;
							break;

						default:
							break;
					}
				}
				else if (fGoingThroughDoor)
				{
					if (fPathingForPlayer)
					{
						ubAPCost += doorAPs[s->ubDoorHandleCode];
					}
					else
					{
						ubAPCost += doorAPs[HANDLE_DOOR_OPEN];
					}
					fGoingThroughDoor = FALSE;
				}


				ubNewAPCost = ubCurAPCost + ubAPCost;


				if (ubNewAPCost > gubNPCAPBudget)
				goto NEXTDIR;

			}

			if ( fCloseGoodEnough )
			{
				if ( PythSpacesAway( (GridNo)newLoc, sDestination ) <= sClosePathLimit )
				{
					// stop the path here!
					iDestination = newLoc;
					sDestination = (GridNo) newLoc;
					fCloseGoodEnough = FALSE;
				}
			}
			//make the destination look very attractive
			if (newLoc == iDestination)
				nextCost = 0;
			else
				if (gfPlotDirectPath && nextCost < NOPASS)
					nextCost = TRAVELCOST_FLAT;

			// make water cost attractive for water to water paths
			if (iWaterToWater)
			{
				if (ISWATER(prevCost))
					prevCost = EASYWATERCOST;
				if (ISWATER(nextCost))
					nextCost = EASYWATERCOST;
			}

			// NOTE: on September 24, 1997, Chris went back to a diagonal bias system
			if (ubCnt & 1)
			{
				// moving on a diagonal
				nextCost = nextCost * 14 / 10;
			}

			if ( bLoopState == LOOPING_REVERSE)
			{
				// penalize moving backwards to encourage turning sooner
				nextCost += 50;
			}

			// the classic tank: a step on the other hull axis costs extra, so the
			// route turns the hull as seldom as it can (docs/tank-two-axis-driving-plan.md, D2)
			if (fTwoAxisTank)
			{
				UINT8 const ubPrevAxis = curLoc == iOrigination ? s->ubHullAxis :
					TankHullAxisOf(trailTree[pCurrPtr->sPathNdx].stepDir);
				if (TankHullAxisOf(ubCnt) != ubPrevAxis) nextCost += TANK_HULL_TURN_PATH_COST;
			}

			newTotCost = curCost + nextCost;

			// have we found a path to the current location that
			// costs less than the best so far to the same location?
			if (trailCostUsed[newLoc] != gubGlobalPathCount || newTotCost < trailCost[newLoc])
			{

				#if defined( PATHAI_VISIBLE_DEBUG )
				if (gfDisplayCoverValues && gfDrawPathPoints)
				{
					if (gsCoverValue[newLoc] == 0x7F7F)
					{
						gsCoverValue[newLoc] = usCounter++;
					}
					/*
					else if (gsCoverValue[newLoc] >= 0)
					{
						gsCoverValue[newLoc]++;
					}
					else
					{
						gsCoverValue[newLoc]--;
					}*/
				}
				#endif

				//NEWQUENODE;
				//{
				if (queRequests<QPOOLNDX)
				{
					pNewPtr = &pathQ[queRequests];
					queRequests++;
					*pNewPtr = path_t{};
					pNewPtr->bLevel = RandomSkipListLevel();
				}
				else if (iClosedListSize > 0)
				{
					pNewPtr = pClosedHead->pNext[0];
					pClosedHead->pNext[0] = pNewPtr->pNext[0];
					iClosedListSize--;
					queRequests++;
					std::fill_n(pNewPtr->pNext, ABSMAX_SKIPLIST_LEVEL, nullptr);
					pNewPtr->bLevel = RandomSkipListLevel();
				}
				else
				{
					pNewPtr = NULL;
				}
				//}

				if (pNewPtr == NULL)
				{
					#ifdef COUNT_PATHS
					guiFailedPathChecks++;
					#endif
					gubNPCAPBudget = 0;
					gubNPCDistLimit = 0;
					return(0);
				}

				//make new path to current location
				trailTree[trailTreeNdx].nextLink = sCurPathNdx;
				trailTree[trailTreeNdx].stepDir = ubCnt;
				if ( bLoopState == LOOPING_REVERSE )
				{
					trailTree[trailTreeNdx].fFlags = STEP_BACKWARDS;
				}
				else
				{
					trailTree[trailTreeNdx].fFlags = 0;
				}
				trailTree[trailTreeNdx].sGridNo = (GridNo) newLoc;
				pNewPtr->sPathNdx = trailTreeNdx;
				trailTreeNdx++;

				if (trailTreeNdx >= iMaxTrailTree)
				{
					#ifdef COUNT_PATHS
					guiFailedPathChecks++;
					#endif
					gubNPCAPBudget = 0;
					gubNPCDistLimit = 0;
					return(0);
				}

				iLocY = newLoc / MAPWIDTH;
				iLocX = newLoc % MAPWIDTH;
				SETLOC( *pNewPtr, newLoc );
				pNewPtr->usCostSoFar = newTotCost;
				if ( fCopyReachable )
				{
					pNewPtr->usCostToGo = 100;
				}
				else
				{
					pNewPtr->usCostToGo = REMAININGCOST(pNewPtr);
				}

				pNewPtr->usTotalCost = newTotCost + pNewPtr->usCostToGo;
				pNewPtr->usLegDistance = LEGDISTANCE( iLocX, iLocY, iDestX, iDestY );

				if (gubNPCAPBudget)
				{
					//save the AP cost so far along this path
					pNewPtr->ubTotalAPCost = ubNewAPCost;
					// update the AP costs in the AI array of path costs if necessary...
					if (fCopyPathCosts)
					{
						iX = AI_PATHCOST_RADIUS + iLocX - iOriginationX;
						iY = AI_PATHCOST_RADIUS + iLocY - iOriginationY;
						gubAIPathCosts[iX][iY] = ubNewAPCost;
					}
				}

				//update the trail map to reflect the newer shorter path
				trailCost[newLoc] = newTotCost;
				trailCostUsed[newLoc] = gubGlobalPathCount;

				//do a sorted que insert of the new path
				// COMMENTED OUT TO DO BOUNDS CHECKER CC JAN 18 99
				//QUEINSERT(pNewPtr);
				//#define SkipListInsert( pNewPtr )
				{
					pCurr = pQueueHead;
					uiCost = TOTALCOST( pNewPtr );
					std::fill_n(pUpdate, MAX_SKIPLIST_LEVEL, nullptr);
					for (iCurrLevel = bSkipListLevel - 1; iCurrLevel >= 0; iCurrLevel--)
					{
						pNext = pCurr->pNext[iCurrLevel];
						while (pNext)
						{
							if ( uiCost > TOTALCOST( pNext ) || (uiCost == TOTALCOST( pNext ) && FARTHER( pNewPtr, pNext ) ) )
							{
								pCurr = pNext;
								pNext = pCurr->pNext[iCurrLevel];
							}
							else
							{
								break;
							}
						}
						pUpdate[iCurrLevel] = pCurr;
					}
					pCurr = pCurr->pNext[0];
					for (iCurrLevel = 0; iCurrLevel < pNewPtr->bLevel; iCurrLevel++)
					{
						if (!(pUpdate[iCurrLevel]))
						{
							break;
						}
						pNewPtr->pNext[iCurrLevel] = pUpdate[iCurrLevel]->pNext[iCurrLevel];
						pUpdate[iCurrLevel]->pNext[iCurrLevel] = pNewPtr;
					}
					iSkipListSize++;
					if (bSkipListLevel < ABSMAX_SKIPLIST_LEVEL && iSkipListSize > iSkipListLevelLimit[bSkipListLevel])
					{
						pCurr = pQueueHead;
						pNext = pQueueHead->pNext[bSkipListLevel - 1];
						while( pNext )
						{
							if (pNext->bLevel > bSkipListLevel)
							{
								pCurr->pNext[bSkipListLevel] = pNext;
								pCurr = pNext;
							}
							pNext = pNext->pNext[bSkipListLevel - 1];
						}
						pCurr->pNext[bSkipListLevel] = pNext;
						bSkipListLevel++;
					}
				}

#ifdef PATHAI_SKIPLIST_DEBUG
					// print out contents of queue
					{
						INT8  bTemp;
						ST::string zTempString;
						ST::string zTS;
						pCurr = pQueueHead;
						INT32 iLoop = 0;
						while( pCurr )
						{
							zTS = ST::format("\t{d}", pCurr->sPathNdx);
							if (pCurr == pNewPtr)
							{
								zTS += "*";
							}
							zTempString += zTS;
							pCurr = pCurr->pNext[0];
							iLoop++;
							if (iLoop > 50)
							{
								break;
							}
						}
						SLOGD(zTempString.c_str());


						zTempString = "";
						pCurr = pQueueHead;
						iLoop = 0;
						while( pCurr )
						{
							zTS = ST::format("\t{d}", pCurr->bLevel);
							zTempString += zTS;
							pCurr = pCurr->pNext[0];
							iLoop++;
							if (iLoop > 50)
							{
								break;
							}
						}
						SLOGD(zTempString.c_str());

						zTempString = "";
						bTemp = pQueueHead->bLevel;
						pCurr = pQueueHead;
						iLoop = 0;
						while( pCurr )
						{
							bTemp = pQueueHead->bLevel;
							while ( pCurr->pNext[ bTemp - 1 ] == NULL )
							{
								bTemp--;
							}
							zTS = ST::format("\t{d}", bTemp);
							zTempString += zTS;
							pCurr = pCurr->pNext[0];
							iLoop++;
							if (iLoop > 50)
							{
								break;
							}
						}
						SLOGD(zTempString.c_str());
						SLOGD("------" );
					}
#endif

			}

NEXTDIR:
			if (bLoopState == LOOPING_CLOCKWISE) // backwards
			{
				ubCnt = OneCCDirection(ubCnt);
			}
			else
			{
				ubCnt = OneCDirection(ubCnt);
			}
			if ( ubCnt == ubLoopEnd )
			{
ENDOFLOOP:
				break;
			}
			else if (fContinuousTurnNeeded && ubCnt == OppositeDirection(ubLoopStart))
			{
				fCheckedBehind = TRUE;
			}
		}
	}
	while (pathQNotEmpty && pathNotYetFound);


	#if defined( PATHAI_VISIBLE_DEBUG )
		if (gfDisplayCoverValues && gfDrawPathPoints)
		{
			SetRenderFlags( RENDER_FLAG_FULL );
			if ( guiCurrentScreen == GAME_SCREEN )
			{
				RenderWorld();
				RenderCoverDebug( );
				InvalidateScreen( );
				RefreshScreen();
			}
		}
	#endif


	// work finished. Did we find a path?
	if (pathQNotEmpty && pathFound)
	{
		INT32 z,_z,_nextLink; //,tempgrid;

		_z=0;
		z = pQueueHead->pNext[0]->sPathNdx;

		while (z)
		{
			_nextLink = trailTree[z].nextLink;
			trailTree[z].nextLink = _z;
			_z = z;
			z = _nextLink;
		}

		// if this function was called because a solider is about to embark on an actual route
		// (as opposed to "test" path finding (used by cursor, etc), then grab all pertinent
		// data and copy into soldier's database
		if (bCopy == COPYROUTE)
		{
			z=_z;

			for (ubCnt=0; z && (ubCnt < MAX_PATH_LIST_SIZE); ubCnt++)
			{
				s->ubPathingData[ubCnt] = trailTree[z].stepDir;

				z = trailTree[z].nextLink;
			}

			s->ubPathIndex = 0;
			s->ubPathDataSize  = ubCnt;

		}
		else if (bCopy == NO_COPYROUTE)
		{

			z=_z;
			UINT16 iCnt;
			// (no more steps than the UINT8 returned can count: of a longer way the first ones)
			for (iCnt = 0; z != 0 && iCnt < lengthof(guiPathingData) - 1; iCnt++)
			{
				guiPathingData[ iCnt ] = trailTree[z].stepDir;

				z = trailTree[z].nextLink;
			}
			ubCnt = iCnt;
			giPathDataSize = ubCnt;

		}

		#if defined( PATHAI_VISIBLE_DEBUG )
		if (gfDisplayCoverValues && gfDrawPathPoints)
		{
			SetRenderFlags( RENDER_FLAG_FULL );
			RenderWorld();
			RenderCoverDebug( );
			InvalidateScreen( );
			RefreshScreen();
		}
		#endif


		// return path length : serves as a "successful" flag and a path length counter
		#ifdef COUNT_PATHS
		guiSuccessfulPathChecks++;
		#endif
		gubNPCAPBudget = 0;
		gubNPCDistLimit = 0;

		//TEMP:  This is returning zero when I am generating edgepoints, so I am force returning 1 until
		//       this is fixed?
		if( gfGeneratingMapEdgepoints )
		{
			return TRUE;
		}


		return(ubCnt);
	}

	#ifdef COUNT_PATHS
	if (fCopyReachable)
	{
		// actually this is a success
		guiSuccessfulPathChecks++;
	}
	else
	{
		guiUnsuccessfulPathChecks++;
	}
	#endif

	// failed miserably, report...
	gubNPCAPBudget = 0;
	gubNPCDistLimit = 0;
	return(0);
}

void GlobalReachableTest( GridNo sStartGridNo )
{
	SOLDIERTYPE s;

	s = SOLDIERTYPE{};
	s.sGridNo = sStartGridNo;
	s.bLevel = 0;
	s.bTeam = 1;

	//reset the flag for gridno's
	FOR_EACH_WORLD_TILE(i)
	{
		i->uiFlags &= ~MAPELEMENT_REACHABLE;
	}

	gfWholeMapSearch = true;
	FindBestPath( &s, NOWHERE, 0, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
	gfWholeMapSearch = false;
}

void LocalReachableTest( GridNo sStartGridNo, INT8 bRadius )
{
	SOLDIERTYPE s;
	INT32 iCurrentGridNo = 0;
	INT32 iX, iY;

	s = SOLDIERTYPE{};
	s.sGridNo = sStartGridNo;

	//if we are moving on the gorund level
	if( gsInterfaceLevel == I_ROOF_LEVEL )
	{
		s.bLevel = 1;
	}
	else
	{
		s.bLevel = 0;
	}

	s.bTeam = OUR_TEAM;

	//reset the flag for gridno's
	for ( iY = -bRadius; iY <= bRadius; iY++ )
	{
		for ( iX = -bRadius; iX <= bRadius; iX++ )
		{
			iCurrentGridNo = sStartGridNo + iX + iY * MAXCOL;
			if (iCurrentGridNo >= 0 && iCurrentGridNo < WORLD_MAX)
			{
				gpWorldLevelData[ iCurrentGridNo ].uiFlags &= ~( MAPELEMENT_REACHABLE );
			}
		}
	}

	// set the dist limit
	gubNPCDistLimit = bRadius;
	// make the function call
	FindBestPath( &s, NOWHERE, s.bLevel, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
	// reset dist limit
	gubNPCDistLimit = 0;
}

void GlobalItemsReachableTest( GridNo sStartGridNo1, GridNo sStartGridNo2 )
{
	SOLDIERTYPE s;

	s = SOLDIERTYPE{};
	s.sGridNo = sStartGridNo1;
	s.bLevel = 0;
	s.bTeam = 1;

	//reset the flag for gridno's
	FOR_EACH_WORLD_TILE(i)
	{
		i->uiFlags &= ~MAPELEMENT_REACHABLE;
	}

	gfWholeMapSearch = true;
	FindBestPath( &s, NOWHERE, 0, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
	if ( sStartGridNo2 != NOWHERE )
	{
		s.sGridNo = sStartGridNo2;
		FindBestPath( &s, NOWHERE, 0, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
	}
	gfWholeMapSearch = false;
}

void RoofReachableTest( GridNo sStartGridNo, UINT8 ubBuildingID )
{
	SOLDIERTYPE s;

	s = SOLDIERTYPE{};
	s.sGridNo = sStartGridNo;
	s.bLevel = 1;
	s.bTeam = 1;

	gubBuildingInfoToSet = ubBuildingID;

	gfWholeMapSearch = true;
	// (people on the roof don't divide it: it is also looked at during the game)
	FindBestPath( &s, NOWHERE, 1, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
	gfWholeMapSearch = false;

	// set start position to reachable since path code sets it unreachable
	gpWorldLevelData[ sStartGridNo ].uiFlags |= MAPELEMENT_REACHABLE;

	// reset building variable
	gubBuildingInfoToSet = 0;
}


void ErasePath()
{
	INT16 iCnt;

	// NOTE: This routine must be called BEFORE anything happens that changes
	//       a merc's gridno, else the....

	//EraseAPCursor();

	if ( gfUIHandleShowMoveGrid )
	{
		gfUIHandleShowMoveGrid = FALSE;

		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS4);
		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS9);
		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS2);
		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS13);
		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS15);
		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS19);
		RemoveTopmost(gsUIHandleShowMoveGridLocation, FIRSTPOINTERS20);
	}

	if (!gusPathShown)
	{
		//OldPath = FALSE;
		return;
	}


	//if (OldPath > 0 && !eraseOldOne)
	//   return;

	//OldPath = FALSE;



	gusPathShown = FALSE;


	for (iCnt=0; iCnt < giPlotCnt; iCnt++)
	{
		//Grid[PlottedPath[cnt]].fstep = 0;

		RemoveAllObjectsOfTypeRange( guiPlottedPath[iCnt], FOOTPRINTS, FOOTPRINTS );

		RemoveAllOnRoofsOfTypeRange( guiPlottedPath[iCnt], FOOTPRINTS, FOOTPRINTS );

		//RemoveAllObjectsOfTypeRange( guiPlottedPath[iCnt], FIRSTPOINTERS, FIRSTPOINTERS );
	}

	//for (cnt=0; cnt < GRIDSIZE; cnt++)
	//	Grid[cnt].fstep = 0;

	giPlotCnt = 0;
	std::fill_n(guiPlottedPath, 256, 0);
}


INT16 PlotPath(SOLDIERTYPE* const pSold, const GridNo sDestGridno, const INT8 bCopyRoute, const INT8 bPlot, const UINT16 usMovementMode, const INT16 sAPBudget)
{
	INT16 sTileCost,sPoints=0,sAnimCost=0;
	GridNo sTempGrid;
	INT16 sPointsWalk=0,sPointsCrawl=0,sPointsRun=0,sPointsSwat=0;
	INT16 sExtraCostStand,sExtraCostSwat,sExtraCostCrawl;
	INT32 iCnt;
	INT16 sFootOrderIndex;
	INT16 sSwitchValue;
	INT16 sFootOrder[5] = {
		GREENSTEPSTART,
		PURPLESTEPSTART,
		BLUESTEPSTART,
		ORANGESTEPSTART,
		REDSTEPSTART
	};
	UINT16 usTileNum;
	LEVELNODE *pNode;
	UINT16 usMovementModeToUseForAPs;
	BOOLEAN bIgnoreNextCost = FALSE;
	GridNo  sTestGridno;

	if ( bPlot && gusPathShown )
	{
		ErasePath();
	}

	gusAPtsToMove = 0;
	sTempGrid = (GridNo) pSold->sGridNo;

	sFootOrderIndex = 0;


	//gubNPCMovementMode = (UINT8) usMovementMode;
	// distance limit to reduce the cost of plotting a path to a location we can't reach

	// For now, use known hight adjustment
	if (gfRecalculatingExistingPathCost ||
		FindBestPath(pSold, sDestGridno, (INT8)pSold->bLevel, usMovementMode, bCopyRoute, 0 ))
	{
		// if soldier would be STARTING to run then he pays a penalty since it takes time to
		// run full speed
		if (pSold->usAnimState != RUNNING)
		{
			// for estimation purposes, always pay penalty
			sPointsRun = AP_START_RUN_COST;
		}

		// Add to points, those needed to start from different stance!
		sPoints += MinAPsToStartMovement( pSold, usMovementMode );


		// We should reduce points for starting to run if first tile is a fence...
		sTestGridno  = NewGridNo(pSold->sGridNo, DirectionInc( guiPathingData[0]));
		if ( gubWorldMovementCosts[ sTestGridno ][ guiPathingData[0] ][ pSold->bLevel] == TRAVELCOST_FENCE )
		{
			if ( usMovementMode == RUNNING && pSold->usAnimState != RUNNING )
			{
				sPoints -= AP_START_RUN_COST;
			}
		}

		// FIRST, add up "startup" additional costs - such as intermediate animations, etc.
		//switch(pSold->usAnimState)
		//{
		//	case START_AID:
		//	case GIVING_AID:
		//		sAnimCost = AP_STOP_FIRST_AID;
		//		break;
		//	case TWISTOMACH:
		//	case COLLAPSED:
		//		sAnimCost = AP_GET_UP;
		//		break;
		//	case TWISTBACK:
		//	case UNCONSCIOUS:
		//		sAnimCost = (AP_ROLL_OVER+AP_GET_UP);
		//		break;
		//	case CROUCHING:
		//		if (usMovementMode == WALKING || usMovementMode == RUNNING)
		//			sAnimCost = AP_CROUCH;
		//		break;
		//}


		sPoints += sAnimCost;
		gusAPtsToMove += sAnimCost;

		const INT32 iLastGrid = giPathDataSize;
		for ( iCnt=0; iCnt < iLastGrid; iCnt++ )
		{
			sExtraCostStand = 0;
			sExtraCostSwat = 0;
			sExtraCostCrawl = 0;

			sTempGrid  = NewGridNo(sTempGrid, DirectionInc( guiPathingData[iCnt]));

			// Get switch value...
			sSwitchValue = gubWorldMovementCosts[ sTempGrid ][ guiPathingData[iCnt] ][ pSold->bLevel];

			// get the tile cost for that tile based on WALKING
			sTileCost = TerrainActionPoints( pSold, sTempGrid, guiPathingData[iCnt], pSold->bLevel );

			usMovementModeToUseForAPs = usMovementMode;

			// ATE - MAKE MOVEMENT ALWAYS WALK IF IN WATER
			if (gpWorldLevelData[sTempGrid].ubTerrainID == DEEP_WATER ||
				gpWorldLevelData[sTempGrid].ubTerrainID == MED_WATER ||
				gpWorldLevelData[sTempGrid].ubTerrainID == LOW_WATER)
			{
				usMovementModeToUseForAPs = WALKING;
			}

			if ( bIgnoreNextCost )
			{
				bIgnoreNextCost = FALSE;
			}
			else
			{
				// ATE: If we have a 'special cost, like jump fence...
				if ( sSwitchValue == TRAVELCOST_FENCE )
				{
					sPoints += sTileCost;

					bIgnoreNextCost = TRUE;

					// If we are changeing stance ( either before or after getting there....
					// We need to reflect that...
					switch( usMovementModeToUseForAPs )
					{
						case RUNNING:
						case WALKING:
							// Add here cost to go from crouch to stand AFTER fence hop....
							// Since it's AFTER.. make sure we will be moving after jump...
							if ( ( iCnt + 2 ) < iLastGrid )
							{
								sExtraCostStand += AP_CROUCH;

								// ATE: if running, charge extra point to srart again
								if ( usMovementModeToUseForAPs== RUNNING )
								{
									sExtraCostStand++;
								}

								sPoints += sExtraCostStand;
							}
							break;

						case SWATTING:
							// Add cost to stand once there BEFORE....
							sExtraCostSwat += AP_CROUCH;
							sPoints += sExtraCostSwat;
							break;

						case CRAWLING:
							// Can't do it here.....
							break;

				}
			}
			else if (sTileCost > 0)
			{
				// else, movement is adjusted based on mode...

				if (sSwitchValue == TRAVELCOST_NOT_STANDING)
				{
					switch( usMovementModeToUseForAPs )
					{
						case RUNNING:
						case WALKING :
							// charge crouch APs for ducking head!
							sExtraCostStand += AP_CROUCH;
							break;

						default:
							break;
					}
				}

				// so, then we must modify it for other movement styles and accumulate
				switch( usMovementModeToUseForAPs )
				{
					case RUNNING:
						sPoints += (INT16)((DOUBLE)(sTileCost) / RUNDIVISOR) + sExtraCostStand;	break;
					case WALKING :
						sPoints += (sTileCost + WALKCOST) + sExtraCostStand;
						break;
					case SWATTING:
						sPoints += (sTileCost + SWATCOST) + sExtraCostSwat;
						break;
					case CRAWLING:
						sPoints += (sTileCost + CRAWLCOST) + sExtraCostCrawl;
						break;
					default:
						sPoints += sTileCost;
						break;
				}
			}
		}

			// THIS NEXT SECTION ONLY NEEDS TO HAPPEN FOR CURSOR UI FEEDBACK, NOT ACTUAL COSTING

			if (bPlot && (gTacticalStatus.uiFlags & INCOMBAT)) // OR USER OPTION ON... ***)
			{
				// ATE; TODO: Put stuff in here to allow for fact of costs other than movement ( jump fence, open door )

				// store WALK cost
				sPointsWalk += (sTileCost + WALKCOST) + sExtraCostStand;

				// now get cost as if CRAWLING
				sPointsCrawl += (sTileCost + CRAWLCOST) + sExtraCostCrawl;

				// now get cost as if SWATTING
				sPointsSwat += (sTileCost + SWATCOST) + sExtraCostSwat;

				// now get cost as if RUNNING
				sPointsRun += (INT16)((DOUBLE)(sTileCost) / RUNDIVISOR) + sExtraCostStand;
			}

			if ( iCnt == 0 && bPlot )
			{
				gusAPtsToMove = sPoints;

				giPlotCnt = 0;

			}


			//if (gTacticalStatus.uiFlags & INCOMBAT) // OR USER OPTION "show paths" ON... ***
			{
				if (bPlot && iCnt < iLastGrid - 1 && giPlotCnt < static_cast<INT32>(lengthof(guiPlottedPath)))
				{
					guiPlottedPath[giPlotCnt++] = sTempGrid;

					// we need a footstep graphic ENTERING the next tile

					// get the direction
					usTileNum = (UINT16) guiPathingData[iCnt] + 2;
					if (usTileNum > 8)
					{
						usTileNum = 1;
					}

					// Are we a vehicle?
					if ( pSold->uiStatusFlags & SOLDIER_VEHICLE )
					{
						// did we exceed WALK cost? (the walking cost, which its move
						// is charged -- not the crouched one, 1 AP more a tile)
						if ( sPointsWalk > sAPBudget)
						{
							sFootOrderIndex = 4;
						}
						else
						{
							sFootOrderIndex = 3;
						}
					}
					else
					{
						// did we exceed CRAWL cost?
						if (sFootOrderIndex == 0 && sPointsCrawl > sAPBudget)
						{
							sFootOrderIndex++;
						}

						// did we exceed WALK cost?
						if (sFootOrderIndex == 1 && sPointsSwat > sAPBudget)
						{
							sFootOrderIndex++;
						}

						// did we exceed SWAT cost?
						if (sFootOrderIndex == 2 && sPointsWalk > sAPBudget)
						{
							sFootOrderIndex++;
						}

						// did we exceed RUN cost?
						if (sFootOrderIndex == 3 && sPointsRun > sAPBudget)
						{
							sFootOrderIndex++;
						}
					}

					UINT16 usTileIndex;
					usTileIndex = GetTileIndexFromTypeSubIndex(FOOTPRINTS, usTileNum);

					// Adjust based on what mode we are in...
					if (!(gTacticalStatus.uiFlags & INCOMBAT))
					{
						// find out which color we're using
						usTileIndex += sFootOrder[ 4 ];
					}
					else // turn based
					{
						// find out which color we're using
						usTileIndex += sFootOrder[sFootOrderIndex];
					}


					/*
					if ( sPoints <= sAPBudget)
					{
						// find out which color we're using
						usTileIndex += sFootOrder[sFootOrderIndex];
					}
					else
					{
						// use red footprints ( offset by 16 )
						usTileIndex += REDSTEPSTART;
					}*/

					if ( pSold->bLevel == 0 )
					{
						pNode = AddObjectToTail(sTempGrid, usTileIndex );
						pNode->ubShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->ubNaturalShadeLevel=DEFAULT_SHADE_LEVEL;
					}
					else
					{
						pNode = AddOnRoofToTail(sTempGrid, usTileIndex );
						pNode->ubShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->ubNaturalShadeLevel=DEFAULT_SHADE_LEVEL;
					}



					// we need a footstep graphic LEAVING this tile

					// get the direction using the NEXT tile (thus iCnt+1 as index)
					usTileNum = (UINT16) guiPathingData[iCnt + 1] + 2;
					if (usTileNum > 8)
					{
						usTileNum = 1;
					}


					// this is a LEAVING footstep which is always the second set of 8
					usTileNum += 8;

					usTileIndex = GetTileIndexFromTypeSubIndex(FOOTPRINTS, usTileNum);

					// Adjust based on what mode we are in...
					if (!(gTacticalStatus.uiFlags & INCOMBAT))
					{
						// find out which color we're using
						usTileIndex += sFootOrder[ 4 ];
					}
					else // turnbased
					{
						// find out which color we're using
						usTileIndex += sFootOrder[sFootOrderIndex];
					}



					if ( pSold->bLevel == 0 )
					{
						pNode = AddObjectToTail(sTempGrid, usTileIndex );
						pNode->ubShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->ubNaturalShadeLevel=DEFAULT_SHADE_LEVEL;
					}
					else
					{
						pNode = AddOnRoofToTail(sTempGrid, usTileIndex );
						pNode->ubShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->ubNaturalShadeLevel=DEFAULT_SHADE_LEVEL;
					}
				}

			} // end of if turn based or real-time user option "show paths" on...
		}

		if ( bPlot )
		{
			gusPathShown = TRUE;
		}

	} // end of found a path

	// reset distance limit
	gubNPCDistLimit = 0;

	return(sPoints);
}


// One of the two footprints of a tile of a flight, on the roof where one is seen
static void AddFlightFootprint(GridNo const grid, UINT16 const number, UINT16 const colour)
{
	UINT16 const idx = GetTileIndexFromTypeSubIndex(FOOTPRINTS, number) + colour;
	LEVELNODE const* roof = gpWorldLevelData[grid].pRoofHead;
	while (roof && roof->uiFlags & LEVELNODE_HIDDEN) roof = roof->pNext;
	LEVELNODE* const n = roof ? AddOnRoofToTail(grid, idx) : AddObjectToTail(grid, idx);
	n->ubShadeLevel        = DEFAULT_SHADE_LEVEL;
	n->ubNaturalShadeLevel = DEFAULT_SHADE_LEVEL;
}


// A helicopter in the air has no path: the straight way over everything, marked as the
// others' (docs/ah-64d-apache-pipeline-plan.md, G4). Its AP, at least 1 (0: no way).
static INT16 PlotFlight(SOLDIERTYPE const& s, GridNo const to, bool const plot, INT16 const ap_budget)
{
	if (to == s.sGridNo || !GridNoOnVisibleWorldTile(to)) return 0;
	INT16 const cost = std::max<INT16>(HelicopterFlightAP(s, to), 1);
	if (!plot) return cost;

	if (gusPathShown) ErasePath();
	gusAPtsToMove = cost;
	giPlotCnt     = 0;
	UINT16 const colour = !(gTacticalStatus.uiFlags & INCOMBAT) || cost > ap_budget ? REDSTEPSTART : ORANGESTEPSTART;
	// a footprint's number by its direction; those that leave a tile come 8 later
	auto const number = [](GridNo const from, GridNo const next) -> UINT16
	{
		// (this function counts from its first tile to its second, whatever its name says)
		UINT16 const n = GetDirectionToGridNoFromGridNo(from, next) + 2;
		return n > 8 ? 1 : n;
	};
	std::vector<GridNo> const tiles = HelicopterLineTiles(s.sGridNo, to);
	GridNo last = s.sGridNo;
	for (size_t i = 0; i + 1 < tiles.size() && giPlotCnt < INT32(lengthof(guiPlottedPath)); ++i)
	{
		GridNo const g = tiles[i];
		guiPlottedPath[giPlotCnt++] = g;
		AddFlightFootprint(g, number(last, g), colour);
		AddFlightFootprint(g, number(g, tiles[i + 1]) + 8, colour);
		last = g;
	}
	gusPathShown = TRUE;
	return cost;
}


INT16 UIPlotPath(SOLDIERTYPE* const pSold, const GridNo sDestGridno, const INT8 bCopyRoute, INT8 bPlot, const UINT16 usMovementMode, const INT16 sAPBudget)
{
	if (HelicopterFlies(*pSold))
	{
		return PlotFlight(*pSold, sDestGridno, bPlot || gGameSettings.fOptions[TOPTION_ALWAYS_SHOW_MOVEMENT_PATH], sAPBudget);
	}

	// This function is specifically for UI calls to the pathing routine, to
	// check whether the shift key is pressed, etc.

	if ( _KeyDown( SHIFT ) )
	{
		gfPlotDirectPath = TRUE;
	}

	// If we are on the same level as the interface level, continue, else return
	if ( pSold->bLevel != gsInterfaceLevel )
	{
		return( 0 );
	}

	if ( gGameSettings.fOptions[ TOPTION_ALWAYS_SHOW_MOVEMENT_PATH ] )
	{
		bPlot = TRUE;
	}

	const INT16 sRet = PlotPath(pSold, sDestGridno, bCopyRoute, bPlot, usMovementMode, sAPBudget);
	gfPlotDirectPath = FALSE;
	return( sRet );
}

INT16 RecalculatePathCost( SOLDIERTYPE *pSoldier, UINT16 usMovementMode )
{
	// AI function for a soldier already with a path; this will return the cost of that
	// path using the given movement mode

	if ( !pSoldier->bPathStored || pSoldier->ubPathDataSize == 0 )
	{
		return( 0 );
	}

	gfRecalculatingExistingPathCost = TRUE;
	const INT16 sRet = PlotPath(pSoldier, pSoldier->sFinalDestination, NO_COPYROUTE, FALSE, usMovementMode, 0);
	gfRecalculatingExistingPathCost = FALSE;
	return( sRet );
}


INT16 EstimatePlotPath(SOLDIERTYPE* const pSold, const GridNo sDestGridno, const INT8 bCopyRoute, const INT8 bPlot, const UINT16 usMovementMode, const INT16 sAPBudget)
{
	// This function is specifically for AI calls to estimate path cost to a location
	// It sets stuff up to ignore all people

	gfEstimatePath = TRUE;

	const INT16 sRet = PlotPath(pSold, sDestGridno, bCopyRoute, bPlot, usMovementMode, sAPBudget);

	gfEstimatePath = FALSE;

	return( sRet );
}


UINT8 InternalDoorTravelCost(const SOLDIERTYPE* pSoldier, INT32 iGridNo, UINT8 ubMovementCost, BOOLEAN fReturnPerceivedValue, INT32* piDoorGridNo, BOOLEAN fReturnDoorCost)
{	
	// This function will return either TRAVELCOST_DOOR (in place of closed door cost),
	// TRAVELCOST_OBSTACLE, or the base ground terrain
	// travel cost, depending on whether or not the door is open or closed etc.
	BOOLEAN fDoorIsObstacleIfClosed=FALSE;
	INT32 iDoorGridNo=-1;
	INT32 iDoor2GridNo = -1;
	DOOR *pDoor;
	BOOLEAN fDoorIsOpen{};
	StructureFlags  doorState{};
	StructureFlags  door2State{};
	UINT8 ubReplacementCost;

	if ( IS_TRAVELCOST_DOOR( ubMovementCost ) )
	{
		ubReplacementCost = ubMovementCost;

		fDoorIsObstacleIfClosed = IsDoorObstacleIfClosed(ubMovementCost, iGridNo, &iDoorGridNo, &iDoor2GridNo);		

		if (fDoorIsObstacleIfClosed)
		{
			ubReplacementCost = TRAVELCOST_DOOR;
		}

		if ( pSoldier && (pSoldier->uiStatusFlags & SOLDIER_MONSTER || pSoldier->uiStatusFlags & SOLDIER_ANIMAL) )
		{
			// can't open doors!
			ubReplacementCost = TRAVELCOST_OBSTACLE;
		}

		if (piDoorGridNo)
		{
			// return gridno of door through pointer
			*piDoorGridNo = iDoorGridNo;
		}

		doorState = GetDoorState(iDoorGridNo, fReturnPerceivedValue);
		
		if (iDoor2GridNo == -1)
		{ // this travel direction depends on the state of only one door structure
			if ( !(doorState & STRUCTURE_ANYDOOR) )
			{ // door destroyed?
				return ubMovementCost;
			}
			fDoorIsOpen = doorState & STRUCTURE_OPEN;
		}
		else
		{ // ... or two door structures
			door2State = GetDoorState(iDoor2GridNo, fReturnPerceivedValue);
			if ( !(doorState & STRUCTURE_ANYDOOR) && !(door2State & STRUCTURE_ANYDOOR) )
			{ // both doors destroyed?
				return ubMovementCost;
			}
			else if ( !(doorState & STRUCTURE_OPEN) || !(door2State & STRUCTURE_OPEN) )
			{ // this direction is always diagonal so block it if one of the doors is closed 
				return ubReplacementCost;
			}
			fDoorIsOpen = TRUE;
		}
		// now determine movement cost
		if (fDoorIsOpen)
		{
			if (fDoorIsObstacleIfClosed)
			{
				ubMovementCost = gTileTypeMovementCost[ gpWorldLevelData[ iGridNo ].ubTerrainID ];
			}
			else
			{
				ubMovementCost = ubReplacementCost;
			}
		}
		else
		{
			if (fDoorIsObstacleIfClosed)
			{
				// door is closed and this should be an obstacle, EXCEPT if we are calculating
				// a path for an enemy or NPC with keys

				// creatures and animals can't open doors!
				if (fReturnPerceivedValue ||
					(pSoldier && (pSoldier->uiStatusFlags & SOLDIER_MONSTER ||
					pSoldier->uiStatusFlags & SOLDIER_ANIMAL)))
				{
					ubMovementCost = ubReplacementCost;
				}
				else
				{
					// have to check if door is locked and NPC does not have keys!
					pDoor = FindDoorInfoAtGridNo( iDoorGridNo );
					if ( pDoor )
					{
						if ( ( !pDoor->fLocked || (pSoldier && pSoldier->bHasKeys) ) && !fReturnDoorCost )
						{
							ubMovementCost = gTileTypeMovementCost[ gpWorldLevelData[ iGridNo ].ubTerrainID ];
						}
						else
						{
							ubMovementCost = ubReplacementCost;
						}
					}
					else
					{
						ubMovementCost = ubReplacementCost;
					}
				}
			}
			else
			{
				ubMovementCost = gTileTypeMovementCost[ gpWorldLevelData[ iGridNo ].ubTerrainID ];
			}
		}

	}
	return( ubMovementCost );
}


UINT8 DoorTravelCost(const SOLDIERTYPE* pSoldier, INT32 iGridNo, UINT8 ubMovementCost, BOOLEAN fReturnPerceivedValue, INT32* piDoorGridNo)
{
	return( InternalDoorTravelCost( pSoldier, iGridNo, ubMovementCost, fReturnPerceivedValue, piDoorGridNo, FALSE ) );
}

BOOLEAN IsDoorObstacleIfClosed(UINT8 ubMovementCost, INT32 iGridNo, INT32* iDoorGridNo, INT32* iDoorGridNo2)
{
	*iDoorGridNo2 = -1;
	switch (ubMovementCost)
	{
	case TRAVELCOST_DOORS_CLOSED_W_SW:
		*iDoorGridNo = iGridNo + DirIncrementer[WEST];
		*iDoorGridNo2 = iGridNo + DirIncrementer[SOUTHWEST];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_HERE_S:
		*iDoorGridNo = iGridNo;
		*iDoorGridNo2 = iGridNo + DirIncrementer[SOUTH];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_N_NW:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTH];
		*iDoorGridNo2 = iGridNo + DirIncrementer[NORTHWEST];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_HERE_W:
		*iDoorGridNo = iGridNo;
		*iDoorGridNo2 = iGridNo + DirIncrementer[WEST];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_W_NW:
		*iDoorGridNo = iGridNo + DirIncrementer[WEST];
		*iDoorGridNo2 = iGridNo + DirIncrementer[NORTHWEST];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_HERE_N:
		*iDoorGridNo = iGridNo;
		*iDoorGridNo2 = iGridNo + DirIncrementer[NORTH];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_N_NE:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTH];
		*iDoorGridNo2 = iGridNo + DirIncrementer[NORTHEAST];
		return(TRUE);
		break;
	case TRAVELCOST_DOORS_CLOSED_HERE_E:
		*iDoorGridNo = iGridNo;
		*iDoorGridNo2 = iGridNo + DirIncrementer[EAST];
		return(TRUE);
		break;
	case TRAVELCOST_DOOR_CLOSED_HERE:
		*iDoorGridNo = iGridNo;
		return(TRUE);
		break;
	case TRAVELCOST_DOOR_CLOSED_N:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTH];
		return(TRUE);
		break;
	case TRAVELCOST_DOOR_CLOSED_W:
		*iDoorGridNo = iGridNo + DirIncrementer[WEST];
		return(TRUE);
		break;
	case TRAVELCOST_DOOR_OPEN_HERE:
		*iDoorGridNo = iGridNo;
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_N:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTH];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_NE:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTHEAST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_E:
		*iDoorGridNo = iGridNo + DirIncrementer[EAST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_SE:
		*iDoorGridNo = iGridNo + DirIncrementer[SOUTHEAST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_S:
		*iDoorGridNo = iGridNo + DirIncrementer[SOUTH];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_SW:
		*iDoorGridNo = iGridNo + DirIncrementer[SOUTHWEST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_W:
		*iDoorGridNo = iGridNo + DirIncrementer[WEST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_NW:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTHWEST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_N_N:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTH] + DirIncrementer[NORTH];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_NW_N:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTHWEST] + DirIncrementer[NORTH];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_NE_N:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTHEAST] + DirIncrementer[NORTH];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_W_W:
		*iDoorGridNo = iGridNo + DirIncrementer[WEST] + DirIncrementer[WEST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_SW_W:
		*iDoorGridNo = iGridNo + DirIncrementer[SOUTHWEST] + DirIncrementer[WEST];
		return(FALSE);
		break;
	case TRAVELCOST_DOOR_OPEN_NW_W:
		*iDoorGridNo = iGridNo + DirIncrementer[NORTHWEST] + DirIncrementer[WEST];
		return(FALSE);
		break;
	default:
		return(FALSE);
		break;
	}
}

StructureFlags GetDoorState(int32_t iDoorGridNo, bool returnPerceivedValue)
{
	StructureFlags doorState{};
	if (returnPerceivedValue && gpWorldLevelData[iDoorGridNo].ubExtFlags[0] & MAPELEMENT_EXT_DOOR_STATUS_PRESENT) {
		DOOR_STATUS* pDoorStatus{ GetDoorStatus( static_cast<GridNo>(iDoorGridNo) ) };
		if (pDoorStatus) {
			doorState |= STRUCTURE_DOOR;
			if (pDoorStatus->ubFlags & DOOR_PERCEIVED_OPEN) {
				doorState |= STRUCTURE_OPEN;
			}
			return doorState;
		}
	}
	else {
		STRUCTURE* pDoorStructure{ FindStructure( static_cast<GridNo>(iDoorGridNo), STRUCTURE_ANYDOOR) };
		if (pDoorStructure) {
			doorState = static_cast<StructureFlags>(pDoorStructure->fFlags);
			return doorState;
		}
	}
	// door destroyed?
	doorState |= STRUCTURE_OPEN;
	doorState &= ~STRUCTURE_ANYDOOR;
	return doorState;
}


#ifdef WITH_UNITTESTS
#include "RenderWorld.h"
#include "gtest/gtest.h"

#include <functional>
#include <queue>

// Roads, grass, bushes, rubble and obstacles all over the map: every way found costs exactly
// as little as the cheapest one there is, and there is one whenever it can be reached
TEST(PathAI, findsTheCheapestWay)
{
	InitRenderParams(0); // (what of the map can be seen)
	std::vector<std::array<UINT8, 8>> kept(WORLD_MAX);
	UINT32 seed = 12345;
	auto const random = [&seed](UINT32 const n) { seed = seed * 1103515245 + 12345; return (seed >> 8) % n; };
	UINT8 const costs[] = { TRAVELCOST_PAVEDROAD, TRAVELCOST_FLAT, TRAVELCOST_FLAT, TRAVELCOST_GRASS, TRAVELCOST_THICK, TRAVELCOST_DEBRIS, TRAVELCOST_OBSTACLE };
	std::vector<GridNo> open;
	for (GridNo g = 0; g != WORLD_MAX; ++g)
	{
		UINT8 const cost = GridNoOnVisibleWorldTile(g) ? costs[random(lengthof(costs))] : TRAVELCOST_OFF_MAP;
		for (UINT8 d = 0; d != 8; ++d)
		{
			kept[g][d] = gubWorldMovementCosts[g][d][0];
			gubWorldMovementCosts[g][d][0] = cost;
		}
		if (cost < TRAVELCOST_BLOCKED) open.push_back(g);
	}

	SOLDIERTYPE s{};
	s.ubID = 0;
	int ways = 0;
	for (int i = 0; i != 25; ++i)
	{
		s.sGridNo         = open[random(UINT32(open.size()))];
		GridNo const dest = open[random(UINT32(open.size()))];
		if (dest == s.sGridNo) continue;

		// the last step costs nothing
		typedef std::pair<INT32, GridNo> Entry;
		std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> next;
		std::vector<INT32> least(WORLD_MAX, INT32_MAX);
		auto const step = [&](GridNo const g, UINT8 const d) { return g == dest ? 0 : gubWorldMovementCosts[g][d][0] * (d & 1 ? 14 : 10) / 10; };
		least[s.sGridNo] = 0;
		next.push({ 0, s.sGridNo });
		while (!next.empty())
		{
			auto const [cost, g] = next.top();
			next.pop();
			if (cost > least[g]) continue;
			for (UINT8 d = 0; d != 8; ++d)
			{
				GridNo const n = g + DirectionInc(d);
				if (n < 0 || WORLD_MAX <= n || gubWorldMovementCosts[n][d][0] >= TRAVELCOST_BLOCKED) continue;
				INT32 const c = cost + step(n, d);
				if (c >= least[n]) continue;
				least[n] = c;
				next.push({ c, n });
			}
		}

		INT32 const length = FindBestPath(&s, dest, 0, WALKING, NO_COPYROUTE, PATH_THROUGH_PEOPLE);
		EXPECT_EQ(length != 0, least[dest] != INT32_MAX) << s.sGridNo << " to " << dest;
		if (length == 0) continue;
		GridNo g    = s.sGridNo;
		INT32  cost = 0;
		for (INT32 k = 0; k != length; ++k)
		{
			UINT8 const d = guiPathingData[k];
			g    += DirectionInc(d);
			cost += step(g, d);
		}
		EXPECT_EQ(g, dest);
		EXPECT_EQ(cost, least[dest]) << s.sGridNo << " to " << dest;
		++ways;
	}
	EXPECT_GT(ways, 15);

	for (GridNo g = 0; g != WORLD_MAX; ++g)
	for (UINT8 d = 0; d != 8; ++d)
	{
		gubWorldMovementCosts[g][d][0] = kept[g][d];
	}
}


TEST(PathAI, leastCostOfWay)
{
	EXPECT_EQ(LeastCostOfWay(0, 0, 9), 0);
	EXPECT_EQ(LeastCostOfWay(1, 1, 9), 0);
	EXPECT_EQ(LeastCostOfWay(10, 0, 9), 66); // 8 of its 10 steps cost something: 72
	EXPECT_EQ(LeastCostOfWay(10, 10, 9), 96);
	EXPECT_EQ(LeastCostOfWay(3, 10, 9), 75);
	EXPECT_EQ(LeastCostOfWay(3, 10, 9), LeastCostOfWay(10, 3, 9));
}
#endif
