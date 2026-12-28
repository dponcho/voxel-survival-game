"""Draws sounds: the waveform, and below it which frequencies there are at what time."""
import numpy as np
from PIL import Image, ImageDraw

LOWEST, HIGHEST, DEPTH = 50, 18000, 66  # The scale of frequencies, and how many decibels below the loudest still show.
WAVE, HEIGHT, LEFT, TOP, GAP = 44, 170, 34, 13, 6
MARKS = {100: "100", 200: "200", 500: "500", 1000: "1k", 2000: "2k", 5000: "5k", 10000: "10k"}
COLOURS = np.array([(8, 8, 16), (38, 22, 72), (96, 28, 110), (168, 44, 96), (224, 84, 62), (248, 156, 60), (252, 236, 170)], float)


def spectrum(x, rate, wide, seconds):
    """Decibels for each column and each row, the highest frequency first. The lower a tone, the longer the time over
    which it is measured, much as the ear does it: so tones and clicks both come out sharp."""
    rows = np.geomspace(HIGHEST, LOWEST, HEIGHT)
    out = np.full((HEIGHT, wide), -200.0)
    for bottom in LOWEST * 2.0 ** (np.arange(17) / 2):
        window, top = 0.05 * (LOWEST * 2 / bottom) ** 0.55, bottom * 2 ** 0.5
        size = int(window * rate)
        inner = max(1, int(np.ceil(2 * seconds / wide / window)))  # Looks several times per column if the picture is coarse.
        centres = (np.arange(wide * inner) + 0.5) / inner * seconds / wide * rate
        padded = np.pad(x, (size, 2 * size))
        starts = np.minimum((centres + size / 2).astype(int), len(padded) - size)
        power = np.abs(np.fft.rfft(padded[starts[:, None] + np.arange(size)] * np.hanning(size), 4 * size)) / size ** 0.7
        mine = (rows >= bottom * 0.999) & (rows < top * 0.999) & (rows < rate / 2)
        if not mine.any():
            continue
        at = rows[mine] / rate * 4 * size
        below = at.astype(int)
        values = power[:, below] * (1 - at + below) + power[:, np.minimum(below + 1, power.shape[1] - 1)] * (at - below)
        out[mine] = 20 * np.log10(values.reshape(wide, inner, -1).max(1).T + 1e-9)
    return out


def panel(x, rate, wide, seconds, title):
    """One sound. Its picture is `wide` pixels for `seconds`."""
    image = Image.new("RGB", (wide, TOP + WAVE + HEIGHT), "black")
    draw = ImageDraw.Draw(image)
    level = spectrum(x, rate, wide, seconds)
    bright = np.clip((level - level.max()) / DEPTH + 1, 0, 1) * (len(COLOURS) - 1)
    under = np.minimum(bright.astype(int), len(COLOURS) - 2)
    colours = COLOURS[under] + (COLOURS[under + 1] - COLOURS[under]) * (bright - under)[..., None]
    image.paste(Image.fromarray(colours.astype(np.uint8)), (0, TOP + WAVE))
    for freq in MARKS:
        y = TOP + WAVE + int(np.log(HIGHEST / freq) / np.log(HIGHEST / LOWEST) * HEIGHT)
        for i in range(0, wide, 8):
            draw.point((i, y), (150, 150, 160))
    middle, edges = TOP + WAVE // 2, np.linspace(0, seconds * rate, wide + 1).astype(int)
    for i in range(wide):
        part = x[edges[i]:max(edges[i + 1], edges[i] + 1)]
        if len(part):
            draw.line((i, middle - part.max() * WAVE / 2, i, middle - part.min() * WAVE / 2), fill=(150, 200, 235))
    draw.text((1, 1), title, fill="white")
    return image


def row(name, sounds, across=1500, widest=700):
    """All variants of a sound beside each other, on the same scale of time."""
    longest = max(len(x) / rate for x, rate in sounds)
    wide = min(widest, (across - LEFT) // len(sounds) - GAP)
    panels = [panel(x, rate, wide, longest, f"{name} {n + 1}  {len(x) / rate:.2f} s") for n, (x, rate) in enumerate(sounds)]
    image = Image.new("RGB", (LEFT + len(panels) * (wide + GAP), panels[0].height), "black")
    for freq, text in MARKS.items():
        y = TOP + WAVE + int(np.log(HIGHEST / freq) / np.log(HIGHEST / LOWEST) * HEIGHT)
        ImageDraw.Draw(image).text((2, y - 5), text, fill=(170, 170, 180))
    for n, one in enumerate(panels):
        image.paste(one, (LEFT + n * (wide + GAP), 0))
    return image


def sheet(rows):
    """Rows below each other in one picture."""
    image = Image.new("RGB", (max(one.width for one in rows), sum(one.height + GAP for one in rows) - GAP), (40, 40, 48))
    y = 0
    for one in rows:
        image.paste(one, (0, y))
        y += one.height + GAP
    return image
