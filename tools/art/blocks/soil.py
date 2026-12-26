"""Soil, and what lies or grows on it: turf, podzol, mycelium, moss, mud, snow."""
from .brush import *  # noqa: F403

SOIL = ["7f5a3b", "8a6242", "956b49", "9e7451", "a87d5a"]
SNOW = ["e0eaf4", "eaf1f8", "f2f7fb", "f9fcfe"]
LITTER = ["5a3c22", "674727", "754f2c", "83592f"]
MYCELIUM = ["655b69", "6f6573", "796f7d", "847a87"]


DRAWINGS["snow"] = plain(*SNOW)


@draws
def soil(p):
    p.mottle(SOIL, 0.06, 0.3, 0.14)
    for x, y in p.spots(12):
        p.tone(x, y, 1.07)
        p.tone(x, y + 1, 0.9)
    p.settle()


@draws
def coarse_soil(p):
    p.mottle(["77563c", "816046", "8c6a4e", "977658"])
    for i, (x, y) in enumerate(p.spots(16)):
        pebble, wide, high = ["958674", "8a7866", "9c8d79", "7d6b5b"][i % 4], 2 + (i % 5 == 0), 1 + (i % 3 == 0)
        for a in range(wide):
            for b in range(high):
                p.put(x + a, y + b, shade(pebble, 1.03 - 0.05 * a - 0.12 * b))
            p.tone(x + a, y + high, 0.85)
    p.settle()


@draws
def turf_top(p):
    patches = p.noise(4)
    p.fill(lambda x, y: grey(0.9 + 0.03 * patches(x, y) + p.spread(0.03)))
    for i, (x, y) in enumerate(p.spots(49)):
        dx, dy = DIRECTIONS[i % 4]
        for k in (0, 1):
            p.tone(x + k * dx, y + k * dy, (1.07, 0.92, 1.05)[i % 3])


@draws
def podzol_top(p):
    p.mottle(LITTER[:3], 0.2, 0.2)
    for i, (x, y) in enumerate(p.spots(49)):
        p.line(x, y, *p.pick(DIRECTIONS), [["8b5f35", "7b532e", "93693f", "573b20", "7b532e"][i % 5]] * (2 + i % 2))
    p.settle()


@draws
def mycelium_top(p):
    p.mottle(MYCELIUM, 0.2, 0.25, 0.12)
    for x, y in p.spots(9):
        p.line(x, y, *p.pick(DIRECTIONS), ["887e8b", "8f8592", "887e8b"])
    for x, y in p.spots(9):
        p.put(x, y, "978d99")
        p.tone(x, y + 1, 0.9)
    p.settle()


@draws
def turf_side(p):
    blades = [p.pick((0.86, 0.91, 0.95, 0.99)) for _ in range(SIZE)]
    fringe(p, lambda x, y, tip: grey((0.93 if y < 2 else blades[x]) - 0.1 * tip + p.spread(0.03)),
           [3, 5, 4, 3, 6, 4, 4, 3, 5, 3, 4, 6, 3, 5, 4, 3])


@draws
def powder_snow(p):
    """Loose flakes with small shadows between them, a little bluer than firm snow."""
    p.mottle(["e9f1f9", "f1f6fb", "f7fafd", "fcfdff"], 0.10, 0.22, 0.16)
    for x, y in p.places(13):
        x, y = int(x), int(y)
        p.put(x, y, "cfdeed")
        p.put(x + 1, y + (1 if p.random() < 0.5 else 0), "d9e5f1")
        p.put(x, y - 1, "ffffff")


@draws
def snowy_turf_side(p):
    drift = p.noise(4)
    fringe(p, lambda x, y, tip: step(0.75 + 0.3 * drift(x, y) - 0.6 * tip, SNOW),
           [4, 4, 5, 5, 4, 3, 3, 4, 5, 6, 5, 4, 4, 3, 4, 4])


@draws
def podzol_side(p):
    fringe(p, lambda x, y, tip: shade(p.pick(LITTER), 0.9 if tip else 1.05),
           [3, 4, 4, 3, 5, 4, 3, 3, 4, 5, 3, 4, 3, 4, 5, 3])


@draws
def mycelium_side(p):
    threads = p.noise(8)
    fringe(p, lambda x, y, tip: shade(step(0.55 + 0.4 * threads(x, y) + p.spread(0.1), MYCELIUM), 0.88 if tip else 1),
           [3, 3, 4, 5, 3, 4, 3, 4, 4, 3, 5, 3, 3, 4, 3, 4])


MOSS = ["50662a", "5b7230", "667e38", "728b41", "819a4d"]
MUD = ["39363b", "413e43", "49454b", "524e54"]


@draws
def moss(p):
    """A soft cushion of small tufts."""
    tufts, light, fine = p.stones(26), p.levels(26, 0.35, 0.7), p.noise(8)

    def level(x, y):
        tuft, dx, dy, gap = tufts(x, y)
        return light[tuft] - 0.07 * (dx + dy) - 0.22 * (gap < 0.6) + 0.15 * fine(x, y) + p.spread(0.07)
    p.fill(level, MOSS)
    p.settle()


@draws
def mud(p):
    p.mottle(MUD, 0.14, 0.26, 0.1)
    for i, (x, y) in enumerate(p.spots(9)):  # It shines where it is wet.
        p.line(x, y, *DIRECTIONS[i % 2], ["545057", "5b575e", "524e55"][:2 + i % 2])
        p.tone(x, y + 1, 0.94)
    p.settle(0.5)


@draws
def rooted_soil(p):
    soil(p)
    for x, y, dx, dy, length in ((1, 2, 1, 0.45, 5), (9, 0, 0.4, 1, 5), (4, 8, 0.5, 1, 4), (13, 7, -1, 0.5, 5),
                                 (10, 13, 1, 0.3, 4), (14, 3, 0.2, 1, 2), (6, 5, 1, -0.4, 2), (1, 12, 1, -0.5, 3)):
        for i in range(length):
            a, b = math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5)
            p.put(a, b, ["b48a66", "c29a76", "ad8360"][(i + x) % 3])
            p.tone(a, b + 1, 0.9)
    p.settle(0.4)
