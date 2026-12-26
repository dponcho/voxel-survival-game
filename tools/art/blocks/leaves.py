"""Leaves of trees and azaleas."""
from .brush import *  # noqa: F403


def leaves(shapes, colours, under, over, ground, shadow):
    """Leaves in two layers, each with a shadow on what lies below. Leaves are solid
    cubes, so the gaps between them are painted dark instead of left open."""
    def draw(p):
        p.fill(lambda x, y: ground + p.spread(0.12), colours)
        for count, low, high in (under, 0.35, 0.6), (over, 0.6, 0.85):
            for x, y in p.spots(count):
                shape, light = p.pick(shapes).split("/"), low + (high - low) * p.random()
                turn = p.pick((-1, 1))
                leaf = {((x + turn * i) % SIZE, (y + j) % SIZE): mark
                        for j, row in enumerate(shape) for i, mark in enumerate(row) if mark != "."}
                for i, j in leaf:
                    below = i, (j + 1) % SIZE
                    p.pixels[below] = mix(p.pixels[below], colours[0], shadow)
                for (i, j), mark in leaf.items():
                    p.put(i, j, step(light + {"+": 0.2, "o": 0, "-": -0.2}[mark] + p.spread(0.05), colours))
    return draw


# Shapes: + is the lit side of a leaf, - the dark one.
DRAWINGS.update(
    oak_leaves=leaves(["+o./oo-/.-.", ".+o/oo-/.-.", "+o/o-"], greys(0.65, 0.80, 0.90, 0.96, 1, 1), 16, 22, 0.25, 0.55),
    jungle_leaves=leaves(["..++./.+oo+/+oo-./o--..", "...++/.++oo/+oo-./.--.."],
                         greys(0.55, 0.75, 0.87, 0.94, 0.98, 1), 9, 13, 0.3, 0.65),
    acacia_leaves=leaves(["+o", "+/o", "+./.o", ".+/o."], greys(0.70, 0.79, 0.86, 0.92, 0.98), 30, 42, 0.35, 0.35),
    dark_oak_leaves=leaves([".++./+ooo/ooo-/.--.", ".++./++oo/ooo-/---."],
                           greys(0.70, 0.83, 0.90, 0.94, 0.97), 8, 12, 0.2, 0.65),
    mangrove_leaves=leaves(["+o/oo/.-", "+oo/.o-", ".+/oo/o-"],
                           greys(0.62, 0.76, 0.86, 0.93, 0.98, 1), 14, 20, 0.25, 0.55),
    azalea_leaves=leaves(["+o./.o-", ".+/oo/-.", "+o"],
                         ["4d6126", "5d742e", "6d8636", "7f993f", "93ad4c"], 18, 26, 0.3, 0.45),
    birch_leaves=leaves(["+./oo", "+o/.-", ".+/oo"],
                        ["668f44", "78a34f", "87b25b", "97c069", "a8cf7a"], 22, 30, 0.3, 0.5),
    spruce_leaves=leaves(["+../.o./..-", "+/o/-", "+o-", "..-/.o./+.."],
                         ["274339", "2c4d41", "335749", "3a6151", "456e5c"], 24, 34, 0.2, 0.3),
)


BLOSSOM = {"w": "f4c3ec", "P": "d987d6", "p": "b862bb", "d": "8e4696"}


@draws
def flowering_leaves(p):
    DRAWINGS["azalea_leaves"](p)
    big, small = [".P.", "PwP", "pPd"], ["wP", "pd"]
    for i, (x, y) in enumerate(p.spots(7)):
        p.stamp(x, y, small if i % 3 == 2 else big, BLOSSOM)


def leafy(p, source, inside):
    """The part of a picture of leaves that lies within a shape."""
    whole = Picture(source)
    DRAWINGS[source](whole)
    p.pixels.update({(x, y): colour for (x, y), colour in whole.pixels.items() if inside(x, y)})


def azalea_crown(source):
    def draw(p):
        edge = p.noise(8)
        leafy(p, source, lambda x, y: max(abs(x - 7.5), abs(y - 7.5)) + 1.6 * edge(x, y) < 7.8 and p.random() < 0.95)
    return draw


def azalea_trunk(source):
    def draw(p):
        tips = [p.pick((8, 9, 9, 10, 11)) - (abs(x - 7.5) > 7) - 2 * (x % 5 == 3) for x in range(SIZE)]
        leafy(p, source, lambda x, y: y < tips[x] and (y < 6 or p.random() < 0.85))
        for y in range(9, SIZE):
            p.put(7, y, "7d6249")
            p.put(8, y, "5c4734")
        p.line(6, 11, -1, -1, ["7d6249", "6b533d"])
        p.line(9, 12, 1, -1, ["5c4734", "5c4734", "6b533d"])
    return draw


DRAWINGS.update(
    azalea_top=azalea_crown("azalea_leaves"),
    flowering_azalea_top=azalea_crown("flowering_leaves"),
    azalea_side=azalea_trunk("azalea_leaves"),
    flowering_azalea_side=azalea_trunk("flowering_leaves"),
)
