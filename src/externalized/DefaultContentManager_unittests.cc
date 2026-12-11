#ifdef WITH_UNITTESTS

#include "DefaultContentManagerUT.h"
#include "FileMan.h"
#include "TestUtils.h"
#include "Animation_Data.h"
#include "VehicleModel.h"
#include "Vehicles.h"

#include "gtest/gtest.h"

TEST(TempFiles, createFile)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
	}

	std::vector<ST::string> results = cm->tempFiles()->findAllFilesInDir(ST::string(""), false, false, true);
	ASSERT_EQ(results.size(), 1u);
	EXPECT_STREQ(results[0].c_str(), "foo.txt");

	delete cm;
}

TEST(TempFiles, writeToFile)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		file->write("hello", 5);
	}

	// open for writing, but don't truncate
	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", false));
		ASSERT_EQ(file->size(), 5u);
	}

	// open with truncate and check that it is empty
	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		ASSERT_EQ(file->size(), 0u);
	}

	delete cm;
}

TEST(TempFiles, writeAndRead)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		file->write("hello", 5);
	}

	{
		char buf[10];
		AutoSGPFile file(cm->tempFiles()->openForReading("foo.txt"));
		file->read(buf, 5);
		buf[5] = 0;
		ASSERT_STREQ(buf, "hello");
	}

	delete cm;
}

TEST(TempFiles, append)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		file->write("hello", 5);
	}

	{
		AutoSGPFile file(cm->tempFiles()->openForAppend("foo.txt"));
		file->write("hello", 5);
	}

	{
		AutoSGPFile file(cm->tempFiles()->openForReading("foo.txt"));
		ASSERT_EQ(file->size(), 10u);
	}

	delete cm;
}

TEST(TempFiles, deleteFile)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
	}

	std::vector<ST::string> results = cm->tempFiles()->findAllFilesInDir("", false, false, true);
	ASSERT_EQ(results.size(), 1u);

	cm->tempFiles()->deleteFile("foo.txt");

	results = cm->tempFiles()->findAllFilesInDir("", false, false, true);
	ASSERT_EQ(results.size(), 0u);

	delete cm;
}

TEST(ExternalizedData, readAllData)
{
	DefaultContentManager* cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	delete cm;
}

TEST(ExternalizedData, tankVehicleKind)
{
	// docs/four-tanks-plan.md: only the tanks have the tank's rules
	DefaultContentManager* cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	for (UINT8 v = 0; v < NUMBER_OF_TYPES_OF_VEHICLES; ++v)
	{
		bool const tank = v == TANK_CAR || v == TANK2_CAR || v == TANK3_CAR || v == TANK4_CAR;
		EXPECT_EQ(cm->getVehicle(v)->isTank(), tank);
		EXPECT_EQ(cm->getVehicle(v)->tank_look.has_value(), tank);
	}
	// stage 2: the T-55 in layers with its own files
	TankLook const& l = *cm->getVehicle(TANK_CAR)->tank_look;
	EXPECT_EQ(l.body, TANK_PLAYER);
	EXPECT_TRUE(l.layers);
	EXPECT_EQ(l.hull, "anims/vehicles/tnk3_rot.sti");
	EXPECT_EQ(l.turret, "anims/vehicles/tnk3_tur.sti");
	EXPECT_EQ(l.structure, "anims/STRUCTDATA/TNK3_ROT.JSD");
	EXPECT_EQ(l.day_brightness, 0);
	// stage 3: the classic tank, its own body
	TankLook const& c = *cm->getVehicle(TANK2_CAR)->tank_look;
	EXPECT_EQ(c.body, TANK_PLAYER2);
	EXPECT_FALSE(c.layers);
	EXPECT_TRUE(c.hull.empty());
	// stage 4: tanks 3 and 4 in layers, each its own body and files
	EXPECT_EQ(cm->getVehicle(TANK3_CAR)->tank_look->body, TANK_PLAYER3);
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->tank_look->body, TANK_PLAYER4);
	EXPECT_EQ(cm->getVehicle(TANK3_CAR)->tank_look->hull, "anims/vehicles/tnk4_rot.sti");
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->tank_look->structure, "anims/STRUCTDATA/TNK5_ROT.JSD");
	delete cm;
}

TEST(ExternalizedData, vehicleShadowFileName)
{
	// docs/vehicle-code-shadow-plan.md: <hull>_shd next to the hull picture
	EXPECT_EQ(VehicleShadowFileName("anims/vehicles/tnk3_rot.sti"), "anims/vehicles/tnk3_rot_shd.sti");
	EXPECT_EQ(VehicleShadowFileName("anims/vehicles/tnk3_rot.png"), "anims/vehicles/tnk3_rot_shd.png");
	EXPECT_EQ(VehicleShadowFileName("tnk3_rot"), "tnk3_rot_shd.sti");
}

TEST(ExternalizedData, readEveryFile)
{
	// Not all files (e.g. translations) are covered by the previous test
	DefaultContentManagerUT* cm = DefaultContentManagerUT::createDefaultCMForTesting();

	ST::string dataPath = ST::format("{}/externalized", GetExtraDataDir());
	std::vector<ST::string> results = FileMan::findFilesInDir(dataPath, "json", true, true, false, true);
	for (ST::string f : results)
	{
		ST::string relativePath = f.substr(dataPath.size() + 1);
		auto json = cm->readJsonDataFile(relativePath);
		ASSERT_FALSE(json.get() == NULL);
	}

	delete cm;
}
#endif
