"""The hen: russet, with a dark tail."""
from .brush import *  # noqa: F403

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
