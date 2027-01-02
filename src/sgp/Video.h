#ifndef VIDEO_H
#define VIDEO_H

#include "Types.h"
#include "RustInterface.h"
#include "SDL.h"


#define VIDEO_DEFAULT_TO_NO_CURSOR 0xFFFE // VIDEO_DEFAULT_TO_NO_CURSOR is equal to VIDEO_NO_CURSOR unless always_show_cursor_in_tactical is true
#define VIDEO_NO_CURSOR 0xFFFF
#define GAME_WINDOW g_game_window

extern INT16 gsMouseSizeYModifier;
extern SDL_Window* g_game_window;

using VideoScaleQuality = ScalingQuality;

void         VideoSetFullScreen(BOOLEAN enable);
// stretchToFill: scale the game image to the whole window/screen, X and Y
// independently, ignoring its aspect ratio (no black bars).
void         InitializeVideoManager(VideoScaleQuality quality, bool stretchToFill, int32_t targetFPS);
bool         VideoIsStretchedToFill();
// While stretching, `provider` is asked on every screen refresh which part of
// the frame should fill the screen ({0,0,0,0}: the whole frame) -- lets a
// screen with a smaller fixed canvas (strategic map, laptop) zoom that canvas
// instead of the whole frame.
void         VideoSetStretchRegionProvider(SGPBox (*provider)());
// The part of the frame currently filling the screen while stretching (the
// whole frame when not zoomed).
SGPBox       VideoGetStretchRegion();

// Viewport zoom (tactical screen, mouse wheel): the frame is still rendered
// 1:1, then at refresh time its `src` part is shown scaled onto the screen
// box `dst`. The rest of the frame stays 1:1, and so do the `keep` boxes
// inside `dst` (fixed-position HUD drawn over the world, e.g. the message
// log). Mouse positions inside `dst` (outside `keep`) are mapped back into
// `src`, so the game keeps working in frame coordinates.
#define VIDEO_ZOOM_MAX_KEEP 8
struct VideoZoom
{
	bool   active;
	SGPBox src;
	SGPBox dst;
	UINT8  numKeep;
	SGPBox keep[VIDEO_ZOOM_MAX_KEEP];
	// Zoomed out to a whole map: where it is on the screen, black around it
	// and the mouse kept in it. Width 0: the map fills the screen.
	SGPBox map;
};
// `provider` is asked on every screen refresh for the zoom to show.
void             VideoSetZoomProvider(void (*provider)(VideoZoom&));
VideoZoom const& VideoGetZoom();
// Screen position -> frame position through the current zoom, and back
// (identity while not zoomed and outside the zoomed part).
SGPPoint         VideoZoomScreenToFrame(int x, int y);
SGPPoint         VideoZoomFrameToScreen(int x, int y);
// docs/viewport-upgrade-plan.md, stage 6: the UI is its own layer, never
// zoomed (the mouse regions are hit at the screen position), and the world
// shows through its key pixels.
bool             VideoUiOneToOne();
// docs/viewport-upgrade-plan.md, stage 9: the world's layer can be this many
// times larger than the screen in each direction (zoom out to 50%). Farther
// out, on an enlarged map, its buffers grow (FitWorldBuffers()), but not its
// texture: it gets the picture already reduced (VideoLayers::worldShrink).
#define WORLD_LAYER_MAX_SCALE 2
bool             VideoUiSeeThroughAt(int x, int y);

// The screen as two layers composed on the GPU (docs/viewport-upgrade-plan.md):
// while `active`, the picture goes to the GPU as the UI layer (32-bit, with
// alpha) instead of the plain 16-bit screen texture, only the changed
// rectangles of it. With `transparentUi` the reserved colours (UI_KEY_*,
// HImage.h) are transparent or shadows, and `world` is drawn under it
// (stage 3): only the parts reported by VideoWorldChanged() are uploaded.
struct VideoLayers
{
	bool               active;
	bool               transparentUi;
	SDL_Surface const* world;
	UINT8              worldShrink; // 1-5 (0: as 1): this many of its pixels to one of the texture
};
// `provider` is asked on every screen refresh.
void VideoSetLayerProvider(void (*provider)(VideoLayers&));

// A part of the world layer changed (frame coordinates).
void VideoWorldChanged(INT32 left, INT32 top, INT32 right, INT32 bottom);
// The opacity of UI_KEY_SHADE (from ShadeTable's percent); UI_KEY_SHADE_LOW
// is 51 (IntensityTable, 80%).
void VideoSetUiShadeAlpha(UINT8 alpha);
// One RGB565 pixel as the UI layer's ARGB8888 pixel; `keyed`: the reserved
// colours are transparent / translucent black.
UINT32 VideoUiPixel(UINT16 px, bool keyed);
// Converts a w x h rectangle (pitches in bytes) through a 65536 entry table
// made of VideoUiPixel().
void VideoConvertUiRect(UINT16 const* src, int srcPitch, UINT32* dst, int dstPitch, int w, int h, UINT32 const* table);
// The mean of every n x n RGB565 pixels of `src` as one of w x h pixels of
// `dst` (pitches in bytes, n: 1-5).
void VideoShrinkRect(UINT16 const* src, int srcPitch, UINT16* dst, int dstPitch, int w, int h, int n);
void         ShutdownVideoManager(void);
void         InvalidateRegion(INT32 iLeft, INT32 iTop, INT32 iRight, INT32 iBottom);
// Told of every invalidated region (a whole-screen one too), before the
// video manager files it: the world layer (docs/viewport-upgrade-plan.md)
// learns which parts of the world changed while the world is drawn.
void         VideoSetInvalidateListener(void (*listener)(INT32 left, INT32 top, INT32 right, INT32 bottom));
void         InvalidateScreen(void);

void VideoSetBrightness(float brightness);

/* Toggle between fullscreen and window mode after initialising the video
 * manager */
void VideoToggleFullScreen(void);

void SetMouseCursorProperties(INT16 sOffsetX, INT16 sOffsetY, UINT16 usCursorHeight, UINT16 usCursorWidth);

void InvalidateRegionEx(INT32 iLeft, INT32 iTop, INT32 iRight, INT32 iBottom);

void RefreshScreen(void);

// The next RefreshScreen() saves the finished picture as a screenshot
// (Screenshot.h).
void VideoRequestScreenshot(void);

// Creates a list to contain video Surfaces
void InitializeVideoSurfaceManager(void);

// Deletes any video Surface placed into list
void ShutdownVideoSurfaceManager(void);

#endif
