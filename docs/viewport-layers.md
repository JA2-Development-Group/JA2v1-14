# Viewport layers: the tactical world and the interface as two layers

How the tactical screen is drawn since the viewport upgrade
(`docs/viewport-upgrade-analysis.md`, `docs/viewport-upgrade-plan.md`,
branch `ViewPort_Upgrade`, stages 0-10, 2026-12-15/16), and what to keep
in mind when making new UI for it.

Switch: `game.json` `"viewport_layers"` (default `true`,
`DefaultGamePolicy`). `false` gives the original single picture. The map
editor always uses the original path.

---

## 1. Two layers, composed on the GPU

| Layer | Buffers | Texture | Drawn by |
|---|---|---|---|
| World | `guiWORLDBUFFER`, `guiWORLDSAVEBUFFER`, the world's z-buffer | `WorldTexture` (RGB565) | the world renderer (`RenderWorld.cc`), world markers |
| UI | `FRAME_BUFFER`, `guiSAVEBUFFER` | `UiTexture` (ARGB8888) | all interface code, unchanged |

Every frame the world texture is drawn first, then the UI texture over it.
Only changed rectangles of each layer are uploaded (`VideoWorldChanged()`,
the UI's dirty rects).

- **Key mode** (`WorldKeyMode()`): layers active on the tactical screen,
  with a loaded world, outside the editor and the overhead map
  (`ViewportLayersActive()`). Message boxes and other screens leave key
  mode: both UI buffers are then *flattened* (keys replaced by the world),
  and the picture behaves as before.
- **World target**: `WorldTarget()` / `WorldSaveTarget()` return the world
  layer's buffers whenever the layers are on (not in the editor), else the
  frame's. World code always draws there.
- **World draw phase**: `WorldDrawScope` / `WorldDrawBegin()` /
  `WorldDrawEnd()` collect what the world code invalidates and send it to
  the world texture (`WorldDrawFlush()`). `WorldDrawPause` marks UI work
  done inside a world drawing.

## 2. Transparency: key colours

The UI layer is 16-bit like the rest of the game. Four reserved values
make it transparent (`HImage.h`):

| Value | Name | Meaning in the UI layer |
|---|---|---|
| `0x0821` | `UI_KEY_CLEAR` | fully transparent: the world shows |
| `0x0822` | `UI_KEY_SHADE` | the world, darkened (alpha 133) |
| `0x0841` | `UI_KEY_SHADE_LOW` | the world, slightly darkened (alpha 51) |
| `0x0861` | `UI_KEY_SUBSTITUTE` | a real colour that happened to equal a key |

- No palette, PNG conversion or shade table produces a key: real colours
  equal to a key become `UI_KEY_SUBSTITUTE` (`AvoidUiKeys()` in
  `Get16BPPColor()` and the PNG packer).
- The shade tables map a key to a shade key, so the existing "shadow"
  blitters over the world (darkened boxes) darken the world itself.
- In key mode the world zone of `FRAME_BUFFER` and `guiSAVEBUFFER` holds
  `UI_KEY_CLEAR`: restoring a background rect there gives transparency.
- Alpha blitting onto a key: alpha >= 128 is drawn opaque, below that the
  pixel is skipped (the world stays).

## 3. Making UI for the layers

### Panels with transparent parts (irregular shapes)

- Fill a panel's surface with `UiEmptyColour()` instead of black before
  blitting its picture: `UI_KEY_CLEAR` with the layers on, `0` without
  them. The picture's transparent pixels then stay transparent and the
  world shows through them (and under the panel: the world's layer reaches
  the screen's bottom, `WorldLayerBottom()`).
- The space beside a panel narrower than the screen: the same
  (`FillEmptySpaceAtBottom()`).
- The panel's background mouse region gets `MSYS_SEE_THROUGH`
  (`gSMPanelRegion`, `gTEAM_PanelRegion`): where the UI layer shows a key
  under the mouse, the click goes on to the regions below - the world
  (`gViewportRegion`, which covers the whole screen one priority below the
  panels). Buttons and other regions on opaque pixels work as before.
- Do not flag regions that must block the world (popups' blanket regions).
- A panel reaching above its top edge (parts sticking up) is not done yet:
  its surface and region would start higher than the panel's rectangle.

### Anchors for a wider or taller canvas

With `"resolution_mode": "scaled"` the canvas is 1920x1080 or larger in
one direction (`scaled_canvas()`: 1920x1200, 2580x1080 ...). Place new
UI with `UiAnchorLeft/Right/CentreX/Top/Bottom/CentreY()` (`UILayout.h`)
instead of fixed coordinates.

### Drawing at the world

| What | Where | How |
|---|---|---|
| Tile markers, item locators, burst locations, level arrows, rubber band | world layer (zoomed with it) | inside `WorldOverlayScope` (`FRAME_BUFFER` is the world's buffer meanwhile) |
| Names, bars, damage numbers above the mercs | UI layer, fixed size | inside `UiOverlayScope`, positions through `OverlayToUi()` |
| Menus or lists at the cursor | UI layer | `UiMousePos()` (the screen position, not the zoomed one) |
| Menus at a merc | UI layer | `WorldToUiPos()` of the merc's point |

While scrolling (scroll inertia) the world's moving parts are not redrawn
and the shifted picture stays; overlays that follow a merc use its
position from the last frame before the scrolling (`RenderMercOverlays()`).

## 4. Coordinates and the mouse

- **World coordinates**: the world buffer's pixels. Without zoom they equal
  the screen's. `g_ui.m_tacticalMapCenterX/Y` is the camera's middle in
  world coordinates (the middle of the area above the bottom panel).
- **The zoom** (`Viewport_Zoom.cc`, 50-300%, farther out on enlarged maps) only maps the world texture
  onto the screen (`VideoSetZoomProvider()`); the UI is always 1:1.
  - In: a crop of the world onto the screen.
  - Out (below 100%): the world's size is the screen's times
    `100 / percent` (`ViewportZoomUpdateWorldExtent()`, `WorldLayerRight()`,
    `WorldLayerBottom()`); the camera centre is scaled with it.
  - Levels below 50% (40, 33.33, 25, 20, 16.67, 14.29%) exist only on maps
    larger than the classic one, as long as the view is not larger than the
    map. The last level, `ZOOM_WHOLE`, is computed (`WholeMapZoomOut()`): the
    whole map fits above the team panel (`TEAM_PANEL_Y`,
    `ViewportZoomMapRaise()`); what is beyond the map is black
    (`VideoZoom::map`) and the mouse there counts as the map's edge.
  - Zooming in again from below 100% on an enlarged map goes to the place
    under the mouse (`ZoomInTo()`); on a classic map the centre stays.
- **The mouse**: `gusPhysMouseXPos/YPos` is the screen position;
  `gusMouseXPos/YPos` is mapped per pixel - over a UI pixel (not a key) it
  is the screen position, over the world the world position. The mouse
  regions are hit at the screen position (`VideoUiOneToOne()`), their
  callbacks get the mapped one.

## 5. The world's buffers

- `guiWORLDBUFFER` / `guiWORLDSAVEBUFFER` and `WorldTexture` are
  `WORLD_LAYER_MAX_SCALE` (2) times the screen in each direction.
- Below 50% the buffers and the world's z-buffer are made larger
  (`FitWorldBuffers()`, up to about 9600 x 5400 pixels, 100 MB each at
  1920x1080) and smaller again at 50% and above. Never keep a pointer to them
  from one frame to the next. The texture keeps its size: the picture is
  reduced before the upload, every n x n pixels to their mean
  (`VideoLayers::worldShrink`, `VideoShrinkRect()`), and the GPU does the rest.
- The blitters take the z-buffer's pitch from the target's: there is one
  z-buffer for the frame and one for the world layer (`InitZBuffers()`,
  `SelectZBuffer()`; the world's is made when first needed). Use
  `ZBufferWidth()`, never `SCREEN_WIDTH`, to index the z-buffer.
- World code uses `WorldLayerRight()` / `WorldLayerBottom()` /
  `WorldRenderBottom()` for the world's size; they return the old values
  outside key mode. UI code keeps `gsVIEWPORT_WINDOW_END_Y` (the panel's
  top) for keeping menus above the panel.
- Scrolling shifts the world buffer (`ShiftWorldLayer()`) and renders the
  uncovered edges; a full render follows when it stops.

## 6. Open items

- Panels with parts above their top edge (needs the art).
- Zoom-out performance: measured in trial runs only (section 15 of
  docs/variable-map-size-plan.md), no times taken on the graphics card in the game.
- The temporary Manual 1920x1080 launcher radio (TEMP-1920) stays until the
  user removes it.
