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
            "liquidxp",
            "mining_crack",
        ):
            name = "prisontest_" + name
        self.image.convert("RGBA").save(ROOT / (name + ".png"))


def tools():
    tool = Image.new("RGBA", (16, 16))
    pen = ImageDraw.Draw(tool)
    # Alternating grain and darker grip wraps follow the diagonal shaft.
    pen.line((1, 15, 11, 5), "#472619")
    pen.line((0, 14, 10, 4), "#a66638")
    pen.line((1, 14, 10, 5), "#814222")
    pen.line((5, 9, 8, 6), "#d18b4b")
    for x in (1, 4):
        pen.line((x - 1, 15 - x, x, 16 - x), "#64321d")
        pen.line((x, 15 - x, x + 1, 16 - x), "#391f1b")

    # Mirror one forged tip across the handle. Neutral steel accepts the tier dye.
    tip = (
        (4, 1, [236, 236, 236, 236, 83]),
        (3, 2, [243, 243, 243, 155, 155, 155, 83]),
        (2, 3, [115, 100, 100, 100, 72, 72, 205, 155]),
        (1, 4, [115, 42]),
        (7, 4, [42, 45]),
        (9, 5, [45]),
    )
    for left, y, row in tip:
        for x, level in enumerate(row, left):
            pen.point([(x, y), (15 - y, 15 - x)], (level,) * 3)

    # Brass socket with a recessed rivet.
    pen.line((11, 3, 12, 4), "#ad7144")
    pen.line((10, 3, 12, 5), "#653c23")
    pen.line((9, 4, 11, 6), "#eaa443")
    pen.line((8, 5, 10, 7), "#a15a22")
    pen.line((7, 6, 9, 8), "#44271d")
    pen.point((10, 4), "#965423")
    pen.point((11, 5), "#5b3921")
    pen.point((8, 5), "#ffd889")
    pen.point((9, 4), "#fff4c4")
    pen.point((10, 5), "#fff1ac")
    tool.save(ROOT / "prisontest_pickaxe.png")

    t = Tile()
    t.plate(126, 63, (1, 10), (5, 6), (10, 6), (14, 9), (9, 8), (6, 8))
    t.box(111, 59, 7, 5, 2, 5)
    t.save("pick_part_head")

    t = Tile()
    t.box(123, 56, 7, 2, 3, 12)
    t.box(84, 40, 6, 12, 5, 2)
    t.stroke(197, (7, 2), (9, 2))
    for y in (4, 8, 10):
        t.stroke(76, (7, y + 1), (9, y))
    t.save("pick_part_rod")

    t = Tile()
    for x, v in ((0, 114), (4, 174)):
        t.plate(v, 50, (2 + x, 6), (5 + x, 4), (9 + x, 8), (6 + x, 11))
        t.inset(46, (4 + x, 6), (5 + x, 6), (7 + x, 8), (6 + x, 9))
    t.stroke(213, (6, 6), (9, 9))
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

    t = Tile()
    t.plate(
        121,
        52,
        (5, 2),
        (8, 2),
        (10, 5),
        (10, 7),
        (13, 10),
        (11, 13),
        (4, 13),
        (2, 10),
        (5, 7),
    )
    t.box(179, 44, 5, 3, 5, 2)
    t.plate(92, 46, (4, 9), (11, 9), (11, 11), (10, 12), (5, 12))
    t.stroke(239, (4, 9), (6, 7))
    t.save("liquidxp")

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

    t = Tile()
    t.plate(158, 47, (2, 9), (9, 3), (12, 3), (13, 7), (6, 13))
    t.box(56, 10, 10, 5, 2, 2)
    t.stroke(88, (5, 9), (7, 7))
    t.stroke(112, (6, 10), (8, 8))
    t.save("rename_token")

    t = Tile()
    t.plate(206, 44, (4, 3), (13, 3), (10, 12), (2, 12))
    t.stroke(151, (1, 12), (10, 12), (11, 11))
    t.stroke(233, (2, 11), (9, 11))
    t.stroke(139, (6, 6), (10, 6))
    t.stroke(157, (5, 8), (8, 8))
    t.save("paper")

    t = Tile()
    t.plate(85, 35, (2, 6), (9, 2), (14, 7), (14, 9), (7, 14), (2, 9))
    t.stroke(205, (7, 12), (13, 8))
    t.plate(107, 48, (2, 6), (9, 2), (14, 6), (7, 11))
    t.stroke(54, (4, 5), (9, 9))
    t.stroke(214, (8, 5), (8, 7))
    t.stroke(231, (7, 6), (9, 6))
    t.save("enchant_book")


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

    t = Tile(82)
    for x, y in ((1, 3), (6, 1), (12, 5), (4, 8), (10, 10), (2, 13), (13, 14)):
        t.stroke(97, (x, y), (x + 1, y + 1), (x + 2, y))
        t.stroke(68, (x, y + 1), (x + 1, y + 2))
    t.save("pets_fur")
    for x in (1, 10):
        t.plate(136, 44, (x, 0), (x + 4, 0), (x + 3, 3), (x + 1, 3))
        t.box(43, 18, x, 5, 5, 5)
        t.box(23, 5, x + 1, 6, 3, 3)
        t.stroke(221, (x + 1, 6), (x + 2, 6))
    t.plate(170, 49, (5, 9), (10, 9), (12, 12), (10, 14), (5, 14), (3, 12))
    t.box(39, 20, 6, 10, 4, 2)
    t.stroke(87, (7, 12), (8, 12))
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
