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
    gulp = bubbles(t, t.fading(85, .082, .025), (1.7, 7.6), .16, .5)
    gasp = wash(t, .46, [(0, 370), (.4, 760), (1, 240)], [(0, .1), (.12, 1), (.33, .4), (.48, .7), (1, 0)], .55)
    return low(mix(.8 * flesh(t, .8, .024, 145, .3, .1), .82 * full(gulp), .112 * gasp), 1700)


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
    """Two gulps: the throat closes on the water, and the hollow behind it opens again."""
    out = []
    for at, up in ((0, 1), (t.between(.18, .22), t.between(.8, .93))):
        length = t.about(.16, .14)
        path = up * bend(length, (0, 520), (.28, 295), (.67, 390), (1, 630))
        gulp = even(tone(t.noise(length), path, .38 * path) + .55 * tone(t.noise(length), 2.2 * path, .53 * path))
        air = bubbles(t, t.fading(26, .034), (1.4, 6), .12, .5, 1.6)
        out += [(at, .5 * weight(t, .012, 200)), (at + .006, .115 * shape(gulp, (0, 0), (.3 * length, 1), (.6 * length, .48), (length, 0))),
                (at + .024, .6 * full(air)), (at + .09, .28 * weight(t, .013, 285))]
    return low(t.lay(out), 3000)


@makes(1)
def burp(t):
    """Small and polite."""
    seconds = .29
    folds = voice(t, 99 * bend(seconds, (0, 1.15), (.35, 1.1), (1, 1)), .58, .25, .45, .65, .1)
    open_ = bend(seconds, (0, .8), (.4, 1.15), (1, .8))
    return low(shape(throat(folds, (413 * open_, 150, 1), (1290 * open_, 215, .45), (2300, 300, .02)), (0, 0), (.03, 1), (.6 * seconds, .75), (seconds, 0)), 3200)


def wash(t, seconds, pitch, loud, width=.9):
    """Water that is pushed aside: a rush of many small swirls, never quite even."""
    freq = bend(seconds, *pitch)
    swirl = np.clip(1 + .4 * t.wander(32, seconds) + .3 * t.wander(11, seconds), 0, None)
    return even(tone(t.noise(seconds), freq, width * freq) * swirl) * bend(seconds, *loud)


@makes(4)
def swim(t):
    """One stroke: the arm pushes, the water curls in behind it, and a little drips off."""
    seconds = t.between(.5, .68)
    rush = wash(t, seconds, [(0, 700), (.4, t.about(1500, .15)), (1, 600)], [(0, 0), (.3, 1), (.6, .5), (1, 0)])
    curl = bubbles(t, np.sort(seconds * t.chance.beta(2, 2.4, 96)), (1.2, 5.8), .09, .45, 1.4)
    drops = bubbles(t, np.sort(seconds * t.chance.beta(2.6, 1.8, 120)), (.7, 2.1), .35, .4, 2.2)
    laps = snaps(t, np.sort(seconds * t.chance.beta(1.8, 2.6, 9)), (700, 3000), 1.6, -11, wild=1.6)
    return mix(.156 * rush, .6 * full(curl), .29 * full(drops), .57 * full(laps), .28 * weight(t, .04, 130))


@makes(2)
def splash(t):
    return plunge(t, .55, 1, .45, 150)


@makes(1)
def splash_big(t):
    return plunge(t, 1.1, 1.8, .9, 100)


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


def plunge(t, seconds, size, heavy, freq):
    """Something falls into water: a few slaps, the hollow behind it closes with a gulp, and what flew up comes down
    again as drops."""
    def soon(start, spread, count):
        times = start + t.chance.gamma(1.9, spread * size, int(count * size))
        return np.sort(times[times < .92 * seconds])
    slaps = snaps(t, t.fading(12, .026), (900 / size, 4400 / size), 1.6, -9, wild=1.6)
    rush = wash(t, seconds, [(0, 2900 / size), (.25, 1350 / size), (1, 640 / size ** .5)], [(0, 0), (.05, 1), (.3, .5), (.6, .18), (1, 0)])
    hollow = bubbles(t, soon(.016, .048, 125), (1.1, 5.2 * size ** .5), .1, .4, 1.55)
    drops = bubbles(t, soon(.07, .09, 260), (.65, 2.3), .32, .4, 2.2)
    spray = rustle(t, soon(.1, .08, 90), (600, 4700), .014, 1.2)
    return mix(full(slaps), .175 * rush, .65 * full(hollow), .32 * full(drops), .24 * full(spray), heavy * weight(t, .03 * size, freq))
