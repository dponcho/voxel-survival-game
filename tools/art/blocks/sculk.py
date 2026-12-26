"""Sculk: a skin over the deepest caves, nearly black, with a glimmer in it."""
from .brush import *  # noqa: F403


SCULK = ["06141b", "0a1c25", "0e2630", "13303b"]
GLIMMER = ["17525e", "23808a", "3fb6b4", "7fe3d4"]
IVORY = ["8f8f7e", "b4b19c", "d0ccb6", "e6e2cf"]


def glimmers(p, places):
    """Lone lights, each with a faint glow around it."""
    for i, (x, y) in enumerate(places):
        for dx, dy in (1, 0), (-1, 0), (0, 1), (0, -1):
            if (i + dx + 2 * dy) % 3:
                p.put(x + dx, y + dy, GLIMMER[0])
        p.put(x, y, GLIMMER[1 + i % 3])


@draws
def sculk(p):
    pores, light, fine = p.stones(16), p.levels(16, 0.35, 0.75), p.noise(8)

    def level(x, y):
        pore, dx, dy, gap = pores(x, y)
        return light[pore] - 0.05 * (dx + dy) - 0.3 * (gap < 0.6) + 0.2 * fine(x, y) + p.spread(0.06)
    p.fill(level, SCULK)
    p.settle(0.5)
    glimmers(p, p.spots(7))


@draws
def sculk_sensor_top(p):
    """A shallow bowl. Its four feelers grow out of the bright spots."""
    sculk(p)
    for y in range(SIZE):
        for x in range(SIZE):
            far = max(abs(x - 7.5), abs(y - 7.5))
            if far > 7:
                p.put(x, y, step(0.5 + p.spread(0.4), ["143843", "1a4651", "20545e"]))
            elif 3 < far < 4:
                p.put(x, y, SCULK[0])
            elif far < 3:
                p.put(x, y, step(0.9 - 0.25 * far + p.spread(0.15), ["17525e", "1d6974", "23808a", "2f9a9f"]))
    for x, y in (3, 3), (12, 3), (3, 12), (12, 12):
        p.put(x, y, GLIMMER[3])
        for dx, dy in (1, 0), (-1, 0), (0, 1), (0, -1):
            p.put(x + dx, y + dy, GLIMMER[1])


# These two blocks are half as high as a cube, so only the lower half of their sides shows.

@draws
def sculk_sensor_side(p):
    sculk(p)
    top = SIZE // 2
    for x in range(SIZE):
        p.put(x, top, step(0.5 + p.spread(0.4), ["1a4651", "20545e", "276a72"]))
        p.put(x, top + 1, SCULK[0])


@draws
def sculk_shrieker_side(p):
    """Pale teeth around the rim."""
    sculk(p)
    for x, tooth in enumerate((3, 4, 2, 0, 0, 3, 4, 3, 0, 2, 4, 3, 0, 0, 2, 4)):
        for y in range(tooth):
            p.put(x, SIZE // 2 + y, step(0.95 - 0.22 * y + p.spread(0.1), IVORY))


@draws
def sculk_shrieker_top(p):
    """A mouth in a ring of bone."""
    fine = p.noise(8)

    def colour(x, y):
        across, down = abs(x - 7.5), abs(y - 7.5)
        far = (across ** 3 + down ** 3) ** (1 / 3)
        if far > 5.2:
            tooth = math.cos(8 * math.atan2(y - 7.5, x - 7.5)) > 0.2 or far > 6.6
            return step((0.75 if tooth else 0.3) + 0.2 * fine(x, y) - 0.03 * (x + y - 15) + p.spread(0.06), IVORY)
        return step(1 - far / 5.4 + p.spread(0.12), [SCULK[0], SCULK[1], GLIMMER[0], "1d6974", GLIMMER[1]])
    p.fill(colour)


@draws
def sculk_catalyst_top(p):
    """Bone that has pushed up through the sculk."""
    sculk(p)
    lumps, light = p.stones(5), p.levels(5, 0.6, 0.85)
    for y in range(SIZE):
        for x in range(SIZE):
            lump, dx, dy, gap = lumps(x, y)
            if gap > 1.7:
                p.put(x, y, step(light[lump] - 0.06 * (dx + dy) + p.spread(0.1), IVORY))


@draws
def sculk_catalyst_side(p):
    sculk(p)
    crown = [4, 5, 5, 3, 2, 3, 5, 6, 6, 4, 3, 2, 4, 5, 3, 3]
    for x, deep in enumerate(crown):
        for y in range(deep):
            p.put(x, y, step(0.9 - 0.13 * y + p.spread(0.12), IVORY))
        p.put(x, deep, SCULK[0])


@draws
def sculk_vein(p):
    """Arms that creep over the ground, from tile to tile."""
    p.wraps = True
    for start in p.places(5):
        first = 2 * math.pi * p.random()
        for arm in range(3):
            (x, y), turn = start, first + 2 * math.pi * arm / 3
            for k in range(7):
                for wide in range(1 + (k < 4)):
                    tone = step(0.7 - 0.35 * wide + p.spread(0.3), SCULK)
                    p.put(math.floor(x + 0.5) + wide, math.floor(y + 0.5), tone)
                turn += p.spread(0.6)
                x, y = x + math.cos(turn), y + math.sin(turn)
    net = list(p.pixels)
    for i in range(10):
        p.put(*p.pick(net), GLIMMER[1 + i % 3])
