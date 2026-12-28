"""The blaze: a fire behind a mask of dark iron, with slabs of a fortress that turn around it."""
from .brush import *  # noqa: F403

FIRE = ["a83210", "d9541a", "f58426", "ffb544", "ffe08a"]


def shines(b):
    for side in b.all:
        for x in range(side.wide):
            for y in range(side.high):
                if b.sheet.getpixel((side.left + x, side.top + y))[3]:
                    side.put(x, y, side.get(x, y), GLOWS)


@draws("blaze_core")
def blaze_core(b):
    b.fill(FIRE, 1.9, 0.6, 0.3)
    for side in b.around:  # Hottest in the middle.
        for x in range(side.wide):
            for y in range(side.high):
                off = max(abs(x - side.wide / 2 + 0.5) / side.wide, abs(y - side.high / 2 + 0.5) / side.high) * 2
                side.put(x, y, mix("fff2b8", side.get(x, y), min(1, 0.25 + off)))
    shines(b)


@draws("blaze_crown", "blaze_tail")
def blaze_flames(b):
    """Tongues that end at different heights. A tail burns downwards."""
    for side in (b.top, b.bottom):
        for x in range(side.wide):
            for y in range(side.high):
                side.cut(x, y)
    for side in b.around:
        for x in range(side.wide):
            long = side.high * b.dice.uniform(0.35, 1.0)
            for y in range(side.high):
                up = side.high - 1 - y if b.name == "BLAZE_CROWN" else y
                if up > long:
                    side.cut(x, y)
                else:
                    level = min(max(1 - up / side.high + b.dice.uniform(-0.12, 0.12), 0), 0.999)
                    side.put(x, y, FIRE[int(level * len(FIRE))], GLOWS)


@draws("blaze_mask")
def blaze_mask(b):
    b.fill(["2b2426", "383032", "473d3e", "584c4b"], 2, 1, 0.3)
    # Two slits and a grate, with the fire behind them.
    b.front.rows("h....h .h..h. ff..ff .f..f. ..gg.. .g..g.", {"h": "6f605c", "f": "*ffd76a", "g": "*f07a24"})
    for side in (b.right, b.left):
        for y in range(side.high):
            side.tone(0, y, 0.75)


@draws("blaze_plate")
def blaze_plate(b):
    b.fill(["2d171b", "3a1e23", "4a272c", "5a3036"], 2.2, 1, 0.3)
    for side in (b.front, b.back):  # Three courses of bricks, red hot at the edges that broke.
        for y in (2, 5):
            for x in range(side.wide):
                side.tone(x, y, 0.55)
        for y, x in ((0, 2), (1, 2), (3, 1), (4, 1), (3, 4), (4, 4), (6, 2), (7, 2)):
            side.tone(x, y, 0.55)
        side.rows("*....".replace("*", "o") + " ..... ..... ..... ..... ..... ....o ...oo", {"o": "*e0581c"})
        side.cut(side.wide - 1, 0)
        side.cut(0, side.high - 1)
