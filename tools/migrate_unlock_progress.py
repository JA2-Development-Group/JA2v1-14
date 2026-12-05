#!/usr/bin/env python3
"""Rewrites the item progress fields to the three unlock fields
(docs/item-unlock-progress-plan.md, U2):

    "minEnemyProgress": X  ->  "enemyUseUnlockAtProgress": X
    "minDropProgress":  X  ->  "enemyDropUnlockAtProgress": X
                               "shopStockUnlockAtProgress": X   (not for "blocked", U4)

Line by line, so comments, line ends, indentation and the order of the fields stay.
Every file is checked afterwards: each item keeps its values under the new names.

Usage: migrate_unlock_progress.py FILE [FILE...]
Item files (weapons.json, magazines.json, items.json, armours.json, explosives.json) and
JSON patches of mods (*.patch.json) alike; a file without the old fields is left alone.
"""

import json
import re
import sys

OLD_USE = '"minEnemyProgress"'
OLD_DROP = '"minDropProgress"'
LINE = re.compile(r'^(?P<indent>\s*)(?P<key>"minEnemyProgress"|"minDropProgress")(?P<colon>\s*:\s*)'
                  r'(?P<value>"blocked"|-?\d+)(?P<comma>\s*,?)(?P<rest>.*)$')


def strip_comments(text):
    out, i, n, in_string = [], 0, len(text), False
    while i < n:
        c = text[i]
        if in_string:
            out.append(c)
            if c == "\\":
                out.append(text[i + 1])
                i += 2
                continue
            if c == '"':
                in_string = False
        elif c == '"':
            in_string = True
            out.append(c)
        elif text.startswith("//", i):
            while i < n and text[i] != "\n":
                i += 1
            continue
        elif text.startswith("/*", i):
            i = text.index("*/", i) + 2
            continue
        else:
            out.append(c)
        i += 1
    return re.sub(r",(\s*[\]}])", r"\1", "".join(out))


def migrate_text(text):
    nl = "\r\n" if "\r\n" in text else "\n"
    lines = text.split(nl)
    out = []
    for line in lines:
        if OLD_USE not in line and OLD_DROP not in line:
            out.append(line)
            continue
        m = LINE.match(line)
        if not m:
            raise ValueError("a line this tool can't rewrite (one field a line expected): " + line.strip())
        indent, colon, value, comma, rest = m["indent"], m["colon"], m["value"], m["comma"], m["rest"]
        if m["key"] == OLD_USE:
            out.append(f'{indent}"enemyUseUnlockAtProgress"{colon}{value}{comma}{rest}')
        elif value == '"blocked"':
            out.append(f'{indent}"enemyDropUnlockAtProgress"{colon}{value}{comma}{rest}')
        else:
            out.append(f'{indent}"enemyDropUnlockAtProgress"{colon}{value},')
            out.append(f'{indent}"shopStockUnlockAtProgress"{colon}{value}{comma}{rest}')
    return nl.join(out)


def items_of(data):
    """(name, fields) of every item object found anywhere in the file"""
    found = []

    def walk(o):
        if isinstance(o, dict):
            if "internalName" in o or "itemIndex" in o or OLD_DROP.strip('"') in o or OLD_USE.strip('"') in o:
                found.append(o)
            for v in o.values():
                walk(v)
        elif isinstance(o, list):
            for v in o:
                walk(v)
    walk(data)
    return found


def check(old_text, new_text, path):
    old_items = items_of(json.loads(strip_comments(old_text)))
    new_items = items_of(json.loads(strip_comments(new_text)))
    if len(old_items) != len(new_items):
        raise ValueError(f"{path}: {len(old_items)} items before, {len(new_items)} after")
    for a, b in zip(old_items, new_items):
        name = a.get("internalName", "?")
        if "minEnemyProgress" in b or "minDropProgress" in b:
            raise ValueError(f"{path}: {name} still has an old field")
        if a.get("minEnemyProgress") != b.get("enemyUseUnlockAtProgress"):
            raise ValueError(f"{path}: {name} enemyUseUnlockAtProgress differs")
        if a.get("minDropProgress") != b.get("enemyDropUnlockAtProgress"):
            raise ValueError(f"{path}: {name} enemyDropUnlockAtProgress differs")
        expected_stock = a.get("minDropProgress")
        if expected_stock == "blocked":
            expected_stock = None
        if expected_stock != b.get("shopStockUnlockAtProgress"):
            raise ValueError(f"{path}: {name} shopStockUnlockAtProgress differs")
        rest_a = {k: v for k, v in a.items() if k not in ("minEnemyProgress", "minDropProgress")}
        rest_b = {k: v for k, v in b.items() if k not in ("enemyUseUnlockAtProgress", "enemyDropUnlockAtProgress", "shopStockUnlockAtProgress")}
        if rest_a != rest_b:
            raise ValueError(f"{path}: {name} other fields changed")


def main(paths):
    for path in paths:
        raw = open(path, "rb").read()
        text = raw.decode("utf-8")
        if OLD_USE not in text and OLD_DROP not in text:
            print(f"{path}: nothing to do")
            continue
        new = migrate_text(text)
        check(text, new, path)
        open(path, "wb").write(new.encode("utf-8"))
        print(f"{path}: {text.count(OLD_USE)} use, {text.count(OLD_DROP)} drop fields rewritten")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1:])
