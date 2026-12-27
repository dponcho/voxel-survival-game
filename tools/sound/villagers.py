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


def folds(t, pitch, waver, jitter, open_, dull):
    """The pulses of air that the folds let through, for a curve of pitch. Nobody holds a tone quite still."""
    turns = np.cumsum(pitch * waver) / RATE
    number = turns.astype(int)
    strength = 1 + jitter * t.chance.randn(number[-1] + 1)[number]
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


def resonate(air, ajar, vowels, size, wide):
    """Voice box, mouth and nose. Ender walkers use the same resonances with a different breath."""
    count, seconds = len(air), len(air) / RATE
    letters = np.array([VOWELS[letter] for letter in (vowels if len(vowels) > 1 else 2 * vowels)])
    places = np.linspace(0, 1, len(letters))
    for n, (low_width, more) in enumerate(((55, 45), (160, -70), (220, -90))):
        said = bend(seconds, *zip(places, letters[:, n]))
        air = pass_on(air, size * (HUM[n] * (1 - ajar) + said * ajar), wide * (low_width + more * ajar))
    for freq, width in ((3400, 220), (4400, 300)):
        air = pass_on(air, np.full(count, size * freq), np.full(count, wide * width))
    air = pass_on(air, np.full(count, size * 285), np.full(count, 110.0))  # The nose, which an open mouth takes back.
    air = pass_on(air, size * (870 * (1 - ajar) + 285 * ajar), 110 + 120 * (1 - ajar), swallows=True)
    return air


def murmur(t, seconds, pitch, mouth, vowels, sounds, breath):
    """The mouth opens from 0 to 1 through a series of vowels. The folds lose their regular beat as
    the breath gives out. Some air still escapes past the lips after the voice has stopped."""
    ajar = np.clip(.1 + .9 * bend(seconds, *mouth) + .05 * t.wander(9, seconds), .06, 1)
    pressure = bend(seconds, *sounds) * (1 + .15 * t.wander(19, seconds))
    wind = bend(seconds, *breath) * band(t.noise(seconds), 390, 5700)
    waver = 1 + .026 * t.wander(10, seconds) + (.02 + .06 * (1 - pressure)) * t.wander(65, seconds)
    pulses = folds(t, pitch * (.85 + .15 * pressure), waver, .13, .71, 3200)
    air = resonate(pulses * pressure + .52 * wind, ajar, vowels, 1.04, 1.42)
    lips = throat(wind, (600 + 280 * ajar, 480, 1), (1500, 760, .7), (3300, 1500, .35))
    return even(air) * (.55 + .45 * ajar) + (.2 + .14 * ajar) * lips


def outside(t, x):
    return echo(t, x + 1.5 * high(x, 2500), 0.3, 3, 6000, 0.2)


@makes(5)
def villager_say(t):
    shut, ends = [(0, 0), (1, 0)], [(0, 1), (1, 4)]
    # How long, and then pitch, mouth, vowels, folds and breath along the way.
    seconds, way, mouth, vowels, sounds, breath = [
        (.46, [(0, 1), (.28, .88), (.42, .99), (.58, 1.25), (1, 1.05)], [(0, 0), (.42, .34), (.61, .09), (1, 0)], "uh", [(0, .8), (.3, 1), (.4, .12), (.5, .9), (.8, 1), (1, .5)],
         [(0, 1), (.33, 1), (.4, 8), (.5, 2), (1, 1.5)]),  # Mm-hm.
        (.37, [(0, .82), (.3, .88), (.7, 1.35), (1, 1.24)], [(0, .15), (.2, .75), (.7, .6), (1, .1)], ("uh", "o"), [(0, .1), (.12, 1), (.8, 1), (1, .5)],
         [(0, 9), (.12, 2), (.3, 1), (1, 1.5)]),  # Huh?
        (.51, [(0, .99), (.19, 1.18), (.4, .93), (.65, 1.12), (1, .7)], [(0, .2), (.15, .78), (.32, .58), (.44, 0), (.65, .7), (.85, .55), (1, 0)],
         ("uh", "e", "l", "o", "o"), [(0, .05), (.1, 1), (.42, .05), (.55, 1), (.85, .8), (1, .3)], [(0, 10), (.1, 2), (.42, 5), (.71, 1), (1, 2)]),  # A two-syllable greeting.
        (.42, [(0, 1.02), (.35, 1.12), (.7, 1.02), (1, .88)], [(0, 0), (.2, 0), (.34, .9), (.7, .8), (1, .3)], ("uh", "a", "uh"), [(0, .7), (.2, .9), (.4, 1), (.8, .8), (1, .4)],
         [(0, 1), (.6, 1), (1, 3)]),  # Mm-ah.
        (.59, [(0, .96), (.28, 1.14), (.68, .94), (1, .71)], shut, "uh", [(0, .6), (.3, 1), (.8, .85), (1, .4)], ends),  # Hmm.
    ][t.number - 1]
    out = murmur(t, seconds, t.about(120, .04) * bend(seconds, *way), mouth, vowels if isinstance(vowels, tuple) else (vowels,), sounds, breath)
    return outside(t, shape(out, (0, 0), (.05 * seconds, 1), (.8 * seconds, .9), (seconds, 0)))


@makes(2)
def villager_hurt(t):
    """A breath that is knocked out of somebody."""
    seconds = t.about(.3, .1)
    out = murmur(t, seconds, t.about(169, .05) * bend(seconds, (0, .95), (.18, 1.24), (.4, .92), (1, .7)), [(0, .3), (.12, .88), (.52, .7), (1, .08)], (("uh", "a", "uh"), ("a", "o", "uh"))[t.number - 1],
                 [(0, .3), (.08, 1), (.6, .8), (1, .1)], [(0, 9), (.15, 4), (.5, 3), (1, 6)])
    gasp = outside(t, shape(out, (0, 0), (.05 * seconds, 1), (.5 * seconds, .7), (seconds, 0)))
    return mix(full(gasp), .45 * flesh(t, .7, .021, 150))


@makes(1)
def villager_death(t):
    """A sigh that runs out of breath, and then the body sits down on the ground."""
    seconds = .89
    out = murmur(t, seconds, 151 * bend(seconds, (0, 1), (.11, 1.13), (.42, .75), (1, .61)), [(0, .32), (.15, .76), (.4, .34), (1, .1)], ("a", "uh", "o"),
                 [(0, .4), (.1, 1), (.31, .43), (.56, 0)], [(0, 4), (.2, 2), (.52, 7), (1, 2)])
    return mix(full(outside(t, shape(out, (0, 0), (.06 * seconds, 1), (.45 * seconds, .7), (.98 * seconds, 0)))), later(.4 * flesh(t, .8, .032, 130, .6, .3), .72))
