"""Rock of all kinds, cobbles, dripstone, basalt, obsidian and ice."""
from .brush import *  # noqa: F403


def inclusions(p, colours, marks):
    """From a dark seam to a pale glint, in the rock's own palette."""
    mineral = dict(zip("dmrslt", colours))
    for x, y, mark in marks:
        p.stamp(x, y, mark.split("/"), mineral)
    p.settle(0.6)


def split_rock(p, colours, count, chips):
    """Break only a few edges so the planes don't turn into separate cobbles."""
    planes, light, grit = p.stones(count), p.levels(count, 0.24, 0.76), p.noise(6)

    def level(x, y):
        face, _, _, gap = planes(x, y)
        grain = grit(x, y)
        return light[face] + 0.21 * grain - 0.18 * (gap < 0.45 and grain < -0.1)
    p.fill(level, colours)
    inclusions(p, colours, chips)


@draws
def stone(p):
    """Broad faces with short chipped edges. This also sits behind the ore seams."""
    p.stamp(0, 0, [
        "2333443222231122",
        "2233433253321222",
        "1223311224423331",
        "1132220113423332",
        "4332123222322444",
        "4333443321221344",
        "3334433311211233",
        "3212434211222333",
        "2211234342233443",
        "2220133343322342",
        "3442223343112222",
        "3433223332111233",
        "3232111222344433",
        "1122112233334541",
        "2223344333222211",
        "2233443222221222",
    ], dict(zip("012345", ["677282", "75828f", "808c96", "8c969d", "9ba2a3", "a8ada9"])))
    p.settle(0.6)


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
    """Honey-coloured veins between broad, milky crystals."""
    faces, milk, wisps = p.stones(11), p.levels(11, 0.33, 0.85), p.noise(5)
    colours = ["c3b4a2", "d2c3aa", "dfd3bc", "eae3ce", "f4efde", "fcfaee"]
    p.fill(lambda x, y: milk[faces(x, y)[0]] + 0.23 * wisps(x, y), colours)
    inclusions(p, colours, [(0, 2, "tl..../mttt../.mmdlt/...mm."), (6, 6, "mr../.dml/..ml/..rl"),
                            (13, 13, "..rt/.mdt/mmtt/t..."), (3, 14, "mmr../.lmmr"), (11, 5, ".ll/mm./m..")])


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
    """Thin, broken steps where the slate has peeled away along a bed."""
    split_rock(p, ["363a44", "424852", "4b515b", "565d65", "62686c", "717674"], 9,
               [(1, 2, "...lll/lttm../.mddd./....mm"), (11, 4, "md./.dm/.dl/..l/..l"),
                (4, 9, "mmm../.lddd/..llm"), (10, 13, "ll.../.ltt./.mmmd"), (0, 11, ".m/dl/ml")])


def crystals(p, colours, count, flecks):
    """Cluster the grains that stand out from the finer ground of the rock."""
    grains, light, fine = p.stones(count), p.levels(count, 0.2, 0.8), p.noise(7)
    p.fill(lambda x, y: light[grains(x, y)[0]] + 0.22 * fine(x, y), colours)
    inclusions(p, colours, flecks)


@draws
def granite(p):
    """Squarish feldspar and peach-coloured quartz in russet rock."""
    crystals(p, ["7e514b", "8d5f56", "9b6a5c", "a97866", "b88975", "cb9f86"], 32,
             [(2, 2, "tt./tll/.lm"), (10, 1, ".md/dmm"), (8, 6, ".lt/llt"), (14, 9, "tt/ls"),
              (3, 8, "mm./.dd"), (11, 13, "md/.d"), (5, 12, "lls/tt./.l.")])


@draws
def diorite(p):
    """Cold feldspar interrupted by little angular clots of dark hornblende."""
    crystals(p, ["919aa5", "a4aeb5", "b4bec5", "c3ccd2", "d3dadb", "e5e7e2"], 26,
             [(0, 3, ".mm/ddm/.d."), (6, 0, "ltt/tt."), (11, 4, "dm./.mm"), (5, 7, "lttt/..ll"),
              (8, 10, "..d/mmd/.m."), (2, 12, "md/m."), (13, 12, "tt./ltt")])


@draws
def andesite(p):
    """Small pale laths in a dense, green-grey matrix."""
    crystals(p, ["616d70", "707b7c", "7b8785", "889390", "949e96", "a9afa1"], 22,
             [(2, 0, "lm/tl/t."), (7, 4, "..lt/lll."), (12, 9, "mm../.dml"), (8, 13, "ttl./..ll"),
              (3, 9, ".l/.t/lt"), (14, 3, "llm/..m")])


@draws
def tuff(p):
    """Little pockets and soft ash inclusions in olive volcanic rock."""
    ash, dust = p.noise(6), p.noise(9)
    colours = ["424c4b", "515b54", "60695b", "717765", "828771", "94947b"]
    p.fill(lambda x, y: 0.55 + 0.42 * ash(x, y) + 0.14 * dust(x, y), colours)
    inclusions(p, colours, [(1, 3, ".mm/dmm/td."), (10, 1, "tt/.m"), (7, 6, "mm./tdd/.tm"),
                            (2, 12, ".d/mmt"), (13, 9, "mdd/tm."), (9, 13, ".t/tt")])


BASALT = ["36373b", "424347", "4e4f54", "5a5b60", "68696e"]


@draws
def smooth_basalt(p):
    """The faint winding bands of a cooling flow, without the fluting of columns."""
    flow, bend = p.noise(4), p.noise(6)

    def level(x, y):
        band = flow(x, y) + 0.32 * bend(x, y)
        return 0.46 + 0.39 * band + 0.23 * (-0.10 < band < 0.15)
    p.fill(level, ["303342", "393d4b", "444854", "4e525b", "595d62", "696967"])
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
    """Dark glassy slabs with plum shadows and a few bronze fractures."""
    split_rock(p, ["17151f", "221f2b", "2a2631", "342e37", "41383f", "55464a"], 17,
               [(1, 5, ".dm./dd../.lll"), (7, 2, ".tt/dll/mm."), (11, 9, "..mt/.mdt/dd.."),
                (4, 12, "mlll/ddm."), (14, 0, "ld/md")])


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
