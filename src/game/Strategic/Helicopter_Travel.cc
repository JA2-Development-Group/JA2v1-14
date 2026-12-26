#include "Helicopter_Travel.h"

#include "Assignments.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Finances.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "Dialogue_Control.h"
#include "Directories.h"
#include "Game_Clock.h"
#include "Game_Event_Hook.h"
#include "Game_Events.h"
#include "Helicopter.h"
#include "Interface.h"
#include "Interface_Panels.h"
#include "LaptopSave.h"
#include "Map_Screen_Helicopter.h"
#include "Map_Information.h"
#include "MapScreen.h"
#include "Map_Screen_Interface.h"
#include "Message.h"
#include "Map_Screen_Interface_Bottom.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Random.h"
#include "JAScreens.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "SoundMan.h"
#include "Sound_Control.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Strategic_Movement_Costs.h"
#include "Strategic_Pathing.h"
#include "Text.h"
#include "VehicleModel.h"
#include "Vehicles.h"

#include <string_theory/format>

#include <algorithm>
#include <vector>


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


ST::string HelicopterNameOf(GROUP const& g)
{
	return VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType);
}


// by air all the way, and it can fly
bool MayBeginByAir(GROUP const& g, PathSt const* const path)
{
	return PathThroughFreeAir(path) && !HelicopterTooDamaged(HelicopterSoldierOf(g));
}


ST::string DamagedHelicopterText(SOLDIERTYPE const& s)
{
	return ST::format("The helicopter is too damaged to leave the sector: condition {}, it needs {}.",
		s.bLife, GetHelicopterFlightMinCondition());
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
	return g.fBetweenSectors ? g.ubTransportationMask == AIR : MayBeginByAir(g, path);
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

	// (one that waits in the air above a sector can't take a road either)
	bool const begun  = g.fBetweenSectors || HelicopterHoldsAbove(g);
	bool const damaged = HelicopterTooDamaged(HelicopterSoldierOf(g));
	if (damaged)
	{
		// (not by road either: it stays where it is until it is repaired)
		g_path_refusal = begun && g.ubTransportationMask == AIR ?
			ST::string("The helicopter is too damaged to fly on: it has to land.") : DamagedHelicopterText(HelicopterSoldierOf(g));
		return nullptr;
	}
	bool const by_air  = begun ? g.ubTransportationMask == AIR :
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
	if (!p)
	{
		g_path_refusal = "The helicopter can't get there: the enemy controls the airspace and no road leads there.";
	}
	return p;
}


ST::string const& HelicopterPathRefusal()
{
	return g_path_refusal;
}


void SetHelicopterTravelMode(GROUP& g, PathSt const* const path)
{
	// (on its way it goes on as it began)
	if (g.fBetweenSectors || HelicopterHoldsAbove(g) || PathLegs(path) == 0 || !TravellingHelicopter(g)) return;
	g.ubTransportationMask = MayBeginByAir(g, path) ? AIR : CAR;
}


bool SetHelicopterExitMode(GROUP& g, SOLDIERTYPE const& leaves, UINT8 const direction)
{
	HelicopterLook const* const look = TravellingHelicopter(g);
	if (!look || g.fBetweenSectors) return true;
	if (HelicopterTooDamaged(HelicopterSoldierOf(g))) return false;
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


ST::string WhyHelicopterStaysInSector(SOLDIERTYPE const& s)
{
	if (!IsHelicopterTraveller(s)) return {};
	SOLDIERTYPE const& h = GetSoldierStructureForVehicle(
		pVehicleList[s.uiStatusFlags & SOLDIER_VEHICLE ? s.bVehicleID : s.iVehicleId]);
	return HelicopterTooDamaged(h) ? DamagedHelicopterText(h) : ST::string{};
}


bool HelicopterStaysForRepairs(GROUP const& g)
{
	return TravellingHelicopter(g) && HelicopterTooDamaged(HelicopterSoldierOf(g));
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


// The sector after this one on its way; not valid: this is the last, or the way was
// cancelled (a group without waypoints goes nowhere, whatever the vehicle's path says)
static SGPSector NextOnHelicopterPath(GROUP const& g, SGPSector const& reached)
{
	if (!g.pWaypoints) return SGPSector();
	PathSt const* p = GetGroupMercPathPtr(g);
	while (p && INT16(p->uiSectorId) != reached.AsStrategicIndex()) p = p->pNext;
	return p && p->pNext ? SGPSector::FromStrategicIndex(INT16(p->pNext->uiSectorId)) : SGPSector();
}


// Why it can't go on in the air from this sector; empty: it can
static ST::string WhyHelicopterStops(GROUP const& g, SGPSector const& reached, SGPSector const& next)
{
	if (HelicopterTooDamaged(HelicopterSoldierOf(g))) return "it is too damaged to fly on";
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


// Why it can't stay above this sector with the fuel it has then; empty: it can.
// (one that could not fly on any more would only wait for its fall)
static ST::string WhyHelicopterCantHold(GROUP const& g, SGPSector const& s, INT32 const fuel)
{
	if (HelicopterTooDamaged(HelicopterSoldierOf(g))) return "it is too damaged to fly on";
	if (!HelicopterMayCross(s)) return "the enemy controls the airspace";
	if (fuel <= 0 || fuel < HelicopterFuelForLeg(g, HelicopterMinutesPerSector(g))) return "it has no fuel to fly on";
	if (!CarCanTravel(GetVehicleFromMvtGroup(g))) return "nobody can fly it any more";
	return {};
}


// The player has chosen to enter the sector it waits above, or is about to reach
static bool HelicopterMayEnter(GROUP const& g)
{
	return HelicopterSoldierOf(g).helicopter.flags & HELI_ENTERS;
}


static bool HelicopterAsksAtEnemies(GROUP const& g)
{
	return IsHelicopterChecked(HelicopterSoldierOf(g), HELI_INV_CHECK_ENEMY_LANDING);
}


// Enemies are there and it may not go in among them: either its "Allow landing in enemy
// sectors" is off, or the player has not said yet how
static bool HelicopterMayNotLandIn(GROUP const& g, SGPSector const& s)
{
	return s.z == 0 && NumEnemiesInSector(s) > 0 && !HelicopterMayEnter(g);
}


bool HelicopterWouldHoldAbove(GROUP const& g, SGPSector const& reached)
{
	if (!g.fBetweenSectors || !HelicopterGroupInAir(g) || !HelicopterMayNotLandIn(g, reached)) return false;
	return WhyHelicopterCantHold(g, reached, HelicopterSoldierOf(g).sBreathRed - HelicopterFuelForLeg(g, g.uiTraverseTime)).empty();
}


bool HelicopterHoldsAbove(GROUP const& g)
{
	return TravellingHelicopter(g) && HelicopterSoldierOf(g).helicopter.flags & HELI_HOLDS_ABOVE;
}


bool SoldierHoldsAbove(SOLDIERTYPE const& s)
{
	if (!IsHelicopterTraveller(s)) return false;
	GROUP const* const g = GetGroup(pVehicleList[s.uiStatusFlags & SOLDIER_VEHICLE ? s.bVehicleID : s.iVehicleId].ubMovementGroup);
	return g && HelicopterHoldsAbove(*g);
}


// The Pilot won't do what he is told
static void PilotRefuses(GROUP const& g)
{
	SOLDIERTYPE* const pilot = VehicleDriver(GetVehicleFromMvtGroup(g));
	if (pilot && pilot->bLife >= OKLIFE && !pilot->fMercAsleep) TacticalCharacterDialogue(pilot, QUOTE_REFUSING_ORDER);
	StopTimeCompression();
}


static void HelicopterDoesNotLand(GROUP const& g)
{
	TravelSays(ST::format("{} does not land in {}: enemies are there. Send it elsewhere.", HelicopterNameOf(g), g.ubSector.AsShortString()));
	PilotRefuses(g);
}


// Into the sector it waits above, from the side it came from
static void PutHelicopterAtTheEdge(GROUP& g)
{
	SGPSector const here = g.ubSector;
	SGPSector from = g.ubPrev;
	if (!from.IsValid() || from == here || std::abs(from.x - here.x) + std::abs(from.y - here.y) != 1)
	{
		from = here;
		from.x += from.x > 1 ? -1 : 1;
	}
	ClearMercPathsAndWaypointsForAllInGroup(g);
	g.ubSector        = from;
	g.ubNext          = here;
	g.fBetweenSectors = TRUE;
}


static UINT8  g_asking_group;    // the one the box on the screen is about
static UINT8  g_entering_group;  // the one whose battle the player goes to at once
static UINT32 g_entering_since;


// The side of the sector it came over
static INT32 HelicopterEntryEdge(GROUP const& g)
{
	SGPSector const& from = g.ubPrev;
	SGPSector const& here = g.ubSector;
	return
		from.y < here.y ? INSERTION_CODE_NORTH :
		from.y > here.y ? INSERTION_CODE_SOUTH :
		from.x < here.x ? INSERTION_CODE_WEST  :
		from.x > here.x ? INSERTION_CODE_EAST  : INSERTION_CODE_CENTER;
}


static void HelicopterLandingChosen(MessageBoxReturnValue const choice)
{
	GROUP* const g = GetGroup(g_asking_group);
	g_asking_group = 0;
	if (!g || g->fBetweenSectors || !HelicopterHoldsAbove(*g)) return;
	if (choice == MSG_BOX_RETURN_CANCEL)
	{
		// as with the check box off
		HelicopterDoesNotLand(*g);
		return;
	}

	HelicopterLook const& look = *TravellingHelicopter(*g);
	HeliLandingZone const zone =
		choice == MSG_BOX_RETURN_YES ? HELI_LANDING_ZONE_MAP_EDGES :
		choice == MSG_BOX_RETURN_NO  ? HELI_LANDING_ZONE_ANYWHERE  : HELI_LANDING_ZONE_NONE;
	INT32 const cost =
		zone == HELI_LANDING_ZONE_MAP_EDGES ? look.landing_cost_map_edges :
		zone == HELI_LANDING_ZONE_ANYWHERE  ? look.landing_cost_anywhere  : 0;
	if (cost > 0)
	{
		AddTransactionToPlayersBook(PAYMENT_TO_NPC, HelicopterSoldierOf(*g).ubProfile, GetWorldTotalMin(), -cost);
	}
	PrepareHelicopterDrop(GetVehicleFromMvtGroup(*g), zone, HelicopterEntryEdge(*g));
	// (it goes in with the next frame of the screen the box was on)
	HelicopterSoldierOf(*g).helicopter.flags |= HELI_ENTERS;
}


// "Select a Drop Zone for the Soldiers", as Skyrider's "Choose Landing Zone": the two
// zones and Cancel only for a helicopter that can put soldiers down ("dropsSoldiers" of
// vehicles.json); any can enter and hover at the map's edge. Not now: the clock asks
// again.
static void AskForHelicopterLanding(GROUP& g)
{
	if (gfInMsgBox || (guiCurrentScreen != MAP_SCREEN && guiCurrentScreen != GAME_SCREEN)) return;

	HelicopterLook const& look = *TravellingHelicopter(g);
	bool const soldiers = look.drops_soldiers && !HelicopterSoldiersAboard(GetVehicleFromMvtGroup(g)).empty();
	auto const zone = [&](INT32 const text, UINT32 const cost)
	{
		return cost == 0 ? ST::string(pHeliLandingZoneStrings[text]) : ST::format("{}\n(+{}$)", pHeliLandingZoneStrings[text], cost);
	};
	auto const offered = [&](UINT32 const cost) { return soldiers && LaptopSaveInfo.iCurrentBalance >= INT32(cost); };
	gzUserDefinedButton1    = zone(1, look.landing_cost_map_edges);
	gzUserDefinedButton2    = zone(2, look.landing_cost_anywhere);
	gzUserDefinedWideButton = pHeliLandingZoneStrings[4];
	gubUserDisabledButtons  =
		(offered(look.landing_cost_map_edges) ? 0 : MSG_BOX_BUTTON1_DISABLED) |
		(offered(look.landing_cost_anywhere)  ? 0 : MSG_BOX_BUTTON2_DISABLED);

	HelicopterSoldierOf(g).helicopter.flags |= HELI_HAS_ASKED;
	g_asking_group = g.ubGroupID;
	StopTimeCompression();
	DoScreenIndependantMessageBox(pHeliLandingZoneStrings[3], MSG_BOX_FLAG_GENERIC_CANCEL_WIDE, HelicopterLandingChosen, MSG_BOX_BASIC_BIG_BUTTONS);
}


void HelicopterLandingBoxChanged(SOLDIERTYPE& s)
{
	// (switched on again: it asks again, with the clock)
	if (SoldierHoldsAbove(s)) s.helicopter.flags &= ~HELI_HAS_ASKED;
}


void HandleHelicopterEntersSector()
{
	if (gfInMsgBox || (guiCurrentScreen != MAP_SCREEN && guiCurrentScreen != GAME_SCREEN)) return;

	if (g_entering_group != 0)
	{
		GROUP const* const g = GetGroup(g_entering_group);
		bool const over = !g || g->fBetweenSectors || !TravellingHelicopter(*g) || GetWorldTotalSeconds() > g_entering_since + 60;
		if (!over && gfPreBattleInterfaceActive && gpBattleGroup == g)
		{
			// straight on to the sector, as after Skyrider's box
			if (gfIgnoreAllInput) return;
			g_entering_group = 0;
			ActivatePreBattleEnterSectorAction();
			return;
		}
		if (!over && guiCurrentScreen == MAP_SCREEN && !gfPreBattleInterfaceActive && gfWorldLoaded && gWorldSector == g->ubSector &&
			gTacticalStatus.fEnemyInSector)
		{
			// (a battle goes on there already: it has joined it)
			// (the way there is the selected sector's)
			if (sSelMap != g->ubSector) ChangeSelectedMapSector(g->ubSector);
			if (!AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL)) return;
			g_entering_group = 0;
			RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			return;
		}
		// (its battle screen may take some frames to come)
		if (!over && !(guiCurrentScreen == GAME_SCREEN && gWorldSector == g->ubSector)) return;
		g_entering_group = 0;
	}

	if (gfPreBattleInterfaceActive) return;
	FOR_EACH_PLAYER_GROUP(i)
	{
		GROUP& g = *i;
		if (g.fBetweenSectors || !HelicopterHoldsAbove(g) || !HelicopterMayEnter(g)) continue;
		PutHelicopterAtTheEdge(g);
		g.uiTraverseTime = 0; // (its fuel is paid)
		g.setArrivalTime(GetWorldTotalMin());
		g_entering_group = g.ubGroupID;
		g_entering_since = GetWorldTotalSeconds();
		GroupArrivedAtSector(g, TRUE, FALSE);
		if (g.fBetweenSectors)
		{
			TravelSays(ST::format("{} enters {} as soon as the other battle is over.", HelicopterNameOf(g), g.ubNext.AsShortString()));
		}
		return; // (the groups may have changed)
	}
}


void HelicopterBeginsToHold(GROUP& g)
{
	PrepareHelicopterDrop(GetVehicleFromMvtGroup(g), HELI_LANDING_ZONE_NONE, 0);
	SOLDIERTYPE& s = HelicopterSoldierOf(g);
	s.helicopter       = HelicopterState{};
	s.helicopter.flags = HELI_HOLDS_ABOVE;
	s.fBetweenSectors  = FALSE;
	GetVehicleFromMvtGroup(g).fBetweenSectors = FALSE;
	if (HelicopterAsksAtEnemies(g)) AskForHelicopterLanding(g);
	else                            HelicopterDoesNotLand(g);
}


// It comes down into the sector it waits above: it arrives there once more, by an
// event of its own (this is called from the clock)
static void HelicopterEndsHold(GROUP& g)
{
	PutHelicopterAtTheEdge(g);
	g.uiTraverseTime = 1;
	g.setArrivalTime(GetWorldTotalMin() + 1);
	AddStrategicEvent(EVENT_GROUP_ARRIVAL, g.uiArrivalTime, g.ubGroupID);
}


void StopHelicopterAtSector(GROUP& g, SGPSector const& reached)
{
	if (!HelicopterGroupInAir(g)) return;
	// (called while it still has that leg's fuel, or after it has paid for it)
	INT32 const fuel  = HelicopterSoldierOf(g).sBreathRed - HelicopterFuelForLeg(g, g.uiTraverseTime);
	bool  const stays = HelicopterWouldHoldAbove(g, reached);
	if (!stays && HelicopterMayNotLandIn(g, reached))
	{
		TravelSays(ST::format("{} has to go down in {}, among the enemies: {}.", VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType),
			reached.AsShortString(), WhyHelicopterCantHold(g, reached, fuel)));
		ClearMercPathsAndWaypointsForAllInGroup(g);
		StopTimeCompression();
		return;
	}
	SGPSector const next = NextOnHelicopterPath(g, reached);
	if (!next.IsValid()) return;
	ST::string const why = WhyHelicopterStops(g, reached, next);
	if (!why.empty())
	{
		TravelSays(ST::format(stays ? "{} stops above {}: {}." : "{} lands in {}: {}.",
			VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType), reached.AsShortString(), why));
	}
	ClearMercPathsAndWaypointsForAllInGroup(g);
	StopTimeCompression();
}


// Shot down between the sectors, or above one: nobody survives, its cargo is lost. Its
// soldier stays in the team list as a destroyed vehicle, as Skyrider's does.
static void HelicopterCrashesOnMap(GROUP& g)
{
	VEHICLETYPE& v = GetVehicleFromMvtGroup(g);
	SOLDIERTYPE& s = GetSoldierStructureForVehicle(v);
	TravelSays(ST::format("{} is shot down near {}. Nobody survives.", HelicopterNameOf(g), g.ubSector.AsShortString()));
	PlayJA2StreamingSampleFromFile(STSOUNDSDIR "/blah2.wav", HIGHVOLUME, 1, MIDDLEPAN, nullptr);

	// (first the vehicle is no more on its way, then its crew leaves it)
	ClearMercPathsAndWaypointsForAllInGroup(g);
	DeleteStrategicEvent(EVENT_GROUP_ARRIVAL, g.ubGroupID);
	DeleteStrategicEvent(EVENT_GROUP_ABOUT_TO_ARRIVE, g.ubGroupID);
	g.ubNext.x        = 0;
	g.ubNext.y        = 0;
	g.uiTraverseTime  = 0;
	g.setArrivalTime(0);
	g.fBetweenSectors = FALSE;
	v.fBetweenSectors = FALSE;
	v.fDestroyed      = TRUE;
	s.fBetweenSectors = FALSE;
	s.helicopter      = HelicopterState{};
	s.bLife           = 0;

	std::vector<SOLDIERTYPE*> crew;
	CFOR_EACH_PASSENGER(v, i) crew.push_back(*i);
	for (SOLDIERTYPE* const p : crew)
	{
		p->fBetweenSectors = FALSE;
		if (p->bLife > 0) SoldierTakeDamage(p, 100, 100, TAKE_DAMAGE_BLOODLOSS, nullptr);
	}

	for (OBJECTTYPE& o : s.inv) o = OBJECTTYPE{};
	s.bAssignment = ASSIGNMENT_DEAD;
	fReBuildCharacterList    = TRUE;
	fMapPanelDirty           = TRUE;
	fTeamPanelDirty          = TRUE;
	fCharacterInfoPanelDirty = TRUE;
	StopTimeCompression();
}


// The site over this sector has just begun to work: one shot, with the chance and the
// damage of those at Skyrider. False: it is down.
static bool HelicopterSurvivesSam(GROUP& g, SGPSector const& where)
{
	SOLDIERTYPE& s = HelicopterSoldierOf(g);
	UINT8 const chance = SamHitChance(where);
	if (chance == 0) return true;
	StopTimeCompression();
	if (PreRandom(100) >= chance)
	{
		TravelSays(ST::format("A SAM site fires at {} and misses.", HelicopterNameOf(g)));
		return true;
	}
	s.bLife                  = INT8(std::max(0, s.bLife - HELI_SAM_HIT_DAMAGE));
	fTeamPanelDirty          = TRUE;
	fCharacterInfoPanelDirty = TRUE;
	if (s.bLife < HELI_MAJOR_DAMAGE_MIN_CONDITION)
	{
		HelicopterCrashesOnMap(g);
		return false;
	}
	TravelSays(ST::format(HelicopterTooDamaged(s) ?
		"A SAM hits {}: condition {}, it has to land." : "A SAM hits {}: condition {}.", HelicopterNameOf(g), s.bLife));
	return true;
}


void HelicoptersMindAirspace()
{
	// (a crash changes the groups)
	std::vector<UINT8> groups;
	CFOR_EACH_PLAYER_GROUP(i)
	{
		if (i->fBetweenSectors ? HelicopterGroupInAir(*i) : HelicopterHoldsAbove(*i)) groups.push_back(i->ubGroupID);
	}
	for (UINT8 const id : groups)
	{
		GROUP& g = *GetGroup(id);
		bool const here_free = HelicopterMayCross(g.ubSector);
		bool const next_free = !g.fBetweenSectors || HelicopterMayCross(g.ubNext);
		if (here_free && next_free) continue;
		if (!(HelicopterSoldierOf(g).helicopter.flags & HELI_SHOT_AT))
		{
			if (!HelicopterSurvivesSam(g, next_free ? g.ubSector : g.ubNext)) continue;
			HelicopterSoldierOf(g).helicopter.flags |= HELI_SHOT_AT;
		}
		// (where both are hostile now it lands in the nearer one, the next; one that
		// waits above a sector comes down there by itself)
		if (next_free || !here_free) continue;
		TravelSays(ST::format("{} turns back to {}: the enemy controls the airspace ahead.", HelicopterNameOf(g), g.ubSector.AsShortString()));
		ClearMercPathsAndWaypointsForAllInGroup(g);
		RebuildWayPointsForGroupPath(nullptr, g);
		HelicopterSoldierOf(g).helicopter.flags |= HELI_SHOT_AT; // (turning begins its state anew)
		StopTimeCompression();
	}
}


// Hovering in the air for this long; it has less fuel then
static void SpendHoverFuel(SOLDIERTYPE& s, HelicopterLook const& look, UINT32 const seconds)
{
	static UINT32 rest; // of a minute, in fuel x 60
	rest += std::min<UINT32>(seconds, 24 * 60 * 60) * look.hover_fuel_per_minute;
	INT32 const fuel = std::min<INT32>(rest / 60, s.sBreathRed);
	rest %= 60;
	s.sBreathRed = INT16(s.sBreathRed - fuel);
	s.bBreath    = INT8((s.sBreathRed + 99) / 100);
}


// Those that wait above a sector with enemies
static void HelicoptersHoldAbove(UINT32 const seconds)
{
	FOR_EACH_PLAYER_GROUP(i)
	{
		GROUP& g = *i;
		// (on its way: it left just now, or comes down)
		if (g.fBetweenSectors || !HelicopterHoldsAbove(g) || HelicopterMayEnter(g)) continue;
		SOLDIERTYPE&          s     = HelicopterSoldierOf(g);
		HelicopterLook const& look  = *TravellingHelicopter(g);
		INT32           const warns = 2 * look.fuel_per_sector;
		bool            const more  = s.sBreathRed >= warns;
		SpendHoverFuel(s, look, seconds);
		if (!HelicopterMayNotLandIn(g, g.ubSector) || !WhyHelicopterCantHold(g, g.ubSector, s.sBreathRed).empty())
		{
			HelicopterEndsHold(g);
		}
		else if (more && s.sBreathRed < warns)
		{
			TravelSays(ST::format("{} has fuel for one more sector, then it has to go down among the enemies.",
				VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType)));
			PilotRefuses(g);
		}
		else if (HelicopterAsksAtEnemies(g) && !(s.helicopter.flags & HELI_HAS_ASKED))
		{
			AskForHelicopterLanding(g);
		}
	}
}


void HelicoptersHoverOnMap(UINT32 const seconds)
{
	if (seconds == 0) return;
	HelicoptersHoldAbove(seconds);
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
		SpendHoverFuel(*s, *look, seconds);
		if (s->sBreathRed > 0) continue;
		TravelSays(ST::format("{} has no fuel left to hover.", VehicleLongName(GetVehicle(s->bVehicleID).ubVehicleType)));
		StopTimeCompression();
	}
}


void HelicopterTakesFuelFromCans(SOLDIERTYPE& s)
{
	if (!HelicopterLookOf(s) || s.bLife <= 0 || s.fBetweenSectors || !HelicopterOnGround(s)) return;
	TopUpVehicleFromGasCans(s);
}
