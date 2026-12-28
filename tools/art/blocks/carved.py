"""Stone with something cut into it, bricks that have cracked, and pillars."""
from .brush import *  # noqa: F403


def carve(p, rows, x=0, y=0, deep=0.72, bright=1.16):
    """Cuts what is marked with # into the stone. Its upper edges lie in shadow, and light falls on the lower ones."""
    marks = {(x + i, y + j) for j, row in enumerate(rows) for i, letter in enumerate(row) if letter == "#"}
    for a, b in marks:
        p.tone(a, b, deep if (a, b - 1) not in marks else 0.84)
    for a, b in marks:
        if (a, b + 1) not in marks and b + 1 < SIZE:
            p.tone(a, b + 1, bright)


def smooth(p, colours, edge=1.0):
    p.mottle(colours, 0.16, 0.22, 0.1)
    rim(p, 1.12, 0.8, share=edge)


@draws
def chiseled_stone_bricks(p):
    """A small cairn, stone upon stone, in a frame."""
    smooth(p, ["7d8890", "87929a", "909aa1"])
    carve(p, ["############", "#..........#", "#....##....#", "#...####...#", "#..........#", "#...####...#", "#..######..#", "#..........#", "#..######..#", "#.########.#", "#..........#", "############"], 2, 2)


def sun(p, name):
    """The sun over three dunes, between two bands."""
    onto(p, name)
    for x in range(SIZE):
        for y, tone in (0, 1.08), (2, 0.78), (13, 0.78), (15, 0.86):
            p.tone(x, y, tone)
    carve(p, [".....####.....", "....######....", "...########...", "..............", "#..##.....##..", "##....####..##", "....##....##..", "..##........##"], 1, 4)


DRAWINGS.update(chiseled_sandstone=lambda p: sun(p, "sandstone_top"), chiseled_red_sandstone=lambda p: sun(p, "red_sandstone_top"))


@draws
def chiseled_quartz_side(p):
    """Two steps that wind into each other."""
    onto(p, "quartz_top")
    carve(p, ["##########", "#........#", "#.######.#", "#.#....#.#", "#.#.##.#.#", "#.#..#.#.#", "#.####.#.#", "#......#.#", "########.#", "..........", ], 3, 3, 0.8, 1.04)


@draws
def chiseled_quartz_top(p):
    onto(p, "quartz_top")
    carve(p, ["############", "#..........#", "#.########.#", "#.#......#.#", "#.#......#.#", "#.#..##..#.#", "#.#..##..#.#", "#.#......#.#", "#.#......#.#", "#.########.#", "#..........#", "############"], 2, 2, 0.8, 1.04)


@draws
def chiseled_deepslate(p):
    """An eye that never closes."""
    smooth(p, ["4a4a50", "535359", "5c5c63"])
    carve(p, ["############", "#..........#", "#..........#", "#...####...#", "#.##....##.#", "##...##...##", "#.##.##.##.#", "#...####...#", "#..........#", "#.#.#..#.#.#", "#..........#", "############"], 2, 2, 0.62, 1.2)


@draws
def chiseled_blackstone(p):
    """Tusks around a hollow."""
    smooth(p, ["2c282f", "353037", "3e3840"], 1.4)
    carve(p, [".##......##.", ".###....###.", "..##....##..", "..###..###..", "...#....#...", "....####....", "....####....", "...#....#...", "..#.#..#.#..", ".##.#..#.##.", ".#........#.", "............"], 2, 2, 0.55, 1.45)


@draws
def chiseled_nether_bricks(p):
    """Flames in a frame."""
    smooth(p, ["34161b", "3f1b21", "4a2127"])
    carve(p, ["############", "#..........#", "#....#.....#", "#....##..#.#", "#.#..##.##.#", "#.##.##.##.#", "#.##.#####.#", "#.########.#", "#.########.#", "#..######..#", "#..........#", "############"], 2, 2, 0.6, 1.35)


def broken(name, dark, *places):
    def draw(p):
        onto(p, name)
        cracks(p, dark, 1.14, *places)
    return draw


DRAWINGS.update(
    cracked_deepslate_bricks=broken("deepslate_bricks", 0.6, (2, 1, 1, 0.6, 6), (8, 5, 0.6, 1, 6), (11, 10, 1, -0.5, 5), (1, 12, 1, 0.3, 5)),
    cracked_deepslate_tiles=broken("deepslate_tiles", 0.6, (1, 2, 1, 0.7, 5), (9, 1, 0.5, 1, 6), (3, 11, 1, -0.4, 6), (12, 9, 0.5, 1, 5)),
    cracked_nether_bricks=broken("nether_bricks", 0.55, (2, 2, 1, 0.5, 6), (10, 3, 0.4, 1, 6), (4, 10, 1, 0.6, 6), (13, 11, -0.5, 1, 4)),
    cracked_blackstone_bricks=broken("blackstone_bricks", 0.55, (3, 1, 0.7, 1, 6), (9, 6, 1, 0.4, 6), (1, 11, 1, 0.5, 5), (12, 10, 0.4, 1, 5)),
)


@draws
def smooth_stone_slab(p):
    """Two slabs on each other: a seam in the middle."""
    onto(p, "smooth_stone")
    for x in range(SIZE):
        p.tone(x, 7, 0.76)
        p.tone(x, 8, 1.08)


@draws
def purpur_pillar_top(p):
    onto(p, "purpur")
    middle = [sum(colour[i] for colour in p.pixels.values()) / len(p.pixels) for i in range(3)]
    for at, colour in p.pixels.items():
        p.pixels[at] = tuple(part * 0.35 + mean * 0.65 for part, mean in zip(colour, middle)) + (OWN,)
    rim(p, 1.12, 0.82)
    rim(p, 0.84, 1.1, 3)


@draws
def purpur_pillar_side(p):
    """Flutes that run up all the way."""
    onto(p, "purpur")
    middle = [sum(colour[i] for colour in p.pixels.values()) / len(p.pixels) for i in range(3)]
    flutes = [0.84, 1.08, 1.02, 0.9, 0.8, 1.06, 1.12, 1.04, 0.98, 0.82, 0.92, 1.08, 1.02, 0.86, 1.06, 0.94]
    fine = p.noise(8, 3)
    p.fill(lambda x, y: shade(tuple(middle) + (OWN,), flutes[x] * (1 + 0.05 * fine(x, y) + p.spread(0.02))))
