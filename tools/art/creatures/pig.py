"""The pig: dark, with a light band over its shoulders."""
from .brush import *  # noqa: F403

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
