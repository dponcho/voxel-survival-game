"""Ores, crystals, and blocks of metal and gems."""
from .brush import *  # noqa: F403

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
