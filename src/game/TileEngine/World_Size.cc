#include "World_Size.h"
#include "Isometric_Utils.h"
#include "Structure.h"
#include "Interface.h"
#include "WorldDef.h"

#include <algorithm>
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


MapLimits LimitsOfMap(MapSize const& size, bool const basement)
{
	// The middle of the visible part is the middle of the grid, whose side is chosen so
	// that it holds this rectangle.
	INT32 const middle      = size.Side() * CELL_Y_SIZE;
	INT32       half_width  = 16 * size.width; // 1600 and 800 on a classic map
	INT32       half_height =  8 * size.height;
	INT32       margin      = 2 * CELL_X_SIZE;
	if (basement)
	{
		half_width  = half_width  * 2 / 5;
		half_height = half_height * 2 / 5;
		margin      = 0;
	}
	return MapLimits{
		-half_width + margin,
		half_width,
		middle - half_height + margin / 2 + ROOF_LEVEL_HEIGHT, // (the interface's height)
		middle + half_height
	};
}


void PlaceOnVisiblePart(MapSize const& size, bool const basement, INT32 const grid_no, INT32& x, INT32& y)
{
	INT32     const side = size.Side();
	INT32     const col  = grid_no % side;
	INT32     const row  = grid_no / side;
	MapLimits const l    = LimitsOfMap(size, basement);
	x = 2 * CELL_X_SIZE * (col - row)      - l.left;
	y =     CELL_Y_SIZE * (col + row) + 25 - l.top;
}


bool IsOnVisiblePart(MapSize const& size, bool const basement, INT32 const grid_no)
{
	INT32 const side = size.Side();
	if (grid_no < 0 || side * side <= grid_no) return false;
	INT32 x;
	INT32 y;
	PlaceOnVisiblePart(size, basement, grid_no, x, y);
	MapLimits const l = LimitsOfMap(size, basement);
	return 0 < x && x < l.Width() - 20 && 20 < y && y < l.Height() - 20;
}


INT32 SameTileOnOtherMap(INT32 const grid_no, MapSize const& from, MapSize const& to)
{
	INT32 const side = from.Side();
	if (grid_no < 0 || side * side <= grid_no) return NOWHERE;
	INT32 const col = grid_no % side - from.offset_col + to.offset_col;
	INT32 const row = grid_no / side - from.offset_row + to.offset_row;
	INT32 const n   = to.Side();
	if (col < 0 || n <= col || row < 0 || n <= row) return NOWHERE;
	return row * n + col;
}


MapSize EnlargedMapSize(MapSize const& from, INT32 const top, INT32 const right, INT32 const bottom, INT32 const left)
{
	/* One percent of the width is 32 pixels, of the height 16. A step of a column goes 20
	 * pixels right and 10 down, one of a row 20 left and 10 down. The middle of the
	 * visible part is always the middle of the grid, so new land at one side moves the old
	 * part by half of it. Percents in steps of five give whole numbers of tiles. */
	MapSize size{ from.width + left + right, from.height + top + bottom, from.offset_col, from.offset_row };
	size.offset_col += (left  + top) * 4 / 5;
	size.offset_row += (right + top) * 4 / 5;
	return size;
}


MapInWindow FitMapInWindow(MapSize const& size, double const window_w, double const window_h)
{
	double const longer = std::max(size.width, size.height);
	double const w      = window_w * size.width  / longer;
	double const h      = window_h * size.height / longer;
	return MapInWindow{ (window_w - w) / 2, (window_h - h) / 2, w, h };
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
#include "Strategic.h"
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


TEST(WorldSize, visiblePartOfAnyMap)
{
	ClassicSizeAfter const after;
	for (MapSize const& size : { CentredMapSize(100, 100), CentredMapSize(125, 150), CentredMapSize(300, 100) })
	{
		SetWorldSize(size);
		for (UINT8 const restriction : { 0, 1 })
		{
			InitRenderParams(restriction);
			INT32 wrong = 0;
			for (GridNo g = 0; g != WORLD_MAX; ++g)
			{
				if (IsOnVisiblePart(size, restriction != 0, g) != (GridNoOnVisibleWorldTile(g) != FALSE)) ++wrong;
			}
			EXPECT_EQ(wrong, 0);
		}
		EXPECT_FALSE(IsOnVisiblePart(size, false, -1));
		EXPECT_FALSE(IsOnVisiblePart(size, false, NOWHERE));
	}
	SetWorldSize(100, 100);
	InitRenderParams(0);
}


TEST(WorldSize, sameTileOnOtherMap)
{
	MapSize const classic;
	MapSize const bigger = CentredMapSize(150, 150); // 240 tiles a side, 40 more on every side
	EXPECT_EQ(SameTileOnOtherMap(10 * 160 + 7, classic, classic), 10 * 160 + 7);
	EXPECT_EQ(SameTileOnOtherMap(10 * 160 + 7, classic, bigger), 50 * 240 + 47);
	EXPECT_EQ(SameTileOnOtherMap(50 * 240 + 47, bigger, classic), 10 * 160 + 7);
	EXPECT_EQ(SameTileOnOtherMap(30 * 240 + 47, bigger, classic), NOWHERE);
	EXPECT_EQ(SameTileOnOtherMap(50 * 240 + 210, bigger, classic), NOWHERE);
	EXPECT_EQ(SameTileOnOtherMap(NOWHERE, classic, bigger), NOWHERE);
}


TEST(WorldSize, enlargedSize)
{
	MapSize const classic;
	EXPECT_EQ(EnlargedMapSize(classic, 0, 0, 0, 0), classic);
	EXPECT_EQ(EnlargedMapSize(classic, 25, 25, 25, 25), CentredMapSize(150, 150));

	for (MapSize const& from : { classic, CentredMapSize(150, 125), MapSize{ 150, 150, 60, 20 } })
	{
		for (INT32 const top : { 0, 5, 50 }) for (INT32 const right : { 0, 15, 100 })
		for (INT32 const bottom : { 0, 5, 50 }) for (INT32 const left : { 0, 15, 50 })
		{
			MapSize const to = EnlargedMapSize(from, top, right, bottom, left);
			ASSERT_TRUE(to.IsValid());
			// every tile seen before is there, as far from the old edges as it was
			INT32 wrong = 0;
			for (INT32 g = 0; g != from.Side() * from.Side(); ++g)
			{
				if (!IsOnVisiblePart(from, false, g)) continue;
				INT32 const moved = SameTileOnOtherMap(g, from, to);
				if (!IsOnVisiblePart(to, false, moved)) { ++wrong; continue; }
				INT32 x0, y0, x1, y1;
				PlaceOnVisiblePart(from, false, g, x0, y0);
				PlaceOnVisiblePart(to, false, moved, x1, y1);
				if (x1 - x0 != 32 * left || y1 - y0 != 16 * top) ++wrong;
			}
			EXPECT_EQ(wrong, 0);
		}
	}
	EXPECT_FALSE(EnlargedMapSize(CentredMapSize(200, 200), 0, 105, 0, 0).IsValid());
}


TEST(WorldSize, mapInAWindow)
{
	auto const is = [](MapInWindow const& m, double const x, double const y, double const w, double const h)
	{
		EXPECT_DOUBLE_EQ(m.x, x);
		EXPECT_DOUBLE_EQ(m.y, y);
		EXPECT_DOUBLE_EQ(m.w, w);
		EXPECT_DOUBLE_EQ(m.h, h);
	};
	is(FitMapInWindow(CentredMapSize(100, 100), 88, 44), 0, 0, 88, 44);
	is(FitMapInWindow(CentredMapSize(250, 250), 88, 44), 0, 0, 88, 44);
	is(FitMapInWindow(CentredMapSize(200, 100), 800, 400), 0, 100, 800, 200);
	is(FitMapInWindow(CentredMapSize(100, 200), 800, 400), 200, 0, 400, 400);
}


TEST(WorldSize, placeAlongAnEdgeBetweenSizes)
{
	// Between maps of one size the same pixel, whatever it is
	for (INT32 const length : { 1280, 1540, 3180, 9580 })
	{
		INT32 wrong = 0;
		for (INT32 pos = -40; pos <= length + 40; ++pos)
		{
			if (PositionOnEdge(MillionthsOfEdge(pos, length), length) != pos) ++wrong;
		}
		EXPECT_EQ(wrong, 0);
	}

	ClassicSizeAfter const after;
	struct { UINT8 direction; UINT8 insertion; } const edges[] =
	{
		{ NORTH, INSERTION_CODE_NORTH }, { EAST, INSERTION_CODE_EAST },
		{ SOUTH, INSERTION_CODE_SOUTH }, { WEST, INSERTION_CODE_WEST }
	};
	for (MapSize const& size : { CentredMapSize(100, 100), CentredMapSize(125, 150), CentredMapSize(300, 100) })
	{
		SetWorldSize(size);
		InitRenderParams(0);
		INT32 const w = gsRightX  - gsLeftX;
		INT32 const h = gsBottomY - gsTopY;
		for (auto const& e : edges)
		{
			for (INT32 const place : { 100000, 300000, 500000, 900000 })
			{
				GridNo const g = EdgeEntryGridNo(e.insertion, place);
				ASSERT_TRUE(IsOnTheMap(g));
				INT16 x;
				INT16 y;
				GetAbsoluteScreenXYFromMapPos(g, &x, &y);
				bool  const across = e.direction == NORTH || e.direction == SOUTH;
				INT32 const along  = across ? x : y;
				INT32 const length = across ? w : h;
				EXPECT_NEAR(along, place / 1000000.0 * length, 40);
				EXPECT_NEAR(across ? y : x, e.direction == NORTH || e.direction == WEST ? 0 : (across ? h : w), 60);
				// and back: a tile's width at the most
				EXPECT_NEAR(PlaceAlongEdge(g, e.direction), place, 1000000.0 * 40 / length);
			}
		}
		EXPECT_EQ(EdgeEntryGridNo(INSERTION_CODE_CENTER, 500000), NOWHERE);
	}
	SetWorldSize(100, 100);
	InitRenderParams(0);
}
#endif
