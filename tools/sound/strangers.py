"""Those who come from the Nether and the End, and what opens the way there. Each of them has something that nobody
else has: ender walkers speak backwards, blazes breathe through iron, silverfish are all legs, and everything that has
to do with the End rings like glass."""
from bench import *  # noqa: F403
from materials import BONE, GLASS, METAL, STONE
from monsters import chitter
from player import flesh, whoosh
from surroundings import flames
from villagers import VOWELS, folds, resonate

ICE = [(1, 1), (2.32, .7), (4.25, .45), (6.63, .28), (9.38, .15)]  # The tones of a thin glass bowl above its lowest one.


def bowl(t, freq, fall, seconds, rise=0.004):
    """A glass bowl that is touched, not struck. Its two sides are not quite alike, so its tones beat."""
    modes = [(freq * times * beside, fall / times ** .55, loud * t.between(.6, 1)) for times, loud in ICE for beside in (1, 1 + t.between(.002, .005))]
    out = body(modes, seconds)
    return full(out * (1 - np.exp(-clock(seconds) / rise)))


def dust(t, start, count, spread, pitch=(2200, 6500)):
    """Splinters so fine that they only glitter."""
    return full(grains(t, start + t.fading(count, spread), pitch, 9, .5, 2.2, hard=True))


# ---- Ender walker ----

def whisper(t, seconds, vowels, sounds, size=.9):
    """The same without the folds: only air that hisses through the mouth, and through the teeth in between."""
    letters = np.array([VOWELS[letter] for letter in vowels])
    places = np.linspace(0, 1, len(letters))
    air = high(t.noise(seconds), 500) * np.maximum(bend(seconds, *sounds), 0)
    said = sum(loud * even(tone(air, size * bend(seconds, *zip(places, letters[:, n])), width)) for n, (loud, width) in enumerate(((.8, 170), (1, 230), (.7, 330))))
    teeth = even(band(air, 3400, 6800)) * np.maximum(bend(seconds, *sounds), 0) ** 3
    return said + .3 * teeth


def backwards(t, seconds, pitch, way, vowels, mouth, sounds, size=1.1, wet=.31, rings=.62, hiss=1.2):
    """Speech that runs the wrong way: every word swells out of its own echo and breaks off."""
    # A precise, almost mechanical pulse under the reversed whisper.
    pitch = t.about(pitch, .04) * bend(seconds, *way)
    at = clock(seconds)
    waver = 1 + .0055 * sum(np.sin(2 * np.pi * speed * at + t.between(0, 6)) for speed in (12.7, 7.1, 4.7))
    air = folds(t, pitch, waver, .05, .8, 2400) * bend(seconds, *sounds)
    air += .075 * bend(seconds, (0, 2), (1, 3)) * band(t.noise(seconds), 450, 7000)
    ajar = .2 + .8 * bend(seconds, *mouth)
    said = resonate(air, ajar, vowels, size, 1.2) * (.45 + .55 * ajar)
    said = shape(mix(even(treble(said, 900, 7)), hiss * whisper(t, seconds, vowels, list(sounds), size)), (0, 0), (.02, 1), (.9 * seconds, .8), (seconds, 0))
    return full(echo(t, said, rings, 6, 5200, wet)[:samples(seconds + .6 * rings)][::-1])


@makes(4)
def walker_say(t):
    syllables = [(0, 1), (.2, .85), (.3, .05), (.38, 1), (.6, .9), (.68, .06), (.78, 1), (1, .4)]
    seconds, pitch, way, vowels, mouth = [
        (.85, 88, [(0, 1.15), (.3, .95), (.7, 1.1), (1, .8)], ("o", "a", "uh", "e"), [(0, .8), (.28, .1), (.45, 1), (.66, .2), (.85, .9), (1, .5)]),
        (.62, 80, [(0, .9), (.5, 1.2), (1, 1)], ("a", "l", "o"), [(0, .6), (.3, .2), (.6, 1), (1, .6)]),
        (1.1, 84, [(0, 1.2), (.25, .9), (.55, 1.12), (1, .74)], ("e", "o", "l", "a", "uh"), [(0, .9), (.25, .15), (.42, .9), (.6, .2), (.8, 1), (1, .3)]),
        (.75, 92, [(0, 1), (.4, 1.14), (.7, .92), (1, .86)], ("uh", "a", "o", "l"), [(0, .3), (.2, 1), (.5, .3), (.75, 1), (1, .4)]),
    ][t.number - 1]
    return backwards(t, seconds, pitch, way, vowels, mouth, syllables)


@makes(2)
def walker_hurt(t):
    """A cry that is torn off, and a crack in the glass."""
    seconds, pitch, vowels = ((.35, 250, ("a", "uh", "o")), (.4, 232, ("a", "e", "uh")))[t.number - 1]
    size = 1.18
    cry = voice(t, t.about(pitch, .04) * bend(seconds, (0, 1.05), (.18, 1.25), (1, .81)), .55, .09, .3, .8, .25)
    letters, places = np.array([VOWELS[letter] for letter in vowels]), np.linspace(0, 1, 3)
    tones = [size * bend(seconds, *zip(places, letters[:, n])) for n in range(3)]
    cry = even(throat(cry, (tones[0], 130, 1), (tones[1], 200, .9), (tones[2], 300, .6), (3700, 600, .2)))
    said = shape(mix(cry, .5 * whisper(t, seconds, vowels, [(0, 1), (1, .5)], size)), (0, 0), (.018, 1), (.5 * seconds, .75), (seconds, 0))
    return mix(full(echo(t, said, .4, 5, 5200, .3)), .14 * full(snaps(t, t.fading(10, .008), (1500, 4200), 2, -9, wild=2)))[:samples(.8)]


@makes(1)
def walker_death(t):
    """The voice sinks, and what was left of it falls to glittering dust."""
    said = backwards(t, .95, 118, [(0, .62), (.5, .9), (1, 1.25)], ("uh", "o", "a"), [(0, .3), (.5, .7), (1, 1)], [(0, .3), (.4, .8), (1, 1)], rings=.35, wet=.3)
    at = len(said) / RATE - .12
    return mix(said, later(.3 * dust(t, 0, 90, .2), at), later(.35 * full(snaps(t, t.fading(16, .02), (1300, 4200), 2.4, -8, wild=2)), at), later(.4 * weight(t, .03, 110), at))


@makes(1)
def walker_stare(t):
    """Somebody has looked into its eyes: a cry from far below that swells and swells until it tears off."""
    seconds = 1.7
    swell = bend(seconds, (0, 0), (.2, .16), (.6, .45), (.9, .95), (.985, 1), (1, 0))
    mouth = bend(seconds, (0, 0), (.5, .55), (1, 1))
    cries = 0
    # Three throats that do not quite agree.
    for beside, loud in ((1, 1), (1.19, .7), (1.51, .5)):
        cry = voice(t, beside * bend(seconds, (0, 150), (.4, 240), (.75, 395), (1, 430)) * (1 + .03 * t.wander(9, seconds)), .5, .1, .3, .9, .3)
        cries = cries + loud * even(throat(cry, (520 + 480 * mouth, 150, 1), (1250 + 550 * mouth, 240, 1), (2700, 330, .7), (3900, 600, .3)))
    air = even(tone(t.noise(seconds), bend(seconds, (0, 700), (1, 2900)), bend(seconds, (0, 500), (1, 1900))))
    whole = swell * (cries + .7 * air)
    return echo(t, warm(whole, .5), .8, 9, 3600, .28)[:samples(seconds + .6)]


@makes(2)
def vanish(t):
    """The air falls into the gap where somebody has just been."""
    seconds = t.about(.34, .06)
    path = bend(seconds, (0, 340), (.7, 1500), (1, 2500))
    pull = shape(even(tone(t.noise(seconds), path, .6 * path)), (0, 0), (.6 * seconds, .35), (.94 * seconds, 1), (seconds, 0))
    pop_ = mix(.8 * thump(150, .03, .002, 1.2), .5 * weight(t, .014, 210))
    ring = bowl(t, (820, 980)[t.number - 1], .11, .5)
    return mix(.24 * pull, later(pop_, .92 * seconds), later(.3 * ring, .9 * seconds), later(.2 * dust(t, 0, 26, .07), .92 * seconds))


# ---- Blaze ----

def through_iron(t, x, size=1.0):
    """Air that goes through a long iron tube and out of the slits of a mask."""
    tube = sum(loud * tone(x, freq * size, width) for freq, width, loud in ((235, 60, 1), (655, 95, .85), (1240, 150, .6), (1930, 240, .4), (3100, 500, .18)))
    return even(tube)


@makes(4)
def blaze_say(t):
    """One breath in and one out, with fire behind it."""
    seconds, turn, size = [(1.25, .42, 1), (1.0, .5, 1.07), (1.45, .38, .94), (1.1, .45, 1.02)][t.number - 1]
    in_ = bend(seconds, (0, 0), (.5 * turn, 1), (.9 * turn, .5), (turn, .05), (1, 0))
    out = bend(seconds, (0, 0), (turn, .05), (turn + .12, 1), (turn + .3, .75), (.96, .1), (1, 0))
    air = through_iron(t, t.noise(seconds), size * 1.22) * in_ * .55 + through_iron(t, t.noise(seconds), size) * out
    growl = through_iron(t, voice(t, bend(seconds, (0, 58), (turn, 52), (turn + .2, 66), (1, 47)), .4, .12, .4, .4), size) * out
    fire_ = flames(t, seconds)
    embers = full(snaps(t, np.sort(seconds * (turn + (1 - turn) * t.between(0, 1, 26))), (700, 3000), 1.4, -9, wild=3))
    return mix(air, .42 * growl, .35 * even(fire_) * (.3 + .7 * out), .5 * embers * 1.0)


@makes(2)
def blaze_hurt(t):
    clang = strike(t, **dict(METAL, contact=.0003, turns=9), size=(.62, .52)[t.number - 1])
    hiss = shape(through_iron(t, t.noise(.42), 1.2), (0, 0), (.02, 1), (.15, .5), (.42, 0))
    return mix(clang, .22 * hiss, .4 * full(snaps(t, t.fading(24, .05), (900, 3600), 1.3, -9, wild=2)), .4 * weight(t, .02, 160))


@makes(1)
def blaze_death(t):
    """The fire goes out with a long breath, and the irons fall one by one."""
    seconds = 1.5
    air = shape(through_iron(t, t.noise(seconds), bend(seconds, (0, 1.25), (1, .6))), (0, 0), (.05, 1), (.5, .5), (1.4, 0))
    path = bend(seconds, (0, 1500), (.4, 700), (1, 220))
    gust = shape(even(tone(t.noise(seconds), path, .8 * path)), (0, 0), (.04, 1), (.35, .4), (1.3, 0))
    irons = t.lay([(at, loud * strike(t, **dict(METAL, contact=.00017, turns=19), size=size)) for at, loud, size in ((.38, .6, .55), (.62, 1, .7), (.8, .5, .5), (.97, .7, .8), (1.05, .35, .6), (1.13, .22, .6))])
    return mix(.24 * air, .2 * gust, .8 * full(irons), later(.4 * weight(t, .03, 120), .62), .3 * full(snaps(t, t.fading(40, .25), (700, 2800), 1.4, -10, wild=2.5)))


@makes(2)
def fireball(t):
    """A ball of fire catches and is off."""
    seconds = .8
    blow = full(burst(t, .5, {75: (.8, .07), 150: (1, .06), 300: (.8, .045), 620: (.5, .035), 1250: (.25, .03)}, .012))
    path = bend(seconds, (0, 420), (.18, t.about(1150)), (1, 330))
    rush = shape(even(tone(t.noise(seconds), path, .9 * path)) * (1 + .4 * t.wander(24, seconds)), (0, 0), (.05, 1), (.22, .6), (seconds, 0))
    fire_ = shape(even(flames(t, seconds)), (0, 0), (.06, 1), (.3, .5), (seconds, 0))
    return mix(blow, .2 * rush, .18 * fire_, .3 * full(snaps(t, t.fading(26, .12, .03), (800, 3200), 1.3, -9, wild=2.5)))


# ---- Silverfish ----

@makes(3)
def silverfish_say(t):
    """A few dry, uneven trills as the plates rub together."""
    seconds = t.about(.42, .15)
    rate = t.about(46, .1) * bend(seconds, (0, .8), (.4, 1.2), (1, .75))
    turns = np.cumsum(rate) / RATE
    beats = np.searchsorted(turns, np.arange(1, int(turns[-1]))) / RATE
    loud = np.interp(beats / seconds, (0, .15, .6, 1), (.3, 1, .8, .1)) * t.between(.4, 1, len(beats))
    plates = t.lay([(at + t.spread(.007), amount * strike(t, (1500 * size, 8000, 1.7, .3), contact=.0002)) for at, amount, size in zip(beats, loud, t.octaves(.7, 1.4, len(beats)))])
    scratch = rustle(t, beats, (2100, 5900), .011, .65)
    pitch = t.about(2650) * bend(seconds, (0, .65), (.32, 1), (.66, .77), (1, .58))
    rasp = even(tone(t.noise(seconds), pitch, .16 * pitch)) * (.55 + .45 * np.sin(2 * np.pi * turns))
    out = mix(.57 * full(plates), .47 * full(scratch), .18 * rasp)
    gap = t.between(.32, .57) * seconds
    return shape(out, (0, .22), (.06, .92), (gap, .03), (gap + .065, 1), (seconds, 0))


@makes(1)
def silverfish_death(t):
    return mix(full(chitter(t, np.sort(np.concatenate([[0, .01], t.fading(26, .08)])), (1800, 5200), 2.2)), .6 * full(snaps(t, t.fading(9, .01), (1300, 3600), 1.8, -9, wild=1.6)), .3 * weight(t, .012, 240))


@makes(3)
def silverfish_step(t):
    return mix(chitter(t, np.sort(t.between(0, .11, 14)), (1800, 5600), 1.6), .5 * full(rustle(t, np.sort(t.between(0, .11, 26)), (1800, 5200), .007)))


# ---- Eyes, frames and the way into the End ----

@makes(1)
def eye_throw(t):
    """It leaves the hand by itself, and chimes as it rises."""
    chimes = 0
    for number, freq in enumerate((784, 1175, 1568)):
        chimes = mix(np.zeros(1) + chimes, later((1, .8, .6)[number] * bowl(t, freq, .26, .7, .002), .02 + .07 * number))
    return mix(.22 * whoosh(t, .3, 1500), .8 * full(chimes), .2 * dust(t, .05, 60, .18, (3000, 8000)))


@makes(1)
def eye_break(t):
    """It bursts high up in the air, and the pieces rain down."""
    crash = full(snaps(t, np.sort(np.append(t.fading(46, .02), t.between(0, .03, 14))), (1100, 5200), 2.6, -5, wild=1.4))
    shards = t.lay([(at, loud * strike(t, **dict(GLASS, turns=34, share=.6), size=size)) for at, loud, size in zip(t.fading(34, .13, .01), t.between(.08, .8, 34) ** 1.6, t.octaves(.3, .95, 34))])
    return mix(crash, .75 * full(shards), .4 * dust(t, .05, 110, .2, (3200, 9000)), .25 * weight(t, .012, 260))


def grind(t, seconds, count, lowest=(420, 2600), dull=-9.0):
    """Stone is pushed over stone. Tones would sound wet here, so there is nothing but dry noise."""
    path = seconds * np.sort(t.chance.beta(1.5, 1.5, count))
    drag = even(band(t.noise(seconds), lowest[0], 2.2 * lowest[0])) * np.clip(.7 + .6 * t.wander(34, seconds), .05, None)
    return mix(full(snaps(t, path, lowest, 1.2, dull, .5, 2.2)), .1 * shape(drag, (0, 0), (.15 * seconds, 1), (.85 * seconds, .8), (seconds, 0)))


@makes(2)
def frame_fill(t):
    """Glass goes into its bed of stone, and locks with a clack."""
    clack = mix(strike(t, **STONE, size=1.1), .55 * strike(t, **dict(METAL, contact=.0003, turns=6), size=.5), .3 * full(snaps(t, t.fading(8, .004), (900, 3600), 1.6, -8, wild=1.5)))
    slide = grind(t, t.about(.2, .1), 80, (700, 3200))
    at = .19
    return mix(.5 * slide, later(clack, at), later(.45 * weight(t, .018, 140), at), later(.12 * bowl(t, (523, 587)[t.number - 1], .3, .9, .003), at + .01))


@makes(1)
def end_portal_open(t):
    """All twelve answer one after another, the floor gives a heavy blow, and wind rises out of the deep."""
    seconds = 3.0
    chords = 0
    for number, freq in enumerate((98, 147, 196, 294, 392, 588)):
        chords = mix(np.zeros(1) + chords, later((.95 ** number) * bowl(t, freq, .95 / (1 + .15 * number), 2.4, .05), .06 * number))
    boom = full(burst(t, 1.8, {42: (.9, .4), 84: (1, .3), 168: (.7, .17), 336: (.35, .09), 670: (.16, .05)}, .01))
    path = bend(seconds, (0, 160), (.35, 620), (.7, 420), (1, 240))
    wind = shape(even(tone(t.noise(seconds), path, .5 * path)) * (1 + .3 * t.wander(3, seconds)), (0, 0), (.9, 1), (1.7, .7), (seconds, 0))
    stones = full(grains(t, .3 + t.fading(60, .3), (240, 1500), 1.6, .8, 2.5))
    return echo(t, mix(.55 * full(chords), later(boom, .34), .16 * wind, .3 * stones), 2.2, 16, 2000, .4)[:samples(3.6)]


# ---- Ender chest ----

@makes(1)
def vault_open(t):
    """A heavy lid of stone goes up, and something hums below it."""
    return mix(grind(t, .46, 150), .3 * weight(t, .02, 150), later(.24 * bowl(t, 220, .34, .9, .08), .16), later(.12 * bowl(t, 330, .28, .8, .08), .22))


@makes(1)
def vault_close(t):
    return mix(.6 * grind(t, .18, 60), later(mix(strike(t, **STONE, size=1.5), .5 * full(snaps(t, t.fading(12, .006), (500, 2600), 1.6, -10, wild=1.6))), .15), later(.8 * weight(t, .03, 105), .15))
