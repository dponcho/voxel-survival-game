"""The ender walker: very tall, dark as a night without a moon, with a pale mask and crystals that circle around its head."""
from .brush import *  # noqa: F403

NIGHT, CLOAK, MASK = ["12101c", "191626", "221d32", "2c2640"], ["1d1a33", "28234a", "352e60", "463d7a"], ["b9b189", "d0c79c", "e2daaf", "f0eac8"]


@draws("walker_thigh", "walker_shin", "walker_body", "walker_arm", "walker_claw", "walker_head")
def walker_limbs(b):
    b.fill(NIGHT, 2.2, 0.5, 0.25)
    if b.name in ("WALKER_SHIN", "WALKER_CLAW"):
        # Paler towards its end, like bone that shows through.
        for side in b.around:
            for y in range(side.high):
                share = max(0.0, (y - side.high * 0.45) / (side.high * 0.55))
                for x in range(side.wide):
                    side.put(x, y, mix(side.get(x, y), "8d86a8", 0.75 * share))
    if b.name == "WALKER_BODY":
        for side in (b.front, b.back):  # Ribs.
            for y in range(4, side.high - 2, 2):
                for x in range(1, side.wide - 1):
                    side.tone(x, y, 1.45 if side is b.front else 1.25)
        b.fades(0.7, 3)
    if b.name == "WALKER_HEAD":
        for x in range(b.top.wide):
            for y in range(b.top.high):
                if b.dice.random() < 0.12:
                    b.top.put(x, y, "7c6fc0")


@draws("walker_mantle")
def walker_mantle(b):
    b.fill(CLOAK, 2.4, 0.4, 0.2)
    for side in b.around:
        for x in range(side.wide):
            if (x * 3 + len(side.name)) % 5 < 2:
                for y in range(side.high):
                    side.tone(x, y, 0.8)
    for side in b.all:  # Stars are woven into it.
        for _ in range(side.wide * side.high // 11):
            x, y = b.dice.randrange(side.wide), b.dice.randrange(side.high)
            side.put(x, y, b.dice.choice(["9fe3d6", "c9b8ff", "f2f0ff"]), GLOWS)
    b.fringe(3)


@draws("walker_mask")
def walker_mask(b):
    b.fill(MASK, 2.2, 1, 0.2)
    b.front.rows("_..._ ..... kk.kk ..... ..l.. l.l.l _l_l_", {"k": "2b2438", "l": "4a3f55"})
    b.front.tone(2, 1, 1.08)
    for side in (b.right, b.left, b.back):
        for x in range(side.wide):
            for y in range(side.high):
                side.tone(x, y, 0.7)


@draws("walker_eyes")
def walker_eyes(b):
    for side in b.all:
        for x in range(side.wide):
            for y in range(side.high):
                side.cut(x, y)
    for side in (b.front, b.back):
        side.rows("ee_ee", {"e": "*7ff5dd"})


@draws("walker_shard")
def walker_shard(b):
    for side in b.all:
        for x in range(side.wide):
            for y in range(side.high):
                side.put(x, y, mix("d9c6ff", "6b4fd0", y / max(1, side.high - 1)), GLOWS)
