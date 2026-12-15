#!/usr/bin/env python3
"""write the mining crack texture from its pixel pattern."""

import argparse
import struct
import zlib
from pathlib import Path

DESTINATION = Path(__file__).resolve().parents[1] / "textures"
PATTERNS = {
    "mining_crack.png": (
        {".": (0, 0, 0, 0), "1": (32, 32, 32, 210), "2": (14, 14, 14, 245)},
        [
            ".......1........",
            ".......1........",
            "........1.....11",
            "........2...11..",
            "......22..11....",
            "11....2..2......",
            "..111.222.......",
            ".....2222.......",
            ".....2..222.....",
            "....2.....2.....",
            "....2......211..",
            "..11.......1..11",
            ".1..........1...",
            "1...........1...",
            ".............1..",
            ".............1..",
        ],
    ),
}


def png_bytes(palette, rows):
    assert len(rows) == 16 and all(len(row) == 16 for row in rows)
    pixels = b"".join(
        b"\0" + bytes(channel for pixel in row for channel in palette[pixel])
        for row in rows
    )

    def chunk(kind, data):
        return (
            struct.pack(">I", len(data))
            + kind
            + data
            + struct.pack(">I", zlib.crc32(kind + data))
        )

    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", 16, 16, 8, 6, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(pixels, 9))
        + chunk(b"IEND", b"")
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check", action="store_true", help="check bundled images without writing"
    )
    args = parser.parse_args()
    for name, (palette, rows) in PATTERNS.items():
        output = png_bytes(palette, rows)
        path = DESTINATION / name
        if args.check:
            if not path.is_file() or path.read_bytes() != output:
                raise SystemExit("block art is out of date: " + str(path))
        else:
            path.write_bytes(output)
    print(
        "mining crack: original 16x16 texture "
        + ("checked" if args.check else "written")
    )


if __name__ == "__main__":
    main()
