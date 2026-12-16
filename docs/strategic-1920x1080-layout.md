# Strategic screen 1920x1080: layout and drawing guide

Where every part of the strategic screen sits on the 1920x1080 canvas
today (all with the 1366x768 graphics, `docs/strategic-1920x1080-plan.md`
stages 1-7), how big it is, what free space is around it, and what a new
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
- **Files without `_1366x768` in the name** (the map border `mbs_1024.sti`,
  see 3.1): the redirect does not see them, the code step adds the name.
- Small-icon versions get no new graphics (plan section 3.4).

## 2. The canvas

```
x:  0            604        1157                      1919
y:0 +------------+----------+--------------------------+
    | char info  |          | map border (MBS)         |
133 | team list  |  MIDDLE  |   map view 1166,10       |
    | / merc inv |  free    |   688x560                |
    |            |  553x959 | sector inventory over it |
647 +------------+          +--------------------------+ 648
    | free       |          | free 763x311             |
    | 604x312    |          |                          |
959 +------------+----------+--------------------------+
    | bottom strip 1920x121 (1366 graphic, split)      |
1080+--------------------------------------------------+
```

| Free space | Rectangle (x, y, w, h) | Today |
|---|---|---|
| Middle | 604, 0, 553, 959 | black; the big minimap at 554, 452 while the sector inventory is hovered |
| Under the left column | 0, 647, 604, 312 | the team list's extra rows (3.2), else black |
| Under the map block | 1157, 648, 763, 311 | black |

## 3. Parts

### 3.1 Map block (right, from x 1157)

| Part | File | Size | Position | Notes |
|---|---|---|---|---|
| Map border | `mbs_1024.sti` | 764x648 | 1157, 0 | not a `_1366x768` name: a new one needs a code step (name + any taller border); Show-* button row at y 612 (`MAP_BLOCK_BOTTOM - 156`), ETA box at 1508, 579 |
| Map picture | `b_map_1024.pcx` | 1460x1190, drawn half size | 1167, 10 | map view 688x560, sectors 43x35 (D7: a bigger map is its own plan) |
| Sector inventory / stack view | `SECTOR_INVENTORY_FIRST[_BIG]_1366x768.sti`, `SECTOR_INVENTORY_STACK[_BIG]_1366x768.sti` | box 762x768 | 1157, 0 | over the map; redirect works (big icons) |
| Big minimap | `sector_inventory_radarmap_1366x768.png` | 604x316 | 554, 452 | right edge at the inventory's left edge, bottom at y 768; window at +11, +17 |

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
| `map_screen_bottom_1366x768.png` 1366x121 | left part (graphic columns 0..699) at x 0; right part (700..1365) at x 1254..1919; the gap 700..1253 filled with copies of columns 600..699 | a 1920x121 `_1920x1080` picture replaces all three without code (the split stops when the picture is canvas wide) |
| Message log, its scroll bar and arrows | left part, as on 1366 | |
| Team list scroll arrows | x 380 | |
| Laptop shortcuts (9 buttons 32 px, step 35) | 1207..1519, y 976 | moved with the right part (+554); with a canvas-wide strip picture the shift is 0, so they go back to x 653 (their 1366 place) unless a code step moves them |
| Balance, clock, time compression, sector name, exit buttons, new mail icon | right part, from the right edge as on 1366 | |

A new strip with another layout (e.g. the log longer, the shortcuts
elsewhere) needs a code step for the moved parts.

## 4. Order suggestion for the new graphics

1. Bottom strip 1920x121 (no code, the biggest visible stretch).
2. Team list 604x822 (code step: rows, no split).
3. Middle space: a background or a new panel (code step).
4. Under the map block: a panel (code step), and the map border if it
   grows.

The order is the user's choice.
