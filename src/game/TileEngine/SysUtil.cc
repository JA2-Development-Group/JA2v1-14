#include "Local.h"
#include "Logger.h"
#include "RenderWorld.h"
#include "Video.h"
#include "SysUtil.h"
#include "VSurface.h"
#include "UILayout.h"

#include <algorithm>
#include <exception>
#include <memory>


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
	// Stage 9: larger than the screen, for the zoom out.
	guiWORLDBUFFER     = AddVideoSurface(SCREEN_WIDTH * WORLD_LAYER_MAX_SCALE, SCREEN_HEIGHT * WORLD_LAYER_MAX_SCALE, PIXEL_DEPTH);
	guiWORLDSAVEBUFFER = AddVideoSurface(SCREEN_WIDTH * WORLD_LAYER_MAX_SCALE, SCREEN_HEIGHT * WORLD_LAYER_MAX_SCALE, PIXEL_DEPTH);
}


bool FitWorldBuffers(INT32 w, INT32 h)
{
	if (!guiWORLDBUFFER) return false;
	w = std::max<INT32>(w, SCREEN_WIDTH  * WORLD_LAYER_MAX_SCALE);
	h = std::max<INT32>(h, SCREEN_HEIGHT * WORLD_LAYER_MAX_SCALE);
	if (guiWORLDBUFFER->Width() == w && guiWORLDBUFFER->Height() == h) return true;

	try
	{
		std::unique_ptr<SGPVSurface> world{ AddVideoSurface(w, h, PIXEL_DEPTH) };
		std::unique_ptr<SGPVSurface> save{  AddVideoSurface(w, h, PIXEL_DEPTH) };
		ResizeWorldZBuffer(*world);
		DeleteVideoSurface(guiWORLDBUFFER);
		DeleteVideoSurface(guiWORLDSAVEBUFFER);
		guiWORLDBUFFER     = world.release();
		guiWORLDSAVEBUFFER = save.release();
		return true;
	}
	catch (std::exception const& e)
	{
		SLOGE("no world buffers of {}x{}: {}", w, h, e.what());
		return false;
	}
}
