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
// The world's saved background: guiSAVEBUFFER (the world layer gets its own
// one with the UI transparency, stage 3).
SGPVSurface* WorldSaveTarget();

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
