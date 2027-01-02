#pragma once

#include "Types.h"

// Tactical viewport zoom (mouse wheel over the viewport): from 100% up to
// 300%, in 10 steps. The world is still rendered into the frame 1:1; a part of the
// frame (the "crop") is shown scaled onto the viewport when the screen is
// refreshed -- see VideoSetZoomProvider() in Video.h. Mouse positions are
// mapped back, so the game keeps working in frame coordinates.

// The video manager asks this module for the zoom on every screen refresh.
void InitViewportZoom();

// Back to 100%, with the crop centered (new sector, loaded game).
void ViewportZoomReset();

// docs/viewport-upgrade-plan.md, stage 9: applies the zoom out to the world's
// size and the tactical map center (once per world render, before it)
void ViewportZoomUpdateWorldExtent();

// The zoom level, in percent: 100 is no zoom.
double ViewportZoomPercent();

// The viewport is zoomed right now: a level above 100% and nothing that
// needs the whole viewport 1:1 is open (e.g. a dialogue, the overhead map).
bool ViewportZoomIsActive();

// One zoom level up (zoomIn) or down, keeping the frame position under the
// mouse under the mouse, and tells the new level in the tactical messages.
// Steps closer to each other than a short delay are ignored, so a touchpad
// does not run through all the levels at once.
void ViewportZoomHandleWheel(bool zoomIn);

// Centers the crop on the tactical map center, i.e. on the render center --
// where the game puts what it locates.
void ViewportZoomCenterCrop();

// Moves the crop by (dx, dy) frame pixels, as far as it goes.
void ViewportZoomPan(INT32 dx, INT32 dy);

// The crop reaches the frame's edge in the given SCROLL_* direction (always
// true while not zoomed): further scrolling that way has to move the world.
bool ViewportZoomCropAtEdge(UINT32 scrollFlag);

// The visible part of the world, in the coordinates of gsTopLeftWorldX/Y and
// gsBottomRightWorldX/Y (which it equals while not zoomed).
void ViewportZoomGetVisibleWorldRect(INT16& left, INT16& top, INT16& right, INT16& bottom);


// Zoom geometry, independent of the game state (unit tested).
struct ViewportZoomGeometry
{
	SGPBox zone; // the part of the screen showing the zoomed world
	SGPBox crop; // the part of the frame shown there
};

// Zoomed out to the whole map: how much above the view's middle the map's is, in
// world pixels, so that the team panel covers nothing of it (0 otherwise).
INT16 ViewportZoomMapRaise();

// How many times the screen's size (viewWidth, viewHeight: without the panel) the
// world shown has to be for the whole of a map to be seen.
double WholeMapZoomOut(INT32 mapWidth, INT32 mapHeight, INT32 viewWidth, INT32 viewHeight);
// A zoom out of `f` times is worth a level of its own before the whole map's:
// the view does not go beyond the map (fits), and not nearly as far as `whole`.
bool ZoomOutIsUseful(double f, double whole, double fits);

// percent: above 100. The zone is the full screen width between zoneTop and
// zoneBottom. The crop is centered on (centerX, centerY), moved inside the
// zone if that does not fit.
ViewportZoomGeometry ComputeViewportZoomGeometry(double percent, UINT16 screenWidth,
	UINT16 zoneTop, UINT16 zoneBottom, double centerX, double centerY);
