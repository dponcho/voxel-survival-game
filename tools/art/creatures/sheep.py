"""The sheep: white wool, a dark face and dark legs."""
from .brush import *  # noqa: F403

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
