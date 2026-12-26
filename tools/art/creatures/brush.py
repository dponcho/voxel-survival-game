"""Shared by all creatures: colours, and the class Box, a part with its six sides."""
import math
import random

GLOWS = 170  # The alpha of a pixel that shines by itself.
SIDES = ("right", "front", "left", "back")
DRAWINGS = {}


def draws(*names):
    """For one drawing of several parts, which finds the name of its part in b.name."""
    def keep(draw):
        for name in names or (draw.__name__,):
            DRAWINGS[name.upper()] = draw
        return draw
    return keep


def colour(text):
    return tuple(bytes.fromhex(text)) if isinstance(text, str) else tuple(text)


def shade(text, factor):
    return tuple(max(0, min(255, round(part * factor))) for part in colour(text))


def mix(a, b, share):
    return tuple(round(m + (n - m) * share) for m, n in zip(colour(a), colour(b)))


class Side:
    """One side of a box, seen from outside. (0, 0) is its upper left corner."""

    def __init__(self, box, name, left, top, wide, high):
        self.box, self.name, self.left, self.top, self.wide, self.high = box, name, left, top, wide, high

    def put(self, x, y, value, alpha=255):
        if 0 <= x < self.wide and 0 <= y < self.high:
            self.box.sheet.putpixel((self.left + x, self.top + y), (*colour(value), alpha))

    def get(self, x, y):
        return self.box.sheet.getpixel((self.left + x, self.top + y))[:3]

    def tone(self, x, y, factor):
        if 0 <= x < self.wide and 0 <= y < self.high:
            r, g, b, a = self.box.sheet.getpixel((self.left + x, self.top + y))
            self.box.sheet.putpixel((self.left + x, self.top + y), (*shade((r, g, b), factor), a))

    def cut(self, x, y):
        if 0 <= x < self.wide and 0 <= y < self.high:
            self.box.sheet.putpixel((self.left + x, self.top + y), (0, 0, 0, 0))

    def rows(self, rows, colours, x=0, y=0):
        """A map of letters. A dot leaves what is there, and an underscore makes a hole."""
        for j, row in enumerate(rows.split()):
            for i, letter in enumerate(row):
                if letter == "_":
                    self.cut(x + i, y + j)
                elif letter != ".":
                    value = colours[letter]
                    self.put(x + i, y + j, value[1:] if value.startswith("*") else value, GLOWS if value.startswith("*") else 255)


class Box:
    def __init__(self, sheet, name, left, top, wide, high, deep):
        self.sheet, self.name, self.dice = sheet, name, random.Random(name)
        self.wide, self.high, self.deep = wide, high, deep
        self.top = Side(self, "top", left + deep, top, wide, deep)
        self.bottom = Side(self, "bottom", left + deep + wide, top, wide, deep)
        self.right = Side(self, "right", left, top + deep, deep, high)
        self.front = Side(self, "front", left + deep, top + deep, wide, high)
        self.left = Side(self, "left", left + deep + wide, top + deep, deep, high)
        self.back = Side(self, "back", left + 2 * deep + wide, top + deep, wide, high)
        self.around = [self.right, self.front, self.left, self.back]
        self.all = [self.top, self.bottom, *self.around]
        # A smooth random field in space, so that the sides meet without a seam.
        self.knots = {}

    def knot(self, *at):
        if at not in self.knots:
            self.knots[at] = random.Random(f"{self.name} {at}").random()
        return self.knots[at]

    def place(self, side, x, y):
        """Where a pixel is in space, in pixels."""
        w, d = self.wide, self.deep
        return {"front": (w - x, y, 0), "right": (w, y, d - x), "left": (0, y, x), "back": (x, y, d), "top": (w - x, 0, d - y), "bottom": (w - x, self.high, d - y)}[side.name]

    def field(self, side, x, y, size, squeeze=1.0):
        """From 0 to 1, in lumps of this size. With "squeeze" below one they are stretched upwards."""
        i, j, k = self.place(side, x, y)
        i, j, k = i / size, j / size * squeeze, k / size
        a, b, c = math.floor(i), math.floor(j), math.floor(k)
        total = 0
        for m in (0, 1):
            for n in (0, 1):
                for o in (0, 1):
                    weight = (i - a if m else 1 - i + a) * (j - b if n else 1 - j + b) * (k - c if o else 1 - k + c)
                    total += weight * self.knot(a + m, b + n, c + o)
        return total

    def fill(self, colours, size=2.5, squeeze=1.0, grain=0.25, sides=None):
        """Mottled in these colours, from the darkest to the lightest."""
        for side in sides or self.all:
            for x in range(side.wide):
                for y in range(side.high):
                    level = self.field(side, x, y, size, squeeze) * (1 - grain) + self.dice.random() * grain
                    level = min(max((level - 0.5) * 1.7 + 0.5, 0), 0.999)
                    side.put(x, y, colours[int(level * len(colours))])

    def fades(self, factor=0.8, rows=2):
        """Darker towards its lower edge, as if something stood in the way of the light."""
        for side in self.around:
            for x in range(side.wide):
                for n in range(rows):
                    side.tone(x, side.high - 1 - n, factor + (1 - factor) * n / rows)
        for x in range(self.bottom.wide):
            for y in range(self.bottom.high):
                self.bottom.tone(x, y, factor)

    def fringe(self, depth, sides=None):
        """The lower edge hangs down in strands of different length."""
        for side in sides or self.around:
            for x in range(side.wide):
                for n in range(self.dice.randint(0, depth)):
                    side.cut(x, side.high - 1 - n)
