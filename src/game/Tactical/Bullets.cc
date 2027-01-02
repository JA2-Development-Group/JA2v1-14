#include "Directories.h"
#include "LoadSaveBullet.h"
#include "SGPFile.h"
#include "TileDat.h"
#include "WorldDef.h"
#include "Overhead.h"
#include "Bullets.h"
#include "LOS.h"
#include "WorldMan.h"
#include "Random.h"
#include "GameSettings.h"
#include "Logger.h"
#include "Animation_Data.h"
#include "ContentManager.h"
#include "GameInstance.h"
#include "Helicopter_Rockets.h"
#include "Isometric_Utils.h"
#include "Soldier_Control.h"
#include <cmath>
#include "policy/GamePolicy.h"

#include <algorithm>
#include <iterator>

// was 50: a fight in real time (watched militia battle) has many soldiers
// firing bursts and buckshot at once; the save stores only the bullets in use
#define NUM_BULLET_SLOTS 200


static BULLET gBullets[NUM_BULLET_SLOTS];
UINT32  guiNumBullets = 0;


static BULLET* GetFreeBullet(void)
{
	BULLET* b;
	for (b = gBullets; b != gBullets + guiNumBullets; ++b)
	{
		if (!b->fAllocated) return b;
	}
	if (b == endof(gBullets)) return NULL;
	++guiNumBullets;
	return b;
}


static void RecountBullets(void)
{
	INT32 uiCount;

	for(uiCount=guiNumBullets-1; (uiCount >=0) ; uiCount--)
	{
		if( ( gBullets[uiCount].fAllocated ) )
		{
			guiNumBullets=(UINT32)(uiCount+1);
			return;
		}
	}
	guiNumBullets = 0;
}


void MuzzleScreenToWorld(FLOAT const sx, FLOAT const sy, FLOAT* const dx, FLOAT* const dy, FLOAT* const dz)
{
	// FloatFromCellToScreenCoordinates(): screen x = 2 (x - y), screen y = x + y
	*dx =  sx / 4;
	*dy = -sx / 4;
	// a picture higher up by n pixels is n pixels up on the screen
	*dz = -sy * HEIGHT_UNITS / MAX_STRUCTURE_HEIGHT;
}


void SetBulletMuzzle(BULLET* const b, SOLDIERTYPE const& firer, FLOAT const start_x, FLOAT const start_y, FLOAT const start_z, FLOAT const target_distance)
{
	b->fFromMuzzle = false;
	b->dMuzzleFadeDistance = 0;
	if (!gamepolicy(bullet_from_muzzle)) return;
	if (b->usFlags & (BULLET_FLAG_CREATURE_SPIT | BULLET_FLAG_KNIFE | BULLET_FLAG_MISSILE |
		BULLET_FLAG_SMALL_MISSILE | BULLET_FLAG_TANK_CANNON | BULLET_FLAG_FLAME)) return;

	INT16 mx;
	INT16 my;
	if (HasVehicleTurret(firer))
	{
		// the machine gun in the turret (docs/tank-hull-and-turret-layers-plan.md),
		// the turret Hummer's roof gun too (docs/hummer-turret-plan.md), and a
		// helicopter's gun at its angle (docs/ah-64d-apache-pipeline-plan.md, G5)
		UINT16 const turret = VehicleTurretSurface(firer, firer.usAnimSurface);
		if (!GetTankTurretMuzzle(turret, VehicleTurretFrame(firer, turret), mx, my)) return;
		INT16 dx;
		INT16 dy;
		GetTankTurretOffset(turret, firer.usAniFrame, dx, dy);
		mx += dx;
		my += dy;
		// the gun is high on the roof, far from the flight's start: the picture
		// joins the flight only at the target
		b->dMuzzleFadeDistance = target_distance;
	}
	else if (!GetAnimationMuzzle(firer.usAnimSurface, firer.usAniFrame, mx, my)) return;

	// the muzzle on the screen relative to the bullet's start as drawn: the
	// firer's anchor is drawn at (dXPos, dYPos) less the tile height and his
	// height adjustment (RenderWorld.cc, merc), a bullet at its cell position
	// one CELL_Y_SIZE to the left less its height (absolute position, the tile
	// height ignored)
	FLOAT sx;
	FLOAT sy;
	FloatFromCellToScreenCoordinates(firer.dXPos - start_x + CELL_Y_SIZE, firer.dYPos - start_y, &sx, &sy);
	INT16 const tile_height = firer.sGridNo != NOWHERE ? gpWorldLevelData[firer.sGridNo].sHeight : 0;
	sx += mx;
	sy += my - tile_height - firer.sHeightAdjustment + start_z * MAX_STRUCTURE_HEIGHT / HEIGHT_UNITS;

	MuzzleScreenToWorld(sx, sy, &b->dMuzzleOffsetX, &b->dMuzzleOffsetY, &b->dMuzzleOffsetZ);
	b->dMuzzleX = start_x + b->dMuzzleOffsetX;
	b->dMuzzleY = start_y + b->dMuzzleOffsetY;
	b->dMuzzleZ = start_z + b->dMuzzleOffsetZ;
	b->ubMuzzlePictures = 0;
	b->fFromMuzzle = true;
}


// the flight's 2D distance from its start (cells)
static FLOAT BulletFlightDistance(BULLET const& b)
{
	FLOAT const dx = FIXEDPT_TO_INT32(b.qCurrX) - (b.dMuzzleX - b.dMuzzleOffsetX);
	FLOAT const dy = FIXEDPT_TO_INT32(b.qCurrY) - (b.dMuzzleY - b.dMuzzleOffsetY);
	return std::sqrt(dx * dx + dy * dy);
}


bool BulletMuzzleFadeDone(BULLET const& b)
{
	if (b.dMuzzleFadeDistance > 0) return BulletFlightDistance(b) >= b.dMuzzleFadeDistance;
	return b.ubMuzzlePictures >= MUZZLE_FADE_PICTURES;
}


void BulletPicturePosition(BULLET const& b, FLOAT* const x, FLOAT* const y, FLOAT* const z)
{
	if (b.fFromMuzzle && b.ubMuzzlePictures == 0)
	{
		*x = b.dMuzzleX;
		*y = b.dMuzzleY;
		*z = b.dMuzzleZ;
		return;
	}
	*x = FIXEDPT_TO_INT32(b.qCurrX);
	*y = FIXEDPT_TO_INT32(b.qCurrY);
	*z = FIXEDPT_TO_INT32(b.qCurrZ);
	if (b.fFromMuzzle && b.dMuzzleFadeDistance > 0)
	{
		FLOAT const left = 1.0f - BulletFlightDistance(b) / b.dMuzzleFadeDistance;
		if (left <= 0) return;
		*x += b.dMuzzleOffsetX * left;
		*y += b.dMuzzleOffsetY * left;
		*z += b.dMuzzleOffsetZ * left;
		return;
	}
	if (b.fFromMuzzle && b.ubMuzzlePictures < MUZZLE_FADE_PICTURES)
	{
		FLOAT const left = 1.0f - FLOAT(b.ubMuzzlePictures) / MUZZLE_FADE_PICTURES;
		*x += b.dMuzzleOffsetX * left;
		*y += b.dMuzzleOffsetY * left;
		*z += b.dMuzzleOffsetZ * left;
	}
}


BULLET* CreateBullet(SOLDIERTYPE* const firer, const BOOLEAN fFake, const UINT16 usFlags)
{
	BULLET* const b = GetFreeBullet();
	if (b == NULL) return NULL;

	*b = BULLET{};
	b->fAllocated = TRUE;
	b->fLocated = FALSE;
	b->pFirer = firer;
	b->usFlags = usFlags;
	b->usLastStructureHit = 0;
	b->fReal = !fFake;

	return b;
}


bool BulletInFlight(SOLDIERTYPE const* const firer)
{
	for (BULLET const* b = gBullets; b != gBullets + guiNumBullets; ++b)
	{
		if (!b->fAllocated || b->fToDelete || !b->fReal) continue;
		if (firer == NULL || b->pFirer == firer) return true;
	}
	return false;
}


void HandleBulletSpecialFlags(BULLET* pBullet)
{
	ANITILE_PARAMS AniParams;
	FLOAT          dX, dY;
	UINT8          ubDirection;

	AniParams = ANITILE_PARAMS{};

	if ( pBullet->fReal )
	{
		// Create ani tile if this is a spit!
		if ( pBullet->usFlags & ( BULLET_FLAG_KNIFE ) )
		{
			AniParams.sGridNo = (GridNo)pBullet->sGridNo;
			AniParams.ubLevelID = ANI_STRUCT_LEVEL;
			AniParams.sDelay = 100;
			AniParams.sStartFrame = 3;
			AniParams.uiFlags = ANITILE_FORWARD | ANITILE_LOOPING | ANITILE_USE_DIRECTION_FOR_START_FRAME;
			AniParams.sX = FIXEDPT_TO_INT32( pBullet->qCurrX );
			AniParams.sY = FIXEDPT_TO_INT32( pBullet->qCurrY );
			AniParams.sZ = CONVERT_HEIGHTUNITS_TO_PIXELS( FIXEDPT_TO_INT32( pBullet->qCurrZ ) );

			if ( pBullet->usFlags & ( BULLET_FLAG_CREATURE_SPIT ) )
			{
				AniParams.zCachedFile = TILECACHEDIR "/spit2.sti";
			}
			else if ( pBullet->usFlags & ( BULLET_FLAG_KNIFE ) )
			{
				AniParams.zCachedFile = TILECACHEDIR "/knifing.sti";
				pBullet->ubItemStatus = pBullet->pFirer->inv[ HANDPOS ].bStatus[0];
			}

			// Get direction to use for this guy....
			dX = ( (FLOAT)( pBullet->qIncrX ) / FIXEDPT_FRACTIONAL_RESOLUTION );
			dY = ( (FLOAT)( pBullet->qIncrY ) / FIXEDPT_FRACTIONAL_RESOLUTION );

			ubDirection = atan8( 0, 0, (INT16)( dX * 100 ), (INT16)( dY * 100 ) );

			AniParams.v.user.uiData3 = ubDirection;

			pBullet->pAniTile = CreateAnimationTile( &AniParams );

			// IF we are anything that needs a shadow.. set it here....
			if ( pBullet->usFlags & ( BULLET_FLAG_KNIFE ) )
			{
				AniParams.ubLevelID = ANI_SHADOW_LEVEL;
				AniParams.sZ = 0;
				pBullet->pShadowAniTile = CreateAnimationTile( &AniParams );
			}

		}
	}
}


void RemoveBullet(BULLET* b)
{
	// decrease soldier's bullet count

	if (b->fReal)
	{
		// set to be deleted at next update
		b->fToDelete = TRUE;
		if (b->usFlags & BULLET_FLAG_HELICOPTER_MISSILE) EndHelicopterRocket(*b);

		// decrement reference to bullet in the firer
		b->pFirer->bBulletsLeft--;
		SLOGD("Ending bullet, bullets left {}", b->pFirer->bBulletsLeft);

		if (b->usFlags & BULLET_FLAG_KNIFE)
		{
			// Delete ani tile
			if (b->pAniTile != NULL)
			{
				DeleteAniTile(b->pAniTile);
				b->pAniTile = NULL;
			}

			// Delete shadow
			if (b->usFlags & BULLET_FLAG_KNIFE)
			{
				if (b->pShadowAniTile != NULL)
				{
					DeleteAniTile(b->pShadowAniTile);
					b->pShadowAniTile = NULL;
				}
			}
		}
	}
	else
	{
		// delete this fake bullet right away!
		b->fAllocated = FALSE;
		RecountBullets();
	}
}


void LocateBullet(BULLET* b)
{
	if (!gGameSettings.fOptions[TOPTION_SHOW_MISSES]) return;
	if (b->pFirer == NULL) return;
	// Check if a bad guy fired!
	if (b->pFirer->bSide != OUR_TEAM) return;
	if (b->fLocated) return;

	b->fLocated = TRUE;

	//Only if we are in turnbased (we always are) and noncombat
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) return;

	LocateGridNo(b->sGridNo);
}


void UpdateBullets(void)
{
	UINT32    uiCount;
	LEVELNODE *pNode;
	BOOLEAN   fDeletedSome = FALSE;

	for ( uiCount = 0; uiCount < guiNumBullets; uiCount++ )
	{
		BULLET* const b = &gBullets[uiCount];
		if (b->fAllocated)
		{
			if (b->fReal && !(b->usFlags & BULLET_STOPPED))
			{
				// there are duplicate checks for deletion in case the bullet is deleted by shooting
				// someone at point blank range, in the first MoveBullet call in the FireGun code
				if (b->fToDelete)
				{
					// Remove from old position
					b->fAllocated = FALSE;
					fDeletedSome = TRUE;
					continue;
				}

				//if ( !( gGameSettings.fOptions[ TOPTION_HIDE_BULLETS ] ) )
				{
					// ALRIGHTY, CHECK WHAT TYPE OF BULLET WE ARE

					if (b->usFlags & (BULLET_FLAG_CREATURE_SPIT | BULLET_FLAG_KNIFE | BULLET_FLAG_MISSILE | BULLET_FLAG_SMALL_MISSILE | BULLET_FLAG_TANK_CANNON | BULLET_FLAG_FLAME))
					{
					}
					else
					{
						RemoveStruct(b->sGridNo, BULLETTILE1);
						RemoveStruct(b->sGridNo, BULLETTILE2);
					}
				}

				if (b->usFlags & BULLET_FLAG_HELICOPTER_MISSILE) MoveHelicopterRocket(*b);
				else MoveBullet(b);
				if (b->fToDelete)
				{
					// Remove from old position
					b->fAllocated = FALSE;
					fDeletedSome = TRUE;
					continue;
				}

				if (b->usFlags & BULLET_STOPPED) continue;

				// Display bullet
				//if ( !( gGameSettings.fOptions[ TOPTION_HIDE_BULLETS ] ) )
				{
					if (b->usFlags & BULLET_FLAG_KNIFE)
					{
						if ( b->pAniTile != NULL )
						{
							b->pAniTile->sRelativeX	= FIXEDPT_TO_INT32(b->qCurrX);
							b->pAniTile->sRelativeY	= FIXEDPT_TO_INT32(b->qCurrY);
							b->pAniTile->pLevelNode->sRelativeZ = CONVERT_HEIGHTUNITS_TO_PIXELS(FIXEDPT_TO_INT32(b->qCurrZ));

							// it seems some sectors deliver wrong depth informationen(Z)
							// As there only a fixed amount of ways to throw a knife we can
							// correct the relativeZ value
							if(b->pAniTile->pLevelNode->sRelativeZ > 160)
							{
								b->pAniTile->pLevelNode->sRelativeZ -= 115;
							}
							else if(b->pAniTile->pLevelNode->sRelativeZ > 90)
							{
								b->pAniTile->pLevelNode->sRelativeZ -= 70;
							}

							if (b->usFlags & BULLET_FLAG_KNIFE)
							{
								b->pShadowAniTile->sRelativeX	= FIXEDPT_TO_INT32(b->qCurrX);
								b->pShadowAniTile->sRelativeY	= FIXEDPT_TO_INT32(b->qCurrY);
							}
						}
					}
					// Are we a missle?
					else if (b->usFlags & (BULLET_FLAG_MISSILE | BULLET_FLAG_SMALL_MISSILE |
						BULLET_FLAG_TANK_CANNON | BULLET_FLAG_FLAME | BULLET_FLAG_CREATURE_SPIT))
					{
					}
					else
					{
						// from the muzzle (docs/bullet-muzzle-start-plan.md) or
						// where the bullet is
						FLOAT x;
						FLOAT y;
						FLOAT z;
						BulletPicturePosition(*b, &x, &y, &z);
						if (b->fFromMuzzle)
						{
							if (b->ubMuzzlePictures < 255) ++b->ubMuzzlePictures;
							if (BulletMuzzleFadeDone(*b)) b->fFromMuzzle = false;
						}

						pNode = AddStructToTail(b->sGridNo, BULLETTILE1);
						pNode->ubShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->ubNaturalShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->uiFlags |= ( LEVELNODE_USEABSOLUTEPOS | LEVELNODE_IGNOREHEIGHT );
						pNode->sRelativeX = (INT16)x;
						pNode->sRelativeY = (INT16)y;
						pNode->sRelativeZ = CONVERT_HEIGHTUNITS_TO_PIXELS((INT32)z);

						// Display shadow: on the ground under the picture
						pNode = AddStructToTail(b->sGridNo, BULLETTILE2);
						pNode->ubShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->ubNaturalShadeLevel=DEFAULT_SHADE_LEVEL;
						pNode->uiFlags |= ( LEVELNODE_USEABSOLUTEPOS | LEVELNODE_IGNOREHEIGHT );
						pNode->sRelativeX = (INT16)x;
						pNode->sRelativeY = (INT16)y;
						pNode->sRelativeZ = gpWorldLevelData[b->sGridNo].sHeight;
					}
				}
			}
			else
			{
				if (b->fToDelete)
				{
					b->fAllocated = FALSE;
					fDeletedSome = TRUE;
				}
			}
		}
	}

	if ( fDeletedSome )
	{
		RecountBullets( );
	}
}


void AddMissileTrail( BULLET *pBullet, FIXEDPT qCurrX, FIXEDPT qCurrY, FIXEDPT qCurrZ )
{
	ANITILE_PARAMS AniParams;

	// If we are a small missle, don't show
	if ( pBullet->usFlags & ( BULLET_FLAG_SMALL_MISSILE | BULLET_FLAG_FLAME | BULLET_FLAG_CREATURE_SPIT ) )
	{
		if ( pBullet->iLoop < 5 )
		{
			return;
		}
	}

	// A tank's shell: no trail (as in the original game; the player's tanks'
	// rocket-like trail of docs/tank-firing-while-moving-plan.md stage 6 was
	// removed 2026-12-12, it did not suit the new tanks' look; the muzzle's
	// own smoke is docs/vehicle-particles-plan.md stage 4)
	if ( pBullet->usFlags & ( BULLET_FLAG_TANK_CANNON ) ) return;
	// a helicopter's missile: its own trail (MoveHelicopterRocket())
	if ( pBullet->usFlags & ( BULLET_FLAG_HELICOPTER_MISSILE ) ) return;

	AniParams = ANITILE_PARAMS{};
	AniParams.sGridNo = (GridNo)pBullet->sGridNo;
	AniParams.ubLevelID = ANI_STRUCT_LEVEL;
	AniParams.sDelay = (INT16)( 100 + Random( 100 ) );
	AniParams.sStartFrame = 0;
	AniParams.uiFlags = ANITILE_FORWARD | ANITILE_ALWAYS_TRANSLUCENT;
	AniParams.sX = FIXEDPT_TO_INT32( qCurrX );
	AniParams.sY = FIXEDPT_TO_INT32( qCurrY );
	AniParams.sZ = CONVERT_HEIGHTUNITS_TO_PIXELS( FIXEDPT_TO_INT32( qCurrZ ) );


	if ( pBullet->usFlags & ( BULLET_FLAG_MISSILE ) )
	{
		AniParams.zCachedFile = TILECACHEDIR "/msle_smk.sti";
	}
	else if ( pBullet->usFlags & ( BULLET_FLAG_SMALL_MISSILE ) )
	{
		AniParams.zCachedFile = TILECACHEDIR "/msle_sma.sti";
	}
	else if ( pBullet->usFlags & ( BULLET_FLAG_CREATURE_SPIT ) )
	{
		AniParams.zCachedFile = TILECACHEDIR "/msle_spt.sti";
	}
	else if ( pBullet->usFlags & ( BULLET_FLAG_FLAME ) )
	{
		// the flame's own trail (docs/explosives-plan.md E10)
		AniParams.zCachedFile = TILECACHEDIR "/flamethrower_shot.sti";
		AniParams.sDelay = (INT16)( 100 );
	}

	CreateAnimationTile( &AniParams );
}


void SaveBulletStructureToSaveGameFile(HWFILE const hFile)
{
	UINT16 usCnt;
	UINT32 uiBulletCount=0;

	//loop through and count the number of bullets
	for( usCnt=0; usCnt<NUM_BULLET_SLOTS; usCnt++ )
	{
		//if the bullet is active, save it
		if( gBullets[ usCnt ].fAllocated )
		{
			uiBulletCount++;
		}
	}

	//Save the number of Bullets in the array
	hFile->write(&uiBulletCount, sizeof(UINT32));

	if( uiBulletCount != 0 )
	{
		for( usCnt=0; usCnt<NUM_BULLET_SLOTS; usCnt++ )
		{
			//if the bullet is active, save it
			if( gBullets[ usCnt ].fAllocated )
			{
				//Save the the Bullet structure
				InjectBulletIntoFile(hFile, &gBullets[usCnt]);
			}
		}
	}
}


void LoadBulletStructureFromSavedGameFile(HWFILE const hFile)
{
	//make sure the bullets are not allocated
	ResetHelicopterRockets();
	std::fill(std::begin(gBullets), std::end(gBullets), BULLET{});

	//Load the number of Bullets in the array
	hFile->read(&guiNumBullets, sizeof(UINT32));

	for (UINT i = 0; i < guiNumBullets; ++i)
	{
		BULLET* const b = &gBullets[i];
		//Load the the Bullet structure
		ExtractBulletFromFile(hFile, b);

		//Set some parameters
		b->uiLastUpdate = 0;

		HandleBulletSpecialFlags(b);
	}
}


void StopBullet(BULLET* b)
{
	b->usFlags |= BULLET_STOPPED;
	if (b->usFlags & BULLET_FLAG_HELICOPTER_MISSILE) EndHelicopterRocket(*b);

	RemoveStruct(b->sGridNo, BULLETTILE1);
	RemoveStruct(b->sGridNo, BULLETTILE2);
}


void DeleteAllBullets(void)
{
	for (UINT32 i = 0; i < guiNumBullets; ++i)
	{
		BULLET* const b = &gBullets[i];
		if (b->fAllocated)
		{
			// Remove from old position
			RemoveBullet(b);
			b->fAllocated = FALSE;
		}
	}

	RecountBullets( );
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

// docs/bullet-muzzle-start-plan.md
TEST(BulletMuzzle, screenToWorld)
{
	FLOAT dx, dy, dz;
	MuzzleScreenToWorld(12, -30, &dx, &dy, &dz);
	FLOAT sx, sy;
	FloatFromCellToScreenCoordinates(dx, dy, &sx, &sy);
	EXPECT_FLOAT_EQ(sx, 12);  // sideways only ...
	EXPECT_FLOAT_EQ(sy, 0);
	EXPECT_FLOAT_EQ(dz * MAX_STRUCTURE_HEIGHT / HEIGHT_UNITS, 30); // ... and 30 pixels higher
}

TEST(BulletMuzzle, pictureFades)
{
	BULLET b{};
	b.qCurrX = INT32_TO_FIXEDPT(100);
	b.qCurrY = INT32_TO_FIXEDPT(200);
	b.qCurrZ = INT32_TO_FIXEDPT(175);
	FLOAT x, y, z;
	BulletPicturePosition(b, &x, &y, &z);
	EXPECT_EQ(x, 100); EXPECT_EQ(y, 200); EXPECT_EQ(z, 175);

	b.fFromMuzzle = true;
	b.dMuzzleX = 50; b.dMuzzleY = 60; b.dMuzzleZ = 70;
	b.dMuzzleOffsetX = 8; b.dMuzzleOffsetY = -8; b.dMuzzleOffsetZ = 20;
	BulletPicturePosition(b, &x, &y, &z);   // the first picture: at the muzzle
	EXPECT_EQ(x, 50); EXPECT_EQ(y, 60); EXPECT_EQ(z, 70);
	b.ubMuzzlePictures = 1;                  // then half the offset
	BulletPicturePosition(b, &x, &y, &z);
	EXPECT_FLOAT_EQ(x, 104); EXPECT_FLOAT_EQ(y, 196); EXPECT_FLOAT_EQ(z, 185);
	b.ubMuzzlePictures = MUZZLE_FADE_PICTURES; // then where the bullet is
	BulletPicturePosition(b, &x, &y, &z);
	EXPECT_EQ(x, 100); EXPECT_EQ(y, 200); EXPECT_EQ(z, 175);

	// a turret's gun: the offset fades over the distance to the target
	b.dMuzzleFadeDistance = 100;             // start (42, 68), bullet at 60 of 100
	b.qCurrX = INT32_TO_FIXEDPT(42 + 36);
	b.qCurrY = INT32_TO_FIXEDPT(68 + 48);
	BulletPicturePosition(b, &x, &y, &z);
	EXPECT_FLOAT_EQ(x, 78 + 8 * 0.4f); EXPECT_FLOAT_EQ(y, 116 - 8 * 0.4f); EXPECT_FLOAT_EQ(z, 175 + 20 * 0.4f);
	EXPECT_FALSE(BulletMuzzleFadeDone(b));
	b.qCurrX = INT32_TO_FIXEDPT(42 + 60);
	b.qCurrY = INT32_TO_FIXEDPT(68 + 80);
	BulletPicturePosition(b, &x, &y, &z);    // at the target: where the bullet is
	EXPECT_EQ(x, 102); EXPECT_EQ(y, 148); EXPECT_EQ(z, 175);
	EXPECT_TRUE(BulletMuzzleFadeDone(b));
}

#endif
