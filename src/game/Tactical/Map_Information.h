#ifndef __MAP_INFORMATION_H
#define __MAP_INFORMATION_H

#include "JA2Types.h"

extern UINT8 gubMinorMapVersion;

enum //for use with MAPCREATE_STRUCT.ubEditorSmoothingType
{
	SMOOTHING_NORMAL,
	SMOOTHING_BASEMENT,
	SMOOTHING_CAVES
};

struct MAPCREATE_STRUCT
{
	//These are the mandatory entry points for a map.  If any of the values are -1, then that means that
	//the point has been specifically not used and that the map is not traversable to or from an adjacent
	//sector in that direction.  The >0 value points must be validated before saving the map.  This is
	//done by simply checking if those points are sittable by mercs, and that you can plot a path from
	//these points to each other.  These values can only be set by the editor : mapinfo tab
	GridNo sNorthGridNo;
	GridNo sEastGridNo;
	GridNo sSouthGridNo;
	GridNo sWestGridNo;
	//This contains the number of individuals in the map.
	//Individuals include NPCs, enemy placements, creatures, civilians, rebels, and animals.
	UINT8 ubNumIndividuals;
	UINT8 ubMapVersion;
	UINT8 ubRestrictedScrollID;
	UINT8 ubEditorSmoothingType; //normal, basement, or caves
	GridNo sCenterGridNo;
	GridNo sIsolatedGridNo;
};

// Bytes of it in a map file: grid numbers of two bytes, 84 spare bytes at the end
constexpr int MAP_INFORMATION_SAVED_SIZE = 100; // in a classic map file


extern MAPCREATE_STRUCT gMapInformation;

void SaveMapInformation( HWFILE fp );

struct SUMMARYFILE;
void UpdateSummaryInfo(SUMMARYFILE*);

void LoadMapInformation(HWFILE);

// The record of a map file, where the grid numbers have two bytes.
MAPCREATE_STRUCT ReadMapInformation(HWFILE);
void ValidateAndUpdateMapVersionIfNecessary(void);
BOOLEAN ValidateEntryPointGridNo( GridNo *sGridNo );

extern BOOLEAN gfWorldLoaded;

#endif
