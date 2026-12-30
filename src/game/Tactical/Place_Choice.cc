#include "Place_Choice.h"

#include "Cursors.h"
#include "Game_Clock.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Interface_Items.h"
#include "Isometric_Utils.h"
#include "MouseSystem.h"
#include "RenderWorld.h"
#include "TileDat.h"
#include "UILayout.h"
#include "Viewport_Zoom.h"
#include "WorldMan.h"


namespace {

PlaceChoice                          g_choice;
bool                                 g_going_on = false;
MOUSE_REGION                         g_region;
std::vector<std::pair<GridNo, INT8>> g_marked;
GridNo                               g_centre = NOWHERE;
INT8                                 g_level  = 0;


void EraseMarks(bool const world_gone)
{
	if (!world_gone)
	{
		for (auto const& [g, level] : g_marked)
		{
			if (level == SECOND_LEVEL) RemoveOnRoof(g, SPECIALTILE_COVER_5);
			else                       RemoveObject(g, SPECIALTILE_COVER_5);
		}
	}
	g_marked.clear();
	g_centre = NOWHERE;
	SetRenderFlags(RENDER_FLAG_FULL);
}


void RegionCallback(MOUSE_REGION*, UINT32 const reason)
{
	if (reason & (MSYS_CALLBACK_REASON_WHEEL_UP | MSYS_CALLBACK_REASON_WHEEL_DOWN))
	{
		ViewportZoomHandleWheel(reason & MSYS_CALLBACK_REASON_WHEEL_UP);
		return;
	}
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP && g_centre != NOWHERE)
	{
		// (it may end the choice, and this with it)
		auto const chosen = g_choice.chosen;
		chosen(g_centre, g_level);
	}
}


void DefineRegion()
{
	// above the viewport's region, under all buttons, strips and boxes, and
	// not a pixel over the panel
	MSYS_DefineRegion(&g_region, 0, 0, gsVIEWPORT_END_X, gsVIEWPORT_WINDOW_END_Y - 1,
		MSYS_PRIORITY_NORMAL + 1, CURSOR_NORMAL, TacticalViewPortMovementCallback, RegionCallback);
}


// An inventory is taller than the team panel: over its upper part the region
// would take the clicks meant for it (the portrait that closes it)
void FitRegionToPanel()
{
	if (g_region.RegionBottomRightY == gsVIEWPORT_WINDOW_END_Y - 1) return;
	MSYS_RemoveRegion(&g_region);
	DefineRegion();
}


GridNo TileUnderMouse()
{
	// (no place is chosen with an item on the cursor or its box open)
	if (gpItemPointer || InItemDescriptionBox() || InItemStackPopup() || InKeyRingPopup()) return NOWHERE;
	if (!(g_region.uiFlags & MSYS_MOUSE_IN_AREA)) return NOWHERE;
	// GetMouseXY() works only while the viewport's region has the mouse --
	// ours, above it, has it now
	INT16 x;
	INT16 y;
	UINT32 const flags = gViewportRegion.uiFlags;
	gViewportRegion.uiFlags |= MSYS_MOUSE_IN_AREA;
	GridNo const g = GetMouseXY(&x, &y) ? GridNo(MAPROWCOLTOPOS(y, x)) : GridNo(NOWHERE);
	gViewportRegion.uiFlags = flags;
	return g;
}


void MarkArea()
{
	GridNo const centre = TileUnderMouse();
	INT8   const level  = static_cast<INT8>(gsInterfaceLevel);
	if (centre == g_centre && level == g_level) return;

	EraseMarks(false);
	g_centre = centre;
	g_level  = level;
	if (centre == NOWHERE) return;
	g_marked = g_choice.area(centre, level);
	for (auto const& [g, l] : g_marked)
	{
		LEVELNODE* const n = l == SECOND_LEVEL ?
			AddOnRoofToHead(g, SPECIALTILE_COVER_5) :
			AddObjectToHead(g, SPECIALTILE_COVER_5);
		n->uiFlags |= LEVELNODE_REVEAL;
	}
}

}


void BeginPlaceChoice(PlaceChoice choice)
{
	EndPlaceChoice(false);
	g_choice   = std::move(choice);
	g_going_on = true;
	// always starting on the ground (the roofs' level, left from before or
	// a loaded game, would hide the marks where there are no buildings)
	ChangeInterfaceLevel(I_GROUND_LEVEL);
	DefineRegion();
	PauseGame();
	LockPauseState(LOCK_PAUSE_START_HELI);
	SetRenderFlags(RENDER_FLAG_FULL);
	MarkArea();
}


void EndPlaceChoice(bool const world_gone)
{
	if (!g_going_on) return;
	g_going_on = false;
	EraseMarks(world_gone);
	MSYS_RemoveRegion(&g_region);
	UnLockPauseState();
	UnPauseGame();
}


bool IsPlaceChoiceGoingOn()
{
	return g_going_on;
}


bool PlaceChoiceHidesPeople()
{
	return g_going_on && g_choice.hides_people;
}


void UpdatePlaceChoice()
{
	if (!g_going_on) return;
	FitRegionToPanel();
	MarkArea();
}
