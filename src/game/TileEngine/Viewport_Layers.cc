#include "Viewport_Layers.h"

#include "ContentManager.h"
#include "GameInstance.h"
#include "GamePolicy.h"
#include "JAScreens.h"
#include "Map_Information.h"
#include "Overhead_Map.h"
#include "ScreenIDs.h"
#include "Sys_Globals.h"
#include "GameMode.h"
#include "Render_Dirty.h"
#include "SysUtil.h"
#include "UILayout.h"
#include "Video.h"
#include "VSurface.h"

#include <algorithm>
#include <vector>


bool ViewportLayersActive()
{
	return GCM->getGamePolicy()->viewport_layers &&
		guiCurrentScreen == GAME_SCREEN &&
		gfWorldLoaded &&
		!gfEditMode &&
		!InOverheadMap();
}


static void ProvideViewportLayers(VideoLayers& layers)
{
	layers.active        = ViewportLayersActive();
	layers.transparentUi = false; // stage 3
}


bool WorldLayerOn()
{
	return guiWORLDBUFFER &&
		GCM->getGamePolicy()->viewport_layers &&
		!GameMode::getInstance()->isEditorMode();
}


SGPVSurface* WorldTarget()
{
	return WorldLayerOn() ? guiWORLDBUFFER : FRAME_BUFFER;
}


SGPVSurface* WorldSaveTarget()
{
	return guiSAVEBUFFER;
}


// The parts of the world changed since the last copy into the frame.
static int                  g_draw_depth  = 0;
static int                  g_pause_depth = 0;
static std::vector<SGPRect> g_changed;
static bool                 g_changed_all = false; // too many: the whole zone

bool WorldDrawing()
{
	return g_draw_depth > 0 && g_pause_depth == 0 && WorldLayerOn();
}


void WorldDrawAddRect(INT32 left, INT32 top, INT32 right, INT32 bottom)
{
	if (!WorldLayerOn()) return;

	// The world's zone of the frame, as the world's own drawing is clipped
	left   = std::max(left,   INT32(0));
	top    = std::max(top,    INT32(gsVIEWPORT_WINDOW_START_Y));
	right  = std::min(right,  INT32(SCREEN_WIDTH));
	bottom = std::min(bottom, INT32(gsVIEWPORT_WINDOW_END_Y));
	if (left >= right || top >= bottom) return;

	if (g_changed.size() >= 256)
	{
		g_changed_all = true;
		return;
	}
	g_changed.push_back(SGPRect{ UINT16(left), UINT16(top), UINT16(right), UINT16(bottom) });
}


static void OnInvalidate(INT32 const left, INT32 const top, INT32 const right, INT32 const bottom)
{
	if (WorldDrawing()) WorldDrawAddRect(left, top, right, bottom);
}


void WorldDrawFlush()
{
	if (WorldLayerOn())
	{
		if (g_changed_all)
		{
			BlitBufferToBuffer(guiWORLDBUFFER, FRAME_BUFFER, 0, gsVIEWPORT_WINDOW_START_Y,
				SCREEN_WIDTH, gsVIEWPORT_WINDOW_END_Y - gsVIEWPORT_WINDOW_START_Y);
		}
		else
		{
			for (SGPRect const& r : g_changed)
			{
				BlitBufferToBuffer(guiWORLDBUFFER, FRAME_BUFFER, r.iLeft, r.iTop, r.iRight - r.iLeft, r.iBottom - r.iTop);
			}
		}
	}
	g_changed.clear();
	g_changed_all = false;
}


void WorldDrawBegin()
{
	++g_draw_depth;
}


void WorldDrawEnd()
{
	if (--g_draw_depth == 0) WorldDrawFlush();
}


WorldDrawPause::WorldDrawPause()
{
	++g_pause_depth;
}


WorldDrawPause::~WorldDrawPause()
{
	--g_pause_depth;
}


void InitViewportLayers()
{
	VideoSetLayerProvider(ProvideViewportLayers);
	VideoSetInvalidateListener(OnInvalidate);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"
#include "HImage.h"

TEST(Viewport_Layers, UiPixel)
{
	// Opaque, every channel expanded to 8 bits
	EXPECT_EQ(VideoUiPixel(0xF800, false), 0xFFFF0000u);
	EXPECT_EQ(VideoUiPixel(0x07E0, false), 0xFF00FF00u);
	EXPECT_EQ(VideoUiPixel(0x001F, false), 0xFF0000FFu);
	EXPECT_EQ(VideoUiPixel(0xFFFF, false), 0xFFFFFFFFu);
	EXPECT_EQ(VideoUiPixel(0x0000, false), 0xFF000000u);

	// The key: transparent only when keyed
	EXPECT_EQ(VideoUiPixel(VIDEO_UI_KEY_CLEAR, true), 0u);
	EXPECT_EQ(VideoUiPixel(VIDEO_UI_KEY_CLEAR, false), 0xFF080408u);

	// Black and the black substitute stay opaque
	EXPECT_EQ(VideoUiPixel(0x0000, true), 0xFF000000u);
	EXPECT_EQ(VideoUiPixel(BLACK_SUBSTITUTE, true), 0xFF000008u);
}

TEST(Viewport_Layers, ConvertUiRect)
{
	UINT32 table[65536];
	for (UINT32 i = 0; i != 65536; ++i) table[i] = VideoUiPixel(UINT16(i), true);

	// a 3x2 rectangle out of a 4 pixel wide source, into a 5 pixel wide target
	UINT16 const src[2][4] = {
		{ 0xF800, VIDEO_UI_KEY_CLEAR, 0x07E0, 0x1234 },
		{ 0x001F, 0xFFFF,             0x0000, 0x1234 }
	};
	UINT32 dst[2][5] = {};
	VideoConvertUiRect(&src[0][0], sizeof(src[0]), &dst[0][0], sizeof(dst[0]), 3, 2, table);

	EXPECT_EQ(dst[0][0], 0xFFFF0000u);
	EXPECT_EQ(dst[0][1], 0u);
	EXPECT_EQ(dst[0][2], 0xFF00FF00u);
	EXPECT_EQ(dst[0][3], 0u); // untouched
	EXPECT_EQ(dst[1][0], 0xFF0000FFu);
	EXPECT_EQ(dst[1][1], 0xFFFFFFFFu);
	EXPECT_EQ(dst[1][2], 0xFF000000u);
	EXPECT_EQ(dst[1][3], 0u);
}

#endif
