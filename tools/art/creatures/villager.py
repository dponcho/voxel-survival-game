"""The people of the villages: a long tunic with a belt, rolled-up sleeves, stout boots and an open face. Cloth, skin and
hair are drawn in light greys, because the game dyes them; figures.h says who wears which colour, and who has a straw
hat, a hood or a beard."""
from .brush import *  # noqa: F403

SKIN, CLOTH = ["dcd2ca", "e8dfd8", "f2ebe5", "faf5f0"], ["b9b6b0", "c8c5bf", "d6d3cd", "e2dfd9"]
STRAW, LEATHER, LINEN = ["b08a3e", "c39d4c", "d6b25f", "e4c678"], ["4a3323", "5a4030", "6b4d39", "7a5a43"], ["cbbf9f", "d8cdaf", "e4dabf", "eee6d0"]


@draws("villager_head", "villager_hand")
def villager_skin(b):
    b.fill(SKIN, 2.6, 1, 0.12)
    if b.name == "VILLAGER_HEAD":
        # Two calm eyes, warm cheeks, a small nose and the start of a smile.
        b.front.rows("....... .bb.bb. .we.ew. ..e.e.. .c.n.c. ..mmm.. .......", {"b": "8d7768", "w": "fbf8f2", "e": "3a3a44", "c": "f0b9a4", "n": "cdb5a6", "m": "b9826f"})
        b.fades(0.9, 1)
    else:
        for side in b.around:
            for x in range(1, side.wide, 2):
                side.tone(x, side.high - 1, 0.86)


@draws("villager_hair", "villager_bun", "villager_beard")
def villager_hair(b):
    b.fill(["9f9f9f", "b8b8b8", "d2d2d2", "ececec"], 1.3, 0.35, 0.3)
    if b.name == "VILLAGER_HAIR":
        b.fringe(2, [b.right, b.left, b.back])
        for x in range(b.front.wide):  # The face stays free, below a parting.
            for y in range(1 if x in (2, 3) else 2 if x in (1, 4, 5) else 3, b.front.high):
                b.front.cut(x, y)
        for side in (b.right, b.left):  # And so do the ears.
            for x in range(3):
                front = side.wide - 1 - x if side is b.right else x
                for y in range(4 - x // 2, side.high):
                    side.cut(front, y)
        for x in range(b.bottom.wide):
            for y in range(b.bottom.high):
                b.bottom.cut(x, y)
    if b.name == "VILLAGER_BEARD":
        b.fringe(2)
        b.front.rows("__..__ ......", {})


@draws("villager_body", "villager_skirt", "villager_sleeve", "villager_hood")
def villager_cloth(b):
    b.fill(CLOTH, 2.2, 0.4, 0.2)
    for side in b.around:  # Folds that run down.
        for x in range(side.wide):
            if (x * 5 + len(side.name)) % 7 < 2:
                for y in range(side.high):
                    side.tone(x, y, 0.93)
    if b.name == "VILLAGER_BODY":
        b.front.rows("..cssc.. ...ss... ...cc... ....t... ....t...", {"c": "f6f2ea", "s": "d8c3b2", "t": "9d988f"})
        for side in (b.back, b.right, b.left):
            for x in range(side.wide):
                side.put(x, 0, "f6f2ea")
    if b.name == "VILLAGER_SKIRT":
        for side in b.around:  # A woven hem.
            for x in range(side.wide):
                side.put(x, side.high - 1, "f6f2ea" if x % 2 else "a9a59d")
                side.put(x, side.high - 2, "a9a59d" if x % 2 else "f6f2ea")
            side.tone(0, 0, 0.9)
        b.bottom.box.fades(0.94, 1)
        for x in range(b.bottom.wide):
            for y in range(b.bottom.high):
                b.bottom.tone(x, y, 0.55)
    if b.name == "VILLAGER_SLEEVE":
        for side in b.around:
            for x in range(side.wide):
                side.put(x, side.high - 1, "f6f2ea")
    if b.name == "VILLAGER_HOOD":
        for x in range(1, b.front.wide - 1):
            for y in range(1 + (x in (1, b.front.wide - 2)), b.front.high):
                b.front.cut(x, y)
        for x in range(b.front.wide):
            for y in range(b.front.high):
                if b.front.box.sheet.getpixel((b.front.left + x, b.front.top + y))[3] and (x in (0, b.front.wide - 1) or y <= 1):
                    b.front.tone(x, y, 1.08)
        for x in range(b.bottom.wide):
            for y in range(b.bottom.high):
                b.bottom.cut(x, y)


@draws("villager_belt", "villager_boot")
def villager_leather(b):
    b.fill(LEATHER, 1.8)
    if b.name == "VILLAGER_BELT":
        b.front.rows("...oo.... ...oo....", {"o": "c9a24a"})
        b.front.put(4, 1, "8a6c2c")
        b.left.rows(".pp... .pp...", {"p": "3c2a1d"})
    else:
        for side in b.around:
            for x in range(side.wide):
                for y in range(3):  # The trousers above it.
                    side.put(x, y, b.dice.choice(["5d584e", "6a6459", "747063"]))
                side.tone(x, 3, 1.25)
                side.tone(x, side.high - 1, 0.6)


@draws("villager_apron")
def villager_apron(b):
    b.fill(LINEN, 2.0, 0.6, 0.2)
    b.front.rows("l....l ...... ...... ...... ...... ...... .pppp. .p..p. .p..p. .pppp. ...... ......", {"l": "a9966a", "p": "b8a988"})
    for x, y in ((1, 4), (4, 10), (2, 11)):
        b.front.tone(x, y, 0.88)
    b.fades(0.88, 1)


@draws("villager_brim", "villager_crown")
def villager_straw(b):
    b.fill(STRAW, 1.6, 1, 0.45)
    for side in (b.top, b.bottom):  # Plaited in rings.
        for x in range(side.wide):
            for y in range(side.high):
                ring = max(abs(x - side.wide // 2), abs(y - side.high // 2))
                side.tone(x, y, 0.88 if ring % 2 else 1.04)
    if b.name == "VILLAGER_BRIM":
        for x in range(b.top.wide):
            for y in range(b.top.high):
                edge = max(abs(x - 6), abs(y - 6))
                if edge == 6 and b.dice.random() < 0.3:
                    b.top.cut(x, y)
                    b.bottom.cut(x, b.top.high - 1 - y)
                b.bottom.tone(x, y, 0.8)
    else:
        for side in b.around:  # The band.
            for x in range(side.wide):
                side.put(x, side.high - 1, "7b3f33")
