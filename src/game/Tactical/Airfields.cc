#include "Airfields.h"

#include "Isometric_Utils.h"
#include "TileDef.h"
#include "WorldDef.h"

#include <algorithm>


std::optional<Runway> FindRunway(RoadMap const& road, INT32 const x, INT32 const y, bool const along_x, INT32 const half,
	INT32 const least_length, INT32 const least_width)
{
	INT32 const along  = along_x ? x : y;
	INT32 const across = along_x ? y : x;
	INT32 const width  = std::max(least_width, 2 * half + 1);
	auto const is_road = [&](INT32 const a, INT32 const c) { return along_x ? road(a, c) : road(c, a); };
	auto const row = [&](INT32 const a, INT32 const from, INT32 const to)
	{
		for (INT32 c = from; c <= to; ++c)
		{
			if (!is_road(a, c)) return false;
		}
		return true;
	};
	auto const column = [&](INT32 const c, INT32 const from, INT32 const to)
	{
		for (INT32 a = from; a <= to; ++a)
		{
			if (!is_road(a, c)) return false;
		}
		return true;
	};

	std::optional<Runway> best;
	for (INT32 first = across + half - width + 1; first <= across - half; ++first)
	{
		INT32 const last = first + width - 1;
		if (!row(along, first, last)) continue;
		Runway r{ along_x, along, along, first, last };
		while (row(r.from - 1, first, last)) --r.from;
		while (row(r.to   + 1, first, last)) ++r.to;
		if (!best || r.Length() > best->Length()) best = r;
	}
	if (!best || best->Length() < least_length) return {};
	// as wide as it is over its whole length
	while (column(best->side_from - 1, best->from, best->to)) --best->side_from;
	while (column(best->side_to   + 1, best->from, best->to)) ++best->side_to;
	return best;
}


bool IsRunwaySurface(INT32 const x, INT32 const y)
{
	if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y) return false;
	UINT8 const terrain = gpWorldLevelData[y * WORLD_COLS + x].ubTerrainID;
	return terrain == PAVED_ROAD || terrain == DIRT_ROAD;
}


bool MapHasRunway(INT32 const least_length, INT32 const least_width)
{
	// (such a strip holds one of these tiles, whatever its place)
	INT32 const step = std::max(1, least_length);
	for (bool const along_x : { true, false })
	{
		for (INT32 a = step - 1; a < WORLD_COLS; a += step)
		{
			for (INT32 c = least_width - 1; c < WORLD_ROWS; c += least_width)
			{
				if (FindRunway(IsRunwaySurface, along_x ? a : c, along_x ? c : a, along_x, 0, least_length, least_width)) return true;
			}
		}
	}
	return false;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

#include <string>
#include <vector>

TEST(Airfields, FindRunway)
{
	// 12 wide and 93 long from the north to the south, and a street 3 wide across it
	RoadMap const road = [](INT32 const x, INT32 const y)
	{
		return (59 <= x && x <= 70 && 24 <= y && y <= 116) || (0 <= x && x < 160 && 60 <= y && y <= 62);
	};
	auto const r = FindRunway(road, 64, 100, false, 2, 70, 6);
	ASSERT_TRUE(r);
	EXPECT_FALSE(r->along_x);
	EXPECT_EQ(r->from, 24);
	EXPECT_EQ(r->to, 116);
	EXPECT_EQ(r->side_from, 59);
	EXPECT_EQ(r->side_to, 70);
	// at its edge: both main wheels have to be on it
	EXPECT_TRUE(FindRunway(road,  61, 100, false, 2, 70, 6));
	EXPECT_FALSE(FindRunway(road, 60, 100, false, 2, 70, 6));
	EXPECT_FALSE(FindRunway(road, 72, 100, false, 2, 70, 6));
	// not across it, not along the street, not when it has to be longer
	EXPECT_FALSE(FindRunway(road, 64, 100, true, 2, 70, 6));
	EXPECT_FALSE(FindRunway(road, 20, 61, true, 0, 70, 6));
	EXPECT_TRUE(FindRunway(road,  20, 61, true, 0, 70, 3));
	EXPECT_FALSE(FindRunway(road, 64, 100, false, 2, 94, 6));
}


TEST(Airfields, FindRunwayTakesTheLongestStrip)
{
	// a wide place with a runway of 6 along its western edge
	RoadMap const road = [](INT32 const x, INT32 const y)
	{
		return (10 <= x && x <= 15 && 10 <= y && y <= 90) || (10 <= x && x <= 40 && 40 <= y && y <= 60);
	};
	auto const r = FindRunway(road, 13, 50, false, 2, 70, 6);
	ASSERT_TRUE(r);
	EXPECT_EQ(r->Length(), 81);
	EXPECT_EQ(r->Width(), 6);
	EXPECT_FALSE(FindRunway(road, 25, 50, false, 2, 70, 6));
}

#endif
