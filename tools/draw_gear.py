"""Build the demo's neutral 16px materials without reading source images."""

from pathlib import Path
from random import Random

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1] / "textures"


class Tile:
    def __init__(self, base=None):
        self.image = Image.new(
            "LA", (16, 16), (base, 255) if base is not None else (0, 0)
        )
        self.pen = ImageDraw.Draw(self.image)

    def inset(self, level, *points):
        self.pen.polygon(points, (level, 255))

    def stroke(self, level, *points):
        self.pen.line(points, (level, 255))

    def plate(self, level, edge, *points):
        """A bevel lit from the top left. Only the exposed rim catches light."""
        mask = Image.new("1", (18, 18))
        ImageDraw.Draw(mask).polygon([(x + 1, y + 1) for x, y in points], 1)
        for y in range(1, 17):
            for x in range(1, 17):
                if mask.getpixel((x, y)):
                    nx = mask.getpixel((x + 1, y)) - mask.getpixel((x - 1, y))
                    ny = mask.getpixel((x, y + 1)) - mask.getpixel((x, y - 1))
                    light = round(edge * (nx * 0.55 + ny * 0.85))
                    self.image.putpixel(
                        (x - 1, y - 1), (max(12, min(248, level + light)), 255)
                    )

    def box(self, level, edge, x, y, w, h):
        self.plate(
            level, edge, (x, y), (x + w - 1, y), (x + w - 1, y + h - 1), (x, y + h - 1)
        )

    def save(self, name):
        if name not in (
            "inventory_pack",
            "inventory_pack_full",
            "minebomb",
            "mining_crack",
        ):
            name = "prisontest_" + name
        self.image.convert("RGBA").save(ROOT / (name + ".png"))


def tools():
    tool = Image.new("RGBA", (16, 16))
    # Draw one blade up to the handle axis (x + y = 15).
    steel = {".": 0, "o": 43, "s": 86, "m": 152, "l": 207, "w": 247}
    edge = (
        "...ooooooo",
        "..osmmlllwoo",
        "...oooossmlwoo",
        ".........omlw",
        "..........om",
    )
    pen = ImageDraw.Draw(tool)
    # The renderer preserves the cool steel shades and tints only grayscale pixels.
    shaft = (
        "#77828d",
        "#a2acb6",
        "#c1cbd4",
        "#e2e9ef",
        "#c1cbd4",
        "#a2acb6",
        "#8995a1",
        "#a2acb6",
        "#c1cbd4",
        "#e2e9ef",
        "#8995a1",
    )
    for x, highlight in enumerate(shaft):
        y = 14 - x
        pen.point((x, y), highlight)
        pen.point((x, y + 1), "#525d69" if x else "#3c4752")
    for y, row in enumerate(edge):
        for x, shade in enumerate(row):
            if steel[shade]:
                pen.point([(x, y), (15 - y, 15 - x)], (steel[shade],) * 3)
    tool.save(ROOT / "prisontest_pickaxe.png")

    # Mirror the steel tips around the vertical rod in the parts menu.
    head = Tile()
    blade = (
        "......oo",
        "....oowl",
        "...olwlm",
        "..olmmss",
        ".olmssoo",
        ".mso....",
        "omo.....",
        "ms......",
        "s.......",
    )
    for y, row in enumerate(blade, 3):
        for x, shade in enumerate(row):
            if steel[shade]:
                head.pen.point([(x, y), (15 - x, y)], (steel[shade], 255))
    head.save("pick_part_head")

    t = Tile()
    t.box(123, 56, 7, 2, 3, 12)
    t.box(84, 40, 6, 12, 5, 2)
    t.stroke(197, (7, 2), (9, 2))
    for y in (4, 8, 10):
        t.stroke(76, (7, y + 1), (9, y))
    t.save("pick_part_rod")

    t = Tile()
    t.plate(134, 72, (3, 11), (11, 3), (12, 4), (4, 12))
    t.plate(168, 80, (3, 4), (4, 3), (12, 11), (11, 12))
    t.box(206, 46, 7, 7, 2, 2)
    t.save("pick_part_binding")

    t = Tile()
    t.plate(119, 43, (3, 4), (10, 3), (13, 6), (12, 11), (5, 12), (2, 9))
    t.box(63, 31, 5, 6, 5, 4)
    t.stroke(183, (6, 7), (8, 7))
    t.stroke(213, (4, 5), (5, 5))
    t.save("pick_part")


def resources():
    t = Tile()
    t.plate(105, 39, (8, 1), (12, 5), (11, 11), (7, 14), (3, 9), (4, 5))
    t.inset(184, (4, 5), (8, 1), (6, 8), (4, 9))
    t.inset(234, (8, 2), (9, 6), (7, 12), (6, 7))
    t.inset(149, (9, 6), (11, 5), (9, 11), (7, 13))
    t.stroke(245, (4, 5), (6, 4))
    t.save("crystal")

    t = Tile()
    for x, y, v in [(5, 9, 115), (9, 9, 109), (3, 10, 137), (7, 7, 183), (8, 10, 146)]:
        t.plate(v, 48, (x - 2, y + 1), (x, y - 1), (x + 2, y + 1))
    t.stroke(215, (4, 7), (5, 6))
    t.stroke(164, (12, 11), (13, 11))
    t.save("crystal_dust")

    t = Tile()
    t.plate(
        61, 36, (1, 11), (4, 7), (7, 7), (9, 3), (12, 5), (14, 11), (9, 13), (4, 13)
    )
    t.plate(74, 38, (3, 10), (6, 5), (9, 7), (8, 11), (5, 12))
    t.inset(29, (9, 8), (13, 10), (10, 12))
    t.save("robot_fuel")

    flask = Image.new("RGBA", (16, 16))
    pen = ImageDraw.Draw(flask)
    pen.rectangle((5, 0, 10, 3), "#553425")
    pen.rectangle((6, 0, 9, 2), "#be7039")
    pen.line((6, 0, 8, 0), "#f4be6b")
    pen.polygon(
        [
            (5, 3),
            (10, 3),
            (10, 5),
            (14, 9),
            (14, 12),
            (11, 15),
            (4, 15),
            (1, 12),
            (1, 9),
            (5, 5),
        ],
        "#375169",
    )
    pen.polygon(
        [
            (6, 4),
            (9, 4),
            (9, 6),
            (13, 10),
            (13, 12),
            (11, 14),
            (4, 14),
            (2, 12),
            (2, 9),
            (6, 6),
        ],
        "#a3d9e4",
    )
    pen.rectangle((4, 2, 11, 3), "#6092a8")
    pen.line((4, 2, 10, 2), "#e2ffff")
    pen.polygon(
        [(3, 9), (7, 9), (11, 8), (12, 9), (12, 12), (10, 13), (5, 13), (3, 12)],
        "#238840",
    )
    pen.polygon([(3, 9), (11, 8), (10, 11), (8, 12), (4, 12)], "#74da31")
    pen.line([(3, 9), (7, 9), (9, 8), (11, 8)], "#d8ff69")
    pen.line([(3, 10), (3, 9), (6, 6), (6, 4)], "#f2ffff")
    pen.point([(5, 11), (8, 10), (9, 6)], "#eaffab")
    flask.save(ROOT / "liquidxp.png")

    t = Tile()
    t.stroke(129, (8, 6), (9, 3), (13, 2))
    t.stroke(229, (12, 1), (13, 2))
    t.box(99, 47, 6, 4, 4, 3)
    t.plate(
        63, 29, (3, 8), (5, 6), (10, 6), (12, 8), (12, 11), (10, 13), (5, 13), (3, 11)
    )
    t.stroke(143, (4, 9), (6, 7))
    t.stroke(112, (4, 12), (11, 8))
    t.save("minebomb")


def equipment():
    t = Tile()
    t.box(66, 27, 6, 2, 4, 4)
    t.box(84, 48, 2, 7, 12, 6)
    t.box(114, 53, 3, 5, 10, 10)
    t.plate(137, 42, (3, 6), (5, 4), (10, 4), (12, 6), (11, 9), (4, 9))
    for x in (5, 9):
        t.box(59, 25, x, 8, 2, 6)
        t.stroke(221, (x, 10), (x + 1, 10))
    t.save("inventory_pack")
    for x, y in ((4, 3), (7, 1), (10, 2)):
        t.plate(192, 55, (x, y), (x + 2, y + 1), (x + 1, 5), (x - 1, 5))
    t.stroke(241, (4, 6), (11, 6))
    t.save("inventory_pack_full")

    t = Tile()
    t.plate(
        125, 44, (4, 3), (11, 3), (9, 6), (12, 10), (11, 13), (5, 14), (2, 11), (5, 6)
    )
    t.stroke(73, (5, 6), (10, 6), (12, 8))
    t.stroke(190, (6, 8), (4, 11))
    t.stroke(92, (8, 8), (9, 10))
    t.save("pouches_bag")

    tag = Image.new("RGBA", (16, 16))
    pen = ImageDraw.Draw(tag)
    pen.polygon([(0, 9), (8, 2), (13, 2), (13, 8), (6, 15), (0, 10)], "#693d30")
    pen.polygon([(1, 9), (8, 3), (12, 3), (12, 8), (6, 14)], "#d59852")
    pen.polygon([(1, 9), (8, 3), (12, 3), (12, 7), (6, 13)], "#f5d89b")
    pen.line([(1, 9), (8, 3), (12, 3)], "#fff2cb")
    pen.line((4, 9, 7, 6), "#915137")
    pen.line((6, 10, 8, 8), "#ad7042")
    pen.rectangle((9, 4, 11, 6), "#d38c38")
    pen.point((10, 5), "#442d28")
    pen.line([(11, 4), (13, 0), (15, 1), (15, 3), (12, 5)], "#795036")
    pen.line([(11, 4), (13, 1), (14, 1)], "#ffcc63")
    tag.save(ROOT / "prisontest_rename_token.png")

    t = Tile()
    t.plate(206, 44, (4, 3), (13, 3), (10, 12), (2, 12))
    t.stroke(151, (1, 12), (10, 12), (11, 11))
    t.stroke(233, (2, 11), (9, 11))
    t.stroke(139, (6, 6), (10, 6))
    t.stroke(157, (5, 8), (8, 8))
    t.save("paper")

    # Violet leather, a raised spine and a ribbon between the pages.
    book = Image.new("RGBA", (16, 16))
    pen = ImageDraw.Draw(book)
    pen.polygon([(1, 7), (8, 1), (14, 6), (14, 9), (8, 15), (1, 11)], "#291336")
    pen.line([(2, 10), (8, 14), (14, 8)], "#643383")
    pen.line([(3, 9), (8, 13), (14, 7)], "#aa8a91", 2)
    pen.line([(4, 10), (8, 12), (14, 6)], "#ffeccb")
    pen.polygon([(1, 7), (8, 1), (14, 5), (8, 11)], "#502663")
    pen.line([(1, 7), (8, 1), (14, 5)], "#9453bc")
    pen.line([(2, 8), (8, 2)], "#723c98")
    pen.line([(3, 8), (9, 3)], "#39194e")
    pen.line([(10, 10), (10, 13)], "#b54c82")
    pen.line([(8, 5), (8, 7)], "#eac5ff")
    pen.line([(7, 6), (9, 6)], "#f9e4ff")
    book.save(ROOT / "prisontest_enchant_book.png")


def companions():
    t = Tile()
    t.stroke(87, (6, 5), (5, 2), (3, 2))
    t.stroke(199, (3, 1), (3, 2))
    t.box(73, 46, 5, 10, 6, 4)
    for x in (3, 11):
        t.box(98, 50, x, 9, 2, 4)
        t.box(75, 44, x + 1 if x == 3 else x - 2, 13, 3, 2)
    t.box(121, 66, 3, 4, 10, 6)
    t.box(39, 18, 4, 6, 8, 3)
    for x in (6, 9):
        t.stroke(235, (x, 6), (x, 7))
    t.stroke(169, (7, 11), (8, 11))
    t.save("robot")

    t = Tile()
    t.plate(
        143, 42, (7, 2), (9, 2), (12, 8), (12, 11), (9, 14), (6, 14), (3, 11), (3, 8)
    )
    t.stroke(200, (5, 7), (7, 4))
    t.inset(98, (8, 8), (9, 7), (10, 9), (9, 10))
    t.stroke(116, (5, 10), (6, 11))
    t.save("pets_egg")

    t = Tile()
    for x, y, v in [(7, 7, 155), (10, 8, 107), (4, 8, 134), (8, 9, 125)]:
        t.box(v, 41, x - 1, y - 1, 3, 3)
    t.plate(89, 37, (2, 9), (13, 9), (11, 13), (4, 13))
    t.stroke(198, (3, 9), (12, 9))
    t.save("pets_food")

    # Broad locks stay legible on the small inventory cube.
    shades = dict(d=88, s=121, m=148, b=160, l=179, h=199, c=229, w=248, k=26)
    coat = (
        "mmbbbbbbbbbbbbmm",
        "mbbblllllbbbbbsm",
        "mbblllhhlllbbbsm",
        "mblllhhllllbbbbb",
        "bbllllllbbbbbbbb",
        "bbllbbbbbbbbbbmb",
        "bbbbbbbbbbbbbmmb",
        "bbbbbbbbbbmbbmmm",
        "mbbmbbbbbmmmmmmm",
        "mmmmmbbmmmmmmmss",
        "mmmmmmmmmsmmssss",
        "mmsmmmmsssssssss",
        "msssmsssssssssss",
        "ssssssssssssssdd",
        "ssssdssssssddddd",
        "sddddddddddddddd",
    )
    t = Tile()
    for y, row in enumerate(coat):
        for x, shade in enumerate(row):
            t.pen.point((x, y), (shades[shade], 255))
    t.save("pets_fur")

    face = (
        "sssssmbb",
        "sdddsmbb",
        "sdhdsbll",
        "msdsbbll",
        "bbbbbllh",
        "bmmmmbbh",
        "bbkkkkbl",
        "blkkkkbl",
        "blkkkkbh",
        "blskkslc",
        "bhlhlccw",
        "mlcccwwk",
        "smcccwwk",
        "ssmcckkc",
        "dssmcccc",
        "dddssmmm",
    )
    for y, row in enumerate(face):
        for x, shade in enumerate(row):
            t.pen.point([(x, y), (15 - x, y)], (shades[shade], 255))
    for x in (2, 10):
        t.stroke(255, (x, 6), (x + 1, 6))
        t.stroke(255, (x, 6), (x, 7))
    t.save("pets_pet")


def rock():
    # Wrapped patches of slate, with occasional pits along their lower edge.
    for name, base, seed, count in [("stone", 119, 725, 39), ("void", 39, 422, 78)]:
        t = Tile(base)
        rng = Random(seed)
        for _ in range(count):
            x, y = rng.randrange(16), rng.randrange(16)
            v = base + rng.choice([-15, -8, -5, 6, 10, 14])
            for i in range(rng.randrange(2, 7)):
                t.image.putpixel((x, y), (v, 255))
                x = (x + rng.choice([0, 1, 1])) % 16
                y = (y + rng.choice([-1, 0, 0, 1])) % 16
        t.save(name)
    t = Tile()
    for x, y, w in [(4, 3, 2), (11, 5, 1), (8, 10, 2), (2, 12, 1)]:
        t.plate(174, 61, (x - w, y), (x, y - w), (x + w, y), (x, y + 1))
        t.stroke(243, (x - 1, y), (x, y - 1))
    t.save("ore")


if __name__ == "__main__":
    tools()
    resources()
    equipment()
    companions()
    rock()
