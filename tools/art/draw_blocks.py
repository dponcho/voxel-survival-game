"""Draws the pictures of all blocks into game/art/blocks.png.

The pictures and their order come from native/sandbox_world/core/blocks.h. To add
one, name it there and draw it here: write a function with its name and mark it
with @draws, add a line to one of the lists that share a function, or add a map of
letters to the flowers.

All of it is original work, drawn from what the materials look like.
Run it with: python3 tools/art/draw_blocks.py
"""
import math
import random
import sys

from PIL import Image

import lists

ROOT = lists.ROOT
SHEET = ROOT / "game/art/blocks.png"
SIZE = 16
PER_ROW = 16
# A cube's alpha says who colours the pixel: the picture alone, or the picture times
# the biome's colour. A plant's alpha says whether there is anything at all.
OWN, BIOME, DRAWN = 128, 255, 255
# The shapes with gaps in their pictures. A lily pad is a cover, while snow and moss
# count as the blocks they are first. Bamboo is a solid post with leaves around it.
PLANTS = {"PLANT", "WATER_PLANT", "TALL_PLANT", "VINE", "COVER", "LATTICE", "SPIKE", "HANGING", "PAD", "TORCH"}
LOOSE_LEAVES = {"bamboo_leaves"}
DRAWINGS = {}


def draws(draw):
    DRAWINGS[draw.__name__] = draw
    return draw


def draws_tall(draw):
    """For plants of two blocks. They are drawn in one go, so that the halves meet."""
    def half(first):
        def cut(p):
            whole = Picture(draw.__name__, 2 * SIZE, wraps=False)
            draw(whole)
            p.pixels = {(x, y - first): c for (x, y), c in whole.pixels.items() if 0 <= y - first < SIZE}
        return cut
    DRAWINGS[draw.__name__ + "_top"], DRAWINGS[draw.__name__ + "_bottom"] = half(0), half(SIZE)
    return draw


# Colours are (red, green, blue, alpha). A drawing may also write its own as "rrggbb".

def paint(colour):
    return tuple(bytes.fromhex(colour)) + (OWN,) if isinstance(colour, str) else colour


def grey(level):
    """For the biome to colour."""
    return (255 * level,) * 3 + (BIOME,)


def greys(*levels):
    return [grey(level) for level in levels]


def shade(colour, factor):
    *parts, alpha = paint(colour)
    return tuple(part * factor for part in parts) + (alpha,)


def shades(colour, *factors):
    return [shade(colour, factor) for factor in factors]


def mix(a, b, share):
    a, b = paint(a), paint(b)
    return tuple(m + (n - m) * share for m, n in zip(a, b[:3])) + (a[3],)


def step(level, colours):
    """One of the colours, from the first at level 0 to the last at 1. A few fixed
    tones keep the pixels crisp where a smooth scale would look out of focus."""
    return paint(colours[int(min(max(level, 0), 0.9999) * len(colours))])


def way(to, start):
    """The way from one place in a tile to another, across the edge if that is shorter."""
    return (to[0] - start[0] + 8) % SIZE - 8, (to[1] - start[1] + 8) % SIZE - 8


class Picture:
    """A tile while it is drawn. Rows count downwards.

    What leaves a tile that wraps comes back in at the opposite edge, so it repeats
    without a seam. The name is the seed, so a new tile never changes the others.
    """
    def __init__(self, name, height=SIZE, wraps=True):
        self.random = random.Random(name).random  # The only call that every Python version promises to keep.
        self.height, self.wraps = height, wraps
        self.pixels = {}

    def spread(self, most):
        return most * (2 * self.random() - 1)

    def pick(self, choices):
        return choices[int(self.random() * len(choices))]

    def put(self, x, y, colour):
        if self.wraps:
            x, y = x % SIZE, y % self.height
        if 0 <= x < SIZE and 0 <= y < self.height:
            self.pixels[x, y] = paint(colour)

    def tone(self, x, y, factor):
        at = (x % SIZE, y % self.height)
        self.pixels[at] = shade(self.pixels[at], factor)

    def fill(self, value, colours=None):
        """Every pixel gets its colour from `value`, or its level among the colours."""
        for y in range(self.height):
            for x in range(SIZE):
                self.pixels[x, y] = step(value(x, y), colours) if colours else paint(value(x, y))

    def line(self, x, y, dx, dy, colours):
        """One pixel for each colour, starting at x and y."""
        for i, colour in enumerate(colours):
            self.put(math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5), colour)

    def stamp(self, x, y, rows, colours):
        for j, row in enumerate(rows):
            for i, letter in enumerate(row):
                if letter != ".":
                    self.put(x + i, y + j, colours[letter])

    def places(self, count):
        """Places that keep their distance from each other: of twelve, the one with most room."""
        found = []
        for _ in range(count):
            choices = [(SIZE * self.random(), SIZE * self.random()) for _ in range(12)]
            room = lambda place: min((math.hypot(*way(place, other)) for other in found), default=0)
            found.append(max(choices, key=room))
        return found

    def spots(self, count):
        return [(int(x), int(y)) for x, y in self.places(count)]

    def noise(self, across, down=None):
        """Soft blotches from -1 to 1, this many of them across and down."""
        down = down or across
        knots = [[self.spread(1) for _ in range(across)] for _ in range(down)]

        def at(x, y):
            u, v = x * across / SIZE, y * down / SIZE
            i, j = math.floor(u), math.floor(v)
            s, t = ((3 - 2 * f) * f * f for f in (u - i, v - j))
            above, below = (knots[k % down][i % across] * (1 - s) + knots[k % down][(i + 1) % across] * s
                            for k in (j, j + 1))
            return above * (1 - t) + below * t
        return at

    def mottle(self, colours, large=0.12, small=0.3, grain=0.15):
        """The plain look of most materials: blotches of a few close tones."""
        wide, fine = self.noise(4), self.noise(8)
        self.fill(lambda x, y: 0.5 + large * wide(x, y) + small * fine(x, y) + self.spread(grain), colours)

    def stones(self, count):
        """Breaks the tile into stones. A pixel gets the number of its stone, its place
        from that stone's middle, and how far it is from the next stone."""
        middles = self.places(count)

        def at(x, y):
            offsets = [way((x, y), middle) for middle in middles]
            nearest, second = sorted(range(count), key=lambda n: math.hypot(*offsets[n]))[:2]
            dx, dy = offsets[nearest]
            return nearest, dx, dy, math.hypot(*offsets[second]) - math.hypot(dx, dy)
        return at

    def levels(self, count, low=0.25, high=0.75):
        return [low + (high - low) * self.random() for _ in range(count)]

    def settle(self, share=0.7):
        """Evens out patches, rows and columns that are brighter or darker than the
        rest: on wide ground and walls they would show as a grid."""
        near = range(-2, 3)
        for group in (lambda x, y: [(x + i, y + j) for i in near for j in near],
                      lambda x, y: [(i, y) for i in range(SIZE)], lambda x, y: [(x, j) for j in range(SIZE)]):
            light = {at: sum(colour[:3]) for at, colour in self.pixels.items()}
            middle = sum(light.values()) / len(light)
            for x, y in light:
                around = [light[a % SIZE, b % SIZE] for a, b in group(x, y)]
                self.tone(x, y, (middle * len(around) / sum(around)) ** share)


# Soil, and what lies or grows on it. The game turns most pictures of the ground, of
# rock and of leaves at random, so they must look right whichever way is up.

DIRECTIONS = [(1, 0), (0, 1), (1, 1), (1, -1)]
SOIL = ["7f5a3b", "8a6242", "956b49", "9e7451", "a87d5a"]
SNOW = ["e0eaf4", "eaf1f8", "f2f7fb", "f9fcfe"]
LITTER = ["5a3c22", "674727", "754f2c", "83592f"]
MYCELIUM = ["655b69", "6f6573", "796f7d", "847a87"]


@draws
def soil(p):
    p.mottle(SOIL, 0.06, 0.3, 0.14)
    for x, y in p.spots(12):
        p.tone(x, y, 1.07)
        p.tone(x, y + 1, 0.9)
    p.settle()


@draws
def coarse_soil(p):
    p.mottle(["77563c", "816046", "8c6a4e", "977658"])
    for i, (x, y) in enumerate(p.spots(16)):
        pebble, wide, high = ["958674", "8a7866", "9c8d79", "7d6b5b"][i % 4], 2 + (i % 5 == 0), 1 + (i % 3 == 0)
        for a in range(wide):
            for b in range(high):
                p.put(x + a, y + b, shade(pebble, 1.03 - 0.05 * a - 0.12 * b))
            p.tone(x + a, y + high, 0.85)
    p.settle()


@draws
def turf_top(p):
    patches = p.noise(4)
    p.fill(lambda x, y: grey(0.9 + 0.03 * patches(x, y) + p.spread(0.03)))
    for i, (x, y) in enumerate(p.spots(49)):
        dx, dy = DIRECTIONS[i % 4]
        for k in (0, 1):
            p.tone(x + k * dx, y + k * dy, (1.07, 0.92, 1.05)[i % 3])


@draws
def podzol_top(p):
    p.mottle(LITTER[:3], 0.2, 0.2)
    for i, (x, y) in enumerate(p.spots(49)):
        p.line(x, y, *p.pick(DIRECTIONS), [["8b5f35", "7b532e", "93693f", "573b20", "7b532e"][i % 5]] * (2 + i % 2))
    p.settle()


@draws
def mycelium_top(p):
    p.mottle(MYCELIUM, 0.2, 0.25, 0.12)
    for x, y in p.spots(9):
        p.line(x, y, *p.pick(DIRECTIONS), ["887e8b", "8f8592", "887e8b"])
    for x, y in p.spots(9):
        p.put(x, y, "978d99")
        p.tone(x, y + 1, 0.9)
    p.settle()


def fringe(p, colour, depths, ground="soil"):
    """Hangs over the ground from the block's upper edge, this deep in each column."""
    below = Picture(ground)
    DRAWINGS[ground](below)
    p.pixels.update(below.pixels)
    for x, depth in enumerate(depths):
        for y in range(depth):
            p.put(x, y, colour(x, y, y == depth - 1))
        p.tone(x, depth, 0.8)


@draws
def turf_side(p):
    blades = [p.pick((0.86, 0.91, 0.95, 0.99)) for _ in range(SIZE)]
    fringe(p, lambda x, y, tip: grey((0.93 if y < 2 else blades[x]) - 0.1 * tip + p.spread(0.03)),
           [3, 5, 4, 3, 6, 4, 4, 3, 5, 3, 4, 6, 3, 5, 4, 3])


@draws
def powder_snow(p):
    """Loose flakes with small shadows between them, a little bluer than firm snow."""
    p.mottle(["e9f1f9", "f1f6fb", "f7fafd", "fcfdff"], 0.10, 0.22, 0.16)
    for x, y in p.places(13):
        x, y = int(x), int(y)
        p.put(x, y, "cfdeed")
        p.put(x + 1, y + (1 if p.random() < 0.5 else 0), "d9e5f1")
        p.put(x, y - 1, "ffffff")


@draws
def snowy_turf_side(p):
    drift = p.noise(4)
    fringe(p, lambda x, y, tip: step(0.75 + 0.3 * drift(x, y) - 0.6 * tip, SNOW),
           [4, 4, 5, 5, 4, 3, 3, 4, 5, 6, 5, 4, 4, 3, 4, 4])


@draws
def podzol_side(p):
    fringe(p, lambda x, y, tip: shade(p.pick(LITTER), 0.9 if tip else 1.05),
           [3, 4, 4, 3, 5, 4, 3, 3, 4, 5, 3, 4, 3, 4, 5, 3])


@draws
def mycelium_side(p):
    threads = p.noise(8)
    fringe(p, lambda x, y, tip: shade(step(0.55 + 0.4 * threads(x, y) + p.spread(0.1), MYCELIUM), 0.88 if tip else 1),
           [3, 3, 4, 5, 3, 4, 3, 4, 4, 3, 5, 3, 3, 4, 3, 4])


MOSS = ["50662a", "5b7230", "667e38", "728b41", "819a4d"]
MUD = ["39363b", "413e43", "49454b", "524e54"]


@draws
def moss(p):
    """A soft cushion of small tufts."""
    tufts, light, fine = p.stones(26), p.levels(26, 0.35, 0.7), p.noise(8)

    def level(x, y):
        tuft, dx, dy, gap = tufts(x, y)
        return light[tuft] - 0.07 * (dx + dy) - 0.22 * (gap < 0.6) + 0.15 * fine(x, y) + p.spread(0.07)
    p.fill(level, MOSS)
    p.settle()


@draws
def mud(p):
    p.mottle(MUD, 0.14, 0.26, 0.1)
    for i, (x, y) in enumerate(p.spots(9)):  # It shines where it is wet.
        p.line(x, y, *DIRECTIONS[i % 2], ["545057", "5b575e", "524e55"][:2 + i % 2])
        p.tone(x, y + 1, 0.94)
    p.settle(0.5)


@draws
def rooted_soil(p):
    soil(p)
    for x, y, dx, dy, length in ((1, 2, 1, 0.45, 5), (9, 0, 0.4, 1, 5), (4, 8, 0.5, 1, 4), (13, 7, -1, 0.5, 5),
                                 (10, 13, 1, 0.3, 4), (14, 3, 0.2, 1, 2), (6, 5, 1, -0.4, 2), (1, 12, 1, -0.5, 3)):
        for i in range(length):
            a, b = math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5)
            p.put(a, b, ["b48a66", "c29a76", "ad8360"][(i + x) % 3])
            p.tone(a, b + 1, 0.9)
    p.settle(0.4)


# Sand, clay and gravel

def plain(*colours):
    """Loose or smooth: a few tones so close that it stays calm."""
    return lambda p: p.mottle(colours, 0.18, 0.28, 0.14)


def terracotta(colour):
    return plain(*shades(colour, 0.945, 0.98, 1.01, 1.04))


DRAWINGS.update(
    snow=plain(*SNOW),
    sand=plain("dacb9a", "dfd09f", "e4d6a7", "e8dbae"),
    red_sand=plain("be6e37", "c4743c", "ca7b41", "cf8347"),
    clay=plain("9ba3af", "a0a8b4", "a6aeb9", "abb3be"),
    terracotta=terracotta("a2674a"),
    white_terracotta=terracotta("d8bfab"),
    orange_terracotta=terracotta("b3693a"),
    yellow_terracotta=terracotta("c2954a"),
    brown_terracotta=terracotta("704c39"),
    red_terracotta=terracotta("984838"),
    grey_terracotta=terracotta("8b766b"),
)


@draws
def sandstone_top(p):
    p.mottle(["d8c793", "dccc99", "e1d2a1", "e5d8a9"], 0.25, 0.15, 0.08)


@draws
def sandstone_side(p):
    bend, fine = p.noise(4), p.noise(8, 16)
    layers = ["dccb97", "e2d3a2", "e2d3a2", "dccb97", "d2be87", "d9c892", "dccb97", "e4d6a7",
              "e4d6a7", "dccb97", "cdb980", "d6c48c", "d6c48c", "dfcf9d", "dfcf9d", "d2be87"]
    p.fill(lambda x, y: shade(layers[(y + round(bend(x, y))) % SIZE], 1 + 0.02 * fine(x, y) + p.spread(0.012)))


@draws
def gravel(p):
    stones, kinds = p.stones(30), [p.pick(["8a8580", "938e89", "9c9791", "8f847b", "97928e"]) for _ in range(30)]

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        return shade(kinds[stone], (1 - 0.055 * (dx + dy)) * (0.84 if gap < 0.8 else 1))
    p.fill(colour)
    p.settle()


# Rock and ice

def cracks(p, dark, light, *places):
    """Each starts at x and y, and has light on its lower lip."""
    for x, y, dx, dy, length in places:
        for i in range(length):
            a, b = math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5)
            p.tone(a, b, dark)
            p.tone(a + (dy > dx), b + (dx >= dy), light)


@draws
def stone(p):
    p.mottle(["7b868e", "818c94", "869199", "8c979e", "939da3"], 0.15, 0.3, 0.12)
    cracks(p, 0.89, 1.03, (1, 3, 1, 0.3, 6), (11, 5, 0.3, 1, 5), (13, 13, 1, -0.4, 5), (5, 9, 0.5, 1, 5),
           (8, 1, 1, 0.5, 3))
    p.settle()


@draws
def mossy_cobble(p):
    stones, light = p.stones(10), p.levels(10)
    cushions, fine = p.stones(6), p.noise(8)

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        _, mx, my, _ = cushions(x, y)
        far = math.hypot(mx, my) + 1.5 * fine(x, y) - 0.6 * (gap < 0.8)  # Moss creeps along the joints.
        if far < 1.8:
            return step(0.75 - 0.13 * (mx + my) - 0.12 * far + p.spread(0.1), ["516a3a", "5e7a43", "6c894c", "7a9756"])
        if gap < 0.8:
            return "59646b"
        return step(light[stone] - 0.09 * (dx + dy) + p.spread(0.05),
                    ["6f7a81", "7c878e", "89949b", "969fa6", "a2abb1"])
    p.fill(colour)


@draws
def cobble(p):
    stones, light = p.stones(11), p.levels(11)

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        if gap < 0.9:
            return step(0.5 + p.spread(0.4), ["565f66", "616b72"])
        return step(light[stone] - 0.09 * (dx + dy) + p.spread(0.06), ["6d777e", "7b868d", "88939a", "959fa5", "a3acb1"])
    p.fill(colour)


@draws
def calcite(p):
    veins, fine = p.noise(3, 4), p.noise(8)
    p.fill(lambda x, y: 0.55 + 0.3 * veins(x + y, y) + 0.25 * fine(x, y) + p.spread(0.1),
           ["d2d5d1", "dadcd8", "e2e3df", "e9eae6"])


@draws
def obsidian(p):
    shards, light = p.stones(12), p.levels(12, 0, 0.8)

    def level(x, y):
        shard, dx, dy, _ = shards(x, y)
        return light[shard] - 0.05 * (dx + dy) + p.spread(0.1)
    p.fill(level, ["120e19", "181321", "1f192b", "272035"])
    p.settle(0.8)
    for i, (x, y) in enumerate(p.spots(10)):
        p.line(x, y, 1, (1, -1, -1)[i % 3], ["382b54", "4d3a74", "382b54", "2b2241"][:1 + i % 4])


@draws
def bedrock(p):
    wide, fine = p.noise(5), p.noise(8)
    p.fill(lambda x, y: 0.5 + 0.45 * wide(x, y) + 0.35 * fine(x, y) + p.spread(0.08),
           ["323335", "47484a", "5e5f61", "78797a", "919292"])
    p.settle(0.5)


@draws
def dripstone(p):
    """Lime that ran down and set, layer over layer."""
    lumps, light, fine = p.stones(13), p.levels(13, 0.3, 0.7), p.noise(8)

    def level(x, y):
        lump, dx, dy, gap = lumps(x, y)
        return light[lump] - 0.05 * (dx + dy) - 0.2 * (gap < 0.6) + 0.2 * fine(x, y) + p.spread(0.06)
    p.fill(level, ["6b5346", "7a6152", "876d5d", "937969", "9f8677"])
    p.settle(0.6)


SLATE = ["3d4247", "474c51", "50555a", "595e63", "63686d"]


@draws
def deepslate(p):
    """Thin beds of dark rock, split along the layers."""
    bend, fine = p.noise(3), p.noise(8, 16)
    beds = [0.55, 0.7, 0.45, 0.6, 0.35, 0.65, 0.5, 0.75, 0.4, 0.55, 0.7, 0.5, 0.3, 0.6, 0.45, 0.7]
    p.fill(lambda x, y: beds[(y + round(0.9 * bend(x, y))) % SIZE] + 0.22 * fine(x, y) + p.spread(0.06), SLATE)
    for x, y, length in (1, 4, 6), (9, 8, 6), (3, 12, 5), (12, 1, 4), (13, 13, 5):
        for i in range(length):
            p.put(x + i, y + (i > length // 2), SLATE[0])
            p.tone(x + i, y + (i > length // 2) + 1, 1.08)


@draws
def deepslate_top(p):
    p.mottle(SLATE[1:], 0.2, 0.3, 0.1)
    cracks(p, 0.84, 1.05, (1, 2, 1, 0.4, 6), (10, 5, 0.4, 1, 6), (3, 9, 1, -0.3, 5), (6, 13, 1, 0.3, 6),
           (14, 13, 1, 0.5, 3))
    p.settle(0.6)


@draws
def granite(p):
    p.mottle(["7f5648", "8e6354", "9b6f5f", "a87c6b", "b58b7a"], 0.12, 0.35, 0.3)
    for x, y in p.spots(12):
        p.put(x, y, "c7a394")
        p.tone(x + 1, y, 0.92)
    p.settle(0.6)


@draws
def diorite(p):
    patches, fine = p.noise(6), p.noise(8)
    p.fill(lambda x, y: 0.6 + 0.45 * patches(x, y) + 0.3 * fine(x, y) + p.spread(0.14), ["94979a", "a8abae", "bdc0c2", "d0d3d4", "dfe1e2"])
    p.settle(0.6)


@draws
def andesite(p):
    p.mottle(["72787a", "7d8385", "888e90", "93999a"], 0.12, 0.3, 0.2)
    for i, (x, y) in enumerate(p.spots(14)):
        p.line(x, y, 1, 0, ["9da3a3", "989e9f"][:1 + i % 2])
        p.tone(x, y + 1, 0.9)
    p.settle(0.6)


@draws
def tuff(p):
    p.mottle(["55584f", "606358", "6b6e62", "76796c", "828576"], 0.14, 0.3, 0.2)
    for i, (x, y) in enumerate(p.spots(16)):
        p.line(x, y, *DIRECTIONS[i % 2], ["8b8d7d", "7e8172"][:1 + i % 2])
        p.tone(x, y + 1, 0.88)
    p.settle(0.6)


# The dark rim, the body and the light of each ore, and the shapes its grains take.
ORES = {
    "coal": (["22262a", "2f3438", "3d4348", "565d62"], "lumps"),
    "copper": (["8a4a30", "c06a45", "de8a5f", "4f9f83"], "mixed"),
    "iron": (["8f6a55", "b98d74", "d3aa90", "ead0bd"], "lumps"),
    "gold": (["a8741c", "e0a828", "f7cf4a", "fdf0a0"], "lumps"),
    "redstone": (["6e0f12", "a81a1c", "d62a28", "f56a58"], "dots"),
    "lapis": (["1c3478", "2a4ea8", "3f6cd0", "7f9fe8"], "dots"),
    "diamond": (["2f8f96", "4fc0c4", "86e2e0", "dcfaf8"], "gems"),
    "emerald": (["167a3a", "24ac52", "52d57e", "c2f7d0"], "gems"),
}
GRAINS = {  # 1 is the dark rim, 4 the brightest.
    "lumps": ([".22.", "2332", "1322", ".11."], [".23", "232", "11."], ["22", "31"], ["232", "121"]),
    "mixed": ([".22.", "2342", "1322", ".14."], ["23.", "142"], ["22", "41"], ["332", "214"]),
    "dots": ([".2.", "243", ".1."], ["23", "12"], ["32", ".1"], [".2", "31"], ["2"], ["3"]),
    "gems": ([".34.", "3432", "2321", ".21."], [".4", "32", "21"], ["343", "121"], ["42", "31"]),
}


def ore(rock, name):
    tones, kind = ORES[name]

    def draw(p):
        base = Picture(rock)
        DRAWINGS[rock](base)
        p.pixels.update(base.pixels)
        shapes = GRAINS[kind]
        for i, (x, y) in enumerate(p.spots(len(shapes) + (3 if kind != "dots" else 5))):
            shape = shapes[i % len(shapes)]
            # None lies on an edge, where a turned neighbour would cut it.
            x, y = min(max(x, 1), SIZE - 1 - len(shape[0])), min(max(y, 1), SIZE - 1 - len(shape))
            for a in range(len(shape[0])):
                p.tone(x + a, y + len(shape), 0.82)
            p.stamp(x, y, shape, {str(n + 1): tone for n, tone in enumerate(tones)})
    return draw


for name in ORES:
    DRAWINGS[name + "_ore"] = ore("stone", name)
    DRAWINGS["deep_" + name + "_ore"] = ore("deepslate", name)


BASALT = ["36373b", "424347", "4e4f54", "5a5b60", "68696e"]


@draws
def smooth_basalt(p):
    p.mottle(["3d3e43", "45464b", "4d4e53", "55565b"], 0.16, 0.22, 0.12)
    p.settle(0.6)


@draws
def basalt_side(p):
    """Columns that stand side by side, as lava leaves them when it cools."""
    streaks, fine = p.noise(8, 2), p.noise(16, 8)
    ribs = [0.05, 0.5, 0.75, 0.6, 0.1, 0.55, 0.85, 0.45, 0.02, 0.6, 0.7, 0.4, 0.12, 0.75, 0.9, 0.5]
    p.fill(lambda x, y: ribs[x] + 0.16 * streaks(x, y) + 0.12 * fine(x, y) + p.spread(0.05), BASALT)
    for x, y, wide in (1, 3, 2), (6, 10, 2), (13, 14, 3):
        p.line(x, y, 1, 0, [BASALT[1]] * wide)


@draws
def basalt_top(p):
    columns, light, fine = p.stones(9), p.levels(9, 0.45, 0.8), p.noise(8)

    def level(x, y):
        column, dx, dy, gap = columns(x, y)
        return 0.05 if gap < 0.9 else light[column] - 0.03 * (dx + dy) + 0.14 * fine(x, y) + p.spread(0.05)
    p.fill(level, BASALT)
    p.settle(0.5)


@draws
def blackstone(p):
    pieces, light, rough = p.stones(12), p.levels(12, 0.25, 0.75), p.noise(8)

    def level(x, y):
        piece, dx, dy, gap = pieces(x, y)
        return light[piece] - 0.05 * (dx + dy) - 0.2 * (gap < 0.6) + 0.15 * rough(x, y) + p.spread(0.06)
    p.fill(level, ["1a171d", "232026", "2c282f", "363138", "423b41"])
    p.settle(0.6)
    for x, y in p.spots(4):
        p.put(x, y, "4b4247")


AMETHYSTS = ["5b3796", "7046b0", "875ac6", "a077d9", "bd98eb", "e2cdfb"]


@draws
def amethyst(p):
    """Facets that catch the light at different angles, each split by a ridge."""
    facets, light, lean = p.stones(13), p.levels(13, 0.2, 0.7), [p.pick((-1, 1)) for _ in range(13)]

    def level(x, y):
        facet, dx, dy, gap = facets(x, y)
        return light[facet] + (0.14 if dx * lean[facet] + dy < 0 else -0.08) - 0.16 * (gap < 0.6) + p.spread(0.04)
    p.fill(level, AMETHYSTS[:5])
    p.settle(0.5)
    for x, y in p.spots(5):
        p.line(x, y, *p.pick(DIRECTIONS), [AMETHYSTS[5], AMETHYSTS[4]])


def shards(p, up):
    """Pointed crystals side by side, lit from the left. The later ones stand in front."""
    for foot, height, lean, wide in (3.0, 7, -1.6, 1), (12.5, 8, 1.8, 1), (5.5, 11, -0.9, 1.6), (10.5, 10, 1.1, 1.6), (8.0, 14, 0.2, 2.2), (6.8, 6, -1.0, 1.4), (9.6, 5, 0.8, 1.4):
        for n in range(height):
            half, middle = min(wide, (height - n) * 0.55), foot + lean * n / 5
            for x in range(math.ceil(middle - half), math.floor(middle + half) + 1):
                across = (x - middle) / max(half, 1)
                tone = 0.55 - 0.4 * across + 0.25 * n / height
                p.put(x, SIZE - 1 - n if up else n, step(tone, AMETHYSTS[1:]))


DRAWINGS.update(crystals=lambda p: shards(p, True), hanging_crystals=lambda p: shards(p, False))


# Sculk: a skin over the deepest caves, nearly black, with a glimmer in it.

SCULK = ["06141b", "0a1c25", "0e2630", "13303b"]
GLIMMER = ["17525e", "23808a", "3fb6b4", "7fe3d4"]
IVORY = ["8f8f7e", "b4b19c", "d0ccb6", "e6e2cf"]


def glimmers(p, places):
    """Lone lights, each with a faint glow around it."""
    for i, (x, y) in enumerate(places):
        for dx, dy in (1, 0), (-1, 0), (0, 1), (0, -1):
            if (i + dx + 2 * dy) % 3:
                p.put(x + dx, y + dy, GLIMMER[0])
        p.put(x, y, GLIMMER[1 + i % 3])


@draws
def sculk(p):
    pores, light, fine = p.stones(16), p.levels(16, 0.35, 0.75), p.noise(8)

    def level(x, y):
        pore, dx, dy, gap = pores(x, y)
        return light[pore] - 0.05 * (dx + dy) - 0.3 * (gap < 0.6) + 0.2 * fine(x, y) + p.spread(0.06)
    p.fill(level, SCULK)
    p.settle(0.5)
    glimmers(p, p.spots(7))


@draws
def sculk_sensor_top(p):
    """A shallow bowl. Its four feelers grow out of the bright spots."""
    sculk(p)
    for y in range(SIZE):
        for x in range(SIZE):
            far = max(abs(x - 7.5), abs(y - 7.5))
            if far > 7:
                p.put(x, y, step(0.5 + p.spread(0.4), ["143843", "1a4651", "20545e"]))
            elif 3 < far < 4:
                p.put(x, y, SCULK[0])
            elif far < 3:
                p.put(x, y, step(0.9 - 0.25 * far + p.spread(0.15), ["17525e", "1d6974", "23808a", "2f9a9f"]))
    for x, y in (3, 3), (12, 3), (3, 12), (12, 12):
        p.put(x, y, GLIMMER[3])
        for dx, dy in (1, 0), (-1, 0), (0, 1), (0, -1):
            p.put(x + dx, y + dy, GLIMMER[1])


# These two blocks are half as high as a cube, so only the lower half of their sides shows.

@draws
def sculk_sensor_side(p):
    sculk(p)
    top = SIZE // 2
    for x in range(SIZE):
        p.put(x, top, step(0.5 + p.spread(0.4), ["1a4651", "20545e", "276a72"]))
        p.put(x, top + 1, SCULK[0])


@draws
def sculk_shrieker_side(p):
    """Pale teeth around the rim."""
    sculk(p)
    for x, tooth in enumerate((3, 4, 2, 0, 0, 3, 4, 3, 0, 2, 4, 3, 0, 0, 2, 4)):
        for y in range(tooth):
            p.put(x, SIZE // 2 + y, step(0.95 - 0.22 * y + p.spread(0.1), IVORY))


@draws
def sculk_shrieker_top(p):
    """A mouth in a ring of bone."""
    fine = p.noise(8)

    def colour(x, y):
        across, down = abs(x - 7.5), abs(y - 7.5)
        far = (across ** 3 + down ** 3) ** (1 / 3)
        if far > 5.2:
            tooth = math.cos(8 * math.atan2(y - 7.5, x - 7.5)) > 0.2 or far > 6.6
            return step((0.75 if tooth else 0.3) + 0.2 * fine(x, y) - 0.03 * (x + y - 15) + p.spread(0.06), IVORY)
        return step(1 - far / 5.4 + p.spread(0.12), [SCULK[0], SCULK[1], GLIMMER[0], "1d6974", GLIMMER[1]])
    p.fill(colour)


@draws
def sculk_catalyst_top(p):
    """Bone that has pushed up through the sculk."""
    sculk(p)
    lumps, light = p.stones(5), p.levels(5, 0.6, 0.85)
    for y in range(SIZE):
        for x in range(SIZE):
            lump, dx, dy, gap = lumps(x, y)
            if gap > 1.7:
                p.put(x, y, step(light[lump] - 0.06 * (dx + dy) + p.spread(0.1), IVORY))


@draws
def sculk_catalyst_side(p):
    sculk(p)
    crown = [4, 5, 5, 3, 2, 3, 5, 6, 6, 4, 3, 2, 4, 5, 3, 3]
    for x, deep in enumerate(crown):
        for y in range(deep):
            p.put(x, y, step(0.9 - 0.13 * y + p.spread(0.12), IVORY))
        p.put(x, deep, SCULK[0])


@draws
def ice(p):
    depths = p.noise(3)
    p.fill(lambda x, y: 0.5 + 0.35 * depths(x, y) + 0.2 * math.sin((x + y) * math.pi / 4),
           ["a3caf0", "a9cff2", "b0d4f5", "b7d9f7"])
    for x, y, dx, dy, length in (2, 2, 1, 0.4, 6), (8, 5, 0.5, 1, 4), (12, 11, -1, 0.5, 5):
        p.line(x, y, dx, dy, ["c3dff9"] * length)


@draws
def packed_ice(p):
    lumps, light = p.stones(22), p.levels(22, 0.3, 0.7)

    def level(x, y):
        lump, dx, dy, gap = lumps(x, y)
        return light[lump] - 0.08 * (dx + dy) + 0.2 * (gap < 0.5) + p.spread(0.06)
    p.fill(level, ["88b0e3", "90b6e7", "99bdea", "a3c5ee", "aeccf1"])
    p.settle()


@draws
def blue_ice(p):
    depths, fine = p.noise(3), p.noise(8)
    p.fill(lambda x, y: 0.5 + 0.3 * depths(x, y) + 0.15 * fine(x, y) + 0.12 * math.sin((x - y) * math.pi / 4) + p.spread(0.04),
           ["5c95ec", "679ef0", "72a8f3", "7db1f6"])
    for x, y, dx, dy, length in (1, 4, 1, 0.6, 7), (9, 2, 0.4, 1, 5), (13, 12, -1, 0.3, 6), (4, 12, 1, -0.7, 4):
        p.line(x, y, dx, dy, ["97c4fa"] * length)


# Nether and End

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


# What people make

@draws
def torch(p):
    """A stick, two pixels wide, whose upper end glows."""
    wood = ["8f6d40", "836238", "7a5a33", "86643b", "7d5d35", "745630", "815f37", "6d502c"]
    for y, tone in enumerate(wood):
        p.put(7, 8 + y, tone)
        p.put(8, 8 + y, shade(tone, 0.8))
    p.stamp(7, 6, ["wy", "yo"], {"w": "fffbe0", "y": "ffdf6e", "o": "ffb13c"})


# Water and leaves

@draws
def water(p):
    swell, ripple = p.noise(3, 5), p.noise(4, 8)
    p.fill(lambda x, y: 0.5 + 0.3 * swell(x, y) + 0.4 * ripple(x, y), greys(0.85, 0.88, 0.905, 0.93, 0.965))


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


# Wood: the bark, then the sawn end. The first tone is that of the furrows.

OAK = ["4a392b", "624b37", "6c533d", "765c45", "806650"]
DARK_OAK = ["2a1d14", "3a2a1d", "433123", "4c392a", "554131"]
ACACIA = ["4f4a45", "655f59", "706963", "7a736c", "857d75"]
JUNGLE = ["453a22", "594d2e", "655836", "70633e", "7b6e47"]
SPRUCE = ["2f2218", "402f21", "4a3828", "54402f", "5f4a37"]
BIRCH = ["cbc9c0", "d9d7cf", "e4e3dc", "edece7"]
MANGROVE = ["34261d", "4b382b", "574234", "644d3e", "725a49"]
CRIMSON_BARK = ["35161f", "4a1f2b", "572634", "652e3d", "743848"]
WARPED_BARK = ["182c37", "213d49", "294b57", "325a65", "3d6b74"]


def ridges(p, colours, furrows, sway):
    """Upright ridges between dark furrows, each bridged once by bark."""
    streaks, fine = p.noise(8, 3), p.noise(16, 8)
    p.fill(lambda x, y: 0.45 + 0.3 * streaks(x, y) + 0.2 * fine(x, y) + p.spread(0.1), colours[1:])
    for x, width in furrows:
        bend, bridge = p.noise(4), int(SIZE * p.random())
        for y in range(SIZE):
            if (y - bridge) % SIZE > 2:
                left = x + round(sway * bend(x, y))
                for i in range(width):
                    p.put(left + i, y, shade(colours[0], 1 + p.spread(0.05)))
                p.put(left + width, y, colours[-1])


@draws
def oak_bark(p):
    ridges(p, OAK, [(1, 1), (4, 1), (7, 2), (11, 1), (14, 1)], 0.8)


@draws
def dark_oak_bark(p):
    ridges(p, DARK_OAK, [(1, 2), (6, 2), (11, 2)], 1.5)


@draws
def acacia_bark(p):
    """Grey, with cracks that lean to and fro."""
    streaks, fine = p.noise(8, 4), p.noise(16, 8)
    p.fill(lambda x, y: 0.45 + 0.3 * streaks(x, y) + 0.2 * fine(x, y) + p.spread(0.1), ACACIA[1:])
    for x, turn, reach in (1, 0, 2.4), (5, 7, 1.6), (9, 3, 2.2), (13, 11, 1.8):
        for y in range(SIZE):
            if (y + 3 * turn) % 11 > 2:
                left = x + round(reach * math.sin((y + turn) * math.pi / 8))
                p.put(left, y, shade(ACACIA[0], 1.05 + p.spread(0.05)))
                p.put(left + 1, y, ACACIA[-1])


@draws
def jungle_bark(p):
    """Olive, a little mossy, with the scars of old leaves running round the trunk."""
    streaks, fine, moss = p.noise(5, 2), p.noise(16, 8), p.noise(5)

    def colour(x, y):
        bark = step(0.45 + 0.35 * streaks(x, y) + 0.2 * fine(x, y) + p.spread(0.08), JUNGLE[1:])
        return mix(bark, "6b7a3e", 0.4) if moss(x, y) + 0.4 * fine(x, y) > 0.4 else bark
    p.fill(colour)
    for i, y in enumerate((1, 5, 8, 12)):
        wave, gap = p.noise(3, 1), int(SIZE * p.random())
        for x in range(SIZE):
            if (x - gap) % SIZE > 4 + i % 3 * 2:
                at = y + round(0.8 * wave(x, 0))
                p.put(x, at, shade(JUNGLE[0], 1 + p.spread(0.05)))
                p.tone(x, at + 1, 1.06)


@draws
def mangrove_bark(p):
    ridges(p, MANGROVE, [(0, 1), (3, 1), (6, 1), (9, 1), (12, 2)], 1.2)


def nether_bark(bark, veins):
    """Leathery skin with veins that glow a little."""
    def draw(p):
        streaks, fine = p.noise(6, 3), p.noise(16, 8)
        p.fill(lambda x, y: 0.5 + 0.35 * streaks(x, y) + 0.2 * fine(x, y) + p.spread(0.08), bark)
        for x, first, length in (2, 1, 7), (3, 10, 4), (6, 7, 8), (10, 2, 6), (9, 11, 3), (14, 9, 9):
            bend = p.noise(4)
            for y in range(first, first + length):
                left = x + round(1.3 * bend(x, y))
                p.put(left, y, veins[0 if y in (first, first + length - 1) else 1 + (y % 3 == 0)])
                p.tone(left + 1, y, 0.88)
    return draw


DRAWINGS.update(
    crimson_stem_side=nether_bark(CRIMSON_BARK, ["8e2434", "a92d3c", "c23b46"]),
    warped_stem_side=nether_bark(WARPED_BARK, ["2b8c86", "36a69b", "4abfae"]),
)


@draws
def spruce_bark(p):
    """Small scales, each lapping over the one below."""
    scales, light, fine = p.stones(20), p.levels(20, 0.35, 0.65), p.noise(8)

    def colour(x, y):
        scale, _, dy, gap = scales(x, y)
        return SPRUCE[0] if gap < 0.7 and dy > -1 else step(light[scale] - 0.13 * dy + 0.15 * fine(x, y), SPRUCE[1:])
    p.fill(colour)


@draws
def birch_bark(p):
    bands, fine = p.noise(2, 8), p.noise(5, 16)
    p.fill(lambda x, y: 0.55 + 0.3 * bands(x, y) + 0.3 * fine(x, y), BIRCH)
    for x, y, length in (10, 3, 3), (5, 5, 4), (2, 9, 3), (7, 10, 2), (1, 14, 4):
        p.line(x, y, 1, 0, ["a6a39a"] * length)
    for x, y, length in (1, 1, 5), (12, 7, 4), (9, 12, 5):
        p.line(x, y, 1, 0, ["7d7a72"] + ["4a4742"] * (length - 2) + ["7d7a72"])
        p.line(x + length // 2 - 1, y + 1, 1, 0, ["8a877f", "6a665f"])


def sawn(light, ring, bark, spacing):
    """Year rings inside a rim of bark."""
    def draw(p):
        wobble, fine = p.noise(4), p.noise(8)

        def colour(x, y):
            across, down = abs(x - 7.5), abs(y - 7.5)
            if max(across, down) > 7:
                return shade(p.pick(bark[1:4]), 1 + p.spread(0.04))
            far = (across ** 3.4 + down ** 3.4) ** (1 / 3.4) + 0.35 * wobble(x, y)  # Between a circle and a square.
            return step(0.5 + 0.5 * fine(x, y),
                        shades(ring, 0.97, 1.03) if far % spacing < 1 else shades(light, 0.96, 1, 1.04))
        p.fill(colour)
    return draw


DRAWINGS.update(
    oak_end=sawn("c49e6a", "a8804f", OAK, 2.45),
    birch_end=sawn("dccb9f", "c9b484", BIRCH, 2.2),
    spruce_end=sawn("8f6f47", "785a37", SPRUCE, 2.0),
    jungle_end=sawn("b98f63", "a0774e", JUNGLE, 2.8),
    acacia_end=sawn("b9683f", "9f5232", ACACIA, 2.4),
    dark_oak_end=sawn("684b2f", "543a24", DARK_OAK, 2.2),
    mangrove_end=sawn("8a4238", "72322c", MANGROVE, 2.6),
    crimson_stem_end=sawn("7a3a54", "632c44", CRIMSON_BARK, 2.3),
    warped_stem_end=sawn("38807a", "2a6965", WARPED_BARK, 2.3),
)


# Mushrooms, fruit and cactus

@draws
def brown_cap(p):
    p.mottle(["8b6847", "937050", "9b7858", "a38161"], 0.1, 0.25, 0.12)
    for i, (x, y) in enumerate(p.spots(9)):
        p.line(x, y, 1, 0, ["b08f6e", "a98867"][:1 + i % 2])


@draws
def red_cap(p):
    p.mottle(["ab2b26", "b4302a", "bd362f", "c53d35"], 0.25, 0.25, 0.1)
    warts = [".ww.", "wwww", "wwws", ".ss."], ["ww.", "wws", ".ss"], [".w", "ws"], ["ww", "ss"], ["w"]
    for x, y, size in ((1, 1, 0), (9, 4, 1), (4, 8, 2), (11, 10, 0), (14, 1, 3), (7, 13, 1), (1, 12, 3), (7, 0, 4),
                       (14, 7, 4)):
        p.stamp(x, y, warts[size], {"w": "ecdfd2", "s": "d3b6a8"})


@draws
def cap_inside(p):
    p.mottle(["c6ad86", "ccb48e", "d2bb96", "d8c29f"], 0.2, 0.25, 0.1)
    for x, y in p.spots(36):
        p.tone(x, y, 0.91)


@draws
def mushroom_stem(p):
    fibres, fine = p.noise(8, 2), p.noise(16, 8)
    p.fill(lambda x, y: 0.5 + 0.4 * fibres(x, y) + 0.2 * fine(x, y), ["c7c0b1", "d0c9bb", "d8d2c5", "dfdace"])


RIND = ["b05c18", "c56c1d", "d47c24", "df8c30"]
MELON = ["557a2a", "658a31", "7d9f3b", "95b147", "a8c054"]
CACTUS = ["446f30", "4f7e37", "5b8c40", "689b4b"]
SPINE = "dcdfb8"


@draws
def pumpkin_side(p):
    fine, rib = p.noise(8, 4), SIZE / 3
    p.fill(lambda x, y: 0.95 - 0.8 * (2 * ((x + 0.5) % rib) / rib - 1) ** 2 - 0.02 * abs(y - 6)
           + 0.12 * fine(x, y) + p.spread(0.06), RIND)


@draws
def pumpkin_top(p):
    def level(x, y):
        dx, dy = x - 7.5, y - 7.5
        return (0.25 + 0.65 * abs(math.sin(4 * math.atan2(dy, dx) + 0.4)) - 0.3 * (math.hypot(dx, dy) < 3)
                + p.spread(0.08))
    p.fill(level, RIND)
    p.stamp(6, 6, [".ab.", "abbc", "bccd", ".cd."], {"a": "9a9a50", "b": "83833f", "c": "6d6e33", "d": "575a2b"})


@draws
def melon_side(p):
    sway, fine = p.noise(2, 4), p.noise(8)
    p.fill(lambda x, y: 0.5 + 0.5 * math.cos((x + 0.8 * sway(x, y)) * math.pi / 4)
           + 0.12 * fine(x, y) + p.spread(0.05), MELON)


@draws
def melon_top(p):
    fine = p.noise(8)
    p.fill(lambda x, y: 0.5 + 0.5 * math.cos(8 * math.atan2(y - 7.5, x - 7.5))
           + 0.12 * fine(x, y) + p.spread(0.05), MELON)
    p.stamp(6, 6, [".ab.", "abbc", "abcc", ".cc."], {"a": "a7ad5d", "b": "8f8f49", "c": "72713a"})


@draws
def cactus_side(p):
    fine = p.noise(8, 4)
    p.fill(lambda x, y: [0.15, 0.55, 0.9, 0.6][x % 4] + 0.12 * fine(x, y), CACTUS)
    for x in range(2, SIZE, 4):
        for y in range(x // 4 % 2 * 2 + 1, SIZE, 4):
            p.put(x, y, SPINE)
            p.tone(x, y + 1, 0.85)


@draws
def cactus_top(p):
    def level(x, y):
        dx, dy = x - 7.5, y - 7.5
        far, rib = max(abs(dx), abs(dy)), 0.5 + 0.5 * math.cos(8 * math.atan2(dy, dx))
        return 0.1 if far > 7 else 0.95 if far > 6 else 0.35 + 0.5 * rib + 0.2 * (far < 2) + p.spread(0.06)
    p.fill(level, CACTUS)
    for x, y in (4, 4), (11, 4), (4, 11), (11, 11), (7, 2), (13, 7), (8, 13), (2, 8):
        p.put(x, y, SPINE)


# Plants that the biome colours. In their maps, 1 is the darkest tone and 6 the lightest.

BLADES = greys(0.56, 0.67, 0.77, 0.86, 0.94, 1)
DIGITS = {str(i + 1): tone for i, tone in enumerate(BLADES)}


@draws
def grass(p):
    p.stamp(0, 0, """
................
................
....6...........
....6....6...6..
....56...6..6...
.6...5..65..5...
..6..5..5..55.6.
..5..45.4..4.6..
..55..4.4.34.5..
.6.4..4334.3.5..
..5.43.34..34...
..4..32.3.334..6
6..4.32.323.3.5.
.54.32232.23.4..
..433.2212.234..
...3222121223...
""".split(), DIGITS)


def curve(x, foot, height, lean, turn=0.5):
    """A stalk that rises from its foot and leans over; it droops if it turns past a
    half. Gives its pixels, with the share of the way to the tip."""
    path, count = [], int(8 * (height + abs(lean)))
    top = math.sin(min(turn, 0.5) * math.pi)
    for i in range(count + 1):
        t = i / count
        rise = height * math.sin(t * turn * math.pi) / top
        at = (math.floor(x + lean * t ** 1.4 + 0.5), math.floor(foot - rise + 0.5))
        if not path or path[-1][:2] != at:
            if len(path) > 1 and abs(path[-2][0] - at[0]) == 1 and abs(path[-2][1] - at[1]) == 1:
                path.pop()  # Slopes look cleaner without corners.
            path.append(at + (t,))
    return path


@draws_tall
def tall_grass(p):
    for i in range(17):
        x = 1.5 + 13 * (i * 7 % 17) / 16
        height = (25 + p.spread(5) if i % 3 else 15 + p.spread(3)) - 0.9 * abs(x - 7.5)
        for a, b, t in curve(x, p.height - 1, height, 0.35 * (x - 7.5) + p.spread(2), 0.5 + 0.05 * (i % 2)):
            p.put(a, b, step(0.03 * i + 0.45 * t, BLADES))


def frond(p, x, height, lean, turn, reach, light, first):
    """A fern's leaf: leaflets on both sides of a stalk, shorter towards its tip."""
    path = curve(x, p.height - 1, height, lean, turn)
    for i, (a, b, t) in enumerate(path):
        if (i + first) % 3 == 0:
            before, after = path[max(0, i - 1)], path[min(len(path) - 1, i + 1)]
            upright = abs(after[1] - before[1]) >= abs(after[0] - before[0])
            length = round(reach * min(1, 0.3 + 2.5 * t) * (1 - t) ** 0.7)
            for side in (-1, 1):
                for k in range(1, length + 1):
                    level = light + 0.5 * t + (0.14 if k == length else 0.04) - 0.08 * (side > 0)
                    p.put(*(a + side * k, b + (k > 1)) if upright else (a, b + side * k), step(level, BLADES))
    for a, b, t in path:
        p.put(a, b, step(light - 0.15 + 0.5 * t, BLADES))


@draws
def fern(p):
    frond(p, 6, 8, -6, 0.62, 3, 0.1, 0)
    frond(p, 9, 9, 6, 0.62, 3, 0.1, 1)
    frond(p, 7.5, 14, -1, 0.5, 4.5, 0.45, 0)


@draws_tall
def large_fern(p):
    frond(p, 6, 10, -6, 0.62, 3, 0.05, 0)
    frond(p, 9, 10, 6, 0.62, 3, 0.05, 1)
    frond(p, 6.5, 18, -6, 0.58, 3.4, 0.2, 1)
    frond(p, 8.5, 19, 6, 0.58, 3.4, 0.2, 0)
    frond(p, 7.5, 29, 0.4, 0.5, 5, 0.42, 0)


@draws
def sugar_cane(p):
    p.wraps = True  # Cane stands on cane.
    for x, shift, light in (2, 2, 0.5), (7, 6, 0.75), (12, 4, 0.6):
        for y in range(SIZE):
            joint = {0: -0.3, 1: 0.18}.get((y + shift) % 8, 0)
            p.put(x, y, step(light + 0.12 + joint, BLADES))
            p.put(x + 1, y, step(light - 0.08 + joint, BLADES))
        for y, side, length in (-shift, 1, 4), (8 - shift, -1, 3):
            for k in range(1, length + 1):
                at = x + (side > 0) + side * k
                if 0 <= at < SIZE:
                    p.put(at, y - 1 - min(k, 2) + (k == 4), step(light + 0.25 - 0.08 * k, BLADES))


@draws
def vine(p):
    p.wraps = True
    for x, turn in (2, 0), (8, 6), (13, 11):
        for y in range(SIZE):
            p.put(x + round(math.sin((y + turn) * math.pi / 8)), y, BLADES[1 + y % 2])
    light, dark = [".6.", "565", "454", ".3."], [".5.", "454", "343", ".2."]
    for x, y, leaf in ((15, 2, light), (3, 6, dark), (15, 10, light), (4, 14, light), (5, 1, dark), (9, 4, light),
                       (5, 9, light), (9, 13, dark), (10, 0, light), (14, 6, light), (10, 8, dark), (13, 14, light)):
        p.stamp(x, y, leaf, DIGITS)


@draws
def lily_pad(p):
    """A round leaf from above, open on one side, with veins from its middle."""
    for y in range(SIZE):
        for x in range(SIZE):
            dx, dy = x - 7.5, y - 7.5
            far = math.hypot(dx, dy)
            turn = (math.atan2(dy, dx) / math.pi * 4 - 1.5) % 8  # Eighths of a circle, from the notch.
            if far < 7.5 and (far < 1 or 0.45 < turn < 7.55):
                p.put(x, y, grey((0.72 if far > 6.6 else 0.84 + 0.05 * (turn % 1 < 0.5)) + p.spread(0.02)))
    for dx, dy in (-1, 0), (-0.7, -0.7), (0, -1), (0.7, -0.7), (1, 0), (-0.7, 0.7), (0, 1):
        p.line(7 + (dx > 0), 7 + (dy > 0), dx, dy, greys(0.97, 0.97, 0.96, 0.95, 0.94, 0.92))


# Roots and leaves with gaps between them, on the sides of a cube

def tangle(p, strands, colours):
    """Roots that wind up through the tile. The later ones pass in front."""
    for x, turn, reach, waves in strands:
        for y in range(SIZE):
            left = x + round(reach * math.sin((waves * y + turn) * math.pi / 8))
            p.put(left, y, step(0.75 + p.spread(0.2), colours))
            p.put(left + 1, y, step(0.35 + p.spread(0.2), colours))
            if ((left + 2) % SIZE, y) in p.pixels:
                p.tone(left + 2, y, 0.75)  # Its shadow.


SIDE_ROOTS = [(1, 0, 1.4, 1), (12, 9, 2.4, 1), (5, 4, 2.6, 1), (9, 13, 1.5, 1)]


@draws
def mangrove_roots(p):
    p.wraps = True
    tangle(p, [(14, 5, 1.8, 1), (3, 11, 2.2, 1), (7, 2, 1.2, 2)], MANGROVE[:3])  # Those behind are darker.
    for x, y, dx, dy, length in (2, 4, 1, 0.5, 6), (14, 9, -1, 0.6, 6), (6, 14, 1, -0.4, 5):
        p.line(x, y, dx, dy, [MANGROVE[1]] * length)
    tangle(p, SIDE_ROOTS, MANGROVE[1:])


@draws
def mangrove_roots_top(p):
    """From above some of them lie across the others."""
    p.wraps = True
    across = Picture("mangrove_roots_across")
    tangle(across, [(2, 3, 1.8, 1), (7, 10, 1.4, 1), (12, 6, 2, 1)], MANGROVE[:4])
    p.pixels.update({(y, x): colour for (x, y), colour in across.pixels.items()})
    tangle(p, [(1, 7, 1.6, 1), (6, 1, 2, 1), (11, 12, 1.7, 1)], MANGROVE[1:])


@draws
def muddy_roots(p):
    mud(p)
    tangle(p, SIDE_ROOTS, shades("5b4639", 0.8, 0.95, 1.1))


@draws
def muddy_roots_top(p):
    """Cut ends of roots, with mud between them."""
    mud(p)
    for i, (x, y) in enumerate(p.spots(9)):
        big = i % 3 != 1
        p.stamp(x, y, [".ab.", "acdb", "bddb", ".bb."] if big else ["ab", "bb"],
                {"a": "6b5242", "b": "4b382c", "c": "8a6b52", "d": "7a5d48"})


@draws
def cocoa(p):
    """A ripe pod: ridges from top to bottom, darker towards both ends."""
    fine = p.noise(8)
    ridges = [0.62, 0.8, 0.42, 0.7, 0.85, 0.4, 0.66, 0.9, 0.72, 0.38, 0.78, 0.6, 0.36, 0.7, 0.82, 0.4]
    p.fill(lambda x, y: ridges[x] - 0.055 * max(0, y - 8) - 0.09 * max(0, 5 - y) + 0.12 * fine(x, y) + p.spread(0.05),
           ["5c3013", "7a431b", "9a5824", "b9702f", "d18b43"])


# Where bees live

STRAW = ["9c6a26", "bf8733", "d5a045", "e5b75a", "f1cd78"]


@draws
def bee_nest(p):
    """Rolls of dry grass above each other, with a way in."""
    fine = p.noise(8, 4)
    rolls = [0.5, 0.85, 0.65, 0.05, 0.55, 0.9, 0.7, 0.05, 0.55, 0.85, 0.65, 0.05, 0.5, 0.8, 0.6, 0.02]
    p.fill(lambda x, y: rolls[y] + 0.14 * fine(x, y) - 0.12 * (x in (0, 15)) + p.spread(0.05), STRAW)
    p.stamp(4, 6, [".rrrrrr.", "rkkkkkkr", "rkddddkr", "rkddddkr", ".rrrrrr."], {"r": "80531d", "k": "4a2c12", "d": "2a170b"})


@draws
def bee_nest_top(p):
    fine = p.noise(8)
    p.fill(lambda x, y: 0.05 if int(max(abs(x - 7.5), abs(y - 7.5))) % 3 == 2 else 0.65 + 0.15 * fine(x, y) + p.spread(0.06), STRAW)


# What grows in the sea

SEA_GREENS = ["1d5a33", "28723c", "398a45", "50a050", "72b860"]


@draws
def seagrass(p):
    for x, height, lean in ((1, 8, 1), (3, 12, -1), (5, 10, 1.6), (7, 14, 0.6), (9, 9, -1.4), (11, 13, 1), (13, 10, -1.2), (14, 7, 0.8)):
        for up in range(height):
            share = up / height
            p.put(x + round(lean * share * share * 2 + 0.6 * math.sin(up * 0.7 + x)), SIZE - 1 - up, step(0.15 + 0.75 * share + p.spread(0.1), SEA_GREENS))


KELP = ["2a5a27", "3a7030", "4f863a", "6a9c46", "8db35a"]


@draws
def kelp(p):
    strands(p, ((8, 0, 1.0),), KELP[1:3])
    right, left = ["...34.", ".23443", "123432", ".1221."], [".43...", "34432.", "234321", ".1221."]
    for x, y, leaf in (9, 0, right), (1, 4, left), (9, 8, right), (1, 12, left):
        p.stamp(x, y, leaf, {str(i): tone for i, tone in enumerate(KELP)})


@draws
def kelp_top(p):
    kelp(p)
    for x in range(SIZE):  # The tip thins out into one last leaf.
        for y in range(6):
            p.pixels.pop((x, y), None)
    p.wraps = False
    p.stamp(6, 0, ["..4.", ".34.", ".43.", "234.", "233.", ".22.", ".12."], {str(i): tone for i, tone in enumerate(KELP)})


@draws
def sea_pickles(p):
    """Four little stubs. Their tips shine."""
    for x, height, wide in (9, 9, 3), (2, 6, 3), (6, 4, 2), (13, 5, 2):
        for n in range(height):
            y = SIZE - 1 - n
            for i in range(wide):
                p.put(x + i, y, ["8ea63e", "76902f", "566c20"][min(2, i + 3 - wide)])
        p.line(x, SIZE - height, 1, 0, ["f4fbc4", "d3ea7e", "a9c653"][:wide])
        p.put(x + wide // 2, SIZE - 1 - height, "e9f7a6")


CORALS = {  # From the shadows to the lights.
    "blue": ["1f3f9e", "2a52bd", "3868d2", "5486e2", "86aef0"],
    "pink": ["9c3a70", "b84c87", "cf649c", "e083b2", "f0adcb"],
    "purple": ["6b1f86", "842c9f", "9d3fb6", "b65ccb", "d58ce2"],
    "red": ["8a1c26", "a82730", "c4373a", "d9544c", "ee8a72"],
    "yellow": ["a87a16", "c4941f", "dcb02c", "ecc84a", "f8e283"],
}


def coral(colours, kind):
    """Each kind has its own relief: tubes, folds, bubbles, spines or branches."""
    def draw(p):
        fine = p.noise(8)
        if kind == "folds":
            wide = p.noise(5)
            p.fill(lambda x, y: 0.85 - abs(math.sin(7 * wide(x, y))) * 0.75 + p.spread(0.08), colours)
            return
        count = {"tubes": 11, "bubbles": 15, "spines": 30, "branches": 9}[kind]
        cells = p.stones(count)

        def level(x, y):
            _, dx, dy, gap = cells(x, y)
            away = math.hypot(dx, dy)
            if kind == "tubes":
                return (0.05 if away < 0.9 else 0.85 if away < 2.1 else 0.4 if gap > 0.8 else 0.12) + p.spread(0.08)
            if kind == "bubbles":
                return 0.62 - 0.12 * (dx + dy) - (0.5 if gap < 0.7 else 0) + p.spread(0.06)
            if kind == "spines":
                return 0.35 + 0.3 * fine(x, y) + (0.5 if away < 0.7 else 0) + p.spread(0.1)
            return (0.85 if gap < 1.1 else 0.3 + 0.2 * fine(x, y)) + p.spread(0.08)
        p.fill(level, colours)
    return draw


def fan(colours, spread):
    """Branches that open out from one foot."""
    def draw(p):
        for n, turn in enumerate((-1.0, -0.68, -0.36, 0.0, 0.36, 0.68, 1.0)):
            length = 14 - 5 * abs(turn) * spread - n % 2
            for up in range(round(length)):
                share = up / length
                x = 7.5 + turn * spread * 7 * share ** 0.8 + 0.5 * math.sin(up * 1.1 + n)
                p.put(round(x), SIZE - 1 - up, step(0.2 + 0.7 * share + p.spread(0.12), colours))
                if up % 4 == 3:  # A twig on alternating sides.
                    side = 1 if (up // 4 + n) % 2 else -1
                    p.put(round(x) + side, SIZE - 2 - up, step(0.45 + 0.5 * share, colours))
    return draw


for name, kind, wide in (("blue", "tubes", 0.75), ("pink", "folds", 0.95), ("purple", "bubbles", 0.85), ("red", "spines", 0.7), ("yellow", "branches", 1.0)):
    DRAWINGS[name + "_coral"] = coral(CORALS[name], kind)
    DRAWINGS[name + "_fan"] = fan(CORALS[name], wide)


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


# What hangs from ceilings, and what stands below them

VINES = ["3c5a23", "4d722c", "638d36", "7da646", "9abf5b"]


def strands(p, places, colours):
    """Stems that wind down the whole tile, so that they join up from block to block."""
    p.wraps = True
    for x, turn, reach in places:
        for y in range(SIZE):
            p.put(x + round(reach * math.sin((y + turn) * math.pi / 8)), y, colours[y // 2 % 2])


@draws
def cave_vines(p):
    strands(p, ((4, 0, 1.2), (8, 7, 1.4), (12, 3, 1.1)), VINES[:2])
    light, dark = [".4.", "434", "232", ".1."], [".3.", "323", "121"]
    for x, y, leaf in ((2, 1, light), (6, 3, dark), (10, 0, light), (12, 5, dark), (4, 7, dark), (8, 9, light),
                       (1, 10, light), (11, 11, light), (5, 13, dark), (13, 14, dark)):
        p.stamp(x, y, leaf, {str(i): tone for i, tone in enumerate(VINES)})


@draws
def glow_berries(p):
    """The same vine in fruit."""
    cave_vines(p)
    tones = {"s": VINES[1], "y": "f6b545", "Y": "ffcd62", "W": "fff0b0", "o": "e88f2c", "d": "c86e1f"}
    for x, y in (3, 4), (9, 5), (12, 9), (6, 11), (2, 14), (10, 14):
        p.stamp(x, y, [".s.", "yYo", "YWY", "oYd"], tones)


@draws
def weeping_vines(p):
    strands(p, ((3, 2, 1.3), (8, 9, 1.5), (12, 5, 1.2)), ["6e1519", "82191d"])
    light, dark = ["..e", ".ed", "dc.", "c.."], ["d..", "cd.", ".cb", "..b"]
    places = (2, 0), (6, 2), (11, 1), (0, 5), (9, 6), (12, 8), (4, 8), (7, 11), (1, 12), (11, 13)
    for i, (x, y) in enumerate(places):
        p.stamp(x, y, (light, dark)[i % 2], {"b": "6e1519", "c": "8c1c20", "d": "a92a28", "e": "c5463a"})


@draws
def twisting_vines(p):
    strands(p, ((4, 4, 1.4), (9, 0, 1.5), (12, 10, 1.1)), ["136a66", "1a7f78"])
    light, dark = ["e..", "de.", ".cd", "..c"], ["..d", ".dc", "bc.", "b.."]
    places = (5, 0), (1, 2), (10, 3), (3, 6), (8, 7), (12, 6), (5, 10), (10, 11), (1, 11), (13, 14)
    for i, (x, y) in enumerate(places):
        p.stamp(x, y, (light, dark)[i % 2], {"b": "136a66", "c": "1d8a81", "d": "2ea698", "e": "57c6b2"})


@draws
def hanging_roots(p):
    tones = ["7d5a41", "9a7354", "b58d69", "caa580"]
    for x, length, lean, sway in ((1, 6, 0.5, 0), (4, 12, 0.7, 2), (7, 9, -0.6, 4), (10, 14, 0.5, 1),
                                  (12, 7, 0.8, 5), (14, 10, -1, 3)):
        for y in range(length):
            left = x + round(lean * y / 4 + 0.7 * math.sin((y + sway) * 0.8))
            p.put(left, y, step(0.95 - 0.8 * y / length + p.spread(0.12), tones))
            if y < 3:
                p.put(left + 1, y, tones[0])
            if y in (length // 2, length - 4):  # A finer root branches off.
                side = 1 if (x + y) % 2 else -1
                p.line(left + side, y + 1, side * 0.6, 1, tones[1::-1])


@draws
def spore_blossom(p):
    p.stamp(0, 0, """
......gGGg......
....rgGLLGgr....
..rRRPgGGgPRRr..
.rRPPPPggPPPPRr.
rRPPwPPRRPPwPPRr
rPPwPPRddRPPwPPr
RPPPPRd..dRPPPPR
RPPPRd.yy.dRPPPR
rPPRr..yo..rRPPr
.RPr...yy...rPR.
.rPr...o.y..rPr.
..rr..y..o..rr..
......y.........
................
................
................
""".split(), {"g": "4f7031", "G": "67893d", "L": "84a64f", "P": "ec86bf", "w": "f9bfe0", "R": "d8619f", "r": "b94482",
              "d": "8e2f63", "y": "f4d774", "o": "d8a748"})


LIME = ["5d483c", "72594b", "876c5c", "9a7f6e", "ae9482"]


def spike(p, half_width, up):
    """A spike of dripstone, this wide on either side of its middle in every row from
    its foot. Lime runs down it in ridges, lit from the left."""
    p.wraps = False
    ridge = p.noise(8, 3)
    for n in range(SIZE):
        y, wide = SIZE - 1 - n if up else n, half_width(n)
        for x in range(math.ceil(7.5 - wide), math.floor(7.5 + wide) + 1):
            across = (x - 7.5) / max(wide, 1)
            light = 0.62 - 0.32 * across - 0.12 * (abs(across) > 0.75) - 0.1 * (y % 5 == 4)
            p.put(x, y, step(light + 0.22 * ridge(x, y) + p.spread(0.07), LIME))


def thick(n):
    return (4.5, 4.5, 4.5, 3.5, 3.5, 4.5, 4.5, 4.5, 4.5, 3.5, 3.5, 3.5, 4.5, 4.5, 4.5, 4.5)[n]


def pointed(n):
    return (4.5, 4.5, 3.5, 3.5, 3.5, 3.5, 2.5, 2.5, 2.5, 2.5, 1.5, 1.5, 1.5, 0.5, 0.5, 0.5)[n]


@draws
def sculk_vein(p):
    """Arms that creep over the ground, from tile to tile."""
    p.wraps = True
    for start in p.places(5):
        first = 2 * math.pi * p.random()
        for arm in range(3):
            (x, y), turn = start, first + 2 * math.pi * arm / 3
            for k in range(7):
                for wide in range(1 + (k < 4)):
                    tone = step(0.7 - 0.35 * wide + p.spread(0.3), SCULK)
                    p.put(math.floor(x + 0.5) + wide, math.floor(y + 0.5), tone)
                turn += p.spread(0.6)
                x, y = x + math.cos(turn), y + math.sin(turn)
    net = list(p.pixels)
    for i in range(10):
        p.put(*p.pick(net), GLIMMER[1 + i % 3])


@draws
def glow_lichen(p):
    """Flat flakes that spread over the rock and shine at their rims."""
    p.wraps = True
    wide, fine, tones = p.noise(4), p.noise(8), ["466058", "557267", "678678", "7e9c88", "a2c09c", "cbe2a6"]
    for y in range(SIZE):
        for x in range(SIZE):
            here = wide(x, y) + 0.55 * fine(x, y) + p.spread(0.05)
            if here > -0.1:
                p.put(x, y, step((0.62 if here < 0 else 0.34) + p.spread(0.16), tones))
    for x, y in sorted(p.pixels)[::17]:
        p.put(x, y, tones[5])


DRIPLEAF = ["3f6a2b", "4f8033", "61963e", "76ac4b", "8fc25e"]


@draws
def big_dripleaf(p):
    """A broad leaf from above, with a notch where the stem joins and a bright rim."""
    fine = p.noise(8)
    for y in range(SIZE):
        for x in range(SIZE):
            dx, dy = x - 7.5, y - 7.5
            far = (abs(dx) ** 3.2 + abs(dy) ** 3.2) ** (1 / 3.2) + 0.25 * fine(x, y)
            if far > 7.9 or (y > 12 and abs(dx) < 0.6 * (y - 12)):
                continue
            rib = abs(dx) < 1 or abs(abs(dx) - 0.8 * (11 - y)) < 0.8
            flesh = 0.42 + 0.02 * (y - x) + 0.15 * fine(x, y) + p.spread(0.06)
            p.put(x, y, step(0.95 if far > 6.9 else 0.78 if rib else flesh, DRIPLEAF))


@draws
def dripleaf_stem(p):
    p.wraps = True
    for y in range(SIZE):
        x = 7 + round(0.8 * math.sin(y * math.pi / 8))
        p.put(x, y, DRIPLEAF[2])
        p.put(x + 1, y, DRIPLEAF[0])


@draws_tall
def small_dripleaf(p):
    for x, height, lean in (7, 24, -2.4), (8, 20, 3), (8, 13, -3.5):
        for a, b, t in curve(x, p.height - 1, height, lean, 0.45):
            p.put(a, b, step(0.2 + 0.4 * t, DRIPLEAF))
    leaf = ["..LLLLL..", ".LllmllL.", "LlllmlllL", ".dllmlld.", "..ddddd.."]
    small = [".LLLL.", "LllmlL", "dllmld", ".dddd."]
    for x, y, rows in (0, 5, leaf), (7, 9, leaf), (1, 16, small):
        p.stamp(x, y, rows, {"L": DRIPLEAF[4], "l": DRIPLEAF[2], "m": DRIPLEAF[3], "d": DRIPLEAF[0]})


BAMBOO = ["6d8a33", "7f9e3c", "8dae46", "9cbd54", "b3cf70"]


@draws
def bamboo(p):
    """One joint of the cane for each block. The post is thinner than the picture and
    may stand anywhere in it, so all of it looks alike from side to side."""
    fine = p.noise(5, 8)
    rows = [0.05, 0.95, 0.75, 0.6, 0.5, 0.5, 0.42, 0.42, 0.5, 0.42, 0.5, 0.5, 0.42, 0.35, 0.3, 0.7]
    p.fill(lambda x, y: rows[y] + 0.08 * fine(x, y) * (1 < y < 15) + p.spread(0.03), BAMBOO)


@draws
def bamboo_end(p):
    p.mottle(["b9b878", "c5c486", "d0cf95"], 0.1, 0.2, 0.15)


@draws
def bamboo_leaves(p):
    """Long pointed leaves around the cane, which stands in the middle."""
    tones = ["456d29", "558334", "68993f", "7eb04d", "94c25f"]
    for x, y, lean, height, light in ((8, 12, -8, 2.5, 0.05), (7, 13, 8, 2.5, 0.1), (8, 14, -5, 5, 0.2),
                                      (7, 14, 4, 6, 0.25), (8, 8, -8, 4, 0.35), (7, 9, 8, 4, 0.4),
                                      (8, 5, -7, 4, 0.55), (7, 5, 7, 3.5, 0.6), (7, 7, -2.5, 6.5, 0.7)):
        for a, b, t in curve(x, y, height, lean, 0.74):
            p.put(a, b, step(light + 0.25, tones))
            if 0.1 < t < 0.85:
                p.put(a, b + 1, step(light, tones))


DRAWINGS.update(
    stalagmite=lambda p: spike(p, thick, True),
    stalagmite_tip=lambda p: spike(p, pointed, True),
    stalactite=lambda p: spike(p, thick, False),
    stalactite_tip=lambda p: spike(p, pointed, False),
)


# Flowers and small mushrooms, as maps of letters

def maps(text):
    """Pictures that stand side by side, each under its name."""
    names, *rows = [line.split() for line in text.strip().splitlines()]
    return dict(zip(names, zip(*rows)))


def coloured(rows, **colours):
    greens = {"g": "3b652b", "s": "4d7d36", "l": "5a8f3d", "L": "7bb052"}  # Stems and leaves, alike for all.
    return lambda p: p.stamp(0, 0, rows, {**greens, **colours})


MAPS = maps("""
dandelion        poppy            blue_orchid      allium           bluet
................ ................ ................ ................ ................
................ ................ ......bB........ .....w.P.w...... ................
................ .....rRr.rRr.... ..bB.bBwB..bB... ....PPwPPPP..... ................
................ ....rRRRRRRRr... .bBwB.Bd..bBwB.. ...wPPPPwPPp.... ......W.........
......yYy....... ....RRRrRrRRR... ..Bd..s....Bd... ...PPwPPPPwp.... .....WyB....W...
.....YYYYY...... ....rRrkkkrRr... ...s..s...s..... ..PPPPPwPPPpp... ......B....WyB..
....yYoYoYy..... .....rRkkkRr.... ....s.s..s..bB.. ...PwPPPPwpp.... ..W....s....B...
.....oYyYo...... .....rRRrRRr.... .....ss.s..bBwB. ...pPPPwPPpd.... .WyB...s.W...s..
......oso...yy.. ......drrrd..... .bB...ss....Bd.. ....pPpPppd..... ..B...s.WyB..s..
.......s...yYYo. ........s....... bBwB..s...s..... .....d.pd.d..... ...s..s..B..s...
.......s....so.. ........s...ss.. .Bd.s.s..s...... .......s........ ...s.Ws..s.s....
.L..L..s..L.s.L. ...L.L..s..s.r.. .....sss........ .......s........ ....WyBs.s.s....
..lLl..s.lLlsl.. ....lL.Ls..s.R.. .L....s.....L... ..L....s....L... ..l..B.sls..l...
...llLlslLlsll.. ..L.glLls.Ls.... .lLL..s...LLl... ..lL...s...Ll... ..gl.s.ssl.lg...
..g.gllsllgg.g.. ...lgglsllg..... ..gllLsLLllg.... ...lL..s..Ll.... ...glslslsllg...
......gggg...... ....g..sg....... ....ggsgg....... ....glLsLlg..... ....gglsggg.....
""") | maps("""
tulip            daisy            brown_mushroom   red_mushroom     dead_bush
................ ................ ................ ................ ................
................ .....WW.WW...... ................ ................ ................
.....T..T..T.... ....WWWWWWW..... ................ ................ ..t.........t...
.....Tt.T.tT.... ...WWwWWWwWW.... ................ ................ ...t...t...t....
.....TTtTtTT.... ...WWWyYyWWW.... ................ ................ ...tt..t..t..t..
.....tTTTTTt.... ....WWYYyWW..... ................ ......RRRr...... .t...t.t..t.t...
.....tTTTTTt.... ...WWWyyoWWW.... ................ ....RRwRRRrr.... ..t..t.tt.tt....
......tTTTt..... ...WWwWWWwWW.... .....BBBb....... ...RwRRRRwRrr... ...tt.t.t.t...t.
.......ddd...... ....WWWWWWW..... ...BBBBBBbb..... ...RRRRwRRRrd... ....tt.tTt..tt..
........s....... .....WW.WW...... ..bBBBBBBbbd.... ..rRRRRRRRwrdd.. .t...tt.T.tt....
..L.....s....... .......s........ ..dbbbbbbddd.... ..drrwrrrrrddd.. ..tt..tTTtt..t..
..lL....s....L.. .......s..L..... .....usS....bb.. ....uuusSuu..... ....tt.TTt.tt...
...lL...s...Ll.. .......sLl...... ......sS...bBBd. .......sS..RR... ......tTTtt.....
...llL..s..Lll.. ..L.L..s....L... ......sS...dbdd. .......sS.RwRd.. .......TTt......
....glL.s.Llg... ...lLl.s.LLl.... ......sS....sS.. .......sS.drdd.. .......TT.......
.....glLsLlg.... ....gllslgg..... .....ssSS...sS.. ......ssSS.sS... ......TTT.......
""")
MAPS |= maps("""
nether_roots     sprouts          crimson_fungus   warped_fungus    fire
................ ................ ................ ................ ................
................ ................ ................ ................ .......r........
................ ................ ................ ................ .......r....r...
................ ................ ................ ................ ..r...rro...r...
.a.....a........ ................ ....RRRR........ ................ ..r...roo..rr...
.ba....b...a.... ................ ..RRRoRRRR...... ......RRR....... ..rr..roor.ro...
..b.a..b..ab.... ................ .RRoRRRRoRRr.... ....RRRoRR...... ...ror.oyorro...
..bcb.bb..b...a. ................ .RRRRRoRRRrr.... ...RoRRRRRRr.... .r.royooyoooor..
...cb.bc.bb..ab. .........a...... .rRoRRRRRorr.... ...RRRRoRRor.... .rroyyoyyyoyor.r
.a..bbbc.b..ab.. ...a.....a...a.. .rrrrrrrrrrd.... ..rRRoRRRRrrr... .royyyyyyyyyorrr
.bb..bcccb.bb... ...a..a..b...a.. ..dduusSudd..... ..rrrrrrrorrd... rooyywyyywyyyoor
..bb.bccb.bb.... .a.b..a..b.a.b.. ......sS........ ...dduusSudd.... royywwyywwwyyyor
...bbcccbbb...a. .a.b..b..b.a.b.. ......sS........ .......sS....... royywwwywwwwyyor
.a..bccccb..bb.. .b.b.ab..b.b.b.. .....ssS........ .......sS....... ooywwwwwwwwwyyoo
..bb.bccc.bb.... .b.bbab.bb.b.bb. .....sSS........ .......sSS...... oyywwwwwwwwwwyyo
...bbbccbbb..... .bbbbbbbbbbbbbb. .....sSS........ .......sSS...... oyywwwwwwwwwwyyo
""")
MAPS |= maps("""
cornflower       lily_of_the_valley sweet_berries  propagule
................ ................ ................ .......tt.......
.....B..B.B..... ......sss....... ................ .....lLttLl.....
...B.bB.Bb.B.... ....ss...s...... .....lL......... ....lLl.tLLl....
...BbBBbBBbB.... ...s..s...W..... ...lLLLl..lL.... ....g..Gg..g....
..B.BBkBkBB.B... ..WW..WW.WWw.... ..lLgLRLllLLl... ......GGgg......
..BbBkbkbkBbB... ..Wwd.Wwd.d..... ..LRLLrLgLRLLl.. ......GGgg......
...BBBkBkBBB.... ...s.s...s...... .lLrLgLLLLrgLL.. ......GGgg......
..B.bBBbBBb.B... ..WW.s..WW...... .LgLLLRLgLLlLL.. ......GGgg......
...BbB.B.BbB.... ..Wwds..Wwd..LL. .gLRLlrLLRLLgLl. ......GGgg......
......dsd....... .....s.....LLl.. ..LrLgLLLrLlRLg. ......GGgg......
.......s........ .L...s....LLl... .lLLLLRLgLLLrLl. ......GGgg......
.L.....s....L... .LL..s...LLl.... .gLlgLrLLRLgLLg. .......Gg.......
.lL....s...Ll... .lLL.s..LLl..... ..lLLLLlLrLLLl.. .......Gg.......
..lL...s..Llg... ..lLLs.LLlg..... ...glLgLLLgll... .......bb.......
..glL..s.Llg.... ..glLLsLLlg..... ....ggtlLgtg.... .......bd.......
...gllsslgg..... ...ggllsllg..... ......t..t...... ........d.......
""")
HYPHAE = {"u": "c9a48b", "s": "b06a55", "S": "8c4a3c"}
DRAWINGS.update(
    crimson_roots=coloured(MAPS["nether_roots"], a="c2403c", b="9a2a2b", c="75191d"),
    warped_roots=coloured(MAPS["nether_roots"], a="4fbfae", b="2a968d", c="19716d"),
    nether_sprouts=coloured(MAPS["sprouts"], a="4fbfae", b="23877f"),
    crimson_fungus=coloured(MAPS["crimson_fungus"], R="b3292b", r="8f1c21", d="651318", o="ef9a3c", **HYPHAE),
    warped_fungus=coloured(MAPS["warped_fungus"], R="2ba394", r="1c7f77", d="125c59", o="ef9a3c", **HYPHAE),
    fire=coloured(MAPS["fire"], r="d9531e", o="f3892a", y="fbbf3f", w="fff0a0"),
    soul_fire=coloured(MAPS["fire"], r="1f8f9e", o="35bcc4", y="74e0dc", w="dcfbf3"),
    dandelion=coloured(MAPS["dandelion"], Y="ffdc45", y="f8c62b", o="d99b1e"),
    cornflower=coloured(MAPS["cornflower"], B="5b78e8", b="3d55c4", k="2b2f7e", d="4d7d36"),
    lily_of_the_valley=coloured(MAPS["lily_of_the_valley"], W="fbfcf6", w="dbe5dc", d="b4c4b4"),
    sweet_berries=coloured(MAPS["sweet_berries"], R="e0403a", r="a3231f", t="64472c"),
    berry_bush=coloured(MAPS["sweet_berries"], R="6aa046", r="3b652b", t="64472c"),
    propagule=coloured(MAPS["propagule"], G="9ccb5a", g="6f9f3f", b="9a6a34", d="6d4722", t="5f452b"),
    poppy=coloured(MAPS["poppy"], R="e2352c", r="bd2420", d="8c1a1b", k="2b1a1c"),
    blue_orchid=coloured(MAPS["blue_orchid"], B="46b4e8", b="8bd9f6", w="fdf4cf", d="2b86c5"),
    allium=coloured(MAPS["allium"], P="b472da", p="9a5cc2", w="d6a9ef", d="7a459f"),
    bluet=coloured(MAPS["bluet"], W="f2f7fd", B="bdd8f3", y="f3d04c"),
    red_tulip=coloured(MAPS["tulip"], T="e0382f", t="b3261f", d="861a1a"),
    orange_tulip=coloured(MAPS["tulip"], T="f59331", t="d8701f", d="a9501a"),
    white_tulip=coloured(MAPS["tulip"], T="f4f3ea", t="d3d5cf", d="a9b0a8"),
    pink_tulip=coloured(MAPS["tulip"], T="f3a6c4", t="d97fa5", d="ab5a80"),
    daisy=coloured(MAPS["daisy"], W="f6f7f3", w="cfd7dc", y="f6c62f", Y="ffdf5e", o="d99b1e"),
    brown_mushroom=coloured(MAPS["brown_mushroom"], B="a87f59", b="8d6646", d="6d4c34",
                            u="c4ab8b", s="d9ccb4", S="b9a98f"),
    red_mushroom=coloured(MAPS["red_mushroom"], R="d2362d", r="ad2723", d="7f1c1c", w="f3e9df",
                          u="d9c8b0", s="e3d8c4", S="c2b39b"),
    dead_bush=coloured(MAPS["dead_bush"], t="94703f", T="73522f"),
)


# Tall flowers

@draws_tall
def sunflower(p):
    p.stamp(0, 0, """
................
.....Y..Y..Y....
...Y.YY.YY.Y.Y..
...YYYYYYYYYYY..
..Y.YYooooYYY...
..YYYobbbboYYYY.
...YobBbbBboYY..
.YYYobbBbbboYYY.
..YYobBbbBboYY..
...YobbbBbboYYY.
.YYYYobbbboYYY..
...YYYooooYY.Y..
..YY.YYYYYYYY...
....Y.YYsYY.Y...
......Y.sSY.....
.......sS..LL...
.......sS.LllL..
.......sSllld...
.LL....sSld.....
LlLL...sS.......
llllL..sS.......
.dlllLlsS...LL..
...ddllsS.LLllL.
......dsSLllll..
.......sSllld...
..L....sSdd.....
.LlL...sS.......
.lllLL.sS.......
..dlllLsS.......
....ddlsS.......
.......sS.......
.......sS.......
""".split(), {"Y": "f8c829", "o": "dc9420", "b": "5e3b20", "B": "7c5230",
              "d": "33582a", "l": "4c7d38", "L": "6b9f48", "s": "456f33", "S": "5c8a41"})


def bush(p, stems, wood, crown):
    """Stems, and leaves within the crown's ovals, darker ones first."""
    def inside(x, y):
        within = any(((x - a) / wide) ** 2 + ((y - b) / high) ** 2 < 1 for a, b, wide, high in crown)
        return within and p.random() < 0.92
    for x, height, lean in stems:
        for a, b, t in curve(x, p.height - 1, height, lean):
            p.put(a, b, step(0.3 + 0.4 * t, wood))
    spots = [(x, y) for y in range(p.height) for x in range(SIZE) if inside(x, y)]
    spots = sorted(spots, key=lambda _: p.random())[:105]
    for i, (x, y) in enumerate(spots):
        side, light = p.pick((-1, 1)), 0.15 + 0.6 * i / len(spots)
        for dx, dy, lit in (0, 0, 0.2), (side, 0, 0.05), (0, 1, -0.05), (side, 1, -0.2):
            if inside(x + dx, y + dy):
                p.put(x + dx, y + dy, step(light + lit, ["2f5128", "3f6a31", "528339", "699c47"]))


@draws_tall
def lilac(p):
    bush(p, [(7, 24, -2), (8, 22, 2.5), (7.5, 28, 0)], ["5a4631", "6f5840", "836a4e"],
         [(7.5, 20, 7.5, 8.5), (7.5, 11, 6.5, 6)])
    big = ["...w...", "..wP...", "..PPp..", ".wPwp..", ".PPPPp.", "wPwPpp.", "PPPPPpd", "PwPPppd", ".PPwpd.", ".pPppd.",
           "..pdd.."]
    small = ["..w..", ".wP..", ".PPp.", "wPPp.", "PPwPp", "PwPpd", "PPPpd", ".Ppd.", "..d.."]
    for x, y, cone in (10, 14, small), (1, 16, small), (11, 5, small), (0, 6, small), (4, 0, big):
        p.stamp(x, y, cone, {"w": "d6bbee", "P": "b48ed6", "p": "9870bc", "d": "74509a"})


@draws_tall
def rose_bush(p):
    bush(p, [(6, 20, -2.5), (9, 18, 3), (7.5, 26, 0.5)], ["3c5a2b", "4b6f34"],
         [(7.5, 21.5, 7.5, 8.3), (7, 10, 5.6, 6.5)])
    big, small = [".rRr.", "rRdRr", "RdkrR", "rRrRd", ".drd."], [".Rr.", "RdrR", "rRkd", ".dd."]
    for x, y, rose in ((5, 2, big), (1, 9, small), (10, 8, big), (4, 13, small), (11, 16, small), (1, 18, big),
                       (7, 20, small), (11, 24, small), (3, 26, small)):
        p.stamp(x, y, rose, {"R": "dc3a3c", "r": "b81f2a", "d": "861822", "k": "5f1019"})


@draws_tall
def peony(p):
    bush(p, [(6, 20, -2.5), (9, 18, 3), (7.5, 26, 0)], ["3c5a2b", "4b6f34"],
         [(7.5, 21.5, 7.5, 8.3), (7.5, 13, 6, 5.5)])
    big = ["..WPPW..", ".WPPWPP.", "WPpWPPpP", "PPWPpPPp", "PpPPWPpd", ".pPpPpd.", "..dppd.."]
    half, bud = [".WPPW.", "WPWPPp", "PPpWPp", "pPPPpd", ".pppd."], [".WP.", "PPpp", "pPpd", ".dd."]
    for x, y, bloom in ((4, 1, big), (0, 9, half), (10, 10, half), (4, 15, half), (11, 19, bud), (1, 21, bud),
                        (8, 25, bud)):
        p.stamp(x, y, bloom, {"W": "fbdbe8", "P": "f3abc8", "p": "e184ad", "d": "bd5c8a"})


# What the player makes

def planks(light, dark):
    """Four boards above each other. Their ends are staggered, with a nail on either side."""
    def draw(p):
        grain, tones, ends = p.noise(3, 16), [1.02, 0.97, 1.0, 0.95], [11, 3, 14, 6]

        def colour(x, y):
            board, row = y // 4, y % 4
            if row == 3 or x == ends[board]:
                return shade(dark, 1.0 + 0.1 * (row != 3) + p.spread(0.05))
            return shade(light, tones[board] * (1.05 if row == 0 else 1) * (1 + 0.07 * grain(x, y) + p.spread(0.025)))
        p.fill(colour)
        for board, end in enumerate(ends):
            p.tone(end - 2, 4 * board + 1, 0.78)
            p.tone(end + 2, 4 * board + 1, 0.78)
    return draw


WOODS = {"oak": ("b28c58", "7a5c36"), "birch": ("d5c390", "a58f5e"), "spruce": ("7e5e3a", "523a22"), "jungle": ("ab7d59", "76503a"),
         "acacia": ("b7653b", "7f3d22"), "dark_oak": ("533923", "301f10"), "mangrove": ("81392f", "511e1b"), "crimson": ("7d3b59", "4c1f36"),
         "warped": ("37857d", "1d544f")}
DRAWINGS.update({name + "_planks": planks(*tones) for name, tones in WOODS.items()})


def rim(p, light, dark, inset=0, share=1.0):
    """A raised edge: lit from the upper left, in shadow at the lower right."""
    last = SIZE - 1 - inset
    for i in range(inset, last + 1):
        for x, y, tone in (i, inset, light), (inset, i, light), (i, last, dark), (last, i, dark):
            p.tone(x, y, 1 + (tone - 1) * share)


def onto(p, name):
    """Begins with another picture."""
    base = Picture(name)
    DRAWINGS[name](base)
    p.pixels.update(base.pixels)


@draws
def crafting_table_top(p):
    """A board of light wood with a grid of nine fields, in a dark frame."""
    grain = p.noise(4, 16)
    for y in range(SIZE):
        for x in range(SIZE):
            edge = min(x, y, 15 - x, 15 - y)
            if edge < 2:
                colour = shade("7a5333", 1.08 - 0.16 * edge + p.spread(0.03))
            elif (x - 2) % 4 == 0 and x != 2 or (y - 2) % 4 == 0 and y != 2:
                colour = shade("8d6a41", 1 + p.spread(0.04))
            else:
                colour = shade("c9a468", 1 + 0.06 * grain(x, y) + p.spread(0.025))
            p.put(x, y, colour)
    for x, y in (1, 1), (14, 1), (1, 14), (14, 14):
        p.put(x, y, "3f4a50")


@draws
def crafting_table_side(p):
    """Its tools hang on the side: a saw, and a hammer."""
    onto(p, "oak_planks")
    for x in range(SIZE):
        p.put(x, 0, shade("7a5333", 1.08))
        p.put(x, 1, shade("7a5333", 0.92))
        p.tone(x, 2, 0.8)
    for y in range(2, SIZE):
        for x in (0, 15):
            p.put(x, y, shade("7a5333", 0.98 + p.spread(0.04)))
    p.stamp(2, 4, ["hh....", "hHs...", "hhss..", ".sSs..", ".tsSs.", "..tss.", "...ts.", "....t."],
            {"h": "5b3a22", "H": "7b5233", "s": "b9c3c8", "S": "dbe2e5", "t": "7d888e"})
    p.stamp(9, 4, ["mMMm.", "mMMmn", "nnhnn", "..h..", "..h..", "..h..", "..h..", "..g.."],
            {"m": "8b969c", "M": "aeb8bd", "n": "667177", "h": "8a5f39", "g": "5b3a22"})


FURNACE = ["5d6063", "6a6e71", "777b7e", "84888b", "919598"]


def furnace_body(p):
    p.mottle(FURNACE[1:4], 0.15, 0.25, 0.12)
    rim(p, 1.13, 0.8)


@draws
def furnace_top(p):
    furnace_body(p)
    rim(p, 0.84, 1.08, 3)


@draws
def furnace_side(p):
    furnace_body(p)
    for x in range(1, 15):
        p.tone(x, 7, 0.78)
        p.tone(x, 8, 1.07)
    for x, y in (5, 1), (10, 9):
        for i in range(6):
            p.tone(x, y + i, 0.8)
            p.tone(x + 1, y + i, 1.06)


def furnace_front(mouth):
    def draw(p):
        furnace_body(p)
        # A slot for the draught above, and an arch over the fire.
        for x in range(4, 12):
            p.put(x, 3, "2b2d2f")
            p.tone(x, 4, 1.12)
        for y in range(7, 14):
            for x in range(3, 13):
                if y == 7 and x in (3, 4, 11, 12) or y == 8 and x in (3, 12):
                    continue
                p.put(x, y, "232426")
        for x in range(4, 12):
            p.tone(x, 6, 0.8)
        mouth(p)
        for x in range(3, 13):  # The grate.
            p.put(x, 14, "44484b" if x % 2 else "5a5f62")
    return draw


def embers(p):
    for x in range(3, 13):
        p.put(x, 13, p.pick(["322c2a", "3a3330"]))


def blaze(p):
    p.stamp(3, 8, ["...o..o...", "..oyo.oo..", "o.oyyooyo.", "ooyyywoyoo", "oyywwwyyyo", "ryywwwyyor"],
            {"o": "e0731c", "y": "f7b32e", "w": "ffef9e", "r": "b5400f"})


DRAWINGS.update(furnace_front=furnace_front(embers), burning_furnace_front=furnace_front(blaze))

CHEST_WOOD, CHEST_FRAME = "a5743c", "5f3f20"


def chest_boards(p, edges, seam=None):
    """Boards in a dark frame. The edges are the columns and rows of that frame."""
    left, right, top, bottom = edges
    grain = p.noise(3, 16)
    for y in range(SIZE):
        for x in range(SIZE):
            if x <= left or x >= right or y <= top or y >= bottom:
                colour = shade(CHEST_FRAME, 1 + p.spread(0.06) + 0.12 * (y == top or x == left))
            elif seam is not None and y in (seam, seam + 1):
                colour = shade(CHEST_FRAME, 0.72 if y == seam else 1.1)
            else:
                colour = shade(CHEST_WOOD, (0.9 if y % 4 == 3 else 1.02) * (1 + 0.08 * grain(x, y) + p.spread(0.03)))
            p.put(x, y, colour)


DRAWINGS.update(
    chest_top=lambda p: chest_boards(p, (1, 14, 1, 14)),
    chest_side=lambda p: chest_boards(p, (1, 14, 2, 15), 6),
    wide_chest_top=lambda p: chest_boards(p, (1, 99, 1, 14)),
    wide_chest_side=lambda p: chest_boards(p, (1, 99, 2, 15), 6),
)


@draws
def chest_latch(p):
    p.fill(lambda x, y: shade("c3cbd0", 1.12 - 0.09 * (y - 5) + p.spread(0.03)))


@draws
def glass(p):
    """Only its edges and a few reflections."""
    for i in range(SIZE):
        for x, y in (i, 0), (0, i), (i, 15), (15, i):
            p.put(x, y, "d3e8ec" if x == 0 or y == 0 else "aecdd4")
    for x, y, length in (3, 5, 3), (3, 8, 5), (10, 13, 3):
        p.line(x, y, 1, -1, ["eef9fb"] * length)


@draws
def cobbled_deepslate(p):
    stones, light = p.stones(11), p.levels(11)

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        if gap < 0.9:
            return step(0.5 + p.spread(0.4), ["2c2c30", "35353a"])
        return step(light[stone] - 0.09 * (dx + dy) + p.spread(0.06), ["434348", "4e4e54", "5a5a61", "66666d", "73737a"])
    p.fill(colour)


def bars(colours):
    """Cast metal: four bars side by side."""
    def draw(p):
        p.fill(lambda x, y: shade(colours[1], (1.07, 1.02, 0.98, 0.86)[y % 4] * (1 + p.spread(0.015))))
        for y, x in (0, 5), (4, 11), (8, 3), (12, 9):
            p.line(x, y, 1, 0, [colours[2]] * 4)
        rim(p, 1.12, 0.8)
    return draw


def facets(colours):
    """Cut stones, set side by side."""
    def draw(p):
        def colour(x, y):
            i, j = x % 8, y % 8
            if i in (0, 7) and j in (0, 7):
                return colours[0]
            if i + j < 4 or j == 0:
                return colours[3]
            if i + j > 11 or i == 7 or j == 7:
                return colours[0]
            return colours[2] if i + j < 8 else colours[1]
        p.fill(lambda x, y: shade(colour(x, y), 1 + p.spread(0.02)))
    return draw


def packed(colours, count, joint=0.72):
    """Lumps, pressed together."""
    def draw(p):
        lumps, light = p.stones(count), p.levels(count, 0.3, 0.8)

        def colour(x, y):
            lump, dx, dy, gap = lumps(x, y)
            tone = step(light[lump] - 0.08 * (dx + dy) + p.spread(0.08), colours)
            return shade(tone, joint) if gap < 0.8 else tone
        p.fill(colour)
        rim(p, 1.1, 0.86)
    return draw


DRAWINGS.update(
    coal_block=packed(["15171a", "1c1f22", "25292c", "32373b"], 13),
    iron_block=bars(["9aa1a4", "d5d9da", "f1f3f3"]),
    gold_block=bars(["b9801c", "f0c13a", "fdeb8f"]),
    copper_block=bars(["8f4a2f", "c56e4b", "e39a76"]),
    diamond_block=facets(["3fa9ad", "62cdce", "8de5e2", "d2f9f6"]),
    emerald_block=facets(["158a3f", "2bb458", "57d784", "b4f5c8"]),
    lapis_block=packed(["1d3579", "26479b", "3259b8", "4b74d2"], 18, 0.85),
    redstone_block=packed(["7d1012", "9c1617", "b92020", "d8372f"], 18, 0.85),
    raw_iron_block=packed(["8d6a56", "a98370", "c49f88", "dbbfa9"], 12),
    raw_copper_block=packed(["874a33", "aa5f42", "c97a57", "5c9a7d"], 12),
    raw_gold_block=packed(["a8741c", "cc9426", "e8b638", "f8d766"], 12),
)


def polished(name, strength=1.0):
    """The rock itself, ground smooth and with an edge."""
    def draw(p):
        onto(p, name)
        middle = [sum(colour[i] for colour in p.pixels.values()) / len(p.pixels) for i in range(3)]
        for at, colour in p.pixels.items():
            p.pixels[at] = tuple(part * 0.62 + mean * 0.38 for part, mean in zip(colour, middle)) + (OWN,)
        rim(p, 1.13, 0.8, share=strength)
    return draw


DRAWINGS.update(
    polished_granite=polished("granite"), polished_diorite=polished("diorite", 0.8), polished_andesite=polished("andesite"),
    polished_deepslate=polished("deepslate_top"), polished_blackstone=polished("blackstone", 1.3), polished_basalt_top=polished("basalt_top"),
)


@draws
def polished_basalt_side(p):
    onto(p, "basalt_side")
    for y in (0, 1, 14, 15):
        for x in range(SIZE):
            p.put(x, y, shade("5a5b60", 1.12 if y in (0, 14) else 0.86))


@draws
def quartz_top(p):
    p.mottle(["e4ded6", "eae5de", "f0ece6", "f5f2ee"], 0.2, 0.2, 0.08)
    rim(p, 1.03, 0.93)


@draws
def quartz_side(p):
    streaks = p.noise(8, 2)
    p.fill(lambda x, y: 0.55 + 0.35 * streaks(x, y) + p.spread(0.08), ["e2dcd4", "e9e4dd", "efebe5", "f4f1ec"])
    rim(p, 1.03, 0.93)


def masonry(colours, joint, high, wide, rough=0.12):
    """Bricks in rows, each shifted by half a brick. Every brick is lit from above."""
    def draw(p):
        fine, rows = p.noise(8), SIZE // high
        tones = [[p.spread(0.05) for _ in range(SIZE // wide + 1)] for _ in range(rows)]

        def colour(x, y):
            row, shift = y // high, wide // 2 * (y // high % 2)
            across, down = (x + shift) % wide, y % high
            if down == high - 1 or across == wide - 1:
                return shade(joint, 1 + p.spread(0.05))
            lit = 1.06 * (down == 0 or across == 0) or (0.93 if down == high - 2 or across == wide - 2 else 1)
            return shade(step(0.5 + rough * 3 * fine(x, y) + p.spread(rough), colours), lit * (1 + tones[row][(x + shift) % SIZE // wide]))
        p.fill(colour)
    return draw


DRAWINGS.update(
    stone_bricks=masonry(["7d8890", "87929a", "909aa1"], "5e686f", 8, 16),
    deepslate_bricks=masonry(["47474d", "515157", "5a5a61"], "2b2b2f", 8, 16),
    deepslate_tiles=masonry(["38383d", "414147", "4a4a50"], "222226", 4, 8),
    blackstone_bricks=masonry(["2c282f", "353037", "3e3840"], "18151b", 8, 16),
    end_stone_bricks=masonry(["d6d79d", "dee0a8", "e6e8b4"], "b1b17c", 4, 8, 0.08),
    quartz_bricks=masonry(["e8e3dc", "eeeae4", "f3f0eb"], "cfc8be", 8, 16, 0.06),
    nether_bricks=masonry(["34161b", "3f1b21", "4a2127"], "1c0b0f", 4, 8),
    bricks=masonry(["94503f", "a35a47", "b06651"], "b9ab9f", 4, 8),
)


@draws
def mossy_stone_bricks(p):
    onto(p, "stone_bricks")
    cushions, fine = p.stones(6), p.noise(8)
    for y in range(SIZE):
        for x in range(SIZE):
            _, mx, my, _ = cushions(x, y)
            far = math.hypot(mx, my) + 1.6 * fine(x, y) - 0.8 * (y % 8 == 7)
            if far < 1.7:
                p.put(x, y, step(0.75 - 0.13 * (mx + my) - 0.12 * far + p.spread(0.1), ["516a3a", "5e7a43", "6c894c", "7a9756"]))


@draws
def cracked_stone_bricks(p):
    onto(p, "stone_bricks")
    cracks(p, 0.66, 1.06, (2, 0, 0.6, 1, 4), (4, 4, -0.5, 1, 3), (11, 1, -0.7, 1, 5), (12, 9, 0.5, 1, 5), (3, 9, 1, 0.6, 5), (8, 12, -0.4, 1, 3))


@draws
def red_sandstone_top(p):
    p.mottle(["b4622c", "ba6830", "c06e35", "c6743a"], 0.25, 0.15, 0.08)


@draws
def red_sandstone_side(p):
    bend, fine = p.noise(4), p.noise(8, 16)
    layers = ["ba6830", "c2703a", "c2703a", "ba6830", "ad5d29", "b6652f", "ba6830", "c6743c",
              "c6743c", "ba6830", "a55724", "b2612c", "b2612c", "c06e36", "c06e36", "ad5d29"]
    p.fill(lambda x, y: shade(layers[(y + round(bend(x, y))) % SIZE], 1 + 0.02 * fine(x, y) + p.spread(0.012)))


def cut_stone(name):
    """A smooth face with a groove around the middle."""
    def draw(p):
        onto(p, name)
        rim(p, 1.07, 0.87)
        for i in range(3, 13):
            for x, y, tone in (i, 3, 0.86), (3, i, 0.86), (i, 12, 1.07), (12, i, 1.07):
                p.tone(x, y, tone)
    return draw


DRAWINGS.update(cut_sandstone=cut_stone("sandstone_top"), cut_red_sandstone=cut_stone("red_sandstone_top"))


@draws
def smooth_stone(p):
    p.mottle(["959da2", "9ba3a8", "a1a9ad", "a7afb3"], 0.2, 0.2, 0.08)
    rim(p, 1.08, 0.82)


# Wool, and what is made of it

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


@draws
def bookshelf(p):
    """Two boards with books, no two of the same size beside each other."""
    onto(p, "oak_planks")
    covers = ["8c3b2e", "3d5f7d", "5d6f36", "b08a3c", "6a4a78", "7d5a3c", "2f6a62", "9a5a2c", "4a4f6b", "a3473f"]
    for top in (1, 9):
        for x in range(1, 15):
            for y in range(top, top + 6):
                p.put(x, y, shade("38281a", 1 + p.spread(0.06)))
        x, before = 1, None
        while x < 15:
            wide, high = p.pick((1, 2, 2, 2, 3)), p.pick((4, 5, 5, 6))
            cover = p.pick([c for c in covers if c != before])
            before = cover
            wide = min(wide, 15 - x)
            for i in range(wide):
                for y in range(top + 6 - high, top + 6):
                    tone = (1.14 if i == 0 else 0.84 if i == wide - 1 and wide > 1 else 1) * (1.08 if y == top + 6 - high else 1)
                    p.put(x + i, y, shade(cover, tone + p.spread(0.03)))
            if wide > 1 and p.random() < 0.6:  # A title in gold.
                y = top + 8 - high
                for i in range(wide):
                    p.put(x + i, y, shade("d9b868", 1 - 0.14 * i))
            x += wide
            if p.random() < 0.18:
                x += 1  # Somebody is reading this one.


# Coloured clay, and the powder that water turns to stone

DRAWINGS.update({f"{name}_terracotta": terracotta(colour) for name, colour in {
    "magenta": "93566c", "light_blue": "726c8a", "lime": "6a7636", "pink": "a14f4f", "light_grey": "a59688", "cyan": "575b5b",
    "purple": "764657", "blue": "4b3c5b", "green": "4c532b", "black": "251710"}.items()})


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


# A few more

@draws
def kelp_block_top(p):
    """Dried leaves, folded and tied together with a band."""
    fold = p.noise(3, 16)
    p.fill(lambda x, y: (y % 4 + 0.6 * fold(x, y) + p.spread(0.5)) / 4, ["26331b", "2f3f21", "3a4c28", "465a30"])
    rim(p, 1.12, 0.78)
    for i in range(SIZE):
        for x, y in (i, 7), (i, 8), (7, i), (8, i):
            p.put(x, y, shade("7d8a4c", (1.08 if (x if y in (7, 8) else y) % 3 else 0.88) + p.spread(0.04)))


@draws
def kelp_block_side(p):
    p.fill(lambda x, y: (x * 0.3 + 1.7 * math.sin(y * 1.9 + x * 0.35) + 2 + p.spread(0.5)) % 4 / 4, ["26331b", "2f3f21", "3a4c28", "465a30"])
    rim(p, 1.12, 0.78)
    for y in range(SIZE):
        for x in (7, 8):
            p.put(x, y, shade("7d8a4c", (1.08 if y % 3 else 0.88) + p.spread(0.04)))


@draws
def cut_copper(p):
    """Four plates with a groove around each."""
    p.mottle(["b9653f", "c26d47", "cb764e", "d28057"], 0.16, 0.2, 0.12)
    for y in range(SIZE):
        for x in range(SIZE):
            if x % 8 == 7 or y % 8 == 7:
                p.tone(x, y, 0.74)
            elif x % 8 == 0 or y % 8 == 0:
                p.tone(x, y, 1.13)


@draws
def purpur(p):
    """Tiles of baked fruit, with a pale seam."""
    p.mottle(["a175a1", "a97ca9", "b184b1", "b98db9"], 0.2, 0.25, 0.12)
    for y in range(SIZE):
        for x in range(SIZE):
            if x % 8 == 0 or y % 8 == 0:
                p.tone(x, y, 1.12)
            elif x % 8 == 7 or y % 8 == 7:
                p.tone(x, y, 0.8)
            elif (x % 8 in (2, 5)) and (y % 8 in (2, 5)):
                p.tone(x, y, 0.88)


@draws
def quartz_pillar_side(p):
    """Flutes from top to bottom."""
    levels = [0.86, 0.95, 1.02, 1.05]
    p.fill(lambda x, y: shade("ebe6df", levels[x % 4] + p.spread(0.012)))
    for x in range(SIZE):
        p.tone(x, 0, 1.03)
        p.tone(x, 15, 0.93)


@draws
def quartz_pillar_top(p):
    p.fill(lambda x, y: shade("ebe6df", (0.88 if int(math.hypot(x - 7.5, y - 7.5) + 0.5) in (4, 7) else 1.0) + p.spread(0.012)))
    rim(p, 1.04, 0.86)


# The sheet

def table():
    """Every picture's name, with the shape and the tint of the first block that uses it."""
    pictures = {}
    for _, _, shape, tint, *names in lists.blocks():
        for name in filter(None, names):
            pictures.setdefault(name, (shape, tint))
    return pictures


def finish(name, shape, tint):
    """Draws a tile. Gives its pixels with whole numbers and the right alpha."""
    is_plant = shape in PLANTS or name in LOOSE_LEAVES
    p = Picture(name, wraps=not is_plant)
    DRAWINGS[name](p)
    pixels = {at: tuple(min(255, max(0, round(part))) for part in colour) for at, colour in p.pixels.items()}
    if len(pixels) < (1 if is_plant else SIZE * SIZE):
        sys.exit(f"{name} is not finished: it {'is empty' if is_plant else 'leaves holes in a solid block'}")
    if not is_plant:
        if tint == "PLAIN" and any(colour[3] == BIOME for colour in pixels.values()):
            sys.exit(f"{name} uses grey(), but its block has no tint in blocks.h")
        return pixels
    # Empty pixels take the colour of their neighbours: distant copies of the sheet mix
    # it in, and black would give far plants dark rims.
    known = {at: colour[:3] for at, colour in pixels.items()}
    while len(known) < SIZE * SIZE:
        grown = {}
        for x in range(SIZE):
            for y in range(SIZE):
                near = [known[at] for at in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if at in known]
                if near and (x, y) not in known:
                    grown[x, y] = tuple(sum(parts) // len(near) for parts in zip(*near))
        known.update(grown)
    return {at: colour + (DRAWN if at in pixels else 0,) for at, colour in known.items()}


def main():
    pictures = table()
    if not pictures:
        sys.exit("No blocks found in blocks.h. Has the form of its table changed?")
    missing = [name for name in pictures if name not in DRAWINGS]
    if missing:
        sys.exit(f"tools/art/draw_blocks.py has no drawing for: {', '.join(missing)}")
    sheet = Image.new("RGBA", (PER_ROW * SIZE, -(-len(pictures) // PER_ROW) * SIZE))
    for number, (name, (shape, tint)) in enumerate(pictures.items()):
        for (x, y), colour in finish(name, shape, tint).items():
            sheet.putpixel((number % PER_ROW * SIZE + x, number // PER_ROW * SIZE + y), colour)
    SHEET.parent.mkdir(exist_ok=True)
    sheet.save(SHEET)
    print(f"{len(pictures)} tiles in {SHEET.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
