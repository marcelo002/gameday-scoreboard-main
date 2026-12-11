#!/usr/bin/env python3
"""Regenerate firmware/fonts/panel-icons-*.bdf, the ticker's alert icons."""

import argparse
import sys
from pathlib import Path

DESCRIPTION = """\
Regenerate firmware/fonts/panel-icons-8.bdf, -12.bdf and -16.bdf.

Home Assistant's alerts lead the ticker with a 7x7 icon. The icons are
glyphs from U+E000 on, in the order of kHaAlertIcons (ha_pages.h), added to
Spleen 5x8, 6x12 and 8x16 as extras in gameday-common.yaml. Each size puts
the icon on its letters' rows.

  --check   fails when a committed file isn't what this script writes
  --show    prints every icon
"""

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / "firmware" / "fonts"

# kHaAlertIcons' order: U+E000 is the first
ICONS = [
    ("package", ["#######", "#..#..#", "#######", "#..#..#", "#..#..#", "#..#..#", "#######"]),
    ("washer", ["#######", "#.#.###", "#######", "#.###.#", "#.#.#.#", "#.###.#", "#######"]),
    ("garage", ["..###..", ".#...#.", "#######", "#.....#", "#######", "#.....#", "#######"]),
    ("battery", [".......", "######.", "##...##", "##...##", "##...##", "######.", "......."]),
    ("ac", ["#..#..#", ".#.#.#.", "..###..", "#######", "..###..", ".#.#.#.", "#..#..#"]),
    ("door", [".#####.", ".#...#.", ".#...#.", ".#..##.", ".#...#.", ".#...#.", ".#####."]),
    ("bell", ["...#...", "..###..", ".#####.", ".#####.", ".#####.", "#######", "...#..."]),
    ("warning", ["...#...", "..#.#..", "..#.#..", ".#.#.#.", ".#...#.", "#..#..#", "#######"]),
    ("trash", ["..###..", "#######", ".#.#.#.", ".#.#.#.", ".#.#.#.", ".#.#.#.", ".#####."]),
    ("mail", [".......", "#######", "##...##", "#.#.#.#", "#..#..#", "#######", "......."]),
    ("car", [".......", "..###..", ".#...#.", "#######", "#######", ".#...#.", "......."]),
    ("home", ["...#...", "..#.#..", ".#...#.", "#######", ".#...#.", ".#.#.#.", ".#.#.#."]),
    ("check", ["......#", ".....#.", ".....#.", "#...#..", ".#.#...", "..#....", "......."]),
    ("info", ["...#...", ".......", "..##...", "...#...", "...#...", "...#...", "..###.."]),
    ("timer", ["..###..", ".#.#.#.", "#..#..#", "#..##.#", "#.....#", ".#...#.", "..###.."]),
    ("water", ["...#...", "...#...", "..#.#..", ".#...#.", ".#...#.", ".#...#.", "..###.."]),
]
FIRST = 0xE000
W = H = 7
ADVANCE = 8  # a column before the words

# Spleen's size: cell rows, ascent, the icon's bottom over the baseline
SIZES = {8: (8, 7, 0), 12: (12, 9, 0), 16: (16, 12, 2)}


def bdf(size):
    rows, ascent, yoff = SIZES[size]
    out = [
        "STARTFONT 2.1",
        "COMMENT Alert icons for Spleen %dpx, from U+E000." % size,
        "COMMENT Built by scripts/build_icon_font.py; kHaAlertIcons' order.",
        "FONT -misc-panelicons-medium-r-normal--%d-%d0-72-72-C-%d0-ISO10646-1" % (rows, rows, ADVANCE),
        "SIZE %d 72 72" % rows,
        "FONTBOUNDINGBOX %d %d 0 %d" % (W, H, yoff),
        "STARTPROPERTIES 4",
        "FONT_ASCENT %d" % ascent,
        "FONT_DESCENT %d" % (rows - ascent),
        "PIXEL_SIZE %d" % rows,
        'SPACING "P"',
        "ENDPROPERTIES",
        "CHARS %d" % len(ICONS),
    ]
    for i, (name, art) in enumerate(ICONS):
        cp = FIRST + i
        out += [
            "STARTCHAR %s" % name,
            "ENCODING %d" % cp,
            "SWIDTH %d 0" % (ADVANCE * 1000 // rows),
            "DWIDTH %d 0" % ADVANCE,
            "BBX %d %d 0 %d" % (W, H, yoff),
            "BITMAP",
        ]
        for line in art:
            v = 0
            for k, c in enumerate(line):
                if c == "#":
                    v |= 0x80 >> k
            out.append("%02X" % v)
        out.append("ENDCHAR")
    out.append("ENDFONT")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=DESCRIPTION, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--show", action="store_true")
    a = ap.parse_args()
    for name, art in ICONS:
        if len(art) != H or any(len(r) != W or set(r) - set(".#") for r in art):
            sys.exit("%s: not %dx%d dots" % (name, W, H))
    if a.show:
        for i, (name, art) in enumerate(ICONS):
            print("U+%04X %s" % (FIRST + i, name))
            print("\n".join("  " + r for r in art))
        return
    # The firmware's names, in the same order
    h = (ROOT / "components" / "gameday" / "ha_pages.h").read_text()
    start = h.index("kHaAlertIcons[] = {")
    names = [n.strip().strip('"') for n in h[start:h.index("}", start)].split("{", 1)[1].split(",")]
    if names != [n for n, _ in ICONS]:
        sys.exit("ha_pages.h's kHaAlertIcons and ICONS differ")
    bad = []
    for size in SIZES:
        path = FONTS / ("panel-icons-%d.bdf" % size)
        text = bdf(size)
        if a.check:
            if not path.exists() or path.read_text() != text:
                bad.append(path.name)
        else:
            path.write_text(text)
    if bad:
        sys.exit("Out of date: %s. Run python3 scripts/build_icon_font.py" % ", ".join(bad))


if __name__ == "__main__":
    main()
