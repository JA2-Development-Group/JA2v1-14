#ifndef _TILE_ANIMATION_H
#define _TILE_ANIMATION_H

#include "JA2Types.h"
#include "Sound_Control.h"
#include "WorldDef.h"


enum AnimationFlags
{
	ANITILE_DOOR                           = 0x00000001,
	ANITILE_BACKWARD                       = 0x00000020,
	ANITILE_FORWARD                        = 0x00000040,
	ANITILE_PAUSED                         = 0x00000200,
	ANITILE_EXISTINGTILE                   = 0x00000400,
	ANITILE_LOOPING                        = 0x00020000,
	ANITILE_NOZBLITTER                     = 0x00040000,
	// with ANITILE_LIT: it burns itself and is not shaded
	ANITILE_SHINES                         = 0x00080000,
	ANITILE_ALWAYS_TRANSLUCENT             = 0x00100000,
	ANITILE_OPTIMIZEFORSLOWMOVING          = 0x00400000,
	ANITILE_ANIMATE_Z                      = 0x00800000,
	ANITILE_USE_DIRECTION_FOR_START_FRAME  = 0x01000000,
	ANITILE_PAUSE_AFTER_LOOP               = 0x02000000, // XXX same value as ANITILE_USE_4DIRECTION_FOR_START_FRAME
	ANITILE_ERASEITEMFROMSAVEBUFFFER       = 0x04000000,
	// a full colour tile cache animation shaded by the light of the ground
	// under it, sorted as a structure of its tile (docs/vehicle-particles-plan.md)
	ANITILE_LIT                            = 0x08000000,
	ANITILE_SMOKE_EFFECT                   = 0x10000000,
	ANITILE_EXPLOSION                      = 0x20000000,
	ANITILE_RELEASE_ATTACKER_WHEN_DONE     = 0x40000000,
	ANITILE_USE_4DIRECTION_FOR_START_FRAME = 0x02000000  // XXX same value as ANITILE_PAUSE_AFTER_LOOP
};
ENUM_BITSET(AnimationFlags)


enum AnimationLevel
{
	ANI_LAND_LEVEL    = 1,
	ANI_SHADOW_LEVEL  = 2,
	ANI_OBJECT_LEVEL  = 3,
	ANI_STRUCT_LEVEL  = 4,
	ANI_ROOF_LEVEL    = 5,
	ANI_ONROOF_LEVEL  = 6,
	ANI_TOPMOST_LEVEL = 7
};


union AniUserData
{
	struct
	{
		UINT32 uiData;
		UINT32 uiData3;
	} user;
	EXPLOSIONTYPE*     explosion;
	BULLET*            bullet;
	const REAL_OBJECT* object;
	SoundID            sound;
};


struct ANITILE
{
	ANITILE*       pNext;
	AnimationFlags uiFlags; // flags struct
	UINT32         uiTimeLastUpdate; // Stuff for animated tiles

	LEVELNODE      *pLevelNode;
	UINT8          ubLevelID;
	INT16          sCurrentFrame;
	INT16          sStartFrame;
	INT16          sDelay;
	UINT16         usNumFrames;

	INT16          sRelativeX;
	INT16          sRelativeY;
	INT16          sRelativeZ;
	GridNo          sGridNo;
	UINT16         usTileIndex;

	INT16          sCachedTileID; // Index into cached tile ID

	UINT8          ubKeyFrame1;
	UINT32         uiKeyFrame1Code;
	UINT8          ubKeyFrame2;
	UINT32         uiKeyFrame2Code;

	AniUserData v;

	INT8           bFrameCountAfterStart;

	UINT16         usSpeed; // its frames' pace in percent (shorter above 100), 0 = 100

	// blown away while it plays (ANITILE_LIT, DriftAniTile()): so many world cells in
	// all, fast at first and softly to rest, and so many pixels a second upwards, from
	// where it was put
	FLOAT          dDriftX;
	FLOAT          dDriftY;
	FLOAT          dDriftZ;
	INT16          sDriftFromX;
	INT16          sDriftFromY;
	INT16          sDriftFromZ;
	UINT32         uiDriftStart;
};


struct ANITILE_PARAMS
{
	AnimationFlags uiFlags; // flags struct
	AnimationLevel ubLevelID; // Level ID for rendering layer
	INT16          sStartFrame; // Start frame
	INT16          sDelay; // Delay time
	UINT16         usTileIndex; // Tile database index ( optional )
	INT16          sX; // World X ( optional )
	INT16          sY; // World Y ( optional )
	INT16          sZ; // World Z ( optional )
	GridNo          sGridNo; // World GridNo

	LEVELNODE      *pGivenLevelNode; // Levelnode for existing tile ( optional )
	const char     *zCachedFile; // Filename for cached tile name ( optional )
	bool           needsPalette; // the cached tile is shaded with its palette (corpses): no full colour PNG
	bool           colourMask;   // a full colour PNG only with a colour mask (corpses of people)

	UINT8          ubKeyFrame1; // Key frame 1
	UINT32         uiKeyFrame1Code; // Key frame code
	UINT8          ubKeyFrame2; // Key frame 2
	UINT32         uiKeyFrame2Code; // Key frame code

	AniUserData v;
};


enum KeyFrameEnums
{
	ANI_KEYFRAME_NO_CODE,
	ANI_KEYFRAME_BEGIN_TRANSLUCENCY,
	ANI_KEYFRAME_BEGIN_DAMAGE,
	ANI_KEYFRAME_CHAIN_WATER_EXPLOSION,
	ANI_KEYFRAME_DO_SOUND
};


ANITILE* CreateAnimationTile(const ANITILE_PARAMS*);


// Begins to blow a full colour animation (ANITILE_LIT) away; its tile stays the one
// it was put on (docs/ah-64d-apache-pipeline-plan.md, G6)
void DriftAniTile(ANITILE&, FLOAT cells_x, FLOAT cells_y, FLOAT pixels_up_a_second);
// how much of its way it has made after so many seconds, 0-1
double AniTileDriftShare(double seconds);

void DeleteAniTile( ANITILE *pAniTile );
void UpdateAniTiles(void);

// How long the current frame of an animation tile stays on screen: its
// duration from a PNG (tile cache animations such as explosions, see
// docs/png-images.md), else sDelay.
UINT32 GetAniTileFrameDelay(ANITILE const&);
// A frame's duration (ms) at a pace in percent (shorter above 100), 0 = 100;
// at least 1.
UINT32 AniTileDelayAtSpeed(UINT32 delay, UINT16 speed);
// Moves a forward animation tile's frame on by the clock now: each frame its
// own duration, the time over it carried to the next one, frames skipped
// when more time has passed. False when its last frame is over.
bool AdvanceAniTileByClock(ANITILE&, UINT32 now);
void DeleteAniTiles(void);

void HideAniTile( ANITILE *pAniTile, BOOLEAN fHide );

ANITILE* GetCachedAniTileOfType(GridNo sGridNo, UINT8 ubLevelID, AnimationFlags);

#endif
