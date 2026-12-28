"""Fields and what grows on them, trodden paths and bales of hay."""
from .brush import *  # noqa: F403

SOILS = {"farmland": ("5b3f29", "6e4e34", "7e5b3e", "8d6848"), "moist_farmland": ("38261a", "462f20", "533928", "604431")}


def tilled(name, colours):
    """Furrows that run through the whole field, with crumbs on their ridges."""
    def draw(p):
        fine, wide = p.noise(8, 4), p.noise(4)
        row = [0.12, 0.5, 0.86, 0.6]  # Across one furrow, from its bottom to its ridge.
        p.fill(lambda x, y: row[x % 4] + 0.16 * fine(x, y) + 0.1 * wide(x, y) + p.spread(0.1), colours)
        for x, y in p.spots(7):
            p.put(x - x % 4 + 2, y, shade(colours[3], 1.12))
    DRAWINGS[name] = draw


for soil_name, soil_colours in SOILS.items():
    tilled(soil_name, soil_colours)


@draws
def path_top(p):
    """Trodden earth with a few flat stones and blades at the edges."""
    p.mottle(("7f6440", "8d7049", "9a7d53", "a78a5f"), large=0.16, small=0.24, grain=0.12)
    for x, y in p.spots(6):
        for i, j, factor in ((0, 0, 1.14), (1, 0, 1.08), (0, 1, 0.98), (1, 1, 0.86)):
            p.tone(x + i, y + j, factor)
    p.settle()


@draws
def path_side(p):
    """Soil under a thin trodden crust. The uppermost row lies above the block."""
    onto(p, "soil")
    crust = Picture("path_top")
    DRAWINGS["path_top"](crust)
    for x in range(SIZE):
        depth = 2 + int(2.2 * p.random())
        for y in range(depth + 1):
            p.put(x, y, crust.pixels[x, y])
        p.tone(x, depth, 0.8)


# Crops. The lowest row stands on the soil, and what is above the plant is left out.

GREENS = ("2f5a1f", "41752a", "589336", "77b045", "9ac85c")
GOLDS = ("8a6420", "b0842c", "d1a640", "e9c662", "f6df92")


def wheat(step_number):
    ripe = step_number / 7
    blades = [mix(green, gold, max(0, ripe - 0.35) / 0.65) for green, gold in zip(GREENS, GOLDS)]
    tall = (2, 4, 6, 8, 10, 11, 12, 13)[step_number]

    def draw(p):
        for i in range(8):
            x, height = 1 + 2 * i, tall + int(round(p.spread(1.4)))
            lean = p.spread(0.6 + 0.12 * step_number)
            path = curve(x, SIZE - 1, max(1, height), lean, 0.45)
            for a, b, t in path:
                p.put(a, b, step(0.12 + 0.5 * t + 0.1 * (i % 2), blades))
            if step_number >= 2 and i % 2:
                a, b, _ = path[len(path) // 2]
                p.put(a + 1, b - 1, blades[2])
            if step_number >= 5:  # The ears, with awns once they are ripe.
                a, b, _ = path[-1]
                for n in range(4 if step_number < 7 else 5):
                    p.put(a, b + n, blades[4 - n // 2])
                    p.put(a + (1 if n % 2 else -1), b + n, blades[3 - n // 3])
                if step_number == 7:
                    p.put(a + 1, b - 1, blades[4])
                    p.put(a - 1, b - 2, blades[3])
    DRAWINGS[f"wheat_{step_number}"] = draw


for number in range(8):
    wheat(number)


def bush(name, number, count, tall, spread_out, leaves, extras):
    """Leaves on stalks that fan out from a few plants. `extras` adds what makes the kind."""
    def draw(p):
        for i in range(count):
            foot = 2 + round(12 * i / max(1, count - 1))
            for side in (-1, 0, 1):
                height = max(1, tall - abs(side) + round(p.spread(1)))
                path = curve(foot, SIZE - 1, height, side * (spread_out + p.spread(0.6)), 0.5 if side == 0 else 0.6)
                for a, b, t in path:
                    p.put(a, b, step(0.15 + 0.6 * t + 0.08 * side, leaves))
                    if t > 0.45 and number > 0:
                        p.put(a + (1 if side >= 0 else -1), b, step(0.35 + 0.5 * t, leaves))
        extras(p, count)
    DRAWINGS[f"{name}_{number}"] = draw


def roots(colours, first_row, wide):
    def draw(p, count):
        for i in range(count):
            foot = 2 + round(12 * i / max(1, count - 1))
            for y in range(first_row, SIZE):
                for x in range(-wide, wide + 1):
                    if abs(x) < wide or y > first_row:
                        p.put(foot + x, y, colours[1 if x == 0 else 0 if x < 0 else 2])
    return draw


def blossoms(p, count):
    for i, (petal, heart) in enumerate((("e9e2f2", "e8c04a"), ("d9cdea", "e8c04a"), ("e9e2f2", "e8c04a"))):
        x, y = 3 + 5 * i, 6 + i % 2
        for a, b in (1, 0), (-1, 0), (0, 1), (0, -1):
            p.put(x + a, y + b, petal)
        p.put(x, y, heart)


NOTHING = lambda p, count: None  # noqa: E731
CARROT_LEAVES, POTATO_LEAVES = ("28571f", "3a7529", "539539", "72b34c", "93cc66"), ("264d22", "35682d", "4a843b", "639c4b", "80b562")
BEET_LEAVES = ("5b1d30", "3a5a26", "4c7a30", "65963f", "84b254")
for number, (count, tall, out) in enumerate(((3, 3, 1), (4, 5, 2), (4, 7, 2.5), (4, 9, 3))):
    bush("carrots", number, count, tall, out, CARROT_LEAVES, roots(("f08a35", "e0701f", "b8541a"), 14, 1) if number == 3 else NOTHING)
for number, (count, tall, out) in enumerate(((3, 3, 1.5), (4, 5, 2.5), (4, 7, 3), (4, 8, 3.5))):
    bush("potatoes", number, count, tall, out, POTATO_LEAVES, NOTHING if number < 2 else blossoms if number == 2 else roots(("d9b26a", "c69c52", "9d7838"), 14, 1))
for number, (count, tall, out) in enumerate(((3, 3, 1), (3, 5, 2), (4, 7, 2.5), (4, 8, 3))):
    bush("beetroots", number, count, tall, out, BEET_LEAVES, roots(("b8324a", "9c2340", "6f162e"), 13, 1) if number == 3 else NOTHING)


STRAW = ("8f6a1c", "b58a28", "d3a83a", "e8c457", "f5dc84")


@draws
def hay_side(p):
    """Stalks packed upright, held by two cords."""
    fine, wide = p.noise(16, 3), p.noise(8, 4)
    p.fill(lambda x, y: 0.5 + 0.42 * fine(x, y) + 0.16 * wide(x, y) + p.spread(0.12), STRAW)
    for y in (3, 11):
        for x in range(SIZE):
            p.put(x, y, "a5532f" if x % 3 else "c06a3e")
            p.put(x, y + 1, "7d3b22" if x % 3 else "9a4c2b")
            p.tone(x, y + 2, 0.82)


@draws
def hay_top(p):
    """The cut ends of the stalks."""
    fine = p.noise(8)
    p.fill(lambda x, y: 0.42 + 0.3 * fine(x, y) + p.spread(0.3), STRAW)
    for x, y in p.spots(26):
        p.put(x, y, "7a5716")
        p.tone(x + 1, y, 1.12)
    for i in range(SIZE):
        for j in (4, 11):
            p.put(j, i, "a5532f" if i % 3 else "c06a3e")
