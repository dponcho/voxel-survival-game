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
    """Water where there should be air: it surges back and forth in the throat."""
    seconds = .55
    surge = flow(t, seconds, [(0, 620), (.3, 370), (.6, 950), (1, 430)], [(0, 0), (.1, 1), (.34, .3), (.58, .85), (1, 0)], 1.0, .5)
    return low(mix(.75 * flesh(t, .8, .026, 140, .35, .1), .24 * surge, .18 * froth(t, seconds, 1.3, 1.8, 200, (2, 6))), 2600)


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

def mouthful(t, size):
    """Something crisp gives way between the teeth, in so many small places that they flow together. Nothing in it is
    hard or sharp. A larger `size` is lower."""
    seconds = .34
    pitch = 1110 / size * bend(seconds, (0, 1.1), (.4, 1), (1, .7))
    lively = np.exp(1.2 * (1.3 * t.wander(38, seconds) + .8 * t.wander(91, seconds)))
    crush = even(tone(t.noise(seconds), pitch, .85 * pitch)) * lively * bend(seconds, (0, 0), (.05, 1), (.35, .35), (.57, 0), (1, 0))
    bits = rustle(t, np.sort(seconds * (.02 + .485 * t.chance.beta(1.5, 2.6, 34))), (567 / size, 5700 / size), .0046, 1.1, .54)
    return mix(1.53 * even(touch(crush, .003)), .43 * even(bits))


@makes(3)
def eat(t):
    """A bite, crushed once more right after it, with lips and cheeks around it that make it round."""
    food = mix(mouthful(t, 1), later(.7 * mouthful(t, 1.18), .118))
    size, lips = t.about(1, .08), bend(len(food) / RATE, (0, 1), (.6, .89), (1, 1))
    held = throat(food, (553 * size * lips, 345, 1), (1726 * size * lips, 414, .7), (2800 * size, 1200, .3))
    return low(mix(even(held), .65 * even(food), 1.5 * weight(t, .016, 190), later(weight(t, .017, 165), .118)), 4500)


@makes(2)
def drink(t):
    """Two swallows: the throat closes behind the water, and opens again when it is down."""
    out = []
    for at, up in ((0, 1), (t.about(.35, .08), 1.06)):
        length = t.about(.105, .08)
        path = up * bend(length, (0, 800), (.3, 500), (.6, 660), (1, 815))
        gulp = tone(t.noise(length), path, .24 * path) + 1.1 * tone(t.noise(length), 2.3 * path, .31 * path)
        out += [(at, .3 * weight(t, .014, 175)), (at + .005, .3 * even(gulp) * bend(length, (0, 0), (.18, 1), (.42, .11), (.7, .5), (1, 0))), (at + .058, .26 * weight(t, .011, 260)),
                (at + .03, .07 * flow(t, .7 * length, [(0, 900), (1, 1500)], [(0, 0), (.4, 1), (1, 0)], .8, .16)), (at + .03, .035 * froth(t, .7 * length, count=90, sizes=(1.2, 4)))]
    return low(t.lay(out), 1300)


@makes(1)
def burp(t):
    """Small and polite."""
    seconds = .29
    folds = voice(t, 99 * bend(seconds, (0, 1.15), (.35, 1.1), (1, 1)), .58, .25, .45, .65, .1)
    open_ = bend(seconds, (0, .8), (.4, 1.15), (1, .8))
    return low(shape(throat(folds, (413 * open_, 150, 1), (1290 * open_, 215, .45), (2300, 300, .02)), (0, 0), (.03, 1), (.6 * seconds, .75), (seconds, 0)), 3200)


def plunge(t, seconds, size, heavy):
    """Something falls into water: it slaps the surface, a wall of water goes up around it, and then everything sloshes
    back into the hollow behind it, while what flew up comes down again as spray."""
    slap = burst(t, .4 * size, {240 / size: (1.3, .024 * size), 480 / size: (1, .018 * size), 960 / size: (.9, .016), 1920 / size: (.6, .014), 3840 / size: (.4, .012)}, .007)
    wall = flow(t, seconds, [(0, 1000 / size), (.11, 1250 / size), (.6, 500 / size), (1, 320 / size)], [(0, 0), (.1, 1), (.27, .85), (.56, .28), (1, 0)], 1.6, .45)
    slosh = flow(t, seconds, [(0, 700 / size), (.4, 1200 / size), (1, 700 / size)], [(0, 0), (.22, .1), (.4, 1), (.7, .4), (1, 0)], 1.1, .45)
    return mix(.3 * full(slap), .19 * wall, .33 * slosh, .4 * froth(t, seconds), .42 * spatter(t, seconds), heavy * weight(t, .03 * size, 150 / size))


@makes(4)
def swim(t):
    """One stroke: the arm pushes the water aside, and it closes again behind it."""
    seconds = t.about(.78, .12)
    push = flow(t, seconds, [(0, 580), (.2, t.about(1300, .1)), (1, 520)], [(0, 0), (.2, 1), (.46, .66), (1, 0)], 1.45, .25)
    close = flow(t, seconds, [(0, 700), (.76, 1300), (1, 700)], [(0, 0), (.4, .1), (.76, 1), (1, 0)], 1.0, .25)
    return mix(.24 * push, .12 * close, .25 * froth(t, seconds, 2, 2.4), .18 * spatter(t, seconds, 2.4, 2))


@makes(2)
def splash(t):
    return plunge(t, .95, 1, .15)


@makes(1)
def splash_big(t):
    return plunge(t, 1.6, 1.5, .35)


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

