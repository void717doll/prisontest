#!/usr/bin/env python3
"""draw the original quarry tiles; no source images are read."""

import argparse
from pathlib import Path
import random

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
SIZE = 32
COLUMNS = 7
TILES = (
    "masonry", "paving", "timber", "metal", "lamp", "trim", "grass", "leaves",
    "rock", "dirt", "timber_end", "grass_side", "tree", "tree_end",
    "tuft_1", "tuft_2", "tuft_3", "flower_1", "flower_2", "flower_3", "banner",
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
    return tuple(int(value[index:index + 2], 16) for index in (0, 2, 4)) + (255,)


def shade(value, amount):
    return tuple(max(0, min(255, channel + amount)) for channel in value[:3]) + (value[3],)


def tile(fill):
    image = Image.new("RGBA", (SIZE, SIZE), fill)
    return image, ImageDraw.Draw(image)


def masonry(base, paving=False):
    image, draw = tile(shade(base, -23))
    width, height = (16, 16) if paving else (16, 8)
    for row, y in enumerate(range(0, SIZE, height)):
        offset = 8 if row % 2 else 0
        for x in range(-offset, SIZE, width):
            fill = shade(base, ((x + row * 11) % 13) - 6)
            draw.rectangle((x + 1, y + 1, x + width - 1, y + height - 1), fill=fill)
            draw.line((x + 2, y + 1, x + width - 2, y + 1), fill=shade(fill, 10))
            draw.line((x + 1, y + 2, x + 1, y + height - 3), fill=shade(fill, 5))
            draw.line((x + 3, y + height - 2, x + width - 2, y + height - 2), fill=shade(fill, -8))
            if (row + x) % 3 == 0:
                draw.line((x + 6, y + 4, x + 9, y + 4), fill=shade(fill, -6))
    return image


def timber(base, rings=False, bark=False, theme="classic"):
    image, draw = tile(base)
    if rings:
        for radius in (14, 10, 6, 2):
            draw.rounded_rectangle((15 - radius, 15 - radius, 16 + radius, 16 + radius),
                                   radius=max(1, radius // 2), outline=shade(base, -15), width=1)
        draw.line((22, 22, 28, 28), fill=shade(base, -25))
        return image
    if theme == "birch" and bark:
        for y, x, width in ((3, 2, 6), (9, 17, 9), (16, 3, 10), (24, 19, 7), (29, 5, 4)):
            draw.rectangle((x, y, x + width, y + 1), fill=shade(base, -65))
            draw.line((x + 2, y + 2, x + width - 1, y + 2), fill=shade(base, -30))
        return image
    for x in range(0, SIZE, 8):
        draw.line((x, 0, x, 31), fill=shade(base, -23))
        draw.line((x + 1, 0, x + 1, 31), fill=shade(base, 9))
        draw.line((x + 5, 0, x + 5, 10, x + 4, 14, x + 4, 25, x + 5, 31),
                  fill=shade(base, -10))
        if theme == "bamboo":
            draw.line((x + 1, 9, x + 7, 9), fill=shade(base, -20))
            draw.line((x + 1, 10, x + 7, 10), fill=shade(base, 15))
            draw.line((x + 1, 26, x + 7, 26), fill=shade(base, -20))
        elif not bark:
            y = 10 if x % 16 else 25
            draw.line((x, y, x + 7, y), fill=shade(base, -20))
    if theme != "bamboo":
        draw.ellipse((10, 13, 14, 20), outline=shade(base, -21))
        draw.line((12, 15, 12, 18), fill=shade(base, -16))
    return image


def rock(base, seed, soil=False):
    image, draw = tile(base)
    rng = random.Random(seed)
    for _ in range(16 if soil else 10):
        x, y = rng.randrange(32), rng.randrange(32)
        w, h = rng.randrange(3, 9), rng.randrange(2, 5)
        points = [(x, y + 1), (x + 2, y), (x + w - 1, y), (x + w, y + h - 1),
                  (x + w - 2, y + h), (x + 1, y + h)]
        fill = shade(base, rng.choice((-8, -4, 4, 7)))
        for dx in (-32, 0):
            for dy in (-32, 0):
                draw.polygon([(px + dx, py + dy) for px, py in points],
                             fill=fill)
    return image


def grass(base, seed):
    image = rock(base, seed, True)
    draw = ImageDraw.Draw(image)
    rng = random.Random(seed)
    for _ in range(25):
        x, y = rng.randrange(32), rng.randrange(32)
        draw.line((x, y, x + 1, y - 2), fill=shade(base, rng.choice((-11, 9))))
    return image


def leaves(base, theme):
    image, draw = tile((0, 0, 0, 0))
    for row, y in enumerate(range(-5, 36, 8)):
        for x in range(-5 + (row % 2) * 4, 36, 8):
            fill = shade(base, ((x % 32 + (y % 32) * 3) % 23) - 13)
            if theme in ("crystal", "emerald"):
                draw.polygon([(x, y + 5), (x + 4, y), (x + 9, y + 4), (x + 5, y + 10)],
                             fill=shade(fill, -10))
                draw.polygon([(x + 1, y + 5), (x + 4, y + 1), (x + 5, y + 8)], fill=shade(fill, 13))
                if theme == "emerald":
                    draw.line((x + 6, y + 2, x + 6, y + 7), fill=shade(fill, 22))
            elif theme == "sakura":
                for px, py in ((2, 3), (5, 1), (7, 5), (4, 7)):
                    draw.ellipse((x + px - 2, y + py - 2, x + px + 2, y + py + 2), fill=fill)
                draw.point((x + 4, y + 4), fill=shade(fill, 28))
            elif theme == "mushroom":
                draw.ellipse((x, y, x + 9, y + 8), fill=shade(fill, -12))
                draw.ellipse((x + 1, y, x + 7, y + 6), fill=shade(fill, 5))
                draw.rectangle((x + 3, y + 2, x + 4, y + 3), fill=shade(fill, 36))
            elif theme == "coral":
                draw.arc((x, y, x + 9, y + 9), 180, 360, fill=fill, width=3)
                draw.line((x + 5, y + 9, x + 5, y + 2), fill=shade(fill, 15), width=2)
            elif theme in ("classic", "redwood", "frost"):
                draw.line((x + 4, y, x + 4, y + 9), fill=shade(fill, -15), width=2)
                for off in (2, 5, 8):
                    draw.line((x, y + off - 2, x + 4, y + off, x + 8, y + off - 2),
                              fill=shade(fill, 12 if theme == "frost" else 3), width=2)
                if theme == "redwood":
                    draw.line((x + 3, y + 2, x + 6, y + 2), fill=shade(fill, 15))
            elif theme in ("bamboo", "willow"):
                draw.line((x + 4, y, x + 5, y + 10), fill=shade(fill, -10))
                for off in (0, 4):
                    draw.polygon([(x + 4, y + off + 3), (x, y + off), (x + 2, y + off + 5)], fill=fill)
                    draw.polygon([(x + 5, y + off + 4), (x + 9, y + off + 1),
                                  (x + 7, y + off + 7)], fill=shade(fill, 12))
                if theme == "willow":
                    draw.line((x + 7, y + 5, x + 7, y + 10), fill=shade(fill, 5))
            elif theme == "jungle":
                draw.polygon([(x + 4, y), (x + 8, y + 2), (x + 9, y + 7), (x + 5, y + 10),
                              (x + 1, y + 7), (x, y + 2)], fill=fill)
                draw.line((x + 4, y + 1, x + 5, y + 9), fill=shade(fill, 18))
                for off in (3, 6):
                    draw.line((x + 2, y + off - 1, x + 5, y + off, x + 8, y + off - 1),
                              fill=shade(fill, 7))
            elif theme in ("golden", "baobab", "desert"):
                draw.polygon([(x + 4, y), (x + 6, y + 4), (x + 9, y + 2), (x + 7, y + 6),
                              (x + 9, y + 8), (x + 5, y + 8), (x + 1, y + 9), (x + 2, y + 6),
                              (x, y + 3), (x + 3, y + 4)], fill=fill)
                draw.line((x + 4, y + 3, x + 5, y + 9), fill=shade(fill, 16))
                if theme == "desert":
                    draw.line((x + 1, y + 5, x + 7, y + 7), fill=shade(fill, -15))
            elif theme == "cursed":
                draw.line((x, y + 6, x + 4, y + 2, x + 8, y + 5, x + 4, y + 9),
                          fill=shade(fill, -10), width=2)
                draw.ellipse((x + 3, y + 3, x + 6, y + 6), fill=shade(fill, 24))
            elif theme == "volcanic":
                draw.polygon([(x, y + 2), (x + 5, y), (x + 8, y + 4), (x + 7, y + 8),
                              (x + 2, y + 9)], fill=shade(fill, -14))
                draw.line((x + 2, y + 1, x + 5, y + 5, x + 2, y + 8), fill=shade(fill, 26))
            else:
                draw.polygon([(x, y + 4), (x + 3, y), (x + 7, y + 1), (x + 9, y + 5),
                              (x + 6, y + 9), (x + 1, y + 8)], fill=shade(fill, -10))
                draw.line((x + 2, y + 2, x + 6, y + 6), fill=shade(fill, 12))
                draw.line((x + 4, y + 3, x + 6, y + 3), fill=shade(fill, 5))
    return image


def plant(base, blossom, theme, variant, flowering):
    image, draw = tile((0, 0, 0, 0))
    stem = shade(base, -22)
    if theme == "coral":
        for x, y in ((9, 14 + variant), (19, 7 + variant * 2), (25, 20)):
            fill = blossom if flowering else base
            draw.line((x, 30, x, y), fill=fill, width=3)
            draw.line((x, y + 9, x - 5, y + 5, x - 5, y + 1), fill=fill, width=3)
            draw.line((x, y + 13, x + 5, y + 9, x + 5, y + 4), fill=shade(fill, -9), width=3)
            draw.point((x, y), fill=shade(fill, 30))
        return image
    if flowering and theme in ("willow", "bamboo"):
        x, y = 16, 15 + variant
        draw.line((x, y + 3, x - 2, 30), fill=stem, width=2)
        draw.polygon([(4, 26), (12, 24), (16, 28), (24, 26), (29, 30), (5, 30)], fill=base)
        for points in ([(x - 9, y), (x - 5, y + 7), (x + 2, y + 6)],
                       [(x + 9, y), (x + 5, y + 7), (x - 2, y + 6)],
                       [(x, y - 7), (x - 4, y + 3), (x, y + 7), (x + 4, y + 3)]):
            draw.polygon(points, fill=blossom)
        draw.rectangle((x - 1, y + 3, x + 1, y + 5), fill=shade(blossom, 25))
        return image
    if flowering and theme in ("redwood", "volcanic", "baobab"):
        for x, y in ((9, 18 + variant), (16, 9 + variant), (23, 15 + variant)):
            draw.line((16, 30, x, y), fill=stem, width=2)
            for off in (7, 12):
                draw.polygon([(x, y + off), (x - 4, y + off - 3), (x - 2, y + off + 1)], fill=base)
            draw.polygon([(x, y - 5), (x - 3, y), (x, y + 3), (x + 3, y)], fill=blossom)
            draw.line((x, y - 2, x + 1, y + 1), fill=shade(blossom, 25))
        return image
    if flowering and theme in ("mushroom", "cursed"):
        for x, y, radius in ((11, 16 - variant, 8), (23, 23, 5)):
            draw.rectangle((x - 1, y, x + 1, 30), fill=shade(blossom, -8))
            draw.polygon([(x - radius, y), (x - radius + 2, y - 5), (x - 2, y - 8),
                          (x + 3, y - 8), (x + radius, y - 2), (x + radius, y + 1)], fill=blossom)
            draw.line((x - radius + 1, y + 1, x + radius - 1, y + 1), fill=shade(blossom, -31))
            draw.rectangle((x - 3, y - 5, x - 1, y - 4), fill=shade(blossom, 35))
            draw.point((x + 3, y - 3), fill=shade(blossom, 35))
        return image
    if theme in ("crystal", "emerald") and flowering:
        for x, y, radius in ((10, 13 + variant, 4), (18, 5 + variant * 2, 5), (25, 19, 3)):
            draw.polygon([(x - radius, 30), (x - radius, y + 4), (x, y),
                          (x + radius, y + 4), (x + radius - 1, 30)], fill=shade(blossom, -25))
            draw.polygon([(x - radius + 1, 29), (x - radius + 1, y + 4), (x, y + 1),
                          (x, 29)], fill=blossom)
            draw.line((x, y + 1, x, 26), fill=shade(blossom, 35))
        return image
    if theme == "desert":
        draw.rounded_rectangle((13, 7 + variant, 18, 31), radius=2, fill=base)
        draw.line((14, 11 + variant, 14, 29), fill=shade(base, 14))
        draw.line((10, 15, 10, 22, 15, 22), fill=base, width=3)
        draw.line((22, 11, 22, 18, 18, 18), fill=shade(base, -10), width=3)
        if flowering:
            draw.rectangle((14, 5 + variant, 17, 8 + variant), fill=blossom)
            draw.point((15, 6 + variant), fill=shade(blossom, 35))
        return image
    if flowering:
        flowers = ((12, 11 + variant * 2, 4), (23, 19 - variant, 3))
        for x, y, radius in flowers:
            draw.line((x - 1, 30, x, y + 2), fill=stem, width=2)
            draw.polygon([(x, y + 12), (x - 7, y + 8), (x - 5, y + 13)], fill=base)
            draw.polygon([(x, y + 16), (x + 7, y + 10), (x + 6, y + 15)], fill=shade(base, 12))
            for ox, oy in ((-radius, 0), (radius, 0), (0, -radius), (0, radius)):
                draw.ellipse((x + ox - 2, y + oy - 2, x + ox + 2, y + oy + 2), fill=blossom)
            draw.rectangle((x - 1, y - 1, x + 1, y + 1), fill=(237, 204, 118, 255))
        return image
    for x, tip_x, y in ((6, 3, 19), (11, 7, 10 + variant * 2), (16, 15, 7),
                         (19, 24, 15 - variant), (25, 29, 22)):
        draw.polygon([(x - 1, 31), (tip_x, y), (x + 2, 26), (x + 2, 31)], fill=base)
        draw.line((x, 30, tip_x, y + 1), fill=shade(base, 17))
        if theme in ("willow", "jungle", "bamboo"):
            draw.polygon([(x, 24), (x - 5, 20), (x - 2, 25)], fill=shade(base, -8))
            draw.polygon([(x, 19), (x + 5, 16), (x + 2, 21)], fill=shade(base, 8))
    return image


def lamp(base, glow, theme):
    image, draw = tile(shade(base, -25))
    draw.rectangle((2, 2, 29, 29), fill=shade(base, 7))
    draw.rectangle((4, 4, 27, 27), fill=shade(glow, -30))
    draw.rectangle((6, 6, 25, 25), fill=glow)
    draw.line((7, 7, 24, 7), fill=shade(glow, 20))
    for x in (11, 20):
        draw.rectangle((x, 4, x + 1, 27), fill=shade(base, -15))
    draw.rectangle((4, 15, 27, 16), fill=shade(base, -15))
    for x, y in ((2, 2), (28, 2), (2, 28), (28, 28)):
        draw.point((x, y), fill=shade(base, 30))
    if theme in ("crystal", "emerald", "frost"):
        draw.polygon([(16, 8), (21, 16), (16, 23), (11, 16)], fill=shade(glow, 22))
    return image


def banner(base, accent, theme):
    image, draw = tile(shade(base, -15))
    draw.rectangle((2, 2, 29, 29), outline=accent, width=1)
    draw.rectangle((4, 4, 27, 27), outline=shade(base, 12), width=1)
    if theme in ("mushroom", "coral"):
        draw.ellipse((8, 7, 23, 20), fill=accent)
        draw.rectangle((8, 17, 23, 22), fill=shade(base, -15))
        draw.rectangle((14, 16, 17, 24), fill=accent)
        draw.rectangle((12, 10, 14, 12), fill=shade(accent, 22))
    elif theme in ("bamboo", "willow", "jungle", "redwood", "baobab", "birch"):
        draw.line((16, 24, 16, 9), fill=accent, width=2)
        for y in (12, 17, 22):
            draw.line((9, y - 4, 16, y, 23, y - 4), fill=accent, width=2)
    else:
        draw.polygon([(16, 7), (24, 15), (16, 25), (7, 16)], outline=accent, width=2)
        draw.polygon([(16, 11), (20, 15), (16, 20), (12, 16)], fill=shade(accent, -5))
    return image


def make_sheet(theme):
    stone, wood, turf, leaf, soil, blossom, glow = [color(value) for value in PALETTES[theme]]
    metal = (62, 67, 72, 255)
    grass_top = grass(turf, 507)
    grass_side = rock(soil, 180, True)
    grass_overlay = Image.new("RGBA", (32, 32))
    overlay_draw = ImageDraw.Draw(grass_overlay)
    for x in range(32):
        depth = (5, 6, 7, 7, 6, 5, 5, 6)[x % 8]
        for y in range(depth):
            grass_overlay.putpixel((x, y), grass_top.getpixel((x, y)))
        overlay_draw.point((x, depth), fill=shade(turf, -18))
    grass_side.alpha_composite(grass_overlay)
    plates, draw = tile(metal)
    draw.rectangle((0, 0, 31, 31), outline=shade(metal, -17))
    draw.line((1, 30, 1, 1, 30, 1), fill=shade(metal, 10))
    for x, y in ((3, 3), (28, 3), (3, 28), (28, 28)):
        draw.rectangle((x, y, x + 1, y + 1), fill=shade(metal, 20))
    boards_as_path = theme in ("sakura", "bamboo", "willow", "golden", "redwood", "baobab")
    path = timber(wood, theme=theme) if boards_as_path else masonry(stone, paving=True)
    tiles = [
        masonry(stone), path, timber(wood, theme=theme), plates, lamp(metal, glow, theme),
        rock(shade(stone, -17), 921), grass_top, leaves(leaf, theme), rock(stone, 301),
        rock(soil, 180, True), timber(wood, rings=True), grass_side,
        timber(wood, bark=True, theme=theme), timber(wood, rings=True),
    ]
    for variant in range(3):
        tiles.append(plant(turf, blossom, theme, variant, False))
    for variant in range(3):
        flower_color = shade(blossom, (0, 20, -16)[variant])
        if theme == "classic":
            flower_color = (color("d5918b"), color("dec174"), color("a694c0"))[variant]
        tiles.append(plant(turf, flower_color, theme, variant, True))
    tiles.append(banner(stone, glow, theme))
    sheet = Image.new("RGBA", (COLUMNS * SIZE, 3 * SIZE))
    for index, image in enumerate(tiles):
        sheet.paste(image, ((index % COLUMNS) * SIZE, (index // COLUMNS) * SIZE))
    return sheet


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check bundled sheets against the drawing source")
    parser.add_argument("--preview", type=Path, help="write a contact sheet for visual review")
    options = parser.parse_args()
    destination = ROOT / "textures/environment"
    if not options.check:
        destination.mkdir(parents=True, exist_ok=True)
    preview = Image.new("RGB", (COLUMNS * SIZE, len(PALETTES) * 112), "#20242a")
    labels = ImageDraw.Draw(preview)
    for index, theme in enumerate(PALETTES):
        sheet = make_sheet(theme)
        path = destination / (theme + ".png")
        if options.check:
            with Image.open(path) as stored:
                if stored.mode != "RGBA" or stored.size != sheet.size or stored.tobytes() != sheet.tobytes():
                    raise SystemExit("outdated environment sheet: " + str(path))
        else:
            sheet.save(path, optimize=True)
        if options.preview:
            labels.text((0, index * 112), theme, fill="#dedede")
            preview.paste(sheet, (0, index * 112 + 14), sheet)
    if options.preview:
        preview.save(options.preview)
    print("environment art: 17 original sheets, 21 tiles each" + (" checked" if options.check else " written"))


if __name__ == "__main__":
    main()
