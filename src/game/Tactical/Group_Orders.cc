#include "Group_Orders.h"

#include "Animation_Control.h"
#include "Animation_Data.h"
#include "Dialogue_Control.h"
#include "Font_Control.h"
#include "Handle_UI.h"
#include "Helicopter.h"
#include "Isometric_Utils.h"
#include "Message.h"
#include "Overhead.h"
#include "PathAI.h"
#include "Soldier.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Structure.h"
#include "Text.h"
#include "Timer_Control.h"
#include "Turn_Based_Input.h"
#include "Vehicles.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <SDL.h>
#include <string_theory/format>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <queue>
#include <set>
#include <vector>


namespace
{
UINT32 const GROUP_TICK_MS         =   250; // how often the orders are looked at; one boards at a time
UINT32 const GROUP_RETRY_MS        =   700; // between two attempts of one who can't go on
UINT32 const GROUP_NEW_PLACE_MS    =  5000; // a vehicle that got no nearer looks for another place
UINT32 const GROUP_GIVE_UP_MS      = 25000; // without getting any nearer
UINT32 const GROUP_NO_START_MS     =  8000; // ... for one who found no way to begin with
int    const GROUP_PLACE_RADIUS    =    24; // tiles around the click a vehicle may stop in
UINT32 const GROUP_WORK_MS         =    60; // looking for places in one tick; the rest with the next ones
int    const GROUP_PATH_TRIES      =     5; // places tried for a vehicle, each needs a path
int    const GROUP_FLIGHT_DISTANCE =     9; // tiles between two hovering helicopters

struct Boarder
{
	SOLDIERTYPE* merc;
	SOLDIERTYPE* vehicle; // another one from the moment an empty vehicle gets its first person
	INT8         vehicle_id;
	GridNo       place;  // where he goes to, NOWHERE while he has none
	bool         boards; // from there he can get in
	UINT32       next;   // when he may try again
	UINT32       since;  // when he last got anywhere
	GridNo       at;
};

struct Driver
{
	SOLDIERTYPE* vehicle;
	GridNo       dest;   // the click
	GridNo       place;  // its own one there
	std::vector<GridNo> covers; // the tiles it will stand on
	UINT32       next;
	UINT32       since;
	UINT32       moved;  // when it was last given another place
	GridNo       at;
	bool         waits;  // its turn to get a place hasn't come yet
	bool         reverse;
	GridNo       headed; // where it was going when the order came
	std::vector<GridNo> mercs_place; // in a mixed group: where its mercs walk to, and around it
};

std::vector<Boarder> g_boarders;
std::vector<Driver>  g_drivers;
UINT32               g_group_tick = 0;


int GroupDistance(GridNo const a, GridNo const b)
{
	return std::max(std::abs(a % WORLD_COLS - b % WORLD_COLS), std::abs(a / WORLD_COLS - b / WORLD_COLS));
}


// The tiles around one in the order of the way to them, so that a place behind a wall
// comes late or not at all. passable(tile, direction): may one step onto it that way
std::vector<GridNo> TilesByWay(GridNo const from, int const radius, std::function<bool(GridNo, UINT8)> const& passable)
{
	typedef std::pair<int, GridNo> Entry;
	std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
	std::set<GridNo>    done;
	std::vector<GridNo> tiles;
	open.push({ 0, from });
	while (!open.empty())
	{
		auto const [way, tile] = open.top();
		open.pop();
		if (!done.insert(tile).second) continue;
		tiles.push_back(tile);
		for (UINT8 d = 0; d != NUM_WORLD_DIRECTIONS; ++d)
		{
			GridNo const next = NewGridNo(tile, DirectionInc(d));
			if (next == tile || GroupDistance(next, from) > radius || done.count(next)) continue;
			if (!passable(next, d)) continue;
			open.push({ way + (d & 1 ? 7 : 5), next });
		}
	}
	return tiles;
}


bool GroundPassable(GridNo const g, UINT8 const direction)
{
	UINT8 const cost = gubWorldMovementCosts[g][direction][0];
	return GridNoOnVisibleWorldTile(g) && cost < TRAVELCOST_BLOCKED && cost != TRAVELCOST_FENCE;
}


void GroupNoPath(SOLDIERTYPE const& s)
{
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, st_format_printf(TacticalStr[NO_PATH_FOR_MERC], s.name));
}


bool StandsStill(SOLDIERTYPE const& s)
{
	return (gAnimControl[s.usAnimState].uiFlags & ANIM_STATIONARY) != 0 && !HelicopterIsOnItsWay(s);
}


bool InGroup(SOLDIERTYPE const& s)
{
	return s.bInSector && s.uiStatusFlags & SOLDIER_MULTI_SELECTED;
}


// ----- getting in

// the tiles the vehicle stands on
std::vector<GridNo> StandsOn(SOLDIERTYPE const& vs)
{
	std::vector<GridNo> tiles;
	DB_STRUCTURE_REF const* const now = VehicleFootprintNow(vs);
	if (!now)
	{
		tiles.push_back(vs.sGridNo);
		return tiles;
	}
	DB_STRUCTURE_REF const& ref = *now;
	for (UINT8 i = 0; i != ref.pDBStructure->ubNumberOfTiles; ++i)
	{
		if (ref.ppTile[i]->fFlags & TILE_PASSABLE) continue;
		tiles.push_back(GridNo(vs.sGridNo + ref.ppTile[i]->sPosRelToBase));
	}
	return tiles;
}


int DistanceTo(std::vector<GridNo> const& tiles, GridNo const g)
{
	int least = WORLD_COLS;
	for (GridNo const t : tiles) least = std::min(least, GroupDistance(g, t));
	return least;
}


bool PlaceTaken(GridNo const g, SOLDIERTYPE const& except)
{
	return std::any_of(g_boarders.begin(), g_boarders.end(), [&](Boarder const& b) { return b.merc != &except && b.place == g; });
}


// Sends him to a free tile beside the vehicle; to one near it when all those are taken
bool WalkUp(Boarder& b)
{
	SOLDIERTYPE&       s  = *b.merc;
	SOLDIERTYPE const& vs = *b.vehicle;
	b.place = NOWHERE;
	if (s.bLevel != 0) return false;

	std::vector<GridNo> const stands = StandsOn(vs);
	struct Place { int ring; int way; GridNo tile; };
	std::vector<Place> places;
	std::set<GridNo>   seen;
	int const RINGS = 4;
	for (GridNo const t : stands)
	for (int y = -RINGS; y <= RINGS; ++y)
	for (int x = -RINGS; x <= RINGS; ++x)
	{
		int const g = t + y * WORLD_COLS + x;
		if (g < 0 || WORLD_MAX <= g || !GridNoOnVisibleWorldTile(GridNo(g)) || !seen.insert(GridNo(g)).second) continue;
		int ring = DistanceTo(stands, GridNo(g));
		if (ring == 0 || PlaceTaken(GridNo(g), s)) continue;
		if (g != s.sGridNo && !NewOKDestination(&s, GridNo(g), TRUE, 0)) continue;
		if (ring == 1)
		{
			// not through a wall or a fence
			bool reaches = false;
			for (UINT8 d = 0; d != NUM_WORLD_DIRECTIONS && !reaches; ++d)
			{
				GridNo const next = NewGridNo(GridNo(g), DirectionInc(d));
				reaches = next != g && std::find(stands.begin(), stands.end(), next) != stands.end() && GroundPassable(next, d);
			}
			if (!reaches) ring = 2;
		}
		places.push_back({ ring, PythSpacesAway(s.sGridNo, GridNo(g)), GridNo(g) });
	}
	std::sort(places.begin(), places.end(), [](Place const& a, Place const& c)
	{
		return a.ring != c.ring ? a.ring < c.ring : a.way != c.way ? a.way < c.way : a.tile < c.tile;
	});

	s.fDelayedMovement = FALSE;
	int tries = 0;
	for (Place const& p : places)
	{
		if (p.tile == s.sGridNo && StandsStill(s))
		{
			b.place  = p.tile;
			b.boards = p.ring == 1;
			return true;
		}
		if (++tries > GROUP_PATH_TRIES) break;
		gfGetNewPathThroughPeople = TRUE; // (as any group's move)
		bool const goes = EVENT_InternalGetNewSoldierPath(&s, p.tile, s.usUIMovementMode, TRUE, s.fNoAPToFinishMove);
		gfGetNewPathThroughPeople = FALSE;
		if (!goes) continue;
		b.place  = p.tile;
		b.boards = p.ring == 1;
		return true;
	}
	return false;
}


bool VehicleTakesPeople(SOLDIERTYPE const& vs)
{
	return vs.bActive && vs.bInSector && OK_ENTERABLE_VEHICLE(&vs) && OKUseVehicle(vs.ubProfile) && HelicopterOnGround(vs);
}


// Only he leaves the player's selection by that, see LeaveSelectionForVehicle()
void GetIn(Boarder const& b)
{
	SOLDIERTYPE& s = *b.merc;
	UnSetUIBusy(&s);
	PutSoldierInVehicle(s, GetVehicle(b.vehicle->bVehicleID));
}


// The vehicle's soldier. An empty vehicle belongs to nobody: when the first one gets in, it
// changes sides, and that makes a new soldier of it
SOLDIERTYPE* SoldierOfVehicle(INT8 const vehicle_id)
{
	FOR_EACH_SOLDIER(s)
	{
		if (s->uiStatusFlags & SOLDIER_VEHICLE && s->bVehicleID == vehicle_id) return s;
	}
	return nullptr;
}


void UpdateBoarders(UINT32 const now)
{
	for (Boarder& b : g_boarders) b.vehicle = SoldierOfVehicle(b.vehicle_id);

	// those whose order is over
	g_boarders.erase(std::remove_if(g_boarders.begin(), g_boarders.end(), [](Boarder const& b)
	{
		SOLDIERTYPE const& s = *b.merc;
		return !s.bActive || !OkControllableMerc(&s) || s.uiStatusFlags & (SOLDIER_DRIVER | SOLDIER_PASSENGER) || s.bCollapsed ||
			!b.vehicle || !VehicleTakesPeople(*b.vehicle) ||
			Soldier{b.merc}.hasPendingAction() || // told to do something else
			(b.place != NOWHERE && s.sFinalDestination != b.place && s.sFinalDestination != s.sGridNo);
	}), g_boarders.end());

	// no seat any more: the rest stays outside
	for (size_t i = 0; i != g_boarders.size();)
	{
		SOLDIERTYPE* const vs = g_boarders[i].vehicle;
		if (IsEnoughSpaceInVehicle(GetVehicle(vs->bVehicleID))) { ++i; continue; }
		auto const of_it = [vs](Boarder const& b) { return b.vehicle == vs; };
		int  const left  = int(std::count_if(g_boarders.begin(), g_boarders.end(), of_it));
		g_boarders.erase(std::remove_if(g_boarders.begin(), g_boarders.end(), of_it), g_boarders.end());
		ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, ST::format("There are no more seats in {}: {} of the group stay outside.", vs->name, left));
		i = 0;
	}

	for (size_t i = 0; i != g_boarders.size(); ++i)
	{
		Boarder&     b = g_boarders[i];
		SOLDIERTYPE& s = *b.merc;
		if (b.at != s.sGridNo)
		{
			b.at    = s.sGridNo;
			b.since = now;
		}
		if (IsVehicleMoving(*b.vehicle))
		{
			b.place = NOWHERE; // (it drives off: he goes after it when it stops)
			b.next  = now + GROUP_RETRY_MS;
			if (now - b.since < GROUP_GIVE_UP_MS) continue;
		}
		if (b.place == s.sGridNo && b.boards && StandsStill(s) && DistanceTo(StandsOn(*b.vehicle), s.sGridNo) == 1)
		{
			GetIn(b);
			g_boarders.erase(g_boarders.begin() + i);
			return; // the next one with the next tick
		}
		if (now - b.since >= GROUP_GIVE_UP_MS)
		{
			GroupNoPath(s);
			g_boarders.erase(g_boarders.begin() + i);
			return;
		}
		if (now < b.next || !StandsStill(s)) continue;
		b.next = now + GROUP_RETRY_MS;
		WalkUp(b);
	}
}


// ----- driving

std::vector<GridNo> TilesOf(DB_STRUCTURE_REF const& ref, GridNo const base)
{
	std::vector<GridNo> tiles;
	for (UINT8 i = 0; i != ref.pDBStructure->ubNumberOfTiles; ++i)
	{
		tiles.push_back(GridNo(base + ref.ppTile[i]->sPosRelToBase));
	}
	return tiles;
}


// Another one of the order that hasn't got to its place will still make way
bool WillLeave(SOLDIERTYPE const& s)
{
	return std::any_of(g_drivers.begin(), g_drivers.end(), [&](Driver const& d) { return d.vehicle == &s && d.place != s.sGridNo; });
}


// Does the vehicle fit there, standing in that direction: no obstacle, no water, no roof,
// nobody who stays there and no other vehicle's place
bool FitsAt(SOLDIERTYPE const& vs, GridNo const g, DB_STRUCTURE_REF const& ref, std::set<GridNo> const& taken, bool const all_stay)
{
	for (UINT8 i = 0; i != ref.pDBStructure->ubNumberOfTiles; ++i)
	{
		INT32 const t = g + ref.ppTile[i]->sPosRelToBase;
		if (t < 0 || WORLD_MAX <= t || !GridNoOnVisibleWorldTile(GridNo(t)) || taken.count(GridNo(t))) return false;
		if (gpWorldLevelData[t].sHeight != gpWorldLevelData[vs.sGridNo].sHeight) return false;
		for (STRUCTURE const* st = gpWorldLevelData[t].pStructureHead; st; st = st->pNext)
		{
			if (!(st->fFlags & STRUCTURE_PERSON) || st->fFlags & STRUCTURE_PASSABLE || st->usStructureID >= TOTAL_SOLDIERS) continue;
			SOLDIERTYPE const& o = GetMan(st->usStructureID);
			if (&o != &vs && (all_stay || !WillLeave(o)) && o.bVisible != -1) return false;
		}
	}
	return InternalOkayToAddStructureToWorld(g, 0, &ref, GetStructureID(&vs), TRUE) && VehicleFootprintTerrainOK(g, ref);
}


// The nearest place to the click that is its own
bool FindPlace(Driver& d, bool const all_stay)
{
	SOLDIERTYPE& vs = *d.vehicle;
	std::set<GridNo> taken;
	if (!HelicopterFlies(vs)) taken.insert(d.mercs_place.begin(), d.mercs_place.end());
	for (Driver const& o : g_drivers)
	{
		if (&o != &d && o.place != NOWHERE && HelicopterFlies(*o.vehicle) == HelicopterFlies(vs)) taken.insert(o.covers.begin(), o.covers.end());
	}

	if (HelicopterFlies(vs))
	{
		// over everything, only not into one another
		for (GridNo const g : TilesByWay(d.dest, 3 * GROUP_FLIGHT_DISTANCE, [](GridNo const n, UINT8) { return GridNoOnVisibleWorldTile(n); }))
		{
			bool free = true;
			for (GridNo const t : taken) free = free && GroupDistance(g, t) >= GROUP_FLIGHT_DISTANCE;
			FOR_EACH_IN_TEAM(o, OUR_TEAM)
			{
				if (o == &vs || !o->bInSector || !HelicopterFlies(*o)) continue;
				bool const in_order = std::any_of(g_drivers.begin(), g_drivers.end(), [&](Driver const& e) { return e.vehicle == o; });
				if (!in_order && GroupDistance(g, o->helicopter.target != NOWHERE && HelicopterIsOnItsWay(*o) ? GridNo(o->helicopter.target) : o->sGridNo) < GROUP_FLIGHT_DISTANCE) free = false;
			}
			if (!free) continue;
			d.place  = g;
			d.covers = { g };
			return true;
		}
		return false;
	}

	std::vector<GridNo> const tiles = TilesByWay(d.dest, GROUP_PLACE_RADIUS, GroundPassable);
	// first with room to turn, then wherever it fits as it gets there
	for (bool const room : { true, false })
	{
		int tries = 0;
		std::vector<GridNo> failed;
		for (GridNo const g : tiles)
		{
			// (a tile beside one it can't get to is no better)
			if (std::any_of(failed.begin(), failed.end(), [g](GridNo const f) { return GroupDistance(f, g) < 3; })) continue;
			int fits = 0, ways = 0;
			for (UINT8 dir = 0; dir != NUM_WORLD_DIRECTIONS; ++dir)
			{
				DB_STRUCTURE_REF const* const ref = VehicleFootprint(vs, dir);
				if (!ref) continue;
				++ways;
				if (FitsAt(vs, g, *ref, taken, all_stay)) ++fits;
				else if (room) break;
			}
			if (room ? fits != ways || ways == 0 : fits == 0) continue;

			UINT8 last = vs.bDirection;
			if (g != vs.sGridNo)
			{
				// (the others are no wall: they will make way, or it waits)
				gfEstimatePath = !all_stay;
				INT32 const way = FindBestPath(&vs, g, vs.bLevel, WALKING, NO_COPYROUTE, all_stay ? 0 : PATH_THROUGH_PEOPLE);
				gfEstimatePath = FALSE;
				if (way == 0)
				{
					failed.push_back(g);
					if (++tries == GROUP_PATH_TRIES) break;
					continue;
				}
				last = LastPathDirection();
			}
			DB_STRUCTURE_REF const* const as_it_stands = VehicleFootprint(vs, last);
			if (!as_it_stands || !FitsAt(vs, g, *as_it_stands, taken, all_stay)) continue;

			d.place = g;
			d.covers.clear();
			for (UINT8 dir = 0; dir != NUM_WORLD_DIRECTIONS; ++dir)
			{
				DB_STRUCTURE_REF const* const ref = room ? VehicleFootprint(vs, dir) : as_it_stands;
				if (!ref) continue;
				std::vector<GridNo> const t = TilesOf(*ref, g);
				d.covers.insert(d.covers.end(), t.begin(), t.end());
			}
			return true;
		}
	}
	return false;
}


bool DriveThere(Driver& d)
{
	SOLDIERTYPE& vs = *d.vehicle;
	if (vs.sGridNo == d.place && StandsStill(vs)) return true;
	vs.fDelayedMovement = FALSE; // (it would go through the others)
	vs.usUIMovementMode = GetMoveStateBasedOnStance(&vs, gAnimControl[vs.usAnimState].ubEndHeight);
	return EVENT_InternalGetNewSoldierPath(&vs, d.place, vs.usUIMovementMode, TRUE, vs.fNoAPToFinishMove);
}


// The vehicles of a new order get their places and set off one after another, the nearest
// first. Each needs a way over the whole map (a tenth of a second on a big one), so a column
// gets them over a few ticks: the game goes on meanwhile
void StartDrivers()
{
	UINT32 const began = SDL_GetTicks();
	for (;;)
	{
		auto const i = std::find_if(g_drivers.begin(), g_drivers.end(), [](Driver const& d) { return d.waits; });
		if (i == g_drivers.end()) return;
		i->waits = false;
		SOLDIERTYPE& vs = *i->vehicle;
		bool const sent_elsewhere = vs.sFinalDestination != i->headed && vs.sFinalDestination != vs.sGridNo;
		if (sent_elsewhere || !vs.bActive || !OkControllableMerc(&vs) || !CanVehicleDriveInTactical(vs))
		{
			g_drivers.erase(i);
		}
		else if (!FindPlace(*i, false))
		{
			GroupNoPath(vs);
			CancelGroupOrder(vs);
		}
		else
		{
			UINT32 const now = GetJA2Clock();
			i->next  = now + GROUP_RETRY_MS;
			i->since = i->moved = now;
			vs.bReverse = i->reverse;
			Soldier{&vs}.removePendingAction();
			// (no way yet: the others still stand before it, UpdateDrivers() tries again)
			DriveThere(*i);
			InternalDoMercBattleSound(&vs, BATTLE_SOUND_OK1, BATTLE_SND_LOWER_VOLUME);
		}
		if (SDL_GetTicks() - began >= GROUP_WORK_MS) return;
	}
}


void UpdateDrivers(UINT32 const now)
{
	g_drivers.erase(std::remove_if(g_drivers.begin(), g_drivers.end(), [](Driver const& d)
	{
		SOLDIERTYPE const& s = *d.vehicle;
		if (d.waits) return false;
		if (!s.bActive || !OkControllableMerc(&s) || !CanVehicleDriveInTactical(s)) return true;
		if (HelicopterFlies(s)) return !HelicopterIsOnItsWay(s) || s.helicopter.target != d.place;
		return s.sFinalDestination != d.place && s.sFinalDestination != s.sGridNo; // sent elsewhere
	}), g_drivers.end());

	bool const all_there = std::all_of(g_drivers.begin(), g_drivers.end(), [](Driver const& d) { return !d.waits && d.vehicle->sGridNo == d.place && StandsStill(*d.vehicle); });
	if (all_there) g_drivers.clear();

	for (size_t i = 0; i != g_drivers.size(); ++i)
	{
		Driver&      d  = g_drivers[i];
		SOLDIERTYPE& vs = *d.vehicle;
		if (d.waits) continue;
		if (d.at != vs.sGridNo)
		{
			d.at    = vs.sGridNo;
			d.since = now;
		}
		if (vs.sGridNo == d.place || !StandsStill(vs)) continue; // (its place stays its own until all are there)
		if (now - d.since >= GROUP_GIVE_UP_MS)
		{
			GroupNoPath(vs);
			CancelGroupOrder(vs);
			return;
		}
		if (now < d.next) continue;
		d.next = now + GROUP_RETRY_MS;
		if (now - std::max(d.since, d.moved) >= GROUP_NEW_PLACE_MS)
		{
			d.moved = now;
			GridNo              const place  = d.place;
			std::vector<GridNo> const covers = d.covers;
			if (!FindPlace(d, true))
			{
				d.place  = place;
				d.covers = covers;
			}
		}
		DriveThere(d);
	}
}
}


bool MayJoinGroup(SOLDIERTYPE const& s)
{
	if (!OkControllableMerc(&s) || s.uiStatusFlags & (SOLDIER_PASSENGER | SOLDIER_DRIVER)) return false;
	return !(s.uiStatusFlags & SOLDIER_VEHICLE) || IsDrivingVehicleBody(s);
}


bool OrderGroupToBoard(SOLDIERTYPE& vehicle)
{
	if (gTacticalStatus.uiFlags & INCOMBAT || !gTacticalStatus.fAtLeastOneGuyOnMultiSelect) return false;

	std::vector<SOLDIERTYPE*> mercs;
	SOLDIERTYPE const* const sel = GetSelectedMan();
	bool const fast = sel && sel->fUIMovementFast;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!InGroup(*s) || !OkControllableMerc(s) || s->uiStatusFlags & (SOLDIER_VEHICLE | SOLDIER_DRIVER | SOLDIER_PASSENGER)) continue;
		if (s->uiStatusFlags & SOLDIER_ROBOT && !CanRobotBeControlled(s)) continue;
		if (s->bCollapsed) continue;
		mercs.push_back(s);
	}
	if (mercs.size() < 2) return false;

	// the nearest ones first, they get the seats
	std::stable_sort(mercs.begin(), mercs.end(), [&](SOLDIERTYPE const* const a, SOLDIERTYPE const* const b)
	{
		return PythSpacesAway(a->sGridNo, vehicle.sGridNo) < PythSpacesAway(b->sGridNo, vehicle.sGridNo);
	});
	for (SOLDIERTYPE* const s : mercs) CancelGroupOrder(*s);

	UINT32 const now = GetJA2Clock();
	for (SOLDIERTYPE* const s : mercs)
	{
		s->fUIMovementFast  = fast;
		s->usUIMovementMode = GetMoveStateBasedOnStance(s, gAnimControl[s->usAnimState].ubEndHeight);
		s->fUIMovementFast  = FALSE;
		s->bReverse         = FALSE;
		Soldier{s}.removePendingAction();
		Boarder b{ s, &vehicle, vehicle.bVehicleID, NOWHERE, false, now + GROUP_RETRY_MS, now, s->sGridNo };
		if (s->bLevel != 0)
		{
			GroupNoPath(*s);
			continue;
		}
		// (the others of the group may stand all around him: UpdateBoarders() tries again)
		if (!WalkUp(b)) b.since = now - (GROUP_GIVE_UP_MS - GROUP_NO_START_MS);
		g_boarders.push_back(b);
		InternalDoMercBattleSound(s, BATTLE_SOUND_OK1, BATTLE_SND_LOWER_VOLUME);
	}
	return true;
}


void OrderVehicleGroupToMove(GridNo const dest)
{
	UINT32 const now = GetJA2Clock();
	std::vector<Driver> group;
	bool on_foot = false;
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (!InGroup(*s)) continue;
		if (!(s->uiStatusFlags & SOLDIER_VEHICLE))
		{
			on_foot = true;
			continue;
		}
		CancelGroupOrder(*s);
		if (!CanVehicleDriveInTactical(*s))
		{
			SayWhyVehicleCantDrive(*s);
			continue;
		}
		if (!HelicopterFlies(*s) && gpWorldLevelData[dest].sHeight != gpWorldLevelData[s->sGridNo].sHeight)
		{
			GroupNoPath(*s);
			continue;
		}
		group.push_back(Driver{ s, dest, NOWHERE, {}, now, now, now, s->sGridNo, true, gUIUseReverse != 0, s->sFinalDestination, {} });
	}
	if (group.empty()) return;

	// the nearest vehicle takes the nearest place, so none has to pass another
	std::stable_sort(group.begin(), group.end(), [&](Driver const& a, Driver const& b)
	{
		return PythSpacesAway(a.vehicle->sGridNo, dest) < PythSpacesAway(b.vehicle->sGridNo, dest);
	});
	if (on_foot)
	{
		// the mercs of the group walk to the very tile: it stays free
		for (Driver& d : group)
		for (int y = -1; y <= 1; ++y)
		for (int x = -1; x <= 1; ++x)
		{
			d.mercs_place.push_back(GridNo(dest + y * WORLD_COLS + x));
		}
	}
	g_drivers.insert(g_drivers.end(), group.begin(), group.end());
	StartDrivers();
}


void CancelGroupOrder(SOLDIERTYPE const& s)
{
	g_boarders.erase(std::remove_if(g_boarders.begin(), g_boarders.end(), [&](Boarder const& b) { return b.merc == &s; }), g_boarders.end());
	g_drivers.erase(std::remove_if(g_drivers.begin(), g_drivers.end(), [&](Driver const& d) { return d.vehicle == &s; }), g_drivers.end());
}


void CancelGroupOrders()
{
	g_boarders.clear();
	g_drivers.clear();
}


void UpdateGroupOrders()
{
	if (g_boarders.empty() && g_drivers.empty()) return;
	if (gTacticalStatus.uiFlags & INCOMBAT)
	{
		CancelGroupOrders();
		return;
	}
	StartDrivers();
	UINT32 const now = GetJA2Clock();
	if (now - g_group_tick < GROUP_TICK_MS) return;
	g_group_tick = now;
	UpdateBoarders(now);
	UpdateDrivers(now);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(GroupOrders, TilesByWay)
{
	GridNo const from = 80 * WORLD_COLS + 80;
	auto const open = TilesByWay(from, 3, [](GridNo, UINT8) { return true; });
	EXPECT_EQ(open.size(), 49u);
	EXPECT_EQ(open.front(), from);
	EXPECT_EQ(GroupDistance(open[1], from), 1);
	EXPECT_EQ(GroupDistance(open.back(), from), 3);

	// a wall right beside it with an opening 2 tiles away: the tile behind it comes after
	// all those nearer by the way, and behind a closed one there is nothing
	auto const wall = [&](bool const gap) { return TilesByWay(from, 3, [&, gap](GridNo const g, UINT8)
	{
		int const x = g % WORLD_COLS - 80, y = g / WORLD_COLS - 80;
		return x != 1 || (gap && y == 2);
	}); };
	auto const at = [](std::vector<GridNo> const& v, GridNo const g) { return std::find(v.begin(), v.end(), g) - v.begin(); };
	auto const with_gap = wall(true);
	EXPECT_LT(at(with_gap, GridNo(from - 2)), at(with_gap, GridNo(from + 2)));
	EXPECT_LT(at(with_gap, GridNo(from + 2)), ptrdiff_t(with_gap.size()));
	auto const closed = wall(false);
	EXPECT_EQ(closed.size(), 28u);
	EXPECT_EQ(at(closed, GridNo(from + 2)), ptrdiff_t(closed.size()));
}


TEST(GroupOrders, Distance)
{
	EXPECT_EQ(GroupDistance(80 * WORLD_COLS + 80, 80 * WORLD_COLS + 80), 0);
	EXPECT_EQ(GroupDistance(80 * WORLD_COLS + 80, 82 * WORLD_COLS + 79), 2);
	EXPECT_EQ(GroupDistance(0, WORLD_COLS - 1), WORLD_COLS - 1); // the row's other end
}
#endif
