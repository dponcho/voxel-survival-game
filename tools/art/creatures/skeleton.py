"""The skeleton: an archer."""
from .brush import *  # noqa: F403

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
