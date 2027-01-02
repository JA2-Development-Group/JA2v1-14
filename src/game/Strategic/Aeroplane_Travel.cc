#include "Aeroplane_Travel.h"

#include "Aeroplane.h"
#include "Aeroplane_Landing.h"
#include "Aeroplane_TakeOff.h"
#include "AirfieldModel.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "Game_Clock.h"
#include "Helicopter.h"
#include "Helicopter_Travel.h"
#include "Interface.h"
#include "JAScreens.h"
#include "MapScreen.h"
#include "Map_Screen_Interface.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Message.h"
#include "MessageBoxScreen.h"
#include "Overhead.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Strategic_Pathing.h"
#include "VehicleModel.h"
#include "Vehicles.h"

#include <string_theory/format>

#include <algorithm>


namespace {

// fuel of a tank of 10000 it stops waiting with, whatever the way home takes ...
constexpr INT32 WAITS_TILL_FUEL = 2000;
// ... and what it keeps beyond that way
constexpr INT32 SPARE_FUEL      = 300;

constexpr INT8 EMERGENCY_LANDING_DAMAGE = 50;


void Says(ST::string const& text)
{
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, text);
}


SOLDIERTYPE& PlaneOf(GROUP const& g)
{
	return GetSoldierStructureForVehicle(GetVehicleFromMvtGroup(g));
}


ST::string NameOf(GROUP const& g)
{
	return VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType);
}


INT32 Legs(PathSt const* p)
{
	INT32 legs = 0;
	for (; p && p->pNext; p = p->pNext) ++legs;
	return legs;
}


INT32 LegsBetween(GROUP const& g, SGPSector const& from, SGPSector const& to)
{
	if (from == to) return 0;
	PathSt* const p    = BuildAStrategicPath(from.AsStrategicIndex(), to.AsStrategicIndex(), g, FALSE);
	INT32   const legs = p ? Legs(p) : -1;
	ClearStrategicPathList(p, 0);
	return legs;
}


INT32 FuelPerLeg(GROUP const& g)
{
	return std::max<INT32>(1, HelicopterFuelForLeg(g, HelicopterMinutesPerSector(g)));
}


bool IsFreeAirfield(SGPSector const& s)
{
	return s.z == 0 && GCM->findAirfieldBySector(s.AsByte()) && NumEnemiesInSector(s) == 0;
}


// "Drassen Airport (B13)"
ST::string PlaceName(SGPSector const& s)
{
	AirfieldModel const* const a = GCM->findAirfieldBySector(s.AsByte());
	return a ? ST::format("{} ({})", a->name, s.AsShortString()) : s.AsShortString();
}


// Where it goes home to from there with that fuel; its sector is not valid: there is no airfield
AirfieldWay HomeFrom(GROUP const& g, SGPSector const& from, INT32 const fuel)
{
	std::vector<AirfieldWay> ways;
	for (AirfieldModel const* const a : GCM->getAirfields())
	{
		SGPSector const s(a->sectorId);
		ways.push_back({ s, LegsBetween(g, from, s), NumEnemiesInSector(s) == 0 });
	}
	INT32 const i = ChooseAirfield(ways, std::max(0, fuel) / FuelPerLeg(g));
	return i < 0 ? AirfieldWay{ SGPSector(), -1, false } : ways[i];
}


// The airfield it took off from; not valid: not known
SGPSector TookOffFrom(GROUP const& g)
{
	HelicopterState const& h = PlaneOf(g).helicopter;
	if (!(h.flags & HELI_HOLDS_ABOVE) || h.target <= 0 || h.target >= WORLD_MAX) return SGPSector();
	SGPSector const s = SGPSector::FromStrategicIndex(INT16(h.target));
	return s.IsValid() && GCM->findAirfieldBySector(s.AsByte()) ? s : SGPSector();
}


// Enemies have taken the airfield it was to move to
bool ReturnsToStart(UINT8 const flags)
{
	return flags & AEROPLANE_MOVES && flags & AEROPLANE_GOES_HOME;
}


// As HomeFrom(). But one that returns from a flight between airfields does so to where it took off,
// enemies or not, as long as its fuel lasts
AirfieldWay HomeNow(GROUP const& g, SGPSector const& from, INT32 const fuel)
{
	if (ReturnsToStart(PlaneOf(g).helicopter.flags))
	{
		SGPSector const start = TookOffFrom(g);
		INT32     const legs  = start.IsValid() ? LegsBetween(g, from, start) : -1;
		if (legs >= 0 && legs * FuelPerLeg(g) <= fuel) return { start, legs, NumEnemiesInSector(start) == 0 };
	}
	return HomeFrom(g, from, fuel);
}


AirfieldWay HomeOf(GROUP const& g)
{
	return HomeNow(g, g.ubSector, PlaneOf(g).sBreathRed);
}


// The last sector of its way; not valid: it has none
SGPSector EndOfWay(GROUP const& g)
{
	PathSt const* p = GetVehicleFromMvtGroup(g).pMercPath;
	if (!p) return SGPSector();
	while (p->pNext) p = p->pNext;
	return SGPSector::FromStrategicIndex(INT16(p->uiSectorId));
}


// The sectors from there to the nearest airfield without enemies, or to the nearest when all are taken
INT32 LegsHomeFrom(GROUP const& g, SGPSector const& from)
{
	return std::max(0, HomeFrom(g, from, 1000 * FuelPerLeg(g)).legs);
}


// Its way home begins, from the sector it is over. True: it is there already and lands
bool GoesHome(GROUP& g, ST::string const& why)
{
	VEHICLETYPE&      v    = GetVehicleFromMvtGroup(g);
	AirfieldWay const home = HomeOf(g);
	if (!home.sector.IsValid()) return false;

	UINT8& flags = PlaneOf(g).helicopter.flags;
	bool const returns = ReturnsToStart(flags) && home.sector == TookOffFrom(g);
	flags = UINT8((flags | AEROPLANE_GOES_HOME) & ~(AEROPLANE_TURNED_BACK | AEROPLANE_STRIKES | AEROPLANE_JUST_LEFT));
	if (!returns) flags &= ~AEROPLANE_MOVES;
	v.pMercPath = ClearStrategicPathList(v.pMercPath, v.ubMovementGroup);
	bool const here = home.legs == 0;
	if (!here) v.pMercPath = BuildAStrategicPath(g.ubSector.AsStrategicIndex(), home.sector.AsStrategicIndex(), g, FALSE);

	ST::string text = NameOf(g);
	if (!why.empty()) text += ST::format(" {}", why);
	text += here ? ST::format("{} lands at {}.", why.empty() ? "" : " It", PlaceName(home.sector)) :
		ST::format("{} {} {}.", why.empty() ? "" : " It", returns ? "returns to" : "flies home to", PlaceName(home.sector));
	Says(text);
	if (!home.free) Says(returns ? "Enemies hold that airfield too: it will have to land among them." :
		"No airfield without enemies is within its reach: it will have to land among them.");
	StopTimeCompression();
	return here;
}


// Nothing before it for now: it circles there
void Circles(GROUP& g)
{
	VEHICLETYPE& v = GetVehicleFromMvtGroup(g);
	v.pMercPath                = ClearStrategicPathList(v.pMercPath, v.ubMovementGroup);
	v.fBetweenSectors          = FALSE;
	PlaneOf(g).fBetweenSectors = FALSE;
	CFOR_EACH_PASSENGER(v, i) (*i)->fBetweenSectors = FALSE;
}


UINT8 g_asking_group; // the one the box on the screen is about


// (called with its path as it is to be: the group goes its way, or comes down)
void SetOff(GROUP& g, bool const lands)
{
	RebuildWayPointsForGroupPath(GetVehicleFromMvtGroup(g).pMercPath, g);
	if (lands) HelicopterEndsHold(g);
}


void LandingChosen(MessageBoxReturnValue const choice)
{
	GROUP* const g = GetGroup(g_asking_group);
	g_asking_group = 0;
	if (choice != MSG_BOX_RETURN_YES || !g || g->fBetweenSectors || !IsAeroplaneGroup(*g) || !HelicopterHoldsAbove(*g)) return;
	if (IsFreeAirfield(g->ubSector)) SetOff(*g, GoesHome(*g, {}));
}


// (not now: false)
bool AsksForLanding(GROUP& g)
{
	if (gfInMsgBox || gfPreBattleInterfaceActive || (guiCurrentScreen != MAP_SCREEN && guiCurrentScreen != GAME_SCREEN)) return false;
	if (g.fBetweenSectors || !HelicopterHoldsAbove(g) || !IsFreeAirfield(g.ubSector)) return false;
	PlaneOf(g).helicopter.flags |= HELI_HAS_ASKED;
	g_asking_group = g.ubGroupID;
	StopTimeCompression();
	DoScreenIndependantMessageBox(ST::format("{} is above {}. Land there?", NameOf(g), PlaceName(g.ubSector)), MSG_BOX_FLAG_YESNO, LandingChosen);
	return true;
}

}


INT32 ChooseAirfield(std::vector<AirfieldWay> const& ways, INT32 const most_legs)
{
	auto const nearest = [&ways](auto const& wanted)
	{
		INT32 best = -1;
		for (size_t i = 0; i != ways.size(); ++i)
		{
			if (ways[i].legs < 0 || !wanted(ways[i])) continue;
			if (best < 0 || ways[i].legs < ways[best].legs) best = INT32(i);
		}
		return best;
	};
	INT32 i = nearest([=](AirfieldWay const& w) { return w.free && w.legs <= most_legs; });
	if (i < 0) i = nearest([=](AirfieldWay const& w) { return w.legs <= most_legs; });
	if (i < 0) i = nearest([](AirfieldWay const&) { return true; });
	return i;
}


INT8 LifeAfterEmergencyLanding(INT8 const life)
{
	return INT8(std::max<INT32>(std::min<INT32>(life, OKLIFE), life - EMERGENCY_LANDING_DAMAGE));
}


bool IsAeroplaneGroup(GROUP const& g)
{
	return TravellingHelicopter(g) && IsPlayerAeroplane(PlaneOf(g));
}


bool IsAeroplaneTraveller(SOLDIERTYPE const& s)
{
	return IsHelicopterTraveller(s) && IsPlayerAeroplane(GetSoldierStructureForVehicle(
		pVehicleList[s.uiStatusFlags & SOLDIER_VEHICLE ? s.bVehicleID : s.iVehicleId]));
}


PathSt* PlotAeroplanePath(GROUP const& g, PathSt const* const so_far, INT16 const from, INT16 const to, ST::string& refusal)
{
	SOLDIERTYPE const& s = PlaneOf(g);
	SGPSector const target = SGPSector::FromStrategicIndex(to);
	bool      const moves  = IsFreeAirfield(target); // from one airfield to another
	if (!HelicopterHoldsAbove(g))
	{
		// (in the sector itself it has to get to the runway; here its crew sees to that)
		refusal = g.ubSector.z == 0 && GCM->findAirfieldBySector(g.ubSector.AsByte()) ? WhyAeroplaneCantTakeOff(s, !moves, true) :
			ST::string("The aeroplane takes off only from an airfield.");
		if (!refusal.empty()) return nullptr;
	}
	if (HelicopterTooDamaged(s))
	{
		refusal = "The aeroplane is too damaged for other orders: it can only fly home.";
		return nullptr;
	}
	if (!moves && AeroplaneWeaponsLeft(s) == 0)
	{
		refusal = "The aeroplane has no weapons left: it can only fly to an airfield without enemies.";
		return nullptr;
	}
	PathSt* const p = BuildAStrategicPath(from, to, g, FALSE);
	if (!p)
	{
		refusal = "The aeroplane can't fly there.";
		return nullptr;
	}
	INT32 const there = Legs(so_far) + Legs(p);
	INT32 const back  = moves ? 0 : LegsHomeFrom(g, target);
	INT32 const most  = s.sBreathRed / FuelPerLeg(g);
	if (there + back <= most) return p;
	ClearStrategicPathList(p, 0);
	refusal = moves ?
		ST::format("The aeroplane's fuel lasts for {} sectors, that way has {}.", most, there) :
		ST::format("The aeroplane's fuel lasts for {} sectors, the way there and back has {}.", most, there + back);
	return nullptr;
}


void AeroplaneGetsOrder(GROUP& g)
{
	if (!IsAeroplaneGroup(g) || !HelicopterHoldsAbove(g)) return;
	UINT8& flags = PlaneOf(g).helicopter.flags;
	flags &= ~(AEROPLANE_GOES_HOME | AEROPLANE_TURNED_BACK | AEROPLANE_STRIKES | AEROPLANE_MOVES | HELI_HAS_ASKED);
	SGPSector const target = EndOfWay(g);
	if (!target.IsValid()) return;
	if (IsFreeAirfield(target)) flags |= AEROPLANE_MOVES;
	Says(ST::format(flags & AEROPLANE_MOVES ? "{} flies to {} and lands there." : "{} flies to an air strike on {}.", NameOf(g), PlaceName(target)));
}


void AeroplaneLeavesByMap(GROUP& g)
{
	SOLDIERTYPE& s = PlaneOf(g);
	HelicopterLeavesSector(s);
	s.helicopter.flags  = HELI_HOLDS_ABOVE | HELI_HAS_ASKED | AEROPLANE_JUST_LEFT;
	s.helicopter.target = GridNo(g.ubSector.AsStrategicIndex());
}


bool AeroplaneNeverTookOff(GROUP const& g)
{
	// (with another way before it it is off again at once)
	return !g.pWaypoints && IsAeroplaneGroup(g) && HelicopterHoldsAbove(g) && PlaneOf(g).helicopter.flags & AEROPLANE_JUST_LEFT;
}


void AeroplaneTurnsBack(GROUP& g)
{
	if (IsAeroplaneGroup(g) && HelicopterHoldsAbove(g)) PlaneOf(g).helicopter.flags |= AEROPLANE_TURNED_BACK;
}


bool AeroplaneFliesOver(GROUP const& g, SGPSector const& reached)
{
	SOLDIERTYPE const& s     = PlaneOf(g);
	UINT8       const  flags = s.helicopter.flags;
	SGPSector   const  end   = EndOfWay(g);
	if (!(flags & AEROPLANE_GOES_HOME))
	{
		// (ordered off the ground and called back before the next sector: down again)
		if (flags & AEROPLANE_TURNED_BACK) return !(flags & AEROPLANE_JUST_LEFT && IsFreeAirfield(reached));
		return !(flags & AEROPLANE_MOVES && end == reached && IsFreeAirfield(reached));
	}
	// (the end of its way? A cancelled one has none)
	if (end.IsValid() && end != reached) return true;
	return HomeNow(g, reached, s.sBreathRed - HelicopterFuelForLeg(g, g.uiTraverseTime)).sector != reached;
}


bool AeroplaneReachesSector(GROUP& g)
{
	SOLDIERTYPE&  s     = PlaneOf(g);
	UINT8&        flags = s.helicopter.flags;
	PathSt const* p     = GetVehicleFromMvtGroup(g).pMercPath;
	INT32   const legs  = Legs(p);
	if (g.ubSector != TookOffFrom(g)) flags &= ~AEROPLANE_JUST_LEFT;

	// Enemies have taken the airfield it was to move to: back to where it took off, never a strike
	bool const moves = flags & AEROPLANE_MOVES && !(flags & (AEROPLANE_GOES_HOME | AEROPLANE_TURNED_BACK));
	if (SGPSector const target = legs > 0 ? EndOfWay(g) : g.ubSector; moves && !IsFreeAirfield(target))
	{
		flags |= AEROPLANE_GOES_HOME;
		return GoesHome(g, ST::format("breaks off: enemies hold {}.", PlaceName(target)));
	}

	if (legs > 0)
	{
		flags &= ~AEROPLANE_TURNED_BACK;
		SGPSector const target = EndOfWay(g);
		if (flags & AEROPLANE_GOES_HOME)
		{
			if (HomeOf(g).sector == target) return false;
			return GoesHome(g, NumEnemiesInSector(target) > 0 ?
				ST::format("changes its destination: enemies hold {}.", PlaceName(target)) : ST::string("changes its destination."));
		}
		if (HelicopterTooDamaged(s)) return GoesHome(g, "breaks off: it is too damaged.");
		INT32 const back = IsFreeAirfield(target) ? 0 : LegsHomeFrom(g, target);
		if ((legs + back) * FuelPerLeg(g) > s.sBreathRed) return GoesHome(g, "breaks off: its fuel no longer lasts for the way there and back.");
		return false;
	}

	bool const turned_back = flags & AEROPLANE_TURNED_BACK;
	flags &= ~AEROPLANE_TURNED_BACK;
	if (flags & AEROPLANE_GOES_HOME) return GoesHome(g, {});
	if (HelicopterTooDamaged(s))     return GoesHome(g, "breaks off: it is too damaged.");
	if (IsFreeAirfield(g.ubSector))
	{
		// (sent there it asks, with the clock)
		if (turned_back) flags |= HELI_HAS_ASKED;
		Circles(g);
		return false;
	}
	if (turned_back) return GoesHome(g, {});
	if (AeroplaneWeaponsLeft(s) == 0) return GoesHome(g, "has no weapons left.");
	Circles(g);
	flags |= AEROPLANE_STRIKES;
	Says(ST::format("{} is above {}, ready for its air strike.", NameOf(g), g.ubSector.AsShortString()));
	StopTimeCompression();
	return false;
}


void AeroplaneWaits(GROUP& g)
{
	SOLDIERTYPE const& s = PlaneOf(g);
	UINT8 const flags = s.helicopter.flags;
	bool  const free  = IsFreeAirfield(g.ubSector);
	if (AeroplaneIsToStrike(g))
	{
		// (it circles while another battle goes on)
		if (HelicopterTooDamaged(s))                                               SetOff(g, GoesHome(g, "breaks off: it is too damaged."));
		else if (s.sBreathRed <= HomeOf(g).legs * FuelPerLeg(g) + SPARE_FUEL) SetOff(g, GoesHome(g, "runs low on fuel."));
		return;
	}
	if (flags & AEROPLANE_GOES_HOME || HelicopterTooDamaged(s) || !(free || GCM->findAirfieldBySector(g.ubSector.AsByte())))
	{
		// (its way was cancelled before it had left the sector)
		SetOff(g, GoesHome(g, {}));
		return;
	}
	INT32 const keeps = std::max(WAITS_TILL_FUEL, free ? 0 : HomeOf(g).legs * FuelPerLeg(g) + SPARE_FUEL);
	if (s.sBreathRed <= keeps) SetOff(g, GoesHome(g, "runs low on fuel."));
	else if (free && !(flags & HELI_HAS_ASKED)) AsksForLanding(g);
}


bool AeroplaneIsToStrike(GROUP const& g)
{
	return !g.fBetweenSectors && IsAeroplaneGroup(g) && HelicopterHoldsAbove(g) && PlaneOf(g).helicopter.flags & AEROPLANE_STRIKES;
}


void AeroplaneHasStruck(GROUP& g)
{
	SetOff(g, GoesHome(g, {}));
}


// It is about to reach this sector, its target
static bool ComesToStrike(GROUP const& g, SGPSector const& where)
{
	if (!g.fBetweenSectors || g.ubNext != where || !IsAeroplaneGroup(g) || IsFreeAirfield(where)) return false;
	SOLDIERTYPE const& s = PlaneOf(g);
	if (s.helicopter.flags & (AEROPLANE_GOES_HOME | AEROPLANE_TURNED_BACK | AEROPLANE_MOVES) || HelicopterTooDamaged(s) || AeroplaneWeaponsLeft(s) == 0) return false;
	return EndOfWay(g) == where;
}


bool AeroplaneStrikesFirst(SGPSector const& where)
{
	if (where.z != 0) return false;
	FOR_EACH_PLAYER_GROUP(i)
	{
		GROUP const& g = *i;
		if (!g.fVehicle) continue;
		if (g.ubSector == where && AeroplaneIsToStrike(g))                          return true;
		if (g.uiArrivalTime <= GetWorldTotalMin() && ComesToStrike(g, where)) return true;
	}
	return false;
}


bool AskForAeroplaneLanding(SOLDIERTYPE const& s)
{
	if (!IsAeroplaneTraveller(s)) return false;
	GROUP* const g = GetGroup(pVehicleList[s.uiStatusFlags & SOLDIER_VEHICLE ? s.bVehicleID : s.iVehicleId].ubMovementGroup);
	return g && AsksForLanding(*g);
}


void AeroplaneLands(GROUP& g, bool const never_took_off)
{
	VEHICLETYPE& v = GetVehicleFromMvtGroup(g);
	std::vector<SOLDIERTYPE*> all{ &GetSoldierStructureForVehicle(v) };
	CFOR_EACH_PASSENGER(v, i) all.push_back(*i);

	bool const among_enemies = !never_took_off && NumEnemiesInSector(g.ubSector) > 0;
	for (SOLDIERTYPE* const p : all)
	{
		p->ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
		p->usStrategicInsertionData = NOWHERE; // (found when its map is loaded)
		// (nothing bleeds: the wounds are bandaged)
		if (among_enemies && p->bLife > 0) p->bLife = LifeAfterEmergencyLanding(p->bLife);
	}
	if (never_took_off) return;
	AeroplaneHasLandedIn(*all[0]);
	if (!among_enemies) return;
	Says(ST::format("{} makes an emergency landing at {}, among the enemies: it is badly damaged, its crew is wounded.", NameOf(g), PlaceName(g.ubSector)));
	StopTimeCompression();
	fTeamPanelDirty          = TRUE;
	fCharacterInfoPanelDirty = TRUE;
}


GridNo AeroplaneInsertionTile(SOLDIERTYPE& s)
{
	SOLDIERTYPE const& plane = GetSoldierStructureForVehicle(
		pVehicleList[s.uiStatusFlags & SOLDIER_VEHICLE ? s.bVehicleID : s.iVehicleId]);
	UINT8 hull = plane.ubHiResDirection;
	GridNo const g = AeroplanePlaceOnRunway(plane, hull);
	s.usStrategicInsertionData = g;
	s.ubInsertionDirection     = HelicopterGameDirection(hull);
	return g;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(AeroplaneTravel, ChoosesAirfield)
{
	SGPSector const b13(13, 2), i6(6, 9), n3(3, 14);
	std::vector<AirfieldWay> ways{ { b13, 5, true }, { i6, 9, true }, { n3, 12, true } };
	EXPECT_EQ(ChooseAirfield(ways, 20), 0);
	// taken: the next one, however near
	ways[0].free = false;
	EXPECT_EQ(ChooseAirfield(ways, 20), 1);
	// that is too far for its fuel: the nearest among the enemies
	EXPECT_EQ(ChooseAirfield(ways, 8), 0);
	// no fuel for any
	EXPECT_EQ(ChooseAirfield(ways, 2), 0);
	// all are taken
	ways[1].free = ways[2].free = false;
	EXPECT_EQ(ChooseAirfield(ways, 20), 0);
	// above one of them
	ways[2] = { n3, 0, true };
	EXPECT_EQ(ChooseAirfield(ways, 0), 2);
	// no way there
	ways = { { b13, -1, true }, { i6, 9, false } };
	EXPECT_EQ(ChooseAirfield(ways, 20), 1);
	ways.pop_back();
	EXPECT_EQ(ChooseAirfield(ways, 20), -1);
	EXPECT_EQ(ChooseAirfield({}, 20), -1);
}

TEST(AeroplaneTravel, EmergencyLanding)
{
	EXPECT_EQ(LifeAfterEmergencyLanding(100), 50);
	EXPECT_EQ(LifeAfterEmergencyLanding(80), 30);
	EXPECT_EQ(LifeAfterEmergencyLanding(65), 15);
	EXPECT_EQ(LifeAfterEmergencyLanding(40), 15);
	EXPECT_EQ(LifeAfterEmergencyLanding(15), 15);
	EXPECT_EQ(LifeAfterEmergencyLanding(9), 9);
}

#endif
