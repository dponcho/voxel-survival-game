#!/usr/bin/env python3
"""Draws what the screen shows about the player: hearts, loaves, bubbles and plates of armour
into game/art/gauges.png, the flames before the eyes of somebody who burns into
game/art/flames.png, the ice at the edge of the view into game/art/frost.png, and the player
with all the armour there is, as they stand in their bag, into game/art/figure.png.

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
PLATE = """
.oo.....oo.
olmo...omdo
ollmooommdo
olwlmmmmmdo
.ollmmmmdo.
..ollmmdo..
..ollmmdo..
..olmmddo..
..olmmmdo..
..odddddo..
...ooooo..."""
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
    (PLATE, {"o": "12171b", "l": "2a3339", "m": "252d33", "d": "1f262b", "w": "2a3339"}),
    (PLATE, {"o": "23292e", "l": "e4eaed", "m": "bcc6cc", "d": "8b969d", "w": "ffffff"}),
    (LOAF, {"o": "141a08", "l": "2c3514", "m": "283011", "d": "20270d", "w": "2c3514"}),  # Of somebody who is sick,
    (LOAF, {"o": "333f10", "l": "a8b551", "m": "8f9c3f", "d": "69752a", "w": "d8e08c"}),
    (HEART, {"o": "23300c", "l": "b4c94e", "m": "8aa32f", "d": "61761f", "w": "ecf5b0"}),  # and of somebody who is poisoned.
    (HEART, {"o": "5e4210", "l": "ffe07a", "m": "f0bb35", "d": "c48a1e", "w": "fffbe0"}),  # What a golden apple lends.
    (HEART, {"o": "0b090b", "l": "5d525a", "m": "3c353b", "d": "272227", "w": "93858e"}),  # Of somebody who withers.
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


# The player from the front, with a rim of two pixels around them for what they wear. The
# parts are 4 pixels wide, and 8 for the head and the body.
FIGURE = (20, 36)
SKIN, HAIR, SLEEVE, CUFF, TROUSERS, SHOES, CAP, SCARF = "c68e63", "7a3f24", "2f676e", "d9b066", "7c7566", "5f3f24", "b9552f", "a63c33"
ARMOUR = {"LEATHER": ("87502a", "a9683a", "d9b066"), "IRON": ("b4bdc2", "dfe5e7", "8c959a"), "GOLDEN": ("dba62d", "f9dc64", "a8781c"), "DIAMOND": ("46b7b7", "8fe6e2", "237a80")}


def tint(colour, factor):
    return tuple(max(0, min(255, round(part * factor))) for part in bytes.fromhex(colour))


def figure():
    """First the player, and then each piece for them to wear: of leather, iron, gold and
    diamond, four each from the head to the feet."""
    wide, high = FIGURE
    sheet = Image.new("RGBA", (wide * 17, high))
    dice = random.Random("figure 5")

    def fill(cell, left, top, across, down, colour, grain=0.05):
        for x in range(across):
            for y in range(down):
                light = 1.08 if x == 0 else 0.84 if x == across - 1 else 1
                sheet.putpixel((cell * wide + 2 + left + x, 2 + top + y), (*tint(colour, light * (1 + dice.uniform(-grain, grain))), 255))

    def dot(cell, x, y, colour):
        sheet.putpixel((cell * wide + 2 + x, 2 + y), (*bytes.fromhex(colour), 255))

    # Somebody who is on the way: a woollen cap, a scarf and a satchel.
    fill(0, 4, 0, 8, 8, SKIN)
    fill(0, 4, 0, 8, 2, CAP, 0.1)
    fill(0, 4, 2, 8, 1, "e6bd6a", 0.08)
    dot(0, 7, -1, "e6bd6a")
    dot(0, 8, -1, "c99a48")
    for x, y in (4, 3), (4, 4), (4, 5), (11, 3), (11, 4), (11, 5):
        dot(0, x, y, HAIR)
    for x in (5, 6, 9, 10):
        dot(0, x, 3, "8a5a3c")
    for x in (6, 9):
        dot(0, x, 4, "2a3b2c")
    dot(0, 7, 5, "ad7750")
    for x in (7, 8):
        dot(0, x, 6, "a0604a")
    fill(0, 4, 8, 8, 12, SLEEVE)
    for x in range(8):
        for y in (0, 1):
            dot(0, 4 + x, 10 + x + y, "7a5230" if y == 0 else "5a3a20")
    fill(0, 4, 18, 8, 1, "5a3a20")
    dot(0, 7, 18, CUFF)
    fill(0, 4, 8, 8, 2, SCARF, 0.09)
    fill(0, 9, 10, 2, 4, SCARF, 0.09)
    for left in (0, 12):  # The arms.
        fill(0, left, 8, 4, 6, SLEEVE)
        fill(0, left, 14, 4, 1, CUFF)
        fill(0, left, 15, 4, 5, SKIN)
    for left in (4, 8):
        fill(0, left, 20, 4, 7, TROUSERS)
        fill(0, left, 26, 4, 6, SHOES)
        fill(0, left, 26, 4, 1, "8a6238")
    for number, (dark, light, band) in enumerate(ARMOUR.values()):
        cell = 1 + 4 * number
        # A helmet with a ridge and a guard for the nose.
        fill(cell, 3, -1, 10, 4, dark)
        fill(cell, 4, -2, 8, 1, light)
        fill(cell, 3, 3, 10, 1, band)
        fill(cell, 3, 4, 2, 4, dark)
        fill(cell, 11, 4, 2, 4, dark)
        fill(cell, 7, 4, 2, 2, band)
        for y in range(-2, 3):
            dot(cell, 7, y, light)
        # Over the shoulders and down to the belt.
        fill(cell + 1, 3, 8, 10, 10, dark)
        for x in (6, 7, 8, 9):
            sheet.putpixel(((cell + 1) * wide + 2 + x, 2 + 8), (0, 0, 0, 0))
        for left in (-1, 12):
            fill(cell + 1, left, 7, 5, 6, dark)
            fill(cell + 1, left, 12, 5, 1, band)
            fill(cell + 1, left + 1, 8, 2, 1, light)
        fill(cell + 1, 3, 17, 10, 1, band)
        for y in range(10, 16):
            dot(cell + 1, 5, y, light)
        fill(cell + 2, 4, 18, 8, 2, band)
        for left in (4, 8):
            fill(cell + 2, left, 20, 4, 8, dark)
            for y in range(21, 27):
                dot(cell + 2, left + 1, y, light)
            fill(cell + 2, left, 24, 4, 1, band)
            fill(cell + 3, left - (left == 4), 26, 5, 6, dark)
            fill(cell + 3, left - (left == 4), 26, 5, 1, band)
            for x in (0, 1):
                dot(cell + 3, left + x, 29, light)
    sheet.save(ROOT / "game/art/figure.png")


if __name__ == "__main__":
    gauges()
    flames()
    frost()
    figure()
    print(f"{len(GAUGES)} gauges, {FLAMES[2]} pictures of flames, one of ice and one of the player")
