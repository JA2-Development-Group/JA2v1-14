#include "Roof_Destruction.h"

#include "AI.h"
#include "Animation_Control.h"
#include "Buildings.h"
#include "Campaign_Types.h"
#include "GameInstance.h"
#include "ContentManager.h"
#include "GamePolicy.h"
#include "Handle_Items.h"
#include "FOV.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Isometric_Utils.h"
#include "Items.h"
#include "Logger.h"
#include "Map_Screen_Helicopter.h"
#include "OppList.h"
#include "Overhead.h"
#include "PathAI.h"
#include "Random.h"
#include "Render_Fun.h"
#include "RenderWorld.h"
#include "Rotting_Corpses.h"
#include "SaveLoadMap.h"
#include "Smell.h"
#include "SmokeEffects.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Soldier_Tile.h"
#include "Sound_Control.h"
#include "StrategicMap.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "Vehicle_Particles.h"
#include "Weapons.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <algorithm>
#include <cstdlib>
#include <queue>
#include <stdexcept>
#include <vector>


// A piece of a slanted roof lies on four tiles in a row, west or north of its base tile;
// the pieces of one slope lie side by side.
enum PieceAxis { PIECE_ALONG_X, PIECE_ALONG_Y, NUM_PIECE_AXES };

struct SlantedPiece
{
	GridNo    base;
	PieceAxis axis;
	bool operator ==(SlantedPiece const& o) const { return base == o.base && axis == o.axis; }
};

// The roofs of the map: which there are and which have a wall of their own.
struct RoofGrid
{
	std::vector<bool> roof    = std::vector<bool>(WORLD_MAX, false);
	std::vector<bool> support = std::vector<bool>(WORLD_MAX, false);
};
struct RoofsOfMap
{
	RoofGrid flat;
	RoofGrid slanted[NUM_PIECE_AXES]; // by the base tiles of the pieces
};
// ... and how far each is from a support
struct SupportOfMap
{
	std::vector<UINT16> flat; // empty: not looked at
	std::vector<UINT16> slanted[NUM_PIECE_AXES];
};

static std::vector<GridNo> g_broken;           // roofs the present explosion breaks
static std::vector<SlantedPiece> g_broken_pieces;
static bool                g_somebody_in_air;  // UpdateRoofFalls() has work

static bool                g_roofs_changed;    // UpdateClimbingAfterRoofs() has work
static bool                g_nobody_dies;      // the sector is being saved, no time for a death
static SOLDIERTYPE*        g_blast_owner;      // of the latest blast
static UINT32              g_blast_owner_id;   // ... as long as it is this person

static SupportOfMap        g_support_before;   // before the first blast not looked at yet, else empty
static UINT32              g_collapse_time;

static std::vector<INT32>  g_dust;             // tiles the dust rises from
static UINT32              g_dust_waves;       // still to come
static UINT32              g_dust_time;        // of the next one

static UINT16 const ROOF_REACH       = 2;      // tiles (or pieces) beyond the last support (decision D1)
static UINT32 const COLLAPSE_DELAY   = 500;    // ms after the blast (D7)
static UINT32 const MAX_DUST_PUFFS   = 30;     // in one wave of dust over a collapse
static UINT32 const DUST_WAVES       = 3;
static UINT32 const DUST_WAVE_PAUSE  = 200;    // ms
static UINT16 const RUBBLE_PICTURE   = 22;     // of FIRSTEXPLDEBRIS: dark stones, three pictures
static UINT32 const RUBBLE_PERCENT   = 50;     // of the tiles under a hole


static INT16  const FALL_DAMAGE_MIN   = 15;    // D4: 15-30
static INT16  const FALL_BREATH_LOSS  = 3000;  // 30 points
static INT16  const RUBBLE_DAMAGE_MIN = 5;     // D5: 5-15
static INT32  const BEST_HELMET_TAKES = 75;    // percent of the rubble's damage


INT16 RoofFallDamage(UINT32 const roll)
{
	return FALL_DAMAGE_MIN + INT16(std::min(roll, ROOF_FALL_ROLLS - 1));
}


INT16 RoofRubbleDamage(UINT32 const roll, INT32 const helmet)
{
	INT32 const damage = RUBBLE_DAMAGE_MIN + INT32(std::min(roll, ROOF_RUBBLE_ROLLS - 1));
	INT32 const taken  = std::clamp(helmet, 0, 100) * BEST_HELMET_TAKES;
	return INT16(damage - damage * taken / 10000);
}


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


static bool IsSlantedRoof(LEVELNODE const& n)
{
	if (n.usIndex >= NUMBEROFTILES) return false;
	UINT32 const type = GetTileType(n.usIndex);
	return FIRSTSLANTROOF <= type && type <= SECONDSLANTROOF && n.pStructureData;
}


// the tiles of a piece, from its base tile
static std::vector<GridNo> TilesOfPiece(STRUCTURE const& base)
{
	std::vector<GridNo> tiles;
	DB_STRUCTURE_REF const& ref = *base.pDBStructureRef;
	for (UINT8 i = 0; i != ref.pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const g = base.sGridNo + ref.ppTile[i]->sPosRelToBase;
		if (0 <= g && g < WORLD_MAX) tiles.push_back(GridNo(g));
	}
	return tiles;
}


static PieceAxis AxisOfPiece(STRUCTURE const& base)
{
	DB_STRUCTURE_REF const& ref = *base.pDBStructureRef;
	return ref.pDBStructure->ubNumberOfTiles > 1 && std::abs(ref.ppTile[1]->sPosRelToBase) == 1 ? PIECE_ALONG_X : PIECE_ALONG_Y;
}


static LEVELNODE* FindPiece(SlantedPiece const& p)
{
	for (LEVELNODE* n = gpWorldLevelData[p.base].pRoofHead; n; n = n->pNext)
	{
		if (IsSlantedRoof(*n) && AxisOfPiece(*n->pStructureData) == p.axis) return n;
	}
	return nullptr;
}


static void BlastHitsSlantedRoof(GridNo const grid_no, INT32 const damage)
{
	if (damage <= 0) return;
	for (STRUCTURE* s = gpWorldLevelData[grid_no].pStructureHead; s; s = s->pNext)
	{
		if (!(s->fFlags & STRUCTURE_SLANTED_ROOF)) continue;
		STRUCTURE* const base = FindBaseStructure(s);
		if (!base) continue;
		// (told of the base tile, so that the map's file of changes keeps the damage)
		if (DamageStructure(base, UINT8(std::min(damage, 255)), STRUCTURE_DAMAGE_EXPLOSION, base->sGridNo, 0, 0, nullptr) != STRUCTURE_DESTROYED) continue;
		SlantedPiece const piece{ base->sGridNo, AxisOfPiece(*base) };
		if (std::find(g_broken_pieces.begin(), g_broken_pieces.end(), piece) == g_broken_pieces.end()) g_broken_pieces.push_back(piece);
	}
}


void BlastHitsRoof(GridNo const grid_no, INT32 const damage, UINT32 const dist, UINT32 const reach)
{
	// a roof under the ground is only the darkness over a cave or a cellar
	if (gWorldSector.z != 0) return;
	BlastHitsSlantedRoof(grid_no, damage);
	if (!FlatRoof(grid_no)) return;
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
	DropRoofSmokeToGround(grid_no);
	RemoveSmokeEffectFromTile(grid_no, 1);
	RemoveBlood(grid_no, 1);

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


static void PutRubble(GridNo const grid_no)
{
	if (Random(100) >= RUBBLE_PERCENT || TypeRangeExistsInObjectLayer(grid_no, FIRSTEXPLDEBRIS, SECONDEXPLDEBRIS)) return;
	ApplyMapChangesToMapTempFile app;
	AddObjectToHead(grid_no, GetTileIndexFromTypeSubIndex(FIRSTEXPLDEBRIS, RUBBLE_PICTURE + Random(3)));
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


// The triangle of the gable wall under the end of a slanted roof is a picture without a
// structure in the roof layer, on the tile beside the base of the piece it carries.
static void RemoveGableOf(SlantedPiece const& p, std::vector<RoofChange>& changes)
{
	INT32 const g = p.base + (p.axis == PIECE_ALONG_X ? 1 : WORLD_COLS);
	if (g >= WORLD_MAX) return;
	for (LEVELNODE const* n = gpWorldLevelData[g].pRoofHead; n;)
	{
		LEVELNODE const* const next  = n->pNext;
		UINT16           const index = n->usIndex;
		if (index < NUMBEROFTILES && GetTileFlags(index) & AFRAME_TILE)
		{
			// two pictures for each axis (sub-indices count from 1)
			bool const along_x = GetSubIndexFromTileIndex(index) - 1 <= WALL_AFRAME2;
			if (along_x == (p.axis == PIECE_ALONG_X))
			{
				RemoveRoofTile(GridNo(g), index);
				changes.push_back({ GridNo(g), index, SLM_REMOVE_ROOF });
			}
		}
		n = next;
	}
}


static bool RemoveBrokenPieces(std::vector<RoofChange>& changes, std::vector<GridNo>& open)
{
	std::vector<SlantedPiece> const broken = std::move(g_broken_pieces);
	g_broken_pieces.clear();

	bool gone = false;
	for (SlantedPiece const& p : broken)
	{
		// (a few maps have two pieces in one place)
		while (LEVELNODE const* const n = FindPiece(p))
		{
			UINT16 const index = n->usIndex;
			std::vector<GridNo> const tiles = TilesOfPiece(*n->pStructureData);
			RemoveRoofTile(p.base, index);
			changes.push_back({ p.base, index, SLM_REMOVE_ROOF });
			for (GridNo const g : tiles)
			{
				RemoveWhatIsOnTheRoof(g, changes);
				// the ceiling where a roof is seen through (not kept in the map's file)
				RemoveAllRoofsOfTypeRange(g, SLANTROOFCEILING, SLANTROOFCEILING);
				PutRubble(g);
				open.push_back(g);
				AddTileToRecompileArea(g);
			}
			gone = true;
		}
		RemoveGableOf(p, changes);
	}
	return gone;
}


// A hit by the falling roof, as by any other weapon: with its animation, death, morale and
// the turn waiting for its end.
static void HurtByRoof(SOLDIERTYPE& s, INT16 damage, INT16 const breath, UINT8 const special)
{
	if (s.bLife == 0 || s.uiStatusFlags & SOLDIER_DEAD) return;
	if (g_nobody_dies)
	{
		if (s.bLife <= OKLIFE) return;
		damage = std::min<INT16>(damage, s.bLife - OKLIFE);
	}

	SOLDIERTYPE* owner = g_blast_owner;
	if (owner && (!owner->bActive || !owner->bInSector || owner->uiUniqueSoldierIdValue != g_blast_owner_id)) owner = nullptr;

	gTacticalStatus.ubAttackBusyCount++;
	// (from too far for the death of somebody blown to pieces)
	UINT16 const range = 10;
	EVENT_SoldierGotHit(&s, STRUCTURE_EXPLOSION, damage, breath, s.bDirection, range, owner, special, ANIM_CROUCH, s.sGridNo);
	if (owner && owner->bTeam == OUR_TEAM && s.bTeam != OUR_TEAM) ProcessImplicationsOfPCAttack(owner, &s, REASON_EXPLOSION);
}


static std::vector<SOLDIERTYPE*> PeopleUnder(std::vector<GridNo> const& open)
{
	std::vector<SOLDIERTYPE*> people;
	FOR_EACH_SOLDIER(s)
	{
		if (!s->bInSector || s->bLevel != 0 || s->bLife == 0 || InHelicopter(*s)) continue;
		if (s->uiStatusFlags & (SOLDIER_DEAD | SOLDIER_VEHICLE | SOLDIER_DRIVER | SOLDIER_PASSENGER)) continue;
		// the blast itself has just hurt them, with the splinters of the roof
		if (s->ubMiscSoldierFlags & SOLDIER_MISC_HURT_BY_EXPLOSION) continue;
		if (std::find(open.begin(), open.end(), s->sGridNo) != open.end()) people.push_back(s);
	}
	return people;
}


static void RubbleHits(SOLDIERTYPE& s)
{
	OBJECTTYPE const& helmet     = s.inv[HELMETPOS];
	INT32      const  best       = GCM->getMaxArmourPerClass(ARMOURCLASS_HELMET);
	INT32      const  protection = helmet.usItem != NOTHING && best > 0 ? 100 * ExplosiveEffectiveArmour(&helmet) / best : 0;
	HurtByRoof(s, RoofRubbleDamage(Random(ROOF_RUBBLE_ROLLS), protection), 0, FIRE_WEAPON_ROOF_RUBBLE_SPECIAL);
}


bool RemoveBrokenRoofs()
{
	std::vector<GridNo> const broken = std::move(g_broken);
	g_broken.clear();

	std::vector<RoofChange> changes;
	std::vector<GridNo>     open; // tiles without the roof they had
	bool const pieces_gone = RemoveBrokenPieces(changes, open);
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
		PutRubble(grid_no);
		gone.push_back(grid_no);
		AddTileToRecompileArea(grid_no);
	}
	if (gone.empty() && !pieces_gone) return false;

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
	g_roofs_changed = true;

	open.insert(open.end(), gone.begin(), gone.end());
	std::vector<SOLDIERTYPE*> const under = PeopleUnder(open);
	g_somebody_in_air = true;
	UpdateRoofFalls();
	for (SOLDIERTYPE* const s : under) RubbleHits(*s);
	SetRenderFlags(RENDER_FLAG_FULL);
	return true;
}


std::vector<UINT16> RoofSupportDistances(std::vector<bool> const& roof, std::vector<bool> const& support, INT32 const columns)
{
	INT32 const n = INT32(roof.size());
	std::vector<UINT16> distance(n, NO_ROOF_THERE);
	std::queue<INT32> open;
	for (INT32 i = 0; i != n; ++i)
	{
		if (!roof[i]) continue;
		distance[i] = support[i] ? 0 : ROOF_UNSUPPORTED;
		if (support[i]) open.push(i);
	}
	while (!open.empty())
	{
		INT32 const i = open.front();
		open.pop();
		for (INT32 const step : { -columns, columns, -1, 1 })
		{
			INT32 const k = i + step;
			if (k < 0 || n <= k || distance[k] != ROOF_UNSUPPORTED) continue;
			distance[k] = distance[i] + 1;
			open.push(k);
		}
	}
	return distance;
}


std::vector<INT32> UnsupportedRoofs(std::vector<UINT16> const& before, std::vector<bool> roof, std::vector<bool> const& support, INT32 const columns, UINT16 const reach, bool const edges_fall)
{
	INT32 const n = INT32(roof.size());
	std::vector<INT32> fallen;
	for (;;)
	{
		// with each tile that falls the way to the support may get longer for others
		std::vector<UINT16> const now = RoofSupportDistances(roof, support, columns);
		size_t const old_size = fallen.size();
		for (INT32 i = 0; i != n; ++i)
		{
			if (!roof[i] || support[i]) continue;

			bool falls = now[i] > std::max(reach, before[i]);
			if (!falls && edges_fall)
			{
				INT32 neighbours     = 0;
				INT32 neighbours_was = 0;
				for (INT32 const step : { -columns, columns, -1, 1 })
				{
					INT32 const k = i + step;
					if (k < 0 || n <= k) continue;
					neighbours     += now[k]    != NO_ROOF_THERE;
					neighbours_was += before[k] != NO_ROOF_THERE;
				}
				falls = neighbours < 2 && neighbours < neighbours_was;
			}
			if (falls) fallen.push_back(i);
		}
		if (fallen.size() == old_size) return fallen;
		for (size_t i = old_size; i != fallen.size(); ++i) roof[fallen[i]] = false;
	}
}


// a standing wall or door of the ground floor on this side of the tile that it stands on
static bool WallHolds(GridNo const grid_no, bool const south, bool const east)
{
	if (grid_no < 0) return false;
	for (STRUCTURE* s = gpWorldLevelData[grid_no].pStructureHead; s; s = s->pNext)
	{
		if (!(s->fFlags & STRUCTURE_WALLSTUFF) || s->sCubeOffset != 0) continue;
		if (StructureHeight(s) < PROFILE_Z_SIZE) continue;
		switch (s->ubWallOrientation)
		{
			case INSIDE_TOP_LEFT:
			case OUTSIDE_TOP_LEFT:
				if (south) return true;
				break;

			case INSIDE_TOP_RIGHT:
			case OUTSIDE_TOP_RIGHT:
				if (east) return true;
				break;

			default:
				if (south && east) return true;
				break;
		}
	}
	return false;
}


static bool HasWall(GridNo const g)
{
	return WallHolds(g, true, true) || WallHolds(g - WORLD_COLS, true, false) || WallHolds(g - 1, false, true);
}


static RoofsOfMap LookAtRoofs()
{
	RoofsOfMap m;
	for (INT32 i = 0; i != WORLD_MAX; ++i)
	{
		GridNo const g = GridNo(i);
		if (!gpWorldLevelData[g].pRoofHead) continue;
		if (FlatRoof(g))
		{
			m.flat.roof[g]    = true;
			m.flat.support[g] = HasWall(g);
		}
		for (LEVELNODE const* n = gpWorldLevelData[g].pRoofHead; n; n = n->pNext)
		{
			if (!IsSlantedRoof(*n)) continue;
			RoofGrid& pieces = m.slanted[AxisOfPiece(*n->pStructureData)];
			std::vector<GridNo> const tiles = TilesOfPiece(*n->pStructureData);
			pieces.roof[g]    = true;
			pieces.support[g] = std::any_of(tiles.begin(), tiles.end(), HasWall);
		}
	}
	return m;
}


void RememberRoofSupport(SOLDIERTYPE* const owner)
{
	g_blast_owner    = owner;
	g_blast_owner_id = owner ? owner->uiUniqueSoldierIdValue : 0;

	if (gWorldSector.z != 0 || !g_support_before.flat.empty()) return;
	RoofsOfMap const m = LookAtRoofs();
	g_support_before.flat = RoofSupportDistances(m.flat.roof, m.flat.support, WORLD_COLS);
	for (int axis = 0; axis != NUM_PIECE_AXES; ++axis)
	{
		g_support_before.slanted[axis] = RoofSupportDistances(m.slanted[axis].roof, m.slanted[axis].support, WORLD_COLS);
	}
}


void ScheduleRoofCollapse()
{
	if (!g_support_before.flat.empty()) g_collapse_time = GetJA2Clock() + COLLAPSE_DELAY;
}


static void UpdateDust()
{
	if (g_dust_waves == 0 || INT32(GetJA2Clock() - g_dust_time) < 0) return;
	--g_dust_waves;
	g_dust_time = GetJA2Clock() + DUST_WAVE_PAUSE;
	for (INT32 const g : g_dust)
	{
		if (Random(UINT32(g_dust.size())) >= MAX_DUST_PUFFS) continue;
		INT16 x;
		INT16 y;
		ConvertGridNoToCenterCellXY(GridNo(g), &x, &y);
		SpawnVehicleParticle(VehicleParticle::SHOT_DUST, x, y, INT16(Random(WALL_HEIGHT / 2)));
	}
	if (g_dust_waves == 0) g_dust.clear();
}


static void ShowCollapse(std::vector<INT32> const& fallen)
{
	g_dust       = fallen;
	g_dust_waves = DUST_WAVES;
	g_dust_time  = GetJA2Clock();
	PlayLocationJA2Sample(GridNo(fallen[fallen.size() / 2]), CAVE_COLLAPSE, fallen.size() < 4 ? MIDVOLUME : HIGHVOLUME, 1);
}


static void Collapse(bool const show)
{
	if (g_support_before.flat.empty()) return;
	SupportOfMap const before = std::move(g_support_before);
	g_support_before = SupportOfMap{};

	RoofsOfMap const m = LookAtRoofs();
	std::vector<INT32> fallen = UnsupportedRoofs(before.flat, m.flat.roof, m.flat.support, WORLD_COLS, ROOF_REACH);
	g_broken.assign(fallen.begin(), fallen.end());
	// A piece is held by a wall under it or by its neighbours in the same slope, not by the
	// other slope: that one only leans against it.
	for (int axis = 0; axis != NUM_PIECE_AXES; ++axis)
	{
		for (INT32 const i : UnsupportedRoofs(before.slanted[axis], m.slanted[axis].roof, m.slanted[axis].support, WORLD_COLS, ROOF_REACH, false))
		{
			SlantedPiece const piece{ GridNo(i), PieceAxis(axis) };
			g_broken_pieces.push_back(piece);
			for (GridNo const g : TilesOfPiece(*FindPiece(piece)->pStructureData)) fallen.push_back(g);
		}
	}
	if (fallen.empty()) return;

	if (show) ShowCollapse(fallen);

	gsRecompileAreaTop    = gsRecompileAreaBottom = INT16(fallen[0] / WORLD_COLS);
	gsRecompileAreaLeft   = gsRecompileAreaRight  = INT16(fallen[0] % WORLD_COLS);
	RemoveBrokenRoofs();
	RecompileLocalMovementCostsInAreaWithFlags();
	UpdateClimbingAfterRoofs();
	gsRecompileAreaTop  = gsRecompileAreaBottom = 0;
	gsRecompileAreaLeft = gsRecompileAreaRight  = 0;

	if (!show) return;
	AllTeamsLookForAll(NO_INTERRUPTS);
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bInSector) RevealRoofsAndItems(s, FALSE);
	}
}


void UpdateRoofCollapse()
{
	if (!g_support_before.flat.empty() && INT32(GetJA2Clock() - g_collapse_time) >= 0) Collapse(true);
	UpdateDust();
}


void FinishRoofCollapse()
{
	g_nobody_dies = true;
	Collapse(false);
	g_nobody_dies = false;
}


void ResetRoofCollapse()
{
	g_support_before = SupportOfMap{};
	g_broken.clear();
	g_broken_pieces.clear();
	g_dust.clear();
	g_dust_waves = 0;
	g_somebody_in_air = false;
	g_roofs_changed = false;
	g_blast_owner = nullptr;
}


// (as the climbing itself: between two tiles beside each other, one with a roof)
static bool RoofCanBeClimbed(GridNo const from, INT8 const level)
{
	if (from < 0 || WORLD_MAX <= from) return false;
	bool const up = level == 0;
	if (up ? FindStructure(from, STRUCTURE_ROOF) != nullptr : !FlatRoof(from)) return false;
	for (INT32 const step : { -WORLD_COLS, WORLD_COLS, -1, 1 })
	{
		INT32 const g = from + step;
		if (g < 0 || WORLD_MAX <= g) continue;
		if (up ? FlatRoof(GridNo(g)) != nullptr : !FindStructure(GridNo(g), STRUCTURE_ROOF)) return true;
	}
	return false;
}


void UpdateClimbingAfterRoofs()
{
	if (!g_roofs_changed) return;
	g_roofs_changed = false;

	GenerateBuildings();

	FOR_EACH_SOLDIER(s)
	{
		if (!s->bInSector || s->bLife < OKLIFE) continue;
		if (s->bNextAction == AI_ACTION_MOVE_TO_CLIMB && !RoofCanBeClimbed(s->usNextActionData, s->bLevel))
		{
			s->bNextAction = AI_ACTION_NONE;
		}
		// (whoever is hit just now is stopped by that)
		if (s->bAction != AI_ACTION_MOVE_TO_CLIMB || s->bBeingAttackedCount > 0) continue;
		if (RoofCanBeClimbed(s->usActionData, s->bLevel)) continue;
		CancelAIAction(s);
		s->bNewSituation = IS_NEW_SITUATION;
	}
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

	HurtByRoof(s, RoofFallDamage(Random(ROOF_FALL_ROLLS)), FALL_BREATH_LOSS, FIRE_WEAPON_ROOF_FALL_SPECIAL);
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
#include <string>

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


namespace
{
	// '#' roof, 'W' roof with a wall, '.' none
	struct Roofs
	{
		std::vector<bool> roof;
		std::vector<bool> support;
		INT32             columns;

		Roofs(std::vector<std::string> const& rows) : columns(INT32(rows[0].size()))
		{
			for (std::string const& r : rows)
			{
				for (char const c : r)
				{
					roof.push_back(c != '.');
					support.push_back(c == 'W');
				}
			}
		}

		std::vector<UINT16> Distances() const { return RoofSupportDistances(roof, support, columns); }

		// what is left of it, by rows
		std::vector<std::string> After(Roofs const& before) const
		{
			std::vector<bool> left = roof;
			for (INT32 const i : UnsupportedRoofs(before.Distances(), roof, support, columns, 2)) left[i] = false;
			std::vector<std::string> rows;
			for (size_t i = 0; i != left.size(); ++i)
			{
				if (i % columns == 0) rows.emplace_back();
				rows.back() += !left[i] ? '.' : support[i] ? 'W' : '#';
			}
			return rows;
		}
	};
	using Rows = std::vector<std::string>;
}


TEST(RoofDestruction, supportDistances)
{
	Roofs const r({ "......", ".W###.", "......", ".##..." });
	std::vector<UINT16> const d = r.Distances();
	EXPECT_EQ(d[0], NO_ROOF_THERE);
	EXPECT_EQ(d[7], 0);
	EXPECT_EQ(d[10], 3);
	EXPECT_EQ(d[19], ROOF_UNSUPPORTED);
}


TEST(RoofDestruction, unsupportedFalls)
{
	Rows const hall{ "..........", ".WWWWWWWW.", ".W######W.", ".W######W.", ".W######W.", ".W######W.", ".W######W.", ".WWWWWWWW.", ".........." };
	// a hall wider than the reach stays, and a shed that never had walls
	EXPECT_EQ(Roofs(hall).After(Roofs(hall)), hall);
	Rows const shed{ "......", ".####.", ".####.", "......" };
	EXPECT_EQ(Roofs(shed).After(Roofs(shed)), shed);

	// one wall gone: the roof ends two tiles from the others
	Rows const house{ "........", ".WWWWWW.", ".W####W.", ".W####W.", ".W####W.", ".W####W.", ".WWWWWW.", "........" };
	Rows const open { "........", ".WWWWWW.", ".######.", ".######.", ".######.", ".######.", ".######.", "........" };
	Rows const left { "........", ".WWWWWW.", ".######.", ".######.", "........", "........", "........", "........" };
	EXPECT_EQ(Roofs(open).After(Roofs(house)), left);

	// all walls gone: all of it
	Rows const bare{ "........", ".######.", ".######.", ".######.", ".######.", ".######.", ".######.", "........" };
	Rows const none(8, "........");
	EXPECT_EQ(Roofs(bare).After(Roofs(house)), none);

	// a hole in the middle takes nothing with it
	Rows const hole{ "........", ".WWWWWW.", ".W####W.", ".W#..#W.", ".W#..#W.", ".W####W.", ".WWWWWW.", "........" };
	EXPECT_EQ(Roofs(hole).After(Roofs(house)), hole);

	// the neighbour's house stays
	Rows const two      { "..........", ".WWWW.WWW.", ".W##W.W#W.", ".WWWW.WWW.", ".........." };
	Rows const one_bare { "..........", ".####.WWW.", ".####.W#W.", ".####.WWW.", ".........." };
	Rows const one      { "..........", "......WWW.", "......W#W.", "......WWW.", ".........." };
	EXPECT_EQ(Roofs(one_bare).After(Roofs(two)), one);

	// a tile left alone at the end of a strip falls, one with a wall stays
	Rows const strip_was{ ".....", ".W##.", ".W##.", "....." };
	Rows const strip    { ".....", ".W##.", ".W...", "....." };
	Rows const strip_end{ ".....", ".W...", ".W...", "....." };
	EXPECT_EQ(Roofs(strip).After(Roofs(strip_was)), strip_end);
}


TEST(RoofDestruction, unsupportedPiecesFall)
{
	// the pieces of one slope side by side, each with its wall under the eaves
	auto const after = [](std::string const& was, std::string const& now)
	{
		Roofs const before({ was });
		Roofs const r({ now });
		std::string left = now;
		for (INT32 const i : UnsupportedRoofs(before.Distances(), r.roof, r.support, r.columns, 2, false)) left[i] = '.';
		return left;
	};
	// the end of a slope is no reason to fall
	EXPECT_EQ(after(".WWWWWWWWW.", ".WWWWWWWWW."), ".WWWWWWWWW.");
	// a short gap in the wall is bridged, a long one is not
	EXPECT_EQ(after(".WWWWWWWWW.", ".WWW###WWW."), ".WWW###WWW.");
	EXPECT_EQ(after(".WWWWWWWWW.", ".W#######W."), ".W##...##W.");
	EXPECT_EQ(after(".WWWWWWWWW.", ".WWWW#####."), ".WWWW##....");
	// two hold on beside a hole, the third is too far
	EXPECT_EQ(after(".WWWWWWWWW.", ".WW#.###WW."), ".WW#..##WW.");
	EXPECT_EQ(after(".WWWWWWWWW.", ".####.####."), "...........");
	// a shed without walls stays
	EXPECT_EQ(after(".####.", ".####."), ".####.");
}


TEST(RoofDestruction, fallAndRubbleDamage)
{
	EXPECT_EQ(RoofFallDamage(0), 15);
	EXPECT_EQ(RoofFallDamage(ROOF_FALL_ROLLS - 1), 30);
	EXPECT_EQ(RoofRubbleDamage(0, 0), 5);
	EXPECT_EQ(RoofRubbleDamage(ROOF_RUBBLE_ROLLS - 1, 0), 15);
	// the better the helmet the less gets through, but never nothing
	EXPECT_EQ(RoofRubbleDamage(ROOF_RUBBLE_ROLLS - 1, 28), 12);
	EXPECT_EQ(RoofRubbleDamage(ROOF_RUBBLE_ROLLS - 1, 100), 4);
	EXPECT_EQ(RoofRubbleDamage(ROOF_RUBBLE_ROLLS - 1, 150), 4);
	EXPECT_EQ(RoofRubbleDamage(0, 100), 2);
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
