"""Wool, carpets and beds, powder and concrete, in sixteen colours."""
from .brush import *  # noqa: F403

WOOLS = {
    "white": "f1eee6", "orange": "e57f2a", "magenta": "b84cb0", "light_blue": "62b1dc", "yellow": "efc53a", "lime": "7dbf30",
    "pink": "ea9bb0", "grey": "565c61", "light_grey": "a5a59e", "cyan": "208f97", "purple": "7a3dab", "blue": "3c48a6",
    "brown": "7b5131", "green": "5b7b25", "red": "a8322c", "black": "2b2b31"}
STITCH = ["#+.+", "-#+#", "#-#.", ".#-#"]  # One loop of the yarn, in the shape of a V.
STITCH_TONES = {"#": 1.03, "+": 1.09, "-": 0.95, ".": 0.86}


def knitted(name, base):
    def draw(p):
        soft, fine = p.noise(4), p.noise(8)
        p.fill(lambda x, y: shade(base, STITCH_TONES[STITCH[y % 4][x % 4]] * (1 + 0.035 * soft(x, y) + 0.03 * fine(x, y) + p.spread(0.025))))
    draw.__name__ = name
    return draw


def quilt(p, x, y, base):
    """A blanket sewn to its lining in squares that stand on their points."""
    seam = (x + y) % 8 == 7 or (x - y) % 8 == 0
    lit = 0.05 * (((x + y) % 8 < 4) + ((x - y) % 8 > 4) - 1)
    return shade(base, (0.84 if seam else 1.02) + (0 if seam else lit) + p.spread(0.02))


def bed_foot(base):
    def draw(p):
        p.fill(lambda x, y: quilt(p, x, y, base))
        for y in range(SIZE):
            for x, tone in (0, 0.84), (15, 0.84), (1, 1.06), (14, 1.06):
                p.tone(x, y, tone)
        for x in range(SIZE):
            p.tone(x, 15, 0.82)
            p.tone(x, 14, 1.05)
    return draw


def bed_head(base):
    """The upper edge is the end of the bed: a pillow, and the blanket turned down below it."""
    def draw(p):
        linen = ["d8d2c4", "e4dfd3", "eeeae0", "f6f3ec"]
        p.fill(lambda x, y: step(0.45 + p.spread(0.12), linen))
        for y in range(1, 9):  # The pillow, with a dent where the head was.
            for x in range(1, 15):
                off = math.hypot((x - 7.5) / 5, (y - 4.6) / 2.6)
                level = 0.9 if y < 3 else 0.72
                level -= 0.42 * max(0, 1 - off) if off < 1 else 0
                p.put(x, y, step(level + p.spread(0.08), linen))
        for x in range(1, 15):
            p.put(x, 9, shade("b9b1a0", 1 + p.spread(0.03)))
        for x in (0, 15):
            for y in range(SIZE):
                p.put(x, y, shade("c4bcab", 1 + p.spread(0.03)))
        for x in range(1, 15):
            p.put(x, 0, shade("cfc8b8", 1 + p.spread(0.03)))
        for y in range(10, SIZE):
            for x in range(SIZE):
                fold = y < 13
                colour = mix(base, "ffffff", 0.34) if fold else quilt(p, x, y, base)
                p.put(x, y, shade(colour, (1.05 if y == 10 else 0.8 if y == 13 else 1) * (0.86 if x in (0, 15) else 1) + p.spread(0.02)))
    return draw


def bed_side(base):
    """What shows of it lies between the seventh row and the thirteenth."""
    def draw(p):
        onto(p, "spruce_planks")
        for x in range(SIZE):
            for y in range(0, 10):
                p.put(x, y, shade(base, (1.05 if y <= 7 else 0.95 if y == 8 else 0.8) * (0.93 if x % 4 == 3 else 1) + p.spread(0.025)))
            p.tone(x, 10, 1.16)
            p.tone(x, 12, 0.74)
    return draw


for colour_name, base_colour in WOOLS.items():
    DRAWINGS[f"{colour_name}_wool"] = knitted(f"{colour_name}_wool", base_colour)
    DRAWINGS[f"{colour_name}_bed_foot"] = bed_foot(base_colour)
    DRAWINGS[f"{colour_name}_bed_head"] = bed_head(base_colour)
    DRAWINGS[f"{colour_name}_bed_side"] = bed_side(base_colour)


@draws
def bed_legs(p):
    onto(p, "spruce_planks")
    for x in range(SIZE):
        for y in range(SIZE):
            p.tone(x, y, 0.86)


def powder(base):
    """Fine grains with a few lumps."""
    def draw(p):
        soft, fine = p.noise(4), p.noise(8)
        p.fill(lambda x, y: shade(mix(base, "ffffff", 0.09), 1 + 0.045 * soft(x, y) + 0.05 * fine(x, y) + p.spread(0.075)))
        for x, y in p.spots(9):
            p.tone(x, y, 1.1)
            p.tone(x, y + 1, 0.9)
    return draw


def concrete(base):
    """As smooth as anything gets, with hardly a grain."""
    return lambda p: p.mottle(shades(base, 0.975, 0.99, 1.0, 1.015), 0.25, 0.2, 0.08)


DYES = {
    "white": "d3d7d8", "orange": "df6a12", "magenta": "a8369d", "light_blue": "2f8bc6", "yellow": "eeb01e", "lime": "62a51d",
    "pink": "d46b90", "grey": "3c4043", "light_grey": "7f8078", "cyan": "1b7886", "purple": "66269c", "blue": "323690",
    "brown": "633e23", "green": "4a5c26", "red": "8f2724", "black": "101216"}
for colour_name, base_colour in DYES.items():
    DRAWINGS[f"{colour_name}_powder"] = powder(base_colour)
    DRAWINGS[f"{colour_name}_concrete"] = concrete(base_colour)


# Coloured rims and facets keep the centre clear with the cutout renderer.
def stained(base, rim):
    def draw(p):
        high = mix(base, "ffffff", 0.45)
        low = shade(base, 0.69)
        if rim:
            p.fill(lambda x, y: high if x % 2 else base)
            return
        for i in range(SIZE):
            for x, y in ((i, 0), (0, i), (i, 15), (15, i)):
                p.put(x, y, low if x == 15 or y == 15 else base)
        for i in range(1, 15):
            for x, y in ((1, i), (i, 1), (14, i), (i, 14)):
                if i < 4 or i > 11 or i % 3 == 0:
                    p.put(x, y, high if x == 1 or y == 1 else base)
        for x, y, n in [(3, 6, 4), (3, 9, 6), (10, 12, 3)]:
            p.line(x, y, 1, -1, [base, high] + [base] * (n - 2))
    return draw


for name, colour in WOOLS.items():
    DRAWINGS[name + "_glass"] = stained(colour, False)
    DRAWINGS[name + "_rim"] = stained(colour, True)
