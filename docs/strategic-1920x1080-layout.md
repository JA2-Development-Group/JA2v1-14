# Strategic screen 1920x1080: layout and drawing guide

Where every part of the strategic screen sits on the 1920x1080 canvas
today (the 1366x768 graphics, `docs/strategic-1920x1080-plan.md` stages
1-7, and the m = 9 map, `docs/strategic-map-enlarge-analysis.md` stages
1-5), how big it is, what free space is around it, and what a new
`_1920x1080` graphic for it needs. Coordinates are canvas pixels; on a
bigger screen the canvas is centred, so add `MAP_SCREEN_X/Y`.

Picture of the layout: `tools/interface_preview/strategic_layout_mock.py
--data-dir GAME/Data --out DIR` (plain and with the parts and free spaces
marked).

## 1. How a new graphic gets in

- **Same size, same place** (a redrawn picture): name it like the 1366
  file with `_1920x1080` instead of `_1366x768`, as PNG, e.g.
  `NEWGOLDPIECE3_1920x1080.png` next to `NEWGOLDPIECE3_1366x768.png`. On
  the 1920 canvas the game loads it instead (`FullHDInterfaceFile()`,
  `UILayout.cc`), no code needed. The 1366 file must stay in the folder.
  A broken new file is logged and the 1366 one is used.
- **Another size or place** (uses the free space): the picture as above,
  plus a small code step with its new coordinates (windows, slots, texts,
  buttons drawn on it). Say which part comes next and I make that step.
- **Files without `_1366x768` in the name** (the map border, see 3.1): the
  redirect does not see them, the code step adds the name.
- **The map and its underground levels** are made by a tool from the
  original pictures, not drawn (3.1).
- Small-icon versions get no new graphics (plan section 3.4).

## 2. The canvas

```
x:  0            604   816                              1919
y:0 +------------+------+--------------------------------+
    | char info  |      | map frame (code, plain)        |
133 | team list  |MIDDLE|   map picture 826,10 1072x919  |
    | / merc inv | free |   sectors 63x54                |
    |            |212x  |   sector inventory over it     |
647 +------------+ 959  |   (1157,0 762x768)             |
    | free       |      |                                |
    | 604x312    |      |                           938  |
959 +------------+------+--------------------------------+
    | bottom strip 1920x121 (1366 graphic, split)        |
1080+----------------------------------------------------+
```

| Free space | Rectangle (x, y, w, h) | Today |
|---|---|---|
| Middle | 604, 0, 212, 959 | black; the big minimap at 554, 452 (over the map's left part) while the sector inventory is hovered |
| Under the left column | 0, 647, 604, 312 | the team list's extra rows (3.2), else black |
| Under the map block | 816, 939, 1104, 20 | black |

## 3. Parts

### 3.1 Map block (right, x 816..1919, y 0..938)

| Part | File | Size | Position | Notes |
|---|---|---|---|---|
| Map frame | none: drawn by the code (`RenderFullHDMapFrame()`) | 1104x939 | 816, 0 | dark brown bands 10 px left, top and bottom, 22 px right, a lighter line on their edges. New art: a 1104x939 picture with a transparent 1072x919 hole at 10, 10 (e.g. `map_border_1920x1080.png`) - a code step draws it instead |
| Map picture | `b_map_1920x1080.png` (8 bit, made by the tool below) | 1072x919, drawn 1:1 | 826, 10 | the coordinate band (1-16 / A-P) is the picture's first column and row of sectors; sector (x, y) starts at 826 + 63x, 11 + 54y, its grid lines on its left column and the row above |
| Underground levels 2-4 | `mine_2/3/4_1920x1080.png` (made by the tool) | 1009x865 | 889, 64 | from sector A1's grid lines; the original `mine_1/2/3.sti` scaled 3x |
| Sector inventory / stack view | `SECTOR_INVENTORY_FIRST[_BIG]_1366x768.sti`, `SECTOR_INVENTORY_STACK[_BIG]_1366x768.sti` | box 762x768 | 1157, 0 | over the map; redirect works (big icons) |
| Big minimap | `sector_inventory_radarmap_1366x768.png` | 604x316 | 554, 452 | right edge at the inventory's left edge, bottom at y 768; window at +11, +17 |
| Ground ETA box | `eta_pop_up.sti` | 100x19 | 1327, 903 | in the map's bottom row (26 px over the picture's bottom); the level string 12 px over it |
| Helicopter ETA boxes | `heli`... boxes | 129x103 | 1770, 281 / 1770, 549 | at the picture's right edge |

The map and the underground levels are made by
`tools/interface_preview/strategic_map_upscale.py`, tile method: the grid
lines are no part of the art (it continues straight from tile to tile), so
the 41x35 tiles (underground 20x17) are put side by side without them,
scaled as one picture by Lanczos to 62x53 tiles, cut again and 1 px lines
put back between them (pitch 63x54) in the source's commonest line colour;
the source's own palette, no dithering. The map's source is the user's
brightened `B_map.pcx` (714x612, 8 bit, kept in `E:\ToBeMerged\Map\`):

```
python strategic_map_upscale.py --src B_map.pcx --m 9 --game GAME/Data/Interface/b_map_1920x1080.png
python strategic_map_upscale.py --src MINE_1.STI --m 9 --mine --game GAME/Data/Interface/mine_2_1920x1080.png
```

(`MINE_1/2/3.STI` from `Interface.slf`; level 2 is `MINE_1`.) A redrawn map
keeps the size and the grid (lines at 63k / 54k) and stays 8 bit
palettised: the airspace view shades it through its palette.

### 3.2 Left column (x 0..603)

| Part | File | Size | Position | Notes |
|---|---|---|---|---|
| Character info + equipment column | `CHARINFO_1366x768.png` | 604x647 | 0, 0 | drawn over the team list's right part (x 469..603) |
| Team list | `NEWGOLDPIECE3_1366x768.png` | 604x514 | 0, 133 | on 1920 split at its row 424: rows 100..423 repeated for the extra people rows, vehicle part and bottom frame moved down; the list ends 4 px above the strip. A taller `_1920x1080` list (about 604x822, up to y 955) needs a code step (its row count, no split) |
| Sort buttons | `GOLDPIECEBUTTONS_1366x768.png` | 32 px tall | 0, 151 (`TEAM_LIST_Y + 18`) | |
| Merc inventory, big icons | `MAPINV_1366x768.png` | 518x613 | 0, 133 | ends at y 746; black under it |
| Merc inventory, small icons | `MAPINV_SMALL_1366x768.png` | 262x497 | 0, 133 | no new graphic (small icons) |
| Vehicle panels | `heli_strategic_inv_1366x768.png` 604x514; `hummer_`, `icetruck_`, `eldorado_`, `jeep_`, `tank_strategic_inv_1366x768.png` 638x514 | | 0, 133 | the 638 px ones reach 34 px into the middle space |
| Pre-battle panel | `prebattlepanel.png` (big) | 604x647 | 0, 0 | black under it down to the strip |

### 3.3 Boxes over the left column (from 0, 133)

| Box | File | Size |
|---|---|---|
| Item description, items | `ITEMINFOC_ITEMS[_BIG]_1366x768.png` | 410x194 / 604x340 |
| Item description, money | `ITEMINFOC_MONEY[_BIG]_1366x768.png` | 372x194 / 604x340 |
| Item description, weapons | `ITEMINFOC_WEAPONS[_BIG]_1366x768.png` | 542x301 / 773x635 (ends at y 768, 169 px into the middle space) |
| Statistics | `ITEMINFOC_STATS[_BIG]_1366x768.png` | 395x195 / 604x514 |
| Skills | `ITEMINFOC_SKILLS[_BIG]_1366x768.png` | 480x195 / 604x292 |

### 3.4 Bottom strip (y 959..1079)

| Part | Position | Notes |
|---|---|---|
| `map_screen_bottom_1366x768.png` 1366x121 | left part (graphic columns 0..699) at x 0; right part (700..1365) at x 1254..1919; the gap 700..1253 filled with copies of columns 600..699 | a 1920x121 `_1920x1080` picture replaces all three without code (the split stops when the picture is canvas wide); the right-part shift is then 0, so the Show-* buttons go to x 736 + 43i and the level marker to 994: draw their slots and level picture there, or a code step moves them back to 1290.. / 1548 |
| Message log, its scroll bar and arrows | left part, as on 1366 | |
| Team list scroll arrows | x 380 | |
| Laptop shortcuts (9 buttons 32 px, step 35) | 440..751, y 976 | the middle box's left end; fixed, also with a canvas-wide strip picture |
| Map Show-* buttons (towns, mines, teams, militia, airspace, items) | 1290 + 43i, y 979 | in the 1366 graphic's six button slots (its columns 735..), moved with the right part (+554) |
| Map level marker and its four level regions | 1548, 979 (55 px wide, 8 px per level) | on the graphic's level picture (its column 994), moved with the right part |
| Balance, clock, time compression, sector name, exit buttons, new mail icon | right part, from the right edge as on 1366 | |

A new strip with another layout (e.g. the log longer, the shortcuts
elsewhere) needs a code step for the moved parts.

## 4. Order suggestion for the new graphics

1. Bottom strip 1920x121 (no code, the biggest visible stretch).
2. Team list 604x822 (code step: rows, no split).
3. Middle space: a background or a new panel (code step).
4. The map frame 1104x939 with a transparent hole (code step: its name).

The order is the user's choice.
