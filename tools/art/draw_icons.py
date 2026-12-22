#!/usr/bin/env python3
"""Draws game/art/icons.png: a small picture of every block for the screen.

Reads the block list in native/sandbox_world/core/blocks.h and the pictures in
game/art/blocks.png. Run it again after changing either of them. Needs Pillow.
"""
import re
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
TILE, ICON, ACROSS = 16, 32, 16
TINTS = {"PLAIN": (255, 255, 255), "GRASS": (143, 187, 88), "LEAVES": (88, 156, 56), "WATER": (63, 116, 212)}
LINE = re.compile(r'X\((\w+), "[^"]*", (\w+), (\w+), "(\w*)", "(\w*)", "(\w*)", \d+\)')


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


def cube(top, side, low=0.0):
    """A cube seen from above a corner. "low" is the share of its height that is missing on top."""
    icon = Image.new("RGBA", (ICON, ICON))
    half_w, half_h, height = 14.0, 7.0, 16.0
    middle, crown = 16.0, 1.0 + low * height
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
                color, shade = side.getpixel((min(int(u * TILE), TILE - 1), int((depth + low) * TILE))), 0.82 if x < 0 else 0.64
            icon.putpixel((px, py), (*[round(c * shade) for c in color[:3]], color[3]))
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

    result = Image.new("RGBA", (ACROSS * ICON, -(-len(blocks) // ACROSS) * ICON))
    for number, (_, shape, tint, top, side, _) in enumerate(blocks):
        if shape == "NONE":
            continue
        flat = shape in ("PLANT", "TALL_PLANT", "VINE") or (shape == "COVER" and not side)
        first = tile(top, tint, flat)
        if shape == "TALL_PLANT":
            icon = Image.new("RGBA", (ICON, ICON))
            icon.paste(first, (8, 0))
            icon.paste(tile(side, tint, True), (8, 16))
        elif flat:
            icon = first.resize((ICON, ICON), Image.NEAREST)
        else:
            icon = cube(first, tile(side, tint, False), 0.8 if shape == "COVER" else 0.0)
        result.paste(icon, (number % ACROSS * ICON, number // ACROSS * ICON))
    result.save(ROOT / "game/art/icons.png")
    print(f"{len(blocks)} blocks, {len(numbers)} pictures")


if __name__ == "__main__":
    main()
