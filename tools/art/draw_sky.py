#!/usr/bin/env python3
"""Draws game/art/sky.png: the sun, and then the moon in its eight phases, side by side.

The game adds them to the colour of the sky, so black means nothing. All of it is
original work. Needs Pillow. Run it with: python3 tools/art/draw_sky.py
"""
import math
from pathlib import Path
import random

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SIZE, PHASES = 32, 8
MIDDLE = (SIZE - 1) / 2


def sun(x, y):
    """A bright block with cut corners in a soft glow, all in steps."""
    dx, dy = abs(x - MIDDLE), abs(y - MIDDLE)
    if max(dx, dy) < 5 and dx + dy < 8:
        return (255, 250, 222) if max(dx, dy) < 3 else (255, 236, 160)
    far = math.hypot(dx, dy)
    level = max(0, 1 - (far - 4) / 11) ** 2
    level = math.ceil(level * 6) / 6 if level > 0.02 else 0
    return tuple(round(part * level) for part in (52, 38, 16))


def moon(phase):
    """Full at phase 0, new at 4. It wanes from the right, as the sun moves on."""
    dice = random.Random("moon")
    craters = [(dice.uniform(-6, 6), dice.uniform(-6, 6), dice.uniform(1.2, 2.6)) for _ in range(9)]
    lit = math.cos(phase * math.tau / PHASES)  # From 1 when it is full to -1.

    def colour(x, y):
        dx, dy = x - MIDDLE, y - MIDDLE
        if math.hypot(dx, dy) > 7.6:
            return 0, 0, 0
        half = math.sqrt(max(0, 7.6 ** 2 - dy ** 2))
        side = dx if phase < PHASES / 2 else -dx
        if side > lit * half:
            return 13, 15, 22  # The dark part can just be made out.
        level = 0.92 - 0.03 * (dx + dy) / 7
        for cx, cy, radius in craters:
            if math.hypot(dx - cx, dy - cy) < radius:
                level -= 0.16
        return tuple(round(255 * max(0.35, min(1, level)) * part) for part in (0.92, 0.95, 1.0))
    return colour


def main():
    sheet = Image.new("RGB", (SIZE * (PHASES + 1), SIZE))
    for number, draw in enumerate([sun] + [moon(phase) for phase in range(PHASES)]):
        for y in range(SIZE):
            for x in range(SIZE):
                sheet.putpixel((number * SIZE + x, y), draw(x, y))
    sheet.save(ROOT / "game/art/sky.png")


if __name__ == "__main__":
    main()
