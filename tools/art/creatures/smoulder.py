"""The smoulder: a cairn of stones with embers inside."""
from .brush import *  # noqa: F403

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
