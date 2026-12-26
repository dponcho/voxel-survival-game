"""Rock of all kinds, cobbles, dripstone, basalt, obsidian and ice."""
from .brush import *  # noqa: F403


@draws
def stone(p):
    p.mottle(["7b868e", "818c94", "869199", "8c979e", "939da3"], 0.15, 0.3, 0.12)
    cracks(p, 0.89, 1.03, (1, 3, 1, 0.3, 6), (11, 5, 0.3, 1, 5), (13, 13, 1, -0.4, 5), (5, 9, 0.5, 1, 5),
           (8, 1, 1, 0.5, 3))
    p.settle()


@draws
def mossy_cobble(p):
    stones, light = p.stones(10), p.levels(10)
    cushions, fine = p.stones(6), p.noise(8)

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        _, mx, my, _ = cushions(x, y)
        far = math.hypot(mx, my) + 1.5 * fine(x, y) - 0.6 * (gap < 0.8)  # Moss creeps along the joints.
        if far < 1.8:
            return step(0.75 - 0.13 * (mx + my) - 0.12 * far + p.spread(0.1), ["516a3a", "5e7a43", "6c894c", "7a9756"])
        if gap < 0.8:
            return "59646b"
        return step(light[stone] - 0.09 * (dx + dy) + p.spread(0.05),
                    ["6f7a81", "7c878e", "89949b", "969fa6", "a2abb1"])
    p.fill(colour)


@draws
def cobble(p):
    stones, light = p.stones(11), p.levels(11)

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        if gap < 0.9:
            return step(0.5 + p.spread(0.4), ["565f66", "616b72"])
        return step(light[stone] - 0.09 * (dx + dy) + p.spread(0.06), ["6d777e", "7b868d", "88939a", "959fa5", "a3acb1"])
    p.fill(colour)


@draws
def calcite(p):
    veins, fine = p.noise(3, 4), p.noise(8)
    p.fill(lambda x, y: 0.55 + 0.3 * veins(x + y, y) + 0.25 * fine(x, y) + p.spread(0.1),
           ["d2d5d1", "dadcd8", "e2e3df", "e9eae6"])


@draws
def obsidian(p):
    shards, light = p.stones(12), p.levels(12, 0, 0.8)

    def level(x, y):
        shard, dx, dy, _ = shards(x, y)
        return light[shard] - 0.05 * (dx + dy) + p.spread(0.1)
    p.fill(level, ["120e19", "181321", "1f192b", "272035"])
    p.settle(0.8)
    for i, (x, y) in enumerate(p.spots(10)):
        p.line(x, y, 1, (1, -1, -1)[i % 3], ["382b54", "4d3a74", "382b54", "2b2241"][:1 + i % 4])


@draws
def bedrock(p):
    wide, fine = p.noise(5), p.noise(8)
    p.fill(lambda x, y: 0.5 + 0.45 * wide(x, y) + 0.35 * fine(x, y) + p.spread(0.08),
           ["323335", "47484a", "5e5f61", "78797a", "919292"])
    p.settle(0.5)


@draws
def dripstone(p):
    """Lime that ran down and set, layer over layer."""
    lumps, light, fine = p.stones(13), p.levels(13, 0.3, 0.7), p.noise(8)

    def level(x, y):
        lump, dx, dy, gap = lumps(x, y)
        return light[lump] - 0.05 * (dx + dy) - 0.2 * (gap < 0.6) + 0.2 * fine(x, y) + p.spread(0.06)
    p.fill(level, ["6b5346", "7a6152", "876d5d", "937969", "9f8677"])
    p.settle(0.6)


SLATE = ["3d4247", "474c51", "50555a", "595e63", "63686d"]


@draws
def deepslate(p):
    """Thin beds of dark rock, split along the layers."""
    bend, fine = p.noise(3), p.noise(8, 16)
    beds = [0.55, 0.7, 0.45, 0.6, 0.35, 0.65, 0.5, 0.75, 0.4, 0.55, 0.7, 0.5, 0.3, 0.6, 0.45, 0.7]
    p.fill(lambda x, y: beds[(y + round(0.9 * bend(x, y))) % SIZE] + 0.22 * fine(x, y) + p.spread(0.06), SLATE)
    for x, y, length in (1, 4, 6), (9, 8, 6), (3, 12, 5), (12, 1, 4), (13, 13, 5):
        for i in range(length):
            p.put(x + i, y + (i > length // 2), SLATE[0])
            p.tone(x + i, y + (i > length // 2) + 1, 1.08)


@draws
def deepslate_top(p):
    p.mottle(SLATE[1:], 0.2, 0.3, 0.1)
    cracks(p, 0.84, 1.05, (1, 2, 1, 0.4, 6), (10, 5, 0.4, 1, 6), (3, 9, 1, -0.3, 5), (6, 13, 1, 0.3, 6),
           (14, 13, 1, 0.5, 3))
    p.settle(0.6)


@draws
def granite(p):
    p.mottle(["7f5648", "8e6354", "9b6f5f", "a87c6b", "b58b7a"], 0.12, 0.35, 0.3)
    for x, y in p.spots(12):
        p.put(x, y, "c7a394")
        p.tone(x + 1, y, 0.92)
    p.settle(0.6)


@draws
def diorite(p):
    patches, fine = p.noise(6), p.noise(8)
    p.fill(lambda x, y: 0.6 + 0.45 * patches(x, y) + 0.3 * fine(x, y) + p.spread(0.14), ["94979a", "a8abae", "bdc0c2", "d0d3d4", "dfe1e2"])
    p.settle(0.6)


@draws
def andesite(p):
    p.mottle(["72787a", "7d8385", "888e90", "93999a"], 0.12, 0.3, 0.2)
    for i, (x, y) in enumerate(p.spots(14)):
        p.line(x, y, 1, 0, ["9da3a3", "989e9f"][:1 + i % 2])
        p.tone(x, y + 1, 0.9)
    p.settle(0.6)


@draws
def tuff(p):
    p.mottle(["55584f", "606358", "6b6e62", "76796c", "828576"], 0.14, 0.3, 0.2)
    for i, (x, y) in enumerate(p.spots(16)):
        p.line(x, y, *DIRECTIONS[i % 2], ["8b8d7d", "7e8172"][:1 + i % 2])
        p.tone(x, y + 1, 0.88)
    p.settle(0.6)


BASALT = ["36373b", "424347", "4e4f54", "5a5b60", "68696e"]


@draws
def smooth_basalt(p):
    p.mottle(["3d3e43", "45464b", "4d4e53", "55565b"], 0.16, 0.22, 0.12)
    p.settle(0.6)


@draws
def basalt_side(p):
    """Columns that stand side by side, as lava leaves them when it cools."""
    streaks, fine = p.noise(8, 2), p.noise(16, 8)
    ribs = [0.05, 0.5, 0.75, 0.6, 0.1, 0.55, 0.85, 0.45, 0.02, 0.6, 0.7, 0.4, 0.12, 0.75, 0.9, 0.5]
    p.fill(lambda x, y: ribs[x] + 0.16 * streaks(x, y) + 0.12 * fine(x, y) + p.spread(0.05), BASALT)
    for x, y, wide in (1, 3, 2), (6, 10, 2), (13, 14, 3):
        p.line(x, y, 1, 0, [BASALT[1]] * wide)


@draws
def basalt_top(p):
    columns, light, fine = p.stones(9), p.levels(9, 0.45, 0.8), p.noise(8)

    def level(x, y):
        column, dx, dy, gap = columns(x, y)
        return 0.05 if gap < 0.9 else light[column] - 0.03 * (dx + dy) + 0.14 * fine(x, y) + p.spread(0.05)
    p.fill(level, BASALT)
    p.settle(0.5)


@draws
def blackstone(p):
    pieces, light, rough = p.stones(12), p.levels(12, 0.25, 0.75), p.noise(8)

    def level(x, y):
        piece, dx, dy, gap = pieces(x, y)
        return light[piece] - 0.05 * (dx + dy) - 0.2 * (gap < 0.6) + 0.15 * rough(x, y) + p.spread(0.06)
    p.fill(level, ["1a171d", "232026", "2c282f", "363138", "423b41"])
    p.settle(0.6)
    for x, y in p.spots(4):
        p.put(x, y, "4b4247")


@draws
def ice(p):
    depths = p.noise(3)
    p.fill(lambda x, y: 0.5 + 0.35 * depths(x, y) + 0.2 * math.sin((x + y) * math.pi / 4),
           ["a3caf0", "a9cff2", "b0d4f5", "b7d9f7"])
    for x, y, dx, dy, length in (2, 2, 1, 0.4, 6), (8, 5, 0.5, 1, 4), (12, 11, -1, 0.5, 5):
        p.line(x, y, dx, dy, ["c3dff9"] * length)


@draws
def packed_ice(p):
    lumps, light = p.stones(22), p.levels(22, 0.3, 0.7)

    def level(x, y):
        lump, dx, dy, gap = lumps(x, y)
        return light[lump] - 0.08 * (dx + dy) + 0.2 * (gap < 0.5) + p.spread(0.06)
    p.fill(level, ["88b0e3", "90b6e7", "99bdea", "a3c5ee", "aeccf1"])
    p.settle()


@draws
def blue_ice(p):
    depths, fine = p.noise(3), p.noise(8)
    p.fill(lambda x, y: 0.5 + 0.3 * depths(x, y) + 0.15 * fine(x, y) + 0.12 * math.sin((x - y) * math.pi / 4) + p.spread(0.04),
           ["5c95ec", "679ef0", "72a8f3", "7db1f6"])
    for x, y, dx, dy, length in (1, 4, 1, 0.6, 7), (9, 2, 0.4, 1, 5), (13, 12, -1, 0.3, 6), (4, 12, 1, -0.7, 4):
        p.line(x, y, dx, dy, ["97c4fa"] * length)


LIME = ["5d483c", "72594b", "876c5c", "9a7f6e", "ae9482"]


def spike(p, half_width, up):
    """A spike of dripstone, this wide on either side of its middle in every row from
    its foot. Lime runs down it in ridges, lit from the left."""
    p.wraps = False
    ridge = p.noise(8, 3)
    for n in range(SIZE):
        y, wide = SIZE - 1 - n if up else n, half_width(n)
        for x in range(math.ceil(7.5 - wide), math.floor(7.5 + wide) + 1):
            across = (x - 7.5) / max(wide, 1)
            light = 0.62 - 0.32 * across - 0.12 * (abs(across) > 0.75) - 0.1 * (y % 5 == 4)
            p.put(x, y, step(light + 0.22 * ridge(x, y) + p.spread(0.07), LIME))


def thick(n):
    return (4.5, 4.5, 4.5, 3.5, 3.5, 4.5, 4.5, 4.5, 4.5, 3.5, 3.5, 3.5, 4.5, 4.5, 4.5, 4.5)[n]


def pointed(n):
    return (4.5, 4.5, 3.5, 3.5, 3.5, 3.5, 2.5, 2.5, 2.5, 2.5, 1.5, 1.5, 1.5, 0.5, 0.5, 0.5)[n]


DRAWINGS.update(
    stalagmite=lambda p: spike(p, thick, True),
    stalagmite_tip=lambda p: spike(p, pointed, True),
    stalactite=lambda p: spike(p, thick, False),
    stalactite_tip=lambda p: spike(p, pointed, False),
)


@draws
def cobbled_deepslate(p):
    stones, light = p.stones(11), p.levels(11)

    def colour(x, y):
        stone, dx, dy, gap = stones(x, y)
        if gap < 0.9:
            return step(0.5 + p.spread(0.4), ["2c2c30", "35353a"])
        return step(light[stone] - 0.09 * (dx + dy) + p.spread(0.06), ["434348", "4e4e54", "5a5a61", "66666d", "73737a"])
    p.fill(colour)


@draws
def smooth_stone(p):
    p.mottle(["959da2", "9ba3a8", "a1a9ad", "a7afb3"], 0.2, 0.2, 0.08)
    rim(p, 1.08, 0.82)
