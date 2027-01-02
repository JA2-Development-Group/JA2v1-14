#include "TileDat.h"
#include "Types.h"
#include "Pits.h"
#include "WorldDef.h"
#include "WorldMan.h"
#include "Simple_Render_Utils.h"
#include "World_Items.h"
#include "SaveLoadMap.h"
#include "Exit_Grids.h"
#include "Sys_Globals.h"
#include "StrategicMap.h"
#include "Isometric_Utils.h"
#include "Overhead.h"
#include "Sound_Control.h"
#include "Animation_Control.h"
#include "Strategic.h"
#include "Action_Items.h"
#include "Map_Grid.h"
#include "Tactical_Save.h"


//used by editor
BOOLEAN gfShowPits = FALSE;


/* The tile under that one, as the exit grids name it; the middle if the map below is
 * smaller and hasn't it */
static GridNo FixedGridBelow(SGPSector const& below, INT32 const map_idx)
{
	GridNo  const fixed = FixedGrid(map_idx);
	MapSize const size  = MapSizeOfSector(below).value_or(MapSize{});
	return MapGrid(size, fixed) != NOWHERE ? fixed : CLASSIC_WORLD_SIDE * (CLASSIC_WORLD_SIDE + 1) / 2;
}


void Add3X3Pit( INT32 iMapIndex )
{
	ApplyMapChangesToMapTempFile app(!gfEditMode);
	EXITGRID ExitGrid;
	AddObjectToTail( iMapIndex + GridStepFromClassic(159), REGWATERTEXTURE1 );
	AddObjectToTail( iMapIndex -   1,	REGWATERTEXTURE2 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-161), REGWATERTEXTURE3 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(160), REGWATERTEXTURE4 );
	AddObjectToTail( iMapIndex,				REGWATERTEXTURE5 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-160), REGWATERTEXTURE6 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(161), REGWATERTEXTURE7 );
	AddObjectToTail( iMapIndex +   1, REGWATERTEXTURE8 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-159), REGWATERTEXTURE9 );
	if( !gfEditMode )
	{ //Add the exitgrids associated with the pit.
		ExitGrid.ubGotoSector = gWorldSector;
		ExitGrid.ubGotoSector.z++;
		ExitGrid.usGridNo = FixedGridBelow(ExitGrid.ubGotoSector, iMapIndex);
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(159), &ExitGrid );
		AddExitGridToWorld( iMapIndex -   1, &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-161), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(160), &ExitGrid );
		AddExitGridToWorld( iMapIndex,       &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-160), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(161), &ExitGrid );
		AddExitGridToWorld( iMapIndex +   1, &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-159), &ExitGrid );
		RecompileLocalMovementCostsFromRadius( (GridNo)iMapIndex, 2 );
	}

	MarkWorldDirty();
}


void Add5X5Pit( INT32 iMapIndex )
{
	ApplyMapChangesToMapTempFile app(!gfEditMode);
	EXITGRID ExitGrid;
	AddObjectToTail( iMapIndex + GridStepFromClassic(318), REGWATERTEXTURE10 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(158), REGWATERTEXTURE11 );
	AddObjectToTail( iMapIndex -   2, REGWATERTEXTURE12 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-162), REGWATERTEXTURE13 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-322), REGWATERTEXTURE14 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(319), REGWATERTEXTURE15 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(159), REGWATERTEXTURE16 );
	AddObjectToTail( iMapIndex -   1, REGWATERTEXTURE17 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-161), REGWATERTEXTURE18 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-321), REGWATERTEXTURE19 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(320), REGWATERTEXTURE20 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(160), REGWATERTEXTURE21 );
	AddObjectToTail( iMapIndex,       REGWATERTEXTURE22 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-160), REGWATERTEXTURE23 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-320), REGWATERTEXTURE24 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(321), REGWATERTEXTURE25 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(161), REGWATERTEXTURE26 );
	AddObjectToTail( iMapIndex +   1, REGWATERTEXTURE27 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-159), REGWATERTEXTURE28 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-319), REGWATERTEXTURE29 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(322), REGWATERTEXTURE30 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(162), REGWATERTEXTURE31 );
	AddObjectToTail( iMapIndex +   2, REGWATERTEXTURE32 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-158), REGWATERTEXTURE33 );
	AddObjectToTail( iMapIndex + GridStepFromClassic(-318), REGWATERTEXTURE34 );
	if( !gfEditMode )
	{ //Add the exitgrids associated with the pit.
		ExitGrid.ubGotoSector = gWorldSector;
		ExitGrid.ubGotoSector.z++;
		ExitGrid.usGridNo = FixedGridBelow(ExitGrid.ubGotoSector, iMapIndex);
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(318), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(158), &ExitGrid );
		AddExitGridToWorld( iMapIndex -   2, &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-162), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-322), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(319), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(159), &ExitGrid );
		AddExitGridToWorld( iMapIndex -   1, &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-161), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-321), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(320), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(160), &ExitGrid );
		AddExitGridToWorld( iMapIndex,       &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-160), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-320), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(321), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(161), &ExitGrid );
		AddExitGridToWorld( iMapIndex +   1, &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-159), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-319), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(322), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(162), &ExitGrid );
		AddExitGridToWorld( iMapIndex +   2, &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-158), &ExitGrid );
		AddExitGridToWorld( iMapIndex + GridStepFromClassic(-318), &ExitGrid );
		RecompileLocalMovementCostsFromRadius( (GridNo)iMapIndex, 3 );
	}
	MarkWorldDirty();
}

void Remove3X3Pit( INT32 iMapIndex )
{
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(159), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex -   1,	REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-161), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(160), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex,				REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-160), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(161), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex +   1, REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-159), REGWATERTEXTURE, REGWATERTEXTURE );
	MarkWorldDirty();
}

void Remove5X5Pit( INT32 iMapIndex )
{
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(318), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(158), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex -   2, REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-162), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-322), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(319), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(159), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex -   1, REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-161), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-321), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(320), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(160), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex,				REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-160), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-320), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(321), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(161), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex +   1, REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-159), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-319), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(322), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(162), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex +   2, REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-158), REGWATERTEXTURE, REGWATERTEXTURE );
	RemoveAllObjectsOfTypeRange( iMapIndex + GridStepFromClassic(-318), REGWATERTEXTURE, REGWATERTEXTURE );
	MarkWorldDirty();
}

void AddAllPits()
{
	for (const WORLDITEM& wi : gWorldItems)
	{
		if (wi.o.usItem != ACTION_ITEM) continue;

		switch (wi.o.bActionValue)
		{
			case ACTION_ITEM_SMALL_PIT: Add3X3Pit(wi.sGridNo); break;
			case ACTION_ITEM_LARGE_PIT: Add5X5Pit(wi.sGridNo); break;
		}
	}
}

void RemoveAllPits()
{
	for (const WORLDITEM& wi : gWorldItems)
	{
		if (wi.o.usItem != ACTION_ITEM) continue;

		switch (wi.o.bActionValue)
		{
			case ACTION_ITEM_SMALL_PIT: Remove3X3Pit(wi.sGridNo); break;
			case ACTION_ITEM_LARGE_PIT: Remove5X5Pit(wi.sGridNo); break;
		}
	}
}

void SearchForOtherMembersWithinPitRadiusAndMakeThemFall( GridNo sGridNo, INT16 sRadius )
{
	GridNo sNewGridNo;
	INT16 x, y;

	PlayLocationJA2Sample(sGridNo, CAVE_COLLAPSE, HIGHVOLUME, 1);
	for( y = -sRadius; y <= sRadius; y++ ) for( x = -sRadius; x <= sRadius; x++ )
	{
		sNewGridNo = sGridNo + y * WORLD_COLS + x;
		//Validate gridno location, and check if there are any mercs here.  If there are
		//any mercs, we want them to fall below.  The exitgrid already exists at this location
		if( GridNoOnVisibleWorldTile( sNewGridNo ) )
		{

			// Check if buddy exists here.....
			SOLDIERTYPE* const pSoldier = WhoIsThere2(sNewGridNo, 0);
			if (pSoldier != NULL)
			{
				// OK, make guy fall...
				// Set data to look for exit grid....
				pSoldier->uiPendingActionData4 = sNewGridNo;

				EVENT_InitNewSoldierAnim( pSoldier, FALL_INTO_PIT, 0 , FALSE );
			}
		}
	}
}


void HandleFallIntoPitFromAnimation(SOLDIERTYPE& s)
{
	GridNo const pit_pos = (GridNo)s.uiPendingActionData4;
	EXITGRID     exit_grid;
	GetExitGrid(pit_pos, &exit_grid);
	// Given exit grid, move buddy to next sector
	s.ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
	s.usStrategicInsertionData = MapGrid(exit_grid.ubGotoSector, exit_grid.usGridNo);
	s.sSector                  = exit_grid.ubGotoSector;
	RemoveSoldierFromTacticalSector(s);
	HandleSoldierLeavingSectorByThemSelf(&s);
	SetSoldierHeight(&s, 0);
}
