#ifndef __SYSTEM_UTILS
#define __SYSTEM_UTILS

#include "Types.h"


extern SGPVSurface* guiSAVEBUFFER;
extern SGPVSurface* guiEXTRABUFFER;
// The world layer (docs/viewport-upgrade-plan.md): the tactical world is
// drawn here instead of FRAME_BUFFER while it is on, see WorldTarget().
extern SGPVSurface* guiWORLDBUFFER;
// The world's saved background (stage 3), see WorldSaveTarget().
extern SGPVSurface* guiWORLDSAVEBUFFER;

void InitializeGameVideoObjects(void);

// Makes the world's buffers large enough for a world of w x h pixels (the zoom
// out on an enlarged map), or as small as they are usually again for a smaller
// one. What is in them is lost then. False: no memory, they stay as they are.
bool FitWorldBuffers(INT32 w, INT32 h);

#endif
