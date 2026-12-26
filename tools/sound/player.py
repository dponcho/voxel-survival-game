"""The player: a body, breath, cloth and what it does. No voice that has a sex or an age."""
from bench import *  # noqa: F403
from materials import GLASS, tumble


# ---- Getting hurt ----

def flesh(t, heavy=0.8, fall=0.030, freq=135, firm=0.55, snap=0.35):
    """A dull hit on a body. Nothing in it rings or glides: a short `snap` of the skin, the `firm` body behind it, and
    its weight."""
    skin = snaps(t, t.fading(18, .006), (380, 1700), 1.2, -8, wild=1.5)
    return mix(heavy * weight(t, fall, freq), firm * touch(crowd(t, 420, 5000, 1.7, .5), .0008), snap * full(skin))


@makes(3)
def hurt(t):
    return mix(flesh(t, .85, .032, 135, .45, .33), .1 * full(rustle(t, t.fading(12, .04, .008), (700, 2400), .013, 1.0)))


@makes(2)
def hurt_fire(t):
    """Skin and cloth are singed."""
    seconds = .4
    hiss = even(band(t.noise(seconds), 1300, 5200)) * (1 + .5 * t.wander(70, seconds)) * curve(samples(seconds), (0, .3), (.02, 1), (.12, .5), (.38, 0))
    spit = snaps(t, tumble(t, 34, .26), (900, 3200), 1.2, -9, wild=2.5)
    return mix(flesh(t, .6, .02, 155, .4, .3), .11 * hiss, .6 * full(spit))


@makes(2)
def hurt_water(t):
    """Water where there should be air."""
    gulp = bubbles(t, np.sort(t.between(.01, .36, 30)), (2.6, 9), .5)
    return low(mix(.5 * flesh(t, .8, .024, 145, .3, .1), full(gulp), .5 * full(tone(gulp, 520, 200))), 2000)


@makes(2)
def hurt_cold(t):
    """Frost breaks in small brittle cracks."""
    times = np.append(0, t.fading(13, .09, .01))
    ice = t.lay([(at, loud * strike(t, **dict(GLASS, turns=12, contact=.0002), size=size)) for at, loud, size in zip(times, t.between(.15, 1, 14) ** 1.5, t.octaves(.5, 1.5, 14))])
    return mix(.8 * flesh(t, .7, .022, 150, .5, .2), .75 * full(low(ice, 5200)), .4 * full(snaps(t, t.fading(26, .07), (800, 2600), 1.6, -10, wild=2.5)))


@makes(2)
def hurt_thorn(t):
    prick = strike(t, (1300, 7000, 1.6, .3), contact=.0002)
    brush = rustle(t, tumble(t, 26, .13, 3), (950, 4000), .011, 1.0, 2)
    return mix(.6 * prick, .8 * flesh(t, .55, .016, 185, .5, .4), .5 * full(brush), .35 * full(snaps(t, tumble(t, 16, .12, 3), (700, 2400), 1.1, -11, wild=2.5)))


@makes(1)
def fall_small(t):
    """Both feet land, and the knees take it."""
    return mix(flesh(t, 1, .032, 120, .6, .3), later(.35 * flesh(t, .8, .022, 150, .4, .15), .055), .14 * full(rustle(t, t.fading(16, .05, .01), (700, 2500), .015, 1.0)))


@makes(1)
def fall_big(t):
    crack = snaps(t, t.fading(12, .004, .003), (620, 2300), 3, -8, wild=1.2)
    return mix(flesh(t, 1.1, .05, 90, .8, .5), .6 * full(crack), later(.45 * flesh(t, 1, .035, 115, .4, .15), .1), .14 * full(rustle(t, t.fading(20, .07, .02), (650, 2500), .018, 1.0)))


@makes(1)
def death(t):
    """A body sinks down: the knees, then the trunk, and the last air."""
    seconds = .85
    vowel = bend(seconds, (0, 640), (1, 330))
    air = throat(t.noise(seconds), (vowel, 190, 1), (2.1 * vowel, 260, .5), (2500, 500, .1))
    return mix(.8 * flesh(t, .9, .03, 125, .5, .25), later(flesh(t, 1.1, .05, 88, .5, .2), .3), .12 * shape(even(air), (0, 0), (.08, 1), (.4, .55), (.84, 0)),
               .13 * full(rustle(t, np.sort(np.concatenate([t.fading(12, .05), .29 + t.fading(16, .08)])), (650, 2400), .02, 1.0)))


# ---- Eating, drinking, water ----

@makes(3)
def eat(t):
    """Teeth go through something crisp: it breaks in many small cracks, and is crushed once more behind closed lips."""
    gap = t.between(.095, .12)
    bite = snaps(t, t.chance.gamma(1.6, .014, 34), (520, 2600), 1.4, -9, wild=2.6)
    fine = grains(t, t.chance.gamma(1.6, .015, 110), (900, 4600), 1.0, .8, 3, hard=True)
    chew = low(snaps(t, t.chance.gamma(1.8, .011, 40), (420, 1700), 1.4, -9, wild=2.4), 1700)
    crisp = mix(full(bite), .5 * full(fine), later(.7 * full(chew), gap))
    return mix(crisp, .5 * full(tone(crisp, t.about(880), 520)), .4 * weight(t, .013, 200), later(.35 * weight(t, .014, 175), gap))


@makes(2)
def drink(t):
    """Two gulps: the throat shuts, and the air behind the water rises in tone."""
    out = []
    for at in (0, t.between(.2, .24)):
        length = t.about(.13, .1)
        freq = bend(length, (0, t.about(240)), (.55, 300), (1, t.about(620)))
        gulp = np.sin(2 * np.pi * np.cumsum(freq) / RATE) + .35 * even(tone(t.noise(length), freq * 2.1, 200))
        out += [(at, shape(full(gulp), (0, 0), (.02, .7), (.7 * length, 1), (length, 0))), (at + .02, .3 * full(bubbles(t, np.sort(t.between(0, .1, 6)), (3, 6), .7)))]
    return low(t.lay(out), 2600)


@makes(1)
def burp(t):
    seconds = .34
    folds = voice(t, bend(seconds, (0, 92), (.4, 118), (1, 84)), .5, .08, .35, .1)
    out = throat(folds, (bend(seconds, (0, 420), (.4, 560), (1, 380)), 110, 1), (1050, 160, .5), (2300, 300, .1))
    return low(shape(out, (0, 0), (.03, 1), (.2, .7), (seconds, 0)), 2800)


def wash(t, seconds, pitch, loud, width=1.1):
    """Water that is pushed aside: a rush of many small swirls."""
    freq = bend(seconds, *pitch)
    return shape(even(tone(t.noise(seconds), freq, width * freq) * (1 + .5 * t.wander(35, seconds))), *((share * seconds, value) for share, value in loud))


@makes(4)
def swim(t):
    seconds = t.between(.48, .66)
    rush = wash(t, seconds, [(0, 420), (.4, t.about(950, .15)), (1, 380)], [(0, 0), (.35, 1), (.65, .5), (1, 0)])
    return mix(.24 * rush, .5 * full(bubbles(t, np.sort(seconds * t.between(.1, .8, 22)), (2.2, 8), .6)))


@makes(2)
def splash(t):
    drops = bubbles(t, t.fading(50, .13, .015), (1.6, 7), .6)
    rush = wash(t, .5, [(0, 1500), (.3, 900), (1, 600)], [(0, 0), (.03, 1), (.3, .45), (1, 0)], 1.5)
    return mix(.3 * rush, .8 * full(drops), .5 * thump(t.about(130), .03, .004))


@makes(1)
def splash_big(t):
    drops = bubbles(t, t.fading(110, .22, .02), (1.8, 13), .6)
    rush = wash(t, 1.0, [(0, 1200), (.2, 700), (1, 450)], [(0, 0), (.025, 1), (.3, .5), (1, 0)], 1.5)
    return mix(.34 * rush, .8 * full(drops), .8 * thump(78, .06, .005))


# ---- Fighting ----

def whoosh(t, seconds, pitch, width=.4, root=.38, sharp=2.0):
    """A stick goes through the air. Each part of it hums at a tone set by its speed, its tip the highest and by far
    the loudest, and all of them only while it is fast."""
    at = np.arange(samples(seconds)) / samples(seconds)
    speed, out = np.maximum(np.sin(np.pi * at ** 1.15), .03), 0
    for part in np.linspace(root, 1, 5):
        freq = np.maximum(pitch * part * speed, 70)
        out = out + part ** 3 * even(tone(t.noise(seconds), freq, width * freq))
    return even(low(out, 5500)) * speed ** sharp


@makes(3)
def swing(t):
    return whoosh(t, t.about(.22, .1), t.about(1050, .08))


@makes(3)
def blow(t):
    return flesh(t, .75, .028, 140, .8, .8)


@makes(3)
def blow_weak(t):
    return flesh(t, .6, .014, 190, .6, .3)


@makes(2)
def blow_crit(t):
    """Something in it gives way."""
    crunch = snaps(t, .006 + t.chance.gamma(1.6, .014, 34), (480, 2300), 1.8, -9, wild=2.4)
    return mix(flesh(t, .85, .032, 125, .8, .8), .75 * full(crunch), .3 * full(grains(t, .008 + t.chance.gamma(1.6, .016, 70), (900, 4200), 1.2, .8, 3, hard=True)))


@makes(2)
def blow_sprint(t):
    return mix(flesh(t, 1, .045, 100, .6, .5), .5 * weight(t, .03, 170), .1 * whoosh(t, .3, 480, 1.0, .5, 1.5))


@makes(2)
def blow_sweep(t):
    """A wide stroke, and the edge of the blade sings a little."""
    edge = body([(t.about(freq, .02), .055 * (1480 / freq), loud) for freq, loud in ((1480, 1), (1497, .7), (2260, .5), (3180, .2))])
    return mix(whoosh(t, .4, t.about(1250), .7, .3, 1.6), later(.12 * full(shape(edge, (0, 0), (.02, 1))), .13), .35 * flesh(t, .5, .02, 160, .6, .4))
