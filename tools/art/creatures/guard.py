"""The city guard: a bud of pale stone with veins of purpur. Inside of its petals sits a light that sees."""
from .brush import *  # noqa: F403

STONE = ["b9ad83", "cbbf94", "d9cfa4", "e6ddb5"]
VEIN, DEEP = "8d5f93", "5d3a66"
INSIDE = ["4b2257", "63306f", "7c3f88", "985aa3"]


def shines(side):
    for x in range(side.wide):
        for y in range(side.high):
            if side.box.sheet.getpixel((side.left + x, side.top + y))[3]:
                side.put(x, y, side.get(x, y), GLOWS)


def rim(side):
    for x in range(side.wide):
        side.put(x, 0, VEIN)
        side.put(x, side.high - 1, DEEP)


@draws("guard_foot")
def guard_foot(b):
    b.fill(["6f4a77", "80568a", "91649b"], 2.4)
    for side in b.around:
        for x in range(0, side.wide, 4):
            side.tone(x, 0, 0.7)
            side.tone(x, 1, 0.7)
    b.fades(0.7, 1)


@draws("guard_wall")
def guard_wall(b):
    b.fill(STONE, 2.6, 1, 0.3)
    b.fill(INSIDE, 2.2, 1.4, 0.2, [b.back])
    rim(b.front)
    # A stem with two leaves is carved into it, and purpur fills the lines.
    b.front.rows("""
        ............
        ..v......v..
        ..vv.vv.vv..
        ...vvvvvv...
        .....vv.....
        .d...vv...d.
        .dd..vv..dd.
        ............""", {"v": VEIN, "d": "a89a70"})
    for side in (b.left, b.right):
        for y in range(side.high):
            side.put(1 if side is b.left else 0, y, VEIN)
    for x in range(b.back.wide):  # Lighter towards the light within.
        for y in range(3):
            b.back.tone(x, y, 1.35 - 0.12 * y)


@draws("guard_flap")
def guard_flap(b):
    """A petal that ends in a point. What is beside it is cut away."""
    b.fill(STONE, 2.6, 1, 0.3)
    b.fill(INSIDE, 2.2, 1.4, 0.2, [b.back])
    for side in (b.top, b.right, b.left):
        for x in range(side.wide):
            for y in range(side.high):
                side.cut(x, y)
    for side in (b.front, b.back):
        middle = (side.wide - 1) / 2
        for y in range(side.high):
            half = (y + 1.2) / (side.high + 0.2) * side.wide / 2
            for x in range(side.wide):
                off = abs(x - middle)
                if off > half:
                    side.cut(x, y)
                elif side is b.front and off > half - 1.2:
                    side.put(x, y, VEIN)
                elif side is b.front and off < 0.6 and y > 2:
                    side.put(x, y, shade(VEIN, 1.15))
                elif side is b.back and y < 4:
                    side.tone(x, y, 1.4 - 0.08 * y)


@draws("guard_stem")
def guard_stem(b):
    b.fill(["2f8f7f", "3fae98", "63cdb2"], 1.6)
    for side in b.all:
        shines(side)


@draws("guard_core")
def guard_core(b):
    b.fill(["1f7f7b", "2fa39a", "4cc9b4", "7fe6cc"], 1.8, 1, 0.2)
    for side in b.all:
        shines(side)
    # It looks out of one side.
    b.front.rows(".wwww. wkkkkw wkppkw wkppkw wkkkkw .wwww.", {"w": "*d9fff0", "k": "14343c", "p": "*ff9be8"})


@draws("spark_core")
def spark_core(b):
    b.fill(["e9a6f2", "f7ccfb", "ffffff"], 1.2, 1, 0.2)
    for side in b.all:
        shines(side)


@draws("spark_ray")
def spark_ray(b):
    b.fill(["c65fd6", "e08cec"], 1.5, 1, 0.3)
    for side in (b.front, b.back, b.top, b.bottom):
        for y in range(side.high):
            for x in range(3, side.wide - 3):
                side.put(x, y, "fbe3ff")
    for side in b.all:
        shines(side)
