"""Frames of End portals, rods that shine, chests that are the same everywhere, and what grows and stands in fortresses."""
from .brush import *  # noqa: F403
from .masonry import masonry

DEEP, BRASS = ["1f1b38", "28234a", "332c5c", "40386f"], ["8a7434", "b1974a", "d3ba67", "efdc98"]
# An eye with a slit. It looks out of its frame, and one carries it: tools/art/ender.py draws the same.
EYE = """
.oooo.
ollmmo
olkkmo
omkkdo
ommddo
.oooo.
""".split()
EYE_TONES = {"o": "1c3a3f", "l": "c6f7d4", "m": "6fd8b4", "d": "2f9a8d", "k": "0c1420"}


def frame_top(p):
    """A dark slab with a border of brass, and a socket in its middle."""
    p.mottle(DEEP, 0.2, 0.25, 0.12)
    rim(p, 1.25, 0.75)
    for i in range(2, 14):
        for x, y in (i, 2), (i, 13), (2, i), (13, i):
            p.put(x, y, step(0.62 - 0.03 * (x + y - 15) + p.spread(0.12), BRASS))
    for x, y in (1, 1), (14, 1), (1, 14), (14, 14):
        p.put(x, y, BRASS[2])
    for i in range(4, 12):  # The rim of the socket.
        for x, y, light in (i, 4, 0.7), (4, i, 0.75), (i, 11, 1.7), (11, i, 1.6):
            p.tone(x, y, light)


@draws
def end_frame_top(p):
    frame_top(p)
    for x in range(5, 11):
        for y in range(5, 11):
            p.put(x, y, mix("07060d", "17132a", max(abs(x - 7.5), abs(y - 7.5)) / 3))


@draws
def end_frame_filled(p):
    frame_top(p)
    p.stamp(5, 5, EYE, EYE_TONES)
    for x, y in (5, 5), (10, 5), (5, 10), (10, 10):
        p.put(x, y, "0a0813")


@draws
def end_frame_side(p):
    """End stone that carries the dark slab. The uppermost three rows are never seen."""
    onto(p, "end_stone")
    drops = p.noise(4)
    for x in range(SIZE):
        edge = 6 + round(1.4 * drops(x, 3) + 0.6)
        for y in range(edge + 1):
            p.put(x, y, step(0.5 + p.spread(0.3), DEEP))
        p.put(x, 3, step(0.6 + p.spread(0.15), BRASS))
        p.tone(x, edge + 1, 0.72)
    for x in 3, 8, 13:  # Runes.
        for a, b in (0, 0), (0, 1), (1 if x != 8 else -1, 1):
            p.put(x + a, 4 + b, "9ff0de")


@draws
def end_rod(p):
    """Its outermost pixels are the foot and the tip."""
    p.fill(lambda x, y: mix("fff6ea", "f0dcf6", min(1, 0.12 * min(abs(x - 7.5), abs(y - 7.5)) + abs(p.spread(0.12)))))
    for i in range(SIZE):
        for x, y in (i, 0), (i, 15), (0, i), (15, i):
            p.put(x, y, shade("8d80a8", 1 + p.spread(0.08)))


def chest(p, top):
    for y in range(SIZE):
        for x in range(SIZE):
            edge = x <= 1 or x >= 14 or y <= (1 if top else 2) or y >= (14 if top else 15)
            p.put(x, y, shade(step(0.5 + p.spread(0.35), ["15121f", "1d1930", "272140"]), 1.35 if edge else 1))
    if top:
        for i in range(4, 12):  # A star of brass on its lid.
            p.put(i, i, BRASS[1 + (i < 8)])
            p.put(15 - i, i, BRASS[1 + (i < 8)])
        for x, y in (7, 7), (8, 7), (7, 8), (8, 8):
            p.put(x, y, "9ff0de")
    else:
        for x in range(SIZE):
            p.put(x, 6, "3fae9f" if x % 3 else "9ff0de")
            p.put(x, 7, "0c0a14")


DRAWINGS.update(
    ender_chest_top=lambda p: chest(p, True),
    ender_chest_side=lambda p: chest(p, False),
    ender_chest_latch=lambda p: p.fill(lambda x, y: shade("d3ba67", 1.12 - 0.09 * (y - 5) + p.spread(0.04))),
    red_nether_bricks=masonry(["54161a", "661c1f", "782527"], "290b0e", 4, 8),
)


def wart(step_number):
    """Knobs on short stems. They grow higher and wider."""
    high, wide = ((5, 1.3), (9, 1.9), (13, 2.5))[step_number]

    def draw(p):
        p.wraps = False
        for foot, share in ((3, 0.8), (8, 1.0), (12, 0.7), (6, 0.45), (10, 0.55)):
            tall = max(3, round(high * share))
            for n in range(tall):
                p.put(foot, 15 - n, "5a1c1c" if n % 2 else "7a2a24")
            r = wide * (0.7 + 0.3 * share)
            for x in range(SIZE):
                for y in range(SIZE):
                    a, b = x - foot, y - (15 - tall)
                    if a * a + b * b * 1.5 <= r * r + 0.4:
                        p.put(x, y, step(0.55 - 0.16 * (a + b) + p.spread(0.12), ["5e1216", "8a1d20", "b3302d", "d65a48"]))
    return draw


for number in range(3):
    DRAWINGS[f"nether_wart_{number}"] = wart(number)
