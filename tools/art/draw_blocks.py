#!/usr/bin/env python3
"""Puts the pictures of all blocks into game/art/blocks.png.

The pictures and their order come from native/sandbox_world/core/blocks.h, the drawings from
tools/art/blocks, where every family has its file. docs/ART.md explains how to change them. To
add one, name it in blocks.h and draw it in the file of its family: write a function with its
name and mark it with @draws, or add a line to one of the lists that share a function.

All of it is original work, drawn from what the materials look like.
Run it with: python3 tools/art/draw_blocks.py
"""
import sys

from PIL import Image

import blocks  # noqa: F401
import lists
from blocks.brush import BIOME, DRAWINGS, DRAWN, SIZE, Picture

ROOT = lists.ROOT
SHEET = ROOT / "game/art/blocks.png"
PER_ROW = 16
# The shapes with gaps in their pictures. A lily pad is a cover, while snow and moss
# count as the blocks they are first. Bamboo is a solid post with leaves around it.
PLANTS = {"PLANT", "WATER_PLANT", "TALL_PLANT", "VINE", "COVER", "LATTICE", "SPIKE", "HANGING", "PAD", "TORCH", "PANE", "DOOR", "TRAPDOOR", "LADDER", "WEB", "CROP", "LANTERN"}
LOOSE_LEAVES = {"bamboo_leaves"}


def table():
    """Every picture's name, with the shape and the tint of the first block that uses it."""
    pictures = {}
    for _, _, shape, tint, *names in lists.blocks():
        for name in filter(None, names):
            pictures.setdefault(name, (shape, tint))
    return pictures


def finish(name, shape, tint):
    """Draws a tile. Gives its pixels with whole numbers and the right alpha."""
    is_plant = shape in PLANTS or name in LOOSE_LEAVES
    p = Picture(name, wraps=not is_plant)
    DRAWINGS[name](p)
    pixels = {at: tuple(min(255, max(0, round(part))) for part in colour) for at, colour in p.pixels.items()}
    if len(pixels) < (1 if is_plant else SIZE * SIZE):
        sys.exit(f"{name} is not finished: it {'is empty' if is_plant else 'leaves holes in a solid block'}")
    if not is_plant:
        if tint == "PLAIN" and any(colour[3] == BIOME for colour in pixels.values()):
            sys.exit(f"{name} uses grey(), but its block has no tint in blocks.h")
        return pixels
    # Empty pixels take the colour of their neighbours: distant copies of the sheet mix
    # it in, and black would give far plants dark rims.
    known = {at: colour[:3] for at, colour in pixels.items()}
    while len(known) < SIZE * SIZE:
        grown = {}
        for x in range(SIZE):
            for y in range(SIZE):
                near = [known[at] for at in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if at in known]
                if near and (x, y) not in known:
                    grown[x, y] = tuple(sum(parts) // len(near) for parts in zip(*near))
        known.update(grown)
    return {at: colour + (DRAWN if at in pixels else 0,) for at, colour in known.items()}


def main():
    pictures = table()
    if not pictures:
        sys.exit("No blocks found in blocks.h. Has the form of its table changed?")
    missing = [name for name in pictures if name not in DRAWINGS]
    if missing:
        sys.exit(f"tools/art/blocks has no drawing for: {', '.join(missing)}")
    sheet = Image.new("RGBA", (PER_ROW * SIZE, -(-len(pictures) // PER_ROW) * SIZE))
    for number, (name, (shape, tint)) in enumerate(pictures.items()):
        for (x, y), colour in finish(name, shape, tint).items():
            sheet.putpixel((number % PER_ROW * SIZE + x, number // PER_ROW * SIZE + y), colour)
    SHEET.parent.mkdir(exist_ok=True)
    sheet.save(SHEET)
    print(f"{len(pictures)} tiles in {SHEET.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
