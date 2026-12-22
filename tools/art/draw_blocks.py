"""Draws the pictures of all blocks into game/art/blocks.png.

The pictures and their order come from native/sandbox_world/core/blocks.h. To add
one, name it there and draw it here: write a function with its name and mark it
with @draws, add a line to one of the lists that share a function, or add a map of
letters to the flowers.

All of it is original work, drawn from what the materials look like.
Run it with: python3 tools/art/draw_blocks.py
"""
import math
from pathlib import Path
import random
import re
import sys

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
BLOCKS = ROOT / "native/sandbox_world/core/blocks.h"
SHEET = ROOT / "game/art/blocks.png"
SIZE = 16
PER_ROW = 16
# A cube's alpha says who colours the pixel: the picture alone, or the picture times
# the biome's colour. A plant's alpha says whether there is anything at all.
OWN, BIOME, DRAWN = 128, 255, 255
PLANTS = {"PLANT", "TALL_PLANT", "VINE", "COVER"}  # The lily pad is a cover. Snow counts as the block it is first.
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


def fringe(p, colour, depths):
    """Hangs over the soil from the block's upper edge, this deep in each column."""
    below = Picture("soil")
    soil(below)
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

@draws
def stone(p):
    p.mottle(["7b868e", "818c94", "869199", "8c979e", "939da3"], 0.15, 0.3, 0.12)
    for x, y, dx, dy, length in ((1, 3, 1, 0.3, 6), (11, 5, 0.3, 1, 5), (13, 13, 1, -0.4, 5), (5, 9, 0.5, 1, 5),
                                 (8, 1, 1, 0.5, 3)):
        for i in range(length):  # Cracks, with light on the lower lip.
            a, b = math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5)
            p.tone(a, b, 0.89)
            p.tone(a + (dy > dx), b + (dx >= dy), 1.03)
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


@draws
def end_stone(p):
    p.mottle(["d2d49c", "d9dba4", "e0e1ac", "e7e7b5"], 0.2, 0.25, 0.12)
    for i, (x, y) in enumerate(p.spots(16)):
        wide, high = ((2, 1), (1, 1), (2, 2), (3, 1))[i % 4]
        for a in range(wide):
            for b in range(high):
                p.put(x + a, y + b, "c6c790" if b else "babb85")
            p.tone(x + a, y + high, 1.04)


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
    birch_leaves=leaves(["+./oo", "+o/.-", ".+/oo"],
                        ["668f44", "78a34f", "87b25b", "97c069", "a8cf7a"], 22, 30, 0.3, 0.5),
    spruce_leaves=leaves(["+../.o./..-", "+/o/-", "+o-", "..-/.o./+.."],
                         ["274339", "2c4d41", "335749", "3a6151", "456e5c"], 24, 34, 0.2, 0.3),
)


# Wood: the bark, then the sawn end. The first tone is that of the furrows.

OAK = ["4a392b", "624b37", "6c533d", "765c45", "806650"]
DARK_OAK = ["2a1d14", "3a2a1d", "433123", "4c392a", "554131"]
ACACIA = ["4f4a45", "655f59", "706963", "7a736c", "857d75"]
JUNGLE = ["453a22", "594d2e", "655836", "70633e", "7b6e47"]
SPRUCE = ["2f2218", "402f21", "4a3828", "54402f", "5f4a37"]
BIRCH = ["cbc9c0", "d9d7cf", "e4e3dc", "edece7"]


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
DRAWINGS.update(
    dandelion=coloured(MAPS["dandelion"], Y="ffdc45", y="f8c62b", o="d99b1e"),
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


# The sheet

def table():
    """Every picture's name, with the shape and the tint of the first block that uses it."""
    pictures = {}
    for line in re.findall(r"^\s*X\(.*", BLOCKS.read_text(encoding="utf-8"), re.M):
        row = re.match(r'\s*X\(\w+, "[^"]*", (\w+), (\w+), "(\w*)", "(\w*)", "(\w*)", \d+\)', line)
        if not row:  # Skipping it would shift the numbers of all later pictures.
            sys.exit(f"tools/art/draw_blocks.py cannot read this line of blocks.h: {line.strip()}")
        shape, tint, *names = row.groups()
        for name in filter(None, names):
            pictures.setdefault(name, (shape, tint))
    return pictures


def finish(name, shape, tint):
    """Draws a tile. Gives its pixels with whole numbers and the right alpha."""
    is_plant = shape in PLANTS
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
        sys.exit(f"No blocks found in {BLOCKS}. Has the form of its table changed?")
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
