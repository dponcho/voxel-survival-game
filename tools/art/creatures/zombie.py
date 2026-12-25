"""The zombie: somebody who has been in the ground for long, in what is left of a shroud."""
from .brush import *  # noqa: F403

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
