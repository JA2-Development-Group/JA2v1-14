#ifndef __SMOKE_EFFECTS
#define __SMOKE_EFFECTS

#include "JA2Types.h"
#include "SmokeEffectModel.h"

#define SMOKE_EFFECT_INDOORS          0x01
#define SMOKE_EFFECT_ON_ROOF          0x02
#define SMOKE_EFFECT_MARK_FOR_UPDATE  0x04


struct SMOKEEFFECT
{
	GridNo		sGridNo;          // gridno at which the tear gas cloud is centered

	UINT8		ubDuration;        // the number of turns gas will remain effective
	UINT8		ubRadius;          // the current radius of the cloud in map tiles
	UINT8   bFlags;            // 0 - outdoors (fast spread), 1 - indoors (slow)
	INT8		bAge;             // the number of turns gas has been around
	BOOLEAN	fAllocated;
	INT8		bType;
	UINT16	usItem;
	SOLDIERTYPE* owner;
	UINT32	uiTimeOfLastUpdate;
};


// Returns the smoke effect id for a specific tile on the current map or SmokeEffectID::NOTHING if no smoke effect is present.
SmokeEffectID GetSmokeEffectOnTile(GridNo sGridNo, INT8 bLevel);
// Returns the smoke effect id for the world flags of a tile or SmokeEffectID::NOTHING if no smoke effect is present.
SmokeEffectID FromWorldFlagsToSmokeType(UINT16 ubWorldFlags);
// the soldier's HIT_BY_* flag of a gas (0 for smoke)
UINT8 HitByGasFlag(SmokeEffectID id);

// Returns whether a soldier was already affected by a specific smoke effect in this round
bool IsSoldierAlreadyAffectedBySmokeEffect(const SOLDIERTYPE*, const SmokeEffectModel*);

// Decays all smoke effects...
void DecaySmokeEffects(UINT32 uiTime, bool updateSightings);

// Add smoke to gridno
// ( Replacement algorithm uses distance away )
void AddSmokeEffectToTile(SMOKEEFFECT const*, const SmokeEffectModel*, GridNo sGridNo, INT8 bLevel);

void RemoveSmokeEffectFromTile( GridNo sGridNo, INT8 bLevel );

// The roof is gone: smoke that comes from this tile of it goes on on the ground.
void DropRoofSmokeToGround(GridNo);

void NewSmokeEffect(GridNo sGridNo, UINT16 usItem, INT8 bLevel, SOLDIERTYPE* owner);


void LoadSmokeEffectsFromLoadGameFile(HWFILE, UINT32 savegame_version);


void SaveSmokeEffectsToMapTempFile(const SGPSector& sector);
void LoadSmokeEffectsFromMapTempFile(const SGPSector& sector);

void ResetSmokeEffects(void);

void UpdateSmokeEffectGraphics(void);


#endif
