#pragma once

#include "Types.h"

// The tactical world and the UI as two layers composed on the GPU
// (docs/viewport-upgrade-plan.md). The video manager asks this module on
// every screen refresh whether the layers are active: game.json
// "viewport_layers", the tactical screen with a loaded world, not the editor
// and not the overhead map. Stage 1: the UI layer is the whole, opaque
// picture -- it must look exactly like the old path.
void InitViewportLayers();

// The layers are used right now (see above).
bool ViewportLayersActive();


// The world layer (stage 2): with game.json "viewport_layers" (not in the
// editor) the tactical world is drawn into its own buffer, guiWORLDBUFFER,
// instead of FRAME_BUFFER. Until the UI layer gets its transparency (stage
// 3) every part of the world that changed is copied 1:1 into the frame
// right after it was drawn, so the picture stays as it was.
bool WorldLayerOn();

// Where the world is drawn: guiWORLDBUFFER while the world layer is on,
// FRAME_BUFFER otherwise.
SGPVSurface* WorldTarget();
// The world's saved background: guiWORLDSAVEBUFFER while the world layer is
// on, guiSAVEBUFFER otherwise.
SGPVSurface* WorldSaveTarget();

// Stage 3: while the layers are active the world's zone of FRAME_BUFFER and
// guiSAVEBUFFER holds UI_KEY_CLEAR (HImage.h) where there is no UI, and the
// world is drawn under the UI on the GPU. Leaving that state (another screen,
// a message box, the overhead map) the frame is flattened: the keys are
// replaced by the world, so the other screens get a normal picture.
bool WorldKeyMode();
// Checks the state above; called on each screen change and refresh.
void UpdateViewportLayers();
// A full render of the world: the world's zone of the frame becomes
// transparent again (key mode only).
void WorldLayerClearFrame();
// After UpdateSaveBuffer() saved the world: the UI's save buffer gets the
// key (key mode) or a copy of the world.
void WorldLayerUpdateUiSave();

// Drawing the world: between WorldDrawBegin() and WorldDrawEnd() (nested
// calls allowed) the invalidated regions are the parts of the world that
// changed; the outermost WorldDrawEnd() copies them into the frame. New
// background rects get the world as their owner.
void WorldDrawBegin();
void WorldDrawEnd();
// Copies the parts changed so far into the frame now (before UI is drawn
// over them in the middle of the world's drawing).
void WorldDrawFlush();
// A part of the world drawn without an invalidation (the scroll strips).
void WorldDrawAddRect(INT32 left, INT32 top, INT32 right, INT32 bottom);
// The world is being drawn (and not paused for UI drawn in between).
bool WorldDrawing();

// Stage 5: the world-anchored overlays (names and bars above the mercs,
// locators, arrows, damage numbers, the rubber band) are drawn into the world
// layer in key mode, so they are zoomed with it: FRAME_BUFFER is the world's
// buffer while this lives.
class WorldOverlayScope
{
public:
	WorldOverlayScope();
	~WorldOverlayScope();
	WorldOverlayScope(WorldOverlayScope const&) = delete;
	WorldOverlayScope& operator=(WorldOverlayScope const&) = delete;
private:
	SGPVSurface* frame_;
	bool         on_;
};

// The mouse for UI drawn at it (menus, lists at the cursor): the UI is never
// zoomed in key mode, so its screen position.
SGPPoint UiMousePos();

// docs/viewport-upgrade-plan.md, stage 7: the overlays above the mercs are
// drawn into the UI layer meanwhile; OverlayToUi() maps a world (frame)
// position to where the UI shows it then, else returns it unchanged.
class UiOverlayScope
{
public:
	UiOverlayScope();
	~UiOverlayScope();
	UiOverlayScope(UiOverlayScope const&) = delete;
	UiOverlayScope& operator=(UiOverlayScope const&) = delete;
};
SGPPoint OverlayToUi(INT16 x, INT16 y);

// docs/viewport-upgrade-plan.md, stage 6: the world's layer reaches the
// screen's bottom, behind the panels (the camera's middle stays the middle
// of the part above the panel). Without key mode as before.
INT16 WorldLayerBottom();  // key mode: the world's height, else gsVIEWPORT_WINDOW_END_Y
INT16 WorldLayerRight();   // key mode: the world's width,  else SCREEN_WIDTH
// Stage 9: the world's size in key mode, the screen's or larger (zoom out)
// shrink: how many of its pixels make one of its texture's (VideoLayers)
void  SetWorldLayerExtent(UINT16 w, UINT16 h, UINT8 shrink = 1);
UINT8 WorldLayerShrink();
INT16 WorldRenderBottom(); // key mode: SCREEN_HEIGHT, else gsVIEWPORT_END_Y
// The viewport's mouse region: with the layers under the whole screen and
// below the panels' regions (their empty pixels let the mouse through).
INT16 ViewportRegionBottom(INT16 bottom);
INT8  ViewportRegionPriority();
// The fill of a panel's empty parts: the world shows through with layers.
UINT16 UiEmptyColour();
// A world (frame) position where the UI layer shows it: through the zoom in
// key mode.
SGPPoint WorldToUiPos(INT16 x, INT16 y);

struct WorldDrawScope
{
	WorldDrawScope()  { WorldDrawBegin(); }
	~WorldDrawScope() { WorldDrawEnd(); }
	WorldDrawScope(WorldDrawScope const&) = delete;
	WorldDrawScope& operator=(WorldDrawScope const&) = delete;
};

// UI drawn in the middle of the world's drawing (the tactical panel in
// RenderDynamicWorld()): not part of the world, not copied.
struct WorldDrawPause
{
	WorldDrawPause();
	~WorldDrawPause();
	WorldDrawPause(WorldDrawPause const&) = delete;
	WorldDrawPause& operator=(WorldDrawPause const&) = delete;
};
