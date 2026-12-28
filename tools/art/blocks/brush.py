"""Shared by all families: colours, the class Picture, and motifs that more than one of them uses."""
import math
import random

SIZE = 16


# A cube's alpha says who colours the pixel: the picture alone, or the picture times
# the biome's colour. A plant's alpha says whether there is anything at all.
OWN, BIOME, DRAWN = 128, 255, 255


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


# Motifs

DIRECTIONS = [(1, 0), (0, 1), (1, 1), (1, -1)]


def fringe(p, colour, depths, ground="soil"):
    """Hangs over the ground from the block's upper edge, this deep in each column."""
    below = Picture(ground)
    DRAWINGS[ground](below)
    p.pixels.update(below.pixels)
    for x, depth in enumerate(depths):
        for y in range(depth):
            p.put(x, y, colour(x, y, y == depth - 1))
        p.tone(x, depth, 0.8)


def plain(*colours):
    """Loose or smooth: a few tones so close that it stays calm."""
    return lambda p: p.mottle(colours, 0.18, 0.28, 0.14)


def cracks(p, dark, light, *places):
    """Each starts at x and y, and has light on its lower lip."""
    for x, y, dx, dy, length in places:
        for i in range(length):
            a, b = math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5)
            p.tone(a, b, dark)
            p.tone(a + (dy > dx), b + (dx >= dy), light)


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


def strands(p, places, colours):
    """Stems that wind down the whole tile, so that they join up from block to block."""
    p.wraps = True
    for x, turn, reach in places:
        for y in range(SIZE):
            p.put(x + round(reach * math.sin((y + turn) * math.pi / 8)), y, colours[y // 2 % 2])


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
