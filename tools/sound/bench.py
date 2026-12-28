"""The toolbox for all sounds: chance, filters, envelopes, and small models of things that ring, crumble, stick, bubble,
blow and speak. Everything comes out of these formulas; no recording goes into any sound.

A sound is an array of samples at RATE. While it is made only the levels of its layers against each other matter:
`finish` sets the final one. Frequencies are in hertz and times in seconds. `fall` is always the time in which
something dies away to a third (1/e); after seven of them it is gone.
"""
import math
import zlib
from functools import lru_cache

import numpy as np
from scipy import signal
from scipy.interpolate import CubicSpline, PchipInterpolator
from scipy.ndimage import maximum_filter1d

RATE = 44100
FAR_RATE = 22050  # Is enough for what comes from far away and for loops, which are the longest.
LOUDNESS, FAR_LOUDNESS, PEAK = -20.0, -26.0, -1.8  # In decibels below the loudest that a file can hold.


# ---- The list of sounds ----

SOUNDS = {}


class Recipe:
    def __init__(self, make, count, far, loop):
        self.make, self.count, self.far, self.loop = make, count, far, loop
        self.family = make.__module__

    @property
    def rate(self):
        return FAR_RATE if self.far or self.loop else RATE


def makes(count, far=False, loop=0):
    """Marks a function that makes the sound of its name: how many variants, whether it comes from far away, and how
    long it is if it repeats."""
    def register(make):
        SOUNDS[make.__name__] = Recipe(make, count, far, loop)
        return make
    return register


# ---- Chance ----

class Take:
    """One variant of a sound while it is made. Its name and number are the seed, so a change to one sound never
    changes another.

    A loop is made of two rounds of the same noise and the same events, and only the second is kept. By then every
    filter and echo has settled, so its end runs into its beginning by itself."""

    def __init__(self, name, number=1, loop=0):
        self.number, self.loop = number, loop
        self.chance = np.random.RandomState(zlib.crc32(f"{name}_{number}".encode()))  # NumPy promises to keep its numbers.

    @property
    def once(self):
        """For what sounds only once within a loop, such as a single bubble: the same chance, but no rounds."""
        single = Take.__new__(Take)
        single.number, single.loop, single.chance = self.number, 0, self.chance
        return single

    def between(self, low, high, count=None):
        return self.chance.uniform(low, high, count)

    def spread(self, most, count=None):
        return self.chance.uniform(-most, most, count)

    def about(self, value, share=0.06):
        """The value, a little off each time."""
        return value * (1 + self.spread(share))

    def octaves(self, low, high, count=None):
        """Between two frequencies, with as many in each octave."""
        return low * (high / low) ** self.chance.uniform(0, 1, count)

    def pick(self, choices):
        return choices[self.chance.randint(len(choices))]

    def noise(self, seconds=None):
        if self.loop:
            return np.tile(self.chance.randn(samples(self.loop)), 2)
        return self.chance.randn(samples(seconds))

    def wander(self, speed, seconds=None):
        """A smooth curve between about -1 and 1 that turns this many times a second."""
        if self.loop:
            knots = self.spread(1, max(3, round(self.loop * speed)))
            curve = CubicSpline(np.linspace(0, self.loop, len(knots) + 1), np.append(knots, knots[0]), bc_type="periodic")
            return np.tile(curve(clock(self.loop)), 2)
        knots = self.spread(1, math.ceil(seconds * speed) + 3)
        return CubicSpline(np.arange(len(knots)) / speed, knots)(clock(seconds) + self.between(0, 1) / speed)

    def strewn(self, rate, seconds=None):
        """Times without any order, this many a second."""
        seconds = self.loop or seconds
        return np.sort(self.between(0, seconds, max(1, self.chance.poisson(rate * seconds))))

    def fading(self, count, fall, start=0.0):
        """Times that come thick and fast at first and then fewer and fewer, and none after four falls."""
        return start - fall * np.log(1 - np.sort(self.between(0, 1 - math.exp(-4), count)))

    def lay(self, pieces, seconds=0):
        """Puts sounds at their times, (time, samples) each. In a loop, what hangs over the end goes on at the beginning."""
        pieces = [(int(max(at, 0) * RATE), piece) for at, piece in pieces]
        count = max([samples(seconds)] + [start + len(piece) for start, piece in pieces])
        round_ = samples(self.loop)
        out = np.zeros(-(-count // round_) * round_ if self.loop else count)
        for start, piece in pieces:
            out[start:start + len(piece)] += piece
        return np.tile(out.reshape(-1, round_).sum(0), 2) if self.loop else out


# ---- Layers ----

def samples(seconds):
    return int(round(seconds * RATE))


def clock(seconds):
    return np.arange(samples(seconds)) / RATE


def later(x, seconds):
    return np.concatenate([np.zeros(samples(seconds)), x])


def mix(*layers):
    out = np.zeros(max(len(layer) for layer in layers))
    for layer in layers:
        out[:len(layer)] += layer
    return out


def even(x):
    """Brings noise to a loudness of 1, so that layers can be weighed against each other."""
    return x / max(1e-9, np.sqrt(np.mean(x ** 2)))


def full(x):
    """The same for what is struck: its highest point becomes 1."""
    return x / max(1e-9, np.abs(x).max())


def warm(x, drive=1.0):
    """Rounds off the peaks. This adds overtones, so that a low thud can be heard from small loudspeakers too."""
    return np.tanh(drive * x) / drive


# ---- Envelopes ----

def curve(count, *points):
    """A smooth line through (time, value) points. It keeps to the last value."""
    times, values = zip(*points)
    at = np.arange(count) / RATE
    return PchipInterpolator(times, values)(np.clip(at, times[0], times[-1])) if len(points) > 1 else np.full(count, float(values[0]))


def bend(seconds, *points):
    """The same for a length of time, through (share of it, value) points."""
    return curve(samples(seconds), *((share * seconds, value) for share, value in points))


def shape(x, *points):
    return x * curve(len(x), *points)


def fade(x, fall, rise=0.0005):
    at = np.arange(len(x)) / RATE
    return x * (1 - np.exp(-at / rise)) * np.exp(-at / fall)


# ---- Filters ----

def biquad(kind, freq, q=0.707, gain=0.0):
    """The usual filters of second order, after Robert Bristow-Johnson's cookbook."""
    w = 2 * math.pi * min(max(freq, 5.0), 0.48 * RATE) / RATE
    c, s = math.cos(w), math.sin(w) / (2 * q)
    if kind == "low":
        b, a = ((1 - c) / 2, 1 - c, (1 - c) / 2), (1 + s, -2 * c, 1 - s)
    elif kind == "high":
        b, a = ((1 + c) / 2, -1 - c, (1 + c) / 2), (1 + s, -2 * c, 1 - s)
    elif kind == "tone":
        b, a = (s, 0, -s), (1 + s, -2 * c, 1 - s)
    elif kind == "bell":
        g = 10 ** (gain / 40)
        b, a = (1 + s * g, -2 * c, 1 - s * g), (1 + s / g, -2 * c, 1 - s / g)
    else:  # "treble": everything above freq up or down.
        g = 10 ** (gain / 40)
        r = 2 * math.sqrt(g) * s
        b = g * (g + 1 + (g - 1) * c + r), -2 * g * (g - 1 + (g + 1) * c), g * (g + 1 + (g - 1) * c - r)
        a = g + 1 - (g - 1) * c + r, 2 * (g - 1 - (g + 1) * c), g + 1 - (g - 1) * c - r
    return np.array([[*(v / a[0] for v in b), 1, a[1] / a[0], a[2] / a[0]]])


def run(x, kind, freq, q=0.707, gain=0.0, step=64):
    """Filters x. Where freq, q or gain is a curve, the filter follows it in steps of 64 samples."""
    controls, x = (freq, q, gain), x + 1e-20  # In true silence the filter's memory fades to numbers that slow the processor.
    if all(np.isscalar(c) for c in controls):
        return signal.sosfilt(biquad(kind, *controls), x)
    out, state = np.empty(len(x)), np.zeros((1, 2))
    for start in range(0, len(x), step):
        sos = biquad(kind, *(c if np.isscalar(c) else c[start] for c in controls))
        out[start:start + step], state = signal.sosfilt(sos, x[start:start + step], zi=state)
    return out


def low(x, freq, steep=1):
    """Keeps what is below freq. Each step of `steep` takes off 12 dB per octave more."""
    for i in range(steep):
        x = run(x, "low", freq, 1 / (2 * math.cos(math.pi * (2 * i + 1) / (4 * steep))))
    return x


def high(x, freq, steep=1):
    for i in range(steep):
        x = run(x, "high", freq, 1 / (2 * math.cos(math.pi * (2 * i + 1) / (4 * steep))))
    return x


def band(x, bottom, top, steep=1):
    return low(high(x, bottom, steep), top, steep)


def tone(x, freq, width):
    """Keeps a narrow strip, `width` hertz wide, as a tube or a hollow does."""
    return run(x, "tone", freq, freq / width)


def treble(x, freq, gain):
    """Lifts or lowers everything above freq by this many decibels."""
    return run(x, "treble", freq, 0.6, gain)


def bell(x, freq, gain, q=0.9):
    return run(x, "bell", freq, q, gain)


# ---- Things that are struck ----
#
# What tells the ear stone from wood and wood from iron is how fast they swallow a tone. Every material lets it go round
# for about the same number of times before it is gone, whatever its height: 2 or 3 `turns` in rock, 8 in wood, 40 in iron.

def body(modes, seconds=None):
    """How a thing rings: its modes are (frequency, fall, strength)."""
    freqs, falls, strengths = (np.array(column, float)[:, None] for column in zip(*modes))
    at = clock(seconds or 7 * falls.max())
    return (strengths * np.exp(-at / falls) * np.sin(2 * np.pi * freqs * at)).sum(0)


def touch(x, seconds):
    """The same blow, but the two things touch for this long. Heavy and soft ones do so for longer, and sound duller."""
    force = np.hanning(max(3, samples(seconds) + 2))
    return signal.fftconvolve(x, force / force.sum())


def through(x, modes):
    """Lets a thing with these modes ring from whatever is done to it."""
    return signal.fftconvolve(x, body(modes))[:len(x)]


def crowd(t, lowest, highest, turns, tilt=0.0, count=60):
    """A dense, heavy thing answers with so many tones at once, and so briefly, that none can be heard by itself.
    `tilt` weakens the high ones."""
    freqs = t.octaves(lowest, highest, count)
    return full(body(list(zip(freqs, turns / freqs * t.between(0.6, 1.5, count), t.chance.randn(count) * (lowest / freqs) ** tilt))))


def slab(base, count, stretch, pair):
    """The tones of a block or sheet of metal: further and further apart, and in close pairs that beat."""
    return [(base * number ** stretch * beside, 1) for number in range(1, count + 1) for beside in (1, 1 + pair)]


def strike(t, dense, tones=(), turns=8, share=0.5, contact=0.0006, size=1.0, lasting=0.0):
    """A hard thing is struck. `dense` is its crowd (lowest, highest, turns, tilt). `tones` are the few that stand out,
    (frequency, strength) each: they last for `turns`, the high ones for more by the power `lasting`, and are as loud
    as `share`. A larger `size` is lower."""
    lowest, highest, short, tilt = dense
    layers = [crowd(t, lowest / size, highest / size, short, tilt)]
    if tones:
        few = [(min(t.about(freq, 0.04) / size, 16000), turns * (freq / tones[0][0]) ** lasting * size / freq * t.between(0.8, 1.2), loud * t.between(0.3, 1.2) * t.pick((-1, 1)))
               for freq, loud in tones]
        layers.append(share * full(body(few)))
    return full(touch(mix(*layers), contact))


def grains(t, times, pitch, turns=2.0, slope=0.7, wild=2.5, hard=False):
    """Many tiny hits at these times, their tones between the two of `pitch`. Large grains are low and loud, small ones
    high and faint, by `slope`; `wild` is how much a few of them stand out. A hard one clicks, a soft one only thuds."""
    count = len(times)
    freqs = t.octaves(*pitch, count)
    loud = (pitch[0] / freqs) ** slope * t.between(0, 1, count) ** wild * t.chance.choice((-1, 1), count)
    falls, begins = turns * t.between(0.6, 1.5, count) / freqs, t.between(0, 2 * np.pi, count) * hard
    pieces = []
    for at, freq, fall, amount, begin in zip(times, freqs, falls, loud, begins):
        span = clock(min(6 * fall, 0.6))
        pieces.append((at, amount * np.exp(-span / fall) * np.sin(2 * np.pi * freq * span + begin)))
    out = t.lay(pieces)
    return high(out, 0.6 * pitch[0]) if hard else out


def snaps(t, times, lowest, turns=1.3, dull=-9.0, slope=0.5, wild=4.0, kinds=5):
    """Brittle things break at these times. Unlike a grain, each snap holds everything from its lowest tone upwards.
    A few are loud and most are faint, by `wild`. `dull` is what the highs lose, in decibels."""
    kind, loud, out = t.chance.randint(kinds, size=len(times)), t.between(0, 1, len(times)) ** wild, np.zeros(1)
    for number, freq in enumerate(np.geomspace(*lowest, kinds) * (1 + t.spread(0.08, kinds))):
        mine, tick = kind == number, clock(6 * turns / freq)
        path = t.lay([(at, amount * np.exp(-tick * freq / turns)) for at, amount in zip(times[mine], loud[mine])], times.max() + 0.03)
        out = mix(out, (lowest[0] / freq) ** (slope - 0.5) * high(treble(path * t.noise(len(path) / RATE), 2.2 * freq, dull), freq))
    return low(out, 8500)


def burst(t, seconds, bands, rise=0.001):
    """Noise in strips an octave wide that die away each in its own time: {frequency: (strength, fall)}."""
    return sum(strength * fade(even(band(t.noise(seconds), freq / 1.4, freq * 1.4)), fall, rise)
               for freq, (strength, fall) in bands.items())


def weight(t, fall=0.018, freq=150):
    """Something heavy comes down on something firm: a dull push without a tone."""
    return full(burst(t, 8 * fall, {freq: (1, fall), 1.85 * freq: (0.8, fall)}, 0.002))


def thump(freq, fall=0.025, soft=0.003, drop=1.0):
    """Something heavy comes down on something that gives way: a low tone that sinks."""
    at, slide = clock(6 * fall), 0.6 * fall
    return np.sin(2 * np.pi * freq * (at + drop * slide * (1 - np.exp(-at / slide)))) * (1 - np.exp(-at / soft)) * np.exp(-at / fall)


# ---- Things that rub ----

def rustle(t, times, pitch, fall=0.008, width=0.8, wild=1.5):
    """Dry things that brush past each other: a short breath of noise for each blade, leaf or fold."""
    freqs, loud = t.octaves(*pitch, len(times)), t.between(0, 1, len(times)) ** wild
    return t.lay([(at, amount * fade(even(tone(t.chance.randn(samples(6 * fall)), freq, width * freq)), fall, fall / 5))
                  for at, freq, amount in zip(times, freqs, loud)])


def slips(t, rate, uneven=0.15):
    """The jerks of a thing that sticks and slips and sticks again: a pulse each time that it lets go. `rate` is a
    curve of how often that happens in a second."""
    turns = np.cumsum(rate) / RATE
    number = np.floor(turns).astype(int)
    shifts = t.spread(uneven / 2, number[-1] + 2)
    out = np.zeros(len(rate))
    for n in range(1, number[-1] + 1):
        at = np.searchsorted(turns, n + shifts[n])
        if at < len(out):
            out[at] += 1 + t.spread(min(1, 2 * uneven))
    return out


# ---- Water ----

def bubbles(t, times, sizes, rise=0.1, slope=1.2, wild=1.5):
    """Bubbles of air in water, their sizes (radius in millimetres) between the two given. Each rings at a tone set by
    its size (Minnaert) and loses its sound faster the smaller it is. `rise` is how much its tone climbs meanwhile."""
    count = len(times)
    radii = t.octaves(*sizes, count)
    loud = (radii / sizes[1]) ** slope * t.between(0, 1, count) ** wild * t.chance.choice((-1, 1), count)
    return t.lay([(at, amount * bubble(radius, rise)) for at, radius, amount in zip(times, radii, loud)])


def bubble(radius, rise=0.1):
    freq, loss = 3260 / radius, 130 / radius + 228 * radius ** -1.5
    at = clock(min(7 / loss, 0.5))
    return np.sin(2 * np.pi * freq * at * (1 + rise * loss * at / 2)) * np.exp(-loss * at) * (1 - np.exp(-at * freq * 2))


def froth(t, seconds, soon=1.2, late=2.3, count=340, sizes=(1.1, 4.7)):
    """So many small bubbles at once that they only hiss together. They come thickest early or late by `soon` and `late`."""
    return full(bubbles(t, np.sort(0.02 + 0.75 * seconds * t.chance.beta(soon, late, count)), sizes, 0.055, 0.55, 1.3))


def spatter(t, seconds, soon=1.7, late=3.2, count=260):
    """Fine drops that hit the surface again, far too many to count."""
    return full(grains(t, np.sort(seconds * t.chance.beta(soon, late, count)), (2200, 6800), 1, 0.4, 2.5, hard=True))


def flow(t, seconds, path, loud, spread=1.4, sparse=0.4):
    """A mass of water on the move. It rushes and sloshes, and has no bubble that one could hear by itself: noise in
    strips half an octave wide, each torn by eddies of its own size, and those around `path` the strongest. `path` and
    `loud` go through (share of the time, value) points. `spread` is in octaves; the more `sparse`, the thinner the water."""
    middle, out = np.log2(bend(seconds, *path)), 0
    for freq in 2 ** np.arange(np.log2(110), np.log2(7500), 0.5):
        strip = even(band(t.noise(seconds), freq / 1.19, freq * 1.19))
        eddies = 1.6 * t.wander(np.clip(freq / 7, 9, 260), seconds) + 0.7 * t.wander(np.clip(freq / 35, 5, 40), seconds)
        out = out + strip * np.exp(sparse * eddies - 0.5 * ((np.log2(freq) - middle) / spread) ** 2)
    return even(out) * bend(seconds, *loud)


# ---- Voices ----

def voice(t, pitch, open_=0.6, rough=0.02, split=0.0, breath=0.05, leak=0.3):
    """The air that comes through vocal folds. `pitch` is a curve. They are apart for the share `open_` of each turn:
    little sounds pressed, much sounds soft. `rough` makes the turns uneven, `split` weakens every second one, which
    growls, and `breath` is the hiss of the air itself, of which a share `leak` escapes even while they are shut."""
    turns = np.cumsum(pitch * (1 + rough * t.wander(60, len(pitch) / RATE)[:len(pitch)])) / RATE
    number = turns.astype(int)
    phase = turns - number
    strength = 1 + 2 * rough * t.chance.randn(number[-1] + 1)[number] - split * (number % 2)
    crest = 0.62 * open_
    flow = strength * np.where(phase < crest, 0.5 - 0.5 * np.cos(np.pi * phase / crest),
                               np.cos(np.pi / 2 * np.minimum((phase - crest) / (open_ - crest), 1)))
    hiss = high(t.chance.randn(len(pitch)), 400) * (leak + flow)
    return np.diff(flow, prepend=0) * RATE / (2 * np.pi * pitch) + breath * hiss


def throat(x, *tones):
    """The mouth and throat above them: a tube that strengthens some tones, (frequency, width, strength) each, numbers
    or curves. Every second one is turned over; otherwise neighbours would cancel each other out in between."""
    return sum((-1) ** i * strength * tone(x, freq, width) for i, (freq, width, strength) in enumerate(tones))


# ---- Places ----

def away(x, metres):
    """What is left of a sound at this distance. Air and rough ground swallow the highs first."""
    return low(low(x, 24000 / (1 + metres / 10)), 30000 / (1 + metres / 10))


def echo(t, x, seconds, size=8.0, dull=2500.0, wet=0.6):
    """The answer of a cave that is `size` metres wide and rings for so many seconds. The rock swallows what is above
    `dull`, and the longer the sound goes back and forth, the more of it."""
    at = clock(1.2 * seconds)
    first = 2 * size / 340
    tail = sum(band(t.chance.randn(len(at)), bottom, top) * np.exp(-6.9 * at / (seconds * share))
               for bottom, top, share in ((60, 300, 1), (300, 1000, 0.8), (1000, dull * 1.5, 0.5)))
    tail = even(low(tail, dull)) * np.clip(at / first, 0, 1) ** 1.5 * (at > first / 3)
    for number, back in enumerate(first * np.cumsum(t.between(0.4, 1.0, 6))):  # The nearest walls answer one by one.
        tail[int(back * RATE)] += t.pick((-1, 1)) * 14 / (1 + number)
    answer = signal.fftconvolve(x, low(tail, dull))
    return mix(x, wet * answer * np.sqrt(np.mean(x ** 2) * len(x) / max(1e-12, np.sum(answer ** 2))))


# ---- The end of the work: loudness and cut ----

@lru_cache
def ear(rate):
    """The K-weighting of ITU-R BS.1770, worked out for any rate: the head lifts the highs a little, and the deepest
    lows count less."""
    k = math.tan(math.pi * 1681.974450955533 / rate)
    q, high_, band_ = 0.7071752369554196, 10 ** (3.999843853973347 / 20), 10 ** (3.999843853973347 / 20 * 0.4996667741545416)
    a = 1 + k / q + k * k
    head = [(high_ + band_ * k / q + k * k) / a, 2 * (k * k - high_) / a, (high_ - band_ * k / q + k * k) / a, 1, 2 * (k * k - 1) / a, (1 - k / q + k * k) / a]
    k, q = math.tan(math.pi * 38.13547087602444 / rate), 0.5003270373238773
    a = 1 + k / q + k * k
    return np.array([head, [1, -2, 1, 1, 2 * (k * k - 1) / a, (1 - k / q + k * k) / a]])


def loudness(x, rate, whole=False, loop=False):
    """In decibels, of the loudest tenth of a second or of the whole sound."""
    heard = signal.sosfilt(ear(rate), np.tile(x, 2) if loop else np.append(x, np.zeros(rate // 20)))[len(x) if loop else 0:]
    power = np.concatenate([[0], np.cumsum(heard ** 2)])
    window = rate // 10
    power = power[-1] / len(x) if whole or loop else (power[window:] - power[:-window]).max() / window if len(power) > window else power[-1] / window
    return -0.691 + 10 * math.log10(power + 1e-20)


def tame(x, most, rate, loop=False):
    """Holds peaks down so gently that it cannot be heard: it sees them coming two milliseconds ahead."""
    reach = rate // 500
    over = np.maximum(np.abs(x) / most, 1)
    held = maximum_filter1d(over, 2 * reach + 1, mode="wrap" if loop else "nearest")
    smooth = np.hanning(2 * reach + 3)[1:-1]
    held = np.convolve(np.pad(held, reach, mode="wrap" if loop else "edge"), smooth / smooth.sum(), "valid")
    return x / held


def finish(x, recipe):
    """Brings a sound to its file's rate, loudness and length."""
    rate, loop = recipe.rate, bool(recipe.loop)
    if loop:
        x = high(x, 25)[samples(recipe.loop):2 * samples(recipe.loop)]
        x = signal.resample(x, round(recipe.loop * rate)) if rate != RATE else x
        x = x - x.mean()
    else:
        x = high(np.append(x, np.zeros(samples(0.02))), 25)
        x = x if recipe.far else treble(bell(x, 3600, -3, 0.6), 7500, -4)  # The house tone: nothing close may ever be shrill.
        x = signal.resample_poly(x, 1, RATE // rate) if rate != RATE else x
        x = trim(x / np.abs(x).max(), rate, 0.002)
    whole, most = recipe.far or loop, 10 ** (PEAK / 20)
    wanted, gain, out = FAR_LOUDNESS if whole else LOUDNESS, 1.0, x
    for _ in range(6):  # Holding down the peaks and cutting off the end make it a little quieter again.
        gain *= 10 ** ((wanted - loudness(out, rate, whole, loop)) / 20)
        gain = min(gain, 1.5 * most / np.abs(x).max())  # Peaks are held down by 3.5 dB at most. What has more stays quieter.
        out = tame(gain * x, most, rate, loop)
        out = out if loop else trim(out, rate, 0.001)
    around = np.hanning(len(out))
    return out - out.sum() / around.sum() * around  # Nothing is left that would push the loudspeaker to one side.


def trim(x, rate, floor):
    """Cuts off what cannot be heard before and after, and lets the end run out into silence."""
    heard = np.flatnonzero(np.abs(x) > floor)
    start, stop = max(0, heard[0] - rate // 2000), min(len(x), heard[-1] + 1)
    x = x[start:stop].copy()
    if start:
        x[:rate // 2000] *= np.linspace(0, 1, rate // 2000)
    out = min(len(x) // 3, rate // 40)
    x[-out:] *= (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, out))) ** 2
    return x
