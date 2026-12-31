#!/usr/bin/env python3
"""Draws game/art/icons.png: a small picture of everything one can carry, for the screen.
First come the blocks, then what is no block. What houses are built from has many forms of
each thing in the list of blocks, and only the first of them gets an icon.

Reads the lists in native/sandbox_world/core and the pictures in game/art/blocks.png and
game/art/items.png. Run it again after changing any of them. Needs Pillow and a C++ compiler.
"""
from PIL import Image

import art
import lists

ROOT = lists.ROOT
TILE, ICON, ACROSS = 16, 32, 16
TINTS = {"PLAIN": (255, 255, 255), "GRASS": (143, 187, 88), "LEAVES": (88, 156, 56), "WATER": (63, 116, 212)}
FLAT = ("PLANT", "WATER_PLANT", "TALL_PLANT", "VINE", "HANGING", "SPIKE", "PAD", "TORCH", "PANE", "DOOR", "LADDER")
BUILT = ("STAIRS", "FENCE", "WALL", "FENCE_GATE", "TRAPDOOR", "FRAME", "ROD")  # The game's own code gives them their shape.
FORMS_AFTER = "PORTAL_Z"  # Up to this one, every block has a place for its icon.


def carried(blocks):
    """The numbers of the blocks that have an icon, in the order of their icons, as icon_of() in blocks.h counts them."""
    last = [row[0] for row in blocks].index(FORMS_AFTER)
    # All forms of a thing stand one after the other under the same name, and what lies belongs to what stands.
    return [number for number, row in enumerate(blocks) if number <= last or (row[1] != blocks[number - 1][1] and not row[0].endswith("_X") and not row[0].startswith(("KEPT_", "MANGROVE_SAPLING", "SNOW_")))]


def tinted(tile, tint, cutout):
    """The picture as the game shows it: tinted where it asks for that, and opaque unless it has gaps."""
    result = Image.new("RGBA", (TILE, TILE))
    for x in range(TILE):
        for y in range(TILE):
            r, g, b, a = tile.getpixel((x, y))
            share = 1.0 if cutout else max(0, a * 2 - 255) / 255
            color = [round(c * (1 - share + share * t / 255)) for c, t in zip((r, g, b), TINTS[tint])]
            result.putpixel((x, y), (*color, a if cutout else 255))
    return result


def cube(top, side, low=0.0, size=1.0, front=None):
    """A cube seen from above a corner. "low" is the share of its height that is missing on
    top. A front is on the left."""
    front = front or side
    icon = Image.new("RGBA", (ICON, ICON))
    half_w, half_h, height = 14.0 * size, 7.0 * size, 16.0 * size
    middle, crown = 16.0, 1.0 + 15.0 * (1 - size) + low * height
    for px in range(ICON):
        for py in range(ICON):
            x, y = (px + 0.5 - middle) / half_w, py + 0.5 - crown
            across, down = x, y / half_h - 1
            u, v = (across + down + 1) / 2, (down - across + 1) / 2
            if 0 <= u < 1 and 0 <= v < 1:
                color, shade = top.getpixel((int(u * TILE), int(v * TILE))), 1.0
            else:
                edge = half_h * (2 - abs(x))  # Where the side faces begin below this point.
                depth = (y - edge) / height
                if abs(x) >= 1 or not 0 <= depth < 1 - low:
                    continue
                u = x + 1 if x < 0 else x
                color, shade = (front if x < 0 else side).getpixel((min(int(u * TILE), TILE - 1), int((depth + low) * TILE))), 0.82 if x < 0 else 0.64
            if color[3] == 0:  # Through a gap one sees the inside of the far side.
                color, shade = side.getpixel((TILE - 1 - min(int(u * TILE), TILE - 1), py * TILE // ICON)), 0.4
            icon.putpixel((px, py), (*[round(c * shade) for c in color[:3]], color[3]))
    return icon


def posts(side, leaves):
    """Three posts of different height, with some leaves."""
    icon = Image.new("RGBA", (ICON, ICON))
    for left, top, light in (4, 9, 0.85), (21, 5, 0.92), (12, 1, 1.0):
        for y in range(top, ICON):
            for x in range(6):
                r, g, b, a = side.getpixel((6 + x // 2, (y - top) // 2 % TILE))
                shade = light * (1.0, 1.0, 0.92, 0.92, 0.75, 0.75)[x]
                icon.putpixel((left + x, y), (round(r * shade), round(g * shade), round(b * shade), a))
    icon.alpha_composite(leaves, (7, 0))
    return icon


def bed(head, foot, side, legs):
    """A whole bed, with its head at the upper left."""
    icon = Image.new("RGBA", (ICON, ICON))
    wide, deep, tall, from_left, from_top, high, leg = 10.0, 5.0, 12.0, 11.0, 5.5, 9 / 16, 3 / 16
    for px in range(ICON):
        for py in range(ICON):
            x, y = (px + 0.5 - from_left) / wide, (py + 0.5 - from_top) / deep
            along, across = (y + x) / 2, (y - x) / 2
            if 0 <= along < 2 and 0 <= across < 1:
                colour, shade = (head if along < 1 else foot).getpixel((int(across * TILE), int(along % 1 * TILE))), 1.0
            else:
                if -1 <= x < 1:  # The long side: along it x goes from -1 to 1.
                    at, edge, shade = x + 1, 2 + x, 0.82
                elif 1 <= x < 2:  # The foot of the bed.
                    at, edge, shade = x - 1, 4 - x, 0.64
                else:
                    continue
                low = high - (py + 0.5 - from_top - edge * deep) / tall  # How far above the ground.
                if not 0 <= low < high:
                    continue
                end = at < leg or at >= (2 if x < 1 else 1) - leg
                if low < leg and not end:
                    continue
                colour = (legs if low < leg else side).getpixel((int(at % 1 * TILE), int((1 - low) * TILE) % TILE))
            icon.putpixel((px, py), (*[round(c * shade) for c in colour[:3]], 255))
    return icon


def main():
    sheet = Image.open(ROOT / "game/art/blocks.png").convert("RGBA")
    rows = lists.blocks()
    blocks, shown = [(row[0], *row[2:]) for row in rows], carried(rows)
    built = [number for number in shown if blocks[number][1] in BUILT]
    # Stairs lead away, gates and fences run from left to right, and rods stand.
    turned = {"STAIRS": 2, "FENCE_GATE": 2, "TRAPDOOR": 2, "ROD": 4}
    models = dict(zip(built, art.icons_of([number + turned.get(blocks[number][1], 0) for number in built])))
    numbers = {}
    for block in blocks:
        for name in block[3:]:
            if name:
                numbers.setdefault(name, len(numbers))

    def tile(name, tint, cutout):
        n = numbers[name]
        box = (n % ACROSS * TILE, n // ACROSS * TILE)
        return tinted(sheet.crop((*box, box[0] + TILE, box[1] + TILE)), tint, cutout)

    things = Image.open(ROOT / "game/art/items.png").convert("RGBA")
    count = len(lists.things())
    result = Image.new("RGBA", (ACROSS * ICON, -(-(len(shown) + count) // ACROSS) * ICON))
    for place, number in enumerate(shown):
        name, shape, tint, top, side, bottom = blocks[number]
        if shape in ("NONE", "PORTAL", "POOL"):  # Nobody can carry these.
            continue
        if number in models:
            result.paste(models[number], (place % ACROSS * ICON, place // ACROSS * ICON))
            continue
        flat = shape in FLAT or (shape == "COVER" and not side)
        first = tile(top, tint, flat or shape == "LATTICE")
        if shape == "TALL_PLANT":
            icon = Image.new("RGBA", (ICON, ICON))
            icon.paste(first, (8, 0))
            icon.paste(tile(side, tint, True), (8, 16))
        elif flat:
            icon = first.resize((ICON, ICON), Image.NEAREST)
        elif shape == "BED":
            icon = bed(*(tile(picture, tint, False) for picture in (top.replace("_foot", "_head"), top.replace("_head", "_foot"), side, bottom)))
        elif shape == "STALK":
            icon = posts(tile(side, tint, False), tile(bottom, tint, True))
        else:
            missing = {"COVER": 0.8, "SLAB": 0.5}.get(shape, 0.0)
            front = tile(bottom, tint, False) if "FURNACE" in name else None
            if shape == "CHEST":
                front = tile(side.replace("wide_", ""), tint, False)
                front.paste(tile(bottom if "latch" in bottom else "chest_latch", tint, False).crop((7, 5, 9, 9)), (7, 5))
            icon = cube(first, tile(side, tint, shape == "LATTICE"), missing, {"BRANCH": 0.75, "POD": 0.6, "CHEST": 0.9}.get(shape, 1.0), front)
        result.paste(icon, (place % ACROSS * ICON, place // ACROSS * ICON))
    for n in range(count):
        box = (n % ACROSS * TILE, n // ACROSS * TILE)
        icon = things.crop((*box, box[0] + TILE, box[1] + TILE)).resize((ICON, ICON), Image.NEAREST)
        place = len(shown) + n
        result.paste(icon, (place % ACROSS * ICON, place // ACROSS * ICON))
    result.save(ROOT / "game/art/icons.png")
    print(f"{len(shown)} blocks, {len(numbers)} pictures, {count} things")


if __name__ == "__main__":
    main()
