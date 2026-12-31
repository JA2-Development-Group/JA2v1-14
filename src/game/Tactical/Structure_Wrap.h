#ifndef STRUCURE_WRAP_H
#define STRUCURE_WRAP_H

#include "JA2Types.h"


BOOLEAN	IsJumpableWindowPresentAtGridNo( INT32 sGridNo, INT8 direction2);
BOOLEAN	IsJumpableFencePresentAtGridno( GridNo sGridNo );

BOOLEAN IsDoorVisibleAtGridNo( GridNo sGridNo );

BOOLEAN	WallExistsOfTopLeftOrientation( GridNo sGridNo );

BOOLEAN	WallExistsOfTopRightOrientation( GridNo sGridNo );

BOOLEAN	WallOrClosedDoorExistsOfTopLeftOrientation( GridNo sGridNo );

BOOLEAN	WallOrClosedDoorExistsOfTopRightOrientation( GridNo sGridNo );

BOOLEAN OpenRightOrientedDoorWithDoorOnRightOfEdgeExists( GridNo sGridNo );
BOOLEAN OpenLeftOrientedDoorWithDoorOnLeftOfEdgeExists( GridNo sGridNo );

STRUCTURE* GetWallStructOfSameOrientationAtGridno(GridNo, INT8 orientation);

BOOLEAN CutWireFence( GridNo sGridNo );
BOOLEAN IsCuttableWireFenceAtGridNo( GridNo sGridNo );

UINT8 IsRepairableStructAtGridNo(GridNo sGridNo, SOLDIERTYPE** tgt);
SOLDIERTYPE* GetRefuelableStructAtGridNo(GridNo sGridNo);


BOOLEAN	IsRoofPresentAtGridno( GridNo sGridNo );

GridNo FindDoorAtGridNoOrAdjacent( GridNo sGridNo );

BOOLEAN IsCorpseAtGridNo( GridNo sGridNo, UINT8 ubLevel );

BOOLEAN SetOpenableStructureToClosed( GridNo sGridNo, UINT8 ubLevel );

#endif
