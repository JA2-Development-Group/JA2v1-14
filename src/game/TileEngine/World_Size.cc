#include "World_Size.h"
#include "Isometric_Utils.h"
#include "Structure.h"

#include <stdexcept>


// constant initialisation: the tile arrays are made with it before main()
WorldSize g_world_size{ CLASSIC_WORLD_SIDE, CLASSIC_WORLD_SIDE, CLASSIC_WORLD_SIDE * CLASSIC_WORLD_SIDE, MapSize{} };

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


bool MapSize::IsValid() const
{
	for (INT32 const percent : { width, height })
	{
		if (percent < MIN_MAP_PERCENT || MAX_MAP_PERCENT < percent || percent % MAP_PERCENT_STEP != 0) return false;
	}
	INT32 const spare = Side() - CLASSIC_WORLD_SIDE;
	return 0 <= offset_col && offset_col <= spare && 0 <= offset_row && offset_row <= spare;
}


MapSize CentredMapSize(INT32 const width, INT32 const height)
{
	MapSize size{ width, height, 0, 0 };
	size.offset_col = size.offset_row = (size.Side() - CLASSIC_WORLD_SIDE) / 2;
	return size;
}


void SetWorldSize(MapSize const& size)
{
	if (!size.IsValid()) throw std::logic_error("Tried to set an invalid map size");

	INT32 const side     = size.Side();
	bool  const new_side = side != g_world_size.cols;
	g_world_size = WorldSize{ side, side, side * side, size };
	if (!new_side) return;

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
	struct ClassicSizeAfter { ~ClassicSizeAfter() { SetWorldSize(100, 100); } };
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
	for (MapSize const& size : { CentredMapSize(150, 150), CentredMapSize(300, 300), CentredMapSize(100, 105),
		CentredMapSize(200, 125), CentredMapSize(100, 100) })
	{
		SetWorldSize(size);
		INT32 const side = size.Side();
		EXPECT_EQ(g_world_size.map, size);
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
	for (MapSize const& size : { MapSize{ 0, 0 }, MapSize{ 95, 100 }, MapSize{ 100, 95 }, MapSize{ 102, 100 },
		MapSize{ 305, 100 }, MapSize{ 100, 305 }, MapSize{ -100, 400 }, MapSize{ 100, 100, 1, 0 },
		MapSize{ 200, 200, 161, 0 }, MapSize{ 200, 200, 0, -1 } })
	{
		EXPECT_THROW(SetWorldSize(size), std::logic_error);
		EXPECT_EQ(WORLD_COLS, 160);
	}
}


TEST(WorldSize, sidesOfTheGrid)
{
	// the table of the plan
	EXPECT_EQ(CentredMapSize(100, 100).Side(), 160);
	EXPECT_EQ(CentredMapSize(125, 125).Side(), 200);
	EXPECT_EQ(CentredMapSize(150, 150).Side(), 240);
	EXPECT_EQ(CentredMapSize(200, 100).Side(), 240);
	EXPECT_EQ(CentredMapSize(200, 150).Side(), 280);
	EXPECT_EQ(CentredMapSize(200, 200).Side(), 320);
	EXPECT_EQ(CentredMapSize(300, 300).Side(), MAX_WORLD_SIDE);
	for (INT32 w = MIN_MAP_PERCENT; w <= MAX_MAP_PERCENT; w += MAP_PERCENT_STEP)
	{
		for (INT32 h = MIN_MAP_PERCENT; h <= MAX_MAP_PERCENT; h += MAP_PERCENT_STEP)
		{
			MapSize const size = CentredMapSize(w, h);
			EXPECT_TRUE(size.IsValid());
			EXPECT_EQ(size.Side() % 4, 0);
			EXPECT_EQ(size.offset_col * 2 + CLASSIC_WORLD_SIDE, size.Side());
		}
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
	SetWorldSize(125, 125);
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
	for (MapSize const& size : { CentredMapSize(100, 100), CentredMapSize(125, 125), CentredMapSize(200, 100),
		CentredMapSize(100, 300), CentredMapSize(200, 150), CentredMapSize(300, 300) })
	{
		SetWorldSize(size);
		InitRenderParams(0);
		for (GridNo const g : { gsTLGridNo, gsTRGridNo, gsBLGridNo, gsBRGridNo })
		{
			EXPECT_GE(g, 0);
			EXPECT_LT(g, WORLD_MAX);
			EXPECT_TRUE(GridNoOnVisibleWorldTile(g));
		}
		// along the diagonals of the grid, one edge after the other
		EXPECT_EQ(gsTLGridNo / WORLD_COLS + gsTLGridNo % WORLD_COLS, gsTRGridNo / WORLD_COLS + gsTRGridNo % WORLD_COLS);
		EXPECT_EQ(gsBLGridNo / WORLD_COLS + gsBLGridNo % WORLD_COLS, gsBRGridNo / WORLD_COLS + gsBRGridNo % WORLD_COLS);
		EXPECT_EQ(gsTLGridNo % WORLD_COLS - gsTLGridNo / WORLD_COLS, gsBLGridNo % WORLD_COLS - gsBLGridNo / WORLD_COLS);
		EXPECT_EQ(gsTRGridNo % WORLD_COLS - gsTRGridNo / WORLD_COLS, gsBRGridNo % WORLD_COLS - gsBRGridNo / WORLD_COLS);
	}
	SetWorldSize(100, 100);
	InitRenderParams(0);
}
#endif
