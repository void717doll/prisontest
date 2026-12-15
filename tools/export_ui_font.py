#!/usr/bin/env python3
"""export the game's pixel lettering as a web font (fontTools and brotli required)."""

import argparse
import hashlib
import json
import re
import struct
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
FONT = "fonts/PrisontestUI.woff2"


def source_hash(root):
    return hashlib.sha256((root / "src/ui_lettering.hpp").read_bytes()).digest()


def check(root):
    data = (root / FONT).read_bytes()
    if len(data) < 48 or data[:4] != b"wOF2":
        raise ValueError("invalid game web font; run python3 client/tools/export_ui_font.py")
    offset, length = struct.unpack_from(">II", data, 40)
    if length != 32 or data[offset:offset + length] != source_hash(root):
        raise ValueError("game web font is stale; run python3 client/tools/export_ui_font.py")


def glyphs(root):
    source = (root / "src/ui_lettering.hpp").read_text()
    alphabet_source, table = source.split("inline constexpr unsigned char letters[][8] = {", 1)
    alphabet_source = alphabet_source.split("alphabet =", 1)[1]
    alphabet = "".join(
        raw if raw is not None else json.loads(quoted)
        for raw, quoted in (
            match.groups() for match in re.finditer(r'R"\((.*?)\)"|("(?:[^"\\]|\\.)*")',
                                                     alphabet_source, re.DOTALL)
        )
    )
    table = re.sub(r"//[^\n]*", "", table.split("};", 1)[0])
    rows = [[int(value) for value in row.split(",") if value.strip()]
            for row in re.findall(r"\{([^{}]*)\}", table)]
    if (len(alphabet) != len(rows) or len(set(alphabet)) != len(alphabet)
            or set(alphabet) != {chr(code) for code in range(32, 127)}
            or any(len(row) > 8 or any(value < 0 or value > 63 for value in row) for row in rows)):
        raise ValueError("expected the game's complete 6-by-8 printable ASCII glyph table")
    return {char: row + [0] * (8 - len(row)) for char, row in zip(alphabet, rows)}


def export(root):
    from fontTools.fontBuilder import FontBuilder
    from fontTools.pens.ttGlyphPen import TTGlyphPen
    from fontTools.ttLib.woff2 import WOFF2FlavorData

    letters = glyphs(root)
    names = {ord(char): f"uni{ord(char):04X}" for char in letters}
    order = [".notdef", *names.values()]
    outlines, metrics = {}, {}
    for char, name in [("?", ".notdef"), *[(char, names[ord(char)]) for char in letters]]:
        rows = letters[char]
        used = [column for column in range(6) if any(row & (32 >> column) for row in rows)]
        pen = TTGlyphPen(None)
        for y, row in enumerate(rows):
            x = 0
            while x < 6:
                if not row & (32 >> x):
                    x += 1
                    continue
                start = x
                while x < 6 and row & (32 >> x):
                    x += 1
                # native lettering scales columns by size/12 and rows by size/11.
                left, right = (start - used[0]) * 110, (x - used[0]) * 110
                bottom, top = (7 - y) * 120, (8 - y) * 120
                pen.moveTo((left, bottom))
                pen.lineTo((left, top))
                pen.lineTo((right, top))
                pen.lineTo((right, bottom))
                pen.closePath()
        outlines[name] = pen.glyph()
        metrics[name] = ((used[-1] - used[0] + 1) * 110 + 132 if used else 440, 0)

    builder = FontBuilder(1320, isTTF=True)
    builder.setupGlyphOrder(order)
    builder.setupCharacterMap(names)
    builder.setupGlyf(outlines)
    builder.setupHorizontalMetrics(metrics)
    builder.setupHorizontalHeader(ascent=1056, descent=-264)
    builder.setupNameTable({
        "familyName": "Prisontest UI", "styleName": "Regular",
        "uniqueFontIdentifier": "prisontest-ui-1", "fullName": "Prisontest UI",
        "psName": "PrisontestUI-Regular", "version": "Version 1.000",
        "description": "web export of the glyphs in src/ui_lettering.hpp",
        "licenseDescription": "GNU General Public License version 3; see the prisontest source LICENSE.",
    })
    builder.setupOS2(sTypoAscender=1056, sTypoDescender=-264, sTypoLineGap=0,
                     usWinAscent=1056, usWinDescent=264, sxHeight=720, sCapHeight=960,
                     fsType=0)
    builder.setupPost()
    builder.font["head"].created = builder.font["head"].modified = 2082844800
    builder.font.flavor = "woff2"
    builder.font.flavorData = WOFF2FlavorData()
    builder.font.flavorData.privData = source_hash(root)
    builder.save(root / FONT)
    check(root)
    print(f"exported {FONT}: {len(letters)} glyphs")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check source freshness without fontTools")
    args = parser.parse_args()
    if args.check:
        check(ROOT)
        print("game web font: up to date")
    else:
        export(ROOT)
