"""Things in the hand: tools, armour, buckets, chests, paper."""
from bench import *  # noqa: F403
from materials import COPPER, METAL, WOOD, chime
from player import wash, whoosh


@makes(2)
def pop(t):
    """Something is picked up: a tiny round bubble. Heard all the time, so it has no edge at all."""
    seconds, start, end = .075, *((455, 910), (520, 860))[t.number - 1]
    turns = np.cumsum(bend(seconds, (0, start), (.45, .72 * end), (1, 1.12 * end))) / RATE
    ring = np.sin(2 * np.pi * turns) + .1 * np.sin(4 * np.pi * turns)
    return mix(shape(ring, (0, 0), (.006, 1), (.022, .62), (.045, .22), (seconds, 0)), .07 * crowd(t, 900, 4000, 1.5, .5))


@makes(1)
def tool_break(t):
    snap = grains(t, t.fading(26, .006), (700, 3600), 3)
    bits = grains(t, t.fading(16, .07, .03), (900, 3200), 8, wild=1)
    return mix(full(snap), .6 * strike(t, **WOOD), .35 * full(bits), .3 * thump(130, .02))


@makes(1)
def click(t):
    return strike(t, (820, 5000, 2, .5), [(905, 1), (1430, .7), (2280, .25)], 5, .8, .0007)


# ---- Armour put on ----

def cloth(t, seconds, count=22, pitch=(500, 2400)):
    return full(rustle(t, np.sort(seconds * t.between(0, .85, count)), pitch, .022))


def plates(t, times, stuff, size=1.0):
    return full(t.lay([(at, t.between(.35, 1) * strike(t, **stuff, size=size * t.between(.8, 1.2))) for at in times]))


@makes(2)
def wear_cloth(t):
    return mix(cloth(t, .38), .3 * full(burst(t, .3, {150: (1, .05), 320: (.8, .05)}, .03)))


@makes(2)
def wear_iron(t):
    return mix(plates(t, [0, t.between(.09, .14), t.between(.2, .28)], METAL, .7), .4 * cloth(t, .38))


@makes(2)
def wear_gold(t):
    return mix(plates(t, [0, t.between(.1, .15), t.between(.22, .3)], METAL, .85), .4 * cloth(t, .4))


@makes(2)
def wear_diamond(t):
    notes = t.lay([(at, t.between(.4, 1) * chime(t, t.octaves(900, 1500), .05)) for at in (0, t.between(.07, .12), t.between(.17, .25))])
    return mix(full(notes), .4 * cloth(t, .38))


# ---- Weapons ----

@makes(2)
def bow(t):
    string = struck([(t.about(128), .05, 1), (258, .035, .7), (390, .022, .5), (655, .014, .35), (930, .01, .2)], .003)
    return mix(full(string), .3 * whoosh(t, .24, 1300), .25 * strike(t, **WOOD, size=.6))


@makes(3)
def arrow_hit(t):
    """The head bites into the wood, and the shaft trembles."""
    shaft = body([(t.about(150), .05, 1), (t.about(410), .03, .4)]) * (1 + .5 * np.sin(2 * np.pi * 31 * clock(.35)))
    return mix(strike(t, **WOOD), .3 * full(shaft), .2 * full(grains(t, t.fading(9, .006), (900, 2800), 2)), .4 * thump(t.about(120), .02))


@makes(3)
def shield(t):
    return mix(strike(t, **WOOD), .28 * strike(t, **METAL), .5 * thump(t.about(100), .028))


@makes(2)
def throw(t):
    return whoosh(t, t.about(.22, .1), t.about(760))


# ---- Buckets ----

BUCKET = [(385, .05, 1), (720, .04, .7), (1210, .03, .4), (1900, .015, .15)]


def pail(t):
    return full(struck(loosely(t, BUCKET), .003))


@makes(2)
def bucket_fill(t):
    """Water runs in, and the hollow above it gets smaller and higher."""
    seconds = .6
    rush = wash(t, seconds, [(0, 420), (1, t.about(980))], [(0, 0), (.15, 1), (.7, .7), (1, 0)], .8)
    return mix(.3 * rush, .7 * full(bubbles(t, np.sort(seconds * t.between(.05, .9, 60)), (1.8, 7), .5)), .16 * pail(t))


@makes(2)
def bucket_empty(t):
    seconds = .62
    rush = wash(t, seconds, [(0, 1000), (.4, 750), (1, 420)], [(0, 0), (.12, 1), (.5, .6), (1, 0)], 1.2)
    return mix(.32 * rush, .7 * full(bubbles(t, t.fading(60, .16, .03), (1.8, 9), .5)), .12 * pail(t))


def slush(t, seconds, pitch):
    """Molten rock moves: thick and slow, in lumps."""
    return mix(.3 * wash(t, seconds, pitch, [(0, 0), (.3, 1), (.65, .7), (1, 0)], .9), full(bubbles(t, np.sort(seconds * t.between(.05, .75, 9)), (9, 24), .8, .5)),
               .12 * full(grains(t, np.sort(seconds * t.between(0, .9, 26)), (600, 2200), 1.4)))


@makes(2)
def bucket_fill_lava(t):
    return mix(slush(t, .75, [(0, 170), (1, 330)]), .14 * pail(t))


@makes(2)
def bucket_empty_lava(t):
    return mix(slush(t, .78, [(0, 330), (1, 160)]), later(.5 * thump(88, .05, .01), .12))


@makes(2)
def milk(t):
    """Two thin jets against the wall of a pail."""
    out = []
    for at in (0, t.between(.24, .29)):
        jet = shape(even(band(t.noise(.2), 900, 3800)), (0, 0), (.03, 1), (.12, .6), (.19, 0))
        out += [(at, .22 * mix(jet, .5 * even(through(jet, BUCKET)[:len(jet)]))), (at + .03, .3 * full(bubbles(t, np.sort(t.between(0, .15, 12)), (1.6, 4), .4)))]
    return t.lay(out)


@makes(2)
def shears(t):
    """Two blades slide along each other and meet."""
    out = []
    for at in (0, t.between(.15, .18)):
        slide = shape(even(band(t.noise(.09), 1800, 5200)), (0, 0), (.05, 1), (.075, .8), (.088, 0))
        out += [(at, .15 * slide), (at + .07, .6 * full(struck([(1350, .012, 1), (2150, .009, .7), (3300, .005, .3)], .0012)))]
    return t.lay(out)


@makes(1)
def dye(t):
    return mix(full(burst(t, .14, {190: (1, .016), 430: (.8, .013), 950: (.35, .009)}, .003)), .4 * full(bubbles(t, t.fading(5, .02, .004), (2.4, 5), .6)))


# ---- Chests, paper, berries ----

@makes(1)
def chest_open(t):
    """The hinge sticks and slips, and the wood of the lid rings along."""
    seconds = .46
    creak = through(slips(t, bend(seconds, (0, 58), (.4, 105), (.75, 88), (1, 130)), .22), [(330, .012, 1), (560, .01, .9), (910, .007, .6), (1480, .004, .3)])[:samples(seconds)]
    return mix(shape(full(creak), (0, .2), (.12, .7), (.33, 1), (seconds, 0)), .35 * strike(t, **WOOD))


@makes(2)
def chest_close(t):
    return mix(strike(t, **WOOD), .6 * thump(t.about(92), .035), later(.3 * strike(t, **WOOD, size=.8), t.between(.05, .07)),
               .12 * strike(t, **COPPER)[:samples(.12)])


@makes(3)
def page(t):
    seconds = t.about(.32, .15)
    sheet = tone(t.noise(seconds), bend(seconds, (0, 1300), (.5, 2600), (1, 1500)), 2200) * (1 + .8 * t.wander(70, seconds))
    return mix(.2 * shape(even(sheet), (0, 0), (.4 * seconds, 1), (.6 * seconds, .5), (.8 * seconds, .6), (seconds, 0)), .3 * full(grains(t, np.sort(seconds * t.between(.2, .9, 26)), (1200, 4200), 1.4)))


@makes(2)
def berries(t):
    pluck = lambda: mix(full(squeak(t)), .5 * full(grains(t, t.fading(4, .004), (800, 2200), 2, wild=.7)))
    return mix(pluck(), later(.7 * pluck(), t.between(.09, .13)), .3 * full(rustle(t, t.fading(18, .07), (1200, 4200), .013)))


def squeak(t):
    return body([(t.about(520, .1), .010, 1), (t.about(930, .1), .007, .5)])
