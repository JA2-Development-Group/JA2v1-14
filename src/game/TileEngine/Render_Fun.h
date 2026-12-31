#ifndef __RENDER_FUN_H
#define __RENDER_FUN_H

#include "JA2Types.h"
#include "WorldDef.h"
#include <optional>

#define NO_ROOM		0
#define MAX_ROOMS	250


extern UINT8 gubWorldRoomHidden[MAX_ROOMS];
extern UINT8 gubWorldRoomInfo[WORLD_MAX];

std::optional<GridNo> GridNoFromRowColumn(int row, int column);

void InitRoomDatabase(void);

void RemoveRoomRoof( GridNo sGridNo, UINT8 bRoomNum, SOLDIERTYPE *pSoldier );

UINT8 GetRoom(GridNo gridno);
BOOLEAN InAHiddenRoom( GridNo sGridNo, UINT8 *pubRoomNo );

void SetGridNoRevealedFlag( GridNo sGridNo );

void ExamineGridNoForSlantRoofExtraGraphic(GridNo);

void SetRecalculateWireFrameFlagRadius(GridNo pos, INT16 sRadius);

#endif
