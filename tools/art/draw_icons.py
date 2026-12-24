#!/usr/bin/env python3
"""Draws game/art/icons.png: a small picture of everything one can carry, for the screen.
First come all blocks, then what is no block.

Reads the lists in native/sandbox_world/core and the pictures in game/art/blocks.png and
game/art/items.png. Run it again after changing any of them. Needs Pillow.
"""
import re
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
TILE, ICON, ACROSS = 16, 32, 16
TINTS = {"PLAIN": (255, 255, 255), "GRASS": (143, 187, 88), "LEAVES": (88, 156, 56), "WATER": (63, 116, 212)}
FLAT = ("PLANT", "WATER_PLANT", "TALL_PLANT", "VINE", "HANGING", "SPIKE", "PAD", "TORCH")
LINE = re.compile(r'X\((\w+), "[^"]*", (\w+), (\w+), "(\w*)", "(\w*)", "(\w*)", -?\d+, \w+, \w+\)')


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


def main():
    source = (ROOT / "native/sandbox_world/core/blocks.h").read_text(encoding="utf-8")
    sheet = Image.open(ROOT / "game/art/blocks.png").convert("RGBA")
    blocks = LINE.findall(source)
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
    count = len(re.findall(r'^\s*X\(\w+, "[^"]*", \d+, \w+, \w+\)', (ROOT / "native/sandbox_world/core/items.h").read_text(encoding="utf-8"), re.M))
    result = Image.new("RGBA", (ACROSS * ICON, -(-(len(blocks) + count) // ACROSS) * ICON))
    for number, (name, shape, tint, top, side, bottom) in enumerate(blocks):
        if shape == "NONE":
            continue
        flat = shape in FLAT or (shape == "COVER" and not side)
        first = tile(top, tint, flat or shape == "LATTICE")
        if shape == "TALL_PLANT":
            icon = Image.new("RGBA", (ICON, ICON))
            icon.paste(first, (8, 0))
            icon.paste(tile(side, tint, True), (8, 16))
        elif flat:
            icon = first.resize((ICON, ICON), Image.NEAREST)
        elif shape == "STALK":
            icon = posts(tile(side, tint, False), tile(bottom, tint, True))
        else:
            missing = {"COVER": 0.8, "SLAB": 0.5}.get(shape, 0.0)
            front = tile(bottom, tint, False) if "FURNACE" in name else None
            if shape == "CHEST":
                front = tile("chest_side", tint, False)
                front.paste(tile("chest_latch", tint, False).crop((7, 5, 9, 9)), (7, 5))
            icon = cube(first, tile(side, tint, shape == "LATTICE"), missing, {"BRANCH": 0.75, "POD": 0.6, "CHEST": 0.9}.get(shape, 1.0), front)
        result.paste(icon, (number % ACROSS * ICON, number // ACROSS * ICON))
    for n in range(count):
        box = (n % ACROSS * TILE, n // ACROSS * TILE)
        icon = things.crop((*box, box[0] + TILE, box[1] + TILE)).resize((ICON, ICON), Image.NEAREST)
        number = len(blocks) + n
        result.paste(icon, (number % ACROSS * ICON, number // ACROSS * ICON))
    result.save(ROOT / "game/art/icons.png")
    print(f"{len(blocks)} blocks, {len(numbers)} pictures, {count} things")


if __name__ == "__main__":
    main()
