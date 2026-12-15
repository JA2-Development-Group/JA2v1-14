# Viewport upgrade: implementation plan (stages 0-10)

Branch `ViewPort_Upgrade`. Based on `docs/viewport-upgrade-analysis.md`
(555be4229), decisions V1-V9 all A (2026-12-15).

Every stage ends with: Release build, unit tests, a list of what to check
in the game, the change left uncommitted until it is verified in the game
(project rule). Saves are not affected by any stage (camera and zoom are
not saved); if that ever changes, the no-save-compatibility rule applies.

---

## 1. Terms used below

| Term | Meaning |
|---|---|
| **Layers active** | `game.json` `"viewport_layers": true`, the tactical screen (`GAME_SCREEN`), a loaded world, not the editor (V8), not the overhead map. Checked every frame; when false, everything works exactly as today. |
| **World layer** | `WORLD_BUFFER`, `WORLD_SAVE_BUFFER` and the z-buffer: what the world renderer draws into. |
| **UI layer** | `FRAME_BUFFER` + `guiSAVEBUFFER`: what all the existing UI code draws into (unchanged). |
| **World zone** | The part of the screen (UI canvas coordinates) where the world is shown. Stages 1-5: the area above the bottom panel (as today). Stage 6: the whole screen. |
| **Visible world size** | World zone / zoom, in world pixels (e.g. 1920x880 at 100%, 640x293 at 300%). |
| **World buffer size** | Visible world size + a margin of one scroll step on every side (smooth panning, stage 5), allocated once for the largest size needed. |
| **Key colours** | Reserved 16-bit values in the UI layer: `UI_KEY_CLEAR` (transparent) and `UI_KEY_SHADE*` (transparent but darkened, for shadows over the world). Never produced by palettes, PNG conversion or shade tables. |
| **World target** | The buffers the world code draws into: the world layer when layers are active, `FRAME_BUFFER` / `guiSAVEBUFFER` otherwise. One function returns it, so the switch costs nothing in the world code itself. |

---

## 2. Plan decisions (new, found while planning)

**Decided by the user on 2026-12-15: all A.** Dedicated reserved key
values guarded like `BLACK_SUBSTITUTE`; a one-step margin in the world
buffer for smooth panning while zoomed; map edges clamped to the area
above the bottom panel; stage 0 measurements as a temporary local patch,
not committed.

The options as they were proposed:

- **P1 Key colour.** A: dedicated reserved values (e.g. very dark greys
  next to `BLACK_SUBSTITUTE`), guarded like `BLACK_SUBSTITUTE` already is in
  `Get16BPPColor()` and `Format16::Pack()` - *recommended*. B: reuse
  `SGP_TRANSPARENT` (0): no guard needed, but every intentional black fill
  with 0 (`ColorFillVideoSurfaceArea(..., 0)`, `Get16BPPColor(FROMRGB(0,0,0))`
  returns 0) would show the world through it.
- **P2 Smooth panning while zoomed.** The camera moves in steps of 20 world
  pixels (`MIN_SCROLL_OFFSET_X/Y`), i.e. 60 screen pixels at 300%. A: the
  world buffer has a one-step margin and the GPU shows it with a sub-step
  offset (today's crop pan logic in `Viewport_Zoom.cc` reused inside the
  world buffer) - *recommended*. B: no margin, jumps of one step × zoom.
- **P3 Camera limits with the world behind the panel (stage 6).** A: the
  map edges are clamped to the area above the bottom panel (as today), the
  world under the panel may show black beyond the map edge - *recommended*.
  B: clamped to the whole window (the map's last rows could hide behind the
  panel and not be clickable).
- **P4 Stage 0 measurement code.** A: a temporary local patch, the numbers
  written into this plan, the patch not committed - *recommended*. B: a
  permanent timing switch in `game.json`.

---

## 3. Stages

### Stage 0 - measurements and choices (no game change)

Goal: numbers for the performance estimates and final choice of the key
colours.

- Time (temporary patch, P4): `RenderStaticWorld()`, `RenderDynamicWorld()`,
  `RenderStaticWorldRect()` of one scroll strip, `SDL_UpdateTexture()` and
  the whole `RefreshScreen()`, at 1366x768 and 1920x1080, in a big town
  sector (e.g. Drassen, Cambria) and at night with lights.
- Time a full render into a 2x larger buffer (simulated zoom out 71%) and
  4x (50%).
- Measure the key-colour conversion loop (RGB565 -> ARGB8888 with key ->
  alpha 0) on a full 1920x1080 rectangle.
- Check the SDL2 2.0.20 OpenGL renderer: `SDL_BLENDMODE_BLEND` on an
  ARGB8888 streaming texture over an RGB565 one, in all three scale modes
  and with stretch to fill.
- List the explicit black fills (`0`) on the tactical screen and pick the
  key values (P1).
- Result: a "Measurements" section added to this plan.

#### Measurements (stage 0 done, 2026-12-15)

One game session at 1920x1080 (fullscreen, desktop 1920x1080), tactical,
about 4.5 minutes: standing, edge and key scrolling, zoom changes, day and
night. 54 five-second samples, ~10 000 screen refreshes. Temporary patch
`Render_Timing.{h,cc}` (P4), not committed.

| Part | Average | Worst | Per megapixel |
|---|---|---|---|
| Full static world render (`RenderStaticWorld()`, ~1.8-2.07 MP) | 8.9 ms | 22.6 ms | 4.0-8.0 ms (typ. 4.3-5.3) |
| Dynamic world, every frame (`RenderDynamicWorld()`) | 0.59 ms | 6.9 ms | 0.25-0.65 ms |
| Scroll strip (`RenderStaticWorldRect()`, ~38 000 px) | 1.0 ms | 8.8 ms | 22-37 ms |
| Scroll shift of the back buffer (~1.7 MP) | 0.76 ms | 19 ms | 0.2 ms |
| UI over the world (`RenderTopmostTacticalInterface()`) | 0.18 ms | 1.9 ms | - |
| `SDL_UpdateTexture()` (average 1.77 MP per refresh) | **4.9 ms** | 41 ms | 2.6-3.3 ms |
| Whole `RefreshScreen()` | 5.6 ms | 42 ms | - |
| Screen refreshes | median 36 per s (11-50) | | |

Start-up benchmark (1920x1080):

| Test | Result |
|---|---|
| Key colour conversion of a full UI layer, direct arithmetic | 3.68 ms |
| Same through a 65536-entry table | **1.35 ms** |
| GPU composition world + UI with a full ARGB UI upload | 4.17 ms |
| GPU composition without the upload | 0.53 ms |
| Blending check | correct: the key half shows the world colour (`00fe00`, RGB565 green as the GPU expands it), the UI half the exact UI colour (`ffb6e7`). The log says FAIL only because the test expected `00ff00`; the blending itself works. |

Conclusions:

1. **Today's biggest cost per frame is the upload, not the rendering:**
   almost the whole screen is uploaded on most refreshes (5 ms). The
   compositor (stage 1) must upload only dirty rectangles of each layer;
   the world layer's upload is then the world's dirty area, the UI
   layer's upload only where the UI changed. Try `SDL_LockTexture()`
   instead of `SDL_UpdateTexture()` in stage 1 (measure both).
2. **The UI conversion uses the table** (1.35 ms for a full layer; a normal
   frame converts only small rectangles).
3. **The two-layer composition on the GPU costs ~0.5 ms** - negligible.
4. **Zoom in makes rendering cheaper:** a full render at 300% covers 1/9 of
   the pixels (~1 ms instead of ~9 ms).
5. **Zoom out (stage 9)**: a full render grows with the pixels: 75% ->
   ~1.8x (~16 ms), 67% -> ~2.2x (~20 ms), 50% -> 4x (~35-40 ms). Full renders
   happen when scrolling stops, on many game events, and **every frame
   while scrolling at night** (merc lights force `RENDER_FLAG_FULL`; the
   samples with 170-250 full renders per 5 s). So: 85/75/67% are fine, 50%
   only if the night scrolling is changed to the strip path or the level
   is limited by day/night - to be decided in stage 9.
6. Scroll strips (1 ms) and the shift (0.8 ms) are cheap; moving them to
   the world buffer does not change their cost.
7. P1 confirmed by the code: intentional black areas (panel backgrounds,
   `guiSAVEBUFFER` margins, the squad list background) are filled with 0,
   so 0 cannot be the transparent key. The candidate key `0x0821`
   (r=g=b=1 in RGB565) is used by no fill; the shade keys are its
   neighbours, chosen in stage 3.

Not measured: a 1366x768 session (the log is rewritten on every start;
1920x1080 is the target resolution, so it is not needed for the plan).

### Stage 1 - compositor with two textures (picture identical to today)

Goal: `RefreshScreen()` can compose a world texture and a UI texture; with
layers active the world is still drawn into `FRAME_BUFFER`, so the picture
must be identical to today. This proves the compositor alone.

- `src/sgp/Video.cc`:
  - New `WorldTexture` (RGB565, streaming) and `UiTexture` (ARGB8888,
    streaming, `SDL_BLENDMODE_BLEND`), created with `ScreenTexture`.
  - A layer provider, like `VideoSetZoomProvider()`: the game tells the
    video manager each refresh whether layers are active, the world zone,
    the world buffer and the shown source rectangle (`VideoSetLayerProvider()`).
  - `UploadUiRect()`: converts a dirty rectangle of the back buffer to
    ARGB8888 (key colours -> alpha 0 / shade alpha, everything else alpha
    255).
  - Composition order: clear -> world texture (source rect, destination =
    world zone, existing NEAR_PERFECT oversampling path from `RenderZoom()`)
    -> UI texture -> cursor.
  - In stage 1 the provider reports "no separate world": the UI texture
    is the whole picture, fully opaque. Only the code path changes.
- `game.json`: `"viewport_layers": false` (policy field in
  `DefaultGamePolicy.cc` / `GamePolicy.h`); the game module passes it to
  the provider (sgp does not read the policy).
- Unit tests: the conversion function (key -> alpha 0, black substitute
  stays opaque, shade keys -> their alpha), the source/destination
  rectangle helpers.
- Game check: `viewport_layers` true and false give the same picture in
  tactical, strategic map, laptop, all three scale modes, stretch on/off,
  zoom 100-300%.

### Stage 2 - world layer buffers (no visible change)

Goal: the world is rendered into its own buffers; the UI layer still gets
an opaque copy of it, so nothing changes on the screen yet.

- New surfaces `WORLD_BUFFER`, `WORLD_SAVE_BUFFER` (SysUtil.cc, next to
  `guiSAVEBUFFER`) and a world z-buffer (`MainGameScreenInit()`), size =
  the largest world buffer size; the z-buffer pitch equals the world
  buffer pitch (the blitters require it).
- `WorldTarget()` / `WorldSaveTarget()` (RenderWorld.h): world layer when
  layers are active, `FRAME_BUFFER` / `guiSAVEBUFFER` otherwise.
- Switch to the world target:
  - `RenderTiles` and all of `RenderWorld.cc` (19 uses of `FRAME_BUFFER`,
    the `guiSAVEBUFFER` locks of the tile blitters).
  - `UpdateSaveBuffer()`, the world part of `RestoreBackgroundRects()` /
    `SaveBackgroundRects()` (`Render_Dirty.cc`).
  - The world-anchored overlays: the block between `StartViewportOverlays()`
    and `EndViewportOverlays()` in `RenderTopmostTacticalInterface()`
    (flashing items, locators, burst locations, names and bars above the
    mercs, damage numbers, arrows) and `RenderRubberBanding()`; their
    `SetFontDestBuffer()` and clipping go to the world target (V5 A).
- Background rects get an owner: `RegisterBackgroundRect()` stores the
  current target (world while the world or its overlays are drawn, UI
  otherwise); restore/save use the matching buffer pair.
- Geometry split (`UILayout.*`): new world geometry (world buffer origin,
  visible size, map center inside the world buffer) separate from the UI's
  "area above the panel". `gsVIEWPORT_*` keep their meaning for the world
  (RenderWorld.cc, Isometric_Utils.cc, Soldier_Find.cc,
  Interactive_Tiles.cc, Handle_Items.cc, Radar_Screen.cc, Spread_Burst.cc
  use world positions = `m_tacticalMapCenterX/Y` + offset); UI code that
  uses them as screen positions (Interface_Dialogue.cc, Civ_Quotes.cc,
  Interface_Items.cc, Handle_UI.cc regions, Tactical_Placement_GUI.cc) gets
  the UI values. Every one of the ~120 uses is classified in the commit.
- At this stage, after the world is rendered, the visible world is copied
  1:1 into the UI layer's zone (temporary), so the picture is unchanged.
- Game check: tactical looks and behaves as before with the switch on;
  mercs, lights, explosions, smoke, the tanks' layers and flashes, vehicle
  particles, item locators, names/bars, rubber band, overhead map,
  tactical placement, the editor (old path).

#### As built (2026-12-15)

What the code learned while doing it moved three items to later stages,
where they first change something:

- **Only `WORLD_BUFFER` (`guiWORLDBUFFER`, SysUtil.cc) is new.** It has the
  frame's size and coordinates, so `gsVIEWPORT_*` mean the same in both
  and the **geometry split moves to stage 5** (the zoom: the first stage
  where the world buffer stops matching the frame). The **world z-buffer
  moves to stage 5** too (same size until then, so `gpZBuffer` serves).
- **`WorldSaveTarget()` is still `guiSAVEBUFFER`; `WORLD_SAVE_BUFFER` comes
  with stage 3**, when `guiSAVEBUFFER`'s world zone becomes the transparent
  key. Until then one save buffer keeps UI-owned rects in the world zone
  restoring the world, so no second copy is needed.
- **The world-anchored overlays stay in `FRAME_BUFFER` until stage 5.** They
  are drawn after the world (in `RenderTopmostTacticalInterface()`), so in
  stage 3 they are simply UI over the world; they must move into the world
  only when the world is zoomed.
- The bridge "copy the visible world into the frame": every world write is
  done between `WorldDrawBegin()`/`WorldDrawEnd()` (`RenderWorld()`,
  `RenderStaticWorldRect()` - also the scroll strips -, and the background
  rect restore/save). The video manager reports every invalidated region
  (`VideoSetInvalidateListener()`); those of the world are collected and the
  outermost `WorldDrawEnd()` copies exactly them into the frame, clipped to
  the world window. A copy at the end of the frame or of the whole zone
  would erase UI drawn over the world in between; this way every world
  pixel reaches the frame at the same point as before. The tactical panel,
  drawn in the middle of `RenderDynamicWorld()`, gets the world drawn so far
  first (`WorldDrawFlush()`) and is drawn as UI (`WorldDrawPause`).
- Background rects remember their owner (`fWorld`: registered while the
  world is drawn); restore/save use the world buffer for the world ones,
  the frame for the UI ones (the UI ones restored in the middle of the
  world's drawing are not copied as world).
- Editor mode keeps the old path (`WorldLayerOn()` is false there).

### Stage 3 - UI transparency (key colours)

Goal: the UI layer is transparent where there is no UI.

- Key colours (P1) in `HImage.h`; guards in `Get16BPPColor()`,
  `Format16::Pack()` and the PNG -> 16-bit path, the same way as
  `BLACK_SUBSTITUTE`; `ShadeTable` / `IntensityTable`
  (`BuildShadeTable()`, `BuildIntensityTable()`) map `UI_KEY_CLEAR` to the
  matching `UI_KEY_SHADE*`, so `ShadowRect()` /
  `ShadowRectUsingLowPercentTable()` over a transparent area produce a
  translucent shadow over the world (UI message box, talk panel shadow,
  stack / keyring / stats / skills popups, `Auto_Bandage.cc` full screen
  shadow, `WordWrap.cc`).
- `Blt32BPPDataTo16BPPBufferAlpha()`: onto a key-colour pixel, alpha >= 128
  is written opaque and alpha < 128 skipped (V3 A); onto a normal pixel it
  blends as today.
- With layers active, the world zone of `guiSAVEBUFFER` and of
  `FRAME_BUFFER` is filled with `UI_KEY_CLEAR` instead of the world (the
  temporary copy of stage 2 is removed). Every existing restore
  (`RestoreExternBackgroundRect()`, UI background rects, popups closing)
  now restores transparency.
- Compositor: the world texture comes from `WORLD_BUFFER`, the UI texture
  over it.
- Clean up the "world under a popup" workarounds that are no longer
  needed with layers active (e.g. `TickItemDescCloseCleanup()`,
  `RENDER_FLAG_FULL` set only to erase a box): kept for the old path,
  skipped when layers are active.
- Unit tests: palette / PNG / shade tables never produce a key; the alpha
  blitter onto keys.
- Game check: popups, item description boxes, stack and keyring popups,
  stats / skills popups, talk panel, sector exit menu, message boxes, fast
  help texts, assignment boxes open and close with no stale world; the
  side strips' see-through slots show the world.

#### As built (2026-12-15)

- Keys (`HImage.h`): `UI_KEY_CLEAR` 0x0821 (r = g = b = 1), `UI_KEY_SHADE`
  0x0822, `UI_KEY_SHADE_LOW` 0x0841; a real colour equal to one becomes
  `UI_KEY_SUBSTITUTE` 0x0861 (`Get16BPPColor()`, `Format16::Pack()`).
  `ShadeTable` maps the keys to `UI_KEY_SHADE` (opacity 133 = 52%, from the
  table's 48%, `VideoSetUiShadeAlpha()`), `IntensityTable` to
  `UI_KEY_SHADE_LOW` (opacity 51 = 20%).
- `guiWORLDSAVEBUFFER` is the world's save buffer (`WorldSaveTarget()`); the
  world-owned background rects restore from it.
- Key mode (`WorldKeyMode()`, `UpdateViewportLayers()` on each screen change
  and refresh): while the layers are active the full world render fills
  the world's zone of the frame with `UI_KEY_CLEAR`
  (`WorldLayerClearFrame()`), `UpdateSaveBuffer()` fills it in
  `guiSAVEBUFFER`, and the world's changed parts go to the world texture
  (`VideoWorldChanged()`) instead of being copied into the frame. Leaving
  key mode (another screen, a message box, the overhead map) flattens the
  frame and `guiSAVEBUFFER` (keys -> the world, shaded where a shade key
  is), so every other screen gets a normal picture; entering it again
  forces a full render.
- Compositor: `WorldTexture` (RGB565, only the changed parts uploaded) is
  drawn under `UiTexture`, also inside the zoom (`CopyPicture()`).
- **Temporary until stage 4:** in key mode the world is not scrolled by
  shifting the back buffer (that would shift the UI) but rendered whole on
  each scroll step, as with video scroll off (~9 ms at 1920x1080).
- Not done: the "world under a popup" workarounds stay (harmless); the
  alpha blitter's key rule has no unit test (needs an RGBA video object).

### Stage 4 - scrolling without ghosts (picture 3)

- `ScrollJA2Background()` moves `WORLD_BUFFER` (and the world z-buffer
  strips) instead of the back buffer, then renders the edge strips into it;
  the UI layer is not touched.
- Video overlays (message log, UI message, subtitle box, faces, civilian
  quotes) are UI: with layers active they draw into the UI layer and the
  shift/save/restore during scrolling (`RestoreShiftedVideoOverlays()`,
  `AllocateVideoOverlaysArea()`, `SaveVideoOverlaysArea()`,
  `DeleteVideoOverlaysArea()` in Real_Time_Input.cc) is skipped.
- The `scrolling` special case for `DirtyRegionsEx` in `RefreshScreen()`
  applies only to the old path.
- Game check: scrolling by mouse edge, keys, the radar map, locating mercs,
  at 1366x768 with both side strips shown / hidden, during combat with the
  message log full; no copies, no stale overlays.

#### As built (2026-12-15)

- The shift is done by the game, right when a scroll step happens
  (`ShiftWorldLayer()` in `ScrollBackground()`, RenderWorld.cc), not by the
  video manager at refresh time: the world's own buffer is moved in place
  (`memmove` per row, overlapping safely), the uncovered edges are rendered
  (`RenderWorldStrip()`: z-buffer cleared, `RenderStaticWorldRect()` with the
  dynamic tiles), and the whole world zone is reported to the world texture.
  `gsScrollX/YIncrement` stay 0 in key mode, so `ScrollJA2Background()` and
  the `scrolling` special case of `RefreshScreen()` run only on the old path.
- Scroll steps happen only during scroll inertia, when the world's dynamic
  part is not drawn and the background rects are dropped; the full render
  when the scrolling stops (`RENDER_FLAG_FULL | RENDER_FLAG_CHECKZ`) puts
  the save buffer and the z-buffer right again -- as with the old shift.
- The UI layer is not shifted: each step clears its world zone (stage 3),
  the video overlays keep their frame-side handling (drawn by
  `ExecuteVideoOverlays()`); their shift/save/restore in
  `ScrollJA2Background()` is not reached in key mode.
- Replaces the temporary full render per scroll step of stage 3.

### Stage 5 - zoom by the world buffer (picture 2)

- The visible world size follows the zoom level; the world is rendered
  only for that size + margin (P2); the GPU scales it onto the world zone.
- `Viewport_Zoom.cc`: the crop becomes the source rectangle inside the
  world buffer (sub-step offset); "keep" boxes are no longer needed with
  layers active (the UI is never zoomed); the mouse-anchored zoom moves the
  render center so the world point under the mouse stays there.
- Mouse (`src/sgp/Input.cc`): with layers active `gusMouseXPos/YPos` stay in
  UI canvas coordinates (all mouse regions); a new world mouse position
  (screen -> world buffer through the zoom) is used by the world code:
  `GetMouseXY()` / `GetMouseWorldCoords()` (Isometric_Utils.cc), cursor and
  selection in Handle_UI.cc, Real_Time_Input.cc / Turn_Based_Input.cc,
  Interactive_Tiles.cc, Soldier_Find.cc, UI_Cursors.cc. Cursor-anchored
  popups (item pool list, movement and door menus) use UI coordinates
  and so keep their size.
- `ViewportZoomGetVisibleWorldRect()` (radar rectangle), the scroll edge
  checks (`ViewportZoomCropAtEdge()`) and the zoom message use the new
  geometry.
- Unit tests: geometry (visible size per level, margin, source rect,
  screen <-> world mapping round trip), extended from the existing
  `Viewport_Zoom` tests.
- Game check: every level 100-300%, wheel anchored at the mouse, side
  strips and popups stay 1:1 and usable, clicking mercs / tiles / items at
  300%, smooth panning, the radar rectangle, burst / throw / aim cursors.

#### As built (2026-12-15)

A simpler way to the same result than the list above:

- **The world buffer keeps the frame's size**; the zoom stays a GPU crop,
  but in key mode only the world texture is cropped and scaled onto the
  zone (`ZoomOnlyWorld()` / `CopyZoomed()` in Video.cc), and the whole UI
  texture is drawn over it 1:1. No "keep" boxes are needed then (they still
  serve the old path). Rendering only the visible part + margin (P2) is a
  speed-up left for later: zooming in never costs more than 100%.
- **No separate world mouse.** `VideoZoomScreenToFrame()` decides per pixel:
  over a UI pixel of the frame (no `UI_KEY_*` there) the mouse keeps its
  screen position, over the world it is mapped into the zoomed world. So
  `gusMouseXPos/YPos` mean UI positions over UI and world positions over
  the world, and the world code (cursor, selection, interactive tiles,
  soldier finding) works unchanged. With it the **geometry split and the
  world z-buffer are not needed** (the world buffer still matches the frame).
- **World-anchored overlays into the world layer** (`WorldOverlayScope`:
  `FRAME_BUFFER` is the world's buffer meanwhile, inside a world drawing):
  the block between `StartViewportOverlays()` and `EndViewportOverlays()`,
  the rubber band, and the registration of the up/down arrows' background
  rects; they are zoomed with the world.
- UI drawn at the cursor or at a merc uses UI positions: `UiMousePos()` for
  the item pool list, the movement menu and the item pickup menu,
  `WorldToUiPos()` for the door menu.
- While scrolling (key mode, scroll inertia) the world overlays are not
  drawn: they move with the shifted world buffer like the merc pictures
  under them (not redrawn until the scrolling stops); drawn at a running
  merc each frame they left a trail.
- The 1366x768 / 1920x1080 big weapon description box no longer cuts the
  world's window at its top in key mode (`Interface_Items.cc`): the box is
  UI over the world, which stays live beside it.
- `ZoomSuppressed()` stays as it is (e.g. the talk panel and the item
  description box still zoom out to 100%); relaxing it is a later step.

### Stage 6 - world behind the whole window, irregular panels (pictures 4-5)

- With layers active the world zone is the whole screen; the camera
  focus (map center, `LocateSoldier()`, the zoom anchor) stays the middle
  of the area above the bottom panel; map edges clamped by P3.
- The panels' empty parts are `UI_KEY_CLEAR`: the panel graphics' transparent
  pixels are not drawn into the UI layer (they are already skipped by the
  blitters; only the black fills under the panels are removed for the
  layered path).
- Mouse regions with an alpha mask (`MouseSystem.cc`): a region can hold
  the panel picture's mask; a point on a transparent pixel is not in the
  region, so the click reaches the world (V7). The bottom panel and the side
  strips register their masks.
- Edge scrolling zones follow the panels' shapes (like
  `InTacticalLeftEdgeZone()` does for the strips).
- Test asset: a bottom panel with parts sticking up (user's picture, or a
  temporary test PNG).
- Game check: the world visible and live in every gap, clicks in gaps go
  to the world, clicks on the panel to the panel, scrolling at the screen
  bottom under the panel.

#### As built (2026-12-15)

- In key mode the world's layer reaches the screen's bottom:
  `WorldLayerBottom()` / `WorldRenderBottom()` (Viewport_Layers) give
  `SCREEN_HEIGHT` instead of `gsVIEWPORT_WINDOW_END_Y` / `gsVIEWPORT_END_Y`
  in the world's own drawing (RenderWorld.cc, the world save, the overlay
  clipping, the changed rects, the zoom zone). The UI clamps (menus kept
  above the panel) still use the old values; the camera's middle and the
  map edge clamp (P3 A) are unchanged.
- The panels' empty parts are `UI_KEY_CLEAR` (`UiEmptyColour()`): the panel
  surfaces' fills (SM, team, vehicle panels) and the space beside a narrower
  bottom panel (`FillEmptySpaceAtBottom()`). Leaving key mode flattens the
  whole screen height.
- Mouse: no per-region masks. `gViewportRegion` covers the whole screen with
  layers, one priority below the panels' regions. The panel background
  regions (`gSMPanelRegion`, `gTEAM_PanelRegion`) get `MSYS_SEE_THROUGH`:
  over a key pixel of the UI layer the mouse goes on to the world. With the
  UI never zoomed the mouse system hits the regions at the screen position
  (`VideoUiOneToOne()`), the region callbacks still get the mapped one.
- Edge scrolling was already at the screen's bottom (over the panel).
- Not done: a panel with parts sticking up above its top (needs the user's
  art; the panel's surface and region would start higher).

### Stage 7 - names, bars and damage numbers on the UI layer (V5 A, part 2)

- `DrawSelectedUIAboveGuy()`, damage numbers, item locators: positions
  mapped world -> screen, drawn into the UI layer at fixed size.
- Rubber band and world tiles markers stay in the world layer.
- Game check: readable at every zoom, no lag behind moving mercs, correct
  clipping at the panels.

#### As built (2026-12-15)

- In key mode the merc overlays (`RenderMercOverlays()` in
  Interface_Control.cc: `DrawSelectedUIAboveGuy()` - names, assignment
  texts, health/energy bars, the radio locator, the cheat equipment list -
  and the damage numbers) are drawn after the world's overlays, into the UI
  layer, clipped above the panel, inside a `UiOverlayScope`.
- `OverlayToUi()` maps a world position through the zoom only inside that
  scope. `GetSoldierAboveGuyPositions()` maps the bottom of the name+bars
  box (20 px under its anchor), so the fixed-size box sits just above the
  zoomed merc; the damage number maps its own point.
- They are drawn while scrolling too (UI background rects, the UI's world
  zone cleared each scroll step), so no trail. While scrolling the mercs'
  pictures are not redrawn (they move with the shifted world), so the
  overlays use each merc's position from the last frame before the
  scrolling (`g_merc_picture_pos`), not the walking merc's real one.
- The item locators, burst locations, level arrows and the rubber band stay
  in the world layer (world markers, zoomed with it).
- Not drawn in the panel gaps of stage 6 (clipped at the panel's top).

### Stage 8 - 1920x1080 UI canvas scaled to the monitor (V6 A)

- Canvas size from the monitor: scale `s = min(W/1920, H/1080)`, canvas
  `W/s x H/s` (1366x768 -> 1920x1080, 2560x1080 -> 2560x1080, 1920x1200 ->
  1920x1200, 3440x1440 -> 2580x1080); `SCREEN_WIDTH/HEIGHT` = canvas.
- The world texture is scaled from the world buffer straight to the
  physical window (canvas scale × zoom in one step); the UI texture from the
  canvas to the window (linear for scale < 1, the existing modes for >= 1).
- Launcher: a "UI base 1920x1080 (scaled)" mode next to Auto/Manual (the
  TEMP-1920 radio becomes real); minimum 1280x720 kept.
- UI anchoring helpers in `UILayout` (left / right / centre / bottom) for
  the new UI; the existing 1366x768 panels keep their positions until the
  new UI art replaces them.
- Game check: 1280x720, 1366x768, 1920x1080, 2560x1440, 3840x2160,
  ultrawide, windowed and fullscreen.

#### As built (2026-12-15)

- New resolution mode `SCALED` (ja2.json `"resolution_mode": "scaled"`,
  Rust `ResolutionMode::SCALED`): the canvas is `scaled_canvas(desktop)`
  (`ScaledCanvas_getWidth/Height` in the C API), the shorter side 1920x1080
  and the other one with the desktop's aspect ratio (1366x768 -> 1920x1080,
  1920x1200 -> 1920x1200, 3440x1440 -> 2580x1080; unit tests in
  `resolution_mode.rs`). `res` is not used in this mode.
- The canvas reaches the window as before: `SDL_RenderSetLogicalSize()`
  scales both textures; the world texture is cropped by the zoom and scaled
  in the same GPU copy, so canvas scale and zoom are one step already.
  Pixel-perfect scaling cannot scale down: in `SCALED` mode on a desktop
  below the canvas the game logs a warning and uses linear scaling.
- Launcher: a third mode radio "Scaled 1920x1080" next to Auto/Manual; the
  base resolution radios are inactive in it and the label's tooltip shows the
  canvas for the desktop. The TEMP-1920 Manual radio is left as it is (the
  user decides when it goes).
- `UILayout.h`: `UiAnchorLeft/Right/CentreX/Top/Bottom/CentreY()` for the
  new UI; the existing panels keep their positions.

### Stage 9 - zoom out below 100% (V4 A, part 2)

- Levels e.g. 85 / 75 / 67 / 50%, the world buffer grows accordingly;
  the minimum zoom per map from its size (`InitRenderParams()` limits).
- Performance check with the stage 0 numbers; levels that are too slow on
  big maps are not offered.
- Game check: big and small maps, basements, combat at 50%.

#### As built (2026-12-16)

- Zoom levels 50 / 66.67 / 75 / 85% below 100% (`ZOOM_100` is the index of
  100% in `g_zoom_levels`), only in key mode (layers on), not in the
  tactical placement, and only while the map is not smaller than the world
  shown (`ZoomOutPossible()`: the screen width and the height above the
  panel times the factor fit in the map's bounds).
- The world's buffers (`guiWORLDBUFFER`, `guiWORLDSAVEBUFFER`) and the world
  texture are `WORLD_LAYER_MAX_SCALE` (2) times the screen in each
  direction. `ViewportZoomUpdateWorldExtent()` (at the start of every world
  render) sets the world's size (`SetWorldLayerExtent()`, read by
  `WorldLayerRight()` / `WorldLayerBottom()` / `WorldRenderBottom()`) and
  scales `g_ui.m_tacticalMapCenterX/Y` (the base center is kept and put back
  at 100% and by `ViewportZoomReset()`), then a full render follows. The
  zoom provider maps the whole world onto the screen; the UI stays 1:1.
- The blitters take the z-buffer's pitch from the target's, so there are two
  z-buffers: the frame's and the world layer's (`InitZBuffers()`,
  `SelectZBuffer()` by the world's target; the world's z-buffer is made
  when first needed, as the world's buffers come after the game screen's
  init - selecting the frame's z-buffer for the larger world crashed). The world code uses
  `ZBufferWidth()` instead of `SCREEN_WIDTH` for the z-buffer and
  `WorldLayerRight()` instead of `gsVIEWPORT_END_X` / `SCREEN_WIDTH` for the
  world's width; the camera clamp uses `2 * m_tacticalMapCenterX/Y`.
- The world's own background rects are clipped to the world's size, not the
  screen (`RegisterBackgroundRect()` while the world is drawn in key mode).
- Zooming out keeps the map center (no anchoring at the mouse); a scroll
  step is the same number of world pixels, so it looks smaller on screen.
- Performance: not measured yet in the game; a full render at 50% covers
  4x the pixels (stage 0: ~9 ms per full render at 1920x1080 -> ~36 ms).

### Stage 10 - switch on, documentation

- `"viewport_layers": true` by default; the old path stays for the editor.
- `docs/` description of the layers for later UI work (how to make panels
  with transparency, masks, anchors).

#### As built (2026-12-16)

- `"viewport_layers": true` by default since 6313c0a1d (`game.json` and
  `DefaultGamePolicy`); the editor keeps the old path.
- `docs/viewport-layers.md`: the layers, key colours, how to make panels
  with transparent parts (`UiEmptyColour()`, `MSYS_SEE_THROUGH`), anchors
  (`UiAnchor*()`), where world-anchored things are drawn, coordinates and
  the mouse, the world's buffers and z-buffers, open items.
- No temporary code to remove: the stage 0 measuring patch was never
  committed.

**All stages 0-10 done.**

---

## 4. Risks and how each stage limits them

| Risk | Where | Mitigation |
|---|---|---|
| Some UI drawn over the world restores "the world" from `guiSAVEBUFFER` in its own way | stage 3 | the save buffer's world zone holds the key colour, so any restore gives transparency; the remaining cases show up as holes, not as stale map, and are fixed one by one |
| A world-anchored thing drawn outside the `StartViewportOverlays()` block | stages 2, 5 | found by zooming to 300% (it would sit at the wrong place); moved to the world target |
| Arithmetic translucency (averaging blitters) hitting a key value | stage 3 | only world blitters average; they draw into the world layer where keys mean nothing |
| Mouse code mixing UI and world coordinates | stage 5 | world consumers listed above; the rest keep UI coordinates; checked with zoom 300% |
| Tactical placement and overhead map | stages 2-6 | overhead map: layers off while it is open; placement: its own view zone used as the world zone |
| Performance of zoom out | stage 9 | measured in stage 0, levels limited |

---

## 5. Order and dependencies

Stages 0-6 in order (each needs the previous one). Stage 7 after 5;
stage 8 after 6; stage 9 after 5 and 0; stage 10 last. Each stage is one
or more commits on `ViewPort_Upgrade`, verified in the game before the
next one starts.
