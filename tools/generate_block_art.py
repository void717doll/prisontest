#!/usr/bin/env python3
"""write the original mine textures from their pixel patterns."""

import argparse
from pathlib import Path
import struct
import zlib


DESTINATION = Path(__file__).resolve().parents[1] / "textures"
PATTERNS = {
    "prisontest_stone.png": (
        {"1": (160, 160, 160, 255), "2": (178, 178, 178, 255),
         "3": (188, 188, 188, 255), "4": (198, 198, 198, 255)},
        [
            "3333333333333333",
            "3333333333333333",
            "3333444443333333",
            "3334444444433333",
            "3344444333333333",
            "3333333333333333",
            "3333333333322333",
            "3333322222223333",
            "2222223333333322",
            "3333333333333333",
            "3333333333333333",
            "3333333444443333",
            "3333334444433333",
            "3333322333333333",
            "3333333333333333",
            "3333333333333333",
        ],
    ),
    "prisontest_ore.png": (
        {".": (0, 0, 0, 0), "1": (82, 87, 97, 235),
         "2": (159, 169, 184, 255), "3": (205, 214, 225, 255),
         "4": (240, 244, 249, 255)},
        [
            "................",
            "................",
            "...344..........",
            "..34321.........",
            "..2321.....34...",
            "...11.....3421..",
            "..........231...",
            "......34...1....",
            ".....3421.......",
            ".....231........",
            "......1.........",
            "..34......344...",
            "..321....34321..",
            "...1......231...",
            "...........1....",
            "................",
        ],
    ),
    "prisontest_void.png": (
        {"1": (76, 81, 88, 255), "2": (111, 117, 125, 255),
         "3": (132, 138, 147, 255), "4": (150, 156, 165, 255)},
        [
            "2222222222222222",
            "2333333322333322",
            "2334443332334322",
            "2333333322333322",
            "2222333222222222",
            "2211222223333322",
            "2222333333343322",
            "2333344333333322",
            "2333333322222222",
            "2222333222112222",
            "2222222223333322",
            "2333333333433322",
            "2344433333333322",
            "2333332222222222",
            "2222222222222222",
            "2222222222222222",
        ],
    ),
    "mining_crack.png": (
        {".": (0, 0, 0, 0), "1": (22, 21, 25, 210),
         "2": (10, 9, 12, 245)},
        [
            "...1.........1..",
            "....1.......1...",
            "....1......1....",
            ".....2.....1....",
            "......2...2.....",
            "11....2..2......",
            "..11...22.......",
            "....22222...1111",
            ".......22222....",
            "......2..2......",
            ".....2...2......",
            "...22.....2.....",
            "..1........2....",
            ".1.........1....",
            ".1..........1...",
            "1............1..",
        ],
    ),
}


def png_bytes(palette, rows):
    assert len(rows) == 16 and all(len(row) == 16 for row in rows)
    pixels = b"".join(b"\0" + bytes(channel for pixel in row for channel in palette[pixel])
                      for row in rows)

    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data +
                struct.pack(">I", zlib.crc32(kind + data)))

    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", 16, 16, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(pixels, 9)) + chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check bundled images without writing")
    args = parser.parse_args()
    for name, (palette, rows) in PATTERNS.items():
        output = png_bytes(palette, rows)
        path = DESTINATION / name
        if args.check:
            if not path.is_file() or path.read_bytes() != output:
                raise SystemExit("block art is out of date: " + str(path))
        else:
            path.write_bytes(output)
    print("block art: four original 16x16 textures " + ("checked" if args.check else "written"))


if __name__ == "__main__":
    main()
