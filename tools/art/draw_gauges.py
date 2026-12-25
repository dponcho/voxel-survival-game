#!/usr/bin/env python3
"""Draws what the screen shows about the player: hearts, loaves and bubbles into
game/art/gauges.png, the flames before the eyes of somebody who burns into
game/art/flames.png, and the ice at the edge of the view into game/art/frost.png.

All of it is original work. Run it with: python3 tools/art/draw_gauges.py
"""
import math
import random
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SIZE, SCALE = 11, 2  # Each gauge is a map of letters, drawn twice as large.

# "o" is the rim, "l", "m" and "d" are light, middle and dark, and "w" is a glint.
HEART = """
..ooo.ooo..
.ollmolmmo.
olwwlllmmmo
olwllmmmmmo
ollmmmmmmdo
ommmmmmmmdo
.ommmmmmdo.
..ommmmdo..
...ommdo...
....odo....
.....o....."""
LOAF = """
...........
...ooooooo.
..ollllllmo
.ollwllwlmo
ollwllwllmo
olwllwllmmo
ollllllmmdo
ommmmmmmddo
oddddddddo.
.oooooooo..
..........."""
BUBBLE = """
....ooo....
..oollloo..
.olwwllllo.
.olwllllmo.
ollllllmmmo
olllllmmmmo
ollllmmmmmo
.ollmmmmmo.
.olmmmmwdo.
..oommmoo..
....ooo...."""
BURST = """
.....o.....
.o.......o.
...o...o...
...........
.o..l.l..o.
o....w....o
....l.l....
.o.......o.
...o...o...
.o.......o.
.....o....."""
SOCKET = {"o": "1a0d10", "l": "3a2429", "m": "332025", "d": "2b1a1f", "w": "3a2429"}
# In the order in which explore_hud.gd counts them.
GAUGES = [
    (HEART, SOCKET),  # An empty place,
    (HEART, {**SOCKET, "o": "fff4e2"}),  # and how it lights up after a hit.
    (HEART, {"o": "3d0b12", "l": "f2695c", "m": "d63a3a", "d": "a2242d", "w": "ffd3c4"}),
    (HEART, {"o": "5a2c30", "l": "f6cdc4", "m": "eeb0a8", "d": "d98f8a", "w": "fff1ea"}),  # Just lost.
    (HEART, {"o": "16364f", "l": "bfe9f7", "m": "83c6e6", "d": "4f97c4", "w": "f7fdff"}),  # Of somebody who freezes.
    (LOAF, {"o": "1c1209", "l": "382718", "m": "322215", "d": "2a1c11", "w": "382718"}),
    (LOAF, {"o": "4c2a0e", "l": "dc9d52", "m": "c98441", "d": "a0642b", "w": "fbdfa6"}),
    (BUBBLE, {"o": "1d4a7d", "l": "8fd0f4", "m": "5fa9de", "d": "4a8fca", "w": "f3fcff"}),
    (BURST, {"o": "8fd0f4", "l": "c9ebfb", "w": "f3fcff"}),
]


def gauges():
    sheet = Image.new("RGBA", (SIZE * len(GAUGES), SIZE))
    for number, (rows, colours) in enumerate(GAUGES):
        rows = rows.split()
        assert len(rows) == SIZE and all(len(row) == SIZE for row in rows), number
        for y, row in enumerate(rows):
            for x, letter in enumerate(row):
                if letter != ".":
                    sheet.putpixel((number * SIZE + x, y), (*bytes.fromhex(colours[letter]), 255))
    sheet.resize((sheet.width * SCALE, sheet.height * SCALE), Image.NEAREST).save(ROOT / "game/art/gauges.png")


def noise(dice, across, down, cell):
    """Soft spots of about this size. The picture goes on at its own other side."""
    columns, rows = across // cell, down // cell
    grid = [[dice.random() for _ in range(columns)] for _ in range(rows)]

    def at(x, y):
        i, j = x / cell, y / cell
        a, b = math.floor(i), math.floor(j)
        u, v = (k * k * (3 - 2 * k) for k in (i - a, j - b))
        near, far = grid[b % rows], grid[(b + 1) % rows]
        return (near[a % columns] * (1 - u) + near[(a + 1) % columns] * u) * (1 - v) + (far[a % columns] * (1 - u) + far[(a + 1) % columns] * u) * v
    return at


FLAMES = (128, 48, 8)  # Width, height and pictures. After the last one comes the first.
FLAME_COLOURS = [(0.86, "fff0a0", 235), (0.66, "fbbf3f", 230), (0.44, "f3892a", 220), (0.24, "d9531e", 205), (0.12, "8f2f12", 150)]


def flames():
    """Flames lick up from below, high on both sides and low in the middle, where the player looks."""
    dice = random.Random("flames 4")
    width, height, pictures = FLAMES
    layers = [(noise(dice, width, height, cell), share) for cell, share in ((16, 0.5), (8, 0.32), (4, 0.18))]
    sheet = Image.new("RGBA", (width, height * pictures))
    for picture in range(pictures):
        rise = picture * height / pictures
        for x in range(width):
            side = abs(2 * (x + 0.5) / width - 1)
            tall = height * (0.34 + 0.6 * side ** 1.7)
            for up in range(height):
                heat = 1.15 - up / tall + 1.5 * (sum(share * at(x, up - rise) for at, share in layers) - 0.5)
                for least, colour, alpha in FLAME_COLOURS:
                    if heat > least:
                        sheet.putpixel((x, picture * height + height - 1 - up), (*bytes.fromhex(colour), alpha))
                        break
    sheet.save(ROOT / "game/art/flames.png")


FROST = (160, 90)


def frost():
    """Needles of ice grow from the edge of the view towards the middle."""
    dice = random.Random("frost 2")
    width, height = FROST
    cover = [[0.0] * width for _ in range(height)]
    cloud = noise(dice, 160, 90, 10)
    for y in range(height):
        for x in range(width):
            edge = min(x, width - 1 - x, (y * 1.15), (height - 1 - y) * 1.15)
            cover[y][x] = max(0.0, 0.62 - edge / 26 + 0.5 * (cloud(x, y) - 0.5))

    def needle(x, y, way, length, strength):
        for step in range(int(length)):
            i, j = int(x + math.cos(way) * step), int(y + math.sin(way) * step)
            if not (0 <= i < width and 0 <= j < height):
                return
            cover[j][i] = max(cover[j][i], strength * (1 - 0.75 * step / length))
            if length > 6 and step > 2 and step % 4 == 0:
                for turn in (-1.05, 1.05):
                    needle(i, j, way + turn, (length - step) * 0.36, strength * (0.8 - 0.5 * step / length))

    for _ in range(150):
        along = dice.random() * 2 * (width + height)
        if along < width: x, y, way = along, 0, math.pi / 2
        elif along < 2 * width: x, y, way = along - width, height - 1, -math.pi / 2
        elif along < 2 * width + height: x, y, way = 0, along - 2 * width, 0
        else: x, y, way = width - 1, along - 2 * width - height, math.pi
        needle(x, y, way + dice.uniform(-0.95, 0.95), dice.uniform(6, 26), dice.uniform(0.5, 0.95))
    sheet = Image.new("RGBA", FROST)
    for y in range(height):
        for x in range(width):
            c = min(1.0, cover[y][x])
            if c > 0.04:
                sheet.putpixel((x, y), (*[round(a + (b - a) * c) for a, b in zip((0x9c, 0xc8, 0xe8), (0xf4, 0xfb, 0xff))], round(235 * c)))
    sheet.save(ROOT / "game/art/frost.png")


if __name__ == "__main__":
    gauges()
    flames()
    frost()
    print(f"{len(GAUGES)} gauges, {FLAMES[2]} pictures of flames and one of ice")
