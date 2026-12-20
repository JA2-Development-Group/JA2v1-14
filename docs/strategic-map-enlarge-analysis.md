# Strategic map enlargement for 1920x1080 - analysis

Written 2026-12-16 on branch `1920x1080_Adjustment`, after the strategic
1920x1080 plan (`docs/strategic-1920x1080-plan.md`, decision D7: "a bigger
map is its own plan"). Question from the user: how to enlarge the
strategic map into the new 1920x1080 space, keeping the original look,
proportions and a regular sector grid, with a universal way to place
everything drawn on the map.

Preview tool: `tools/interface_preview/strategic_map_upscale.py` (removes
the grid lines, scales, redraws the grid; puts the result on a screenshot
with the variants' outlines).

## 1. What the map is today

### 1.1 The pictures

| File | Size | Grid (pitch = tile + 1 px line) | Notes |
|---|---|---|---|
| `B_MAP_1024 original.PCX` (the original art) | 714x612 | 42x36 (tiles 41x35), lines at x 40 + 42k, y 34 + 36k | 16x16 sectors; the black border left (40 px) and top (34 px) is the "sector 0" column/row; 1-2 px on the right and bottom |
| `B_map_1024.pcx` (in the game) | 1460x1190 | about 85.75x70 | drawn at half size: 730x595, sectors 43x35 (`MAP_GRID_X/Y`) |

Facts that matter:

- The game's map today is **not in the original proportions**: pitch
  43x35 (1.229) against the original 42x36 (1.167) - stretched 5.3 %
  horizontally. Any variant below on the original 7:6 pitch brings the
  original proportions back.
- The grid lines are **in the picture** (1 px, colour 45,14,4), not drawn
  by the code.
- The picture is **8 bit, palettised** and drawn by
  `BltVideoSurfaceHalf()` (every second pixel). The airspace view shades
  sectors through recoloured palettes taken from the picture
  (`ShadeMapElem()`, `InitializePalettesForMap()`); the code refuses a
  non-palettised picture.
- Underground levels have their own pictures (`mine_2/3/4_1024.sti`),
  made for the same 43x35 grid.

### 1.2 The code

- `GetScreenXYFromMapXY()`: sector (x, y) -> `x * MAP_GRID_X +
  MAP_VIEW_START_X`, the same for y; the inverse in `MapScreen.cc`
  (mouse -> sector). The sector mouse region, the sector cursor, the
  shading, the indices, the town names (`pTownPoints * GRID / 10`) already
  follow `MAP_GRID_X/Y`: about 90 uses in `Map_Screen_Interface_Map.cc`,
  `Map_Screen_Interface.cc`, `MapScreen.cc`, `Tactical/Interface.cc`.
- About 60 **fixed pixel offsets** tuned for 43x35: path arrows
  (`UP_X/Y`, `EAST_OFFSET_X` ...), between-sector arrows and their texts
  (`NORTH_X_MVT_OFFSET` ...), merc/enemy/militia icon rows
  (`MERC_ICONS_PER_LINE`, `MAP_X/Y_ICON_OFFSET`), helicopter icon,
  `+23` for Grumm's loyalty, index positions (`MAP_HORT_INDEX_X` ...),
  level string, helicopter ETA box.
- Icons are fixed-size `.sti` (`boxes.sti`, `mapcursr.sti`,
  `merc_between_sector_icons.sti`, `militia.sti`, `sam.sti`, `mine.sti`,
  `helicop.sti`, `bullseye.sti` ...).
- The map border (`mbs_1024.sti`, 764x648) frames the picture: about 10 px
  left, 22 px right, 10 px top, and a 43 px bar below with the Show-*
  buttons.

## 2. Answers

### 2.1 Which part to scale (question 1)

**Only the grid area** (16x16 sectors, from the first to the last grid
line), not the whole picture:

- The black border is not art: it is the "sector 0" row/column where the
  indices are printed. It is made again at the new size (one pitch).
- Scaling the whole picture by a non-integer factor would put the grid at
  fractional positions; scaling exactly the grid area to 16 x the new
  pitch puts every sector on whole pixels.
- The grid lines are taken out before scaling and drawn again after it
  (2.5).

### 2.2 Variants (questions 2, 3, 4)

To keep the original proportions exactly the pitch must stay 7:6:
pitch = 7m x 6m (m = 6 is the original). Tile = pitch - 1 (the line).
Picture = 17 pitches + 1 (border + 16 sectors + closing line). Block =
picture + the border frame as today (+32 x +53).

| m | Pitch | Tile | Grid 16x16 | Picture | Scale vs original | Block (with frame) | Middle space left | Fits in 1920x1080 |
|---|---|---|---|---|---|---|---|---|
| 6 (original) | 42x36 | 41x35 | 672x576 | 715x613 | 1.000 | 747x666 | - | reference |
| today | 43x35 | 42x34 | 688x560 | 730x595 | - (stretched) | 764x648 | 553 | today |
| **7** | 49x42 | 48x41 | 784x672 | 834x715 | 1.167 | 866x768 | 450 | yes, and inside the 768 px map block |
| **8** | 56x48 | 55x47 | 896x768 | 953x817 | 1.333 | 985x870 | 331 | yes, 89 px free above the strip |
| 9 | 63x54 | 62x53 | 1008x864 | 1072x919 | 1.500 | 1104x972 | 212 | no: 13 px too tall (only with a thinner frame) |
| 10 | 70x60 | 69x59 | 1120x960 | 1191x1021 | 1.667 | 1223x1074 | - | no |

The user's red frames on the screenshot roughly match m = 7, 8, 9 and 10.
`out/map_m8/strategic_map_m8_on_screen.png` shows m = 8 in place with the
outlines of 7, 8, 9.

Notes:

- **m = 8** is the biggest that fits with a normal frame and keeps a bar
  for the Show-* buttons and the ETA. Sectors 55x47 instead of 42x34:
  +31 % wide, +38 % tall.
- **m = 7** fits inside today's 768 px map block: the sector inventory
  (762x768 over the map) and the bottom strip stay as they are; less work,
  +14 % / +21 %.
- A non-integer m (e.g. 1.25 x) is possible only with fractional sector
  positions: uneven grid lines, so not recommended.

### 2.3 Grid lines (question 5)

**Draw them again** after scaling. Scaled together with the art a 1 px
line turns into a 1-2 px smeared band whose width changes from line to
line (at 1.333x every third line is 2 px), and Lanczos adds a halo. The
tool replaces each line with the mean of its neighbours, scales, and
draws 1 px lines in the original colour on the exact new pitch. Kept in
the picture (as today), so the code does not draw them; or drawn by the
code over a picture without lines - then the colour, thickness or
visibility is a setting (decision M4).

### 2.4 Universal placement (question 6)

Yes. Proposed: **a runtime map layout instead of the fixed macros**.

1. `MAP_GRID_X/Y`, `MAP_VIEW_START_X/Y`, `MAP_VIEW_WIDTH/HEIGHT`, the index
   positions and the level string become values of one `MapLayout`
   (filled on canvas choice: 43x35 for the old tiers, 7m x 6m on 1920).
   The ~90 uses that already follow the grid keep working.
2. The ~60 fixed offsets are written in "base pixels" (the 43x35 grid)
   and go through `MapScaleX(v) = v * gridX / 43`, `MapScaleY(v) =
   v * gridY / 35` (rounded): path arrows, between-sector arrows, icon
   rows, texts, helicopter. One place to change for any future size.
3. Mouse -> sector stays the inverse of `GetScreenXYFromMapXY()` (one
   function), so clicks, highlights and the cursor follow by themselves.
4. Icons keep their pixel size (they get more room in a bigger sector;
   `MERC_ICONS_PER_LINE` from the sector width), or bigger icon sets come
   later as new graphics (decision M5).
5. Fonts stay; a bigger map font only if the user wants it later.

Rejected alternative: draw the whole map at today's size into its own
surface and scale that on the GPU (the tactical zoom's technique). Every
element would follow by itself, but icons, text and the grid would be
blurred at 1.167 / 1.333 x, and the strategic screen has no layer setup
yet. Not recommended.

### 2.5 Scaling method (question 7)

The picture is painted pixel art with noise texture (trees, houses,
coast). For 1.167 x / 1.333 x:

| Method | Result |
|---|---|
| Nearest neighbour | only clean for whole factors (2x, 3x); at 1.333 x every third pixel is doubled: uneven, "jumping" houses and roads. Not for these factors. |
| Bilinear | soft, loses the texture. No. |
| Bicubic | sharper than bilinear, a little soft. Acceptable. |
| **Lanczos (3)** | sharpest of the classic filters, keeps the texture; a slight halo on hard edges (grid lines: removed first). **Recommended for the plain pipeline.** |
| AI upscaler (Real-ESRGAN / waifu2x) 2x or 4x, then Lanczos down to the target | the best detail (new crisp houses and trees), but can invent details and change the colours; needs checking by eye. **Best quality, as an option for the user to try.** |

After scaling: back to 256 colours (the game needs a palettised picture,
2.1), with the original palette or a new optimised one (then the airspace
shades are made from it as today), and the grid lines drawn on top.

Source: the original 714x612, not today's 1460x1190 (that one is already
upscaled and stretched to 43x35).

`out/map_m8/`: the m = 8 map with Lanczos, bicubic and nearest, each with a
2x crop of the top left corner for comparison.

### 2.6 AI upscaling tried (2026-12-16)

Real-ESRGAN ncnn-vulkan (official release v0.2.5.0, unpacked to
`tools/realesrgan/`, kept out of git; runs on the GTX 750 Ti through
Vulkan). The tool's `--ai-exe` runs it 4x on the grid area (lines removed),
then Lanczos down to the target. Sheets `out/map_m8/compare_m8_town.png`
and `compare_m8_coast.png` (2x crops, Lanczos and three models):

| Method | Houses, trees | Ground texture (grass, sand, water) | Verdict |
|---|---|---|---|
| Lanczos | original, a little soft | kept as painted | faithful |
| `realesrgan-x4plus` | sharp, clean outlines | smoothed: grass and fields turn into flat paint | sharper but less "JA2" |
| `realesrgan-x4plus-anime` | sharp | flattened most, slight colour shift | no |
| `realesr-animevideov3` | sharper than Lanczos | mostly kept, a little smoothed | best AI balance |

The previews are still full colour; the final picture is reduced to 256
colours (2.5), which the comparison does not show yet.

### 2.7 m = 9 with the map's buttons on the bottom strip (user's idea, 2026-12-16)

The map border's bottom bar (43 px) holds only the six Show-* buttons
(towns, mines, teams, militia, airspace, items) and the level marker. Moved
to the bottom strip's middle box - into the place of the laptop shortcuts,
which move to the box's left end - the map block needs no bottom bar:

- Map picture m = 9: 1072x919 (16x16 sectors 63x54 + the coordinate band
  1-16 / A-P, one sector wide), a 10 px frame all round: block 1104x939 at
  x 816..1919, y 0..938; 20 px left above the strip (y 959). **Fits.**
- Sectors 62x53 instead of today's 42x34: +48 % wide, +56 % tall.
- Middle space left: 604..815 (212x959).
- Strip middle box (x 431..1612): laptop shortcuts and their picture from
  x 440, Show-* buttons and the level marker ending at x 1600.
- Preview: `out/map_m8/strategic_map_m9_strip_buttons.png` (the screenshot
  with the m = 9 Lanczos map and the moved buttons; frame plain).
- Then the ETA box, the level string and the helicopter ETA box (today on
  or near the bar) are placed by the map's bottom edge, the sector
  inventory (762x768) stays at the right over the map, and the big minimap
  beside it lies over the map's left part while it shows.

## 3. What else changes with a bigger map

- **Drawing**: the picture at 1:1 instead of half (a 2x picture would be
  1906x1634 for m = 8 and give nothing: the half blit drops every second
  pixel); `ShadeMapElem()` reads the sector at 1:1 too.
- **Underground maps** `mine_2/3/4_1024.sti`: the same pipeline.
- **Map border**: a new `mbs` graphic for the new size (user art), until
  then a plain frame drawn by the code or the old one stretched (decision
  M6).
- **Sector inventory** (762x768 at the right): stays over the right part
  of the map; the big minimap stays beside it.
- **Map popups** (militia, move box, update box, help) centre on the new
  map by `GetMapScreenPopupCenteringRect()`.
- **Militia panel** town maps (`militiamaps.sti`) are their own pictures,
  not affected.
- Only on the 1920 canvas; the old tiers keep 43x35 (small icons: no new
  work, plan section 3.4).

## 4. Stages (for the decided variant: m = 9, buttons on the strip)

Each stage: build + unit tests, a check in the game at 1920x1080, commit
after the check. Only the 1920 canvas changes; the old tiers keep 43x35.

1. **Runtime map layout, no visible change.** `MapLayout` with the grid,
   the view start and size, the index and level-string positions (today's
   values); every fixed offset of section 1.2 through `MapScaleX/Y`; unit
   tests for sector <-> screen and the scaled offsets.
2. **Show-* buttons and the level marker on the strip.** On the 1920
   canvas: the laptop shortcuts (and their picture) to the strip's middle
   box's left end (x 440), the six Show-* buttons and the level marker to
   its right end (up to x 1600); their hide/show rules with the sector
   inventory as for the strip's other buttons.
3. **The m = 9 map.** `b_map_1920x1080.png` made by
   `strategic_map_upscale.py` (Lanczos, 256 colours, 1072x919), grid 63x54
   from x 826, y 10, drawn 1:1, shading 1:1; the plain frame by the code
   (M6 A) instead of `mbs_1024.sti`; map mouse region, cursor, indices,
   town names, icons, paths and arrows checked.
4. **Around the map.** ETA box, level string, helicopter ETA box by the
   map's bottom edge; map popups' centring on the new map; the sector
   inventory and big minimap; merc icon rows per sector width.
5. **Underground levels** `mine_2/3/4_1024.sti` through the same pipeline
   (from their originals), drawn at the new grid.
6. **Docs**: `docs/strategic-1920x1080-layout.md` updated (map block,
   strip), the drawing guide for the new map border.

### 4.1 Status: COMPLETE (2026-12-17)

All stages done, each checked in the game at 1920x1080 by the user, on
branch `1920x1080_Adjustment`:

| Stage | Commit | What was done |
|---|---|---|
| 1 | 359a5b896 | `UILayout` grid and view offsets (`m_mapGridX/Y`, `m_mapViewOffsetX/Y`), `MapScaleX/Y`, unit tests |
| 2 | a8d24a3ce | Show-* buttons and level marker into the 1366 strip graphic's own button slots and level picture (x 1290 + 43i, 1548, y 979); laptop shortcuts to x 440 |
| 3 | 18c88eeda | `b_map_1920x1080.png` (the source's palette, no dithering) 1:1 at 826, 10, shading 1:1, plain frame by the code, middle space to x 816 |
| 4 | e8499802f | `MAP_PICTURE_BOTTOM`; ETA box and text, level string, helicopter ETA boxes; merc icons 9x8 per sector |
| 5 | a052d7fa9 | `mine_2/3/4_1920x1080.png` from the original `mine_1/2/3.sti` (Interface.slf), exactly 3x |
| 6 | this commit | `docs/strategic-1920x1080-layout.md` (map block, strip, new frame art, tool commands) |

Differences from the plan: stage 1 kept the layout in `UILayout` (no
separate `MapLayout`); the Show-* buttons stay hidden while the sector
inventory is open, as before; the sector inventory and big minimap kept
their places. Open: the map frame art (user), then its code step.

Later change (2026-12-17, user's analysis): the pictures were first made
by scaling the whole 42x36 pitch with each grid line replaced by the mean
of its neighbours, which put a made-up 1 px column/row into the art at
every line. Now the tool uses the tile method - the 41x35 tiles (20x17
underground) joined without the lines, scaled as one picture to 62x53,
lines put back - and the map is made from the user's brightened
`B_map.pcx` (its own palette, line colour 40,0,0). Same pitch, no code
change.

## 5. Decisions

Decided by the user on 2026-12-16: **M1 D, M2 A, M3 A, M4 A, M5 A, M6 A** -
m = 9 with the Show-* buttons and level marker on the bottom strip,
Lanczos from the original 714x612 with the lines redrawn, the original
7:6 proportions, grid lines in the picture, icons at their size, a plain
frame by the code until the new map border art.

The options as they were proposed:

- **M1 Size**: A m = 8 (56x48 sectors, block 985x870); B m = 7 (49x42,
  inside the 768 block, least work); C m = 9 with a thinner frame (tight);
  D m = 9 with the Show-* buttons and level marker moved to the bottom
  strip (2.7, block 1104x939) - *recommended after the user's idea*.
- **M2 Source and method**: A original 714x612, lines removed, Lanczos,
  lines redrawn - **decided by the user on 2026-12-16 (A, Lanczos)**; B the
  same with an AI 4x upscale first (tried, 2.6).
- **M3 Proportions**: A original 7:6 (ends today's 5.3 % stretch) -
  *recommended*; B keep today's 43:35 look.
- **M4 Grid lines**: A in the picture, drawn by the tool - *recommended*;
  B drawn by the code over a picture without lines (switchable).
- **M5 Icons**: A keep their size, more room in the sector -
  *recommended*; B bigger icon sets later as new graphics.
- **M6 Map border until the new art**: A a plain dark frame by the code -
  *recommended*; B today's `mbs_1024.sti` stretched.
