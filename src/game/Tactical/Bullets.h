#ifndef __BULLETS_H
#define __BULLETS_H

#include "JA2Types.h"
#include "Types.h"
#include "LOS.h"
#include "Tile_Animation.h"


#define BULLET_FLAG_CREATURE_SPIT      0x0001
#define BULLET_FLAG_KNIFE              0x0002
#define BULLET_FLAG_MISSILE            0x0004
#define BULLET_FLAG_SMALL_MISSILE      0x0008
#define BULLET_STOPPED                 0x0010
#define BULLET_FLAG_TANK_CANNON        0x0020
#define BULLET_FLAG_BUCKSHOT           0x0040
#define BULLET_FLAG_FLAME              0x0080
// with BULLET_FLAG_MISSILE: a 3D helicopter's, which has its own picture, speed and
// trail (Helicopter_Rockets.h)
#define BULLET_FLAG_HELICOPTER_MISSILE 0x0100

struct BULLET
{
	const SOLDIERTYPE* target;
	INT8    bStartCubesAboveLevelZ;
	INT8    bEndCubesAboveLevelZ;
	UINT16  usLastStructureHit;
	UINT32  sGridNo;
	FIXEDPT qCurrX;
	FIXEDPT qCurrY;
	FIXEDPT qCurrZ;
	FIXEDPT qIncrX;
	FIXEDPT qIncrY;
	FIXEDPT qIncrZ;
	DOUBLE  ddHorizAngle;
	INT32   iCurrTileX;
	INT32   iCurrTileY;
	INT8    bLOSIndexX;
	INT8    bLOSIndexY;
	BOOLEAN fCheckForRoof;
	INT32   iCurrCubesZ;
	INT32   iLoop;
	BOOLEAN fAllocated;
	BOOLEAN fToDelete;
	BOOLEAN fLocated;
	BOOLEAN fReal;
	BOOLEAN fAimed;
	UINT32  uiLastUpdate;
	UINT8   ubTilesPerUpdate;
	UINT16  usClockTicksPerUpdate;
	SOLDIERTYPE *pFirer;
	UINT32  sTargetGridNo;
	INT16   sHitBy;
	INT32   iImpact;
	INT32   iImpactReduction;
	INT32   iRange;
	INT32   iDistanceLimit;
	UINT16  usFlags;
	ANITILE *pAniTile;
	ANITILE *pShadowAniTile;
	UINT8   ubItemStatus;
	// weapon and gun ammo type at the moment of firing; in a real-time fight
	// the firer may already hold another item when the bullet hits
	UINT16  usWeapon;
	UINT8   ubAmmoType;
	// a rocket's explosive, the warhead loaded at the moment of firing
	// (docs/explosives-plan.md E4, E5); NOTHING for other bullets
	UINT16  usExplosive;
	// docs/bullet-muzzle-start-plan.md: the picture starts at the muzzle drawn in
	// the firer's animation and joins the real position (qCurrX/Y/Z) over
	// MUZZLE_FADE_PICTURES pictures; the flight itself is not changed. Not saved.
	bool    fFromMuzzle;
	UINT8   ubMuzzlePictures;  // pictures drawn so far
	FLOAT   dMuzzleX;          // the muzzle (cells, height units)
	FLOAT   dMuzzleY;
	FLOAT   dMuzzleZ;
	FLOAT   dMuzzleOffsetX;    // muzzle - start of the flight
	FLOAT   dMuzzleOffsetY;
	FLOAT   dMuzzleOffsetZ;
	// > 0 (a turret's gun, docs/hummer-turret-plan.md): the offset fades over
	// this flight distance (cells, 2D, the distance to the target) instead of
	// MUZZLE_FADE_PICTURES pictures, so the picture flies straight from the
	// muzzle on the roof to the target
	FLOAT   dMuzzleFadeDistance;
};

#define MUZZLE_FADE_PICTURES 2

extern UINT32 guiNumBullets;

BULLET* CreateBullet(SOLDIERTYPE* firer, BOOLEAN fFake, UINT16 usFlags);
void    RemoveBullet(BULLET* b);
void    StopBullet(BULLET* b);
void    UpdateBullets(void);

// docs/bullet-muzzle-start-plan.md: a screen offset of the bullet picture
// (pixels, y down) as a world offset that changes nothing else on the screen:
// sideways along (+1, -1) cells and up / down in height units.
void MuzzleScreenToWorld(FLOAT sx, FLOAT sy, FLOAT* dx, FLOAT* dy, FLOAT* dz);
// With game.json bullet_from_muzzle 1 and a muzzle point for the frame the firer
// shows: the bullet's picture starts there (a bullet starting its flight at
// start_x/y/z: cells, height units, as in FireBulletGivenTarget()).
void SetBulletMuzzle(BULLET* b, SOLDIERTYPE const& firer, FLOAT start_x, FLOAT start_y, FLOAT start_z, FLOAT target_distance = 0);
// Where the bullet is drawn: its position, or on the way from the muzzle.
void BulletPicturePosition(BULLET const& b, FLOAT* x, FLOAT* y, FLOAT* z);
// the picture has joined the real position (after a picture is drawn)
bool BulletMuzzleFadeDone(BULLET const& b);

// A real bullet (not a chance-to-get-through test) is on its way; of this firer
// only, or of anybody when firer is NULL
bool BulletInFlight(SOLDIERTYPE const* firer);

void DeleteAllBullets(void);

void LocateBullet(BULLET* b);

void HandleBulletSpecialFlags(BULLET* b);

void AddMissileTrail( BULLET *pBullet, FIXEDPT qCurrX, FIXEDPT qCurrY, FIXEDPT qCurrZ );

//Save the bullet table to the saved game file
void SaveBulletStructureToSaveGameFile(HWFILE);

//Load the bullet table from the saved game file
void LoadBulletStructureFromSavedGameFile(HWFILE);

#endif
