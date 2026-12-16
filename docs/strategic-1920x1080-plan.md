# Strategic screen at 1920x1080 (plan)

Branch `1920x1080_Adjustment` (from `ja2master` a717ef6da), 2026-12-16.

The goal: the strategic (map) screen uses the whole 1920x1080 canvas, as
the one target resolution of the interface. Until the new graphics exist,
the 1366x768 graphics are the base: they are placed on the 1920x1080
canvas at fixed anchors, and the new space between and below them stays
empty (black) for the new and widened graphics that come later. New work
is done for the big item pictures (`bigitems/`) only; the small/large icon
switches stay as they are (section 3.4).

---

## 1. Starting points

### 1.1 What the earlier work gives

| Work | Branch | What we have now |
|---|---|---|
| Wide strategic canvas | `Strategic_Map_Resize`, `UI_Str_Left_Side`, `New_Attach_Sys_Str` | Strategic canvas tiers 1024 / 1280 / 1366; the left column on `MAP_SCREEN_X`, the map block on `MAP_SCREEN_RIGHT_BLOCK_X` = left + `MAP_RIGHT_BLOCK_SHIFT` (canvas - 1024); bottom strip on `MAP_SCREEN_BOTTOM - 121`; asset fallback chains (`FirstUsableInterfaceAsset()`, `GetWideStrategicAsset()`). |
| 1366x768 interface | the same + `New_Inv_Sys_Tactical_1366x768`, `Vehicle_Inventories`, `Militia` | 1366x768 panels for the strategic and tactical screens (`*_1366x768.png`), gated by `isExtraWideStrategicScreen()` (157 uses), `isBigTeamPanel()`, `isBigSMPanel()`. |
| Viewport layers | `ViewPort_Upgrade` | World and UI as two GPU layers; resolution mode `SCALED`: a 1920x1080 canvas (wider/taller on other aspect ratios) scaled to the monitor; `UiAnchor*()` helpers. |

### 1.2 What a 1920x1080 canvas shows today

`UILayout::recalculatePositions()` picks the strategic canvas from the
screen size: at 1920x1080 it is the **1366x768** one, centred
(`MAP_SCREEN_X/Y` = 277, 156). The strategic screen is the 1366x768 screen
in a black frame. All `isExtraWideStrategicScreen()` code is active (the
test is `>= 1366`), so everything made for 1366x768 already works there.

The tactical screen at 1920x1080 uses the 1366 px panels at the left edge;
the world shows to the right of them (viewport layers).

### 1.3 The 1366x768 strategic layout (the base)

| Part | Graphic(s) | Position on the 1366 canvas |
|---|---|---|
| Left column, top: character info + equipment column | `CHARINFO_1366x768.png` 604x647 | x 0, y 0 |
| Left column: team list | `NEWGOLDPIECE3_1366x768.png` 604x514, `GOLDPIECEBUTTONS_1366x768.png` | x 0, y 133 (`TEAM_LIST_Y`) |
| Left column: merc inventory (open) | `MAPINV_1366x768.png` 518x613, vehicle panels 604/638x514 | x 0, y 133 (`PLAYER_INFO_Y`) |
| Map block: border + map | `mbs_1024.sti` (763 wide), `b_map_1024.pcx`; map view 688x560 (16x16 sectors of 43x35) | x 342+261 = 603; map view x 612, y 10 |
| Map block: sector inventory, stack view | `SECTOR_INVENTORY_*_1366x768.sti`, box `{261, 0, 762, 768}` right-block coordinates | over the map block |
| Map block: militia panels | `MILITIA_*_PANEL_1366x768.png` 761x647 | over the map block |
| Bottom strip | `map_screen_bottom_1366x768.png` 1366x121 | x 0, y 647 |
| Middle background | `background_middle_1366x768.png` | not drawn on 1366 (the 604 px left column meets the map block) |

---

## 2. Target layout at 1920x1080 (with the 1366x768 graphics)

```
x 0          604                      1157                          1920
y 0 +-----------+------------------------+------------------------------+
    | CHARINFO  |                        | MBS + map (763 wide)         |
    | 604 wide  |                        | map view 1166..1854, y 10..570|
    | team list |   NEW SPACE            |                              |
    | / mapinv  |   553 x 959            |                              |
y647+-----------+   (middle)             +------------------------------+
    | NEW SPACE |                        | NEW SPACE 763 x 312          |
    | 604 x 312 |                        | (for a bigger map later)     |
y959+-----------+------------------------+------------------------------+
    | bottom strip 1920x121 (1366 graphic split: left part + right part) |
y1080+-------------------------------------------------------------------+
```

- Strategic canvas 1920x1080 (`m_mapScreenWidth/Height`), `MAP_SCREEN_X/Y`
  = 0 at 1920x1080; on wider or taller canvases (2580x1080, 1920x1200) it
  is centred, as the smaller canvases are today.
- Left column: anchored to the top left, unchanged coordinates.
- Map block: `MAP_RIGHT_BLOCK_SHIFT` = 1920 - 1024 = 896, so it stays at
  the right edge with all its right-block coordinates unchanged (this is
  the existing mechanism, it only needs the new canvas width).
- Bottom strip: at `MAP_SCREEN_BOTTOM - 121` = 959 (already relative to the
  bottom). The 1366 graphic is drawn in two parts, the left one at x 0, the
  right one ending at x 1920 (the existing `BltMapScreenBottomGraphic()`
  split-and-stretch for a too narrow strip, with a split column measured on
  the 1366 graphic).
- New space: the middle 553x959, under the left column 604x312, under the
  map block 763x312. Filled with black (or a placeholder graphic, D6).

---

## 3. Design

### 3.1 A new strategic canvas tier

`UILayout`:

- `FULL_HD_STRATEGIC_SCREEN_WIDTH` 1920, `FULL_HD_STRATEGIC_SCREEN_HEIGHT`
  1080; `isFullHDStrategicScreen()` = canvas 1920x1080.
- `recalculatePositions()`: a screen of at least 1920x1080 gets the
  1920x1080 strategic canvas; the 1366 / 1280 / 1024 tiers stay for smaller
  screens.
- `isExtraWideStrategicScreen()` stays true on the new tier (it means "the
  1366x768 interface or larger"), so every 1366x768 path keeps working at
  1920x1080 without a change. Only places that really need a different
  value on the new tier test `isFullHDStrategicScreen()`.

### 3.2 Assets: 1920x1080 first, then 1366x768

One helper, e.g. `StrategicAsset("charinfo")`, builds the chain
`<name>_1920x1080.png` -> `<name>_1366x768.png` (and further the existing
fallbacks down to the original file). Every place that names a
`*_1366x768` file today goes through it. A new 1920x1080 graphic placed in
`Data/Interface` is then picked up with no code change; its new coordinates
(slots, text boxes) are added when the graphic arrives.

### 3.3 Fixed 768/1366 values to remove

The code that uses the canvas only through `MAP_SCREEN_*` follows the new
canvas by itself. A first search found these fixed values that do not:

- `g_sector_inv_box` / `g_stack_split_box` `{261, 0, 762, 768}`
  (`Map_Screen_Interface_Map_Inventory.cc`).
- `MAP_INV_BIG_PANEL_HEIGHT` tiers, `MapInvBigPanelCoversBottomStrip()`
  (`MapScreen.h/.cc`).
- `TEAM_LIST_PEOPLE_ROWS` 20 / `TEAM_LIST_VEHICLE_ROWS` 3 and the list
  graphic's height (`Map_Screen_Interface.h`).
- The bottom strip's elements in its middle part (laptop shortcuts, the
  team list scroll arrows at `MAP_SCREEN_X + 380`, the six slot boxes): each
  must be put on the left or the right part of the split strip.
- `Auto_Resolve.cc` `SCREEN_WIDTH >= 1366 && SCREEN_HEIGHT >= 768`,
  `UILayout::setWatchBar()` `== 1366 && == 768` (tactical, section 3.6).
- Map popups, ETA box, help texts, message boxes: placement and clamping
  checked against the new canvas.

Stage 1 begins with a complete search (`768`, `1366`, `MAP_SCREEN_HEIGHT`,
`isCompactStrategicScreen`, literal y values below 768) and lists the
results in this document.

### 3.4 New work for big item pictures only

User's rule (2026-12-16): the small/large icon switches are **not**
removed, but nothing new is made for the small-icon versions any more.

- The "Show Large Icons" buttons of the merc inventory and the sector
  inventory, and the tactical SM panel's switch (`m_smLargeIcons`), stay
  and keep working on the 1920x1080 tier too; their saved states
  (`MapInventory::bigImages`, `SectorInventory::bigImages`) as today.
- Every new panel, tab, layout or function is made only for the big-icon
  version (`IsMapInvBigImages()`, `IsSectorInventoryBigImages()`, the big
  SM panel). The small-icon versions keep what they have; on the 1920x1080
  tier they are placed by the same anchors as the big ones (they move with
  their column) but get no new layout, graphics or features.
- A new feature that cannot work in the small-icon version is simply not
  there (hidden or inactive) while small icons are chosen.
- The small layouts (`m_invSlotPositionMap`, `mapinv_small_1366x768.png`,
  `SECTOR_INVENTORY_*` without `_BIG`) are not converted to 1920x1080
  (no `_1920x1080` versions of them are expected).

### 3.5 Monitors other than 1920x1080

With the `SCALED` mode the canvas is 1920x1080 on every 16:9 monitor and
the GPU scales it (1366x768 monitor: x0.71, 2560x1440: x1.33, 4K: x2). The
strategic screen is laid out once, for 1920x1080. On 16:10 / 21:9 monitors
the canvas is taller / wider and the 1920x1080 strategic screen is centred
in it. Small bitmap fonts get hard to read below 1920x1080 (V6 of the
viewport analysis): the new graphics should come with bigger fonts.

### 3.6 Tactical screen

Not part of this plan's stages (D8). The tactical screen already works at
1920x1080 with the 1366 px panels at the left edge. Two fixed tests found
on the way (`setWatchBar()` exact 1366x768, `Auto_Resolve.cc`) are noted
for the tactical plan.

---

## 4. Stages

Each stage: build + unit tests, then a check in the game at 1920x1080
(`SCALED` mode, or the Manual 1920x1080 radio), commit after the check.

| Stage | Content | Check in the game |
|---|---|---|
| 0 | Layout picture: a 1920x1080 PNG composed from the 1366x768 graphics at the section 2 positions (tool in `tools/interface_preview`), for the user's look before any code | positions agreed |
| 1 | Canvas tier 1920x1080 in `UILayout`, `isFullHDStrategicScreen()`, right block shift 896, asset helper `StrategicAsset()` with the 1920 -> 1366 chain; complete search of fixed values (section 3.3), listed here | strategic screen fills the canvas, left column / map block / strip at their anchors, black new space |
| 2 | Bottom strip at 1920: split column on the 1366 graphic, each element (message log, scroll arrows, laptop shortcuts, slot boxes, clock, balance, time compression, exit) on the left or right part | strip whole, every button and text works |
| 3 | Left column: character info, team list (more rows down to the strip, D5), merc inventory and vehicle panels, popups from the list (assignment, contract, squad, train, repair) | list longer, inventories, popups at the right place |
| 4 | Map block: border buttons, map, ETA, helicopter, militia panels, sector inventory and stack view (boxes from the tier), big minimap, map popups and help | all map functions as on 1366 |
| 5 | Small/large icons (section 3.4): the switches stay; check that both versions open and work at their new places, the small ones without any new layout | both versions work after switching |
| 6 | Boxes over the map screen: item description boxes, stats / skills, money, key ring, pre-battle, auto-resolve, update box, message boxes - centring and clamping to the new canvas | every box opens fully on the screen |
| 7 | Remaining fixed values, the strategic screen on 1920x1200 and 2580x1080 canvases (centred), 1366x768 monitor in `SCALED` mode (scaled down) | full play-through check list |
| 8 | Docs: `docs/strategic-1920x1080-layout.md` - for every part of the screen its graphic name, position, size and the free space around it: the drawing guide for the new graphics | - |

After stage 8: the new graphics one by one (`*_1920x1080.png`); each comes
with its own small code step (new coordinates), in the order the user
chooses.

### Stage 0 - as built

`tools/interface_preview/strategic_layout_mock.py --data-dir GAME/Data
--out DIR`: the picture of section 2 (plain and with the parts and free
spaces marked). Agreed by the user on 2026-12-16.

### Stage 1 - as built

- `UILayout`: `FULL_HD_STRATEGIC_SCREEN_WIDTH/HEIGHT`,
  `isFullHDStrategicScreen()`; a screen of at least 1920x1080 gets the
  1920x1080 strategic canvas (right block shift 896 by the existing rule).
- Graphics (instead of a `StrategicAsset()` helper at ~137 call sites): one
  redirect at image loading. `SetImageFileRedirect()` (`sgp/HImage.h`) lets
  the game replace the file `CreateImage()` loads; on the 1920x1080 canvas
  `FullHDInterfaceFile()` (`UILayout.cc`) turns `<name>_1366x768.<ext>` into
  `<name>_1920x1080.png` when that file exists (checked once per file). So a
  new graphic only has to be put next to the 1366x768 one; the 1366x768
  file must stay (the code still tests it exists). A broken new file is
  logged and the 1366x768 one is loaded.
- `MAP_BLOCK_BOTTOM` (`UILayout.h`): the bottom of the 1366x768 blocks
  (`MAP_SCREEN_Y + 768` on the 1920 canvas, else the canvas bottom), used by
  what is on the map block but was measured from the bottom: the Show-*
  button row (`BTN_ROW_Y_LARGE`), the ETA box and the ground ETA text
  (`CLOCK_Y_START`), the sector inventory's minimap checkbox, the map
  popups' centring rectangle.
- New space kept black: under the map border (`RenderMapBorder()`, also
  erases the 768 px sector inventory's bottom), under the left column
  (`RenderTeamRegionBackground()`; the merc inventory reaches lower than the
  team list), the middle by the existing `RenderMapMiddleBackground()`.
- Bottom strip on the 1920 canvas (`BltMapScreenBottomGraphic()`): left part
  up to column 700 at x 0, the rest ending at x 1920, the gap filled with
  copies of columns 600..699 (the middle box's plain inside).

Search results (fixed values on the strategic screen), what still has to
be done and in which stage:

| Place | Value | What | Stage |
|---|---|---|---|
| `Map_Screen_Interface_Bottom.cc` `MAP_LAPTOP_SHORTCUT_X/Y_1024` | `MAP_SCREEN_Y + 664`, x 653 | laptop shortcut row: top-anchored, lands above the strip; its x crosses the split | 2 |
| `Map_Screen_Interface_Bottom.cc` `TEAM_LIST_SCROLL_ARROWS_X` | `MAP_SCREEN_X + 380` | left part, stays | 2 (check) |
| `MapScreen.cc` `ShadowRect(... MAP_SCREEN_HEIGHT - 107)` (key ring / stack popup) | down to the canvas bottom | shades the strip's left part too (already on 1366) | 3 |
| `Map_Screen_Interface.h` `TEAM_LIST_PEOPLE_ROWS` 20, `TEAM_LIST_VEHICLE_ROWS` 3 | fixed rows | longer list (D5) | 3 |
| `Map_Screen_Interface_Map_Inventory.cc` `g_sector_inv_box`, `g_stack_split_box` `{261, 0, 762, 768}`, footer y 737-746 | top-anchored 768 | right block 0..768: correct on the 1920 canvas as it is | 4 (check) |
| `Auto_Resolve.cc` `SCREEN_WIDTH >= 1366 && SCREEN_HEIGHT >= 768` | big cells | true on 1920: check placement | 6 |
| `UILayout::setWatchBar()` `== 1366 && == 768` | watched battle bar | tactical | tactical plan |

Bottom-anchored parts of the strip (`MAP_SCREEN_BOTTOM - n`: message log,
its scroll bar and arrows, exit buttons, time compression, balance, clock,
new mail icon) follow the strip by themselves; the right ones are anchored
to `MAP_SCREEN_RIGHT`, the left ones to `MAP_SCREEN_X`.

### Stage 2 - as built

- Checked: every element of the strip except the laptop shortcut row is
  anchored to the strip's own edges (`MAP_SCREEN_BOTTOM - n` with
  `MAP_SCREEN_X + n` on the left part, `MAP_SCREEN_RIGHT - n` on the right
  part) and lies wholly on one side of the split column 700: message log,
  its scroll bar and arrows, team list scroll arrows (x 380) on the left;
  balance, clock, time compression, sector name, exit buttons, new mail
  icon on the right. They follow the strip without changes.
- Laptop shortcut row (`CreateButtonsForMapScreenInterfaceBottom()`): on
  the 1920 canvas 17 px under the strip's top (y 976, as y 664 at 768) and
  moved by `MapBottomRightPartShift()` (554: how far the strip's right part
  moves), so the row stays on the same columns of the 1366 graphic (x 1207
  to 1519).
- Sector inventory open: it ends at y 768 on the 1920 canvas, so the strip
  stays whole and live under it (the 1366 code hid its buttons because the
  768 px panel covered the strip). Only the message scroll arrows and the
  team list arrows hid while the big minimap (then bottom left, over the
  strip's left part) showed - removed in stage 4, the minimap moved.
- The big merc inventory panel (y 133 + 613) ends above the strip at 1080:
  `MapInvBigPanelCoversBottomStrip()` is false there by its own test.

### Stage 3 - as built

- Team list (D5 A): `TeamListExtraRows()` (`MapScreen.cc`) - on the 1920
  canvas as many extra people rows as fit between the 1366 graphic's
  bottom (y 647) and 4 px above the strip (y 955), at the row pitch (about
  17 rows); `TEAM_LIST_PEOPLE_ROWS` = 20 + those, the vehicle rows and
  `TEAM_LIST_ROWS_HEIGHT` moved down by `TEAM_LIST_EXTRA_HEIGHT`.
- `BltTeamListGraphic()`: the 1366 graphic split at its row 424 (below the
  20th people row, above the vehicle line at 430); the plain people part
  (rows 100..423) repeated over the extra height, the vehicle part and
  bottom frame drawn that much lower. A `_1920x1080` team list graphic will
  need its own code step (its own split or none).
- Merc inventory and vehicle panels: unchanged at y 133; the team list is
  not drawn while they are open, black under them (stage 1).
- Key ring / stack popup shade: down to the canvas bottom, over the strip's
  left part, as on 1366 - kept.
- Popups from the list (assignment, contract, squad, train, repair): placed
  at the row's y and kept inside the canvas by the existing clamp; the lower
  rows are a check in the game.

### Stage 4 - as built

- Search: the map block's code (`Map_Screen_Interface_Map*.cc`,
  `Map_Screen_Helicopter.cc`, `Map_Screen_Interface_Border.cc`, the sector
  inventory) measures from `MAP_VIEW_START_X/Y`, `MAP_SCREEN_RIGHT_BLOCK_X`
  and the top; what measured from the canvas bottom was moved to
  `MAP_BLOCK_BOTTOM` in stage 1. `SCREEN_HEIGHT` there is only in full
  screen clipping and asserts.
- Big minimap (`RenderBigRadarScreenIfVisible()`, `Radar_Screen.cc`): the
  1366 panel (604x316) was at the screen's left and bottom edges, i.e. right
  beside the sector inventory; now anchored to it: right edge 1 px under
  the inventory's left edge, bottom at `MAP_BLOCK_BOTTOM`. The same place on
  the 1366 canvas (0, 452); on the 1920 canvas (554, 452), in the middle
  space, over the left column's last 50 px, clear of the bottom strip.

### Stage 5 - as built

Code review, no code change needed: on the 1920 canvas
`isExtraWideStrategicScreen()` stays true, so both icon sizes take their
1366 branches, and every one of them is anchored to the top:

- Merc inventory: big `mapinv_1366x768.png` (518x613) and small
  `mapinv_small_1366x768.png` (262x497), both at `PLAYER_INFO_Y` (y 133);
  their slots, body, labels and buttons are offsets from there. Black
  around and under them (stage 1 fills).
- Sector inventory and stack view: the big and small `*_1366x768.sti`
  grids share the box `{261, 0, 762, 768}` on the right block.
- Item description boxes over the map screen (both sizes): stage 6.
- No new layout for the small icons (section 3.4).

### Stage 6 - as built

Boxes over the map screen, where each is placed on the 1920 canvas:

| Box | Placement | Change |
|---|---|---|
| Item description (items / money / weapons, small and big) | `MAP_ITEMDESC_START_X/Y` = `PLAYER_INFO_X/Y` (0, 133); the biggest, the big weapons box 773x635, ends at y 768 | none |
| Statistics / skills (strip shortcuts) | from (0, 133), the box's own size | none |
| Key ring / stack popup | over the merc inventory, shade down to the canvas bottom (stage 3) | none |
| Map popups (move box, militia, help, sector messages) | `GetMapScreenPopupCenteringRect()`: centred on the map (stage 1) | none |
| Message boxes | map screen: the same centring rectangle; else centred on the screen | none |
| Update box (big portraits) | centred over the map view, clamped to the screen | none |
| Auto-resolve | centred on the screen; big cells (`>= 1366x768`) used | none |
| Pre-battle (big panel 604x647) | over the left column; the longer team list (stage 3) showed under it | black under the panel down to the strip (`RenderPreBattleInterface()`) |

### Stage 7 - as built

- Bigger screens (1920x1200, 2580x1080 ...): `recalculatePositions()` gives
  them the 1920x1080 canvas, centred (`MAP_SCREEN_X/Y`), black around it.
  Everything of stages 1-6 is measured from the canvas (`MAP_SCREEN_X/Y`,
  `MAP_SCREEN_RIGHT/BOTTOM`, `MAP_SCREEN_RIGHT_BLOCK_X`, `MAP_BLOCK_BOTTOM`).
  Found and fixed: two places measured from the screen's corner - the
  pre-battle panel's erase on closing (`ColorFillVideoSurfaceArea(..., 0,
  0, ...)`, old) and the big minimap's lower x limit (0, stage 4); both now
  `MAP_SCREEN_X/Y`.
- `SCALED` mode: the canvas is 1920x1080 whatever the monitor (`SGP.cc`),
  scaled by the GPU - on a 1366x768 monitor the same strategic screen,
  scaled down; nothing to change.
- Remaining exact size tests: `Auto_Resolve.cc` big cells (`>= 1366x768`,
  true on every canvas from 1366, checked in stage 6) and
  `UILayout::setWatchBar()` (`== 1366x768`, tactical: the tactical plan).
- To test a bigger canvas: `ja2.exe -res 1920x1200` (Manual mode).

Full play-through check list (1920x1080, then 1920x1200 or 2580x1080):

1. New game, arrival: strategic screen fills the canvas (centred with a
   black frame on a bigger screen), map at the right, strip at the bottom.
2. Team list: hire over 20 mercs, rows, scrolling, sorting, highlighting,
   popups from the lower rows (assignment, contract, squad, train, repair).
3. Merc inventory (large and small icons), vehicle panels, key ring, stack
   popup, item description boxes, statistics / skills shortcuts.
4. Map: Show-* buttons, levels, route plotting with ETA, helicopter,
   militia panel, sector inventory (both sizes) with the big minimap and
   stack view.
5. Bottom strip: message log and scrolling, laptop shortcuts, clock, time
   compression, balance, exit buttons, new mail icon.
6. Battle: pre-battle panel, auto-resolve, update box, message boxes;
   going to tactical and back to the map screen.
7. Laptop and back; save and load on the map screen.

### Stage 8 - as built

`docs/strategic-1920x1080-layout.md`: the canvas, the free spaces, every
part's file, size and position, how a new `_1920x1080` graphic gets in
(same size: no code; other size or place: a code step; `mbs_1024.sti` has
no `_1366x768` name) and an order suggestion. All stages of this plan are
done; next the new graphics one by one, in the user's order.

---

## 5. Decisions

**Decided by the user on 2026-12-16: all A (D1-D9 as recommended).**
Added to it: the small/large icon switches are not removed; no new
panels, tabs, layouts or functions are made for the small-icon versions
(section 3.4).

The options as they were proposed (recommended option first in each):

- **D1 Old interface tiers (1024 / 1280x720 / 1366x768).**
  A: kept as they are, frozen: no new work or tests on them, they keep
  working; removal is a separate decision later - *recommended* (no risk
  now, nothing to rework in old code).
  B: removed now (the minimum becomes the `SCALED` 1920x1080 canvas
  scaled down): a big cut through ~250 places at the start of this work.
- **D2 Where the new width goes.**
  A: in the middle, between the left column and the map block (the map
  stays at the right edge; uses the existing right-block shift) -
  *recommended*.
  B: at the right edge (the 1366 layout unchanged at the left, a 554 px
  column at the right).
  C: the map block centred in the free width.
- **D3 Where the new height goes.**
  A: bottom strip at the screen's bottom; a 312 px band above it under both
  columns (longer team list, room for a bigger map) - *recommended*.
  B: bottom strip right under the 1366 blocks (y 647); a free 1920x312 band
  at the screen's bottom.
- **D4 Name of the new graphics.**
  A: suffix `_1920x1080` (e.g. `charinfo_1920x1080.png`), chain 1920 ->
  1366 -> older - *recommended*.
  B: a folder `Data/Interface/1920x1080/` with the same names.
- **D5 Team list in the new height.**
  A: more rows: the list reaches the bottom strip (about 20 more rows at the 14 px row pitch) with
  the 1366 graphic repeated / stretched until its new graphic exists -
  *recommended*.
  B: the list stays 20 + 3 rows until the new graphic.
- **D6 The empty new space until the new graphics.**
  A: black - *recommended* (clearly shows what is still to be drawn).
  B: a neutral placeholder (stretched `background_middle_1366x768.png`).
- **D7 Size of the strategic map (688x560, sectors 43x35).**
  A: unchanged in this plan; a bigger map is its own plan later (runtime
  sector size, a new `b_map` picture, sector icons, fonts) -
  *recommended*.
  B: bigger now, e.g. sectors 60x49 (960x784 map): every map drawing
  (icons, paths, militia, helicopter, borders, ETA, mouse) at once,
  before any new graphics exist.
- **D8 Tactical screen at 1920x1080.**
  A: its own plan after this one, on the same branch - *recommended*.
  B: in this plan, after stage 7.
- **D9 Launcher.**
  A: "Scaled 1920x1080" becomes the default mode of a new configuration;
  Auto / Manual stay for the old tiers (D1 A); the TEMP-1920 Manual radio
  stays until the user removes it - *recommended*.
  B: the launcher shows only the scaled mode.
