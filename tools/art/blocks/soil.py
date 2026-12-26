"""Soil, and what lies or grows on it: turf, podzol, mycelium, moss, mud, snow."""
from .brush import *  # noqa: F403

SOIL = ["714d40", "805744", "8b6046", "976b49", "a47a54", "ad865e"]
SNOW = ["cfdff0", "dce8f6", "e6f0fa", "f0f6fc", "f9fbfc", "fffffc"]
LITTER = ["51382b", "61432b", "6e4b2d", "7e572f", "90663a", "a47b48"]
MYCELIUM = ["584f62", "64596c", "706478", "7d7080", "8d808e", "a0939b"]


@draws
def snow(p):
    """Shallow hollows with a rolled, bright lip."""
    drifts, scallops = p.noise(4), p.noise(7)

    def drift(x, y):
        height = drifts(x, y) + 0.5 * scallops(x, y)
        return 0.54 + 0.47 * height + 0.14 * (0.12 < height < 0.4)
    p.fill(drift, SNOW)
    p.settle(0.85)


@draws
def soil(p):
    """Interlocking clods of earth with small chips in the gaps."""
    clods, clay, grit = p.stones(24), p.levels(24, 0.28, 0.72), p.noise(6)

    def crumb(x, y):
        clod, _, _, gap = clods(x, y)
        return clay[clod] + 0.26 * grit(x, y) - 0.10 * (gap < 0.32)
    p.fill(crumb, SOIL)
    p.settle(0.6)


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
    """Short, bent blades in patches. No long strokes to line up across a field."""
    blades = greys(0.75, 0.81, 0.86, 0.91, 0.96, 1)
    tufts, light, tips = p.stones(22), p.levels(22, 0.29, 0.82), p.noise(6)
    p.fill(lambda x, y: light[tufts(x, y)[0]] + 0.28 * tips(x, y), blades)
    for x, y, tuft in ((1, 2, ".ll/l.."), (9, 1, "dd./.ll"), (5, 6, "l./ll/.l"),
                       (12, 9, "..l/dll"), (2, 11, "dd/l."), (8, 14, "ll./.l.")):
        p.stamp(x, y, tuft.split("/"), {"l": blades[5], "d": blades[1]})
    p.settle(0.75)


@draws
def podzol_top(p):
    """Curled bark and bundles of fallen needles in rich humus."""
    mulch, chips = p.noise(5), p.noise(9)
    p.fill(lambda x, y: 0.37 + 0.47 * mulch(x, y) + 0.22 * chips(x, y), LITTER)
    bark = {"d": LITTER[0], "m": LITTER[2], "l": LITTER[4], "t": LITTER[5]}
    for x, y, litter in ((0, 1, "ttm/..ll"), (7, 0, "m./ml/.l/.t"), (12, 5, ".mm/llt/d.."),
                         (4, 5, "..d/.lm/ttm"), (0, 9, "ll./.lm/..m"), (8, 11, ".lt/ll./d.."),
                         (13, 13, "ml../.llt"), (4, 14, "dm./.mm")):
        p.stamp(x, y, litter.split("/"), bark)
    p.settle(0.6)


@draws
def mycelium_top(p):
    """Pale, forked threads running through a cooler bed."""
    mat, spores = p.noise(5), p.noise(8)
    p.fill(lambda x, y: 0.47 + 0.29 * mat(x, y) + 0.14 * spores(x, y), MYCELIUM)
    hyphae = dict(zip("mlt", MYCELIUM[3:]))
    for x, y, fork in ((1, 2, "m..t../.lll../..m.ll/...m.."), (11, 3, "..m/.tl/ll./.l./.m."),
                       (5, 9, "...m../..l.../ltllm./....lm"), (13, 13, "..mlm/mll../..l../..t..")):
        p.stamp(x, y, fork.split("/"), hyphae)
    p.settle(0.6)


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


MOSS = ["425b32", "506932", "5e7835", "6b843b", "7a9143", "8fa552"]
MUD = ["39363b", "413e43", "49454b", "524e54"]


@draws
def moss(p):
    """Plump little cushions. Light catches the tips, not a particular side."""
    tufts, light, fine = p.stones(19), p.levels(19, 0.46, 0.78), p.noise(6)

    def level(x, y):
        tuft, dx, dy, gap = tufts(x, y)
        return light[tuft] - 0.062 * (dx * dx + dy * dy) + 0.24 * fine(x, y) + 0.10 * (gap > 1.6)
    p.fill(level, MOSS)
    p.settle(0.65)


@draws
def mud(p):
    p.mottle(MUD, 0.14, 0.26, 0.1)
    for i, (x, y) in enumerate(p.spots(9)):  # It shines where it is wet.
        p.line(x, y, *DIRECTIONS[i % 2], ["545057", "5b575e", "524e55"][:2 + i % 2])
        p.tone(x, y + 1, 0.94)
    p.settle(0.5)


@draws
def rooted_soil(p):
    onto(p, "soil")
    for x, y, dx, dy, length in ((1, 2, 1, 0.45, 5), (9, 0, 0.4, 1, 5), (4, 8, 0.5, 1, 4), (13, 7, -1, 0.5, 5),
                                 (10, 13, 1, 0.3, 4), (14, 3, 0.2, 1, 2), (6, 5, 1, -0.4, 2), (1, 12, 1, -0.5, 3)):
        for i in range(length):
            a, b = math.floor(x + dx * i + 0.5), math.floor(y + dy * i + 0.5)
            # A thicker root at the fork, tapering to a single warm thread.
            if i < length // 2:
                p.put(a + (dy == 1), b + (dx == 1), "ac8059")
            p.put(a, b, "bd946b" if i < length - 1 else "ad8360")
    p.settle(0.4)
