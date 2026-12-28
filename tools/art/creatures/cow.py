"""The cow: shaggy and russet, with a fringe over its eyes and wide horns."""
from .brush import *  # noqa: F403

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
