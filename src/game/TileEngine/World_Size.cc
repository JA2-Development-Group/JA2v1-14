#include "World_Size.h"
#include "Isometric_Utils.h"
#include "Structure.h"

#include <stdexcept>


// constant initialisation: the tile arrays are made with it before main()
WorldSize g_world_size{ CLASSIC_WORLD_SIDE, CLASSIC_WORLD_SIDE, CLASSIC_WORLD_SIDE * CLASSIC_WORLD_SIDE };

INT16 DirIncrementer[8]
{
	-CLASSIC_WORLD_SIDE,     // N
	1 - CLASSIC_WORLD_SIDE,  // NE
	1,                       // E
	1 + CLASSIC_WORLD_SIDE,  // SE
	CLASSIC_WORLD_SIDE,      // S
	CLASSIC_WORLD_SIDE - 1,  // SW
	-1,                      // W
	-CLASSIC_WORLD_SIDE - 1  // NW
};

static TileArrayBase* g_tile_arrays = nullptr;


TileArrayBase::TileArrayBase() :
	next_(g_tile_arrays)
{
	g_tile_arrays = this;
}


TileArrayBase::~TileArrayBase()
{
	for (TileArrayBase** i = &g_tile_arrays; *i; i = &(*i)->next_)
	{
		if (*i != this) continue;
		*i = next_;
		break;
	}
}


void SetWorldSize(INT32 const side)
{
	if (side < CLASSIC_WORLD_SIDE || MAX_WORLD_SIDE < side || side % 4 != 0)
	{
		throw std::logic_error("Tried to set an invalid map size");
	}
	if (side == g_world_size.cols) return;

	g_world_size = WorldSize{ side, side, side * side };

	INT16 const row = static_cast<INT16>(side);
	DirIncrementer[NORTH]     = -row;
	DirIncrementer[NORTHEAST] = 1 - row;
	DirIncrementer[SOUTHEAST] = 1 + row;
	DirIncrementer[SOUTH]     = row;
	DirIncrementer[SOUTHWEST] = row - 1;
	DirIncrementer[NORTHWEST] = -row - 1;

	for (TileArrayBase* i = g_tile_arrays; i; i = i->next_) i->Allocate(g_world_size.max);
	UpdateStructureTileSteps(); // those of the loaded structure files
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"
#include "Buildings.h"
#include "Map_Edgepoints.h"
#include "PathAI.h"
#include "Render_Fun.h"
#include "RenderWorld.h"
#include "WorldDef.h"

namespace
{
	// back to the classic size, also after a failed test
	struct ClassicSizeAfter { ~ClassicSizeAfter() { SetWorldSize(CLASSIC_WORLD_SIDE); } };
}


TEST(WorldSize, classicValues)
{
	EXPECT_EQ(WORLD_COLS, 160);
	EXPECT_EQ(WORLD_ROWS, 160);
	EXPECT_EQ(WORLD_MAX, 25600);
	EXPECT_EQ(WORLD_COORD_COLS, 1600);
	EXPECT_EQ(WORLD_COORD_ROWS, 1600);
	EXPECT_EQ(CENTER_GRIDNO, 12880);
	EXPECT_EQ(gCenterWorldX, 800);
	EXPECT_EQ(gCenterWorldY, 800);
	EXPECT_EQ(gsCY, 1625);
	EXPECT_EQ(gsTLGridNo, 13286);
	EXPECT_EQ(gsTRGridNo, 1043);
	EXPECT_EQ(gsBLGridNo, 24878);
	EXPECT_EQ(gsBRGridNo, 12635);
	EXPECT_EQ(DirectionInc(SOUTHWEST), 159);
	EXPECT_EQ(DirectionInc(NORTHWEST), -161);
}


TEST(WorldSize, biggerAndBack)
{
	ClassicSizeAfter const after;
	for (INT32 const side : { 240, 480, 164, 160 })
	{
		SetWorldSize(side);
		EXPECT_EQ(WORLD_COLS, side);
		EXPECT_EQ(WORLD_ROWS, side);
		EXPECT_EQ(WORLD_MAX, side * side);
		EXPECT_EQ(gpWorldLevelData.size(), WORLD_MAX);
		EXPECT_EQ(gubWorldRoomInfo.size(), WORLD_MAX);
		EXPECT_EQ(gubBuildingInfo.size(), WORLD_MAX);
		EXPECT_EQ(gubWorldMovementCosts.size(), WORLD_MAX);

		// the last tile is a real one, the next one is not
		gubWorldRoomInfo[WORLD_MAX - 1] = 7;
		gubWorldRoomInfo[WORLD_MAX]     = 8;
		EXPECT_EQ(gubWorldRoomInfo[WORLD_MAX - 1], 7);
		EXPECT_EQ(gubWorldRoomInfo[WORLD_MAX], 0);

		INT16 x;
		INT16 y;
		ConvertGridNoToXY(CENTER_GRIDNO, &x, &y);
		EXPECT_EQ(x, side / 2);
		EXPECT_EQ(y, side / 2);
		EXPECT_EQ(MAPROWCOLTOPOS(side - 1, side - 1), WORLD_MAX - 1);
		EXPECT_EQ(MAPROWCOLTOPOS(side, 0), NOWHERE);

		// a step and the step back
		for (UINT8 dir = 0; dir != NUM_WORLD_DIRECTIONS; ++dir)
		{
			GridNo const to = NewGridNo(CENTER_GRIDNO, DirectionInc(dir));
			EXPECT_EQ(PythSpacesAway(CENTER_GRIDNO, to), 1);
			EXPECT_EQ(NewGridNo(to, DirectionInc(OppositeDirection(dir))), CENTER_GRIDNO);
		}
	}
	EXPECT_EQ(gubWorldRoomInfo[WORLD_MAX - 1], 7);
}


TEST(WorldSize, invalidSizes)
{
	for (INT32 const side : { 0, 80, 156, 161, 484, -160 })
	{
		EXPECT_THROW(SetWorldSize(side), std::logic_error);
		EXPECT_EQ(WORLD_COLS, 160);
	}
}


TEST(WorldSize, outsideTheMapIsHarmless)
{
	for (GridNo const g : { NOWHERE, GridNo(-1), WORLD_MAX, GridNo(INT32_MIN), GridNo(INT32_MAX) })
	{
		EXPECT_EQ(gpWorldLevelData[g].pStructureHead, nullptr);
		gpWorldLevelData[g].sHeight = 5;
		EXPECT_EQ(gpWorldLevelData[g].sHeight, 0);
		EXPECT_EQ(gubWorldRoomInfo[g], 0);
		EXPECT_EQ(gubWorldMovementCosts[g][NORTH][0], TRAVELCOST_OFF_MAP);
	}
	EXPECT_LT(MAX_WORLD_SIDE * MAX_WORLD_SIDE, NOWHERE);
}


TEST(WorldSize, classicSteps)
{
	ClassicSizeAfter const after;
	for (INT32 step = -802; step <= 802; ++step)
	{
		EXPECT_EQ(GridStepFromClassic(step), step);
	}
	SetWorldSize(200);
	EXPECT_EQ(GridStepFromClassic(0),    0);
	EXPECT_EQ(GridStepFromClassic(-5),   -5);
	EXPECT_EQ(GridStepFromClassic(159),  199);
	EXPECT_EQ(GridStepFromClassic(-159), -199);
	EXPECT_EQ(GridStepFromClassic(161),  201);
	EXPECT_EQ(GridStepFromClassic(-802), -1002);
	EXPECT_EQ(GridStepFromClassic(-325), -405);
	EXPECT_EQ(GridStepFromClassic(319),  399);
}


TEST(WorldSize, cornersStayOnTheVisibleMap)
{
	ClassicSizeAfter const after;
	for (INT32 const side : { 160, 200, 320, 480 })
	{
		SetWorldSize(side);
		for (GridNo const g : { gsTLGridNo, gsTRGridNo, gsBLGridNo, gsBRGridNo })
		{
			EXPECT_GE(g, 0);
			EXPECT_LT(g, WORLD_MAX);
		}
		// along the diagonals of the grid, one edge after the other
		EXPECT_EQ(gsTLGridNo / WORLD_COLS + gsTLGridNo % WORLD_COLS, gsTRGridNo / WORLD_COLS + gsTRGridNo % WORLD_COLS);
		EXPECT_EQ(gsBLGridNo / WORLD_COLS + gsBLGridNo % WORLD_COLS, gsBRGridNo / WORLD_COLS + gsBRGridNo % WORLD_COLS);
	}
}
#endif
