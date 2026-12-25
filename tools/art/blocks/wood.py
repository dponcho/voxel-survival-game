"""Bark, sawn ends, planks and the roots of mangroves."""
from .brush import *  # noqa: F403

# The first tone is that of the furrows.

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
    DRAWINGS["mud"](p)
    tangle(p, SIDE_ROOTS, shades("5b4639", 0.8, 0.95, 1.1))


@draws
def muddy_roots_top(p):
    """Cut ends of roots, with mud between them."""
    DRAWINGS["mud"](p)
    for i, (x, y) in enumerate(p.spots(9)):
        big = i % 3 != 1
        p.stamp(x, y, [".ab.", "acdb", "bddb", ".bb."] if big else ["ab", "bb"],
                {"a": "6b5242", "b": "4b382c", "c": "8a6b52", "d": "7a5d48"})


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
