#ifdef WITH_UNITTESTS

// A full vehicle saved and loaded (docs/vehicles-current-implementation.md, section 23).

#include "Assignments.h"
#include "DefaultContentManagerUT.h"
#include "FileMan.h"
#include "GameVersion.h"
#include "LoadSaveVehicleType.h"
#include "Overhead.h"
#include "SGPFile.h"
#include "Soldier_Control.h"
#include "Vehicles.h"

#include "gtest/gtest.h"

using VehicleSaveTest = DefaultContentManagerUT::BaseTest;

TEST_F(VehicleSaveTest, everySeatRoundTrip)
{
	// (the last seat but one stays empty)
	constexpr int EMPTY = MAX_PASSENGERS_IN_VEHICLE - 2;

	VEHICLETYPE v{};
	v.fValid        = TRUE;
	v.fHeadlights   = TRUE;
	v.ubVehicleType = M923_CAR;
	v.sGridNo       = 200000;
	v.uiMovementSoundID = 0x12345678;
	for (int i = 0; i != MAX_PASSENGERS_IN_VEHICLE; ++i)
	{
		SOLDIERTYPE& s = GetMan(i);
		s = SOLDIERTYPE{};
		s.bActive     = TRUE;
		s.ubProfile   = static_cast<ProfileID>(i);
		s.bAssignment = VEHICLE;
		if (i != EMPTY) v.pPassengers[i] = &s;
	}

	{
		AutoSGPFile f(cm->tempFiles()->openForWriting("vehicle.sav", true));
		InjectVehicleTypeIntoFile(f, &v);
	}
	VEHICLETYPE l{};
	{
		AutoSGPFile f(cm->tempFiles()->openForReading("vehicle.sav"));
		EXPECT_EQ(f->size(), 130u);
		ExtractVehicleTypeFromFile(f, &l, SAVE_GAME_VERSION);
	}

	for (int i = 0; i != MAX_PASSENGERS_IN_VEHICLE; ++i)
	{
		EXPECT_EQ(l.pPassengers[i], i == EMPTY ? nullptr : &GetMan(i)) << i;
	}
	EXPECT_EQ(l.ubVehicleType, M923_CAR);
	EXPECT_EQ(l.sGridNo, 200000);
	EXPECT_EQ(l.uiMovementSoundID, 0x12345678u);
	EXPECT_TRUE(l.fHeadlights);
	EXPECT_FALSE(l.fDestroyed);
	EXPECT_TRUE(l.fValid);

	for (int i = 0; i != MAX_PASSENGERS_IN_VEHICLE; ++i) GetMan(i) = SOLDIERTYPE{};
}

#endif
