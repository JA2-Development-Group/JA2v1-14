"""Export of the animation scripts (BinaryData/ja2bin.dat) to animation-scripts.json.

docs/animation-scripts-json-plan.md, stage 1. ja2bin.dat is one array
gusAnimInst[320][100] of UINT16: a row per animation state (order of the
AnimationStates enum in src/game/Tactical/Animation_Control.h), up to 100 codes:

    1-398     frame (1-based)            -> number
    400-499,
    700-799   action                     -> name from animation-script-codes.json
                                            (CODE_<n> when not listed)
    501-598   jump to position n - 501   -> {"loop": n - 501}
    600-699   go to state n - 600        -> {"goto": "STATE"}
    800-998   go to state n - 700        -> {"goto": "STATE"}
    999       end                        -> "END"

The scripts the game builds in code (BuildDualBurstScripts,
BuildAdditionalScripts in Animation_Control.cc) are added, as the plan's S4
says; the extended-burst patches (AddLastBurstShotEnd, EvenLastBurstShot) are
not, they stay in code. --check reads the written JSON back and compares it
code by code with ja2bin.dat plus those scripts.

Usage:
    python -I tools/animation_scripts/export_ja2bin.py --data E:/JA2_Release1/Data
        [--out assets/externalized/animation-scripts.json] [--check]
"""

import argparse
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
ENUM_HEADER = os.path.join(ROOT, "src", "game", "Tactical", "Animation_Control.h")
CODES_JSON = os.path.join(ROOT, "assets", "externalized", "animation-script-codes.json")
DEFAULT_OUT = os.path.join(ROOT, "assets", "externalized", "animation-scripts.json")

MAX_ANIMATIONS = 320
MAX_FRAMES_PER_ANIM = 100
END = 999

# the code START_AID_PRONE goes to GIVING_AID_PRONE with today (states above
# 298 can't be reached by 600-998); written as a goto
LEGACY_GOTO_CODES = {414: "GIVING_AID_PRONE"}


def read_state_names(header=ENUM_HEADER):
    text = open(header, encoding="utf-8", errors="replace").read()
    m = re.search(r"enum\s+AnimationStates\s*\{(.*?)NUMANIMATIONSTATES", text, re.S)
    if not m:
        sys.exit("AnimationStates enum not found in " + header)
    names = []
    for line in m.group(1).split("\n"):
        line = re.sub(r"//.*", "", line)
        for token in line.split(","):
            token = token.strip()
            if token:
                names.append(token.split("=")[0].strip())
    return names


def read_codes(path=CODES_JSON):
    data = json.load(open(path, encoding="utf-8"))
    by_code, by_name = {}, {}
    for entry in data["codes"]:
        code, name = entry["code"], entry["name"]
        if code in by_code or name in by_name:
            sys.exit(f"duplicate code or name in {path}: {code} {name}")
        by_code[code], by_name[name] = name, code
    return by_code, by_name


def read_slf_entry(slf_path, wanted):
    data = open(slf_path, "rb").read()
    count = struct.unpack_from("<i", data, 512)[0]
    for i in range(count):
        entry = data[len(data) - 280 * (count - i):]
        name = entry[:256].split(b"\0")[0].decode("latin1")
        offset, length = struct.unpack_from("<II", entry, 256)
        if name.lower().replace(chr(92), "/") == wanted:
            return data[offset:offset + length]
    return None


def read_ja2bin(data_dir):
    for loose in ("BinaryData/ja2bin.dat", "binarydata/ja2bin.dat", "BinaryData/JA2BIN.DAT"):
        p = os.path.join(data_dir, loose)
        if os.path.isfile(p):
            return open(p, "rb").read()
    for slf in ("Binarydata.slf", "BinaryData.slf", "binarydata.slf"):
        p = os.path.join(data_dir, slf)
        if os.path.isfile(p):
            raw = read_slf_entry(p, "ja2bin.dat")
            if raw is not None:
                return raw
    sys.exit("ja2bin.dat not found in " + data_dir)


def scripts_from_ja2bin(raw):
    if len(raw) != MAX_ANIMATIONS * MAX_FRAMES_PER_ANIM * 2:
        sys.exit(f"ja2bin.dat has {len(raw)} bytes, expected {MAX_ANIMATIONS * MAX_FRAMES_PER_ANIM * 2}")
    rows = []
    for i in range(MAX_ANIMATIONS):
        rows.append(list(struct.unpack_from(f"<{MAX_FRAMES_PER_ANIM}H", raw, i * MAX_FRAMES_PER_ANIM * 2)))
    return rows


def add_code_built_scripts(rows, names):
    """The scripts of BuildDualBurstScripts() and BuildAdditionalScripts()."""
    idx = {n: i for i, n in enumerate(names)}

    def put(state, codes):
        row = [0] * MAX_FRAMES_PER_ANIM
        row[:len(codes)] = codes
        rows[idx[state]] = row

    # dual burst (docs/dual-burst-plan.md): attacker busy, next hand, a block per
    # hand (hand, muzzle flash, burst check, fire, 2 frames, shot end, next
    # hand), burst end, attacker free, jam check, back to aiming with two guns
    def goto_code(state):
        s = idx[state]
        return 600 + s if s < 100 else 700 + s

    for state, first, second, aim in (
        ("DUAL_BURST_STAND", (17, 18), (21, 22), "AIM_DUAL_STAND"),
        ("DUAL_BURST_CROUCH", (17, 18), (21, 22), "AIM_DUAL_CROUCH"),
        ("DUAL_BURST_PRONE", (6, 7), (10, 11), "AIM_DUAL_PRONE"),
    ):
        codes = [757, 488]
        for hand, frames in ((459, first), (458, second)):
            codes += [hand, 441, 448, 430, frames[0], frames[1], 477, 488]
        codes += [449, 753, 473, goto_code(aim), END]
        put(state, codes)

    # additional animations (docs/additional-animations-plan.md)
    put("CROUCH_THROW_ITEM", [1, 2, 3, 4, 5, 6, 7, 8, 9, 460, 10, 11, 12, 13, 14, 442, 499, END])
    put("CROUCH_SHOOT_ROCKET", [757, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 470, 430,
                                13, 14, 15, 16, 477, 17, 18, 19, 20, 753, 499, END])
    put("START_AID_PRONE", [1, 2, 3, 4, 442, 414, END])
    put("GIVING_AID_PRONE", [4, 5, 6, 7, 7, 7, 6, 5, 4, 5, 6, 7, 7, 6, 7, 7, 6, 5, 4, 5, 6, 6,
                             7, 7, 7, 7, 7, 6, 7, 7, 6, 5, 4, 3, 2, 3, 4, 501, END])
    put("END_AID_PRONE", [4, 3, 2, 1, 768, 499, END])


def trimmed(row):
    row = list(row)
    while row and row[-1] == 0:
        row.pop()
    return row


def code_to_item(code, names, by_code):
    if code == END:
        return "END"
    if code < 399:
        return code
    if code in LEGACY_GOTO_CODES:
        return {"goto": LEGACY_GOTO_CODES[code]}
    if 500 < code < 599:
        return {"loop": code - 501}
    if 599 < code <= 699:
        return {"goto": names[code - 600]}
    if 799 < code < 999:
        return {"goto": names[code - 700]}
    return by_code.get(code, f"CODE_{code}")


def item_to_code(item, names, by_name):
    """Back to the legacy code (for --check)."""
    if isinstance(item, int):
        return item
    if isinstance(item, dict):
        if "loop" in item:
            return 501 + item["loop"]
        target = item["goto"]
        for code, name in LEGACY_GOTO_CODES.items():
            if name == target:
                return code
        s = names.index(target)
        return 600 + s if s < 100 else 700 + s
    if item == "END":
        return END
    if item.startswith("CODE_"):
        return int(item[5:])
    return by_name[item]


def export(rows, names, by_code):
    scripts = {}
    for i, row in enumerate(rows):
        codes = trimmed(row)
        if not codes:
            continue
        if i >= len(names):
            sys.exit(f"script in row {i}, but the enum has only {len(names)} states")
        scripts[names[i]] = [code_to_item(c, names, by_code) for c in codes]
    return scripts


def write_json(scripts, path):
    lines = ["{"]
    keys = list(scripts)
    for n, key in enumerate(keys):
        items = ", ".join(json.dumps(x, separators=(", ", ": ")) for x in scripts[key])
        lines.append(f"\t{json.dumps(key)}: [{items}]" + ("," if n + 1 < len(keys) else ""))
    lines.append("}")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def check(path, rows, names, by_name):
    scripts = json.load(open(path, encoding="utf-8"))
    errors = 0
    for i, row in enumerate(rows):
        want = trimmed(row)
        name = names[i] if i < len(names) else None
        got = [item_to_code(x, names, by_name) for x in scripts.get(name, [])] if name else []
        if got != want:
            errors += 1
            print(f"MISMATCH {i} {name}:\n  want {want}\n  got  {got}")
    extra = set(scripts) - {names[i] for i, r in enumerate(rows) if trimmed(r) and i < len(names)}
    for name in sorted(extra):
        errors += 1
        print("EXTRA state in JSON:", name)
    print(f"check: {len(scripts)} scripts, {errors} differences")
    return errors == 0


def game_codes(scripts, names, by_name):
    """The codes the game makes of the JSON (AnimationScriptModel, stage 2): a
    goto to a state from 299 on is 414 + the state, a loop counts code positions."""
    idx = {n: i for i, n in enumerate(names)}
    rows = [[] for _ in names]
    for name, items in scripts.items():
        long_goto = [isinstance(x, dict) and "goto" in x and idx[x["goto"]] >= 299 for x in items]
        pos, at = [], 0
        for is_long in long_goto:
            pos.append(at)
            at += 2 if is_long else 1
        out = []
        for item, is_long in zip(items, long_goto):
            if is_long:
                out += [414, idx[item["goto"]]]
            elif isinstance(item, dict) and "loop" in item:
                out.append(501 + pos[item["loop"]])
            elif isinstance(item, dict):
                s = idx[item["goto"]]
                out.append(600 + s if s < 100 else 700 + s)
            else:
                out.append(item_to_code(item, names, by_name))
        rows[idx[name]] = out
    return rows


def checksum(rows):
    """FNV-1a 32 over every state's 100 codes (UINT16 little endian), as the
    unit test AnimationScripts.wholeTable."""
    h = 0x811C9DC5
    for row in rows:
        for code in (row + [0] * MAX_FRAMES_PER_ANIM)[:MAX_FRAMES_PER_ANIM]:
            for byte in (code & 0xFF, code >> 8):
                h = ((h ^ byte) * 16777619) & 0xFFFFFFFF
    return h


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--data", default="E:/JA2_Release1/Data", help="game data directory (Binarydata.slf or BinaryData/ja2bin.dat)")
    ap.add_argument("--out", default=DEFAULT_OUT)
    ap.add_argument("--check", action="store_true", help="read the written JSON back and compare")
    ap.add_argument("--checksum", action="store_true",
                    help="only print the checksum of the JSON (--out) as the game loads it, for the unit test")
    args = ap.parse_args()

    names = read_state_names()
    by_code, by_name = read_codes()
    if args.checksum:
        rows = game_codes(json.load(open(args.out, encoding="utf-8")), names, by_name)
        print(f"{sum(1 for r in rows if r)} scripts, checksum 0x{checksum(rows):08X}")
        return
    rows = scripts_from_ja2bin(read_ja2bin(args.data))
    add_code_built_scripts(rows, names)

    scripts = export(rows, names, by_code)
    write_json(scripts, args.out)
    unnamed = sorted({x for s in scripts.values() for x in s if isinstance(x, str) and x.startswith("CODE_")})
    print(f"wrote {len(scripts)} scripts to {args.out}; codes without a name: {', '.join(unnamed) or 'none'}")

    if args.check and not check(args.out, rows, names, by_name):
        sys.exit(1)


if __name__ == "__main__":
    main()
