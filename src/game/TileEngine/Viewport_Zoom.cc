#include "Viewport_Zoom.h"
#include "Viewport_Layers.h"

#include "Dialogue_Control.h"
#include "Game_Clock.h"
#include "Input.h"
#include "Interface.h"
#include "Interface_Dialogue.h"
#include "Interface_Items.h"
#include "Isometric_Utils.h"
#include "JAScreens.h"
#include "Map_Information.h"
#include "Message.h"
#include "Overhead_Map.h"
#include "RenderWorld.h"
#include "ScreenIDs.h"
#include "Strategic_Exit_GUI.h"
#include "Sys_Globals.h"
#include "SysUtil.h"
#include "Tactical_Placement_GUI.h"
#include "Timer.h"
#include "UILayout.h"
#include "Video.h"
#include "World_Size.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>


// In percent; ZOOM_100 is no zoom. Below it the zoom out (stage 9 of
// docs/viewport-upgrade-plan.md): only with the world as its own layer. Those
// below ZOOM_50 are for enlarged maps (docs/variable-map-size-plan.md); the last
// one, ZOOM_WHOLE, shows the whole map, whatever its size (ZoomPercent()).
static struct { double percent; char const* name; } const g_zoom_levels[] =
{
	{ 0,           ""        },
	{ 100.0 / 7.0, "14.29%"  },
	{ 100.0 / 6.0, "16.67%"  },
	{ 20,          "20%"     },
	{ 25,          "25%"     },
	{ 100.0 / 3.0, "33.33%"  },
	{ 40,          "40%"     },
	{ 50,          "50%"     },
	{ 200.0 / 3.0, "66.67%"  },
	{ 75,          "75%"     },
	{ 85,          "85%"     },
	{ 100,         "100%"    },
	{ 110,         "110%"    },
	{ 125,         "125%"    },
	{ 400.0 / 3.0, "133.33%" },
	{ 150,         "150%"    },
	{ 160,         "160%"    },
	{ 175,         "175%"    },
	{ 200,         "200%"    },
	{ 225,         "225%"    },
	{ 250,         "250%"    },
	{ 300,         "300%"    }
};

// Wheel steps closer to each other than this are ignored (ms).
#define ZOOM_STEP_DELAY 90

static UINT8 const ZOOM_WHOLE = 0;
static UINT8 const ZOOM_50    = 7;
static UINT8 const ZOOM_100   = 11;
static UINT8  g_zoom_level = ZOOM_100;
// The zoom out applied to the world: its size is the screen's times this,
// and the tactical map center (in world coordinates) moves with it; the
// center without the zoom out is kept here meanwhile.
static double g_out_applied = 1;
static INT16  g_base_center_x = 0;
static INT16  g_base_center_y = 0;
// Wanted crop center, in frame coordinates; negative: the tactical map
// center. The crop is moved inside the zone when it does not fit there
// (e.g. while the inventory panel is open), without changing this.
static double g_zoom_center_x = -1;
static double g_zoom_center_y = -1;
static UINT32 g_zoom_last_step_time = 0;


ViewportZoomGeometry ComputeViewportZoomGeometry(double const percent, UINT16 const screenWidth,
	UINT16 const zoneTop, UINT16 const zoneBottom, double const centerX, double const centerY)
{
	ViewportZoomGeometry g;
	UINT16 const zoneHeight = zoneBottom > zoneTop ? zoneBottom - zoneTop : 1;
	g.zone = { 0, zoneTop, screenWidth, zoneHeight };

	UINT16 const w = std::max(1, (int)std::lround(screenWidth * 100.0 / percent));
	UINT16 const h = std::max(1, (int)std::lround(zoneHeight  * 100.0 / percent));
	int const x = (int)std::lround(centerX - w / 2.0);
	int const y = (int)std::lround(centerY - h / 2.0);
	g.crop = {
		(UINT16)std::clamp(x, 0, screenWidth - w),
		(UINT16)std::clamp(y, (int)zoneTop, zoneTop + zoneHeight - h),
		w, h
	};
	return g;
}


void ViewportZoomReset()
{
	if (g_out_applied != 1)
	{
		// the center without the zoom out right away (a new map is set up now)
		g_ui.m_tacticalMapCenterX = g_base_center_x;
		g_ui.m_tacticalMapCenterY = g_base_center_y;
		SetWorldLayerExtent(0, 0);
		g_out_applied = 1;
	}
	g_zoom_level    = ZOOM_100;
	g_zoom_center_x = -1;
	g_zoom_center_y = -1;
}


static INT16 BaseCenterX() { return g_out_applied == 1 ? g_ui.m_tacticalMapCenterX : g_base_center_x; }
static INT16 BaseCenterY() { return g_out_applied == 1 ? g_ui.m_tacticalMapCenterY : g_base_center_y; }


double WholeMapZoomOut(INT32 const mapWidth, INT32 const mapHeight, INT32 const viewWidth, INT32 const viewHeight)
{
	return std::max(double(mapWidth) / viewWidth, double(mapHeight) / viewHeight);
}


bool ZoomOutIsUseful(double const f, double const whole, double const fits)
{
	return f <= fits && f * 1.08 < whole;
}


// The loaded map as far as it can be seen, in world pixels
static INT32 SeenMapLeft()   { return gsLeftX   + SCROLL_LEFT_PADDING;  }
static INT32 SeenMapTop()    { return gsTopY    + SCROLL_TOP_PADDING;   }
static INT32 SeenMapWidth()  { return gsRightX  + SCROLL_RIGHT_PADDING  - SeenMapLeft(); }
static INT32 SeenMapHeight() { return gsBottomY + SCROLL_BOTTOM_PADDING - SeenMapTop();  }


// The part of the screen for the whole map: above the team panel, which may be
// higher than the one the tactical map center is for.
static INT32 WholeMapViewHeight() { return std::min<INT32>(2 * BaseCenterY(), TEAM_PANEL_Y); }


INT16 ViewportZoomMapRaise()
{
	if (g_zoom_level != ZOOM_WHOLE || g_out_applied <= 1) return 0;
	return INT16(std::lround((BaseCenterY() - WholeMapViewHeight() / 2.0) * g_out_applied));
}


// A level's percent; that of the whole map goes by the loaded map and the part
// of the screen above the panel. (The view goes from tile to tile: a little more
// than the map, so that nothing of it is ever cut off.)
static double ZoomPercent(UINT8 const level)
{
	INT32 const more = 2 * WORLD_TILE_X;
	return level != ZOOM_WHOLE ? g_zoom_levels[level].percent :
		100 / WholeMapZoomOut(SeenMapWidth() + more, SeenMapHeight() + more, SCREEN_WIDTH, WholeMapViewHeight());
}


double ViewportZoomPercent()
{
	return ZoomPercent(g_zoom_level);
}


// Things drawn 1:1 over the viewport that the zoom would cut or move away
// from what they belong to: back to 100% while they are open.
static bool ZoomSuppressed()
{
	// the tactical placement's 1:1 view zooms like the game
	if (!gfEditMode && gfTacticalPlacementGUIActive && TacticalPlacementFullView()) return false;

	return
		gfEditMode                   ||
		InOverheadMap()              ||
		gfTacticalPlacementGUIActive ||
		gfInTalkPanel                ||
		gfInSectorExitMenu           ||
		InItemDescriptionBox()       ||
		InItemStackPopup()           ||
		InKeyRingPopup();
}


// The tactical screen can be zoomed now (at whatever level).
static bool ZoomPossible()
{
	return guiCurrentScreen == GAME_SCREEN && gfWorldLoaded && !ZoomSuppressed();
}


bool ViewportZoomIsActive()
{
	return g_zoom_level > ZOOM_100 && ZoomPossible();
}


// The zoom out at `level` can be shown now: layers, no placement, and the
// map is not smaller than the world shown (its minimum zoom from its size).
static bool ZoomOutPossible(UINT8 const level)
{
	if (level >= ZOOM_100) return true;
	if (!WorldKeyMode() || !ZoomPossible() || gfTacticalPlacementGUIActive) return false;
	double const f    = 100.0 / ZoomPercent(level);
	double const fits = std::min(double(gsRightX - gsLeftX) / SCREEN_WIDTH, (gsBottomY - gsTopY) / (2.0 * BaseCenterY()));
	if (level >= ZOOM_50) return f <= fits;
	// the map as it is, not only its basement part
	if (g_world_size.map.IsClassic() || f <= 1) return false;
	return level == ZOOM_WHOLE || ZoomOutIsUseful(f, 100.0 / ZoomPercent(ZOOM_WHOLE), fits);
}


void ViewportZoomUpdateWorldExtent()
{
	double want = g_zoom_level < ZOOM_100 && ZoomOutPossible(g_zoom_level) ?
		100.0 / ZoomPercent(g_zoom_level) : 1;
	// The reduced picture the texture gets is a whole number of times smaller
	int const shrink = want > WORLD_LAYER_MAX_SCALE ? std::min(int(want), 5) : 1;
	int const width  = (int(std::ceil(SCREEN_WIDTH  * want)) + shrink - 1) / shrink * shrink;
	int const height = (int(std::ceil(SCREEN_HEIGHT * want)) + shrink - 1) / shrink * shrink;
	// Large buffers only as long as such a level is chosen (also while something
	// suppresses it: they are wanted again right after that)
	if ((g_zoom_level >= ZOOM_50 || want > 1) && !FitWorldBuffers(width, height))
	{
		g_zoom_level = ZOOM_100;
		want         = 1;
	}
	if (want == g_out_applied) return;

	if (g_out_applied == 1)
	{
		g_base_center_x = g_ui.m_tacticalMapCenterX;
		g_base_center_y = g_ui.m_tacticalMapCenterY;
	}
	g_out_applied = want;
	if (want == 1)
	{
		g_ui.m_tacticalMapCenterX = g_base_center_x;
		g_ui.m_tacticalMapCenterY = g_base_center_y;
		SetWorldLayerExtent(0, 0);
	}
	else
	{
		g_ui.m_tacticalMapCenterX = INT16(std::lround(g_base_center_x * want));
		g_ui.m_tacticalMapCenterY = INT16(std::lround(g_base_center_y * want));
		SetWorldLayerExtent(UINT16(width), UINT16(height), UINT8(shrink));
	}
	SetRenderFlags(RENDER_FLAG_FULL);
}


// The part of the screen showing the world: below the top message bar (when
// it is shown) and above the bottom panel.
static void GetZoomZone(UINT16& top, UINT16& bottom)
{
	top    = gsVIEWPORT_WINDOW_START_Y;
	bottom = gsVIEWPORT_WINDOW_END_Y;
	if (gsCurInterfacePanel == SM_PANEL) bottom = std::min(bottom, INV_INTERFACE_START_Y);
	// the world's layer behind the panels (docs/viewport-upgrade-plan.md, stage 6)
	if (WorldKeyMode()) bottom = SCREEN_HEIGHT;
	if (gfTacticalPlacementGUIActive && TacticalPlacementFullView())
	{
		// beside the placement panel
		top    = TacticalPlacementViewTop();
		bottom = TacticalPlacementViewBottom();
	}
}


static ViewportZoomGeometry ZoomGeometryAt(UINT8 const level)
{
	if (g_zoom_center_x < 0 || g_zoom_center_y < 0)
	{
		g_zoom_center_x = g_ui.m_tacticalMapCenterX;
		g_zoom_center_y = g_ui.m_tacticalMapCenterY;
	}
	UINT16 top;
	UINT16 bottom;
	GetZoomZone(top, bottom);
	return ComputeViewportZoomGeometry(ZoomPercent(level), SCREEN_WIDTH, top, bottom, g_zoom_center_x, g_zoom_center_y);
}


static ViewportZoomGeometry CurrentZoomGeometry()
{
	return ZoomGeometryAt(g_zoom_level);
}


static void SetZoomCenterFromCrop(SGPBox const& crop)
{
	g_zoom_center_x = crop.x + crop.w / 2.0;
	g_zoom_center_y = crop.y + crop.h / 2.0;
}


// Clips `box` to `zone`, false when nothing is left.
static bool ClipZoomBox(SGPBox& box, SGPBox const& zone)
{
	int const left   = std::max<int>(box.x, zone.x);
	int const top    = std::max<int>(box.y, zone.y);
	int const right  = std::min<int>(box.x + box.w, zone.x + zone.w);
	int const bottom = std::min<int>(box.y + box.h, zone.y + zone.h);
	if (right <= left || bottom <= top) return false;
	box = { (UINT16)left, (UINT16)top, (UINT16)(right - left), (UINT16)(bottom - top) };
	return true;
}


// The whole map on the screen, zoomed out to it
static SGPBox WholeMapBox()
{
	// the world's pixel in the top left corner, as RenderWorld.cc places it
	INT16 x;
	INT16 y;
	FromCellToScreenCoordinates(gsRenderCenterX, gsRenderCenterY, &x, &y);
	double const left = SeenMapLeft() - (x - g_ui.m_tacticalMapCenterX);
	double const top  = SeenMapTop()  - (y - 10 - g_ui.m_tacticalMapCenterY);
	double const sx   = double(SCREEN_WIDTH)  / WorldLayerRight();
	double const sy   = double(SCREEN_HEIGHT) / WorldLayerBottom();
	int const x1 = std::clamp<int>(std::lround(left * sx), 0, SCREEN_WIDTH  - 1);
	int const y1 = std::clamp<int>(std::lround(top  * sy), 0, SCREEN_HEIGHT - 1);
	int const x2 = std::clamp<int>(std::lround((left + SeenMapWidth())  * sx), x1 + 1, SCREEN_WIDTH);
	int const y2 = std::clamp<int>(std::lround((top  + SeenMapHeight()) * sy), y1 + 1, SCREEN_HEIGHT);
	return { UINT16(x1), UINT16(y1), UINT16(x2 - x1), UINT16(y2 - y1) };
}


static void ProvideViewportZoom(VideoZoom& zoom)
{
	if (g_out_applied > 1 && WorldKeyMode())
	{
		// zoomed out: the whole (larger) world onto the screen, the UI 1:1
		zoom.active  = true;
		zoom.src     = { 0, 0, (UINT16)WorldLayerRight(), (UINT16)WorldLayerBottom() };
		zoom.dst     = { 0, 0, (UINT16)SCREEN_WIDTH, (UINT16)SCREEN_HEIGHT };
		zoom.numKeep = 0;
		if (g_zoom_level == ZOOM_WHOLE) zoom.map = WholeMapBox();
		return;
	}
	if (!ViewportZoomIsActive()) return;

	ViewportZoomGeometry const g = CurrentZoomGeometry();
	zoom.active = true;
	zoom.src    = g.crop;
	zoom.dst    = g.zone;

	// Fixed-position HUD over the world stays 1:1, where it is: the message
	// log, the subtitle box, the "game paused" box.
	SGPBox boxes[VIDEO_ZOOM_MAX_KEEP];
	UINT8 n = GetTacticalMessageBoxes(boxes, VIDEO_ZOOM_MAX_KEEP - 2);
	if (GetTacticalTextBox(boxes[n])) ++n;
	if (GetPausedGameBox(boxes[n]))   ++n;
	// the tactical placement's panel beside the world (west / east entry)
	if (n < VIDEO_ZOOM_MAX_KEEP && TacticalPlacementPanelBox(boxes[n])) ++n;
	if (n < VIDEO_ZOOM_MAX_KEEP && TacticalPlacementMapBox(boxes[n]))   ++n; // its minimap

	zoom.numKeep = 0;
	for (UINT8 i = 0; i != n; ++i)
	{
		SGPBox box = boxes[i];
		if (ClipZoomBox(box, g.zone)) zoom.keep[zoom.numKeep++] = box;
	}
}


void InitViewportZoom()
{
	VideoSetZoomProvider(ProvideViewportZoom);
}


// Tells the new zoom level and how much of the screen it shows: the screen
// resolution divided by the zoom (e.g. 1280x720 at 150%: 853x480).
static void ShowZoomMessage()
{
	double const percent = ZoomPercent(g_zoom_level);
	TacticalReplaceableScreenMsg(FONT_MCOLOR_LTYELLOW, ST::format("Zoom {} - screen resolution: {}x{}",
		g_zoom_level == ZOOM_WHOLE ? ST::format("{.2f}% (whole map)", percent) : ST::string(g_zoom_levels[g_zoom_level].name),
		std::lround(SCREEN_WIDTH  * 100.0 / percent),
		std::lround(SCREEN_HEIGHT * 100.0 / percent)));
}


// From a zoom out nearer: what is under the mouse stays there (so that from the
// whole of a large map the player gets where he points).
static void ZoomInTo(UINT8 const level, double const mx, double const my)
{
	double const dx = mx - BaseCenterX();
	double const dy = my - BaseCenterY();
	double const before = g_out_applied;
	g_zoom_level = level;
	ShowZoomMessage();
	ViewportZoomUpdateWorldExtent();

	double const by = before - g_out_applied;
	INT16 cell_x;
	INT16 cell_y;
	FromScreenToCellCoordinates(INT16(std::lround(dx * by)), INT16(std::lround(dy * by)), &cell_x, &cell_y);
	SetRenderCenter(gsRenderCenterX + cell_x, gsRenderCenterY + cell_y);
}


void ViewportZoomHandleWheel(bool const zoomIn)
{
	if (!ZoomPossible()) return;

	UINT8 const last  = (UINT8)(std::size(g_zoom_levels) - 1);
	// The next one this map has
	int level = g_zoom_level;
	do level += zoomIn ? 1 : -1;
	while (0 <= level && level <= last && !ZoomOutPossible(level));
	if (level < 0 || last < level) return;

	UINT32 const now = GetClock();
	if (now - g_zoom_last_step_time < ZOOM_STEP_DELAY) return;
	g_zoom_last_step_time = now;

	// The mouse, inside the zone.
	UINT16 top;
	UINT16 bottom;
	GetZoomZone(top, bottom);
	SGPPoint const mouse = GetPhysicalMousePos();
	double const mx = std::clamp<int>(mouse.iX, 0, SCREEN_WIDTH - 1);
	double const my = std::clamp<int>(mouse.iY, top, std::max<int>(top, bottom - 1));

	// The frame position under the mouse now...
	double fx = mx;
	double fy = my;
	if (g_zoom_level > ZOOM_100)
	{
		ViewportZoomGeometry const g = CurrentZoomGeometry();
		fx = g.crop.x + (mx - g.zone.x) * g.crop.w / g.zone.w;
		fy = g.crop.y + (my - g.zone.y) * g.crop.h / g.zone.h;
	}

	if (zoomIn && g_zoom_level < ZOOM_100 && !g_world_size.map.IsClassic())
	{
		ZoomInTo(level, mx, my);
		return;
	}

	g_zoom_level = UINT8(level);
	ShowZoomMessage();
	if (level <= ZOOM_100) return; // zoomed out: around the map center

	// ... stays under it.
	ViewportZoomGeometry const g = CurrentZoomGeometry();
	double const left = fx - (mx - g.zone.x) * g.crop.w / g.zone.w;
	double const up   = fy - (my - g.zone.y) * g.crop.h / g.zone.h;
	g_zoom_center_x = left + g.crop.w / 2.0;
	g_zoom_center_y = up   + g.crop.h / 2.0;
	SetZoomCenterFromCrop(CurrentZoomGeometry().crop);
}


void ViewportZoomCenterCrop()
{
	g_zoom_center_x = g_ui.m_tacticalMapCenterX;
	g_zoom_center_y = g_ui.m_tacticalMapCenterY;
}


void ViewportZoomPan(INT32 const dx, INT32 const dy)
{
	if (!ViewportZoomIsActive() || (dx == 0 && dy == 0)) return;

	// From where the crop is shown, not from the wanted center.
	SGPBox const crop = CurrentZoomGeometry().crop;
	g_zoom_center_x = crop.x + crop.w / 2.0 + dx;
	g_zoom_center_y = crop.y + crop.h / 2.0 + dy;
	SetZoomCenterFromCrop(CurrentZoomGeometry().crop);
}


bool ViewportZoomCropAtEdge(UINT32 const scrollFlag)
{
	if (!ViewportZoomIsActive()) return true;

	ViewportZoomGeometry const g = CurrentZoomGeometry();
	switch (scrollFlag)
	{
		case SCROLL_LEFT:  return g.crop.x == 0;
		case SCROLL_RIGHT: return g.crop.x + g.crop.w >= g.zone.x + g.zone.w;
		case SCROLL_UP:    return g.crop.y <= g.zone.y;
		case SCROLL_DOWN:  return g.crop.y + g.crop.h >= g.zone.y + g.zone.h;
		default:           return true;
	}
}


void ViewportZoomGetVisibleWorldRect(INT16& left, INT16& top, INT16& right, INT16& bottom)
{
	left   = gsTopLeftWorldX;
	top    = gsTopLeftWorldY;
	right  = gsBottomRightWorldX;
	bottom = gsBottomRightWorldY;
	if (!ViewportZoomIsActive()) return;

	// gsTopLeftWorldX/Y is shown at the frame's top left corner.
	SGPBox const crop = CurrentZoomGeometry().crop;
	left   = gsTopLeftWorldX + crop.x;
	top    = gsTopLeftWorldY + crop.y;
	right  = left + crop.w;
	bottom = top  + crop.h;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(Viewport_Zoom, GeometryCropSizes)
{
	// 1280x720, team panel: zone 1280x600
	struct { double percent; UINT16 w, h; } const levels720[] = {
		{ 110, 1164, 545 }, { 125, 1024, 480 }, { 400.0 / 3.0, 960, 450 }, { 150, 853, 400 },
		{ 160, 800, 375 }, { 175, 731, 343 }, { 200, 640, 300 }, { 225, 569, 267 },
		{ 250, 512, 240 }, { 300, 427, 200 }
	};
	for (auto const& l : levels720)
	{
		ViewportZoomGeometry const g = ComputeViewportZoomGeometry(l.percent, 1280, 0, 600, 640, 300);
		EXPECT_EQ(g.zone.x, 0);
		EXPECT_EQ(g.zone.y, 0);
		EXPECT_EQ(g.zone.w, 1280);
		EXPECT_EQ(g.zone.h, 600);
		EXPECT_EQ(g.crop.w, l.w);
		EXPECT_EQ(g.crop.h, l.h);
	}

	// 1366x768, inventory panel: zone 1366x571
	struct { double percent; UINT16 w, h; } const levels768[] = {
		{ 125, 1093, 457 }, { 150, 911, 381 }, { 200, 683, 286 },
		{ 300, 455, 190 }
	};
	for (auto const& l : levels768)
	{
		ViewportZoomGeometry const g = ComputeViewportZoomGeometry(l.percent, 1366, 0, 571, 683, 285);
		EXPECT_EQ(g.crop.w, l.w);
		EXPECT_EQ(g.crop.h, l.h);
	}
}

TEST(Viewport_Zoom, GeometryCentersAndClampsCrop)
{
	// Centered
	ViewportZoomGeometry g = ComputeViewportZoomGeometry(200, 1280, 0, 600, 640, 300);
	EXPECT_EQ(g.crop.x, 320);
	EXPECT_EQ(g.crop.y, 150);

	// Moved inside the zone at every edge
	g = ComputeViewportZoomGeometry(200, 1280, 0, 600, 0, 0);
	EXPECT_EQ(g.crop.x, 0);
	EXPECT_EQ(g.crop.y, 0);
	g = ComputeViewportZoomGeometry(200, 1280, 0, 600, 5000, 5000);
	EXPECT_EQ(g.crop.x, 1280 - 640);
	EXPECT_EQ(g.crop.y, 600 - 300);

	// Below the top message bar
	g = ComputeViewportZoomGeometry(200, 1280, 20, 600, 640, 0);
	EXPECT_EQ(g.zone.y, 20);
	EXPECT_EQ(g.zone.h, 580);
	EXPECT_EQ(g.crop.y, 20);
}

TEST(Viewport_Zoom, LevelsGoUpFrom100)
{
	EXPECT_EQ(g_zoom_levels[ZOOM_100].percent, 100);
	EXPECT_EQ(g_zoom_levels[ZOOM_50].percent, 50);
	for (size_t i = 1; i != std::size(g_zoom_levels); ++i)
	{
		EXPECT_GT(g_zoom_levels[i].percent, g_zoom_levels[i - 1].percent);
	}
}

TEST(Viewport_Zoom, WholeMap)
{
	// the side that needs more of it: the whole of both is seen then
	EXPECT_DOUBLE_EQ(WholeMapZoomOut(9600, 4000, 1920, 1000), 5);
	EXPECT_DOUBLE_EQ(WholeMapZoomOut(3200, 4500, 1920, 1000), 4.5);

	// the levels before it: no view larger than the map, none nearly the same
	EXPECT_TRUE( ZoomOutIsUseful(3,   3.5, 3.3));
	EXPECT_FALSE(ZoomOutIsUseful(3.4, 5,   3.3));
	EXPECT_FALSE(ZoomOutIsUseful(3.3, 3.5, 3.3));
}

TEST(Viewport_Zoom, ShrunkWorld)
{
	UINT16 const white = 0xFFFF;
	for (int const n : { 1, 2, 3, 4, 5 })
	{
		// two pixels: one all white, one with a white first row
		std::vector<UINT16> src(2 * n * n, white);
		for (int y = 1; y < n; ++y) std::fill_n(src.begin() + y * 2 * n + n, n, UINT16(0));
		UINT16 dst[2];
		VideoShrinkRect(src.data(), 2 * n * 2, dst, sizeof(dst), 2, 1, n);
		EXPECT_EQ(dst[0], white);
		EXPECT_NEAR(dst[1] >> 11,     31.0 / n, 0.51);
		EXPECT_NEAR(dst[1] >> 5 & 63, 63.0 / n, 0.51);
		EXPECT_NEAR(dst[1] & 31,      31.0 / n, 0.51);
	}
}

#endif
