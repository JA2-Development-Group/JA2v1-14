#ifndef __MAP_EDGEPOINTS_H
#define __MAP_EDGEPOINTS_H

#include <cstdint>
#include "JA2Types.h"
#include "WorldDef.h"

#include <vector>

// A corner of the visible part of the loaded map, where the edges with the edgepoints meet
inline GridNo MapCornerGridNo(bool const bottom, bool const right)
{
	// from the middle, along the two diagonals of the grid
	INT32 const across = g_world_size.map.width  * 4 / 5 - 3;
	INT32 const down   = g_world_size.map.height * 4 / 5 - (bottom ? 7 : 9);
	INT32 const x      = right  ? across : -across;
	INT32 const y      = bottom ? down   : -down;
	return (WORLD_ROWS / 2 + (y - x) / 2) * WORLD_COLS + WORLD_COLS / 2 + (y + x) / 2;
}

// 13286, 1043, 24878 and 12635 on a classic map
#define gsTLGridNo (MapCornerGridNo(false, false))
#define gsTRGridNo (MapCornerGridNo(false, true))
#define gsBLGridNo (MapCornerGridNo(true,  false))
#define gsBRGridNo (MapCornerGridNo(true,  true))

/* A place along an edge of the map in millionths of its length: it is the same part of the
 * edge in the next sector, whatever the sizes of the two maps are. Between maps of the same
 * size it gives the very same pixel back. */
constexpr INT32 EDGE_MILLIONTHS = 1000000;

constexpr INT32 MillionthsOfEdge(INT32 const pos, INT32 const length)
{
	int64_t const n = int64_t{ pos } * EDGE_MILLIONTHS;
	return static_cast<INT32>((n + (n < 0 ? -length : length) / 2) / length);
}

constexpr INT32 PositionOnEdge(INT32 const millionths, INT32 const length)
{
	int64_t const n = int64_t{ millionths } * length;
	return static_cast<INT32>((n + (n < 0 ? -EDGE_MILLIONTHS : EDGE_MILLIONTHS) / 2) / EDGE_MILLIONTHS);
}

/** Where a tile of the loaded map lies along the edge it is left over in that direction
 * (NORTH, EAST, SOUTH or WEST), in millionths */
INT32 PlaceAlongEdge(GridNo, UINT8 direction);

/** The tile at the edge of the loaded map to enter at, for a place from PlaceAlongEdge() on
 * the map left; NOWHERE: the insertion code is not that of an edge */
GridNo EdgeEntryGridNo(UINT8 insertion_code, INT32 place);

struct MAPEDGEPOINTINFO
{
	UINT8 ubNumPoints;
	UINT8 ubStrategicInsertionCode;
	GridNo sGridNo[ 32 ];
};

GridNo ChooseMapEdgepoint(UINT8 ubStrategicInsertionCode);
void ChooseMapEdgepoints( MAPEDGEPOINTINFO *pMapEdgepointInfo, UINT8 ubStrategicInsertionCode, UINT8 ubNumDesiredPoints );
void GenerateMapEdgepoints(void);

void SaveMapEdgepoints(HWFILE);

bool LoadMapEdgepoints(HWFILE);
void TrashMapEdgepoints(void);

//dynamic arrays that contain the valid gridno's for each edge
extern std::vector<GridNo> gps1stNorthEdgepointArray;
extern std::vector<GridNo> gps1stEastEdgepointArray;
extern std::vector<GridNo> gps1stSouthEdgepointArray;
extern std::vector<GridNo> gps1stWestEdgepointArray;
//contains the index value for the first array index of the second row of each edgepoint array.
//Because each edgepoint side has two rows, the outside most row is calculated first, then the inside row.
//For purposes of AI, it may become necessary to avoid this.
extern UINT16 gus1stNorthEdgepointMiddleIndex;
extern UINT16 gus1stEastEdgepointMiddleIndex;
extern UINT16 gus1stSouthEdgepointMiddleIndex;
extern UINT16 gus1stWestEdgepointMiddleIndex;

//dynamic arrays that contain the valid gridno's for each edge
extern std::vector<GridNo> gps2ndNorthEdgepointArray;
extern std::vector<GridNo> gps2ndEastEdgepointArray;
extern std::vector<GridNo> gps2ndSouthEdgepointArray;
extern std::vector<GridNo> gps2ndWestEdgepointArray;
//contains the index value for the first array index of the second row of each edgepoint array.
//Because each edgepoint side has two rows, the outside most row is calculated first, then the inside row.
//For purposes of AI, it may become necessary to avoid this.
extern UINT16 gus2ndNorthEdgepointMiddleIndex;
extern UINT16 gus2ndEastEdgepointMiddleIndex;
extern UINT16 gus2ndSouthEdgepointMiddleIndex;
extern UINT16 gus2ndWestEdgepointMiddleIndex;

//This is the search code that will determine the closest map edgepoint to a given gridno and
//a strategic insertion code.  You must call the begin...() first, the call SearchForClosestMapEdgepoint()
//for each soldier that is looking.  After you are completely finished, call the end..().  The return value
//will return NOWHERE if the information is invalid (no edgepoint info for that particular side, or all
//spots are reserved.  There is a spot to reserve for each soldier of the player (PLAYER_TEAM_SIZE).  This
//code shouldn't be used for enemies or anybody else.
void BeginMapEdgepointSearch(void);
void EndMapEdgepointSearch(void);
GridNo SearchForClosestPrimaryMapEdgepoint(GridNo sGridNo, UINT8 ubInsertionCode);
GridNo SearchForClosestSecondaryMapEdgepoint(GridNo sGridNo, UINT8 ubInsertionCode);

//There are two classes of edgepoints.
//PRIMARY		: The default list of edgepoints.  This list includes edgepoints that are easily accessible from the
//						strategic level.
//SECONDARY	: The isolated list of edgepoints.  Certain areas of the game are blocked off, but tactically traversing
//						to these areas is possible.  Examples would be isolated sections of Grumm or Alma, which you can't
//						immediately
//
UINT8 CalcMapEdgepointClassInsertionCode(GridNo sGridNo);

void ShowMapEdgepoints(void);
void HideMapEdgepoints(void);


#endif
