#ifndef __SYSTEM_UTILS
#define __SYSTEM_UTILS

#include "Types.h"


extern SGPVSurface* guiSAVEBUFFER;
extern SGPVSurface* guiEXTRABUFFER;
// The world layer (docs/viewport-upgrade-plan.md): the tactical world is
// drawn here instead of FRAME_BUFFER while it is on, see WorldTarget().
extern SGPVSurface* guiWORLDBUFFER;

void InitializeGameVideoObjects(void);

#endif
