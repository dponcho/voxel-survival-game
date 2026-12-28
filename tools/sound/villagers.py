"""The people of the villages. They have no words that anybody could make out: they hum and murmur with a mouth that is
mostly closed, friendly and a little sleepy, and one hears whether it is a greeting, a question or a thought.

`throat()` from the toolbox adds the tones of a mouth side by side, which is enough for beasts. A person needs more: here
the air goes through one tone after the other, as in a real throat, and in closed mouths out through the nose."""
from scipy import signal

from bench import *  # noqa: F403
from player import flesh

# The lowest three tones of a mouth that says one of these, for a grown man. HUM is a closed one.
HUM = (270, 1050, 2250)
VOWELS = {"a": (740, 1180, 2550), "e": (500, 1750, 2550), "o": (470, 860, 2450), "uh": (600, 1150, 2500), "l": (360, 1100, 2600)}


def folds(t, pitch, open_=0.8, dull=2400.0):
    """The pulses of air that the folds let through, for a curve of pitch. Nobody holds a tone quite still."""
    at = np.arange(len(pitch)) / RATE
    waver = 1 + 0.0055 * sum(np.sin(2 * np.pi * speed * at + t.between(0, 6)) for speed in (12.7, 7.1, 4.7))
    turns = np.cumsum(pitch * waver) / RATE
    number = turns.astype(int)
    strength = 1 + 0.05 * t.chance.randn(number[-1] + 1)[number]
    part = (turns - number) / open_
    flow = np.where(part < 1, strength * part ** 2 * (1 - part) * 6.75, 0)
    keep = np.exp(-2 * np.pi * dull / RATE)
    return signal.lfilter([2.2 * (1 - keep)], [1, -keep], np.diff(flow, prepend=0) * RATE / (2 * np.pi * pitch))


def pass_on(x, freq, width, swallows=False):
    """One tone of a throat, whose pitch and width are curves: it is strengthened, or swallowed."""
    near = np.exp(-np.pi * width / RATE)
    one, two = 2 * near * np.cos(2 * np.pi * freq / RATE), -near * near
    gain = 1 - one - two
    if swallows:
        return (x - one * later(x, 1 / RATE)[:len(x)] - two * later(x, 2 / RATE)[:len(x)]) / gain
    out, last, before = np.empty_like(x), 0.0, 0.0
    for i, (sample, first, second) in enumerate(zip((gain * x).tolist(), one.tolist(), two.tolist())):
        last, before = sample + first * last + second * before, last
        out[i] = last
    return out


def murmur(t, seconds, pitch, mouth, vowels, sounds, breath, size=1.19, wide=1.45):
    """All of these are curves through (share of the time, value) points. `mouth` goes from closed (0) to open (1),
    `vowels` are the letters it passes, `sounds` is how strong the folds are and `breath` how much air hisses.
    The voice comes back from the walls and the ground around it: without that it would sound like a machine."""
    def over(points):
        return np.maximum(bend(seconds, *points), 0)
    count = samples(seconds)
    ajar = 0.2 + 0.8 * np.minimum(over(mouth), 1)
    letters = np.array([VOWELS[letter] for letter in (vowels if len(vowels) > 1 else 2 * vowels)])
    places = np.linspace(0, 1, len(letters))
    air = folds(t, pitch) * over(sounds) + 0.075 * over(breath) * low(high(t.chance.randn(count), 450), 7000)
    for n, (low_width, more) in enumerate(((55, 45), (160, -70), (220, -90))):
        said = bend(seconds, *zip(places, letters[:, n]))
        air = pass_on(air, size * (HUM[n] * (1 - ajar) + said * ajar), wide * (low_width + more * ajar))
    for freq, width in ((3400, 220), (4400, 300)):
        air = pass_on(air, np.full(count, size * freq), np.full(count, wide * width))
    air = pass_on(air, np.full(count, size * 285), np.full(count, 110.0))  # The nose, which an open mouth takes back.
    air = pass_on(air, size * (870 * (1 - ajar) + 285 * ajar), 110 + 120 * (1 - ajar), swallows=True)
    return air * (0.45 + 0.55 * ajar)


def outside(t, x):
    return echo(t, x + 1.5 * high(x, 2500), 0.3, 3, 6000, 0.2)


@makes(5)
def villager_say(t):
    shut, ends = [(0, 0), (1, 0)], [(0, 1), (1, 2)]
    # How long, and then pitch, mouth, vowels, folds and breath along the way.
    seconds, way, mouth, vowels, sounds, breath = [
        (.56, [(0, 1), (.3, .96), (.42, 1), (.62, 1.2), (1, 1.12)], shut, "uh", [(0, .8), (.3, 1), (.4, .12), (.5, .9), (.8, 1), (1, .5)],
         [(0, 1), (.33, 1), (.4, 5), (.5, 1), (1, 1.5)]),  # Mm-hm.
        (.42, [(0, .98), (.3, .97), (.7, 1.2), (1, 1.34)], [(0, .15), (.2, .75), (.7, .6), (1, .1)], ("uh", "o"), [(0, .1), (.12, 1), (.8, 1), (1, .5)],
         [(0, 9), (.12, 2), (.3, 1), (1, 1.5)]),  # Huh?
        (.66, [(0, 1.08), (.25, 1.18), (.45, 1.06), (.65, 1.04), (1, .82)], [(0, .6), (.15, .9), (.35, .8), (.45, .55), (.55, .9), (.85, .8), (1, .4)],
         ("e", "e", "l", "o", "o"), [(0, .05), (.1, 1), (.42, .8), (.55, 1), (.85, .8), (1, .3)], [(0, 10), (.1, 2), (.2, 1), (1, 2)]),  # Almost a hello.
        (.5, [(0, 1.02), (.35, 1.12), (.7, 1.02), (1, .88)], [(0, 0), (.2, 0), (.34, .9), (.7, .8), (1, .3)], ("uh", "a", "uh"), [(0, .7), (.2, .9), (.4, 1), (.8, .8), (1, .4)],
         [(0, 1), (.6, 1), (1, 3)]),  # Mm-ah.
        (.7, [(0, .96), (.35, 1.08), (.7, .99), (1, .88)], shut, "uh", [(0, .6), (.3, 1), (.8, .85), (1, .4)], ends),  # Hmm.
    ][t.number - 1]
    out = murmur(t, seconds, t.about(145, 0.03) * bend(seconds, *way), mouth, vowels if isinstance(vowels, tuple) else (vowels,), sounds, breath)
    return outside(t, shape(out, (0, 0), (.05 * seconds, 1), (.8 * seconds, .9), (seconds, 0)))


@makes(2)
def villager_hurt(t):
    """A breath that is knocked out of somebody."""
    seconds = t.about(.3, .1)
    out = murmur(t, seconds, t.about(192, .05) * bend(seconds, (0, .95), (.25, 1.2), (1, .74)), [(0, .3), (.12, 1), (.7, .8), (1, .3)], (("uh", "a", "uh"), ("a", "o", "uh"))[t.number - 1],
                 [(0, .3), (.08, 1), (.6, .8), (1, .1)], [(0, 9), (.15, 4), (.5, 3), (1, 6)])
    return outside(t, shape(out, (0, 0), (.05 * seconds, 1), (.5 * seconds, .7), (seconds, 0)))


@makes(1)
def villager_death(t):
    """A sigh that runs out of breath, and then the body sits down on the ground."""
    seconds = 1.0
    out = murmur(t, seconds, 168 * bend(seconds, (0, 1), (.12, 1.1), (.5, .82), (1, .6)), [(0, .4), (.15, .95), (.6, .6), (1, .1)], ("a", "uh", "o"),
                 [(0, .4), (.1, 1), (.5, .6), (.9, .1), (1, 0)], [(0, 5), (.2, 4), (.6, 9), (1, 7)])
    return mix(full(outside(t, shape(out, (0, 0), (.06 * seconds, 1), (.45 * seconds, .7), (.98 * seconds, 0)))), later(.4 * flesh(t, .8, .032, 130, .6, .3), .72))
