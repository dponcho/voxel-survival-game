"""Grass, ferns, cane, vines, lichen, dripleaf, bamboo: plants without showy flowers."""
from .brush import *  # noqa: F403

# Plants that the biome colours. In their maps, 1 is the darkest tone and 6 the lightest.

BLADES = greys(0.56, 0.67, 0.77, 0.86, 0.94, 1)
DIGITS = {str(i + 1): tone for i, tone in enumerate(BLADES)}


@draws
def grass(p):
    p.stamp(0, 0, """
................
................
....6...........
....6....6...6..
....56...6..6...
.6...5..65..5...
..6..5..5..55.6.
..5..45.4..4.6..
..55..4.4.34.5..
.6.4..4334.3.5..
..5.43.34..34...
..4..32.3.334..6
6..4.32.323.3.5.
.54.32232.23.4..
..433.2212.234..
...3222121223...
""".split(), DIGITS)


@draws_tall
def tall_grass(p):
    for i in range(17):
        x = 1.5 + 13 * (i * 7 % 17) / 16
        height = (25 + p.spread(5) if i % 3 else 15 + p.spread(3)) - 0.9 * abs(x - 7.5)
        for a, b, t in curve(x, p.height - 1, height, 0.35 * (x - 7.5) + p.spread(2), 0.5 + 0.05 * (i % 2)):
            p.put(a, b, step(0.03 * i + 0.45 * t, BLADES))


def frond(p, x, height, lean, turn, reach, light, first):
    """A fern's leaf: leaflets on both sides of a stalk, shorter towards its tip."""
    path = curve(x, p.height - 1, height, lean, turn)
    for i, (a, b, t) in enumerate(path):
        if (i + first) % 3 == 0:
            before, after = path[max(0, i - 1)], path[min(len(path) - 1, i + 1)]
            upright = abs(after[1] - before[1]) >= abs(after[0] - before[0])
            length = round(reach * min(1, 0.3 + 2.5 * t) * (1 - t) ** 0.7)
            for side in (-1, 1):
                for k in range(1, length + 1):
                    level = light + 0.5 * t + (0.14 if k == length else 0.04) - 0.08 * (side > 0)
                    p.put(*(a + side * k, b + (k > 1)) if upright else (a, b + side * k), step(level, BLADES))
    for a, b, t in path:
        p.put(a, b, step(light - 0.15 + 0.5 * t, BLADES))


@draws
def fern(p):
    frond(p, 6, 8, -6, 0.62, 3, 0.1, 0)
    frond(p, 9, 9, 6, 0.62, 3, 0.1, 1)
    frond(p, 7.5, 14, -1, 0.5, 4.5, 0.45, 0)


@draws_tall
def large_fern(p):
    frond(p, 6, 10, -6, 0.62, 3, 0.05, 0)
    frond(p, 9, 10, 6, 0.62, 3, 0.05, 1)
    frond(p, 6.5, 18, -6, 0.58, 3.4, 0.2, 1)
    frond(p, 8.5, 19, 6, 0.58, 3.4, 0.2, 0)
    frond(p, 7.5, 29, 0.4, 0.5, 5, 0.42, 0)


@draws
def sugar_cane(p):
    p.wraps = True  # Cane stands on cane.
    for x, shift, light in (2, 2, 0.5), (7, 6, 0.75), (12, 4, 0.6):
        for y in range(SIZE):
            joint = {0: -0.3, 1: 0.18}.get((y + shift) % 8, 0)
            p.put(x, y, step(light + 0.12 + joint, BLADES))
            p.put(x + 1, y, step(light - 0.08 + joint, BLADES))
        for y, side, length in (-shift, 1, 4), (8 - shift, -1, 3):
            for k in range(1, length + 1):
                at = x + (side > 0) + side * k
                if 0 <= at < SIZE:
                    p.put(at, y - 1 - min(k, 2) + (k == 4), step(light + 0.25 - 0.08 * k, BLADES))


@draws
def vine(p):
    p.wraps = True
    for x, turn in (2, 0), (8, 6), (13, 11):
        for y in range(SIZE):
            p.put(x + round(math.sin((y + turn) * math.pi / 8)), y, BLADES[1 + y % 2])
    light, dark = [".6.", "565", "454", ".3."], [".5.", "454", "343", ".2."]
    for x, y, leaf in ((15, 2, light), (3, 6, dark), (15, 10, light), (4, 14, light), (5, 1, dark), (9, 4, light),
                       (5, 9, light), (9, 13, dark), (10, 0, light), (14, 6, light), (10, 8, dark), (13, 14, light)):
        p.stamp(x, y, leaf, DIGITS)


@draws
def lily_pad(p):
    """A round leaf from above, open on one side, with veins from its middle."""
    for y in range(SIZE):
        for x in range(SIZE):
            dx, dy = x - 7.5, y - 7.5
            far = math.hypot(dx, dy)
            turn = (math.atan2(dy, dx) / math.pi * 4 - 1.5) % 8  # Eighths of a circle, from the notch.
            if far < 7.5 and (far < 1 or 0.45 < turn < 7.55):
                p.put(x, y, grey((0.72 if far > 6.6 else 0.84 + 0.05 * (turn % 1 < 0.5)) + p.spread(0.02)))
    for dx, dy in (-1, 0), (-0.7, -0.7), (0, -1), (0.7, -0.7), (1, 0), (-0.7, 0.7), (0, 1):
        p.line(7 + (dx > 0), 7 + (dy > 0), dx, dy, greys(0.97, 0.97, 0.96, 0.95, 0.94, 0.92))


@draws
def cocoa(p):
    """A ripe pod: ridges from top to bottom, darker towards both ends."""
    fine = p.noise(8)
    ridges = [0.62, 0.8, 0.42, 0.7, 0.85, 0.4, 0.66, 0.9, 0.72, 0.38, 0.78, 0.6, 0.36, 0.7, 0.82, 0.4]
    p.fill(lambda x, y: ridges[x] - 0.055 * max(0, y - 8) - 0.09 * max(0, 5 - y) + 0.12 * fine(x, y) + p.spread(0.05),
           ["5c3013", "7a431b", "9a5824", "b9702f", "d18b43"])


# What hangs from ceilings, and what stands below them

VINES = ["3c5a23", "4d722c", "638d36", "7da646", "9abf5b"]


@draws
def cave_vines(p):
    strands(p, ((4, 0, 1.2), (8, 7, 1.4), (12, 3, 1.1)), VINES[:2])
    light, dark = [".4.", "434", "232", ".1."], [".3.", "323", "121"]
    for x, y, leaf in ((2, 1, light), (6, 3, dark), (10, 0, light), (12, 5, dark), (4, 7, dark), (8, 9, light),
                       (1, 10, light), (11, 11, light), (5, 13, dark), (13, 14, dark)):
        p.stamp(x, y, leaf, {str(i): tone for i, tone in enumerate(VINES)})


@draws
def glow_berries(p):
    """The same vine in fruit."""
    cave_vines(p)
    tones = {"s": VINES[1], "y": "f6b545", "Y": "ffcd62", "W": "fff0b0", "o": "e88f2c", "d": "c86e1f"}
    for x, y in (3, 4), (9, 5), (12, 9), (6, 11), (2, 14), (10, 14):
        p.stamp(x, y, [".s.", "yYo", "YWY", "oYd"], tones)


@draws
def weeping_vines(p):
    strands(p, ((3, 2, 1.3), (8, 9, 1.5), (12, 5, 1.2)), ["6e1519", "82191d"])
    light, dark = ["..e", ".ed", "dc.", "c.."], ["d..", "cd.", ".cb", "..b"]
    places = (2, 0), (6, 2), (11, 1), (0, 5), (9, 6), (12, 8), (4, 8), (7, 11), (1, 12), (11, 13)
    for i, (x, y) in enumerate(places):
        p.stamp(x, y, (light, dark)[i % 2], {"b": "6e1519", "c": "8c1c20", "d": "a92a28", "e": "c5463a"})


@draws
def twisting_vines(p):
    strands(p, ((4, 4, 1.4), (9, 0, 1.5), (12, 10, 1.1)), ["136a66", "1a7f78"])
    light, dark = ["e..", "de.", ".cd", "..c"], ["..d", ".dc", "bc.", "b.."]
    places = (5, 0), (1, 2), (10, 3), (3, 6), (8, 7), (12, 6), (5, 10), (10, 11), (1, 11), (13, 14)
    for i, (x, y) in enumerate(places):
        p.stamp(x, y, (light, dark)[i % 2], {"b": "136a66", "c": "1d8a81", "d": "2ea698", "e": "57c6b2"})


@draws
def hanging_roots(p):
    tones = ["7d5a41", "9a7354", "b58d69", "caa580"]
    for x, length, lean, sway in ((1, 6, 0.5, 0), (4, 12, 0.7, 2), (7, 9, -0.6, 4), (10, 14, 0.5, 1),
                                  (12, 7, 0.8, 5), (14, 10, -1, 3)):
        for y in range(length):
            left = x + round(lean * y / 4 + 0.7 * math.sin((y + sway) * 0.8))
            p.put(left, y, step(0.95 - 0.8 * y / length + p.spread(0.12), tones))
            if y < 3:
                p.put(left + 1, y, tones[0])
            if y in (length // 2, length - 4):  # A finer root branches off.
                side = 1 if (x + y) % 2 else -1
                p.line(left + side, y + 1, side * 0.6, 1, tones[1::-1])


@draws
def spore_blossom(p):
    p.stamp(0, 0, """
......gGGg......
....rgGLLGgr....
..rRRPgGGgPRRr..
.rRPPPPggPPPPRr.
rRPPwPPRRPPwPPRr
rPPwPPRddRPPwPPr
RPPPPRd..dRPPPPR
RPPPRd.yy.dRPPPR
rPPRr..yo..rRPPr
.RPr...yy...rPR.
.rPr...o.y..rPr.
..rr..y..o..rr..
......y.........
................
................
................
""".split(), {"g": "4f7031", "G": "67893d", "L": "84a64f", "P": "ec86bf", "w": "f9bfe0", "R": "d8619f", "r": "b94482",
              "d": "8e2f63", "y": "f4d774", "o": "d8a748"})


@draws
def glow_lichen(p):
    """Flat flakes that spread over the rock and shine at their rims."""
    p.wraps = True
    wide, fine, tones = p.noise(4), p.noise(8), ["466058", "557267", "678678", "7e9c88", "a2c09c", "cbe2a6"]
    for y in range(SIZE):
        for x in range(SIZE):
            here = wide(x, y) + 0.55 * fine(x, y) + p.spread(0.05)
            if here > -0.1:
                p.put(x, y, step((0.62 if here < 0 else 0.34) + p.spread(0.16), tones))
    for x, y in sorted(p.pixels)[::17]:
        p.put(x, y, tones[5])


DRIPLEAF = ["3f6a2b", "4f8033", "61963e", "76ac4b", "8fc25e"]


@draws
def big_dripleaf(p):
    """A broad leaf from above, with a notch where the stem joins and a bright rim."""
    fine = p.noise(8)
    for y in range(SIZE):
        for x in range(SIZE):
            dx, dy = x - 7.5, y - 7.5
            far = (abs(dx) ** 3.2 + abs(dy) ** 3.2) ** (1 / 3.2) + 0.25 * fine(x, y)
            if far > 7.9 or (y > 12 and abs(dx) < 0.6 * (y - 12)):
                continue
            rib = abs(dx) < 1 or abs(abs(dx) - 0.8 * (11 - y)) < 0.8
            flesh = 0.42 + 0.02 * (y - x) + 0.15 * fine(x, y) + p.spread(0.06)
            p.put(x, y, step(0.95 if far > 6.9 else 0.78 if rib else flesh, DRIPLEAF))


@draws
def dripleaf_stem(p):
    p.wraps = True
    for y in range(SIZE):
        x = 7 + round(0.8 * math.sin(y * math.pi / 8))
        p.put(x, y, DRIPLEAF[2])
        p.put(x + 1, y, DRIPLEAF[0])


@draws_tall
def small_dripleaf(p):
    for x, height, lean in (7, 24, -2.4), (8, 20, 3), (8, 13, -3.5):
        for a, b, t in curve(x, p.height - 1, height, lean, 0.45):
            p.put(a, b, step(0.2 + 0.4 * t, DRIPLEAF))
    leaf = ["..LLLLL..", ".LllmllL.", "LlllmlllL", ".dllmlld.", "..ddddd.."]
    small = [".LLLL.", "LllmlL", "dllmld", ".dddd."]
    for x, y, rows in (0, 5, leaf), (7, 9, leaf), (1, 16, small):
        p.stamp(x, y, rows, {"L": DRIPLEAF[4], "l": DRIPLEAF[2], "m": DRIPLEAF[3], "d": DRIPLEAF[0]})


BAMBOO = ["6d8a33", "7f9e3c", "8dae46", "9cbd54", "b3cf70"]


@draws
def bamboo(p):
    """One joint of the cane for each block. The post is thinner than the picture and
    may stand anywhere in it, so all of it looks alike from side to side."""
    fine = p.noise(5, 8)
    rows = [0.05, 0.95, 0.75, 0.6, 0.5, 0.5, 0.42, 0.42, 0.5, 0.42, 0.5, 0.5, 0.42, 0.35, 0.3, 0.7]
    p.fill(lambda x, y: rows[y] + 0.08 * fine(x, y) * (1 < y < 15) + p.spread(0.03), BAMBOO)


@draws
def bamboo_end(p):
    p.mottle(["b9b878", "c5c486", "d0cf95"], 0.1, 0.2, 0.15)


@draws
def bamboo_leaves(p):
    """Long pointed leaves around the cane, which stands in the middle."""
    tones = ["456d29", "558334", "68993f", "7eb04d", "94c25f"]
    for x, y, lean, height, light in ((8, 12, -8, 2.5, 0.05), (7, 13, 8, 2.5, 0.1), (8, 14, -5, 5, 0.2),
                                      (7, 14, 4, 6, 0.25), (8, 8, -8, 4, 0.35), (7, 9, 8, 4, 0.4),
                                      (8, 5, -7, 4, 0.55), (7, 5, 7, 3.5, 0.6), (7, 7, -2.5, 6.5, 0.7)):
        for a, b, t in curve(x, y, height, lean, 0.74):
            p.put(a, b, step(light + 0.25, tones))
            if 0.1 < t < 0.85:
                p.put(a, b + 1, step(light, tones))


# Young trees. A pale growing tip, a fork and a few little fans of leaves.
def seedling(p, bark, foliage, fans):
    dark, mid, lit, tip = shades(foliage, .58, .85, 1.08, 1.32)
    for y in range(15, 4, -1):
        p.put(7, y, shade(bark, .71))
        p.put(8, y, bark)
    for x, y, width in fans:
        direction = 1 if x < 8 else -1
        for i in range(abs(8 - x)):
            p.put(x + i * direction, y + 1 + i // 2, bark)
        for i in range(-width, width + 1):
            h = y + abs(i) // 2
            p.put(x + i, h + 1, dark)
            p.put(x + i, h, mid if i > 0 else lit)
            if abs(i) < width:
                p.put(x + i, h - 1, tip if i == -1 else lit)
        p.put(x, y - 2, tip)


for _name, _bark, _green, _fans in [
    ("oak", "9a7447", "689534", [(4, 9, 2), (11, 8, 3), (7, 5, 3)]),
    ("birch", "ded4b3", "91b14b", [(5, 10, 2), (11, 8, 2), (6, 6, 2), (9, 4, 2)]),
    ("spruce", "775738", "487558", [(7, 10, 5), (8, 7, 4), (7, 5, 2), (8, 3, 1)]),
    ("jungle", "a37946", "57992c", [(4, 11, 3), (11, 9, 3), (5, 6, 3), (10, 4, 3)]),
    ("acacia", "a66a43", "98a435", [(4, 8, 3), (12, 7, 3), (7, 5, 4)]),
    ("dark_oak", "654427", "48732b", [(5, 10, 3), (11, 10, 3), (10, 6, 3), (5, 6, 3)]),
    ("mangrove", "82783b", "68964a", [(5, 7, 2), (10, 5, 2)]),
]:
    DRAWINGS[_name + "_sapling"] = lambda p, b=_bark, g=_green, f=_fans: seedling(p, b, g, f)
