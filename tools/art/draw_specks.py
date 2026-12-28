#!/usr/bin/env python3
"""Draws what flies through the air besides pieces of blocks into game/art/specks.png: sparks,
hearts, embers and the motes of the End, smoke, the arc of a blow that sweeps, and the fire of something that
bursts.

Ten pictures lie beside each other, 16 pixels each, in the order in which chips.h counts them:
one with a row of four small ones each for sparks, hearts, embers and motes, one with four puffs of
smoke, four of the arc and four of the fire. In each row time goes from left to right.

All of it is original work. Run it with: python3 tools/art/draw_specks.py
"""
import math
import random

from PIL import Image

import lists

SIZE, PICTURES = 16, 10
SPARKS = [("w..w .ww. .ww. w..w", {"w": "fff3b8"}), (".y.. ywy. .y.. ....", {"w": "fffbe6", "y": "f7d060"}), (".... .y.. .... ....", {"y": "f7d060"}), (".... .y.. .... ....", {"y": "c98a2c"})]
HEARTS = [("r..r rrrr .rr. ....", {"r": "b3202c"}), ("r..r rrrr .rr. ....", {"r": "8e1722"}), ("r..r .rr. .... ....", {"r": "701019"}), (".... .rr. .... ....", {"r": "4e0b12"})]
EMBERS = [(".yy. ywwy ywwy .yy.", {"w": "fff0a8", "y": "ffab3a"}), (".yy. yooy yooy .yy.", {"o": "ffc454", "y": "f0701e"}), (".oo. .oo. .... ....", {"o": "d8481a"}), (".... .o.. .... ....", {"o": "7c2412"})]
MOTES = [(".vv. vwtv vtwv .vv.", {"w": "effff9", "t": "9ff0de", "v": "8f6fe0"}), (".v.. vtv. .v.. ....", {"t": "9ff0de", "v": "7a5bd0"}), (".v.. vv.. .... ....", {"v": "6a4cc0"}), (".... .v.. .... ....", {"v": "4d3692"})]


def smoke(sheet, left):
    """Each puff is thinner than the one before."""
    dice = random.Random("smoke 3")
    for puff in range(4):
        across, down = 8 * (puff % 2), 8 * (puff // 2)
        middles = [(dice.uniform(2.8, 5.2), dice.uniform(2.8, 5.2), dice.uniform(2.0, 3.0)) for _ in range(5)]
        for x in range(8):
            for y in range(8):
                cover = max(1 - math.hypot(x + 0.5 - a, y + 0.5 - b) / r for a, b, r in middles)
                if cover > 0.05 + 0.13 * puff and dice.random() > 0.13 * puff:
                    level = 0.55 + 0.4 * cover - 0.045 * y + dice.uniform(-0.05, 0.05)
                    grey = round(min(max(level, 0.35), 0.95) * 235)
                    sheet.putpixel((left + across + x, down + y), (grey, grey, min(255, grey + 4), 255))


def arc(sheet, left, step):
    """The way of the blade, from the left to the right. Its end thins out."""
    dice = random.Random(f"arc {step}")
    begins, ends, most = ((-0.05, 0.55, 0.34), (0.05, 0.85, 0.46), (0.3, 1.0, 0.38), (0.55, 1.05, 0.26))[step]
    for x in range(SIZE):
        for y in range(SIZE):
            a, b = (x + 0.5 - 8) / 8, (y + 0.5 - 4) / 8
            far, turn = math.hypot(a, b * 1.15), math.atan2(b, a)
            along = 1 - turn / math.pi  # 0 on the right end of the lower half, 1 on the left.
            along = 1 - along if turn >= 0 else -1
            if not 0 <= along <= 1:
                continue
            along = 1 - along
            share = (along - begins) / (ends - begins)
            if 0 <= share <= 1:
                thick = most * math.sin(math.pi * share) ** 0.7
                if 0.98 - thick < far < 0.98 and dice.random() > (0, 0, 0.18, 0.4)[step]:
                    level = 255 if far > 0.98 - 0.4 * thick else 220 if far > 0.98 - 0.75 * thick else 176
                    sheet.putpixel((left + x, y), (level, level, min(255, level + 6), 255))


def fireball(sheet, left, step):
    dice = random.Random(f"fire {step}")
    lumps = [(8 + dice.uniform(-3.2, 3.2), 8 + dice.uniform(-3.2, 3.2), dice.uniform(3.4, 5.2)) for _ in range(9)]
    fire = [["fffbe0", "ffe98a", "ffc23e", "f58a20"], ["ffe98a", "ffb534", "ee7418", "b94512"], ["f59a2c", "c9531a", "7d3a22", "4a3a36"], ["8a7a72", "6f655f", "57504c", "453f3d"]][step]
    for x in range(SIZE):
        for y in range(SIZE):
            heat = max(1 - math.hypot(x + 0.5 - a, y + 0.5 - b) / r for a, b, r in lumps) + dice.uniform(-0.09, 0.09)
            if heat > 0.04 + 0.05 * step and dice.random() > (0, 0.02, 0.14, 0.4)[step]:
                sheet.putpixel((left + x, y), (*bytes.fromhex(fire[max(0, 3 - int(heat * 5.2))]), 255))


def main():
    sheet = Image.new("RGBA", (SIZE * PICTURES, SIZE))
    for row, frames in enumerate((SPARKS, HEARTS, EMBERS, MOTES)):
        for step, (rows, colours) in enumerate(frames):
            for y, line in enumerate(rows.split()):
                for x, letter in enumerate(line):
                    if letter != ".":
                        sheet.putpixel((4 * step + x, 4 * row + y), (*bytes.fromhex(colours[letter]), 255))
    smoke(sheet, SIZE)
    for step in range(4):
        arc(sheet, (2 + step) * SIZE, step)
        fireball(sheet, (6 + step) * SIZE, step)
    sheet.save(lists.ROOT / "game/art/specks.png")
    print(f"{PICTURES} pictures of specks")


if __name__ == "__main__":
    main()
