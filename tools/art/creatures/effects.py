"""Arrows and flames."""
from .brush import *  # noqa: F403


@draws("arrow_shaft", "arrow_head", "arrow_fletch_flat", "arrow_fletch_tall")
def arrow(b):
    if b.name == "ARROW_SHAFT":
        b.fill(["734f2a", "8f6737"], 1.5)
    elif b.name == "ARROW_HEAD":
        b.fill(["7d858b", "a4adb3", "c9d0d4"], 1.5)
    else:
        for side in b.all:
            for x in range(side.wide):
                for y in range(side.high):
                    side.put(x, y, b.dice.choice(["e6e2d6", "d2cdbd"]) if (x + y) % 3 else "a8332c")


@draws("flame_1", "flame_2", "flame_3", "flame_4")
def flame(b):
    dice = random.Random(b.name)
    tongues = [(dice.uniform(0, 16), dice.uniform(1.6, 3.4), dice.uniform(7, 15)) for _ in range(9)]
    for side in (b.front, b.back):
        for x in range(side.wide):
            for y in range(side.high):
                up = side.high - y
                heat = max((1 - up / high) * 1.25 - abs((x + 0.5 - middle + 8) % 16 - 8) / wide * (0.45 + 0.75 * up / high) for middle, wide, high in tongues)
                if heat > 0.02 and up > 0:
                    side.put(x, y, ["dc4310", "f7781a", "ffae2e", "ffdc6a", "fff4bc"][min(int(heat * 6), 4)], GLOWS)
