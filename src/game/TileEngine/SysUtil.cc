#include "Local.h"
#include "SysUtil.h"
#include "VSurface.h"
#include "UILayout.h"


SGPVSurface* guiSAVEBUFFER;
SGPVSurface* guiEXTRABUFFER;
SGPVSurface* guiWORLDBUFFER;
SGPVSurface* guiWORLDSAVEBUFFER;


void InitializeGameVideoObjects()
{
	guiSAVEBUFFER  = AddVideoSurface(SCREEN_WIDTH, SCREEN_HEIGHT, PIXEL_DEPTH);
	guiEXTRABUFFER = AddVideoSurface(SCREEN_WIDTH, SCREEN_HEIGHT, PIXEL_DEPTH);
	// Stage 2: the size and the coordinates of the frame (the world zone is
	// copied 1:1 into the frame); its own size comes with the zoom (stage 5).
	guiWORLDBUFFER     = AddVideoSurface(SCREEN_WIDTH, SCREEN_HEIGHT, PIXEL_DEPTH);
	guiWORLDSAVEBUFFER = AddVideoSurface(SCREEN_WIDTH, SCREEN_HEIGHT, PIXEL_DEPTH);
}
