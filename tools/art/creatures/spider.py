"""The spider: brown and hairy, with pale arrows on its back."""
from .brush import *  # noqa: F403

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
