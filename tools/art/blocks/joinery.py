"""Doors, trapdoors, ladders, bars and the edges of panes: thin things that are seen from both sides."""
from .brush import *  # noqa: F403
from .wood import WOODS

IRON = {"o": "3f454a", "d": "6f787e", "m": "949da3", "l": "b7bfc4", "w": "d9dfe2"}


class Leaf:
    """A door or a trapdoor while it is planned: letters say what each pixel is, and `draw` gives them light and grain.
    f is the frame, p a sunken panel, j the joint between two boards, s a slat and t its shadow, a dot is a hole, and i, o,
    n and h are iron: a band, its dark edge, a nail and the handle."""

    def __init__(self, wide=16, high=32, base="f"):
        self.wide, self.high = wide, high
        self.plan = {(x, y): base for x in range(wide) for y in range(high)}

    def box(self, letter, x, y, wide, high):
        for i in range(wide):
            for j in range(high):
                self.plan[x + i, y + j] = letter
        return self

    def dots(self, letter, *places):
        for place in places:
            self.plan[place] = letter
        return self

    def boards(self, *joints):
        for x in joints:
            self.box("j", x, 0, 1, self.high)
        return self

    def slats(self, x, y, wide, count):
        for n in range(count):
            self.box("s", x, y + 2 * n, wide, 1).box("t", x, y + 2 * n + 1, wide, 1)
        return self

    def draw(self, p, light, dark, first=0):
        """Rows from `first` on. The light comes from above and from the left."""
        grain, wide_grain = p.noise(16, 3), p.noise(3, 16)
        at = lambda x, y: self.plan.get((x, y), "edge")
        for (x, y), letter in self.plan.items():
            if letter == "." or not 0 <= y - first < SIZE:
                continue
            above, below, left, right = at(x, y - 1), at(x, y + 1), at(x - 1, y), at(x + 1, y)
            if letter in "iohn":
                tone = {"i": "8b949a", "o": "4a5157", "n": "a9b1b6", "h": "c8a45a" if light != "iron" else "3f454a"}[letter]
                if letter == "i":
                    tone = shade(tone, 1.18 if above not in "ion" else 0.8 if below not in "ion" else 1)
                p.put(x, y - first, shade(tone, 1 + p.spread(0.03)))
                continue
            level = 1 + 0.06 * grain(x, y) + 0.03 * wide_grain(x, y) + p.spread(0.022)
            if letter == "f":
                level *= 1.1 if above in "p.jst" or above == "edge" else 0.84 if below in "p.st" or below == "edge" else 1
                level *= 1.05 if left in "p.j" or left == "edge" else 0.9 if right in "p.j" or right == "edge" else 1
            elif letter == "p":
                level *= 0.93 * (0.8 if above in "fio" else 1.1 if below in "fio" else 1) * (0.88 if left in "fio" else 1.06 if right in "fio" else 1)
            elif letter == "s":
                level *= 1.06
            colour = shade(dark, 0.95 * level) if letter in "jt" else shade(light, level)
            p.put(x, y - first, colour)


def small(name):
    """A whole door at half its size, for the hand. Its halves have to be drawn already."""
    def draw(p):
        whole = {}
        for first, half in (0, "_door_upper"), (SIZE, "_door_lower"):
            part = Picture(name + half, wraps=False)
            DRAWINGS[name + half](part)
            whole.update({(x, y + first): colour for (x, y), colour in part.pixels.items()})
        for y in range(SIZE):
            for x in range(8):
                four = [whole[at] for at in ((2 * x, 2 * y), (2 * x + 1, 2 * y), (2 * x, 2 * y + 1), (2 * x + 1, 2 * y + 1)) if at in whole]
                if len(four) > 1:
                    p.put(4 + x, y, tuple(sum(colour[i] for colour in four) / len(four) for i in range(3)) + (OWN,))
        for y in range(SIZE):  # Its outline, so that it stands out on dark ground as well as on bright.
            p.tone(4, y, 1.12)
            p.tone(11, y, 0.8)
    return draw


def hung(name, leaf, light, dark):
    """Both halves of a door."""
    def half(first):
        def draw(p):
            leaf.draw(p, light, dark, first)
        return draw
    DRAWINGS[name + "_door_upper"], DRAWINGS[name + "_door_lower"] = half(0), half(SIZE)
    DRAWINGS[name + "_door"] = small(name)


def lid(name, leaf, light, dark):
    DRAWINGS[name + "_trapdoor"] = lambda p: leaf.draw(p, light, dark)


def knob(leaf, x=12, y=17):
    return leaf.dots("h", (x, y), (x, y + 1))


# Every kind of wood has a door of its own. The hinges are on the left.
DOORS = {
    # Three boards, two battens, and a window with a round top.
    "oak": knob(Leaf().boards(5, 10).box("f", 0, 0, 16, 12).box("f", 1, 14, 14, 2).box("f", 1, 27, 14, 2).box(".", 5, 4, 6, 6).box(".", 6, 3, 4, 1).box("f", 7, 4, 2, 6)),
    # Three tall slits side by side over two panels.
    "birch": knob(Leaf().box(".", 3, 3, 2, 10).box(".", 7, 3, 2, 10).box(".", 11, 3, 2, 10).box("p", 3, 19, 4, 10).box("p", 9, 19, 4, 10)),
    # Heavy boards held by iron. Nobody looks in.
    "spruce": knob(Leaf().boards(3, 6, 9, 12).box("o", 0, 6, 14, 1).box("i", 0, 4, 14, 2).box("o", 0, 26, 14, 1).box("i", 0, 24, 14, 2).dots("n", (2, 4), (7, 4), (12, 4), (2, 24), (7, 24), (12, 24))),
    # Slats that let the air through.
    "jungle": knob(Leaf().slats(3, 3, 10, 6).slats(3, 18, 10, 6), 13, 16),
    # A frame with a brace, and a wide low window.
    "acacia": knob(Leaf().box(".", 2, 3, 12, 5).box("f", 5, 3, 1, 5).box("f", 10, 3, 1, 5).box("p", 2, 11, 12, 18).dots("f", *[(2 + n * 2 // 3 + i, 28 - n) for n in range(18) for i in range(3) if 2 + n * 2 // 3 + i < 14])),
    # Six coffers, each with a stud.
    "dark_oak": knob(Leaf().box("p", 2, 3, 5, 7).box("p", 9, 3, 5, 7).box("p", 2, 12, 5, 7).box("p", 9, 12, 5, 7).box("p", 2, 21, 5, 8).box("p", 9, 21, 5, 8).dots("n", (4, 6), (11, 6), (4, 15), (11, 15), (4, 25), (11, 25)), 8, 16),
    # A pane shaped like a drop, and boards that widen below.
    "mangrove": knob(Leaf().boards(3, 12).box(".", 7, 3, 2, 2).box(".", 6, 5, 4, 2).box(".", 5, 7, 6, 4).box(".", 6, 11, 4, 1).box("f", 1, 14, 14, 1).box("p", 5, 18, 6, 11)),
    # Three round holes, and veins that run down between them.
    "crimson": knob(Leaf().boards(1, 14).box("p", 3, 1, 10, 30).box("f", 3, 14, 10, 3).box(".", 4, 4, 3, 3).box(".", 9, 6, 3, 3).box(".", 5, 9, 3, 3).box("j", 10, 11, 1, 3).box("j", 4, 19, 1, 9).box("j", 8, 21, 1, 9).box("j", 11, 18, 1, 6)),
    # A window that bends like the stems do.
    "warped": knob(Leaf().box("p", 2, 2, 12, 28).box("f", 2, 14, 12, 3).box(".", 8, 3, 4, 3).box(".", 6, 5, 4, 3).box(".", 4, 7, 4, 3).box(".", 5, 9, 5, 3).box("f", 4, 20, 8, 1).box("f", 4, 26, 8, 1)),
}
LIDS = {
    "oak": Leaf(high=16).box(".", 3, 3, 4, 4).box(".", 9, 3, 4, 4).box(".", 3, 9, 4, 4).box(".", 9, 9, 4, 4),
    "birch": Leaf(high=16).box(".", 3, 2, 2, 12).box(".", 7, 2, 2, 12).box(".", 11, 2, 2, 12),
    "spruce": Leaf(high=16).boards(3, 6, 9, 12).box("o", 0, 5, 16, 1).box("i", 0, 3, 16, 2).box("o", 0, 13, 16, 1).box("i", 0, 11, 16, 2).dots("n", (2, 3), (7, 3), (13, 3), (2, 11), (7, 11), (13, 11)),
    "jungle": Leaf(high=16).slats(2, 2, 12, 6),
    "acacia": Leaf(high=16).box(".", 2, 2, 12, 12).box("f", 7, 2, 2, 12).box("f", 2, 7, 12, 2).dots("f", *[(n, n) for n in range(2, 14)], *[(n + 1, n) for n in range(2, 13)]),
    "dark_oak": Leaf(high=16).box("p", 2, 2, 5, 5).box("p", 9, 2, 5, 5).box("p", 2, 9, 5, 5).box("p", 9, 9, 5, 5).dots("n", (4, 4), (11, 4), (4, 11), (11, 11)),
    "mangrove": Leaf(high=16).boards(3, 12).box(".", 6, 3, 4, 2).box(".", 5, 5, 6, 6).box(".", 6, 11, 4, 2).box("f", 7, 3, 2, 10),
    "crimson": Leaf(high=16).box("p", 2, 2, 12, 12).box(".", 3, 4, 3, 3).box(".", 9, 3, 3, 3).box(".", 7, 9, 3, 3).box("j", 5, 9, 1, 4).box("j", 12, 8, 1, 5),
    "warped": Leaf(high=16).box("p", 2, 2, 12, 12).box(".", 9, 3, 4, 3).box(".", 6, 5, 4, 3).box(".", 4, 8, 4, 3).box(".", 6, 10, 5, 3),
}
for kind, plan in DOORS.items():
    hung(kind, plan, *WOODS[kind])
for kind, plan in LIDS.items():
    lid(kind, plan, *WOODS[kind])


def plate(p, high, holes):
    """Sheet iron with a raised edge and rivets, and holes with a bar in the middle."""
    wear, fine = p.noise(4), p.noise(8)
    for y in range(high):
        for x in range(SIZE):
            if any(a <= x < a + w and b <= y < b + h and x != a + w // 2 for a, b, w, h in holes):
                continue
            edge = min(x, y, 15 - x, high - 1 - y)
            near = any(a - 1 <= x <= a + w and b - 1 <= y <= b + h for a, b, w, h in holes)
            level = 1 + 0.05 * wear(x, y) + 0.05 * fine(x, y) + p.spread(0.02)
            level *= (1.16 if y == 0 or x == 0 else 0.76) if edge == 0 else 0.9 if edge == 1 else 1.08 if near else 1
            p.put(x, y, shade("a2abb0", level))
    for x in (2, 13):
        for y in range(2, high, 5):
            if 0 < y < high - 1 and (x, y) in p.pixels:
                p.put(x, y, "c9d0d4")
                p.tone(x, y + 1, 0.8)


@draws
def iron_trapdoor(p):
    plate(p, 16, [(4, 4, 3, 3), (9, 4, 3, 3), (4, 9, 3, 3), (9, 9, 3, 3)])


def iron_half(first):
    def draw(p):
        whole = Picture("iron_door", 2 * SIZE, wraps=False)
        plate(whole, 32, [(4, 4, 3, 7), (9, 4, 3, 7)])
        for x in range(1, 15):  # A seam between its two sheets, and a grip.
            whole.tone(x, 15, 0.72)
            whole.tone(x, 16, 1.12)
        whole.stamp(11, 18, ["oo", "ol", "ol", "oo"], IRON)
        p.pixels = {(x, y - first): c for (x, y), c in whole.pixels.items() if 0 <= y - first < SIZE}
    return draw


DRAWINGS.update(iron_door_upper=iron_half(0), iron_door_lower=iron_half(SIZE), iron_door=small("iron"))


@draws
def ladder(p):
    """Two poles with four rungs lashed to them."""
    pole, rung = "8a6a41", "a17d4e"
    for y in range(SIZE):
        for x, tone in (2, 1.12), (3, 0.9), (12, 1.12), (13, 0.9):
            p.put(x, y, shade(pole, tone * (1 + p.spread(0.05))))
    for y in range(1, SIZE, 4):
        for x in range(1, 15):
            p.put(x, y, shade(rung, 1.12 * (1 + p.spread(0.04))))
            p.put(x, y + 1, shade(rung, 0.8 * (1 + p.spread(0.04))))
        for x in (2, 13):
            p.put(x, y, "cdb27c")
            p.put(x, y + 1, "a98d5b")


@draws
def iron_bars(p):
    """Upright bars, pinched by two bands."""
    for x in (1, 5, 9, 13):
        for y in range(SIZE):
            p.put(x, y, shade("9aa3a9", 1.08 * (1 + p.spread(0.04))))
            p.put(x + 1, y, shade("6a737a", 1 + p.spread(0.04)))
    for y in (3, 11):
        for x in range(SIZE):
            p.put(x, y, shade("aeb6bb", 1 + p.spread(0.03)))
            p.put(x, y + 1, shade("6d767d", 1 + p.spread(0.03)))


@draws
def iron_bars_edge(p):
    for y in range(SIZE):
        for x in range(SIZE):
            p.put(x, y, shade("858e95", (1.1 if x % 2 == 0 else 0.9) * (1 + p.spread(0.04))))


@draws
def glass_edge(p):
    """What one sees of a pane from its side: greenish, with a light rim."""
    for y in range(SIZE):
        for x in range(SIZE):
            p.put(x, y, shade("a9d3cf", (1.12 if x % 2 == 0 else 0.92) * (1 + p.spread(0.03))))
