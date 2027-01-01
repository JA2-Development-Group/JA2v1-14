#include "Debug.h"
#include "LoadSaveBasicSoldierCreateStruct.h"
#include "LoadSaveData.h"
#include "SGPFile.h"
#include "Soldier_Create.h"
#include "Map_File.h"


void ExtractBasicSoldierCreateStructFromFile(HWFILE const f, BASIC_SOLDIERCREATE_STRUCT& b)
{
	size_t const size = MapFileRecordSize(52, 1 + MAXPATROLGRIDS);
	BYTE data[52 + (1 + MAXPATROLGRIDS) * 2];
	f->read(data, size);

	DataReader d{data};
	EXTR_BOOL(d, b.fDetailedPlacement)
	EXTR_SKIP(d, 1)
	b.usStartingGridNo = ReadMapFileGridNo<UINT16>(d);
	EXTR_I8(  d, b.bTeam)
	EXTR_I8(  d, b.bRelativeAttributeLevel)
	EXTR_I8(  d, b.bRelativeEquipmentLevel)
	EXTR_I8(  d, b.bDirection)
	EXTR_I8(  d, b.bOrders)
	EXTR_I8(  d, b.bAttitude)
	EXTR_I8(  d, b.bBodyType)
	EXTR_SKIP(d, 1)
	for (GridNo& g : b.sPatrolGrid) g = ReadMapFileGridNo<INT16>(d);
	EXTR_I8(  d, b.bPatrolCnt)
	EXTR_BOOL(d, b.fOnRoof)
	EXTR_U8(  d, b.ubSoldierClass)
	EXTR_U8(  d, b.ubCivilianGroup)
	EXTR_BOOL(d, b.fPriorityExistance)
	EXTR_BOOL(d, b.fHasKeys)
	EXTR_SKIP(d, 14)
	Assert(d.getConsumed() == size);
}


void InjectBasicSoldierCreateStructIntoFile(HWFILE const f, BASIC_SOLDIERCREATE_STRUCT const& b)
{
	size_t const size = MapFileRecordSize(52, 1 + MAXPATROLGRIDS);
	BYTE  data[52 + (1 + MAXPATROLGRIDS) * 2];
	DataWriter d{data};
	INJ_BOOL(d, b.fDetailedPlacement)
	INJ_SKIP(d, 1)
	WriteMapFileGridNo<UINT16>(d, b.usStartingGridNo);
	INJ_I8(  d, b.bTeam)
	INJ_I8(  d, b.bRelativeAttributeLevel)
	INJ_I8(  d, b.bRelativeEquipmentLevel)
	INJ_I8(  d, b.bDirection)
	INJ_I8(  d, b.bOrders)
	INJ_I8(  d, b.bAttitude)
	INJ_I8(  d, b.bBodyType)
	INJ_SKIP(d, 1)
	for (GridNo const g : b.sPatrolGrid) WriteMapFileGridNo<INT16>(d, g);
	INJ_I8(  d, b.bPatrolCnt)
	INJ_BOOL(d, b.fOnRoof)
	INJ_U8(  d, b.ubSoldierClass)
	INJ_U8(  d, b.ubCivilianGroup)
	INJ_BOOL(d, b.fPriorityExistance)
	INJ_BOOL(d, b.fHasKeys)
	INJ_SKIP(d, 14)
	Assert(d.getConsumed() == size);

	f->write(data, size);
}
