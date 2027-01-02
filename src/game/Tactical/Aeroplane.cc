#include "Aeroplane.h"
#include "Aeroplane_TakeOff.h"

#include "Animation_Data.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "Helicopter.h"
#include "Helicopter_Rockets.h"
#include "Interface.h"
#include "Items.h"
#include "Map_Screen_Helicopter.h"
#include "Message.h"
#include "Overhead.h"
#include "Soldier_Control.h"
#include "VehicleModel.h"
#include "Vehicles.h"
#include "Weapons.h"

#include <string_theory/format>


namespace {

INT8 const g_rack_hands[AeroplaneLook::RACKS] = { HANDPOS, SECONDHANDPOS };


AeroplaneLook const* FindAeroplaneLook(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look && look->aeroplane ? &*look->aeroplane : NULL;
}

}


bool IsPlayerAeroplane(SOLDIERTYPE const& s)
{
	return FindAeroplaneLook(s) != NULL;
}


void EquipPlayerAeroplane(SOLDIERTYPE& s)
{
	AeroplaneLook const* const look = FindAeroplaneLook(s);
	if (!look) return;
	for (size_t i = 0; i != AeroplaneLook::RACKS; ++i)
	{
		UINT16 const item = look->racks[i].item;
		OBJECTTYPE&  o    = s.inv[g_rack_hands[i]];
		if (o.usItem != item)
		{
			CreateItem(item, 100, &o);
			if (UINT16 const weapon = HelicopterMissileItem(item); weapon != NOTHING)
			{
				UINT16 const most = LauncherDrumSize(item);
				for (UINT16 k = 0; k != most; ++k)
				{
					o.usAttachItem[k]  = weapon;
					o.bAttachStatus[k] = 100;
				}
				o.ubGunShotsLeft = LaunchablesInLauncher(o);
			}
		}
		o.fFlags |= OBJECT_UNDROPPABLE;
	}
#if CARS_IN_A9_FOR_TESTING
	// two pockets with more of each, to load on the ground
	for (size_t i = 0; i != AeroplaneLook::RACKS * 2; ++i)
	{
		INT8   const pocket = INT8(BIGPOCK1POS + i);
		UINT16 const weapon = HelicopterMissileItem(look->racks[i / 2].item);
		if (weapon != NOTHING && s.inv[pocket].usItem == NOTHING) CreateItems(weapon, 100, SoldierSlotLimit(s, weapon, pocket), &s.inv[pocket]);
	}
#endif
}


INT32 AeroplaneRackOf(SOLDIERTYPE const& s, UINT16 const item)
{
	AeroplaneLook const* const look = FindAeroplaneLook(s);
	if (!look || item == NOTHING) return -1;
	for (size_t i = 0; i != AeroplaneLook::RACKS; ++i)
	{
		if (look->racks[i].item == item) return INT32(i);
	}
	return -1;
}


INT32 AeroplaneWeaponsLeft(SOLDIERTYPE const& s, size_t const rack)
{
	AeroplaneLook const* const look = FindAeroplaneLook(s);
	if (!look || rack >= AeroplaneLook::RACKS) return 0;
	OBJECTTYPE const& o = s.inv[g_rack_hands[rack]];
	return o.usItem == look->racks[rack].item ? LaunchablesInLauncher(o) : 0;
}


INT32 AeroplaneWeaponsLeft(SOLDIERTYPE const& s)
{
	return AeroplaneWeaponsLeft(s, 0) + AeroplaneWeaponsLeft(s, 1);
}


UINT16 AeroplaneWeaponOf(SOLDIERTYPE const& s, size_t const rack)
{
	AeroplaneLook const* const look = FindAeroplaneLook(s);
	return look && rack < AeroplaneLook::RACKS ? HelicopterMissileItem(look->racks[rack].item) : UINT16(NOTHING);
}


UINT16 AeroplaneReleasesWeapon(SOLDIERTYPE& s, size_t const rack)
{
	if (AeroplaneWeaponsLeft(s, rack) == 0) return NOTHING;
	OBJECTTYPE&  o    = s.inv[g_rack_hands[rack]];
	for (INT32 k = MAX_ATTACHMENTS - 1; k >= 0; --k)
	{
		UINT16 const item = o.usAttachItem[k];
		if (item == NOTHING || !ValidLaunchable(item, o.usItem)) continue;
		o.usAttachItem[k]    = NOTHING;
		o.bAttachStatus[k]   = 0;
		o.ubGunShotsLeft     = LaunchablesInLauncher(o);
		fInterfacePanelDirty = DIRTYLEVEL2;
		return item;
	}
	return NOTHING;
}


UINT8 AeroplaneWeaponsShown(INT32 const first_rack, INT32 const second_rack)
{
	auto const pair = [](INT32 const left) { return UINT8(left <= 0 ? 0 : left == 1 ? 2 : 3); };
	return pair(first_rack) | pair(second_rack) << 2;
}


UINT8 AeroplaneWeaponsShown(SOLDIERTYPE const& s)
{
	return AeroplaneWeaponsShown(AeroplaneWeaponsLeft(s, 0), AeroplaneWeaponsLeft(s, 1));
}


INT32 AeroplaneNozzlePhase(SOLDIERTYPE const& s, UINT32 const now)
{
	if (!IsModelAeroplaneBody(s.ubBodyType) || s.helicopter.spin < AEROPLANE_NOZZLE_SPIN) return -1;
	// (two of them beside each other don't flicker together)
	return INT32((now / AEROPLANE_NOZZLE_PHASE_MS + s.ubID * 3) % AEROPLANE_NOZZLE_PHASES);
}


bool AeroplaneMayTaxi(SOLDIERTYPE const& s)
{
	return IsModelAeroplaneBody(s.ubBodyType) && s.helicopter.order == HELI_ENGINES_ON &&
		s.helicopter.spin >= 1 && s.helicopter.height <= 0;
}


bool AircraftMayDrive(SOLDIERTYPE const& s)
{
	return IsModelAeroplaneBody(s.ubBodyType) ? AeroplaneMayTaxi(s) : HelicopterIsParked(s);
}


ST::string WhyAeroplaneCantTakeOff(SOLDIERTYPE const& s, bool const needs_weapon, bool const from_map)
{
	ST::string const crew = WhyHelicopterCrewCantFly(GetVehicle(s.bVehicleID), from_map);
	if (!crew.empty()) return crew;
	if (HelicopterTooDamaged(s))
	{
		return ST::format("The aeroplane is too damaged to take off: condition {}, it needs {}.", s.bLife, GetHelicopterFlightMinCondition());
	}
	if (gTacticalStatus.uiFlags & INCOMBAT && s.bInSector) return "The aeroplane does not take off during combat.";
	if (needs_weapon && AeroplaneWeaponsLeft(s) < AEROPLANE_TAKE_OFF_WEAPONS) return "Takeoff is not possible without armament.";
	if (s.sBreathRed < AEROPLANE_TAKE_OFF_FUEL)
	{
		return ST::format("Insufficient fuel. At least {}% fuel is required for takeoff.", AEROPLANE_TAKE_OFF_FUEL / 100);
	}
	return {};
}


void AeroplaneTakesOff(SOLDIERTYPE& s)
{
	double run  = 0;
	INT32  axis = -1;
	ST::string why = WhyAeroplaneCantTakeOff(s);
	if (why.empty()) why = WhyNoTakeOffFromHere(s, run, axis);
	if (why.empty()) BeginAeroplaneTakeOff(s, run, axis);
	else             ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, why);
}


ST::string AeroplaneStaysInSectorText()
{
	return "The aeroplane leaves the sector only by taking off from an airfield, or by an order on the strategic map.";
}


ST::string AircraftText(bool const aeroplane, ST::string const& text)
{
	return aeroplane ? text.replace("helicopter", "aeroplane").replace("Helicopter", "Aeroplane") : text;
}


ST::string AircraftText(SOLDIERTYPE const& s, ST::string const& text)
{
	return AircraftText(IsModelAeroplaneBody(s.ubBodyType), text);
}


bool HasBuiltInWeapons(SOLDIERTYPE const& s)
{
	return IsPlayerArmedVehicle(s) || IsPlayerAeroplane(s);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(Aeroplane, WeaponsShown)
{
	EXPECT_EQ(AeroplaneWeaponsShown(0, 0), 0);
	EXPECT_EQ(AeroplaneWeaponsShown(2, 2), 15);
	// the left one leaves first
	EXPECT_EQ(AeroplaneWeaponsShown(1, 0), 2);
	EXPECT_EQ(AeroplaneWeaponsShown(0, 1), 8);
	EXPECT_EQ(AeroplaneWeaponsShown(2, 1), 11);
}


TEST(Aeroplane, DrivesWithItsEnginesOnly)
{
	SOLDIERTYPE s{};
	s.ubBodyType = SU24M;
	EXPECT_FALSE(AircraftMayDrive(s));
	EXPECT_EQ(AeroplaneNozzlePhase(s, 0), -1);
	s.helicopter.order = HELI_ENGINES_ON;
	s.helicopter.spin  = 0.9f;
	EXPECT_FALSE(AircraftMayDrive(s)); // (they still run up)
	EXPECT_GE(AeroplaneNozzlePhase(s, 0), 0);
	s.helicopter.spin  = 1;
	EXPECT_TRUE(AircraftMayDrive(s));
	EXPECT_TRUE(HelicopterMayTurn(s));
	for (UINT32 ms = 0; ms < 2000; ms += 7) EXPECT_LT(AeroplaneNozzlePhase(s, ms), AEROPLANE_NOZZLE_PHASES);
	s.helicopter.order = HELI_ENGINES_OFF;
	EXPECT_FALSE(AircraftMayDrive(s));

	// a helicopter the other way round, any other vehicle always
	s.ubBodyType = AH64D;
	EXPECT_FALSE(AircraftMayDrive(s));
	EXPECT_EQ(AeroplaneNozzlePhase(s, 0), -1);
	s.helicopter.spin = 0;
	EXPECT_TRUE(AircraftMayDrive(s));
	s.ubBodyType = M1025;
	EXPECT_TRUE(AircraftMayDrive(s));
}


TEST(Aeroplane, Text)
{
	EXPECT_EQ(AircraftText(true,  "Helicopter: engines on."), "Aeroplane: engines on.");
	EXPECT_EQ(AircraftText(true,  "The helicopter has no fuel."), "The aeroplane has no fuel.");
	EXPECT_EQ(AircraftText(false, "The helicopter has no fuel."), "The helicopter has no fuel.");
}

#endif
