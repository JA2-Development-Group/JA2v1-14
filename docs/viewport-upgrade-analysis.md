# Viewport upgrade: world and UI as separate layers (analysis)

Branch `ViewPort_Upgrade` (from `ja2master` b8adcfc97), 2026-12-15.

The goal: the world (map, mercs, vehicles, buildings) is scaled and
scrolled on its own, and the whole user interface is an independent overlay
over it, with a fixed position and size on the screen, any shape, no
artifacts, and one base UI resolution (1920x1080) for the whole project.

This document explains how the screen is built today, why the reported
artifacts happen, what the target architecture looks like inside the
current engine, what it costs, and which decisions are needed before a
plan.

---

## 1. How a tactical frame is built today

### 1.1 Buffers

All of them are 16-bit RGB565 software surfaces of the size of the
screen (`SCREEN_WIDTH x SCREEN_HEIGHT`), see `src/sgp/Video.cc`:

| Buffer | What it holds |
|---|---|
| `FRAME_BUFFER` (`FrameBuffer`) | The frame being composed: the world **and** every piece of UI drawn over it. |
| `guiSAVEBUFFER` | The static world without the dynamic objects (`UpdateSaveBuffer()`), plus the panels' backgrounds. Used to "erase" things: background rects, `RestoreExternBackgroundRect()`, closing popups. |
| `BACKBUFFER` (`ScreenBuffer`) | What is on the screen: dirty rectangles are copied into it from `FRAME_BUFFER`; video overlays (message log) are drawn straight into it. |
| `gpZBuffer` | Z values of the world, screen sized. |
| `ScreenTexture` (GPU) | The back buffer uploaded each refresh (only the changed rectangle) and drawn to the window. |

The GPU (SDL2 renderer, OpenGL) only does the final step: upload, scale to
the window (`SDL_RenderSetLogicalSize`, the PERFECT / NEAR_PERFECT / LINEAR
modes, stretch to fill) and, since `Mouse_Wheel_Scroll`, the zoom.

### 1.2 Order of one tactical frame (`GameScreen.cc`)

1. `ScrollWorld()` - camera movement.
2. `RenderWorld()` - the world into `FRAME_BUFFER`, only inside the
   rectangle `gsVIEWPORT_START_X..END_X x gsVIEWPORT_WINDOW_START_Y..WINDOW_END_Y`.
3. `RenderTopmostTacticalInterface()` - world-anchored overlays (names and
   bars over the mercs, damage numbers, locators, arrows), then popups, the
   **side strips** (`RenderTacticalSideStrips()`), menus, buttons, boxes -
   all into the same `FRAME_BUFFER`, over the world.
4. `RenderRadarScreen()`, `ExecuteVideoOverlays()` (message log).
5. `RefreshScreen()` (`Video.cc`): dirty rectangles `FRAME_BUFFER` ->
   `BACKBUFFER`; while scrolling `ScrollJA2Background()`; upload; zoom;
   present.

So the world and the UI end in **one picture**. Nothing below step 5 can
tell a world pixel from a UI pixel.

### 1.3 Scrolling (`ScrollJA2Background()`, `Video.cc`)

An optimisation from 1998: instead of rendering the whole world after a
camera step, the **displayed picture** (`BACKBUFFER`) is moved by the scroll
step (`SDL_BlitSurface(Dest, &SrcRect, Dest, &DstRect)`, the full screen
width x the viewport height), and only the uncovered strips at the edge are
rendered (`RenderStaticWorldRect()`). During the scroll (`g_scroll_inertia`)
the dynamic world is not rendered at all; after it a `RENDER_FLAG_FULL`
redraws everything.

This is correct only if **nothing but the world** is inside the moved
rectangle. In the original game (640x480) that was true: the viewport was
the whole width above the bottom panel, and the few overlays (message
log) had their own save/restore (`RestoreShiftedVideoOverlays()`).

### 1.4 Zoom (`Viewport_Zoom.cc` + `RenderZoom()` in `Video.cc`)

Variant A chosen in `Mouse_Wheel_Scroll`: the world is still rendered 1:1
into the whole frame; at refresh a part of the frame (the crop, e.g.
640x293 at 300%) is scaled by the GPU onto the viewport zone. Boxes that
must stay 1:1 (message log, subtitle box, paused box, tactical placement)
are copied back from the unzoomed frame as "keep" rectangles. The mouse is
mapped back with `VideoZoomScreenToFrame()`.

---

## 2. Causes of the reported problems

### 2.1 Picture 2: the side strips disappear when zoomed

The strips are drawn **into the frame** at the screen edges (x 0..55 and
1864..1919). The zoom shows only the crop of the frame, which at 125-300%
lies inside the frame, so the strips are outside it and are not shown.
Anything inside the crop (a popup, a strip on a narrower screen) is zoomed
together with the world. "Keep" boxes cannot fix this in general: a keep
box is a rectangle copied 1:1 with **the unzoomed world under it** - for a
strip with see-through slots the slots would show a different, unzoomed
piece of the map.

### 2.2 Picture 3: the strips are copied many times while scrolling

1. Every frame `RenderTacticalSideStrips()` draws the strips into
   `FRAME_BUFFER` and invalidates their rectangles.
2. `RefreshScreen()` copies those rectangles to `BACKBUFFER` - the strips
   are now in the displayed picture.
3. `ScrollJA2Background()` moves the displayed picture by the scroll step -
   **with the strips in it** - and renders only the new edge strips of the
   world.
4. Next frame: the strips are drawn again at their fixed place, the old
   copy has moved by one step. Every step leaves one more copy, so the
   screen fills with a trail of strips at regular intervals (the scroll
   step), exactly as on the screenshot.

The world that should be under the strip's old place was never in the
displayed picture (the strip covered it), so even a "remove the strip
before the shift" would leave a hole. **Any** UI element inside the
viewport rectangle that does not span its whole width/height has the same
problem; only video overlays have a special restore path.

### 2.3 Pictures 4 and 5: stale map between parts of an irregular panel

The world is rendered only inside one rectangle, down to
`gsVIEWPORT_WINDOW_END_Y`. Everything below belongs to "the panel area":
it is drawn from the panel graphics or `guiSAVEBUFFER` and never rendered
by the world renderer again. If the bottom panel has parts sticking up and
`gsVIEWPORT_WINDOW_END_Y` is put at the top of those parts, the gap between
them is outside the world rectangle: it keeps whatever was drawn there once
(the stale piece of map in the red frame - the same on both screenshots
although the camera moved). If the rectangle is put lower instead, the
parts sticking up are inside the world rectangle and get the ghosting of
2.2. A non-rectangular world area is impossible in this pipeline.

### 2.4 Common root

All three are one problem: **the world and the UI share one buffer**, and
the optimisations (shift while scrolling, crop while zooming, restore from
the save buffer) treat that buffer as if it held only the world.

---

## 3. Target architecture (inside the current engine)

No rewrite of the renderer is needed. The world renderer (CPU, 16-bit
blitters, z-buffer, tiles, soldiers, the PNG/vehicle layers) stays as it
is; only **where it draws** and **how the screen is put together** change.

```
            CPU (as today)                          GPU (SDL2 renderer)
  +-------------------------------+
  | WORLD layer                   |   world texture   +--------------------+
  |  WORLD_BUFFER  (world size)   | ----------------> | 1. world, scaled   |
  |  WORLD_SAVE_BUFFER, Z-buffer  |   (dirty rect)    |    by the zoom,    |
  |  scroll shift + edge strips   |                   |    whole window    |
  +-------------------------------+                   | 2. shade rects     |
  +-------------------------------+   UI texture      | 3. UI, 1:1 to the  |
  | UI layer                      | ----------------> |    UI canvas       |
  |  FRAME_BUFFER (UI canvas)     |  key colour ->    | 4. mouse cursor    |
  |  guiSAVEBUFFER (UI backgrounds|  alpha 0 at       +--------------------+
  |  + "transparent" key colour)  |  upload                    |
  +-------------------------------+                    window (any size)
```

### 3.1 World layer

- New buffers `WORLD_BUFFER`, `WORLD_SAVE_BUFFER` and the z-buffer, of the
  **world size**: the part of the world on the screen in world pixels =
  the world zone / zoom (e.g. 1920x1080 at 100%, 640x360 at 300%,
  2560x1440 at 75%).
- `RenderWorld()`, `RenderTiles`, the world's background rects,
  `UpdateSaveBuffer()` and the world-anchored overlays (the block between
  `StartViewportOverlays()` and `EndViewportOverlays()`, which already sets
  its own clipping and font buffer) draw there.
- Scrolling shifts **only this buffer** - there is no UI in it, so nothing
  can be copied. The existing strip optimisation keeps working.
- The `gsVIEWPORT_*` values become the world buffer's geometry; UI code
  that used them as "the screen area above the panel" gets its own values.

### 3.2 UI layer

- `FRAME_BUFFER` keeps being the UI's drawing surface: all the existing UI
  code (113 files, ~820 uses of `FRAME_BUFFER`) keeps drawing as it does.
- Where there is no UI, the UI layer holds a reserved **key colour**
  (`transparent`). The region of `guiSAVEBUFFER` that today holds the world
  holds this key colour instead. Result: every existing "erase by
  restoring the background" path (`RestoreExternBackgroundRect()`, popups,
  boxes, background rects of the UI) automatically restores
  **transparency** instead of a (possibly stale) piece of the world. Most of
  today's workarounds for the world under popups (e.g. the item description
  box's close cleanup, `RENDER_FLAG_FULL` only to erase a box) become
  unnecessary.
- At upload, the changed rectangle is converted: key colour -> alpha 0,
  everything else -> alpha 255 (a simple loop over the dirty rectangle).
- The key colour must never appear in real graphics: the 16-bit palette and
  PNG conversion map that one value to its neighbour (one place in the
  palette creation and one in the PNG path).

### 3.3 Composition (GPU, `RefreshScreen()`)

1. The world texture, scaled by the zoom onto the **whole window** (or the
   world zone), with the existing quality modes (NEAR_PERFECT oversampling
   already exists in `RenderZoom()`).
2. Translucent shading over the world (if any UI darkens the world behind
   it) as GPU rectangles with alpha.
3. The UI texture with alpha blending, scaled from the UI canvas to the
   window.
4. The mouse cursor (already drawn separately when zoomed).

Zoom then is just the source rectangle / size of the world texture: no
crop of a mixed picture, no "keep" boxes, the UI never zooms.

### 3.4 What this gives

| Requirement | Result |
|---|---|
| World scaled and moved on its own | yes: own buffer, own size, own scroll |
| UI as an independent overlay | yes: own texture, composed on the GPU |
| UI keeps position and size while zooming/scrolling | yes: the UI canvas never moves or scales with the world |
| No artifacts | yes: nothing of the UI is in the shifted/cropped world buffer |
| Any shape of the UI | yes: transparent pixels show the world, which covers the whole window |
| Gaps between panels always up to date | yes: the world is rendered behind the panels too |
| Zoom independent of the UI resolution | yes: zoom changes only the world buffer size |

---

## 4. Points that need extra care

1. **World-anchored overlays** (merc names and bars, damage numbers,
   locators, the rubber band, item pool lists, cursor menus). In the world
   layer they are zoomed with the world (as today). The modern way is the
   UI layer at a world -> screen mapped position: always readable, fixed
   size. Both are possible; the second needs the mapping in every such
   place (decision V5).
2. **Mouse**. UI mouse regions stay in UI canvas coordinates (no change).
   World mouse positions go through one mapping screen -> world buffer
   (today's `VideoZoomScreenToFrame()` generalised). Irregular panels need
   a hit test by the panel's alpha mask, or a click in a transparent gap
   would hit the panel's rectangular region (decision V7). Edge scrolling
   zones follow the panels' shapes (`InTacticalLeftEdgeZone()` already does
   this for the strips).
3. **Translucent UI over the world.** JA2 art is 1-bit transparent, so the
   key colour covers it. Soft (anti-aliased) edges of new PNG panels and
   darkening shadows over the world need either a threshold (alpha >= 50%
   opaque), or panels' backgrounds drawn as their own GPU textures under the
   UI texture, or an extra alpha plane (decision V3).
4. **Screens without the world**: overhead map, tactical placement, editor,
   laptop, strategic map. They are UI-only (the world layer is hidden or not
   used). The **editor stays on the old single-buffer path** (decision V8).
5. **Fades and screenshots** read the back buffer today; with layers the
   fade becomes a GPU black rectangle with alpha and the screenshot reads
   the composed picture (`SDL_RenderReadPixels`).
6. **Map edges and zoom out.** The camera limits (`ApplyScrolling()`) use
   the viewport size; with a world buffer larger than the screen (zoom out)
   small maps may not fill it: the minimum zoom per map follows from its
   size, or black margins are allowed (decision V4).
7. **Video overlays** (message log) move to the UI layer; their
   shift/restore code during scrolling is no longer needed.

---

## 5. Performance

Estimates to be measured in stage 0 (section 8).

| Part | Today | Layers |
|---|---|---|
| World rendering (CPU) | always the whole screen at 1:1, also when 300% shows only 1/9 of it | only the visible world: zoom in = fewer pixels (300%: 1/9 of the work), zoom out = more (75%: 1.8x, 50%: 4x) |
| Copy frame -> back buffer | every dirty rectangle | world: none (the world buffer is uploaded directly); UI: dirty rectangles |
| Upload to GPU | one texture, dirty union | two textures, dirty rectangles; the UI upload converts the key colour (one compare per pixel, a full 1920x1080 UI refresh ~1-2 ms, normally only small rectangles) |
| GPU composition | 1-3 textured quads | 3-5 textured quads with blending - negligible for any GPU of the last 15 years |
| Scrolling | shift + strips (with the ghosting) | shift + strips of the world buffer only |

Expected result: the same or better frame time at 100-300%; zoom out
costs CPU in proportion to the number of world pixels (the 16-bit software
blitters are the limit, not the GPU).

---

## 6. Scope and complexity

### 6.1 What changes

| Area | Files (main) | Size |
|---|---|---|
| Compositor: two textures, key colour -> alpha, zoom as world source rect, cursor, fades, screenshots | `sgp/Video.cc`, `Video.h`, `VSurface` | medium |
| World buffers and their size; z-buffer; save buffer of the world | `RenderWorld.cc`, `Render_Dirty.cc`, `GameScreen.cc` | medium |
| Viewport geometry split: world zone vs UI "area above the panel" (`gsVIEWPORT_*`, ~120 uses) | `UILayout.*`, `Interface*.cc`, `RenderWorld.cc`, `Soldier_Find.cc`, ... | medium, mechanical |
| Scroll of the world buffer only; remove the overlay shift/restore | `Video.cc`, `RenderWorld.cc`, `Render_Dirty.cc` | small |
| UI transparency: key colour in `guiSAVEBUFFER`, palettes/PNG avoid the key | `Render_Dirty.cc`, `sgp` palette + PNG | small-medium |
| World-anchored overlays to the world buffer (V5 A) | `Interface_Control.cc` (`Start/EndViewportOverlays`), `Interface.cc`, `Soldier*` overlays | small-medium |
| Removal of the zoom crop/keep boxes, mouse mapping | `Viewport_Zoom.cc`, `Video.cc`, `Input` | small |
| Irregular panels: world behind the whole window, alpha hit test | `UILayout.cc`, `MouseSystem.cc`, panel code | medium |
| UI canvas 1920x1080 scaled to the monitor, anchoring for other aspect ratios | `Video.cc`, `UILayout.cc`, launcher | medium |
| Popups/boxes cleanup paths that relied on the world under them | `Interface_Items.cc` and others | small, case by case |

### 6.2 Complexity

Medium-high: no new rendering technology, but the change touches the
heart of the tactical frame. The work divides well into stages that can be
checked in the game one by one, behind a switch (`game.json`, e.g.
`"viewport_layers": true/false`) so the old path stays available until the
new one is verified. For comparison: about the size of several of our
bigger features (Mouse_Wheel_Scroll + the tank layers + New_Inv_Sys
together), i.e. weeks of work, not months - against the months of UI art
and layout work per resolution that it saves.

---

## 7. Answers to the questions

**What causes the artifacts?** One shared buffer for the world and the UI,
plus 1998 optimisations (move the displayed picture while scrolling, crop
the picture while zooming, restore the world from a save buffer) that
assume the buffer holds only the world. Details in section 2.

**Can the world and the UI be two independent layers?** Yes. The world
gets its own buffer; the UI keeps `FRAME_BUFFER` with a transparent key
colour; the GPU composes them.

**Within the current engine or a rebuild?** Within the current engine. The
software renderer, blitters, tiles, animations and all UI code stay. What
is rebuilt is the frame assembly (`RefreshScreen()`), the buffer
ownership and the viewport geometry. A full GPU renderer (every sprite a
texture) is not needed and is not recommended (months, rewrites everything
that draws).

**Scope and complexity?** Section 6: medium-high, staged, switchable.

**Performance?** Section 5: neutral to better at 100-300%; zoom out costs
CPU in proportion to the visible world.

**Freer UI design?** Yes, that is the main gain: any shapes, panels and
strips anywhere, the world visible through every gap, no
`gsVIEWPORT_WINDOW_END_Y` tuning per panel, popups without "world under
me" cleanup code.

**One base resolution 1920x1080 with free zoom of the world?** Yes:

- The UI is designed for a 1920x1080 canvas and scaled uniformly to the
  monitor (scale = min(W/1920, H/1080)); SDL already scales the whole
  picture today (`SDL_RenderSetLogicalSize`), the layers only take the
  world out of that scaling.
- On other aspect ratios the canvas gets wider or taller (16:10 1920x1200
  -> canvas 1920x1200) and UI elements are anchored to edges or
  the centre (21:9 2560x1080 -> canvas 2560x1080, 3440x1440 -> about
  2580x1080); the world simply fills the whole window.
- 2560x1440 (x1.33) and 3840x2160 (x2, integer, perfectly sharp) look good.
- Below 1920x1080 the UI is scaled **down** (1600x900 x0.83, 1366x768
  x0.71, 1280x720 x0.67): JA2's small bitmap fonts (6-10 px) become hard
  to read. The new UI should therefore use fonts made for this (about
  14 px and more at 1920x1080), or a minimum supported resolution is set
  (decision V6).

**Drop the per-resolution UI variants completely?** For new work, yes: one
set of UI graphics for 1920x1080, GPU scaling for everything else (an
optional 2x set for 4K only if ever wanted). The existing 1280x720 /
1366x768 assets do not have to be removed now: they keep working (and get
the artifact fixes from the layers for free) until the new 1920x1080 UI
replaces them.

---

## 8. Proposed stages (for the plan)

| Stage | Content | Check in the game |
|---|---|---|
| 0 | Measurements: world render time at 1920x1080 and larger buffers; SDL blending on the target machines; choice of the key colour | numbers only |
| 1 | Compositor with two textures, switch `viewport_layers`; the world still the whole screen | picture identical to today |
| 2 | World buffers (own frame, save buffer, z-buffer), world rendering and world overlays moved there; geometry split | tactical works, no visible change |
| 3 | UI transparency (key colour in the save buffer, palette/PNG guard); popups' cleanup paths | no stale world under closed popups |
| 4 | Scrolling of the world buffer only; message log on the UI layer | **picture 3 fixed** |
| 5 | Zoom by the world buffer size; mouse mapping; keep boxes removed | **picture 2 fixed**, strips and popups stay 1:1 |
| 6 | World behind the whole window; irregular panels; alpha hit test | **pictures 4-5 fixed** |
| 7 | (optional) names, bars, damage numbers on the UI layer at mapped positions | readable at every zoom |
| 8 | 1920x1080 UI canvas scaled to the monitor, anchors for other aspect ratios, launcher | runs on 1366x768 .. 4K |
| 9 | Zoom out below 100% with a per-map minimum | performance on big maps |
| 10 | Docs, switch default on | - |

Stages 1-6 are the core; 7-9 can follow in any order.

---

## 9. Decisions

**Decided by the user on 2026-12-15: all A (V1-V9 as recommended).** In
short: two layers composed on the GPU; no interim patch of picture 3 (the
layers fix it in stage 4); key colour with hard edges now, panel
backgrounds as GPU textures with full alpha together with the new UI art;
zoom 100-300% first, zoom out in stage 9 with a per-map minimum;
world-anchored overlays in the world layer, moved to the UI layer in
stage 7; the 1920x1080 UI scaled down on smaller monitors with fonts
sized for it, minimum 1280x720 kept; clicks in transparent panel parts go
to the world (alpha hit test); the editor stays on the old path; switch
`game.json` `"viewport_layers"` until stage 10.

The options as they were proposed:

- **V1 Architecture.**
  A: two layers composed on the GPU (sections 3-8) - *recommended*.
  B: only patch today's single buffer (re-render the world under the strips
  after each scroll shift, strips as keep boxes, viewport down behind the
  panel) - fixes the screenshots on rectangles only, the UI still lives in
  the world picture, no free shapes, no zoom out.
  C: full GPU renderer (every sprite a texture) - months, not recommended.
- **V2 Interim fix of picture 3 on today's 1366x768 interface** before the
  layers are done.
  A: no, the layers fix it (stage 4) - *recommended*. B: yes, a small patch
  now (thrown away later).
- **V3 Soft UI edges / shadows over the world.**
  A: key colour only, PNG alpha >= 50% opaque (hard edges like the
  original art) first; B: panel backgrounds as own GPU textures with full
  alpha (soft edges) as an extra stage - *recommended A now, B with the new
  UI art*. C: 32-bit UI layer (rewrite of all blitters) - no.
- **V4 Zoom range.**
  A: 100-300% first, zoom out (e.g. 50/67/75/85%) in stage 9 after the
  measurements, minimum per map from its size - *recommended*.
  B: zoom out right away.
- **V5 World-anchored overlays** (names, bars, damage numbers).
  A: in the world layer (zoomed, as today) in stages 1-6, moved to the UI
  layer in stage 7 - *recommended*. B: UI layer from the start.
- **V6 Monitors below 1920x1080.**
  A: the 1920x1080 UI scaled down, new UI fonts sized for it (>= ~14 px),
  minimum 1280x720 kept - *recommended*. B: minimum 1600x900 for the new UI.
  C: keep a separate small-screen UI variant (what we want to avoid).
- **V7 Clicks in transparent parts of irregular panels.**
  A: hit test by the panel's alpha mask (click goes to the world) -
  *recommended*. B: rectangles as today (gaps are not clickable).
- **V8 Editor.**
  A: stays on the old single-buffer path - *recommended*. B: moved too.
- **V9 Switch.**
  A: `game.json` `"viewport_layers"` until stage 10, the old path kept
  meanwhile - *recommended*. B: replace directly.
