"""Things in the hand: tools, armour, buckets, chests, paper."""
from bench import *  # noqa: F403
from materials import GLASS, METAL, WOOD, lumps, tumble
from player import plunge, wash, whoosh
from surroundings import blup


@makes(2)
def pop(t):
    """Something is picked up: a tiny round bubble. Heard all the time, so it has no edge at all."""
    seconds, start, end = .075, *((455, 910), (520, 860))[t.number - 1]
    turns = np.cumsum(bend(seconds, (0, start), (.45, .72 * end), (1, 1.12 * end))) / RATE
    ring = np.sin(2 * np.pi * turns) + .1 * np.sin(4 * np.pi * turns)
    return mix(shape(ring, (0, 0), (.006, 1), (.022, .62), (.045, .22), (seconds, 0)), .07 * crowd(t, 900, 4000, 1.5, .5))


@makes(1)
def tool_break(t):
    """The handle snaps, and what was fixed to it comes loose."""
    snap = snaps(t, t.fading(22, .005), (650, 2600), 3, -8, wild=1.8)
    bits = lumps(t, 9, .07, (650, 1900), 4, .05)
    return mix(.9 * strike(t, **WOOD, size=.72), full(snap), .55 * bits, later(.2 * strike(t, **METAL, size=.5), .06), .4 * weight(t, .018, 165))


@makes(1)
def click(t):
    return strike(t, (820, 5000, 2, .5), [(905, 1), (1430, .7), (2280, .25)], 5, .8, .0007)


# ---- Armour put on ----

def cloth(t, seconds, count=30, pitch=(320, 1900)):
    """Cloth and leather are pulled over a body, in two moves."""
    half = count // 2
    times = seconds * np.sort(np.concatenate([.45 * t.chance.beta(1.6, 1.9, half), .45 + .5 * t.chance.beta(1.6, 1.9, count - half)]))
    return full(low(rustle(t, times, pitch, .024, 1.0, 1.2), 3600))


def plates(t, times, stuff, size=1.0):
    return full(t.lay([(at, loud * strike(t, **stuff, size=size * t.between(.8, 1.2))) for at, loud in zip(times, (1, *t.between(.35, .8, len(times) - 1)))]))


@makes(2)
def wear_cloth(t):
    return mix(cloth(t, .4, 34), .35 * full(shape(burst(t, .4, {130: (1, .3), 270: (.8, .3)}, .03), (0, 0), (.08, 1), (.18, .3), (.27, .8), (.4, 0))))


@makes(2)
def wear_iron(t):
    dull = dict(METAL, contact=.0004)
    return mix(plates(t, [0, t.between(.09, .13), t.between(.17, .21), t.between(.27, .31)], dull, .62), .4 * cloth(t, .38), .3 * weight(t, .018, 170))


@makes(2)
def wear_gold(t):
    """Softer and heavier than iron: it hardly rings."""
    soft = dict(METAL, contact=.0011, turns=8, share=.8)
    return mix(plates(t, [0, t.between(.1, .15), t.between(.24, .3)], soft, .78), .4 * cloth(t, .4), .45 * weight(t, .022, 145))


@makes(2)
def wear_diamond(t):
    hard = dict(GLASS, turns=38, contact=.00018)
    return mix(plates(t, [0, t.between(.06, .1), t.between(.16, .2), t.between(.25, .31)], hard, .72), .4 * cloth(t, .38), .2 * weight(t, .016, 180))


# ---- Weapons ----

@makes(2)
def bow(t):
    """The string leaps forward and stops dead, and the arrow is gone."""
    base = t.about(104)
    string = body([(base * n * (1 + .004 * n * n), .034 / n ** .5, t.pick((-1, 1)) * t.between(.5, 1) / n ** .7) for n in range(1, 13)])
    slap = strike(t, (620, 6000, 2, .5), contact=.0004)
    rush = whoosh(t, .2, t.about(1750), .5, .5, 1.5)
    return mix(.6 * full(string), .8 * slap, .4 * strike(t, **WOOD, size=.7), .17 * rush, .2 * weight(t, .016, 170))


@makes(3)
def arrow_hit(t):
    """The head bites into the wood, and the shaft trembles."""
    beat = 1 + .7 * np.sin(2 * np.pi * t.about(38) * clock(.3))
    shaft = full(crowd(t, 260, 2400, 9, .7, 24))
    shaft = shaft[:len(beat)] * beat[:len(shaft)] * np.exp(-np.arange(min(len(shaft), len(beat))) / RATE / .06)
    bite = snaps(t, t.fading(10, .003), (900, 3200), 1.6, -9, wild=1.5)
    return mix(strike(t, **WOOD, size=.9), .7 * full(bite), .4 * full(shaft), .6 * weight(t, .019, 155))


@makes(3)
def shield(t):
    """Wood takes the blow; the iron around it answers."""
    return mix(strike(t, **WOOD, size=1.15), .5 * strike(t, **METAL, size=.85), .35 * full(snaps(t, t.fading(12, .004), (700, 2600), 1.8, -9, wild=1.6)), .75 * weight(t, .026, 130))


@makes(2)
def throw(t):
    return whoosh(t, t.about(.22, .1), t.about(760))


# ---- Buckets ----

def pail(t):
    return strike(t, **dict(METAL, contact=.0006), size=.7)


@makes(2)
def bucket_fill(t):
    """Water runs in, and the hollow above it gets smaller and higher."""
    seconds = .62
    times = np.sort(seconds * t.chance.beta(1.5, 1.7, 150))
    run = mix(full(bubbles(t, times, (1.1, 5), .25, .4, 2.6)), .13 * wash(t, seconds, [(0, 1200), (1, 1700)], [(0, 0), (.12, 1), (.75, .7), (1, 0)]))[:samples(seconds)]
    hollow = tone(run, bend(seconds, (0, 330), (1, t.about(1020))), 240)
    return mix(run, 1.1 * hollow, .1 * pail(t), .2 * weight(t, .025, 160))


@makes(2)
def bucket_empty(t):
    """All of it goes at once, and lands."""
    return mix(later(plunge(t, .55, 1.15, .5, 135), .02), .5 * full(low(bubbles(t, t.fading(16, .06), (4, 11), .15, .6, 1.4), 900)), .08 * pail(t))


def slush(t, seconds, pitch):
    """Molten rock moves: thick and slow, in lumps."""
    count = 6
    times = np.linspace(.02, .72, count) * seconds + t.spread(.02, count)
    heaves = t.lay([(at, loud * blup(t, freq, .24, .7)) for at, loud, freq in zip(times, t.between(.5, 1, count), np.geomspace(*pitch, count) * (1 + t.spread(.08, count)))])
    crust = snaps(t, np.sort(seconds * t.between(0, .8, 26)), (420, 1700), 1.5, -11, wild=2.5)
    drag = shape(even(tone(t.noise(seconds), bend(seconds, (0, 3 * pitch[0]), (1, 3 * pitch[1])), 420)) * (1 + .5 * t.wander(17, seconds)),
                 (0, 0), (.3 * seconds, 1), (.7 * seconds, .6), (seconds, 0))
    return mix(full(heaves), .4 * full(crust), .12 * drag)


@makes(2)
def bucket_fill_lava(t):
    return mix(slush(t, .75, (105, 210)), .1 * pail(t))


@makes(2)
def bucket_empty_lava(t):
    return mix(slush(t, .8, (215, 95)), later(.6 * weight(t, .05, 105), .14))


@makes(2)
def milk(t):
    """Two thin jets against the wall of a pail."""
    out = []
    for at in (0, t.between(.24, .29)):
        jet = shape(even(band(t.noise(.2), 1000, 4200)) * (1 + .5 * t.wander(60, .2)), (0, 0), (.025, 1), (.1, .6), (.19, 0))
        out += [(at, .15 * jet), (at + .004, .22 * full(through(jet, [(610, .006, 1), (1040, .005, .8), (1730, .004, .6)]))),
                (at + .02, .45 * full(bubbles(t, np.sort(t.between(0, .16, 34)), (.9, 3.2), .3, .4, 2.2)))]
    return t.lay(out)


@makes(2)
def shears(t):
    """Two blades slide along each other and meet."""
    out = []
    for at in (0, t.between(.17, .2)):
        slide = grains(t, np.sort(.074 * t.between(0, 1, 130) ** .87), (2300, 6800), 5, .5, 2, hard=True)
        meet = strike(t, (1500, 9000, 2.4, .3), slab(1450, 6, 1.6, .05), 4.5, .5, .0002, lasting=.3)
        out += [(at, .16 * full(slide)), (at + .07, t.between(.75, 1) * meet)]
    return mix(t.lay(out), .06 * full(rustle(t, np.sort(t.between(0, .25, 14)), (500, 2200), .015, 1.0)))


@makes(1)
def dye(t):
    """A wet pat."""
    return mix(weight(t, .014, 190), .5 * crowd(t, 420, 3000, 1.2, .7), .45 * full(snaps(t, t.fading(12, .008), (600, 2200), 1.3, -11, wild=1.8)),
               .3 * full(bubbles(t, t.fading(7, .02, .004), (1.8, 4.5), .2)))


# ---- Chests, paper, berries ----

@makes(1)
def chest_open(t):
    """The hinge sticks and slips in three short pulls, and the wood of the lid rings along."""
    seconds = .46
    rate = 290 * bend(seconds, (0, .5), (.3, 1), (.5, .78), (1, 1.25)) * (1 + .05 * t.wander(18, seconds))
    wood = [(freq, 5.5 / freq, t.between(.4, 1) * t.pick((-1, 1)) * (600 / freq) ** .5) for freq in np.geomspace(600, 3200, 16) * (1 + t.spread(.08, 16))]
    pulls = np.clip(.55 + .6 * t.wander(9, seconds), .03, 1.2)
    creak = full(high(through(slips(t, rate, .2), wood), 480, 2)) * pulls
    return mix(.85 * strike(t, **WOOD, size=.8), .8 * shape(creak, (0, .1), (.08, .8), (.3, 1), (seconds, 0)), .4 * weight(t, .018, 160))


@makes(2)
def chest_close(t):
    """The lid falls shut, jumps once, and the latch follows."""
    return mix(strike(t, **WOOD, size=1.1), .8 * weight(t, .027, 125), later(.3 * strike(t, **WOOD, size=.9), t.between(.05, .07)),
               later(.22 * strike(t, **METAL, size=.5), t.between(.02, .035)))


@makes(3)
def page(t):
    """Paper lifts, flutters over, and lies down."""
    seconds = t.about(.36, .12)
    beats = np.cumsum(t.about(19, .15) * (1 + .5 * t.wander(9, seconds))) / RATE
    flutter = np.clip(.75 + .28 * np.sin(2 * np.pi * beats) + .4 * t.wander(38, seconds), .1, None)
    freq = bend(seconds, (0, 1100), (.5, 2100), (1, 1300))
    sheet = shape(even(tone(t.noise(seconds), freq, 1.1 * freq)) * flutter, (0, 0), (.38 * seconds, 1), (.6 * seconds, .55), (.8 * seconds, .6), (seconds, 0))
    folds = snaps(t, np.sort(seconds * t.chance.beta(1.8, 1.8, 26)), (700, 2600), 1.0, -11, wild=2.8)
    return mix(.2 * sheet, .6 * full(folds), later(.18 * weight(t, .012, 230), .8 * seconds))


@makes(2)
def berries(t):
    """Two of them are plucked off, and the leaves spring back."""
    def pluck(size):
        return mix(strike(t, (620 / size, 5000, 1.5, .7), [(720, 1), (1240, .5)], 3, .5, .0006, size), .3 * full(snaps(t, t.fading(5, .004), (900, 2600), 1.4, -10, wild=1.5)))
    leaves = rustle(t, tumble(t, 34, .2, 3), (850, 3600), .013, 1.0, 1.8)
    return mix(pluck(1), later(.7 * pluck(.85), t.between(.09, .12)), .4 * full(leaves))
