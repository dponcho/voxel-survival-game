#!/usr/bin/env python3
"""Draws game/art/lava.png, water.png and portal.png: the moving surfaces of the two liquids and of portals.

Each holds the frames of a film, row by row, that repeats without a seam in time and
in both directions. A frame covers 8 x 8 blocks, so that a wide lake shows no grid.

All of it is original work, made from filtered noise. Needs Pillow and numpy.
Run it with: python3 tools/art/draw_liquids.py
"""
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SIZE, FRAMES, ACROSS = 128, 32, 8

# From the crust that has almost set to the hottest spots.
LAVA = ["9c2a08", "b83a0a", "cd4c0b", "de600d", "eb7712", "f5911d", "fcb133", "ffd45c"]
# How bright the water is. The biome gives it its colour.
WATER = [0.84, 0.865, 0.89, 0.915, 0.945, 0.985]
# A portal: dusk at the bottom of it, and embers that swirl to the top.
PORTAL = ["1d0a2e", "32104a", "4d1762", "701f6f", "9b2c6c", "c9455b", "ee7a48", "ffc873"]


def waves(random, period, turns):
    """Smooth noise between about -2 and 2 with bumps of the given width in pixels. Over
    the length of the film every place goes up and down about as often as "turns" says."""
    spectrum = np.fft.fftn(random.standard_normal((FRAMES, SIZE, SIZE)))
    along = np.fft.fftfreq(SIZE) * period
    time = np.fft.fftfreq(FRAMES) * FRAMES / turns
    distance = along[None, :, None] ** 2 + along[None, None, :] ** 2
    ring = np.exp(-((np.sqrt(distance) - 1) / 0.45) ** 2)
    result = np.real(np.fft.ifftn(spectrum * ring * np.exp(-time[:, None, None] ** 2)))
    return result / result.std()


def levels(value, shares):
    """The number of the tone for every pixel, so that each tone covers its share."""
    edges = np.quantile(value, np.cumsum(shares)[:-1] / np.sum(shares))
    return np.searchsorted(edges, value)


def save(name, frames):
    height = SIZE * -(-FRAMES // ACROSS)
    sheet = np.zeros((height, SIZE * ACROSS, 3), np.uint8)
    for number, frame in enumerate(frames):
        y, x = number // ACROSS * SIZE, number % ACROSS * SIZE
        sheet[y:y + SIZE, x:x + SIZE] = frame
    Image.fromarray(sheet).quantize(16).save(ROOT / f"game/art/{name}.png")


def lava():
    """Slow currents of different heat that turn into each other."""
    random = np.random.default_rng(3)
    wide, currents, eddies, grains = waves(random, 60, 1.0), waves(random, 26, 1.3), waves(random, 12, 1.8), waves(random, 6, 2.4)
    folds = 1 - np.abs(waves(random, 34, 1.2))  # Bright where two currents meet.
    heat = 0.45 * wide + 0.9 * currents + 0.8 * eddies + 0.35 * grains + 0.9 * folds
    tones = np.array([tuple(bytes.fromhex(c)) for c in LAVA], np.uint8)
    return tones[levels(heat, [3, 9, 18, 25, 21, 13, 8, 3])]


def water():
    """Soft ripples that cross each other, with a little light on their crests."""
    random = np.random.default_rng(2)
    light = waves(random, 26, 2.0) + 0.8 * waves(random, 13, 2.8) + 0.4 * waves(random, 7, 3.6)
    tones = np.array([[round(255 * level)] * 3 for level in WATER], np.uint8)
    return tones[levels(light, [10, 22, 28, 22, 13, 5])]


def portal():
    """Whirls that turn into each other. Where two of them meet, embers glow."""
    random = np.random.default_rng(11)
    # The noise is wound up around the middles of many small whirls, which lie on a grid and turn in both directions.
    fields = [waves(random, 21, 1.4), waves(random, 11, 2.0), waves(random, 30, 1.0)]
    y, x = np.mgrid[0:SIZE, 0:SIZE] / SIZE * 2 * np.pi
    result = []
    for number in range(FRAMES):
        time = 2 * np.pi * number / FRAMES
        shift_x = 5.5 * np.sin(4 * y + time) + 3.0 * np.sin(4 * x + 8 * y - 2 * time)
        shift_y = 5.5 * np.cos(4 * x - time) + 3.0 * np.cos(8 * x - 4 * y + time)
        at_x, at_y = ((np.mgrid[0:SIZE, 0:SIZE][1] + shift_x).round().astype(int) % SIZE, (np.mgrid[0:SIZE, 0:SIZE][0] + shift_y).round().astype(int) % SIZE)
        wound = [field[number][at_y, at_x] for field in fields]
        threads = 1 - np.abs(wound[0] + 0.35 * np.sin(4 * x + time) * np.cos(4 * y))  # Thin and bright where a field is near zero.
        result.append(1.15 * threads + 0.45 * wound[1] + 0.55 * wound[2])
    tones = np.array([tuple(bytes.fromhex(c)) for c in PORTAL], np.uint8)
    return tones[levels(np.array(result), [17, 20, 19, 16, 12, 8, 5.5, 2.5])]


if __name__ == "__main__":
    save("lava", lava())
    save("water", water())
    save("portal", portal())
