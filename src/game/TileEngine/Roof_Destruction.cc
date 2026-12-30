#include "Roof_Destruction.h"

#include "AI.h"
#include "Animation_Control.h"
#include "GameInstance.h"
#include "ContentManager.h"
#include "GamePolicy.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Isometric_Utils.h"
#include "Logger.h"
#include "Map_Screen_Helicopter.h"
#include "Overhead.h"
#include "PathAI.h"
#include "Random.h"
#include "Render_Fun.h"
#include "RenderWorld.h"
#include "Rotting_Corpses.h"
#include "SaveLoadMap.h"
#include "SmokeEffects.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Tile.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "TileDef.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <vector>


static std::vector<GridNo> g_broken;           // roofs the present explosion breaks
static bool                g_somebody_in_air;  // UpdateRoofFalls() has work


// the pictures of a flat roof, as in the editor (NewSmooth.cc)
static UINT8 const g_rims[] =
{
	0,
	ROOF_SIDE_LEFT,
	ROOF_SIDE_TOP,
	ROOF_SIDE_TOP    | ROOF_SIDE_LEFT,
	ROOF_SIDE_BOTTOM,
	ROOF_SIDE_RIGHT,
	ROOF_SIDE_BOTTOM | ROOF_SIDE_RIGHT,
	ROOF_SIDE_TOP    | ROOF_SIDE_RIGHT,
	ROOF_SIDE_BOTTOM | ROOF_SIDE_LEFT,
};
static UINT16 const MIDDLE_PICTURE  = 9;
static UINT16 const MIDDLE_PICTURES = 3;


UINT8 RoofRims(UINT16 const sub_index)
{
	return sub_index < std::size(g_rims) ? g_rims[sub_index] : 0;
}


UINT16 RoofPictureForRims(UINT8 const rims)
{
	UINT8 const vertical   = rims & ROOF_SIDE_TOP  ? ROOF_SIDE_TOP  : rims & ROOF_SIDE_BOTTOM;
	UINT8 const horizontal = rims & ROOF_SIDE_LEFT ? ROOF_SIDE_LEFT : rims & ROOF_SIDE_RIGHT;
	for (UINT16 i = 1; i != std::size(g_rims); ++i)
	{
		if (g_rims[i] == (vertical | horizontal)) return i;
	}
	return 0;
}


bool BlastBreaksFlatRoof(INT32 const damage, UINT32 const strength, UINT32 const dist, UINT32 const reach, UINT32 const roll)
{
	if (dist > reach || damage <= 0 || UINT32(damage) < strength) return false;
	return dist < 2 || dist < reach || roll < 50;
}


static LEVELNODE* FlatRoof(GridNo const grid_no)
{
	return TypeRangeExistsInRoofLayer(grid_no, FIRSTROOF, FOURTHROOF);
}


void BlastHitsRoof(GridNo const grid_no, INT32 const damage, UINT32 const dist, UINT32 const reach)
{
	// a roof under the ground is only the darkness over a cave or a cellar
	if (gWorldSector.z != 0 || !FlatRoof(grid_no)) return;
	if (!BlastBreaksFlatRoof(damage, gamepolicy(flat_roof_strength), dist, reach, Random(100))) return;
	if (std::find(g_broken.begin(), g_broken.end(), grid_no) == g_broken.end()) g_broken.push_back(grid_no);
}


// the node with its structure, else bullets go on hitting a roof that isn't there
static void DeleteStructureOf(LEVELNODE* const n)
{
	if (!n->pStructureData) return;
	DeleteStructureFromWorld(n->pStructureData);
	n->pStructureData = nullptr;
}


void RemoveRoofTile(GridNo const grid_no, UINT16 const tile_index)
{
	for (LEVELNODE* n = gpWorldLevelData[grid_no].pRoofHead; n; n = n->pNext)
	{
		if (n->usIndex != tile_index) continue;
		DeleteStructureOf(n);
		RemoveRoof(grid_no, tile_index);
		return;
	}
}


void AddRoofTile(GridNo const grid_no, UINT16 const tile_index)
{
	if (IndexExistsInRoofLayer(grid_no, tile_index)) return;
	try
	{
		LEVELNODE* const n = AddRoofToHead(grid_no, tile_index);
		if (LEVELNODE const* const land = gpWorldLevelData[grid_no].pLandHead)
		{
			n->ubShadeLevel        = land->ubShadeLevel;
			n->ubSumLights         = land->ubSumLights;
			n->ubMaxLights         = land->ubMaxLights;
			n->ubNaturalShadeLevel = land->ubNaturalShadeLevel;
		}
	}
	catch (std::exception const& e)
	{
		SLOGW("No roof (tile {}) could be put at {}: {}", tile_index, grid_no, e.what());
	}
}


void RemoveOnRoofTile(GridNo const grid_no, UINT16 const tile_index)
{
	for (LEVELNODE* n = gpWorldLevelData[grid_no].pOnRoofHead; n; n = n->pNext)
	{
		if (n->usIndex != tile_index || n->uiFlags & (LEVELNODE_ITEM | LEVELNODE_CACHEDANITILE | LEVELNODE_ANIMATION)) continue;
		DeleteStructureOf(n);
		RemoveOnRoofFromLevelNode(grid_no, n);
		return;
	}
}


static void RemoveWhatIsOnTheRoof(GridNo const grid_no, std::vector<RoofChange>& changes)
{
	DropRoofItemsToGround(grid_no);
	DropRoofCorpsesToGround(grid_no);
	RemoveSmokeEffectFromTile(grid_no, 1);

	// chimneys and the like
	for (LEVELNODE* n = gpWorldLevelData[grid_no].pOnRoofHead; n;)
	{
		LEVELNODE* const next = n->pNext;
		if (!(n->uiFlags & (LEVELNODE_ITEM | LEVELNODE_CACHEDANITILE | LEVELNODE_ANIMATION)) && n->usIndex < NUMBEROFTILES)
		{
			changes.push_back({ grid_no, n->usIndex, SLM_REMOVE_ONROOF });
			DeleteStructureOf(n);
			RemoveOnRoofFromLevelNode(grid_no, n);
		}
		n = next;
	}
}


// the roof ends here now: a picture with the rims it has and those it needs
static void ReshapeRoof(GridNo const grid_no, UINT8 const new_rims, std::vector<RoofChange>& changes)
{
	LEVELNODE* const old = FlatRoof(grid_no);
	if (!old) return;

	UINT16 const old_index = old->usIndex;
	UINT16 const sub_index = RoofPictureForRims(RoofRims(GetSubIndexFromTileIndex(old_index)) | new_rims);
	UINT16 const index     = GetTileIndexFromTypeSubIndex(GetTileType(old_index), sub_index != 0 ? sub_index : MIDDLE_PICTURE + Random(MIDDLE_PICTURES));
	if (index == old_index) return;

	LEVELNODE const was = *old;
	RemoveRoofTile(grid_no, old_index);
	changes.push_back({ grid_no, old_index, SLM_REMOVE_ROOF });
	AddRoofTile(grid_no, index);
	changes.push_back({ grid_no, index, SLM_ROOF });
	if (LEVELNODE* const n = FlatRoof(grid_no))
	{
		// seen or hidden and lit as the old one
		n->uiFlags            |= was.uiFlags & (LEVELNODE_HIDDEN | LEVELNODE_REVEAL);
		n->ubShadeLevel        = was.ubShadeLevel;
		n->ubSumLights         = was.ubSumLights;
		n->ubMaxLights         = was.ubMaxLights;
		n->ubNaturalShadeLevel = was.ubNaturalShadeLevel;
	}
	AddTileToRecompileArea(grid_no);
}


bool RemoveBrokenRoofs()
{
	std::vector<GridNo> const broken = std::move(g_broken);
	g_broken.clear();

	std::vector<RoofChange> changes;
	std::vector<GridNo>     gone;
	for (GridNo const grid_no : broken)
	{
		LEVELNODE const* n = FlatRoof(grid_no);
		if (!n) continue;

		RemoveWhatIsOnTheRoof(grid_no, changes);
		for (; n; n = FlatRoof(grid_no))
		{
			UINT16 const index = n->usIndex;
			RemoveRoofTile(grid_no, index);
			changes.push_back({ grid_no, index, SLM_REMOVE_ROOF });
		}
		// the marker under a merc on the roof lies in the same layer
		RemoveRoof(grid_no, FIRSTPOINTERS11);
		gone.push_back(grid_no);
		AddTileToRecompileArea(grid_no);
	}
	if (gone.empty()) return false;

	static struct { INT16 step; UINT8 rim; } const sides[] =
	{
		{ -WORLD_COLS, ROOF_SIDE_BOTTOM },
		{  WORLD_COLS, ROOF_SIDE_TOP    },
		{          -1, ROOF_SIDE_RIGHT  },
		{           1, ROOF_SIDE_LEFT   },
	};
	for (GridNo const grid_no : gone)
	{
		for (auto const& s : sides)
		{
			GridNo const beside = grid_no + s.step;
			if (beside < 0 || WORLD_MAX <= beside) continue;
			ReshapeRoof(beside, s.rim, changes);
		}
	}

	AddRoofChangesToMapTempFile(changes);

	g_somebody_in_air = true;
	UpdateRoofFalls();
	SetRenderFlags(RENDER_FLAG_FULL);
	return true;
}


static bool HasLostTheRoof(SOLDIERTYPE const& s)
{
	return
		s.bActive && s.bInSector && s.bLevel == SECOND_LEVEL &&
		!(s.uiStatusFlags & (SOLDIER_DEAD | SOLDIER_VEHICLE | SOLDIER_DRIVER | SOLDIER_PASSENGER)) &&
		!InHelicopter(s) && GridNoOnVisibleWorldTile(s.sGridNo) &&
		!FlatRoofAboveGridNo(s.sGridNo);
}


static bool IsBetweenLevels(UINT16 const state)
{
	switch (state)
	{
		case CLIMBUPROOF:
		case CLIMBDOWNROOF:
		case FALLOFF:
		case FALLFORWARD_ROOF:
			return true;
	}
	return false;
}


// The tile itself or the nearest free one, rather in the same room than behind a wall.
static GridNo PlaceToFall(SOLDIERTYPE& s)
{
	GridNo const from = s.sGridNo;
	if (NewOKDestination(&s, from, TRUE, 0)) return from;

	INT32 const REACH = 6;
	GridNo best      = from;
	INT32  best_cost = INT32_MAX;
	for (INT32 dy = -REACH; dy <= REACH; ++dy)
	{
		for (INT32 dx = -REACH; dx <= REACH; ++dx)
		{
			auto const g = GridNoFromRowColumn(from / WORLD_COLS + dy, from % WORLD_COLS + dx);
			if (!g || !GridNoOnVisibleWorldTile(*g)) continue;
			INT32 const cost = dx * dx + dy * dy + (GetRoom(*g) != GetRoom(from) ? 2 * REACH * REACH : 0);
			if (cost >= best_cost || !NewOKDestination(&s, *g, TRUE, 0)) continue;
			best      = *g;
			best_cost = cost;
		}
	}
	return best;
}


static void ComeDown(SOLDIERTYPE& s)
{
	if (s.bLife >= OKLIFE)
	{
		EVENT_StopMerc(&s);
		s.bNewSituation = IS_NEW_SITUATION;
	}

	// (also lets go of the tile on the roof level)
	GridNo const to = PlaceToFall(s);
	RemoveSoldierFromGridNo(s);
	SetSoldierHeight(&s, 0);
	TeleportSoldier(s, to, true);

	if (&s == GetSelectedMan() && gsInterfaceLevel != 0) ChangeInterfaceLevel(0);
}


void UpdateRoofFalls()
{
	if (!g_somebody_in_air) return;

	g_somebody_in_air = false;
	FOR_EACH_SOLDIER(s)
	{
		if (!HasLostTheRoof(*s)) continue;
		if (IsBetweenLevels(s->usAnimState) || IsBetweenLevels(s->usPendingAnimation))
		{
			g_somebody_in_air = true;
			continue;
		}
		ComeDown(*s);
	}
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(RoofDestruction, rims)
{
	// every picture with rims is found again by them
	for (UINT16 i = 1; i <= 8; ++i) EXPECT_EQ(RoofPictureForRims(RoofRims(i)), i);
	// the middle and unknown pictures have none
	for (UINT16 const i : { 0, 9, 10, 11, 12, 14 }) EXPECT_EQ(RoofRims(i), 0);
	EXPECT_EQ(RoofPictureForRims(0), 0);

	// a hole beside the edge makes a corner
	EXPECT_EQ(RoofPictureForRims(RoofRims(2) | ROOF_SIDE_RIGHT), 7);
	// no pictures for these: the top and the left side go first
	EXPECT_EQ(RoofPictureForRims(ROOF_SIDE_TOP | ROOF_SIDE_BOTTOM), 2);
	EXPECT_EQ(RoofPictureForRims(ROOF_SIDE_LEFT | ROOF_SIDE_RIGHT), 1);
	EXPECT_EQ(RoofPictureForRims(0xF), 3);
}


TEST(RoofDestruction, strengthAndReach)
{
	EXPECT_FALSE(BlastBreaksFlatRoof(39, 40, 0, 3, 0));
	EXPECT_TRUE( BlastBreaksFlatRoof(40, 40, 0, 3, 99));
	EXPECT_TRUE( BlastBreaksFlatRoof(40, 40, 2, 3, 99));
	// half of the outermost ring survives
	EXPECT_TRUE( BlastBreaksFlatRoof(90, 40, 3, 3, 49));
	EXPECT_FALSE(BlastBreaksFlatRoof(90, 40, 3, 3, 50));
	EXPECT_FALSE(BlastBreaksFlatRoof(90, 40, 4, 3, 0));
	// but beside the middle the strength alone decides
	EXPECT_TRUE( BlastBreaksFlatRoof(90, 40, 1, 1, 99));
	// a roof of no strength needs a blast nevertheless
	EXPECT_FALSE(BlastBreaksFlatRoof(0, 0, 0, 3, 0));
}


TEST(RoofDestruction, nothingLeftToHit)
{
	GridNo const grid_no = 70 * WORLD_COLS + 80;
	alignas(DB_STRUCTURE_TILE) std::byte memory[sizeof(DB_STRUCTURE_TILE)]{};
	DB_STRUCTURE_TILE* tiles[]{ reinterpret_cast<DB_STRUCTURE_TILE*>(memory) };
	DB_STRUCTURE roof{};
	roof.ubNumberOfTiles = 1;
	roof.fFlags          = STRUCTURE_NORMAL_ROOF;
	DB_STRUCTURE_REF const ref{ &roof, tiles };

	MAP_ELEMENT& me = gpWorldLevelData[grid_no];
	UINT16 const index = GetTileIndexFromTypeSubIndex(FIRSTROOF, 9);
	LEVELNODE* const n = new LEVELNODE{};
	n->usIndex = index;
	ASSERT_NE(AddStructureToWorld(grid_no, 1, &ref, n), nullptr);
	me.pRoofHead = n;

	RemoveRoofTile(grid_no, index);
	EXPECT_EQ(me.pRoofHead, nullptr);
	EXPECT_EQ(me.pStructureHead, nullptr);
}

#endif
