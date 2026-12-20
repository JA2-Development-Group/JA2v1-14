#!/usr/bin/env python3
"""Stage 0 of docs/strategic-1920x1080-plan.md: a picture of the strategic
screen on the 1920x1080 canvas, composed from the 1366x768 graphics at the
positions of the plan (section 2), with the new free space marked.

    python -I tools/interface_preview/strategic_layout_mock.py --data-dir GAME/Data --out OUT_DIR

Writes OUT_DIR/strategic_1920x1080_stage0.png (the screen as the game would
draw it, empty parts black) and ..._annotated.png (the same with the free
spaces and the parts' frames and sizes drawn over it).

Positions (canvas 1920x1080, MAP_SCREEN_X/Y 0):
- left column: NEWGOLDPIECE3_1366x768.png at (0, 133) (TEAM_LIST_Y),
  CHARINFO_1366x768.png over it at (0, 0);
- map block: right block x = 1920 - 1024 = 896; the map picture
  B_map_1024.pcx at half size at (MAP_VIEW_START_X + 1, MAP_VIEW_START_Y)
  = (896 + 270 + 1, 10), MBS_1024.sti frame 0 over it at
  MAP_BORDER_X = 896 + 261 = 1157, y 0;
- bottom strip: map_screen_bottom_1366x768.png at y 1080 - 121 = 959, split
  at column SPLIT_X: the left part at x 0, the right part ending at x 1920,
  the gap filled by repeating the strip's columns FILL_FROM..SPLIT_X (the
  plain inside of its middle box).
"""

import argparse
import os
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "sti_editor"))
import sti  # noqa: E402  (tools/sti_editor/sti.py)

CANVAS_W, CANVAS_H = 1920, 1080
LEGACY_W = 1024
RIGHT_BLOCK_X = CANVAS_W - LEGACY_W          # MAP_SCREEN_RIGHT_BLOCK_X: 896
MAP_BORDER_X = RIGHT_BLOCK_X + 261           # 1157
MAP_VIEW_X, MAP_VIEW_Y = RIGHT_BLOCK_X + 270, 10
MAP_VIEW_W, MAP_VIEW_H = 688, 560
TEAM_LIST_Y = 133
STRIP_H = 121
STRIP_Y = CANVAS_H - STRIP_H                 # 959
SPLIT_X = 600                                # in the strip's middle box
FILL_FROM = 450                              # its plain part, repeated


def interface(data_dir, name):
    return os.path.join(data_dir, "Interface", name)


def load_rgba(path):
    if path.lower().endswith(".sti"):
        return sti.STIFile.load(path).frame_rgba(0)
    return Image.open(path).convert("RGBA")


def compose(data_dir):
    canvas = Image.new("RGBA", (CANVAS_W, CANVAS_H), (0, 0, 0, 255))

    # map block: the map picture at half size, the border over it
    big_map = Image.open(interface(data_dir, "B_map_1024.pcx")).convert("RGBA")
    half = big_map.resize((big_map.width // 2, big_map.height // 2), Image.NEAREST)
    canvas.alpha_composite(half, (MAP_VIEW_X + 1, MAP_VIEW_Y))
    mbs = load_rgba(interface(data_dir, "MBS_1024.sti"))
    # 764 wide from 1157: its last column falls off the canvas, as on 1366
    canvas.alpha_composite(mbs.crop((0, 0, CANVAS_W - MAP_BORDER_X, mbs.height)), (MAP_BORDER_X, 0))

    # left column: the team list, the character info panel over it
    team_list = load_rgba(interface(data_dir, "NEWGOLDPIECE3_1366x768.png"))
    canvas.alpha_composite(team_list, (0, TEAM_LIST_Y))
    charinfo = load_rgba(interface(data_dir, "CHARINFO_1366x768.png"))
    canvas.alpha_composite(charinfo, (0, 0))

    # bottom strip, split and stretched
    strip = load_rgba(interface(data_dir, "map_screen_bottom_1366x768.png"))
    left = strip.crop((0, 0, SPLIT_X, STRIP_H))
    right = strip.crop((SPLIT_X, 0, strip.width, STRIP_H))
    right_x = CANVAS_W - right.width
    fill = strip.crop((FILL_FROM, 0, SPLIT_X, STRIP_H))
    x = SPLIT_X
    while x < right_x:
        canvas.paste(fill.crop((0, 0, min(fill.width, right_x - x), STRIP_H)), (x, STRIP_Y))
        x += fill.width
    canvas.paste(left, (0, STRIP_Y))
    canvas.paste(right, (right_x, STRIP_Y))
    return canvas.convert("RGB"), right_x


def font(size):
    for name in ("arialbd.ttf", "arial.ttf", "DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def annotate(img, right_x):
    out = img.copy()
    draw = ImageDraw.Draw(out, "RGBA")
    big, small = font(22), font(15)

    left_bottom = TEAM_LIST_Y + 514          # 647: the left column's bottom
    mbs_bottom = 648
    free = [
        ((604, 0, MAP_BORDER_X - 1, STRIP_Y - 1), "NEW SPACE (middle)"),
        ((0, left_bottom, 603, STRIP_Y - 1), "NEW SPACE (under the left column)"),
        ((MAP_BORDER_X, mbs_bottom, CANVAS_W - 1, STRIP_Y - 1), "NEW SPACE (under the map)"),
    ]
    for (x0, y0, x1, y1), label in free:
        draw.rectangle((x0, y0, x1, y1), fill=(0, 140, 255, 40), outline=(0, 170, 255, 255), width=3)
        w, h = x1 - x0 + 1, y1 - y0 + 1
        cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
        draw.text((cx, cy - 14), label, font=big, fill=(120, 200, 255), anchor="mm")
        draw.text((cx, cy + 14), f"x {x0}..{x1}, y {y0}..{y1}  ({w} x {h})", font=small, fill=(120, 200, 255), anchor="mm")

    parts = [
        ((0, 0, 603, 646), "CHARINFO_1366x768 604x647 + NEWGOLDPIECE3_1366x768 604x514 at y 133"),
        ((MAP_BORDER_X, 0, CANVAS_W - 1, mbs_bottom - 1), f"MBS_1024 764x648 at x {MAP_BORDER_X}"),
        ((MAP_VIEW_X, MAP_VIEW_Y, MAP_VIEW_X + MAP_VIEW_W - 1, MAP_VIEW_Y + MAP_VIEW_H - 1), f"map view 688x560 at {MAP_VIEW_X},{MAP_VIEW_Y}"),
        ((0, STRIP_Y, CANVAS_W - 1, CANVAS_H - 1), f"map_screen_bottom_1366x768: 0..{SPLIT_X - 1} | filled | {right_x}..1919"),
    ]
    for i, ((x0, y0, x1, y1), label) in enumerate(parts):
        draw.rectangle((x0, y0, x1, y1), outline=(255, 200, 0, 255), width=2)
        tw = draw.textlength(label, font=small)
        # the map view's label at its bottom, clear of the border's
        ty = y1 - 26 if i == 2 else y0 + 4
        draw.rectangle((x0 + 4, ty, x0 + 10 + tw, ty + 20), fill=(0, 0, 0, 200))
        draw.text((x0 + 7, ty + 2), label, font=small, fill=(255, 210, 60))
    # the strip's split and fill
    for x in (SPLIT_X, right_x):
        draw.line((x, STRIP_Y, x, CANVAS_H - 1), fill=(255, 60, 60, 255), width=2)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--data-dir", required=True, help="the game's Data folder")
    ap.add_argument("--out", required=True, help="output folder")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    img, right_x = compose(a.data_dir)
    plain = os.path.join(a.out, "strategic_1920x1080_stage0.png")
    marked = os.path.join(a.out, "strategic_1920x1080_stage0_annotated.png")
    img.save(plain)
    annotate(img, right_x).save(marked)
    print(plain)
    print(marked)


if __name__ == "__main__":
    main()
