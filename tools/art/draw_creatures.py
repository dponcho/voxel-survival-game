#!/usr/bin/env python3
"""Puts the unfolded pictures of everything that creatures are built from into
game/art/creatures.png.

The parts, their sizes and their order come from native/sandbox_world/core/figures.h, the
drawings from tools/art/creatures, where every kind has its file. Each part is a box, and its
picture shows all six sides, 16 pixels to a block:

            top     bottom
    right   front   left    back

To add a part, name it there and draw it here: a function with its name in small letters.
docs/ART.md explains how to change them. All of it is original work.
Run it with: python3 tools/art/draw_creatures.py
"""
import sys

from PIL import Image

import creatures  # noqa: F401
import lists
from creatures.brush import DRAWINGS, Box

SHEET = lists.ROOT / "game/art/creatures.png"
ACROSS = 256


def main():
    parts = lists.parts()
    missing = [name for name, *_ in parts if name not in DRAWINGS]
    if missing:
        sys.exit(f"tools/art/creatures has no drawing for: {', '.join(missing)}")
    places, x, y, high = [], 0, 0, 0
    for name, wide, tall, deep in parts:  # As PartLayout does it.
        across = 2 * (wide + deep) + 1
        if x + across > ACROSS:
            x, y, high = 0, y + high, 0
        places.append((x, y))
        x, high = x + across, max(high, tall + deep + 1)
    sheet = Image.new("RGBA", (ACROSS, y + high), (0, 0, 0, 0))
    for (name, wide, tall, deep), (left, top) in zip(parts, places):
        DRAWINGS[name](Box(sheet, name, left, top, wide, tall, deep))
    sheet.save(SHEET)
    print(f"{len(parts)} parts, {ACROSS} x {y + high} pixels")


if __name__ == "__main__":
    main()
