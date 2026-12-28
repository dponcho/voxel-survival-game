"""Water, and what grows in the sea."""
from .brush import *  # noqa: F403


@draws
def water(p):
    swell, ripple = p.noise(3, 5), p.noise(4, 8)
    p.fill(lambda x, y: 0.5 + 0.3 * swell(x, y) + 0.4 * ripple(x, y), greys(0.85, 0.88, 0.905, 0.93, 0.965))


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
