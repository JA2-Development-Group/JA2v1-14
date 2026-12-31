#ifndef _ROTTING_CORPSES_H
#define _ROTTING_CORPSES_H

#include "JA2Types.h"
#include "Animation_Data.h"
#include "Shading.h"
#include "Tile_Animation.h"

#include <string_theory/string>


#define NUM_CORPSE_SHADES				17

enum RottingCorpseDefines
{
	NO_CORPSE,
	SMERC_JFK,
	SMERC_BCK,
	SMERC_FWD,
	SMERC_DHD,
	SMERC_PRN,
	SMERC_WTR,
	SMERC_FALL,
	SMERC_FALLF,

	MMERC_JFK,
	MMERC_BCK,
	MMERC_FWD,
	MMERC_DHD,
	MMERC_PRN,
	MMERC_WTR,
	MMERC_FALL,
	MMERC_FALLF,

	FMERC_JFK,
	FMERC_BCK,
	FMERC_FWD,
	FMERC_DHD,
	FMERC_PRN,
	FMERC_WTR,
	FMERC_FALL,
	FMERC_FALLF,

	// CIVS
	M_DEAD1,
	K_DEAD1,
	H_DEAD1,
	FT_DEAD1,
	S_DEAD1,
	W_DEAD1,
	C_DEAD1,
	M_DEAD2,
	K_DEAD2,
	H_DEAD2,

	FT_DEAD2,
	S_DEAD2,
	W_DEAD2,
	C_DEAD2,
	BLOODCAT_DEAD,
	COW_DEAD,
	ADULTMONSTER_DEAD,
	INFANTMONSTER_DEAD,
	LARVAEMONSTER_DEAD,
	ROTTING_STAGE2,

	TANK1_DEAD,
	TANK2_DEAD,
	HUMMER_DEAD,
	ICECREAM_DEAD,
	QUEEN_MONSTER_DEAD,
	ROBOT_DEAD,
	BURNT_DEAD,
	EXPLODE_DEAD,

	HELI_DEAD, // Skyrider's helicopter destroyed in tactical
	M1025_DEAD, // the M1025's (3D Hummer's) burnt wreck, 8 directions (docs/hummer-wreck-plan.md)
	// the new tanks' burnt wrecks, 8 directions, their pictures from vehicles.json
	// tank "wreck" (docs/tank-wrecks-plan.md)
	T55_DEAD,   // TANK_PLAYER's
	M1A2_DEAD,  // TANK_PLAYER3's
	T90_DEAD,   // TANK_PLAYER4's
	M109_DEAD,  // TANK_PLAYER5's (docs/m109a6-paladin-pipeline-plan.md, E6)
	MSTA_DEAD,  // TANK_PLAYER6's (docs/2s19-msta-pipeline-plan.md, E3)
	TIGR_DEAD,  // the Tigr-M's, as the M1025's (docs/tigr-m-pipeline-plan.md, E2)
	M923_DEAD,  // the M923A2 truck's (docs/m923a2-pipeline-plan.md, E3)
	URAL_DEAD,  // the Ural-4320 truck's (docs/ural-4320-pipeline-plan.md, E2)
	AH64_DEAD,  // the AH-64D helicopter's (docs/ah-64d-apache-pipeline-plan.md, G8)
	MI24_DEAD,  // the Mi-24V helicopter's (docs/mi-24v-hind-e-pipeline-plan.md, G4)
	MH47_DEAD,  // the MH-47E helicopter's (docs/mh-47e-chinook-pipeline-plan.md, G5)
	MI26_DEAD,  // the Mi-26 helicopter's (docs/mi-26-halo-pipeline-plan.md, G3)
	SU24_DEAD,  // the Su-24M aeroplane's (docs/su-24m-fencer-pipeline-plan.md)

	NUM_CORPSES
};


#define ROTTING_CORPSE_FIND_SWEETSPOT_FROM_GRIDNO	0x01 //Find the closest spot to the given gridno
#define ROTTING_CORPSE_USE_NORTH_ENTRY_POINT		0x02 //Find the spot closest to the north entry grid
#define ROTTING_CORPSE_USE_SOUTH_ENTRY_POINT		0x04 //Find the spot closest to the south entry grid
#define ROTTING_CORPSE_USE_EAST_ENTRY_POINT		0x08 //Find the spot closest to the east entry grid
#define ROTTING_CORPSE_USE_WEST_ENTRY_POINT		0x10 //Find the spot closest to the west entry grid
#define ROTTING_CORPSE_USE_CAMO_PALETTE		0x20 //We use camo palette here....
#define ROTTING_CORPSE_VEHICLE				0x40 //Vehicle Corpse

struct ROTTING_CORPSE_DEFINITION
{
	UINT8   ubType;
	UINT8   ubBodyType;
	GridNo   sGridNo;
	INT16   sHeightAdjustment;

	ST::string HeadPal; // Palette reps
	ST::string PantsPal;
	ST::string VestPal;
	ST::string SkinPal;

	INT8    bDirection;
	UINT32  uiTimeOfDeath;

	UINT16  usFlags;

	INT8    bLevel;

	INT8    bVisible;
	INT8    bNumServicingCrows;
	UINT8   ubProfile;
	BOOLEAN fHeadTaken;
	UINT8   ubAIWarningValue;
};


struct ROTTING_CORPSE
{
	UINT32 ID() const;
	static ROTTING_CORPSE *FromID(UINT32);

	ROTTING_CORPSE_DEFINITION def;
	BOOLEAN fActivated;

	ANITILE *pAniTile;

	UINT16  *pShades[ NUM_CORPSE_SHADES ];
	// The same shades for full colour corpses (docs/png-images.md)
	RGBAShade rgbaShades[ NUM_CORPSE_SHADES ];
	// The colours of a full colour corpse with a colour mask
	RGBARecolour rgbaRecolour;
};


// through_people: a new wreck that lies on people (AddStructureToWorld())
ROTTING_CORPSE* AddRottingCorpse(ROTTING_CORPSE_DEFINITION* pCorpseDef, bool through_people = false);

// Whether a full colour PNG may replace the image of the corpse, as for the
// animations (GetAnimationSurfaceColours()): people (also in camouflage) with
// a colour mask, corpses without palette colour changes as they are, adult
// creatures not at all.
AnimationColours GetCorpseImageColours(ROTTING_CORPSE_DEFINITION const&);

void RemoveCorpses(void);


BOOLEAN TurnSoldierIntoCorpse(SOLDIERTYPE&);

GridNo FindNearestRottingCorpse( SOLDIERTYPE *pSoldier );

GridNo FindNearestAvailableGridNoForCorpse( ROTTING_CORPSE_DEFINITION *pCorpseDef, INT8 ubRadius );


void HandleRottingCorpses(void);

void VaporizeCorpse( GridNo sGridNo, UINT16 usStructureID );
// the roof here is gone (docs/roof-destruction-plan.md)
void DropRoofCorpsesToGround(GridNo);
void CorpseHit( GridNo sGridNo, UINT16 usStructureID );

void HandleCrowLeave( SOLDIERTYPE *pSoldier );

void HandleCrowFlyAway( SOLDIERTYPE *pSoldier );

constexpr INT32 MAX_ROTTING_CORPSES = 200;

inline ROTTING_CORPSE gRottingCorpse[MAX_ROTTING_CORPSES];
inline INT32 giNumRottingCorpse = 0;
extern UINT8 const gb4DirectionsFrom8[8];

#define BASE_FOR_EACH_ROTTING_CORPSE(type, iter)                      \
	for (type* iter = gRottingCorpse,                      \
		* const end__##iter = gRottingCorpse + giNumRottingCorpse; \
		iter != end__##iter;                                           \
		++iter)                                                        \
		if (!iter->fActivated) continue; else
#define  FOR_EACH_ROTTING_CORPSE(iter) BASE_FOR_EACH_ROTTING_CORPSE(      ROTTING_CORPSE, iter)
#define CFOR_EACH_ROTTING_CORPSE(iter) BASE_FOR_EACH_ROTTING_CORPSE(const ROTTING_CORPSE, iter)

ROTTING_CORPSE *GetCorpseAtGridNo( GridNo sGridNo , INT8 bLevel );
BOOLEAN IsValidDecapitationCorpse(const ROTTING_CORPSE* c);
void DecapitateCorpse(GridNo sGridNo, INT8 bLevel);

void GetBloodFromCorpse( SOLDIERTYPE *pSoldier );

UINT16 GetCorpseStructIndex(const ROTTING_CORPSE_DEFINITION* pCorpseDef, BOOLEAN fForImage);

void LookForAndMayCommentOnSeeingCorpse( SOLDIERTYPE *pSoldier, GridNo sGridNo, UINT8 ubLevel );

GridNo GetGridNoOfCorpseGivenProfileID( UINT8 ubProfileID );

void DecayRottingCorpseAIWarnings( void );
UINT8 GetNearestRottingCorpseAIWarning( GridNo sGridNo );

void ReduceAmmoDroppedByNonPlayerSoldiers(SOLDIERTYPE const&, OBJECTTYPE& ammo);

// A corpse type's picture (its footprint: tilecache/<the file's name>.jsd)
char const* CorpseFileName(UINT8 corpse_type);
// a tank's wreck picture from vehicles.json (docs/tank-wrecks-plan.md)
void SetCorpseFileName(UINT8 corpse_type, ST::string const& file);
// a wreck drawn from a 3D model: 8 directions of its own (the M1025's and the
// new tanks', docs/hummer-wreck-plan.md, docs/tank-wrecks-plan.md)
bool IsModelWreck(UINT8 corpse_type);
// the new tanks' wreck corpse type by the tank's body (NO_CORPSE: none)
UINT8 TankWreckCorpse(UINT8 body);

#endif
