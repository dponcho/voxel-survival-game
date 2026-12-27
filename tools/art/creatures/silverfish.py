"""The silverfish that sits in old walls, and the sword of the charred skeletons."""
from .brush import *  # noqa: F403

SCALES = ["7d878f", "929da5", "a9b4bb", "c3cdd2"]


@draws("fish_head", "fish_back", "fish_waist", "fish_end")
def silverfish(b):
    b.fill(SCALES, 1.8, 1, 0.3)
    for side in (b.top, b.right, b.left):  # Rings around its body.
        for x in range(side.wide):
            for y in range(side.high):
                if (y if side is b.top else x) % 2:
                    side.tone(x, y, 0.8)
    for x in range(b.top.wide):  # A lighter back.
        for y in range(b.top.high):
            if x in (b.top.wide // 2, (b.top.wide - 1) // 2):
                b.top.tone(x, y, 1.15)
    b.fades(0.75, 1)
    if b.name == "FISH_HEAD":
        b.front.rows(".... k..k .mm.", {"k": "1c2026", "m": "5b646b"})


@draws("fish_bristle", "fish_feeler")
def bristle(b):
    for side in b.all:
        for x in range(side.wide):
            for y in range(side.high):
                side.put(x, y, mix("8f999f", "d5dde0", y / max(1, side.high - 1)))


@draws("blade", "blade_guard", "blade_grip")
def blade(b):
    b.fill({"BLADE": ["6a6d70", "7f8386", "94989b", "a9adb0"], "BLADE_GUARD": ["55585a", "66696c", "777b7e"]}.get(b.name, ["3f2a18", "523820", "66482b"]), 1.8, 0.5, 0.35)
    if b.name == "BLADE":
        for side in (b.right, b.left):
            for y in range(side.high):
                edge = 0 if side is b.right else side.wide - 1
                side.tone(edge, y, 1.25)
                side.tone(side.wide // 2, y, 0.86)
            side.cut(0, 0)
            side.cut(side.wide - 1, 0)
