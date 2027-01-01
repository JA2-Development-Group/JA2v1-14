#ifdef WITH_UNITTESTS

// Grid numbers of four bytes in the savegames, two in the map files
// (docs/variable-map-size-plan.md, stage 1).

#include "DefaultContentManagerUT.h"
#include "Exit_Grids.h"
#include "FileMan.h"
#include "GameVersion.h"
#include "Keys.h"
#include "LoadSaveMercProfile.h"
#include "LoadSaveRottingCorpse.h"
#include "LoadSaveSoldierType.h"
#include "Map_Edgepoints.h"
#include "Map_File.h"
#include "Map_Information.h"
#include "Overhead.h"
#include "SGPFile.h"
#include "Scheduling.h"
#include "Soldier_Control.h"
#include "World_Items.h"
#include "World_Size.h"

#include "gtest/gtest.h"

#include <memory>
#include <vector>

using GridNoSaveTest = DefaultContentManagerUT::BaseTest;

// Above the 65,535 of two bytes, inside a map of 480 x 480
constexpr GridNo FAR_TILE = 200000;


TEST_F(GridNoSaveTest, soldierRoundTrip)
{
	auto const s = std::make_unique<SOLDIERTYPE>();
	s->sInitialGridNo              = FAR_TILE;
	s->sGridNo                     = FAR_TILE + 1;
	s->sDestination                = FAR_TILE + 2;
	s->sFinalDestination           = FAR_TILE + 3;
	s->usStrategicInsertionData    = FAR_TILE + 4;
	s->usActionData                = FAR_TILE + 5;
	s->sPendingActionData2         = FAR_TILE + 6;
	s->sLastTarget                 = NOWHERE;
	s->sLocationOfFadeStart        = FAR_TILE + 7;
	s->sLastTwoLocations[1]        = FAR_TILE + 8;
	s->sTargetGridNo               = -1;
	for (int i = 0; i != MAXPATROLGRIDS; ++i)  s->usPatrolGrid[i]     = FAR_TILE + 100 + i;
	for (int i = 0; i != MAX_BURST_SHOTS; ++i) s->sSpreadLocations[i] = FAR_TILE + 1000 + i;
	s->bLife = 77;

	std::vector<BYTE> data(SOLDIER_TYPE_SAVED_SIZE);
	InjectSoldierType(data.data(), s.get());
	auto const l = std::make_unique<SOLDIERTYPE>();
	ExtractSoldierType(data.data(), l.get(), false, SAVE_GAME_VERSION);

	EXPECT_EQ(l->sInitialGridNo,           FAR_TILE);
	EXPECT_EQ(l->sGridNo,                  FAR_TILE + 1);
	EXPECT_EQ(l->sDestination,             FAR_TILE + 2);
	EXPECT_EQ(l->sFinalDestination,        FAR_TILE + 3);
	EXPECT_EQ(l->usStrategicInsertionData, FAR_TILE + 4);
	EXPECT_EQ(l->usActionData,             FAR_TILE + 5);
	EXPECT_EQ(l->sPendingActionData2,      FAR_TILE + 6);
	EXPECT_EQ(l->sLastTarget,              NOWHERE);
	EXPECT_EQ(l->sLocationOfFadeStart,     FAR_TILE + 7);
	EXPECT_EQ(l->sLastTwoLocations[1],     FAR_TILE + 8);
	EXPECT_EQ(l->sTargetGridNo,            -1);
	for (int i = 0; i != MAXPATROLGRIDS; ++i)  EXPECT_EQ(l->usPatrolGrid[i],     FAR_TILE + 100 + i) << i;
	for (int i = 0; i != MAX_BURST_SHOTS; ++i) EXPECT_EQ(l->sSpreadLocations[i], FAR_TILE + 1000 + i) << i;
	EXPECT_EQ(l->bLife, 77);
}


TEST_F(GridNoSaveTest, profileRoundTrip)
{
	auto const p = std::make_unique<MERCPROFILESTRUCT>();
	p->sGridNo                  = FAR_TILE;
	p->usStrategicInsertionData = FAR_TILE + 1;
	p->sPreCombatGridNo         = -1;
	p->iBalance                 = 4321;

	std::vector<BYTE> data(MERC_PROFILE_SIZE);
	InjectMercProfile(data.data(), *p);
	auto const l = std::make_unique<MERCPROFILESTRUCT>();
	UINT32 checksum;
	ExtractMercProfile(data.data(), *l, false, &checksum, true, false);

	EXPECT_EQ(l->sGridNo,                  FAR_TILE);
	EXPECT_EQ(l->usStrategicInsertionData, FAR_TILE + 1);
	EXPECT_EQ(l->sPreCombatGridNo,         -1);
	EXPECT_EQ(l->iBalance,                 4321);
	EXPECT_EQ(checksum, SoldierProfileChecksum(*l));
}


TEST_F(GridNoSaveTest, corpseRoundTrip)
{
	ROTTING_CORPSE_DEFINITION c{};
	c.sGridNo = FAR_TILE;
	c.ubType  = 3;
	{
		AutoSGPFile f(cm->tempFiles()->openForWriting("corpse.sav", true));
		InjectRottingCorpseIntoFile(f, &c);
	}
	ROTTING_CORPSE_DEFINITION l{};
	{
		AutoSGPFile f(cm->tempFiles()->openForReading("corpse.sav"));
		ExtractRottingCorpseFromFile(f, &l);
		EXPECT_EQ(static_cast<size_t>(f->pos()), f->size());
	}
	EXPECT_EQ(l.sGridNo, FAR_TILE);
	EXPECT_EQ(l.ubType, 3);
}


TEST_F(GridNoSaveTest, schedulesInSavegamesAndMaps)
{
	SCHEDULENODE* const old = gpScheduleList;
	UINT8 const old_id = gubScheduleID;

	for (bool const savegame : { true, false })
	{
		GridNo const tile = savegame ? FAR_TILE : 25599;
		SCHEDULENODE n{};
		n.usTime[0]  = 600;
		n.usData1[0] = tile;
		n.usData2[0] = SCHEDULE_NO_DATA;
		n.usData1[3] = tile - 1;
		n.ubAction[0] = 2;
		n.ubScheduleID = 1;
		gpScheduleList = &n;
		{
			AutoSGPFile f(cm->tempFiles()->openForWriting("schedule.sav", true));
			SaveSchedules(f, savegame);
		}
		gpScheduleList = nullptr;
		{
			AutoSGPFile f(cm->tempFiles()->openForReading("schedule.sav"));
			EXPECT_EQ(f->size(), savegame ? 53u : 37u);
			if (savegame) LoadSchedulesFromSave(f); else LoadSchedules(f);
			EXPECT_EQ(static_cast<size_t>(f->pos()), f->size());
		}
		ASSERT_NE(gpScheduleList, nullptr);
		EXPECT_EQ(gpScheduleList->usTime[0],  600);
		EXPECT_EQ(gpScheduleList->usData1[0], tile);
		EXPECT_EQ(gpScheduleList->usData2[0], SCHEDULE_NO_DATA);
		EXPECT_EQ(gpScheduleList->usData1[3], tile - 1);
		EXPECT_EQ(gpScheduleList->ubAction[0], 2);
		delete gpScheduleList;
	}

	gpScheduleList = old;
	gubScheduleID  = old_id;
}


// The records of the map files keep the layout of the original game
TEST_F(GridNoSaveTest, mapFileRecords)
{
	MAPCREATE_STRUCT const old = gMapInformation;
	gMapInformation = MAPCREATE_STRUCT{};
	gMapInformation.sNorthGridNo         = 1234;
	gMapInformation.sEastGridNo          = -1;
	gMapInformation.sSouthGridNo         = 25599;
	gMapInformation.ubRestrictedScrollID = 7;
	gMapInformation.sIsolatedGridNo      = -1;

	DOOR door{};
	door.sGridNo     = 25000;
	door.fLocked     = TRUE;
	door.ubLockID    = 9;
	door.bLockDamage = -3;

	{
		AutoSGPFile f(cm->tempFiles()->openForWriting("map.dat", true));
		SaveMapInformation(f);
		WriteMapDoor(f, door);
		BYTE const exit_grid[] = { 0x10, 0x20, 0xff, 0x63, 9, 1, 0 };
		f->write(exit_grid, sizeof(exit_grid));
	}
	gMapInformation = old;

	AutoSGPFile f(cm->tempFiles()->openForReading("map.dat"));
	EXPECT_EQ(f->size(), 100u + 14u + 7u);
	INT16 north;
	f->read(&north, sizeof(north));
	EXPECT_EQ(north, 1234);
	f->seek(0, FILE_SEEK_FROM_START);

	MAPCREATE_STRUCT const m = ReadMapInformation(f);
	EXPECT_EQ(m.sNorthGridNo,    1234);
	EXPECT_EQ(m.sEastGridNo,     -1);
	EXPECT_EQ(m.sSouthGridNo,    25599);
	EXPECT_EQ(m.ubRestrictedScrollID, 7);
	EXPECT_EQ(m.sIsolatedGridNo, -1);

	DOOR const d = ReadMapDoor(f);
	EXPECT_EQ(d.sGridNo,     25000);
	EXPECT_TRUE(d.fLocked);
	EXPECT_EQ(d.ubLockID,    9);
	EXPECT_EQ(d.bLockDamage, -3);

	EXITGRID e{};
	EXPECT_EQ(ReadMapExitGrid(f, e), 0x2010);
	EXPECT_EQ(e.usGridNo, 25599);
	EXPECT_EQ(e.ubGotoSector.x, 9);
	EXPECT_EQ(e.ubGotoSector.y, 1);
	EXPECT_EQ(e.ubGotoSector.z, 0);
}

// "No tile" is still 25601 in the map files, whatever it is in the game
TEST_F(GridNoSaveTest, mapFileNowhere)
{
	MAPCREATE_STRUCT const old = gMapInformation;
	gMapInformation = MAPCREATE_STRUCT{};
	gMapInformation.sWestGridNo = NOWHERE;
	DOOR door{};
	door.sGridNo = NOWHERE;
	{
		AutoSGPFile f(cm->tempFiles()->openForWriting("nowhere.dat", true));
		SaveMapInformation(f);
		WriteMapDoor(f, door);
	}
	gMapInformation = old;

	AutoSGPFile f(cm->tempFiles()->openForReading("nowhere.dat"));
	INT16 saved[4];
	f->read(saved, sizeof(saved));
	EXPECT_EQ(saved[3], 25601);
	f->seek(100, FILE_SEEK_FROM_START);
	f->read(saved, sizeof(INT16));
	EXPECT_EQ(saved[0], 25601);

	f->seek(0, FILE_SEEK_FROM_START);
	EXPECT_EQ(ReadMapInformation(f).sWestGridNo, NOWHERE);
	EXPECT_EQ(ReadMapDoor(f).sGridNo,            NOWHERE);

	for (GridNo const g : { 0, -1, 25599, 25600 })
	{
		EXPECT_EQ(GridNoFromMapFile(GridNoToMapFile<INT16>(g)), g);
	}
}

// The records of a map of another size than the classic one (version 7): grid numbers of
// four bytes, above the 32,767 and 65,535 of two
TEST_F(GridNoSaveTest, wideMapFileRecords)
{
	for (GridNo const g : { 32768, 65535, 65536, FAR_TILE, NOWHERE, -1, 25601 })
	{
		MAPCREATE_STRUCT const old = gMapInformation;
		gMapInformation = MAPCREATE_STRUCT{};
		gMapInformation.sNorthGridNo    = g;
		gMapInformation.sIsolatedGridNo = g;
		DOOR door{};
		door.sGridNo = g;
		{
			WideMapFile const wide(true);
			AutoSGPFile f(cm->tempFiles()->openForWriting("wide.dat", true));
			SaveMapInformation(f);
			WriteMapDoor(f, door);
		}
		gMapInformation = old;
		EXPECT_FALSE(WideMapFile::IsActive());

		WideMapFile const wide(true);
		AutoSGPFile f(cm->tempFiles()->openForReading("wide.dat"));
		EXPECT_EQ(f->size(), 100 + 6 * 2 + 14 + 2);
		MAPCREATE_STRUCT const m = ReadMapInformation(f);
		EXPECT_EQ(m.sNorthGridNo,         g);
		EXPECT_EQ(m.sIsolatedGridNo,      g);
		EXPECT_EQ(ReadMapDoor(f).sGridNo, g);
	}
}


TEST_F(GridNoSaveTest, mapFileHeader)
{
	MapSize const old = g_world_size.map;
	auto const write = [&](INT32 const width, INT32 const height)
	{
		SetWorldSize(width, height);
		AutoSGPFile f(cm->tempFiles()->openForWriting("header.dat", true));
		WriteMapFileHeader(f, 6.00, 26);
	};
	auto const read = [&]
	{
		AutoSGPFile f(cm->tempFiles()->openForReading("header.dat"));
		return ReadMapFileHeader(f);
	};

	// a classic map: as before, byte for byte
	write(100, 100);
	{
		AutoSGPFile f(cm->tempFiles()->openForReading("header.dat"));
		EXPECT_EQ(f->size(), 5);
	}
	EXPECT_FALSE(read().IsWide());
	EXPECT_TRUE(read().size.IsClassic());
	EXPECT_EQ(read().major, 6.00f);
	EXPECT_EQ(read().minor, 26);

	for (auto const& size : { std::pair{ 125, 125 }, { 200, 100 }, { 105, 100 }, { 300, 300 } })
	{
		write(size.first, size.second);
		MapSize const saved = g_world_size.map;
		SetWorldSize(100, 100);
		MapFileHeader const h = read();
		EXPECT_TRUE(h.IsWide());
		EXPECT_TRUE(h.size == saved);
	}

	// newer versions and sizes that can't be
	auto const bytes = [&](FLOAT const major, INT32 const cols, INT32 const width)
	{
		AutoSGPFile f(cm->tempFiles()->openForWriting("header.dat", true));
		UINT8 const minor = 26;
		INT32 const size[] = { cols, cols, width, 100, 0, 0 };
		f->write(&major, sizeof(major));
		f->write(&minor, sizeof(minor));
		f->write(size, sizeof(size));
	};
	bytes(7.00, 240, 200);
	EXPECT_NO_THROW(read());
	bytes(7.00, 239, 200);
	EXPECT_THROW(read(), std::runtime_error);
	bytes(7.00, 240, 203);
	EXPECT_THROW(read(), std::runtime_error);
	bytes(7.00, 1000000, 1000000);
	EXPECT_THROW(read(), std::runtime_error);
	bytes(8.00, 240, 200);
	EXPECT_THROW(read(), std::runtime_error);

	SetWorldSize(old);
}

#endif
