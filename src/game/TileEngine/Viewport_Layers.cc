#include "Viewport_Layers.h"
#include "MouseSystem.h"
#include "Input.h"

#include "ContentManager.h"
#include "GameInstance.h"
#include "GamePolicy.h"
#include "JAScreens.h"
#include "Map_Information.h"
#include "Overhead_Map.h"
#include "ScreenIDs.h"
#include "Sys_Globals.h"
#include "GameMode.h"
#include "HImage.h"
#include "RenderWorld.h"
#include "Shading.h"
#include "Render_Dirty.h"
#include "SysUtil.h"
#include "UILayout.h"
#include "Video.h"
#include "VObject.h"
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


static bool g_key_mode = false;

bool WorldKeyMode()
{
	return g_key_mode;
}


// The keys of `ui` (the world's zone) replaced by the world in `world`.
static void Flatten(SGPVSurface* const ui, SGPVSurface* const world)
{
	SGPVSurface::Lock lui(ui);
	SGPVSurface::Lock lworld(world);
	UINT32 const uiPitch    = lui.Pitch() / 2;
	UINT32 const worldPitch = lworld.Pitch() / 2;
	for (INT32 y = gsVIEWPORT_WINDOW_START_Y; y < SCREEN_HEIGHT; ++y)
	{
		UINT16*       u = lui.Buffer<UINT16>() + y * uiPitch;
		UINT16 const* w = lworld.Buffer<UINT16>() + y * worldPitch;
		for (INT32 x = 0; x != SCREEN_WIDTH; ++x)
		{
			switch (u[x])
			{
				case UI_KEY_CLEAR:     u[x] = w[x];                 break;
				case UI_KEY_SHADE:     u[x] = ShadeTable[w[x]];     break;
				case UI_KEY_SHADE_LOW: u[x] = IntensityTable[w[x]]; break;
				default: break;
			}
		}
	}
}


void UpdateViewportLayers()
{
	bool const want = ViewportLayersActive() && WorldLayerOn();
	if (want == g_key_mode) return;
	g_key_mode = want;
	if (want)
	{
		// The flat picture is replaced by the next full render.
		SetRenderFlags(RENDER_FLAG_FULL);
	}
	else
	{
		Flatten(FRAME_BUFFER,  guiWORLDBUFFER);
		Flatten(guiSAVEBUFFER, guiWORLDSAVEBUFFER);
		InvalidateScreen();
	}
}


void WorldLayerClearFrame()
{
	if (!g_key_mode) return;
	ColorFillVideoSurfaceArea(FRAME_BUFFER, 0, gsVIEWPORT_WINDOW_START_Y, SCREEN_WIDTH, gsVIEWPORT_WINDOW_END_Y, UI_KEY_CLEAR);
	WorldDrawPause const ui;
	InvalidateRegionEx(0, gsVIEWPORT_WINDOW_START_Y, SCREEN_WIDTH, gsVIEWPORT_WINDOW_END_Y);
}


void WorldLayerUpdateUiSave()
{
	if (!WorldLayerOn()) return;
	if (g_key_mode)
	{
		ColorFillVideoSurfaceArea(guiSAVEBUFFER, 0, gsVIEWPORT_WINDOW_START_Y, SCREEN_WIDTH, gsVIEWPORT_WINDOW_END_Y, UI_KEY_CLEAR);
	}
	else
	{
		BlitBufferToBuffer(guiWORLDSAVEBUFFER, guiSAVEBUFFER, 0, gsVIEWPORT_WINDOW_START_Y,
			SCREEN_WIDTH, gsVIEWPORT_WINDOW_END_Y - gsVIEWPORT_WINDOW_START_Y);
	}
}


static void ProvideViewportLayers(VideoLayers& layers)
{
	UpdateViewportLayers();
	layers.active        = ViewportLayersActive();
	layers.transparentUi = g_key_mode;
	layers.world         = g_key_mode ? &guiWORLDBUFFER->GetSDLSurface() : nullptr;
	layers.worldShrink   = WorldLayerShrink();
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
	return WorldLayerOn() ? guiWORLDSAVEBUFFER : guiSAVEBUFFER;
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
	right  = std::min(right,  INT32(WorldLayerRight()));
	bottom = std::min(bottom, INT32(WorldLayerBottom()));
	if (left >= right || top >= bottom) return;

	if (g_changed.size() >= (WorldLayerShrink() == 1 ? 256 : 1024))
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
	if (g_key_mode)
	{
		// The world shows through the UI: the world texture is told
		if (g_changed_all)
		{
			VideoWorldChanged(0, gsVIEWPORT_WINDOW_START_Y, WorldLayerRight(), WorldLayerBottom());
		}
		else
		{
			for (SGPRect const& r : g_changed) VideoWorldChanged(r.iLeft, r.iTop, r.iRight, r.iBottom);
		}
	}
	else if (WorldLayerOn())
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


WorldOverlayScope::WorldOverlayScope() : frame_(nullptr), on_(g_key_mode)
{
	if (!on_) return;
	WorldDrawBegin();
	frame_       = FRAME_BUFFER;
	FRAME_BUFFER = guiWORLDBUFFER;
}


WorldOverlayScope::~WorldOverlayScope()
{
	if (!on_) return;
	FRAME_BUFFER = frame_;
	WorldDrawEnd();
}


static UINT16 g_world_w = 0; // 0: the screen's
static UINT16 g_world_h = 0;
static UINT8  g_world_shrink = 1;

void SetWorldLayerExtent(UINT16 const w, UINT16 const h, UINT8 const shrink)
{
	g_world_w      = w;
	g_world_h      = h;
	g_world_shrink = shrink;
}


UINT8 WorldLayerShrink()
{
	return g_key_mode && g_world_w ? g_world_shrink : 1;
}


INT16 WorldLayerRight()
{
	return g_key_mode && g_world_w ? INT16(g_world_w) : INT16(SCREEN_WIDTH);
}


INT16 WorldLayerBottom()
{
	if (!g_key_mode) return gsVIEWPORT_WINDOW_END_Y;
	return g_world_h ? INT16(g_world_h) : INT16(SCREEN_HEIGHT);
}


INT16 WorldRenderBottom()
{
	if (!g_key_mode) return gsVIEWPORT_END_Y;
	return g_world_h ? INT16(g_world_h) : INT16(SCREEN_HEIGHT);
}


INT16 ViewportRegionBottom(INT16 const bottom)
{
	return WorldLayerOn() ? INT16(SCREEN_HEIGHT) : bottom;
}


INT8 ViewportRegionPriority()
{
	return WorldLayerOn() ? MSYS_PRIORITY_NORMAL - 1 : MSYS_PRIORITY_NORMAL;
}


UINT16 UiEmptyColour()
{
	return WorldLayerOn() ? UI_KEY_CLEAR : 0;
}


static int g_ui_overlays = 0;

UiOverlayScope::UiOverlayScope()  { ++g_ui_overlays; }
UiOverlayScope::~UiOverlayScope() { --g_ui_overlays; }


SGPPoint OverlayToUi(INT16 const x, INT16 const y)
{
	if (g_ui_overlays > 0 && g_key_mode) return VideoZoomFrameToScreen(x, y);
	return SGPPoint{ UINT16(x), UINT16(y) };
}


SGPPoint UiMousePos()
{
	if (g_key_mode) return GetPhysicalMousePos();
	return SGPPoint{ gusMouseXPos, gusMouseYPos };
}


SGPPoint WorldToUiPos(INT16 const x, INT16 const y)
{
	if (g_key_mode) return VideoZoomFrameToScreen(x, y);
	return SGPPoint{ UINT16(x), UINT16(y) };
}


void InitViewportLayers()
{
	VideoSetLayerProvider(ProvideViewportLayers);
	VideoSetInvalidateListener(OnInvalidate);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(Viewport_Layers, UiPixel)
{
	// Opaque, every channel expanded to 8 bits
	EXPECT_EQ(VideoUiPixel(0xF800, false), 0xFFFF0000u);
	EXPECT_EQ(VideoUiPixel(0x07E0, false), 0xFF00FF00u);
	EXPECT_EQ(VideoUiPixel(0x001F, false), 0xFF0000FFu);
	EXPECT_EQ(VideoUiPixel(0xFFFF, false), 0xFFFFFFFFu);
	EXPECT_EQ(VideoUiPixel(0x0000, false), 0xFF000000u);

	// The key: transparent only when keyed
	EXPECT_EQ(VideoUiPixel(UI_KEY_CLEAR, true), 0u);
	EXPECT_EQ(VideoUiPixel(UI_KEY_CLEAR, false), 0xFF080408u);

	// Black and the black substitute stay opaque
	EXPECT_EQ(VideoUiPixel(0x0000, true), 0xFF000000u);
	EXPECT_EQ(VideoUiPixel(BLACK_SUBSTITUTE, true), 0xFF000008u);
}

TEST(Viewport_Layers, UiShadeKeys)
{
	BuildShadeTable();
	BuildIntensityTable();

	// The shadows over the world are translucent black, of the tables' strength
	EXPECT_EQ(VideoUiPixel(UI_KEY_SHADE,     true), 133u << 24);
	EXPECT_EQ(VideoUiPixel(UI_KEY_SHADE_LOW, true),  51u << 24);

	EXPECT_EQ(ShadeTable[UI_KEY_CLEAR],         UI_KEY_SHADE);
	EXPECT_EQ(ShadeTable[UI_KEY_SHADE],         UI_KEY_SHADE);
	EXPECT_EQ(ShadeTable[UI_KEY_SHADE_LOW],     UI_KEY_SHADE);
	EXPECT_EQ(IntensityTable[UI_KEY_CLEAR],     UI_KEY_SHADE_LOW);
	EXPECT_EQ(IntensityTable[UI_KEY_SHADE_LOW], UI_KEY_SHADE_LOW);
	EXPECT_EQ(IntensityTable[UI_KEY_SHADE],     UI_KEY_SHADE);

	// No real colour shades into a key
	for (UINT32 i = 0; i != 65536; ++i)
	{
		if (IsUiKey(UINT16(i))) continue;
		ASSERT_FALSE(IsUiKey(ShadeTable[i])) << i;
		ASSERT_FALSE(IsUiKey(IntensityTable[i])) << i;
	}
}

TEST(Viewport_Layers, NoColourIsAKey)
{
	EXPECT_EQ(AvoidUiKeys(UI_KEY_CLEAR),     UI_KEY_SUBSTITUTE);
	EXPECT_EQ(AvoidUiKeys(UI_KEY_SHADE),     UI_KEY_SUBSTITUTE);
	EXPECT_EQ(AvoidUiKeys(UI_KEY_SHADE_LOW), UI_KEY_SUBSTITUTE);
	EXPECT_EQ(AvoidUiKeys(0x1234),           0x1234);
	EXPECT_FALSE(IsUiKey(UI_KEY_SUBSTITUTE));

	// every dark colour, where the keys are
	for (UINT32 r = 0; r != 64; ++r)
	{
		for (UINT32 g = 0; g != 64; ++g)
		{
			for (UINT32 b = 0; b != 64; ++b)
			{
				ASSERT_FALSE(IsUiKey(Get16BPPColor(FROMRGB(r, g, b)))) << r << "," << g << "," << b;
			}
		}
	}
}

TEST(Viewport_Layers, ConvertUiRect)
{
	UINT32 table[65536];
	for (UINT32 i = 0; i != 65536; ++i) table[i] = VideoUiPixel(UINT16(i), true);

	// a 3x2 rectangle out of a 4 pixel wide source, into a 5 pixel wide target
	UINT16 const src[2][4] = {
		{ 0xF800, UI_KEY_CLEAR, 0x07E0, 0x1234 },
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
