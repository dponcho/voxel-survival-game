"""What the player makes and uses: crafting table, furnace, chest, torch, glass, bookshelf."""
from .brush import *  # noqa: F403


@draws
def torch(p):
    """A stick, two pixels wide, whose upper end glows."""
    wood = ["8f6d40", "836238", "7a5a33", "86643b", "7d5d35", "745630", "815f37", "6d502c"]
    for y, tone in enumerate(wood):
        p.put(7, 8 + y, tone)
        p.put(8, 8 + y, shade(tone, 0.8))
    p.stamp(7, 6, ["wy", "yo"], {"w": "fffbe0", "y": "ffdf6e", "o": "ffb13c"})


@draws
def crafting_table_top(p):
    """A board of light wood with a grid of nine fields, in a dark frame."""
    grain = p.noise(4, 16)
    for y in range(SIZE):
        for x in range(SIZE):
            edge = min(x, y, 15 - x, 15 - y)
            if edge < 2:
                colour = shade("7a5333", 1.08 - 0.16 * edge + p.spread(0.03))
            elif (x - 2) % 4 == 0 and x != 2 or (y - 2) % 4 == 0 and y != 2:
                colour = shade("8d6a41", 1 + p.spread(0.04))
            else:
                colour = shade("c9a468", 1 + 0.06 * grain(x, y) + p.spread(0.025))
            p.put(x, y, colour)
    for x, y in (1, 1), (14, 1), (1, 14), (14, 14):
        p.put(x, y, "3f4a50")


@draws
def crafting_table_side(p):
    """Its tools hang on the side: a saw, and a hammer."""
    onto(p, "oak_planks")
    for x in range(SIZE):
        p.put(x, 0, shade("7a5333", 1.08))
        p.put(x, 1, shade("7a5333", 0.92))
        p.tone(x, 2, 0.8)
    for y in range(2, SIZE):
        for x in (0, 15):
            p.put(x, y, shade("7a5333", 0.98 + p.spread(0.04)))
    p.stamp(2, 4, ["hh....", "hHs...", "hhss..", ".sSs..", ".tsSs.", "..tss.", "...ts.", "....t."],
            {"h": "5b3a22", "H": "7b5233", "s": "b9c3c8", "S": "dbe2e5", "t": "7d888e"})
    p.stamp(9, 4, ["mMMm.", "mMMmn", "nnhnn", "..h..", "..h..", "..h..", "..h..", "..g.."],
            {"m": "8b969c", "M": "aeb8bd", "n": "667177", "h": "8a5f39", "g": "5b3a22"})


FURNACE = ["5d6063", "6a6e71", "777b7e", "84888b", "919598"]


def furnace_body(p):
    p.mottle(FURNACE[1:4], 0.15, 0.25, 0.12)
    rim(p, 1.13, 0.8)


@draws
def furnace_top(p):
    furnace_body(p)
    rim(p, 0.84, 1.08, 3)


@draws
def furnace_side(p):
    furnace_body(p)
    for x in range(1, 15):
        p.tone(x, 7, 0.78)
        p.tone(x, 8, 1.07)
    for x, y in (5, 1), (10, 9):
        for i in range(6):
            p.tone(x, y + i, 0.8)
            p.tone(x + 1, y + i, 1.06)


def furnace_front(mouth):
    def draw(p):
        furnace_body(p)
        # A slot for the draught above, and an arch over the fire.
        for x in range(4, 12):
            p.put(x, 3, "2b2d2f")
            p.tone(x, 4, 1.12)
        for y in range(7, 14):
            for x in range(3, 13):
                if y == 7 and x in (3, 4, 11, 12) or y == 8 and x in (3, 12):
                    continue
                p.put(x, y, "232426")
        for x in range(4, 12):
            p.tone(x, 6, 0.8)
        mouth(p)
        for x in range(3, 13):  # The grate.
            p.put(x, 14, "44484b" if x % 2 else "5a5f62")
    return draw


def embers(p):
    for x in range(3, 13):
        p.put(x, 13, p.pick(["322c2a", "3a3330"]))


def blaze(p):
    p.stamp(3, 8, ["...o..o...", "..oyo.oo..", "o.oyyooyo.", "ooyyywoyoo", "oyywwwyyyo", "ryywwwyyor"],
            {"o": "e0731c", "y": "f7b32e", "w": "ffef9e", "r": "b5400f"})


DRAWINGS.update(furnace_front=furnace_front(embers), burning_furnace_front=furnace_front(blaze))

CHEST_WOOD, CHEST_FRAME = "a5743c", "5f3f20"


def chest_boards(p, edges, seam=None):
    """Boards in a dark frame. The edges are the columns and rows of that frame."""
    left, right, top, bottom = edges
    grain = p.noise(3, 16)
    for y in range(SIZE):
        for x in range(SIZE):
            if x <= left or x >= right or y <= top or y >= bottom:
                colour = shade(CHEST_FRAME, 1 + p.spread(0.06) + 0.12 * (y == top or x == left))
            elif seam is not None and y in (seam, seam + 1):
                colour = shade(CHEST_FRAME, 0.72 if y == seam else 1.1)
            else:
                colour = shade(CHEST_WOOD, (0.9 if y % 4 == 3 else 1.02) * (1 + 0.08 * grain(x, y) + p.spread(0.03)))
            p.put(x, y, colour)


DRAWINGS.update(
    chest_top=lambda p: chest_boards(p, (1, 14, 1, 14)),
    chest_side=lambda p: chest_boards(p, (1, 14, 2, 15), 6),
    wide_chest_top=lambda p: chest_boards(p, (1, 99, 1, 14)),
    wide_chest_side=lambda p: chest_boards(p, (1, 99, 2, 15), 6),
)


@draws
def chest_latch(p):
    p.fill(lambda x, y: shade("c3cbd0", 1.12 - 0.09 * (y - 5) + p.spread(0.03)))


@draws
def glass(p):
    """Only its edges and a few reflections."""
    for i in range(SIZE):
        for x, y in (i, 0), (0, i), (i, 15), (15, i):
            p.put(x, y, "d3e8ec" if x == 0 or y == 0 else "aecdd4")
    for x, y, length in (3, 5, 3), (3, 8, 5), (10, 13, 3):
        p.line(x, y, 1, -1, ["eef9fb"] * length)


@draws
def bookshelf(p):
    """Two boards with books, no two of the same size beside each other."""
    onto(p, "oak_planks")
    covers = ["8c3b2e", "3d5f7d", "5d6f36", "b08a3c", "6a4a78", "7d5a3c", "2f6a62", "9a5a2c", "4a4f6b", "a3473f"]
    for top in (1, 9):
        for x in range(1, 15):
            for y in range(top, top + 6):
                p.put(x, y, shade("38281a", 1 + p.spread(0.06)))
        x, before = 1, None
        while x < 15:
            wide, high = p.pick((1, 2, 2, 2, 3)), p.pick((4, 5, 5, 6))
            cover = p.pick([c for c in covers if c != before])
            before = cover
            wide = min(wide, 15 - x)
            for i in range(wide):
                for y in range(top + 6 - high, top + 6):
                    tone = (1.14 if i == 0 else 0.84 if i == wide - 1 and wide > 1 else 1) * (1.08 if y == top + 6 - high else 1)
                    p.put(x + i, y, shade(cover, tone + p.spread(0.03)))
            if wide > 1 and p.random() < 0.6:  # A title in gold.
                y = top + 8 - high
                for i in range(wide):
                    p.put(x + i, y, shade("d9b868", 1 - 0.14 * i))
            x += wide
            if p.random() < 0.18:
                x += 1  # Somebody is reading this one.


@draws
def tnt(p):
    """A bundle in two dark straps, with a black burst on a brass warning plate."""
    for y in range(SIZE):
        for x in range(SIZE):
            colour = ["792423", "ec6751", "ce4231", "ad3027"][x % 4]
            if y in (2, 3, 12, 13):
                colour = ("626164" if y in (2, 12) else "302e32") if x % 6 else "93887b"
            p.put(x, y, shade(colour, 1 + p.spread(0.06)))
    p.stamp(3, 4, ["..yyyyyy..", ".yybybyyy.", "yyybbybyyy", "ybbbbbbbyy", "yybbbbbbyy", "yybybbybyy", ".yybyybyy.", "..yyyyyy.."],
            {"y": "f5c550", "b": "362926"})


@draws
def tnt_bottom(p):
    p.fill(lambda x, y: shade("832620" if x % 4 in (0, 3) and y % 4 in (0, 3) else "d9553f", 1 + p.spread(0.08)))


@draws
def tnt_top(p):
    tnt_bottom(p)
    p.stamp(5, 2, ["....kk", "...kks", "..kks.", "..ks..", ".okko.", "okskko", "okkko.", ".ooo.."], {"o": "6b2d21", "k": "312421", "s": "b19473"})


@draws
def copper_rod(p):
    p.fill(lambda x, y: shade("c27346", (1.22 if x % 4 == 1 else 0.79 if x % 4 == 3 else 1) + p.spread(0.06)))


@draws
def copper_tip(p):
    p.fill(lambda x, y: shade("f7b17f", 1 + p.spread(0.1)))
