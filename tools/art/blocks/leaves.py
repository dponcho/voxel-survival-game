"""Leaves of trees and azaleas."""
from .brush import *  # noqa: F403


def leaves(shapes, colours, under, over, ground, shadow):
    """Leaves in two layers, each with a shadow on what lies below. Leaves are solid
    cubes, so the gaps between them are painted dark instead of left open."""
    def draw(p):
        p.fill(lambda x, y: ground + p.spread(0.12), colours)
        for count, low, high in (under, 0.35, 0.6), (over, 0.6, 0.85):
            for x, y in p.spots(count):
                shape, light = p.pick(shapes).split("/"), low + (high - low) * p.random()
                turn = p.pick((-1, 1))
                leaf = {((x + turn * i) % SIZE, (y + j) % SIZE): mark
                        for j, row in enumerate(shape) for i, mark in enumerate(row) if mark != "."}
                for i, j in leaf:
                    below = i, (j + 1) % SIZE
                    p.pixels[below] = mix(p.pixels[below], colours[0], shadow)
                for (i, j), mark in leaf.items():
                    p.put(i, j, step(light + {"+": 0.2, "o": 0, "-": -0.2}[mark] + p.spread(0.05), colours))
    return draw


def sprays(colours, shapes):
    """Little groups of leaves at different depths. Turn whole sprays so that the
    leaflets keep their shape and the face looks right whichever way a block turns."""
    def draw(p):
        bed = p.noise(4)
        p.fill(lambda x, y: colours[0 if bed(x, y) < -0.25 else 1])
        for layer in (0, 2):
            paint = dict(zip("dmlt", colours[layer:]))
            for y in range(layer, SIZE, 4):
                for x in range(layer, SIZE, 4):
                    rows = p.pick(shapes).split("/")
                    for _ in range(p.pick(range(4))):
                        rows = list(zip(*rows[::-1]))
                    p.stamp(x + p.pick((-1, 0, 1)), y + p.pick((-1, 0, 1)), rows, paint)
    return draw


# Lobes, paired leaflets, paddles, rosettes, pointed leaves and sprays of needles.
DRAWINGS.update(
    # The low oak bushes in the jungle take the same intense tint as the canopy.
    oak_leaves=sprays([(155, 146, 186, 255), (178, 164, 198, 255), (203, 181, 214, 255),
                       (224, 200, 222, 255), (244, 222, 231, 255), (255, 255, 238, 255)],
                      [".tt../.tll./lllm./lmmlm/.dmmd", ".ll./ttlm/lllm/.mmm/..dd"]),
    acacia_leaves=sprays(greys(.66, .74, .79, .87, .93, 1),
                         ["tt.ll/ll.ll/.mm../.lmmm/..dd.", ".lltt/.mltt/mm.../ddll./..mm."]),
    mangrove_leaves=sprays(greys(.62, .71, .76, .85, .92, 1),
                           ["...tt/..lll/.lllm/llmm./mmd..", ".ttl/.tll/.llm/lmm./mm../d..."]),
    azalea_leaves=sprays(["4c6032", "546a32", "607632", "6c8038", "798f3d", "899e49"],
                         [".ll../llmtt/.mmtt/mm.ll/mmdd.", "..tt./.lttl/.lllm/mm.mm/md..."]),
    birch_leaves=sprays(["708f52", "789d55", "80a457", "8bb360", "99be68", "a7c971"],
                        ["..t../.ttl./.lllm/..mm./..d..", "...ll/..ttl/.ttlm/.llm./..d.."]),
    spruce_leaves=sprays(["213b3c", "244442", "294c45", "315649", "3c6250", "4b7057"],
                         ["..l../.tl../.ttl./llmll/.mmm./mm.dm", ".ll.../.tl.l./.ttll./llmmm./.mm.mm/..d..."]),
    # Keep a little of the blue in the shade under the strong green jungle tint.
    jungle_leaves=leaves(["..++./.+oo+/+oo-./o--..", "...++/.++oo/+oo-./.--.."],
                         [(156, 140, 189, 255), (187, 160, 207, 255), (214, 175, 220, 255),
                          (231, 187, 225, 255), (244, 200, 230, 255), (255, 220, 234, 255)], 9, 13, 0.3, 0.65),
    dark_oak_leaves=leaves([".++./+ooo/ooo-/.--.", ".++./++oo/ooo-/---."],
                           greys(0.70, 0.83, 0.90, 0.94, 0.97), 8, 12, 0.2, 0.65),
)


BLOSSOM = {"w": "f4c3ec", "P": "d987d6", "p": "b862bb", "d": "8e4696"}


@draws
def flowering_leaves(p):
    DRAWINGS["azalea_leaves"](p)
    big, small = [".P.", "PwP", "pPd"], ["wP", "pd"]
    for i, (x, y) in enumerate(p.spots(7)):
        p.stamp(x, y, small if i % 3 == 2 else big, BLOSSOM)


def leafy(p, source, inside):
    """The part of a picture of leaves that lies within a shape."""
    whole = Picture(source)
    DRAWINGS[source](whole)
    p.pixels.update({(x, y): colour for (x, y), colour in whole.pixels.items() if inside(x, y)})


def azalea_crown(source):
    def draw(p):
        edge = p.noise(8)
        leafy(p, source, lambda x, y: max(abs(x - 7.5), abs(y - 7.5)) + 1.6 * edge(x, y) < 7.8 and p.random() < 0.95)
    return draw


def azalea_trunk(source):
    def draw(p):
        tips = [p.pick((8, 9, 9, 10, 11)) - (abs(x - 7.5) > 7) - 2 * (x % 5 == 3) for x in range(SIZE)]
        leafy(p, source, lambda x, y: y < tips[x] and (y < 6 or p.random() < 0.85))
        for y in range(9, SIZE):
            p.put(7, y, "7d6249")
            p.put(8, y, "5c4734")
        p.line(6, 11, -1, -1, ["7d6249", "6b533d"])
        p.line(9, 12, 1, -1, ["5c4734", "5c4734", "6b533d"])
    return draw


DRAWINGS.update(
    azalea_top=azalea_crown("azalea_leaves"),
    flowering_azalea_top=azalea_crown("flowering_leaves"),
    azalea_side=azalea_trunk("azalea_leaves"),
    flowering_azalea_side=azalea_trunk("flowering_leaves"),
)
