"""The Nether and the End, with bone and chorus."""
from .brush import *  # noqa: F403


@draws
def lava(p):
    lumps, across, down, fine = p.stones(6), p.noise(4), p.noise(4), p.noise(8)

    def heat(x, y):
        gap = lumps(x + 2.2 * across(x, y), y + 2.2 * down(x, y))[3]
        return grey(max(0.05, 0.1 + 0.95 * min(1, gap / 4.6) + 0.08 * fine(x, y)))
    p.fill(heat)
    p.settle()  # Before the colours: afterwards it would dull the glow.
    p.fill(lambda x, y: p.pixels[x, y][0] / 255, ["9a3411", "c04a17", "de691c", "ec8224", "f59a31", "fdb743", "ffd564"])


@draws
def magma(p):
    plates, light = p.stones(8), p.levels(8, 0.2)
    heat, rough = p.noise(6), p.noise(8)

    def colour(x, y):
        plate, dx, dy, gap = plates(x, y)
        glow = 0.75 + 0.6 * heat(x, y) - gap
        if glow > 0:
            return step(0.1 + 0.8 * glow, ["7c2f17", "b84a18", "e2701f", "f79a30", "ffc04f"])
        return step(light[plate] - 0.06 * (dx + dy) + 0.2 * rough(x, y), ["2e1c1c", "392221", "442927", "51312c"])
    p.fill(colour)


@draws
def nether_rock(p):
    pieces, light, rough = p.stones(15), p.levels(15), p.noise(8)

    def level(x, y):
        piece, dx, dy, gap = pieces(x, y)
        return light[piece] - 0.045 * dx - 0.09 * dy - 0.25 * (gap < 0.7) + 0.12 * rough(x, y) + p.spread(0.06)
    p.fill(level, ["522226", "612a2d", "6f3233", "7d3b3a", "8a4542"])
    p.settle(0.5)


@draws
def quartz_ore(p):
    nether_rock(p)
    big, slab, thin, small, split = [".ab", "abc", ".cd"], ["ab.", ".bc"], ["a", "b", "c"], ["ab", "cd"], [".a", "bc"]
    # None lies on an edge, where a turned neighbour would cut it.
    for x, y, crystal in ((1, 1, big), (8, 2, slab), (13, 4, thin), (5, 6, small), (10, 8, big), (1, 10, split),
                          (6, 12, slab), (13, 12, small)):
        p.stamp(x, y, crystal, {"a": "ece2d8", "b": "ddd0c4", "c": "c4b0a5", "d": "9d847b"})


@draws
def nether_gold_ore(p):
    nether_rock(p)
    lump, slab, bit, crumb = [".ab", "bca", "db."], ["ab.", ".cb"], ["ba", "dc"], ["c", "d"]
    for x, y, grain in ((2, 2, lump), (9, 1, bit), (12, 5, lump), (6, 7, slab), (1, 9, bit), (11, 11, slab), (5, 12, lump), (8, 4, crumb)):
        p.stamp(x, y, grain, {"a": "fdee9a", "b": "f3c748", "c": "d99c26", "d": "a56a1a"})


DEBRIS = ["45332d", "574038", "694f45", "7c6055", "95786a"]


@draws
def ancient_debris(p):
    """Bars of old metal, twisted together until nobody can tell what they were."""
    fine = p.noise(8, 5)
    bars = [0.1, 0.7, 0.55, 0.3, 0.05, 0.75, 0.6, 0.35, 0.05, 0.65, 0.8, 0.5, 0.25, 0.05, 0.7, 0.45]
    p.fill(lambda x, y: bars[round(y + 1.3 * math.sin((x + y // 4 * 5) * math.pi / 8)) % SIZE] + 0.16 * fine(x, y) + p.spread(0.05), DEBRIS)
    for x, y in p.spots(5):
        p.stamp(x, y, ["ab", ".b"], {"a": "b29887", "b": DEBRIS[1]})


@draws
def ancient_debris_top(p):
    """The ends of the bars, rolled up in each other."""
    fine = p.noise(6)

    def level(x, y):
        dx, dy = x - 7.5, y - 7.5
        coil = max(abs(dx), abs(dy)) * 0.75 + math.hypot(dx, dy) * 0.25 + math.atan2(dy, dx) / math.pi
        return 0.42 + 0.34 * math.sin(coil * math.pi * 0.72) + 0.14 * fine(x, y) + p.spread(0.05)
    p.fill(level, DEBRIS)


@draws
def soul_sand(p):
    p.mottle(["3f3025", "49392c", "534133", "5d4a3a", "665242"], 0.1, 0.2, 0.15)
    for x, y in p.places(5):  # Vague hollows, with a lighter rim below.
        wide = 2.2 + p.random()
        for a in range(int(x) - 3, int(x) + 5):
            for b in range(int(y) - 3, int(y) + 5):
                far = math.hypot((a - x) / wide, (b - y) / 1.9)
                p.tone(a, b, 0.74 + 0.26 * far if far < 1 else 1.06 if far < 1.6 and b > int(y) else 1)
    p.settle(0.5)


@draws
def glowstone(p):
    crystals, light = p.stones(16), p.levels(16, 0.4)

    def level(x, y):
        crystal, dx, dy, gap = crystals(x, y)
        return light[crystal] - 0.07 * (dx + dy) - 0.25 * (gap < 0.7) + p.spread(0.05)
    p.fill(level, ["8c5e2e", "b07b39", "cf9f4f", "e6be66", "f5d888", "fff0bd"])
    p.settle(0.5)


CRIMSON = ["5e1418", "701a1d", "832123", "96292a", "a83534"]
WARPED = ["114549", "185759", "1f6a6a", "287e7b", "38938c"]


def nether_turf(colours, light):
    """Fine threads that cover the rock."""
    def draw(p):
        p.mottle(colours[:4], 0.12, 0.3, 0.1)
        for i, (x, y) in enumerate(p.spots(18)):
            p.line(x, y, *DIRECTIONS[i % 4], [mix(colours[4], colours[3], 0.4), colours[3]][:1 + i % 2])
        for x, y in p.spots(3):
            p.put(x, y, light)
        p.settle()
    return draw


def nether_turf_side(colours):
    def draw(p):
        threads = p.noise(8)

        def colour(x, y, tip):
            level = 0.6 + 0.35 * threads(x, y) + p.spread(0.12) - 0.05 * y
            return shade(step(level, colours), 0.86 if tip else 1)
        fringe(p, colour, [4, 3, 5, 6, 4, 3, 4, 7, 5, 3, 4, 5, 3, 4, 6, 5], "nether_rock")
    return draw


def warts(colours, count=13):
    """Swollen knobs, crowded together."""
    def draw(p):
        knobs, light = p.stones(count), p.levels(count, 0.4, 0.65)

        def level(x, y):
            knob, dx, dy, gap = knobs(x, y)
            return light[knob] - 0.12 * (dx + dy) - 0.06 * math.hypot(dx, dy) - 0.3 * (gap < 0.7) + p.spread(0.07)
        p.fill(level, colours)
        p.settle(0.4)
    return draw


DRAWINGS.update(
    crimson_turf_top=nether_turf(CRIMSON, "b53f39"),
    warped_turf_top=nether_turf(WARPED, "46a497"),
    crimson_turf_side=nether_turf_side(CRIMSON),
    warped_turf_side=nether_turf_side(WARPED),
    crimson_cap=warts(["520c10", "680f13", "7d1417", "911c1d", "a32a28"]),
    warped_cap=warts(["0f4a4e", "145b5e", "1a6e6f", "23817f", "33938d"]),
)


@draws
def fungus_light(p):
    """Glowing flesh, brightest in the middle of every cell."""
    cells, fine = p.stones(9), p.noise(8)

    def level(x, y):
        _, dx, dy, gap = cells(x, y)
        return 0.18 + 0.24 * min(gap, 3) - 0.03 * (dx + dy) + 0.1 * fine(x, y) + p.spread(0.05)
    p.fill(level, ["c4652a", "de8238", "ee9d4b", "f9b965", "ffd388", "ffe9b8"])
    p.settle(0.4)


@draws
def soul_soil(p):
    p.mottle(["45362b", "4f3f32", "594839", "635141"], 0.16, 0.26, 0.12)
    cracks(p, 0.82, 1.05, (2, 3, 1, 0.5, 5), (10, 1, 0.4, 1, 5), (5, 10, 1, -0.4, 5), (13, 9, 0.6, 1, 5))
    p.settle(0.6)


BONES = ["bdb596", "cdc6a8", "d9d3b8", "e4dfc8", "eeead8"]


@draws
def bone_side(p):
    """Long fibres, and a swelling where one bone meets the next."""
    fibres, fine = p.noise(8, 2), p.noise(16, 6)
    joint = {0: 0.12, 1: 0.12, 2: -0.3, 13: -0.3, 14: 0.12, 15: 0.12}
    p.fill(lambda x, y: 0.6 + joint.get(y, 0) + 0.3 * fibres(x, y) + 0.15 * fine(x, y) + p.spread(0.05), BONES)
    for x, y, length in (3, 5, 4), (8, 8, 3), (13, 4, 5), (6, 9, 3), (11, 9, 2):
        p.line(x, y, 0, 1, [BONES[0]] * length)


@draws
def bone_top(p):
    fine = p.noise(8)

    def level(x, y):
        far = (abs(x - 7.5) ** 3 + abs(y - 7.5) ** 3) ** (1 / 3)
        ring = 0.05 if far < 2.4 else 0.35 if far < 3.4 or far > 7.2 else 0.72 if far % 2.6 < 1.7 else 0.5
        return ring + 0.15 * fine(x, y) + p.spread(0.05)
    p.fill(level, ["a89f80"] + BONES[1:])


CHORUS = ["513552", "614264", "705074", "7f5f83", "8f7093"]


@draws
def chorus_plant(p):
    """Tough purple skin with small pores."""
    p.mottle(CHORUS[1:4], 0.12, 0.3, 0.12)
    for i, (x, y) in enumerate(p.spots(11)):
        p.put(x, y, CHORUS[0])
        p.put(x, y + 1, CHORUS[4])
        if i % 3 == 0:
            p.put(x + 1, y, CHORUS[0])
    p.settle(0.5)


@draws
def chorus_flower(p):
    """A pale bud in a purple rim."""
    fine = p.noise(8)

    def colour(x, y):
        across, down = abs(x - 7.5), abs(y - 7.5)
        far = (across ** 3 + down ** 3) ** (1 / 3)
        petal = abs(math.sin(2 * math.atan2(y - 7.5, x - 7.5)))  # From the middle to the corners.
        if max(across, down) > 6 or far > 6.6:
            return step(0.45 - 0.05 * (max(across, down) > 7) + 0.3 * fine(x, y) + p.spread(0.1), CHORUS)
        return step(0.95 - 0.09 * far + 0.25 * (petal < 0.35) - 0.3 * (far < 1.6) + 0.12 * fine(x, y),
                    ["a184ad", "b79cc0", "cdb6d2", "e0cfe2", "f0e5f0"])
    p.fill(colour)


@draws
def end_stone(p):
    p.mottle(["d2d49c", "d9dba4", "e0e1ac", "e7e7b5"], 0.2, 0.25, 0.12)
    for i, (x, y) in enumerate(p.spots(16)):
        wide, high = ((2, 1), (1, 1), (2, 2), (3, 1))[i % 4]
        for a in range(wide):
            for b in range(high):
                p.put(x + a, y + b, "c6c790" if b else "babb85")
            p.tone(x + a, y + high, 1.04)
