#include "Helicopter_Travel.h"

#include "Assignments.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "Helicopter.h"
#include "Interface.h"
#include "Map_Screen_Helicopter.h"
#include "MapScreen.h"
#include "Map_Screen_Interface.h"
#include "Message.h"
#include "Overhead.h"
#include "Queen_Command.h"
#include "JAScreens.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Strategic_Movement_Costs.h"
#include "Strategic_Pathing.h"
#include "VehicleModel.h"
#include "Vehicles.h"

#include <string_theory/format>

#include <algorithm>


namespace {

constexpr INT16 HELI_FULL_TANK = 10000;

ST::string g_path_refusal;


void TravelSays(ST::string const& text)
{
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, text);
}


// how many sectors lead away from the first one
INT32 PathLegs(PathSt const* const path)
{
	INT32 legs = 0;
	for (PathSt const* p = path; p && p->pNext; p = p->pNext) ++legs;
	return legs;
}


// none of its sectors is under a hostile SAM site
bool PathThroughFreeAir(PathSt const* const path)
{
	if (!path || !path->pNext) return false;
	for (PathSt const* p = path; p; p = p->pNext)
	{
		if (!HelicopterMayCross(SGPSector::FromStrategicIndex(INT16(p->uiSectorId)))) return false;
	}
	return true;
}


// a way of this group if it went by air or by road
PathSt* BuildPathBy(GROUP const& g, UINT8 const mask, INT16 const from, INT16 const to)
{
	GROUP copy{ g };
	copy.ubTransportationMask = mask;
	return BuildAStrategicPath(from, to, copy, FALSE);
}


SOLDIERTYPE& HelicopterSoldierOf(GROUP const& g)
{
	return GetSoldierStructureForVehicle(GetVehicleFromMvtGroup(g));
}

}


HelicopterLook const* TravellingHelicopter(GROUP const& g)
{
	if (!g.fPlayer || !g.fVehicle) return nullptr;
	for (VEHICLETYPE const& v : pVehicleList)
	{
		if (!v.fValid || v.ubMovementGroup != g.ubGroupID || !IsModelHelicopter(v)) continue;
		auto const& look = GCM->getVehicle(v.ubVehicleType)->helicopter_look;
		return look ? &*look : nullptr;
	}
	return nullptr;
}


bool HelicopterGroupInAir(GROUP const& g)
{
	return g.ubTransportationMask == AIR && TravellingHelicopter(g);
}


bool HelicopterMayCross(SGPSector const& s)
{
	return s.IsValid() && !StrategicMap[s.AsStrategicIndex()].fEnemyAirControlled && SectorIsPassable(s.AsByte());
}


bool HelicopterPathIsByAir(GROUP const& g, PathSt const* const path)
{
	if (!TravellingHelicopter(g)) return false;
	// (a road is a last resort: one all through free air there never is)
	return g.fBetweenSectors ? g.ubTransportationMask == AIR : PathThroughFreeAir(path);
}


bool SoldierPathIsByAir(SOLDIERTYPE const& s, PathSt const* const path)
{
	if (!IsHelicopterTraveller(s)) return false;
	GROUP const* const g = GetSoldierGroup(s);
	return g && HelicopterPathIsByAir(*g, path);
}


bool IsHelicopterTraveller(SOLDIERTYPE const& s)
{
	INT32 const id =
		s.uiStatusFlags & SOLDIER_VEHICLE ? s.bVehicleID :
		s.bAssignment == VEHICLE          ? s.iVehicleId : -1;
	if (id < 0 || id >= INT32(pVehicleList.size())) return false;
	VEHICLETYPE const& v = pVehicleList[id];
	return v.fValid && IsModelHelicopter(v);
}


PathSt* PlotHelicopterPath(GROUP const& g, PathSt const* const so_far, INT16 const from, INT16 const to, bool& whole)
{
	g_path_refusal = ST::string{};
	whole          = false;
	HelicopterLook const* const look = TravellingHelicopter(g);
	if (!look) return nullptr;

	bool const begun  = g.fBetweenSectors;
	bool const by_air = begun ? g.ubTransportationMask == AIR :
		PathLegs(so_far) == 0 || PathThroughFreeAir(so_far);
	if (by_air)
	{
		if (PathSt* const p = BuildPathBy(g, AIR, from, to))
		{
			INT32 const legs = PathLegs(so_far) + PathLegs(p);
			INT32 const most = look->fuel_per_sector == 0 ? legs : HelicopterSoldierOf(g).sBreathRed / look->fuel_per_sector;
			if (legs <= most) return p;
			ClearStrategicPathList(p, 0);
			g_path_refusal = ST::format("The helicopter's fuel lasts for {} sectors by air, that way has {}.", most, legs);
			return nullptr;
		}
		if (begun)
		{
			g_path_refusal = "The helicopter can't fly there: the enemy controls the airspace.";
			return nullptr;
		}
	}

	INT16 const start = by_air && so_far ? INT16(so_far->uiSectorId) : from;
	PathSt* const p = start == to ? nullptr : BuildPathBy(g, CAR, start, to);
	whole = p && start != from;
	if (!p) g_path_refusal = "The helicopter can't get there: the enemy controls the airspace and no road leads there.";
	return p;
}


ST::string const& HelicopterPathRefusal()
{
	return g_path_refusal;
}


void SetHelicopterTravelMode(GROUP& g, PathSt const* const path)
{
	// (on its way it goes on as it began)
	if (g.fBetweenSectors || PathLegs(path) == 0 || !TravellingHelicopter(g)) return;
	g.ubTransportationMask = PathThroughFreeAir(path) ? AIR : CAR;
}


bool SetHelicopterExitMode(GROUP& g, SOLDIERTYPE const& leaves, UINT8 const direction)
{
	HelicopterLook const* const look = TravellingHelicopter(g);
	if (!look || g.fBetweenSectors) return true;
	SGPSector to = g.ubSector;
	switch (direction)
	{
		case NORTH_STRATEGIC_MOVE: --to.y; break;
		case EAST_STRATEGIC_MOVE:  ++to.x; break;
		case SOUTH_STRATEGIC_MOVE: ++to.y; break;
		case WEST_STRATEGIC_MOVE:  --to.x; break;
		default: return true;
	}
	bool const by_air = HelicopterMayCross(g.ubSector) && HelicopterMayCross(to) &&
		HelicopterSoldierOf(g).sBreathRed >= look->fuel_per_sector;
	g.ubTransportationMask = by_air ? AIR : CAR;
	return by_air || !(HelicopterFlies(leaves) || FlyingHelicopterWith(leaves));
}


INT32 HelicopterMinutesPerSector(GROUP const& g)
{
	HelicopterLook const* const look = TravellingHelicopter(g);
	return look ? look->minutes_per_sector : AIR_TRAVEL_TIME;
}


INT16 HelicopterFuelForLeg(GROUP const& g, UINT32 const minutes)
{
	HelicopterLook const* const look = TravellingHelicopter(g);
	if (!look) return 0;
	return INT16(std::min<UINT32>(look->fuel_per_sector * minutes / look->minutes_per_sector, HELI_FULL_TANK));
}


// The sector after this one on its way; not valid: this is the last
static SGPSector NextOnHelicopterPath(GROUP const& g, SGPSector const& reached)
{
	PathSt const* p = GetGroupMercPathPtr(g);
	while (p && INT16(p->uiSectorId) != reached.AsStrategicIndex()) p = p->pNext;
	return p && p->pNext ? SGPSector::FromStrategicIndex(INT16(p->pNext->uiSectorId)) : SGPSector();
}


// Why it can't go on in the air from this sector; empty: it can
static ST::string WhyHelicopterStops(GROUP const& g, SGPSector const& reached, SGPSector const& next)
{
	if (!HelicopterMayCross(reached) || !HelicopterMayCross(next)) return "the enemy controls the airspace ahead";
	INT16 const fuel = HelicopterSoldierOf(g).sBreathRed - HelicopterFuelForLeg(g, g.uiTraverseTime);
	if (fuel < HelicopterFuelForLeg(g, HelicopterMinutesPerSector(g))) return "it has no fuel to fly on";
	if (!CarCanTravel(GetVehicleFromMvtGroup(g))) return "nobody can fly it any more";
	return {};
}


bool HelicopterFliesOver(GROUP const& g, SGPSector const& reached)
{
	if (!g.fBetweenSectors || !HelicopterGroupInAir(g)) return false;
	SGPSector const next = NextOnHelicopterPath(g, reached);
	return next.IsValid() && WhyHelicopterStops(g, reached, next).empty() && !AnyMercInGroupCantContinueMoving(g);
}


void StopHelicopterAtSector(GROUP& g, SGPSector const& reached)
{
	if (!HelicopterGroupInAir(g)) return;
	SGPSector const next = NextOnHelicopterPath(g, reached);
	if (!next.IsValid()) return;
	ST::string const why = WhyHelicopterStops(g, reached, next);
	if (!why.empty())
	{
		TravelSays(ST::format("{} lands in {}: {}.", VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType), reached.AsShortString(), why));
	}
	ClearMercPathsAndWaypointsForAllInGroup(g);
	StopTimeCompression();
}


void HelicoptersMindAirspace()
{
	FOR_EACH_PLAYER_GROUP(i)
	{
		GROUP& g = *i;
		if (!g.fBetweenSectors || !HelicopterGroupInAir(g)) continue;
		// (where both are hostile now it lands in the nearer one, the next)
		if (HelicopterMayCross(g.ubNext) || !HelicopterMayCross(g.ubSector)) continue;
		TravelSays(ST::format("{} turns back to {}: the enemy controls the airspace ahead.",
			VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType), g.ubSector.AsShortString()));
		ClearMercPathsAndWaypointsForAllInGroup(g);
		RebuildWayPointsForGroupPath(nullptr, g);
		StopTimeCompression();
	}
}


void HelicoptersHoverOnMap(UINT32 const seconds)
{
	if (seconds == 0) return;
	// (one that has come within this time has paid for it by the sector)
	static bool hovered[TOTAL_SOLDIERS];
	FOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		HelicopterLook const* const look = HelicopterLookOf(*s);
		bool const before = hovered[s->ubID];
		bool const hovers = look && s->bInSector && !HelicopterOnGround(*s);
		hovered[s->ubID]  = hovers;
		if (!look) continue;
		HelicopterForgetsBattle(*s);
		if (guiCurrentScreen != MAP_SCREEN || !hovers || !before || s->sBreathRed <= 0) continue;
		static UINT32 rest; // of a minute, in fuel x 60
		rest += std::min<UINT32>(seconds, 24 * 60 * 60) * look->hover_fuel_per_minute;
		INT32 const fuel = std::min<INT32>(rest / 60, s->sBreathRed);
		rest %= 60;
		s->sBreathRed = INT16(s->sBreathRed - fuel);
		s->bBreath    = INT8((s->sBreathRed + 99) / 100);
		if (s->sBreathRed > 0) continue;
		TravelSays(ST::format("{} has no fuel left to hover.", VehicleLongName(GetVehicle(s->bVehicleID).ubVehicleType)));
		StopTimeCompression();
	}
}


void HelicopterRefuelsAtSite(SOLDIERTYPE& s)
{
	if (!HelicopterLookOf(s) || s.bLife <= 0 || s.fBetweenSectors || s.sSector.z != 0) return;
	if (s.sBreathRed >= HELI_FULL_TANK || !HelicopterOnGround(s)) return;
	if (!IsFuelOfferedInSector(s.sSector.AsStrategicIndex()) || NumHostilesInSector(s.sSector) > 0) return;
	s.sBreathRed = HELI_FULL_TANK;
	s.bBreath    = 100;
	TravelSays(ST::format("{} is refuelled in {}.", VehicleLongName(GetVehicle(s.bVehicleID).ubVehicleType), s.sSector.AsShortString()));
	fInterfacePanelDirty     = DIRTYLEVEL2;
	fTeamPanelDirty          = TRUE;
	fCharacterInfoPanelDirty = TRUE;
}
