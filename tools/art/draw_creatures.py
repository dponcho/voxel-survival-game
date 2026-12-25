#!/usr/bin/env python3
"""Draws the unfolded pictures of everything that creatures are built from into
game/art/creatures.png.

The parts, their sizes and their order come from native/sandbox_world/core/figures.h. Each part
is a box, and its picture shows all six sides, 16 pixels to a block:

            top     bottom
    right   front   left    back

To add a part, name it there and draw it here: a function with its name in small letters. An
alpha of GLOWS means that a pixel shines by itself, and 0 that there is a hole.

All of it is original work. Run it with: python3 tools/art/draw_creatures.py
"""
import math
import random
import sys

from PIL import Image

import lists

SHEET = lists.ROOT / "game/art/creatures.png"
ACROSS = 256
GLOWS = 170
SIDES = ("right", "front", "left", "back")
DRAWINGS = {}


def draws(*names):
    def keep(draw):
        for name in names or (draw.__name__,):
            DRAWINGS[name.upper()] = draw
        return draw
    return keep


def colour(text):
    return tuple(bytes.fromhex(text)) if isinstance(text, str) else tuple(text)


def shade(text, factor):
    return tuple(max(0, min(255, round(part * factor))) for part in colour(text))


def mix(a, b, share):
    return tuple(round(m + (n - m) * share) for m, n in zip(colour(a), colour(b)))


class Side:
    """One side of a box, seen from outside. (0, 0) is its upper left corner."""

    def __init__(self, box, name, left, top, wide, high):
        self.box, self.name, self.left, self.top, self.wide, self.high = box, name, left, top, wide, high

    def put(self, x, y, value, alpha=255):
        if 0 <= x < self.wide and 0 <= y < self.high:
            self.box.sheet.putpixel((self.left + x, self.top + y), (*colour(value), alpha))

    def get(self, x, y):
        return self.box.sheet.getpixel((self.left + x, self.top + y))[:3]

    def tone(self, x, y, factor):
        if 0 <= x < self.wide and 0 <= y < self.high:
            r, g, b, a = self.box.sheet.getpixel((self.left + x, self.top + y))
            self.box.sheet.putpixel((self.left + x, self.top + y), (*shade((r, g, b), factor), a))

    def cut(self, x, y):
        if 0 <= x < self.wide and 0 <= y < self.high:
            self.box.sheet.putpixel((self.left + x, self.top + y), (0, 0, 0, 0))

    def rows(self, rows, colours, x=0, y=0):
        """A map of letters. A dot leaves what is there, and an underscore makes a hole."""
        for j, row in enumerate(rows.split()):
            for i, letter in enumerate(row):
                if letter == "_":
                    self.cut(x + i, y + j)
                elif letter != ".":
                    value = colours[letter]
                    self.put(x + i, y + j, value[1:] if value.startswith("*") else value, GLOWS if value.startswith("*") else 255)


class Box:
    def __init__(self, sheet, name, left, top, wide, high, deep):
        self.sheet, self.name, self.dice = sheet, name, random.Random(name)
        self.wide, self.high, self.deep = wide, high, deep
        self.top = Side(self, "top", left + deep, top, wide, deep)
        self.bottom = Side(self, "bottom", left + deep + wide, top, wide, deep)
        self.right = Side(self, "right", left, top + deep, deep, high)
        self.front = Side(self, "front", left + deep, top + deep, wide, high)
        self.left = Side(self, "left", left + deep + wide, top + deep, deep, high)
        self.back = Side(self, "back", left + 2 * deep + wide, top + deep, wide, high)
        self.around = [self.right, self.front, self.left, self.back]
        self.all = [self.top, self.bottom, *self.around]
        # A smooth random field in space, so that the sides meet without a seam.
        self.knots = {}

    def knot(self, *at):
        if at not in self.knots:
            self.knots[at] = random.Random(f"{self.name} {at}").random()
        return self.knots[at]

    def place(self, side, x, y):
        """Where a pixel is in space, in pixels."""
        w, d = self.wide, self.deep
        return {"front": (w - x, y, 0), "right": (w, y, d - x), "left": (0, y, x), "back": (x, y, d), "top": (w - x, 0, d - y), "bottom": (w - x, self.high, d - y)}[side.name]

    def field(self, side, x, y, size, squeeze=1.0):
        """From 0 to 1, in lumps of this size. With "squeeze" below one they are stretched upwards."""
        i, j, k = self.place(side, x, y)
        i, j, k = i / size, j / size * squeeze, k / size
        a, b, c = math.floor(i), math.floor(j), math.floor(k)
        total = 0
        for m in (0, 1):
            for n in (0, 1):
                for o in (0, 1):
                    weight = (i - a if m else 1 - i + a) * (j - b if n else 1 - j + b) * (k - c if o else 1 - k + c)
                    total += weight * self.knot(a + m, b + n, c + o)
        return total

    def fill(self, colours, size=2.5, squeeze=1.0, grain=0.25, sides=None):
        """Mottled in these colours, from the darkest to the lightest."""
        for side in sides or self.all:
            for x in range(side.wide):
                for y in range(side.high):
                    level = self.field(side, x, y, size, squeeze) * (1 - grain) + self.dice.random() * grain
                    level = min(max((level - 0.5) * 1.7 + 0.5, 0), 0.999)
                    side.put(x, y, colours[int(level * len(colours))])

    def fades(self, factor=0.8, rows=2):
        """Darker towards its lower edge, as if something stood in the way of the light."""
        for side in self.around:
            for x in range(side.wide):
                for n in range(rows):
                    side.tone(x, side.high - 1 - n, factor + (1 - factor) * n / rows)
        for x in range(self.bottom.wide):
            for y in range(self.bottom.high):
                self.bottom.tone(x, y, factor)

    def fringe(self, depth, sides=None):
        """The lower edge hangs down in strands of different length."""
        for side in sides or self.around:
            for x in range(side.wide):
                for n in range(self.dice.randint(0, depth)):
                    side.cut(x, side.high - 1 - n)


# ---- The cow: shaggy and russet, with a fringe over its eyes and wide horns ----

COAT = ["6a3517", "7d4320", "8f4f27", "a15d2f", "b56e3a"]


@draws("cow_body", "cow_hump", "cow_leg", "cow_head", "cow_tuft")
def cow_fur(b):
    b.fill(COAT, 2.2, 0.35, 0.3)
    b.fades(0.78, 3)
    if b.name == "COW_BODY":
        for side in b.around:
            for x in range(side.wide):  # Longer hair at the belly.
                for n in range(b.dice.randint(1, 4)):
                    side.put(x, side.high - 1 - n, b.dice.choice(COAT[:3]))
    if b.name == "COW_LEG":
        for side in b.around:
            side.rows("dddd dhdd".replace("d", "k").replace("h", "l"), {"k": "332720", "l": "46372c"}, 0, side.high - 2)
        b.bottom.rows("kkkk kkkk kkkk kkkk", {"k": "2b211b"})
    if b.name == "COW_HEAD":
        for side, x in ((b.right, 5), (b.left, 1)):
            side.rows("kw kk", {"k": "1c130e", "w": "efe6da"}, x, 3)
        b.front.rows("k......k k......k", {"k": "1c130e"}, 0, 3)


@draws("cow_fringe")
def cow_fringe(b):
    b.fill(["8f4f27", "a15d2f", "b56e3a", "c67f47", "d69458"], 1.6, 0.25, 0.35)
    b.fringe(3, [b.front])
    b.fringe(3, [b.right, b.left])


@draws("cow_muzzle")
def cow_muzzle(b):
    b.fill(["c49a80", "d0a88e", "dbb69d", "e5c4ad"], 2.5)
    b.fades(0.85, 1)
    b.front.rows("...... .n..n. ...... .mmmm.", {"n": "5d3a30", "m": "8d5f50"})


@draws("cow_horn", "cow_tip")
def cow_horn(b):
    b.fill(["c9bc9c", "d8ccae", "e4dac0"], 2.5)
    if b.name == "COW_TIP":
        for side in b.around:
            for x in range(side.wide):
                side.put(x, 0, "3f362f")
                side.put(x, 1, "7a6d5c")
        b.top.rows("kk kk", {"k": "2f2823"})


@draws("cow_ear")
def cow_ear(b):
    b.fill(COAT[1:4], 1.5)
    b.front.rows(".... .ppp", {"p": "c49a80"})


@draws("cow_tail")
def cow_tail(b):
    b.fill(COAT[1:4], 1.5)


# ---- The pig: dark, with a light band over its shoulders ----

DARK_PIG, LIGHT_PIG = ["352f33", "3f383c", "494146"], ["d29a86", "dba793", "e4b5a2", "ecc3b2"]


@draws("pig_body")
def pig_body(b):
    b.fill(DARK_PIG, 2.5)
    for side in b.all:
        for x in range(side.wide):
            for y in range(side.high):
                deep = b.place(side, x, y)[2]
                if 1.5 + b.field(side, x, y, 2) * 1.5 < deep < 5.5 + b.field(side, x, y, 2.4) * 2:
                    side.put(x, y, b.dice.choice(LIGHT_PIG[:3]))
    b.fades(0.82, 2)


@draws("pig_leg", "pig_head", "pig_ear")
def pig_dark(b):
    b.fill(DARK_PIG, 2)
    b.fades(0.85, 1)
    if b.name == "PIG_LEG":
        for side in b.around:
            side.rows("hhh", {"h": "a08a7c"}, 0, side.high - 1)
    if b.name == "PIG_HEAD":
        for side, x in ((b.right, 4), (b.left, 1)):
            side.rows("wk", {"k": "120e10", "w": "e9e2dd"} if side is b.right else {"w": "120e10", "k": "e9e2dd"}, x, 2)
        b.front.rows("........ ........ k......k ........ ..pppp.. .pppppp.", {"k": "120e10", "p": LIGHT_PIG[0]})
    if b.name == "PIG_EAR":
        b.back.rows(".p. .p. ...", {"p": "8d6a62"})


@draws("pig_snout")
def pig_snout(b):
    b.fill(LIGHT_PIG, 2)
    b.front.rows(".... n..n ....", {"n": "7c4a42"})


@draws("pig_tail", "pig_curl")
def pig_tail(b):
    b.fill(DARK_PIG, 1.5)


# ---- The sheep: white wool, a dark face and dark legs ----

FACE = ["27211f", "302927", "3a3230"]


@draws("sheep_wool", "sheep_cap", "sheep_tail")
def sheep_wool(b):
    """In greys, which take the colour of the wool."""
    b.fill(["c9c9c9", "dcdcdc", "ececec", "ffffff"], 1.7, 1, 0.35)
    for side in b.all:  # Curls.
        for n in range(side.wide * side.high // 9):
            x, y = b.dice.randrange(side.wide), b.dice.randrange(side.high)
            for i, j, light in ((0, 0, 1.12), (1, 0, 1.12), (-1, 1, 1.05), (0, 1, 0.84), (1, 1, 0.8)):
                side.tone(x + i, y + j, light)
    b.fades(0.82, 2)
    if b.name == "SHEEP_WOOL":
        b.fringe(1)


@draws("sheep_body")
def sheep_body(b):
    b.fill(["cdb8a0", "d9c6af", "e3d2bd", "eadccb"], 2.2)
    b.fades(0.85, 2)


@draws("sheep_leg", "sheep_head", "sheep_ear")
def sheep_dark(b):
    b.fill(FACE, 2)
    if b.name == "SHEEP_LEG":
        for side in b.around:
            side.rows("hhh", {"h": "171312"}, 0, side.high - 1)
    if b.name == "SHEEP_HEAD":
        b.right.rows("ea ka", {"e": "d9a441", "a": "8c6420", "k": "0d0a09"}, 4, 1)
        b.left.rows("ae ak", {"e": "d9a441", "a": "8c6420", "k": "0d0a09"}, 1, 1)
        b.front.rows("..... ..... ..... .lll. .n.n. ..m..", {"l": "433a37", "n": "0f0c0b", "m": "56494a"})
    if b.name == "SHEEP_EAR":
        b.front.rows(".... .ppp", {"p": "6b5450"})


# ---- The hen: russet, with a dark tail ----

RUSSET = ["78361a", "8c4220", "a05028", "b36032"]


@draws("hen_body", "hen_wing")
def hen_feathers(b):
    b.fill(RUSSET, 1.8)
    for side in b.around:
        for y in range(1, side.high, 2):  # Rows of feathers.
            for x in range(y // 2 % 2, side.wide, 2):
                side.tone(x, y, 0.82)
    b.fades(0.85, 1)
    if b.name == "HEN_WING":
        for side in (b.right, b.left):
            side.rows("...... ...... .kkkk. kkkkk.", {"k": "3a2a2c"})


@draws("hen_neck")
def hen_neck(b):
    b.fill(["a8571f", "bd6b28", "cf8036", "dc9548"], 1.6, 0.6)
    b.right.rows("ko", {"k": "140d0a", "o": "e8c07a"}, 0, 1)
    b.left.rows("ok", {"k": "140d0a", "o": "e8c07a"}, 1, 1)


@draws("hen_tail")
def hen_tail(b):
    b.fill(["1f2026", "2a2c34", "2d4a45", "37424c"], 1.5, 0.4)
    for x in (0, 3):
        b.front.cut(x, 0)
        b.back.cut(x, 0)


@draws("hen_comb", "hen_wattle")
def hen_red(b):
    b.fill(["a81f22", "c22a2b", "d63c36"], 1.5)
    if b.name == "HEN_COMB":
        b.right.cut(1, 0)
        b.left.cut(1, 0)


@draws("hen_beak", "hen_leg", "hen_foot")
def hen_yellow(b):
    b.fill(["c98d28", "dba038", "e8b44e"], 1.5)
    if b.name == "HEN_FOOT":
        for side in b.around:
            side.rows("yyy", {"y": "b67c22"})


# ---- The zombie: somebody who has been in the ground for long, in what is left of a shroud ----

ASHEN, LINEN = ["6d6874", "7b7683", "898490", "97929c"], ["6f6650", "837a61", "978e73", "a89f85"]


@draws("zombie_head", "zombie_jaw", "zombie_arm", "zombie_leg")
def zombie_skin(b):
    b.fill(ASHEN, 2.2)
    for side in b.all:
        for n in range(side.wide * side.high // 22 + 1):  # Where it is falling apart.
            x, y = b.dice.randrange(side.wide), b.dice.randrange(side.high)
            side.put(x, y, b.dice.choice(["56505e", "5d3438", "6c3c3e"]))
    if b.name == "ZOMBIE_HEAD":
        b.front.rows("....... ....... .kk.kk. .kg.gk. ..k.k.. ...n... .......", {"k": "1d1920", "g": "*d7f0a4", "n": "3a3340"})
        b.fades(0.85, 1)
    if b.name == "ZOMBIE_JAW":
        b.front.rows("tktkt .....", {"t": "cfc6a8", "k": "1d1920"})
        for x in range(b.top.wide):
            for y in range(b.top.high):
                b.top.put(x, y, "2b1c22")
    if b.name == "ZOMBIE_ARM":
        for side in b.around:  # A sleeve that ends in rags.
            for x in range(side.wide):
                for y in range(b.dice.randint(3, 6)):
                    side.put(x, y, b.dice.choice(LINEN[:3]))
            side.rows("kkk", {"k": "4c4652"}, 0, side.high - 1)
        for x in range(b.top.wide):
            for y in range(b.top.high):
                b.top.put(x, y, b.dice.choice(LINEN[1:]))
    if b.name == "ZOMBIE_LEG":
        for side in b.around:
            for x in range(side.wide):
                for y in range(b.dice.randint(5, 8)):
                    side.put(x, y, b.dice.choice(LINEN[:3]))
        b.fades(0.8, 2)


@draws("zombie_hair")
def zombie_hair(b):
    b.fill(["2b2622", "38322c", "453d35"], 1.4, 0.3)
    b.fringe(3)
    for side in b.around:
        for x in range(side.wide):
            if b.dice.random() < 0.3:
                for y in range(1, side.high):
                    side.cut(x, y)
    for x in range(b.front.wide):  # Its face stays free.
        for y in range(2, b.front.high):
            b.front.cut(x, y)
    for n in range(9):
        b.top.cut(b.dice.randrange(8), b.dice.randrange(8))
    for x in range(b.bottom.wide):
        for y in range(b.bottom.high):
            b.bottom.cut(x, y)


@draws("zombie_body", "zombie_rags")
def zombie_cloth(b):
    b.fill(LINEN, 2.4, 0.5)
    for side in b.around:
        for n in range(3):  # Earth and old stains.
            x, y = b.dice.randrange(side.wide), b.dice.randrange(side.high)
            for i, j in ((0, 0), (1, 0), (0, 1), (1, 1), (-1, 1)):
                if b.dice.random() < 0.8:
                    side.put(x + i, y + j, b.dice.choice(["544a38", "5f5440", "4a3a30"]))
    if b.name == "ZOMBIE_BODY":
        b.front.rows("..aaaa.. ...aa... ....a... ........ ........ ........ ........ .......r ......rr", {"a": ASHEN[1], "r": "4e2b2d"})
        for side in b.around:  # A rope around the waist.
            for x in range(side.wide):
                side.put(x, side.high - 2, ("7a5a34", "8f6c40")[x % 2])
    else:
        b.fringe(4)
        for x in range(b.bottom.wide):
            for y in range(b.bottom.high):
                b.bottom.cut(x, y)
                b.top.cut(x, y)


# ---- The skeleton: an archer ----

BONE = ["a89c7e", "bdb294", "cfc5a9", "ddd5bd"]


@draws("skeleton_skull", "skeleton_jaw", "skeleton_spine", "skeleton_ribs", "skeleton_hips", "skeleton_arm", "skeleton_leg")
def skeleton_bones(b):
    b.fill(BONE, 2)
    if b.name == "SKELETON_SKULL":
        b.front.rows("....... ....... kkk.kkk kgk.kgk .k.k.k. ...k...", {"k": "201a16", "g": "*8fd0ea"})
        b.right.rows("...c... ..c....", {"c": "8d8166"}, 0, 1)
        b.fades(0.86, 1)
    if b.name == "SKELETON_JAW":
        b.front.rows("tktkt .....", {"t": "e8e2cf", "k": "201a16"})
        for x in range(b.top.wide):
            for y in range(b.top.high):
                b.top.put(x, y, "2c241d")
    if b.name == "SKELETON_SPINE":
        for side in b.around:
            for y in range(1, side.high, 2):
                for x in range(side.wide):
                    side.put(x, y, "8d8166")
    if b.name == "SKELETON_RIBS":
        for side in b.around:
            for y in range(1, side.high, 2):
                for x in range(side.wide):
                    if not (side is b.front and x in (3, 4)) and not (side is b.back and x in (3, 4)):
                        side.cut(x, y)
        for x in range(b.top.wide):
            for y in range(b.top.high):
                if (y in (1, 2, 3)) and x not in (3, 4):
                    b.top.cut(x, y)
                b.bottom.cut(x, y)
    if b.name in ("SKELETON_ARM", "SKELETON_LEG"):
        for side in b.around:  # Joints.
            side.rows("jj", {"j": "8d8166"}, 0, 6)
            side.rows("jj", {"j": "9a8f72"}, 0, side.high - 1)


@draws("quiver")
def quiver(b):
    b.fill(["4f3119", "5f3d21", "6f4a2a"], 1.8)
    for side in b.around:
        side.rows("sss", {"s": "9a7a48"}, 0, 1)
        side.rows("sss", {"s": "3b2412"}, 0, side.high - 1)
    b.top.rows("kkk kkk kkk", {"k": "1c120a"})


@draws("quiver_arrows")
def quiver_arrows(b):
    for n, side in enumerate(b.around):
        side.rows(("r_w r_w h_h", "w_r w_r h_h")[n % 2], {"r": "a8332c", "w": "e6e2d6", "h": "8f6737"})
    for side in (b.top, b.bottom):
        for x in range(side.wide):
            for y in range(side.high):
                side.cut(x, y)


@draws("bow_grip", "bow_limb")
def bow(b):
    b.fill(["5a3d20", "734f2a", "8f6737"], 1.5, 0.5)
    if b.name == "BOW_GRIP":
        for side in b.around:
            side.rows("l l", {"l": "3b2412"}, 0, 2)


@draws("bow_string")
def bow_string(b):
    b.fill(["c9c4b6", "dcd8cc"], 2)


# ---- The spider: brown and hairy, with pale arrows on its back ----

HAIR = ["3b2c1f", "4a3828", "594532", "69533d"]


@draws("spider_chest", "spider_belly", "spider_head", "spider_fang", "spider_thigh", "spider_shin")
def spider_hair(b):
    b.fill(HAIR, 1.8, 1, 0.4)
    if b.name == "SPIDER_BELLY":
        for y in range(1, b.top.high, 3):
            for x in range(b.top.wide):
                off = abs(x - 5)
                if off < 5 and y + off // 2 < b.top.high:
                    b.top.put(x, y + off // 2, "a68f68" if off < 3 else "86714f")
        b.back.rows("....aaa.... ...a...a...", {"a": "86714f"}, 0, 1)
        b.fades(0.75, 3)
    if b.name == "SPIDER_CHEST":
        for y in range(b.top.high):
            b.top.put(3, y, "86714f")
            b.top.put(4, y, "9a845d")
        b.fades(0.8, 2)
    if b.name == "SPIDER_HEAD":
        b.front.rows("e.....e ..e.e.. .EE.EE. .EE.EE. .......", {"e": "*ffc45a", "E": "*ff9e2c"})
        for x, y in ((1, 2), (4, 2)):  # A glint in each of the large ones.
            b.front.put(x, y, "fff0c0", GLOWS)
    if b.name == "SPIDER_FANG":
        for side in b.around:
            side.rows("ff kk", {"f": "2a1d14", "k": "120c08"}, 0, 1)
    if b.name in ("SPIDER_THIGH", "SPIDER_SHIN"):
        for side in b.all:  # Bands around the legs.
            for x in range(side.wide):
                for y in range(side.high):
                    along = b.place(side, x, y)[0]
                    if along % 4 < 1:
                        side.put(x, y, "8d7753")


# ---- The smoulder: a cairn of stones with embers inside ----

GREYS = {
    "STONE_FOOT": ["505357", "5c5f63", "686b70"], "STONE_ONE": ["66696d", "75787c", "84878b", "92959a"], "STONE_TWO": ["736a60", "82786d", "91877b", "a0968a"],
    "STONE_THREE": ["515960", "5d666e", "6a737c", "78828b"], "STONE_FACE": ["6c6f70", "7b7e80", "8a8d90", "999ca0"], "STONE_CROWN": ["7c766c", "8b857a", "9a9489"],
}


@draws(*GREYS)
def stone(b):
    b.fill(GREYS[b.name], 2.6, 1, 0.3)
    for side in b.around:
        for x in range(side.wide):
            side.tone(x, 0, 1.12)
        for x, y in ((0, 0), (side.wide - 1, 0), (0, side.high - 1), (side.wide - 1, side.high - 1)):
            side.tone(x, y, 0.8)
    b.fades(0.8, 1)
    if b.name in ("STONE_ONE", "STONE_THREE", "STONE_FACE"):  # Moss where the rain stays.
        for n in range(b.wide):
            x, y = b.dice.randrange(b.top.wide), b.dice.randrange(b.top.high)
            for i, j in ((0, 0), (1, 0), (0, 1)):
                b.top.put(x + i, y + j, b.dice.choice(["5d6b3a", "6d7c45", "7b8a50"]))
    if b.name != "STONE_CROWN":  # The glow from inside falls on what is turned towards it.
        for side in (b.bottom, b.top)[: 1 if b.name == "STONE_FACE" else 2]:
            for x in range(1, side.wide - 1):
                for y in range(1, side.high - 1):
                    off = max(abs(x - side.wide / 2 + 0.5) / side.wide, abs(y - side.high / 2 + 0.5) / side.high) * 2
                    if off < 0.8 and b.dice.random() < 0.9 - off * 0.6:
                        side.put(x, y, mix("ff8a2a", "7a2e12", off), GLOWS)
    if b.name == "STONE_FACE":
        b.front.rows("....... .hh.hh. .ee.ee. ....... ..c.c..", {"h": "4a4c4e", "e": "*ff9a2e", "c": "*b5431a"})
        for x in (1, 4):
            b.front.put(x + (x == 1), 2, "ffd77a", GLOWS)
    else:
        for side in b.around:  # Cracks.
            x, y = b.dice.randrange(side.wide), 0
            while y < side.high - 1:
                side.tone(x, y, 0.62)
                x, y = x + b.dice.choice((-1, 0, 1)), y + 1


@draws("embers")
def embers(b):
    b.fill(["7a2410", "b53d16", "e8641e", "ff9430", "ffc85c"], 1.6, 1, 0.45)
    for side in b.all:
        for x in range(side.wide):
            for y in range(side.high):
                side.put(x, y, side.get(x, y), GLOWS)


# ---- Arrows and flames ----

@draws("arrow_shaft", "arrow_head", "arrow_fletch_flat", "arrow_fletch_tall")
def arrow(b):
    if b.name == "ARROW_SHAFT":
        b.fill(["734f2a", "8f6737"], 1.5)
    elif b.name == "ARROW_HEAD":
        b.fill(["7d858b", "a4adb3", "c9d0d4"], 1.5)
    else:
        for side in b.all:
            for x in range(side.wide):
                for y in range(side.high):
                    side.put(x, y, b.dice.choice(["e6e2d6", "d2cdbd"]) if (x + y) % 3 else "a8332c")


@draws("flame_1", "flame_2", "flame_3", "flame_4")
def flame(b):
    dice = random.Random(b.name)
    tongues = [(dice.uniform(0, 16), dice.uniform(1.6, 3.4), dice.uniform(7, 15)) for _ in range(9)]
    for side in (b.front, b.back):
        for x in range(side.wide):
            for y in range(side.high):
                up = side.high - y
                heat = max((1 - up / high) * 1.25 - abs((x + 0.5 - middle + 8) % 16 - 8) / wide * (0.45 + 0.75 * up / high) for middle, wide, high in tongues)
                if heat > 0.02 and up > 0:
                    side.put(x, y, ["dc4310", "f7781a", "ffae2e", "ffdc6a", "fff4bc"][min(int(heat * 6), 4)], GLOWS)


# ---- The sheet ----

def main():
    parts = lists.parts()
    missing = [name for name, *_ in parts if name not in DRAWINGS]
    if missing:
        sys.exit(f"tools/art/draw_creatures.py has no drawing for: {', '.join(missing)}")
    places, x, y, high = [], 0, 0, 0
    for name, wide, tall, deep in parts:  # As PartLayout does it.
        across = 2 * (wide + deep) + 1
        if x + across > ACROSS:
            x, y, high = 0, y + high, 0
        places.append((x, y))
        x, high = x + across, max(high, tall + deep + 1)
    sheet = Image.new("RGBA", (ACROSS, y + high), (0, 0, 0, 0))
    for (name, wide, tall, deep), (left, top) in zip(parts, places):
        DRAWINGS[name](Box(sheet, name, left, top, wide, tall, deep))
    # Holes take the colour of what is beside them, so that no dark rim shows from afar.
    sheet.save(SHEET)
    print(f"{len(parts)} parts, {ACROSS} x {y + high} pixels")


if __name__ == "__main__":
    main()
