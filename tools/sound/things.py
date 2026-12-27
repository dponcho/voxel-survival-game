"""Things in the hand: tools, armour, buckets, chests, paper."""
from bench import *  # noqa: F403
from materials import GLASS, METAL, WOOD, split, tumble
from player import plunge, wash, whoosh
from surroundings import gloop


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
    head = plates(t, [0, .094, .148], dict(METAL, turns=22), .61)
    return mix(.8 * strike(t, **WOOD, size=.72), split(t, (570, 3400)), later(.57 * head, .11), .4 * weight(t, .018, 165))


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
    plate = dict(METAL, contact=.0002, turns=20)
    return mix(plates(t, [0, t.between(.09, .13), t.between(.17, .21)], plate, .62),
               .33 * cloth(t, .38), .3 * weight(t, .018, 170), later(.58 * latch(t, .44), .29))


@makes(2)
def wear_gold(t):
    """Softer and heavier than iron: it hardly rings."""
    soft = dict(METAL, contact=.00036, turns=11, share=.8)
    return mix(plates(t, [0, t.between(.1, .15), t.between(.24, .3)], soft, .78),
               .35 * cloth(t, .4), .54 * weight(t, .022, 145), later(.48 * latch(t, .55), .34))


@makes(2)
def wear_diamond(t):
    hard = dict(GLASS, turns=38, contact=.00018)
    return mix(plates(t, [0, t.between(.06, .1), t.between(.16, .2), t.between(.25, .31)], hard, .72), .4 * cloth(t, .38), .2 * weight(t, .016, 180))


# ---- Weapons ----

@makes(2)
def bow(t):
    """The string slaps the bow and loses tension as the arrow leaves. The higher partials die first."""
    at, base = clock(.34), t.about(136)
    turns = base * (at + .006 * (1 - np.exp(-at / .014)))
    string = sum(np.sin(2 * np.pi * turns * n * (1 + .001 * n ** 2)) * np.exp(-at * (14 + 2.5 * n)) / n ** .3 for n in range(1, 11))
    slap = strike(t, (620, 6000, 2, .5), contact=.0004)
    rush = whoosh(t, .2, t.about(1750), .5, .5, 1.5)
    release = mix(.77 * full(string), .85 * slap, .55 * strike(t, **WOOD, size=.8), .061 * rush, .47 * weight(t, .016, 170))
    return echo(t, release, .21, 3.8, 3000, .17)


@makes(3)
def arrow_hit(t):
    """The head bites into the wood, and the shaft trembles."""
    at = clock(.28)
    beat = 1 + .85 * np.sin(2 * np.pi * t.about(29) * at)
    shaft = body([(t.about(211), .046, 1), (t.about(827), .038, .72), (t.about(1740), .023, .51)], .28)
    bite = snaps(t, t.fading(10, .003), (900, 3200), 1.6, -9, wild=1.5)
    hit = mix(.71 * strike(t, **WOOD, size=.85), full(bite), .65 * weight(t, .019, 155))
    return mix(hit, later(.33 * full(shaft * beat), .012), later(.15 * split(t, (1200, 3800)), .017))


@makes(3)
def shield(t):
    """Wood takes the blow; the iron around it answers."""
    rim = strike(t, (750, 6200, 4, .4), [(428, .6), (742, 1), (1172, .86), (1940, .6), (2810, .3)], 26, 1, .00022, lasting=.58)
    strap = later(.31 * latch(t, .58), t.between(.042, .065))
    return echo(t, mix(strike(t, **WOOD, size=1.15), .91 * rim, .78 * weight(t, .026, 130), strap), .25, 3.4, 3800, .17)


@makes(2)
def throw(t):
    return whoosh(t, t.about(.22, .1), t.about(760))


# ---- Buckets ----

def pail(t):
    return strike(t, **dict(METAL, contact=.0006), size=.7)


@makes(3)
def bucket_fill(t):
    """A bucket goes under. Its rim slaps the water, a whole bucketful rushes in over it, the hollow swallows twice, and
    what is too much runs off again. No single bubbles: they would make it small."""
    seconds = t.about(1.02, .03)
    slap = burst(t, .5, {335: (1, .058), 670: (.9, .036), 1340: (.49, .029), 2680: (.28, .022)}, .004)
    mass = even(band(t.noise(seconds), 310, 5800)) * np.clip(1 + .2 * t.wander(4, seconds), .05, None)
    path = bend(seconds, (0, 640), (.75, 1190), (1, 1190))
    rush = even(tone(t.noise(seconds), path, path))
    swallows = t.lay([(at * seconds + t.spread(.03), t.between(.75, 1) * swallow(t, t.about(.12, .15), 505 * t.between(.85, 1.2))) for at in (.08, .56)])
    spray = grains(t, np.sort(seconds * t.chance.beta(2.6, 2.8, 260)), (2800, 7000), 1, .4, 2.5, hard=True)
    rest = shape(even(band(t.noise(.4), 1200, 5000)) * np.clip(1 + .7 * t.wander(60, .4), 0, None), (0, 0), (.05, 1), (.39, 0))
    water = mix(1.15 * full(slap), .22 * shape(mass, (0, 0), (.06, 1), (.35, .8), (.7, .55), (seconds, 0)),
                .115 * shape(rush, (0, 0), (.12, .7), (.28, 1), (.54, .5), (seconds, 0)), .12 * swallows, .9 * full(spray), later(.03 * rest, .51 * seconds))
    # The metal rings briefly before the water damps it. Air churns under the rim.
    churn = bubbles(t, .035 + .77 * seconds * t.chance.beta(1.2, 2.3, 340), (1.1, 4.7), .055, .55, 1.3)
    return mix(water, .21 * tone(water, 332, 100), .43 * pail(t), .5 * weight(t, .035, 95), .48 * full(churn))


def swallow(t, seconds, freq):
    """Water closes a hollow: a wet breath whose tone climbs, but never a clear one."""
    path = freq * bend(seconds, (0, 1), (.5, 1.36), (1, 2.15))
    breath = tone(t.noise(seconds) * np.clip(1 + .27 * t.wander(26, seconds), 0, None), path, .45 * path) + .12 * tone(t.noise(seconds), 2.3 * path, path)
    return shape(even(breath), (0, 0), (.25 * seconds, 1), (.6 * seconds, .7), (seconds, 0))


@makes(2)
def bucket_empty(t):
    """All of it goes at once, and lands."""
    pour = wash(t, .42, [(0, 470), (.3, 840), (1, 1400)], [(0, 0), (.18, 1), (.55, .52), (1, 0)])
    return mix(.14 * pour, later(plunge(t, .59, 1.15, .5, 135), .108), .29 * pail(t), .38 * swallow(t, .17, 365))


def slush(t, pitch):
    """Molten rock moves, thick and slow, in a few large lumps."""
    count = 4
    heaves = t.lay([(at + t.spread(.02), t.between(.5, 1) * gloop(t, freq * t.about(1, .15), t.about(.9, .15)))
                    for at, freq in zip(np.linspace(0, .56, count), np.geomspace(*pitch, count))])
    hiss = wash(t, .84, [(0, 550), (.32, 1250), (1, 680)], [(0, 0), (.14, 1), (.6, .45), (1, 0)])
    return mix(full(heaves), .054 * hiss, .34 * full(snaps(t, np.sort(t.between(0, .75, 26)), (420, 1700), 1.5, -11, wild=2.5)))


@makes(2)
def bucket_fill_lava(t):
    return mix(slush(t, (80, 190)), .24 * pail(t))


@makes(2)
def bucket_empty_lava(t):
    return mix(slush(t, (200, 75)), .18 * pail(t), later(.6 * weight(t, .05, 105), .14))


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


@makes(3)
def strike_flint(t):
    """Steel strikes along a flint, twice: a short rasp, a click, and a breath of sparks."""
    def stroke():
        rasp = grains(t, np.sort(.085 * t.between(0, 1, 20) ** .8), (2800, 8500), 3.6, .4, 2, hard=True)
        hit = strike(t, (1800, 7000, 2.8, .2), [(2400, .7), (3900, 1), (6100, .5)], 5, .4, .0002)
        breath = shape(even(band(t.noise(.36), 1800, 9000)) * (1 + .4 * t.wander(40, .36)), (0, 0), (.036, 1), (.16, .35), (.36, 0))
        return mix(full(rasp), later(.35 * hit, .06), later(.2 * breath, .05), .2 * weight(t, .008, 260), .5 * full(snaps(t, .085 + t.fading(24, .05), (1400, 4500), .9, -8, wild=2)))
    return mix(stroke(), later(.8 * stroke(), t.about(.15, .1)))


# ---- Chests, paper, berries ----

def creak(t, seconds, rate, steps, lowest):
    """Old wood drags on a pin that sticks and slips. Each slip is a tick that makes the whole board ring. They come so
    slowly at first, `rate` in a second, that the ear can almost count them, and that is what sounds like creaking; many
    more would be a buzz, or a crow. The hand pulls once for each of the `steps`, and that many times faster."""
    n, pulls = samples(seconds), len(steps)
    ends = np.concatenate([[0], np.sort(np.linspace(0, 1, pulls + 1)[1:-1] + t.spread(.25 / pulls, pulls - 1)), [1]]) * n
    speed, loud = np.empty(n), np.empty(n)
    for step, begin, end in zip(steps, ends[:-1].astype(int), ends[1:].astype(int)):
        done = np.linspace(0, 1, end - begin, endpoint=False)
        speed[begin:end] = t.about(step, .12) * .9 ** done ** .7  # Each pull loses a little of its speed,
        loud[begin:end] = t.between(.6, 1) * np.minimum(1, done / .08) * (1 - .75 * done ** 3)  # and gives way at its end.
    freqs = np.geomspace(lowest, 16.5 * lowest, 34) * (1 + t.spread(.08, 34))
    board = [(freq, 7 / freq, t.between(.4, 1) * t.pick((-1, 1)) * (lowest / freq) ** .14) for freq in freqs]
    ticks = slips(t, rate * speed * (1 + .21 * t.wander(14, seconds)), .21)
    # Each movement rubs on the pin between ticks, at a slightly different pressure.
    drag = even(tone(t.noise(seconds), lowest * (1.55 + .45 * speed), lowest)) * (.8 + .4 * t.wander(48, seconds))
    wood = full(high(through(ticks, board), .7 * lowest))
    # Friction excites a higher, bending tone while the pin turns under load.
    pin = lowest * (2.5 + .76 * speed + .28 * t.wander(8, seconds))
    ring = even(tone(t.noise(seconds), pin, .048 * pin)) * np.clip(.54 + .6 * t.wander(10, seconds), 0, 1)
    sound = (.68 * wood + .047 * drag + .134 * ring) * np.convolve(loud, np.hanning(400) / 200, "same")
    return echo(t, shape(sound, (0, 0), (.02, 1), (.8 * seconds, 1), (seconds, 0)), .22, 3.5, 3700, .2)


@makes(3)
def chest_open(t):
    """The latch gives, and the hinge creaks: slowly, slowly, and then the lid swings up."""
    return mix(.33 * latch(t), .18 * weight(t, .018, 160), later(.85 * creak(t, t.about(.72, .06), 18, (1, 1.1, 1.5, 1.8), 256), .03))


@makes(2)
def chest_close(t):
    """The lid falls shut, jumps once, and the latch follows."""
    lid = mix(strike(t, **WOOD, size=1.1), .8 * weight(t, .027, 125), later(.3 * strike(t, **WOOD, size=.9), t.between(.05, .07)))
    return mix(lid, later(.42 * latch(t), .038))


# ---- Doors, trapdoors and gates ----

def latch(t, size=.5):
    """A small bolt of iron slips out of its hole, or back into it."""
    slide = rustle(t, t.fading(14, .016), (1000, 3500), .008)
    return mix(strike(t, **METAL, size=size), .32 * full(slide), later(.75 * strike(t, **METAL, size=.7 * size), t.between(.032, .051)))


@makes(3)
def door_open(t):
    """The latch clicks, and the door swings on a dry hinge: the creak climbs while it gets faster."""
    return mix(.55 * latch(t), .35 * strike(t, **WOOD), .22 * weight(t, .014, 170),
               later(creak(t, t.about(.45, .08), 17, (1, 1.4, 1.75), 187), .065))


@makes(3)
def door_close(t):
    """A last bit of creak, and the whole board falls into its frame. The latch follows."""
    stop = t.between(.125, .165)
    panel = mix(strike(t, **WOOD, size=1.5), .9 * weight(t, .03, 105), later(.36 * strike(t, **WOOD), .024))
    return mix(.16 * weight(t, .024, 140), .5 * creak(t, stop, 18, (1.65, 1), 187), later(panel, stop), later(.5 * latch(t), stop + .036))


@makes(2)
def trapdoor_open(t):
    """Small and light: a short squeak, and it knocks against its stop."""
    return mix(.65 * creak(t, t.about(.23, .1), 20, (1, 1.6), 325), later(.7 * strike(t, **WOOD, size=.75), .21), .32 * latch(t, .4))


@makes(2)
def trapdoor_close(t):
    """It drops flat into its opening and rattles once."""
    return mix(strike(t, **WOOD, size=.85), .6 * weight(t, .02, 150), later(.3 * strike(t, **WOOD, size=.7), t.between(.06, .08)), later(.45 * latch(t, .4), .08))


@makes(2)
def gate_open(t):
    """A wooden bar is lifted, and two light wings swing."""
    return mix(.56 * strike(t, **WOOD, size=.6), later(.43 * latch(t, .45), .027),
               later(.78 * creak(t, t.about(.32, .1), 18, (1, 1.5, 1.2), 275), .074), later(.25 * strike(t, **WOOD, size=.8), .36))


@makes(2)
def gate_close(t):
    """The wings meet one after the other, and the bar falls."""
    wings = mix(.7 * strike(t, **WOOD, size=.8), later(.6 * strike(t, **WOOD, size=.7), t.between(.05, .07)))
    bar = mix(.46 * strike(t, **WOOD, size=.65), .41 * latch(t, .45))
    return mix(wings, later(bar, t.between(.12, .15)), .4 * weight(t, .016, 160))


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
