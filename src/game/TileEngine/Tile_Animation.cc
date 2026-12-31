#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "ItemModel.h"
#include "Physics.h"
#include "Soldier_Find.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "WorldDef.h"
#include "Debug.h"
#include "WorldMan.h"
#include "RenderWorld.h"
#include "Overhead.h"
#include "Isometric_Utils.h"
#include "Tile_Animation.h"
#include "Tile_Cache.h"
#include "VObject.h"
#include "Explosion_Control.h"
#include "Weapons.h"
#include "Keys.h"
#include "Bullets.h"
#include "Rotting_Corpses.h"
#include "SmokeEffects.h"

#include "ContentManager.h"
#include "GameInstance.h"
#include "Helicopter.h"

static ANITILE* pAniTileHead = NULL;


static UINT16 SetFrameByDir(UINT16 frame, const ANITILE* const a)
{
	if (a->uiFlags & ANITILE_USE_DIRECTION_FOR_START_FRAME)
	{
		// Our start frame is actually a direction indicator
		const UINT8 ubTempDir = OneCDirection(a->v.user.uiData3);
		frame = a->usNumFrames * ubTempDir;
	}
	else if (a->uiFlags & ANITILE_USE_4DIRECTION_FOR_START_FRAME)
	{
		// Our start frame is actually a direction indicator
		const UINT8 ubTempDir = gb4DirectionsFrom8[a->v.user.uiData3];
		frame = a->usNumFrames * ubTempDir;
	}
	return frame;
}


ANITILE* CreateAnimationTile(const ANITILE_PARAMS* const parms)
{
	ANITILE* const a = new ANITILE{};

	INT32                cached_tile = -1;
	GridNo          const gridno      = parms->sGridNo;
	AnimationLevel const ubLevel     = parms->ubLevelID;
	INT16                tile_index  = parms->usTileIndex;
	AnimationFlags const flags       = parms->uiFlags;
	LEVELNODE*           l           = parms->pGivenLevelNode;
	if (flags & ANITILE_EXISTINGTILE)
	{
		Assert(parms->zCachedFile == NULL);
		l->pAniTile = a;
	}
	else
	{
		if (parms->zCachedFile != NULL)
		{
			cached_tile = GetCachedTile(parms->zCachedFile, parms->needsPalette, parms->colourMask);
			tile_index  = cached_tile + TILE_CACHE_START_INDEX;
		}

		// allocate new tile
		switch (ubLevel)
		{
			case ANI_STRUCT_LEVEL:  l = ForceStructToTail(gridno, tile_index); break;
			case ANI_SHADOW_LEVEL:  l = AddShadowToHead(  gridno, tile_index); break;
			case ANI_OBJECT_LEVEL:  l = AddObjectToHead(  gridno, tile_index); break;
			case ANI_ROOF_LEVEL:    l = AddRoofToHead(    gridno, tile_index); break;
			case ANI_ONROOF_LEVEL:  l = AddOnRoofToHead(  gridno, tile_index); break;
			case ANI_TOPMOST_LEVEL: l = AddTopmostToHead( gridno, tile_index); break;
			default: throw std::logic_error("Tried to create animation tile at invalid level");
		}

		// set new tile values
		l->ubShadeLevel        = DEFAULT_SHADE_LEVEL;
		l->ubNaturalShadeLevel = DEFAULT_SHADE_LEVEL;

		if (cached_tile != -1)
		{
			l->uiFlags    |= LEVELNODE_CACHEDANITILE;
			l->pAniTile    = a;
			a->sRelativeX  = parms->sX;
			a->sRelativeY  = parms->sY;
			l->sRelativeZ  = parms->sZ;
		}
	}
	a->pLevelNode    = l;
	a->sCachedTileID = cached_tile;

	switch (ubLevel)
	{
		case ANI_STRUCT_LEVEL:  ResetSpecificLayerOptimizing(TILES_DYNAMIC_STRUCTURES); break;
		case ANI_SHADOW_LEVEL:  ResetSpecificLayerOptimizing(TILES_DYNAMIC_SHADOWS);    break;
		case ANI_OBJECT_LEVEL:  ResetSpecificLayerOptimizing(TILES_DYNAMIC_OBJECTS);    break;
		case ANI_ROOF_LEVEL:    ResetSpecificLayerOptimizing(TILES_DYNAMIC_ROOF);       break;
		case ANI_ONROOF_LEVEL:  ResetSpecificLayerOptimizing(TILES_DYNAMIC_ONROOF);     break;
		case ANI_TOPMOST_LEVEL: ResetSpecificLayerOptimizing(TILES_DYNAMIC_TOPMOST);    break;
		default:
			break;
	}

	// set flags for levelnode
	LevelnodeFlags lflags = l->uiFlags | LEVELNODE_ANIMATION | LEVELNODE_USEZ;
	lflags |= (flags & ANITILE_PAUSED ? LEVELNODE_LASTDYNAMIC | LEVELNODE_UPDATESAVEBUFFERONCE : LEVELNODE_DYNAMIC);
	if (flags & ANITILE_NOZBLITTER)         lflags |= LEVELNODE_NOZBLITTER;
	if (flags & ANITILE_ALWAYS_TRANSLUCENT) lflags |= LEVELNODE_REVEAL;
	if (flags & ANITILE_ANIMATE_Z)          lflags |= LEVELNODE_DYNAMICZ;
	l->uiFlags = lflags;

	// set anitile values
	if (cached_tile != -1)
	{
		a->usNumFrames = gpTileCache[cached_tile].ubNumFrames;
	}
	else
	{
		a->usNumFrames = gTileDatabase[tile_index].pAnimData->ubNumFrames;
	}
	a->ubLevelID        = ubLevel;
	a->usTileIndex      = tile_index;
	a->uiFlags          = flags;
	a->sDelay           = parms->sDelay;
	a->uiTimeLastUpdate = GetJA2Clock();
	a->sGridNo          = gridno;
	a->ubKeyFrame1      = parms->ubKeyFrame1;
	a->uiKeyFrame1Code  = parms->uiKeyFrame1Code;
	a->ubKeyFrame2      = parms->ubKeyFrame2;
	a->uiKeyFrame2Code  = parms->uiKeyFrame2Code;
	a->v                = parms->v;
	const INT16 start_frame = parms->sStartFrame + SetFrameByDir(0, a);
	a->sCurrentFrame    = start_frame;
	a->sStartFrame      = start_frame;
	a->pNext            = pAniTileHead;
	pAniTileHead = a;
	return a;
}


// Loop throug all ani tiles and remove...
void DeleteAniTiles( )
{
	ANITILE *pAniNode			= NULL;
	ANITILE *pNode				= NULL;

	// LOOP THROUGH EACH NODE
	// And call delete function...
	pAniNode = pAniTileHead;

	while( pAniNode != NULL )
	{
		pNode = pAniNode;
		pAniNode = pAniNode->pNext;

		DeleteAniTile( pNode );
	}
}


void DeleteAniTile(ANITILE* const a)
{
	for (ANITILE** anchor = &pAniTileHead;; anchor = &(*anchor)->pNext)
	{
		if (!*anchor)     return; // XXX exception?
		if (*anchor != a) continue;

		// Remove node from list
		*anchor = a->pNext;
		break;
	}

	if (a->uiFlags & ANITILE_EXISTINGTILE)
	{
		// update existing tile usIndex
		LEVELNODE& l = *a->pLevelNode;
		l.usIndex        = gTileDatabase[a->usTileIndex].pAnimData->pusFrames[l.sCurrentFrame];
		l.sCurrentFrame  = 0; // Set frame data back to zero
		l.uiFlags       &= ~(LEVELNODE_DYNAMIC | LEVELNODE_USEZ | LEVELNODE_ANIMATION);

		if (a->uiFlags & ANITILE_DOOR)
		{
			// Unset door busy
			DOOR_STATUS* const d = GetDoorStatus(a->sGridNo);
			if (d) d->ubFlags &= ~DOOR_BUSY;

			if (GridNoOnScreen(a->sGridNo)) SetRenderFlags(RENDER_FLAG_FULL);
		}
	}
	else
	{
		// Delete memory associated with item
		switch (a->ubLevelID)
		{
			case ANI_STRUCT_LEVEL:  RemoveStructFromLevelNode( a->sGridNo, a->pLevelNode);  break;
			case ANI_SHADOW_LEVEL:  RemoveShadowFromLevelNode( a->sGridNo, a->pLevelNode);  break;
			case ANI_OBJECT_LEVEL:  RemoveObject(              a->sGridNo, a->usTileIndex); break;
			case ANI_ROOF_LEVEL:    RemoveRoof(                a->sGridNo, a->usTileIndex); break;
			case ANI_ONROOF_LEVEL:  RemoveOnRoof(              a->sGridNo, a->usTileIndex); break;
			case ANI_TOPMOST_LEVEL: RemoveTopmostFromLevelNode(a->sGridNo, a->pLevelNode);  break;
		}

		if (a->sCachedTileID != -1) RemoveCachedTile(a->sCachedTileID);

		if (a->uiFlags & ANITILE_EXPLOSION)
		{
			// Talk to the explosion data
			EXPLOSIONTYPE* const e     = a->v.explosion;
			SOLDIERTYPE*   const owner = e->owner;
			RemoveExplosionData(e);

			if (!gfExplosionQueueActive)
			{ /* Turn on sighting again. The explosion queue handles all this at the
				 * end of the queue */
				gTacticalStatus.uiFlags &= ~DISALLOW_SIGHT;
			}

			// Freeup attacker from explosion
			ReduceAttackBusyCount(owner, FALSE);
		}


		if (a->uiFlags & ANITILE_RELEASE_ATTACKER_WHEN_DONE)
		{
			BULLET*      const bullet   = a->v.bullet;
			SOLDIERTYPE* const attacker = bullet->pFirer;
			// First delete the bullet!
			RemoveBullet(bullet);

			FreeUpAttacker(attacker);
		}
	}

	delete a;
}


UINT32 AniTileDelayAtSpeed(UINT32 const delay, UINT16 const speed)
{
	if (speed == 0 || speed == 100) return delay;
	return std::max<UINT32>((delay * 100 + speed / 2) / speed, 1);
}


UINT32 GetAniTileFrameDelay(ANITILE const& a)
{
	UINT32 const delay = static_cast<UINT32>(a.sDelay);
	if (a.sCachedTileID < 0 || a.sCurrentFrame < 0) return AniTileDelayAtSpeed(delay, a.usSpeed);

	TILE_IMAGERY const* const t = gpTileCache[a.sCachedTileID].pImagery;
	if (t == NULL || t->vo == NULL) return AniTileDelayAtSpeed(delay, a.usSpeed);
	return AniTileDelayAtSpeed(t->vo->FrameDurationOr(a.sCurrentFrame, delay), a.usSpeed);
}


// its picture gives the time of each frame
static bool HasOwnFrameTimes(ANITILE const& a)
{
	if (a.sCachedTileID < 0 || a.sCurrentFrame < 0) return false;
	TILE_IMAGERY const* const t = gpTileCache[a.sCachedTileID].pImagery;
	return t && t->vo && t->vo->FrameDurationOr(a.sCurrentFrame, 0) != 0;
}


bool AdvanceAniTileByClock(ANITILE& a, UINT32 const now)
{
	UINT32 elapsed = now - a.uiTimeLastUpdate;
	for (;;)
	{
		UINT32 const delay = GetAniTileFrameDelay(a);
		if (elapsed < delay) break;
		elapsed -= delay;
		if (a.sCurrentFrame + 1 >= INT16(a.usNumFrames)) return false; // its last frame is over
		++a.sCurrentFrame;
	}
	if (a.pLevelNode) a.pLevelNode->sCurrentFrame = a.sCurrentFrame;
	a.uiTimeLastUpdate = now - elapsed;
	return true;
}


double AniTileDriftShare(double const seconds)
{
	return seconds <= 0 ? 0 : 1 - std::exp(-5 * seconds);
}


void DriftAniTile(ANITILE& a, FLOAT const cells_x, FLOAT const cells_y, FLOAT const pixels_up_a_second)
{
	a.dDriftX      = cells_x;
	a.dDriftY      = cells_y;
	a.dDriftZ      = pixels_up_a_second;
	a.sDriftFromX  = a.sRelativeX;
	a.sDriftFromY  = a.sRelativeY;
	a.sDriftFromZ  = a.pLevelNode->sRelativeZ;
	a.uiDriftStart = GetJA2Clock();
}


static void MoveDriftingAniTile(ANITILE& a, UINT32 const now)
{
	if (a.dDriftX == 0 && a.dDriftY == 0 && a.dDriftZ == 0) return;
	double const seconds = (now - a.uiDriftStart) / 1000.0;
	double const share   = AniTileDriftShare(seconds);
	a.sRelativeX = INT16(std::lround(a.sDriftFromX + a.dDriftX * share));
	a.sRelativeY = INT16(std::lround(a.sDriftFromY + a.dDriftY * share));
	a.pLevelNode->sRelativeZ = INT16(std::max(0L, std::lround(a.sDriftFromZ + a.dDriftZ * seconds)));
}


void UpdateAniTiles( )
{
	ANITILE *pAniNode			= NULL;
	ANITILE *pNode				= NULL;
	UINT32	uiClock				= GetJA2Clock( );

	// LOOP THROUGH EACH NODE
	pAniNode = pAniTileHead;

	while( pAniNode != NULL )
	{
		pNode = pAniNode;
		pAniNode = pAniNode->pNext;

		if (pNode->uiFlags & ANITILE_LIT && !(pNode->uiFlags & ANITILE_PAUSED))
		{
			// a vehicle particle (docs/vehicle-particles-plan.md) keeps to the
			// clock: each frame its own duration, the time over it carried to
			// the next one and frames skipped when the game loop is slow (one
			// frame an update, the time over dropped, made every frame longer)
			if (!AdvanceAniTileByClock(*pNode, uiClock)) DeleteAniTile(pNode);
			else MoveDriftingAniTile(*pNode, uiClock);
			continue;
		}

		if ( (uiClock - pNode->uiTimeLastUpdate ) > GetAniTileFrameDelay(*pNode) && !( pNode->uiFlags & ANITILE_PAUSED ) )
		{
			// an explosion whose pictures have their own times keeps to the clock: what is over
			// counts for the next frame (one frame an update all the same, none of the
			// key frames is left out)
			UINT32 const over = uiClock - pNode->uiTimeLastUpdate - GetAniTileFrameDelay(*pNode);
			pNode->uiTimeLastUpdate = GetJA2Clock( );
			if (pNode->uiFlags & ANITILE_EXPLOSION && HasOwnFrameTimes(*pNode)) pNode->uiTimeLastUpdate -= std::min<UINT32>(over, 100);

			if ( pNode->uiFlags & ( ANITILE_OPTIMIZEFORSLOWMOVING ) )
			{
				pNode->pLevelNode->uiFlags |= (LEVELNODE_DYNAMIC );
				pNode->pLevelNode->uiFlags &= (~LEVELNODE_LASTDYNAMIC);
			}

			if ( pNode->uiFlags & ANITILE_FORWARD )
			{
				const UINT16 usMaxFrames = pNode->usNumFrames + SetFrameByDir(0, pNode);
				if ( ( pNode->sCurrentFrame + 1 ) < usMaxFrames )
				{
					pNode->sCurrentFrame++;
					pNode->pLevelNode->sCurrentFrame = pNode->sCurrentFrame;

					if ( pNode->uiFlags & ANITILE_EXPLOSION )
					{
						// Talk to the explosion data...
						UpdateExplosionFrame(pNode->v.explosion, pNode->sCurrentFrame);
					}

					// CHECK IF WE SHOULD BE DISPLAYING TRANSLUCENTLY!
					if ( pNode->sCurrentFrame == pNode->ubKeyFrame1 )
					{
						switch( pNode->uiKeyFrame1Code )
						{
							case ANI_KEYFRAME_BEGIN_TRANSLUCENCY:

								pNode->pLevelNode->uiFlags |= LEVELNODE_REVEAL;
								break;

							case ANI_KEYFRAME_CHAIN_WATER_EXPLOSION:
							{
								const REAL_OBJECT* const o = pNode->v.object;
								IgniteExplosionXY(o->owner, pNode->pLevelNode->sRelativeX, pNode->pLevelNode->sRelativeY, 0, pNode->sGridNo, o->Obj.usItem, 0);
								break;
							}

							case ANI_KEYFRAME_DO_SOUND:
								PlayLocationJA2Sample(pNode->sGridNo, pNode->v.sound, MIDVOLUME, 1);
								break;
						}

					}

					// CHECK IF WE SHOULD BE DISPLAYING TRANSLUCENTLY!
					if ( pNode->sCurrentFrame == pNode->ubKeyFrame2 )
					{
						switch( pNode->uiKeyFrame2Code )
						{
							case ANI_KEYFRAME_BEGIN_DAMAGE:
							{
								Assert(pNode->uiFlags & ANITILE_EXPLOSION);
								const EXPLOSIONTYPE* const e    = pNode->v.explosion;
								const UINT16               item = e->usItem;
								auto explosive = GCM->getExplosive(item);
								auto smokeEffect = explosive->getSmokeEffect();
								auto blastEffect = explosive->getBlastEffect();
								auto stunEffect = explosive->getStunEffect();

								if (smokeEffect && e->bLevel != TARGET_LEVEL_AIR)
								{
									// Do sound....
									// PlayLocationJA2Sample(pNode->sGridNo, AIR_ESCAPING_1, HIGHVOLUME, 1);
									NewSmokeEffect(pNode->sGridNo, item, e->bLevel, e->owner);
								}
								if (blastEffect || stunEffect)
								{
									auto radius = 0;
									if (blastEffect) {
										radius = blastEffect->radius;
									}
									if (stunEffect && radius < stunEffect->radius) {
										radius = stunEffect->radius;
									}
									SpreadEffect(pNode->sGridNo, radius, item, e->owner, FALSE, e->bLevel, NULL);
								}
								// Forfait any other animations this frame....
								return;
							}
						}

					}

				}
				else
				{
					// We are done!
					if ( pNode->uiFlags & ANITILE_LOOPING )
					{
						pNode->sCurrentFrame = SetFrameByDir(pNode->sStartFrame, pNode);
					}
					else
					{
						// Delete from world!
						DeleteAniTile( pNode );

						return;
					}
				}
			}

			if ( pNode->uiFlags & ANITILE_BACKWARD )
			{
				if ( pNode->uiFlags & ANITILE_ERASEITEMFROMSAVEBUFFFER )
				{
					// ATE: Check if bounding box is on the screen...
					if ( pNode->bFrameCountAfterStart == 0 )
					{
						pNode->bFrameCountAfterStart = 1;
						pNode->pLevelNode->uiFlags |= (LEVELNODE_DYNAMIC );

						// Dangerous here, since we may not even be on the screen...
						SetRenderFlags( RENDER_FLAG_FULL );

						continue;
					}
				}

				const UINT16 usMinFrames = SetFrameByDir(0, pNode);
				if ( ( pNode->sCurrentFrame - 1 ) >= usMinFrames )
				{
					pNode->sCurrentFrame--;
					pNode->pLevelNode->sCurrentFrame = pNode->sCurrentFrame;

					if ( pNode->uiFlags & ANITILE_EXPLOSION )
					{
						// Talk to the explosion data...
						UpdateExplosionFrame(pNode->v.explosion, pNode->sCurrentFrame);
					}

				}
				else
				{
					// We are done!
					if ( pNode->uiFlags & ANITILE_PAUSE_AFTER_LOOP )
					{
						// Turn off backwards flag
						pNode->uiFlags &= (~ANITILE_BACKWARD );

						// Pause
						pNode->uiFlags |= ANITILE_PAUSED;

					}
					else if ( pNode->uiFlags & ANITILE_LOOPING )
					{
						pNode->sCurrentFrame = SetFrameByDir(pNode->sStartFrame, pNode);
					}
					else
					{
						// Delete from world!
						DeleteAniTile( pNode );

						return;
					}

					if ( pNode->uiFlags & ANITILE_ERASEITEMFROMSAVEBUFFFER )
					{
						// ATE: Check if bounding box is on the screen...
						pNode->bFrameCountAfterStart = 0;
						//pNode->pLevelNode->uiFlags |= LEVELNODE_UPDATESAVEBUFFERONCE;

						// Dangerous here, since we may not even be on the screen...
						SetRenderFlags( RENDER_FLAG_FULL );

					}

				}

			}

		}
		else
		{
			if ( pNode->uiFlags & ( ANITILE_OPTIMIZEFORSLOWMOVING ) )
			{
				// ONLY TURN OFF IF PAUSED...
				if ( ( pNode->uiFlags & ANITILE_ERASEITEMFROMSAVEBUFFFER ) )
				{
					if ( pNode->uiFlags & ANITILE_PAUSED )
					{
						if ( pNode->pLevelNode->uiFlags & LEVELNODE_DYNAMIC )
						{
							pNode->pLevelNode->uiFlags &= (~LEVELNODE_DYNAMIC );
							pNode->pLevelNode->uiFlags |= (LEVELNODE_LASTDYNAMIC);
							SetRenderFlags( RENDER_FLAG_FULL );
						}
					}
				}
				else
				{
					pNode->pLevelNode->uiFlags &= (~LEVELNODE_DYNAMIC );
					pNode->pLevelNode->uiFlags |= (LEVELNODE_LASTDYNAMIC);
				}
			}
		}
	}
}


ANITILE* GetCachedAniTileOfType(GridNo const sGridNo, UINT8 const ubLevelID, AnimationFlags const uiFlags)
{
	LEVELNODE*         n;
	MAP_ELEMENT const& me = gpWorldLevelData[sGridNo];
	switch (ubLevelID)
	{
		case ANI_STRUCT_LEVEL:  n = me.pStructHead;  break;
		case ANI_SHADOW_LEVEL:  n = me.pShadowHead;  break;
		case ANI_OBJECT_LEVEL:  n = me.pObjectHead;  break;
		case ANI_ROOF_LEVEL:    n = me.pRoofHead;    break;
		case ANI_ONROOF_LEVEL:  n = me.pOnRoofHead;  break;
		case ANI_TOPMOST_LEVEL: n = me.pTopmostHead; break;
		default: throw std::logic_error("Invalid level ID");
	}

	for (; n; n = n->pNext)
	{
		if (!(n->uiFlags & LEVELNODE_CACHEDANITILE)) continue;
		ANITILE* const a = n->pAniTile;
		if (a->uiFlags & uiFlags) return a;
	}

	return 0;
}


void HideAniTile( ANITILE *pAniTile, BOOLEAN fHide )
{
	if ( fHide )
	{
		pAniTile->pLevelNode->uiFlags |= LEVELNODE_HIDDEN;
	}
	else
	{
		pAniTile->pLevelNode->uiFlags &= (~LEVELNODE_HIDDEN );
	}
}
