"""What lies about in old places: cobwebs, cages, obsidian that weeps, and lanterns."""
from .brush import *  # noqa: F403


@draws
def cobweb(p):
    """Threads from all sides to a point off the middle, and others across them."""
    p.wraps = False
    heart = (7.6, 8.3)
    ends = [(0, 0), (6, 0), (15, 1), (15, 8), (15, 15), (8, 15), (0, 14), (0, 6)]
    tones = ("c9ced3", "e4e8eb", "f7f9fa")
    for x, y in ends:
        length = int(max(abs(x - heart[0]), abs(y - heart[1])) + 1)
        for n in range(length + 1):
            t = n / length
            p.put(round(heart[0] + (x - heart[0]) * t), round(heart[1] + (y - heart[1]) * t), tones[1 if t < 0.7 else 0])
    for ring, tone in ((0.3, 2), (0.56, 1), (0.82, 0)):
        for a, b in zip(ends, ends[1:] + ends[:1]):
            start, end = ([heart[k] + (c[k] - heart[k]) * ring for k in (0, 1)] for c in (a, b))
            count = int(max(abs(end[0] - start[0]), abs(end[1] - start[1])) + 1)
            for n in range(count + 1):
                t = n / count
                sag = 1 - 0.22 * math.sin(math.pi * t)  # Each thread hangs in a little.
                x, y = (heart[k] + (start[k] + (end[k] - start[k]) * t - heart[k]) * sag for k in (0, 1))
                p.put(round(x), round(y), tones[tone])


@draws
def spawner(p):
    """A cage of dark iron. Between its bars something glows."""
    iron = ("171d24", "242d37", "34404c", "4a5866")
    p.wraps = False
    for i in range(SIZE):
        for j in range(SIZE):
            edge = min(i, j, 15 - i, 15 - j)
            bar = i % 4 in (1, 2) or j % 4 in (1, 2) if edge > 1 else True
            if edge > 1 and not bar:
                continue
            level = 0.75 if edge == 0 and (i < 15 and j < 15) and (i == 0 or j == 0) else 0.2 if edge == 0 else 0.5
            if edge > 1:
                level = 0.62 if (i % 4 == 1 or j % 4 == 1) else 0.28
                if i % 4 in (1, 2) and j % 4 in (1, 2):
                    level += 0.2
            p.put(i, j, step(level + p.spread(0.1), iron))
    for i, j in (0, 0), (15, 0), (0, 15), (15, 15):
        p.put(i, j, "5d6d7c")


@draws
def crying_obsidian(p):
    """Obsidian with cracks that glow, and tears that run down from them."""
    onto(p, "obsidian")
    glow = ("5a14b8", "8a35ee", "b56bff", "dcb0ff")
    for x, y, dx, dy, length in ((2, 3, 1, 0.4, 5), (9, 1, 0.6, 1, 4), (11, 9, 1, -0.3, 5), (4, 11, 0.8, 0.7, 4)):
        for n in range(length):
            a, b = round(x + dx * n), round(y + dy * n)
            p.put(a, b, glow[2 if 0 < n < length - 1 else 1])
            p.put(a, b + 1, glow[0])
    for x, y, length in (4, 5, 4), (12, 5, 2), (13, 9, 5), (6, 14, 3):
        for n in range(length):
            p.put(x, y + n, glow[3 if n == length - 1 else 1])


@draws
def lantern(p):
    """Its side fills columns 5 to 10 of the lowest seven rows, the lid lies above it, and the chain on top."""
    p.wraps = False
    rows = """
.......oo.......
.......l........
.......ol.......
........l.......
.......oo.......
.......lo.......
.......ol.......
......dllo......
......olld......
.....ollllo.....
.....lyyyyd.....
.....lyWWyd.....
.....lYWWYd.....
.....lYyyYd.....
.....lrYYrd.....
.....oddddo.....
""".split()
    p.stamp(0, 0, rows, {"o": "2b333b", "d": "3a444e", "l": "5b6874", "y": "ffc15a", "Y": "f79a2e", "W": "fff2b8", "r": "d8661c"})


@draws
def lantern_top(p):
    """What one sees of it from above and from below."""
    p.wraps = False
    for i in range(5, 11):
        for j in range(5, 11):
            edge = i in (5, 10) or j in (5, 10)
            p.put(i, j, "2b333b" if edge else "46525d" if i + j < 15 else "3a444e")
    for i, j in (7, 7), (8, 7), (7, 8), (8, 8):
        p.put(i, j, "5b6874")
