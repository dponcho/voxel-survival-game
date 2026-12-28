"""Mushroom caps, pumpkin, melon, cactus and the nest of bees."""
from .brush import *  # noqa: F403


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


STRAW = ["9c6a26", "bf8733", "d5a045", "e5b75a", "f1cd78"]


@draws
def bee_nest(p):
    """Rolls of dry grass above each other, with a way in."""
    fine = p.noise(8, 4)
    rolls = [0.5, 0.85, 0.65, 0.05, 0.55, 0.9, 0.7, 0.05, 0.55, 0.85, 0.65, 0.05, 0.5, 0.8, 0.6, 0.02]
    p.fill(lambda x, y: rolls[y] + 0.14 * fine(x, y) - 0.12 * (x in (0, 15)) + p.spread(0.05), STRAW)
    p.stamp(4, 6, [".rrrrrr.", "rkkkkkkr", "rkddddkr", "rkddddkr", ".rrrrrr."], {"r": "80531d", "k": "4a2c12", "d": "2a170b"})


@draws
def bee_nest_top(p):
    fine = p.noise(8)
    p.fill(lambda x, y: 0.05 if int(max(abs(x - 7.5), abs(y - 7.5))) % 3 == 2 else 0.65 + 0.15 * fine(x, y) + p.spread(0.06), STRAW)
