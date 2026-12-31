#ifndef __PHYSICS_H
#define __PHYSICS_H

#include "Item_Types.h"
#include "JA2Types.h"
#include "Phys_Math.h"
#include "WorldDef.h"
#include <vector>


extern UINT32 guiNumObjectSlots;

struct REAL_OBJECT
{
	BOOLEAN      fAllocated;
	BOOLEAN      fAlive;
	BOOLEAN      fApplyFriction;
	BOOLEAN      fVisible;
	BOOLEAN      fInWater;
	BOOLEAN      fTestObject;
	BOOLEAN      fTestEndedWithCollision;
	BOOLEAN      fTestPositionNotSet;

	float        TestZTarget;
	float        AppliedMu;

	vector_3     Position;
	vector_3     TestTargetPosition;
	vector_3     OldPosition;
	vector_3     Velocity;
	vector_3     OldVelocity;
	vector_3     InitialForce;
	vector_3     Force;
	vector_3     CollisionNormal;
	vector_3     CollisionVelocity;
	float        CollisionElasticity;

	GridNo        sGridNo;
	LEVELNODE    *pNode;
	LEVELNODE    *pShadow;

	INT16        sConsecutiveCollisions;
	INT16        sConsecutiveZeroVelocityCollisions;
	INT32        iOldCollisionCode;

	FLOAT        dLifeLength;
	FLOAT        dLifeSpan;
	OBJECTTYPE   Obj;
	SOLDIERTYPE* owner;
	GridNo        sFirstGridNo;
	BOOLEAN      fFirstTimeMoved;
	UINT8        ubActionCode;
	SOLDIERTYPE* target;
	BOOLEAN      fDropItem;
	UINT32       uiNumTilesMoved;
	BOOLEAN      fCatchGood;
	BOOLEAN      fAttemptedCatch;
	BOOLEAN      fCatchAnimOn;
	BOOLEAN      fCatchCheckDone;
	BOOLEAN      fEndedWithCollisionPositionSet;
	vector_3     EndedWithCollisionPosition;
	BOOLEAN      fHaveHitGround;
	BOOLEAN      fPotentialForDebug;
	GridNo        sLevelNodeGridNo;
	UINT32       uiSoundID;
	UINT8        ubLastTargetTakenDamage;
};


// OBJECT LIST STUFF
// A thrown or launched object (not a trajectory test) is on its way; of this
// owner only, or of anybody when owner is NULL
bool ObjectInFlight(SOLDIERTYPE const* owner);

REAL_OBJECT* CreatePhysicalObject(const OBJECTTYPE* pGameObj, float dLifeLength, float xPos, float yPos, float zPos, float xForce, float yForce, float zForce, SOLDIERTYPE* owner, UINT8 ubActionCode, SOLDIERTYPE* target);
void RemoveAllPhysicsObjects(void);


BOOLEAN CalculateLaunchItemChanceToGetThrough(const SOLDIERTYPE* pSoldier, const OBJECTTYPE* pItem, GridNo sGridNo, UINT8 ubLevel, INT16 sEndZ, GridNo* psFinalGridNo, BOOLEAN fArmed, INT8* pbLevel, BOOLEAN fFromUI);

void CalculateLaunchItemParamsForThrow(SOLDIERTYPE* pSoldier, GridNo sGridNo, UINT8 ubLevel, INT16 sZPos, OBJECTTYPE* pItem, INT8 bMissBy, UINT8 ubActionCode, SOLDIERTYPE* target);


// A howitzer's shell on its arc (docs/m109a6-paladin-indirect-fire-plan.md).
// The force that throws an object this far (world units) from one height to another
// (height units), slope: units up for each unit forward, both of the same length
double ForceForArc(double range, double start_z, double end_z, double slope);
// Where it will come down on its way to the target; false when something stops it
// more than a tile away
bool TankArcLanding(SOLDIERTYPE const&, GridNo target, INT8 level, GridNo& landing, INT8& landing_level);
// How far a missed shot of a howitzer may come down from its target, in tiles:
// game.json "howitzer_scatter" percent of the distance within its limits, the more
// the worse the miss
int HowitzerScatter(double distance, INT32 missed_by);
// The tiles from closest to farthest tiles off the target, on the map
std::vector<GridNo> TilesRound(GridNo target, int closest, int farthest);
// The shot, with the gun as it stands; missed_by > 0: it goes astray
void FireTankArc(SOLDIERTYPE&, GridNo target, INT8 level, OBJECTTYPE const& shell, INT32 missed_by);


// SIMULATE WORLD
void SimulateWorld(void);


void SavePhysicsTableToSaveGameFile(HWFILE);
void LoadPhysicsTableFromSavedGameFile(HWFILE);

#endif
