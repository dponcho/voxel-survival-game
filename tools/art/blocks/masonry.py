"""Polished, cut and laid stone, bricks, copper plates."""
from .brush import *  # noqa: F403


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
