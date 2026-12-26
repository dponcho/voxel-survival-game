"""Sand, clay, gravel, sandstone and baked clay."""
from .brush import *  # noqa: F403


def terracotta(colour):
    return plain(*shades(colour, 0.945, 0.98, 1.01, 1.04))


DRAWINGS.update(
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


DRAWINGS.update({f"{name}_terracotta": terracotta(colour) for name, colour in {
    "magenta": "93566c", "light_blue": "726c8a", "lime": "6a7636", "pink": "a14f4f", "light_grey": "a59688", "cyan": "575b5b",
    "purple": "764657", "blue": "4b3c5b", "green": "4c532b", "black": "251710"}.items()})
