#!/usr/bin/env python3
"""Draw quarry sheets and create the editable leaf texture if missing."""

import argparse
import random
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
SIZE = 32
COLUMNS = 7
TILES = (
    "masonry",
    "paving",
    "timber",
    "metal",
    "lamp",
    "trim",
    "grass",
    "leaves",
    "rock",
    "dirt",
    "timber_end",
    "grass_side",
    "tree",
    "tree_end",
    "tuft_1",
    "tuft_2",
    "tuft_3",
    "flower_1",
    "flower_2",
    "flower_3",
    "banner",
)

# stone, timber, grass, leaves, soil, blossom, lamp; theme ids are saved in worlds.
PALETTES = {
    "classic": ("66717c", "806149", "697c4b", "405e44", "796049", "d5918b", "f6d68d"),
    "sakura": ("657a8a", "926b60", "7a885b", "c890a1", "88705d", "e4b1bf", "e9cfa5"),
    "coral": ("a18477", "87665f", "748785", "bc7e74", "8a7564", "e6a675", "8ed3cc"),
    "crystal": ("746f8d", "665b7a", "696f87", "9591c0", "655b71", "b4d1e1", "b6d6ee"),
    "frost": ("9bafb9", "778c92", "a2b7ba", "b8d0d1", "7c8b91", "d2e6e4", "bfe2e7"),
    "mushroom": ("7f7776", "806459", "7e735a", "9a665e", "7d6557", "e1b991", "e8c3a1"),
    "bamboo": ("869078", "9b9360", "7d8a51", "75834c", "827354", "ead6a1", "e7d49a"),
    "desert": ("b39978", "8b7058", "9a9662", "89835a", "a58a65", "d5a36b", "f0cb83"),
    "volcanic": ("665f60", "6e5950", "7c6952", "965c4c", "6d5c51", "dd9a62", "efa16e"),
    "willow": ("778481", "7c7560", "778768", "628268", "807464", "d1d5ad", "c3d8ac"),
    "cursed": ("605d6d", "6c5969", "6c6579", "79698a", "6c5a65", "c4a3c3", "b7a3d6"),
    "golden": ("928972", "a08750", "a09757", "baa15f", "8c7759", "ecd089", "f2d898"),
    "birch": ("a3a59b", "b6ada0", "829163", "89a176", "8d7b67", "ebe3c9", "e5dfbc"),
    "jungle": ("687e73", "786244", "607e4f", "476c4d", "766448", "d49a86", "c5d5a0"),
    "redwood": ("81766b", "996b53", "7d7950", "596e4e", "85694f", "cb8867", "edc395"),
    "baobab": ("9b927d", "9a8970", "a29d6b", "849064", "9c835f", "d2bd8a", "e8cc9b"),
    "emerald": ("5c7c74", "567264", "689783", "73ac99", "546e65", "a9d7bc", "a0dcc8"),
}


def color(value):
    return tuple(int(value[index : index + 2], 16) for index in (0, 2, 4)) + (255,)


def shade(value, amount):
    return tuple(max(0, min(255, channel + amount)) for channel in value[:3]) + (
        value[3],
    )


def substrate(base, seed, grain=1):
    """Wrap each stroke around the tile to break up repeating edges."""
    image = Image.new("RGBA", (32, 32), base)
    rnd = random.Random(seed)
    for _ in range(88):
        x, y = rnd.randrange(32), rnd.randrange(32)
        value = shade(base, rnd.choice([-18, -10, -6, 7, 12]))
        for _ in range(rnd.randint(3, 6) * grain):
            image.putpixel((x, y), value)
            y = (y + rnd.choice([0, 1, 1])) % 32
            x = (x + rnd.choice([-1, 0, 0, 1])) % 32
    return image


def panel(base, width, height, stagger=0):
    image = substrate(base, width * height)
    pen = ImageDraw.Draw(image)
    for y in range(0, 32, height):
        offset = stagger * ((y // height) % 2)
        for x in range(-offset, 32, width):
            pen.rectangle(
                (x, y, x + width - 1, y + height - 1), outline=shade(base, -31)
            )
            pen.line(
                (x + 1, y + height - 3, x + 1, y + 1, x + width - 3, y + 1),
                fill=shade(base, 24),
            )
            pen.line(
                (x + 3, y + height - 2, x + width - 2, y + height - 2),
                fill=shade(base, -13),
            )
            pen.point((x + 1, y + 1), fill=shade(base, 45))
    return image


def lamp(metal, glow):
    image = panel(metal, 32, 32)
    draw = ImageDraw.Draw(image)
    for edge, value in [(4, -40), (6, 26), (7, -30)]:
        draw.rectangle((edge, edge, 31 - edge, 31 - edge), fill=shade(metal, value))
    for y in (9, 14, 19):
        draw.rectangle((9, y, 22, y + 3), fill=shade(glow, -27))
        draw.rectangle((10, y + 1, 21, y + 2), fill=shade(glow, 37))
    for x in (3, 27):
        for y in (3, 27):
            draw.rectangle((x, y, x + 1, y + 1), fill=shade(metal, 54))
    return image


def canopy(base, seed):
    image = substrate(shade(base, -23), seed)
    draw = ImageDraw.Draw(image)
    rng = random.Random(seed)
    for row in range(-1, 7):
        for col in range(-1, 6):
            x, y = col * 7 + rng.randint(-2, 2), row * 5 + rng.randint(-1, 1)
            leaf = shade(base, rng.randint(-17, 10))
            draw.polygon(
                [(x - 4, y), (x + 2, y - 3), (x + 5, y), (x, y + 4)], fill=leaf
            )
            draw.line((x - 3, y, x + 2, y - 3, x + 4, y - 1), fill=shade(leaf, 24))
            draw.line((x, y + 3, x + 3, y + 1), fill=shade(leaf, -16))
    return image


def sprig(base, bloom, variant, theme):
    image = Image.new("RGBA", (32, 32))
    draw = ImageDraw.Draw(image)
    rng = random.Random(theme + str(variant))
    for i, dx in enumerate([-12, 11, -6, 6, 0]):
        x = 15 + dx
        y = rng.randrange(14, 23) - variant * 2
        tip = shade(base, 11 * i - 17)
        draw.polygon([(14, 31), (x, y), (x + 2, y + 7), (18, 31)], fill=shade(tip, -18))
        draw.line((x, y, 15, 30), fill=tip, width=2)
    if bloom:
        for x, y in [(15, 7), (8, 13), (22, 11)][: variant + 1]:
            draw.line((x, y, 16, 30), fill=shade(base, 12), width=2)
            for dx, dy in [(-3, 0), (0, 3), (3, 0), (0, -3)]:
                draw.rectangle(
                    (x + dx - 1, y + dy - 1, x + dx + 1, y + dy + 1),
                    fill=shade(bloom, -dy * 6),
                )
            draw.rectangle((x - 1, y - 1, x + 1, y + 1), fill=shade(bloom, 59))
    return image


def make_sheet(theme):
    stone, wood, grass, leaf, soil, bloom, glow = map(color, PALETTES[theme])
    metal = shade(stone, -21)
    turf = substrate(grass, 91)
    earth = substrate(soil, 88, 2)
    bank = earth.copy()
    for x in range(32):
        depth = 5 + (x * 3 // 7 % 4)
        bank.paste(turf.crop((x, 0, x + 1, depth)), (x, 0))
    end = substrate(wood, 63)
    for r in (2, 5, 9, 14):
        ImageDraw.Draw(end).rectangle(
            (15 - r, 16 - r, 15 + r, 16 + r), outline=shade(wood, -24)
        )
    boards = panel(wood, 8, 32)
    path = (
        panel(stone, 16, 16)
        if theme in ("classic", "frost", "crystal", "desert")
        else boards.transpose(Image.Transpose.ROTATE_90)
    )
    flag = Image.new("RGBA", (32, 32))
    draw = ImageDraw.Draw(flag)
    draw.polygon([(4, 2), (27, 2), (27, 24), (16, 31), (4, 24)], fill=metal)
    draw.line((6, 3, 6, 23, 16, 29, 25, 23, 25, 3), fill=bloom, width=2)
    for y in (8, 14):
        draw.line((10, y + 5, 16, y, 22, y + 5), fill=glow, width=2)
    draw.rectangle((1, 0, 30, 2), fill=wood)
    tiles = [
        panel(stone, 16, 8, 8),
        path,
        boards,
        panel(metal, 32, 32),
        lamp(metal, glow),
        panel(shade(stone, -15), 32, 8),
        turf,
        Image.new("RGBA", (SIZE, SIZE), leaf),
        substrate(stone, 41),
        earth,
        end,
        bank,
        substrate(wood, 32, 4),
        end,
    ]
    for flower in (None, bloom):
        tiles.extend(sprig(grass, flower, n, theme) for n in range(3))
    tiles.append(flag)
    assert len(tiles) == len(TILES)
    sheet = Image.new("RGBA", (COLUMNS * SIZE, 3 * SIZE))
    for index, image in enumerate(tiles):
        sheet.paste(image, ((index % COLUMNS) * SIZE, (index // COLUMNS) * SIZE))
    return sheet


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check",
        action="store_true",
        help="check bundled sheets against the drawing source",
    )
    parser.add_argument(
        "--preview", type=Path, help="write a contact sheet for visual review"
    )
    options = parser.parse_args()
    destination = ROOT / "textures/environment"
    if not options.check:
        destination.mkdir(parents=True, exist_ok=True)
    # Only seed the shared leaf texture once so rebuilding the sheets preserves edits.
    leaves = ROOT / "textures/prisontest_leaves.png"
    if not options.check and not leaves.exists():
        canopy(color("808080"), "classic").convert("L").save(leaves)
    with Image.open(leaves) as image:
        gray = image.convert("L")
        if image.size != (SIZE, SIZE) or image.convert("RGB") != gray.convert("RGB"):
            raise SystemExit("expected a 32x32 grayscale leaf texture: " + str(leaves))
    preview = Image.new("RGB", (COLUMNS * SIZE, len(PALETTES) * 112), "#20242a")
    labels = ImageDraw.Draw(preview)
    for index, theme in enumerate(PALETTES):
        sheet = make_sheet(theme)
        path = destination / (theme + ".png")
        if options.check:
            with Image.open(path) as stored:
                if (
                    stored.mode != "RGBA"
                    or stored.size != sheet.size
                    or stored.tobytes() != sheet.tobytes()
                ):
                    raise SystemExit("outdated environment sheet: " + str(path))
        else:
            sheet.save(path, optimize=True)
        if options.preview:
            red, green, blue, _ = color(PALETTES[theme][3])
            channels = [
                gray.point(lambda value: value + base - 128)
                for base in (red, green, blue)
            ]
            sheet.paste(Image.merge("RGB", channels), (0, SIZE))
            labels.text((0, index * 112), theme, fill="#dedede")
            preview.paste(sheet, (0, index * 112 + 14), sheet)
    if options.preview:
        preview.save(options.preview)
    print(
        "environment art: 17 original sheets, 21 tiles each"
        + (" checked" if options.check else " written")
    )


if __name__ == "__main__":
    main()
