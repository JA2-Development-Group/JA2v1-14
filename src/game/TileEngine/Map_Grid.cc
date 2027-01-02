#include "Map_Grid.h"
#include "Tactical_Save.h"


static constexpr INT32 CLASSIC_WORLD_MAX = CLASSIC_WORLD_SIDE * CLASSIC_WORLD_SIDE;

// The new land, in a grid that holds the classic part with the most land before and after it
static constexpr INT32 NEW_LAND_BEFORE = MAX_MAP_PERCENT * 8 / 5 - CLASSIC_WORLD_SIDE;
static constexpr INT32 NEW_LAND_SIDE   = 2 * NEW_LAND_BEFORE + CLASSIC_WORLD_SIDE;

static_assert(NEW_LAND_GRID > NOWHERE);
static_assert(NEW_LAND_GRID + NEW_LAND_SIDE * NEW_LAND_SIDE <= 0xfffff); // (Exit_Grids.cc)


GridNo MapGrid(MapSize const& size, GridNo const fixed)
{
	if (fixed >= NEW_LAND_GRID)
	{
		INT32 const n    = fixed - NEW_LAND_GRID;
		INT32 const col  = n % NEW_LAND_SIDE - NEW_LAND_BEFORE + size.offset_col;
		INT32 const row  = n / NEW_LAND_SIDE - NEW_LAND_BEFORE + size.offset_row;
		INT32 const side = size.Side();
		if (col < 0 || side <= col || row < 0 || side <= row) return NOWHERE;
		return row * side + col;
	}
	if (fixed < 0 || CLASSIC_WORLD_MAX <= fixed) return fixed;
	return SameTileOnOtherMap(fixed, MapSize{}, size);
}


GridNo FixedGrid(MapSize const& size, GridNo const tile)
{
	INT32 const side = size.Side();
	if (tile < 0 || side * side <= tile) return tile;
	GridNo const fixed = SameTileOnOtherMap(tile, size, MapSize{});
	if (fixed != NOWHERE) return fixed;
	INT32 const col = tile % side - size.offset_col + NEW_LAND_BEFORE;
	INT32 const row = tile / side - size.offset_row + NEW_LAND_BEFORE;
	return NEW_LAND_GRID + row * NEW_LAND_SIDE + col;
}


GridNo MapGrid(SGPSector const& sector, GridNo const fixed)
{
	return MapGrid(MapSizeOfSector(sector).value_or(MapSize{}), fixed);
}


GridNo FixedGrid(SGPSector const& sector, GridNo const tile)
{
	return FixedGrid(MapSizeOfSector(sector).value_or(MapSize{}), tile);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(MapGrid, classicMapChangesNothing)
{
	for (GridNo const g : { GridNo(-1), 0, 4868, 25599, 25601, NOWHERE })
	{
		EXPECT_EQ(MapGrid(MapSize{}, g), g);
		EXPECT_EQ(FixedGrid(MapSize{}, g), g);
	}
}

TEST(MapGrid, enlargedMap)
{
	// 240 tiles a side, 60 more columns before the classic part, 20 more rows
	MapSize const size{ 150, 150, 60, 20 };
	ASSERT_TRUE(size.IsValid());
	EXPECT_EQ(MapGrid(size, 10 * 160 + 7), 30 * 240 + 67);
	EXPECT_EQ(MapGrid(size, -1), -1);
	EXPECT_EQ(MapGrid(size, NOWHERE), NOWHERE);

	INT32 wrong = 0;
	INT32 exact = 0;
	for (GridNo g = 0; g != 240 * 240; ++g)
	{
		GridNo const fixed = FixedGrid(size, g);
		if (MapGrid(size, fixed) != g) ++wrong;
		if (fixed >= NEW_LAND_GRID) ++exact;
	}
	EXPECT_EQ(wrong, 0);
	EXPECT_EQ(exact, 240 * 240 - 160 * 160);
}

TEST(MapGrid, enlargedAgain)
{
	// a fixed number means the same place after every enlarging
	MapSize const once  = EnlargedMapSize(MapSize{}, 25, 0, 0, 25);
	MapSize const twice = EnlargedMapSize(once, 50, 20, 0, 5);
	ASSERT_TRUE(twice.IsValid());
	INT32      wrong = 0;
	INT32 const side = once.Side();
	for (GridNo g = 0; g != side * side; ++g)
	{
		if (MapGrid(twice, FixedGrid(once, g)) != SameTileOnOtherMap(g, once, twice)) ++wrong;
	}
	EXPECT_EQ(wrong, 0);
	EXPECT_EQ(MapGrid(MapSize{}, FixedGrid(once, 0)), NOWHERE);

	// the far corners of the biggest maps
	for (MapSize const& size : { EnlargedMapSize(MapSize{}, 200, 0, 0, 200), EnlargedMapSize(MapSize{}, 0, 200, 200, 0) })
	{
		ASSERT_TRUE(size.IsValid());
		INT32 const n = size.Side();
		for (GridNo const g : { 0, n - 1, n * n - n, n * n - 1 }) EXPECT_EQ(MapGrid(size, FixedGrid(size, g)), g);
	}
}
#endif
