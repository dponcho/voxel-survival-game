"""Steps on every material, and digging in it. A step is soft and a bit dull. Digging is the same material hit harder,
and it breaks: a blow, the crack that runs through it, and what falls off.

The numbers come from what the things are: how large and hard, how long they touch, and for how many turns they let a
tone go round before they have swallowed it."""
from bench import *  # noqa: F403

# Hard things, as `strike` wants them.
STONE = dict(dense=(480, 5200, 2.4, 0.1))
DEEPSLATE = dict(dense=(360, 4600, 2.3, 0.15), tones=[(392, .8), (655, 1), (1090, .7), (1730, .3)], turns=6, share=0.22, contact=0.0007)
BASALT = dict(dense=(820, 6000, 1.9, 0.25), tones=[(1090, 1), (1710, .8), (2690, .4)], turns=7, lasting=-0.3, share=0.36, contact=0.0005)
NETHER_BRICK = dict(dense=(720, 5600, 1.9, 0.1), tones=[(1180, 1), (1890, .7), (2850, .25)], turns=6, share=0.4, contact=0.0005)
WOOD = dict(dense=(470, 4500, 7, 0.5), tones=[(208, .7), (301, 1), (455, .8), (668, .55), (1020, .35), (1540, .18)], turns=7.5, share=0.7, contact=0.0009)
BONE = dict(dense=(1500, 6000, 3.4, 0.2), tones=[(790, .8), (1280, 1), (2060, .6), (3150, .3)], turns=5, share=0.5, contact=0.0002)
METAL = dict(dense=(480, 9000, 2, 0.4), tones=slab(236, 9, 1.55, .06), turns=12, lasting=0.27, share=0.7, contact=0.00008)
COPPER = dict(dense=(780, 9000, 6, 0.4), tones=slab(504, 9, 1.9, .08), turns=26, lasting=0.4, share=0.7, contact=0.00012)
GLASS = dict(dense=(1200, 14000, 3, 0.2), tones=[(1200, 1), (1913, .8), (2563, .7), (3184, .55), (3786, .45), (4380, .35)], turns=95, share=0.8, contact=0.00006)
SCALE = [784.0, 880.0, 1046.5, 1174.7, 1318.5, 1568.0]  # Five tones to the octave, so that any order sounds good.


# ---- What many of them share ----

def foot(t, hit, gap=0.058, ball=0.3, dull=2500):
    """A foot comes down twice: first the heel, then the ball, softer and duller."""
    return mix(full(hit()), later(ball * t.about(1, .25) * full(low(hit(), dull)), t.about(gap, 0.18)))


def sole(t, loud, lowest, turns, contact, heavy, fall, freq):
    """On soft ground it is the shoe that knocks: a short dull tap, `loud`, over the `heavy` push of the leg behind it."""
    tap = touch(crowd(t, lowest, 5000, turns, .4, 40), contact)
    return mix(loud * full(tap), heavy * weight(t, fall, freq))


def under(t, count, gap=0.08, rise=0.011, ball=0.3):
    """When the ground crumbles under a foot. That does not start at once: the weight has to come down first, and it
    comes down twice, on the heel and then more softly on the ball."""
    heel = t.chance.gamma(2.2, rise, count - int(ball * count))
    times = np.concatenate([heel, t.about(gap, 0.2) + t.chance.gamma(2.2, 0.8 * rise, int(ball * count)) - rise])
    return np.sort(times[times < gap + 8 * rise])


def tumble(t, count, seconds, rushes=4):
    """When ground that is dug gives way: not evenly, but in a few rushes, the first of them at once."""
    begin = np.append(0, np.sort(t.between(.15, .8, rushes - 1))) * seconds
    share = t.between(.5, 1, rushes) * np.exp(-1.6 * begin / seconds)
    which = t.chance.choice(rushes, count, p=share / share.sum())
    return np.sort(begin[which] + t.chance.gamma(1.5, .011, count))


def hush(t, seconds, bottom, top, crest=0.15):
    """The fine dust that every movement stirs up: a breath of noise without any edge."""
    return shape(even(band(t.noise(seconds), bottom, top)), (0, 0), (crest * seconds, 1), (.45 * seconds, .35), (seconds, 0))


def lumps(t, count, fall, pitch, turns=2.5, start=0.03):
    """Pieces that come down one after the other, each a small thud or click of its own."""
    times = t.fading(count, fall, start)
    loud = t.between(.25, 1, count) * np.exp(-times / (3 * fall))
    return full(t.lay([(at, amount * strike(t, (freq, 5000, turns, .9), contact=.0007)) for at, amount, freq in zip(times, loud, t.octaves(*pitch, count))]))


# ---- Rock ----

def rubble(t, seconds):
    """Loose stones scrape along the ground and knock together in short, uneven runs."""
    times = tumble(t, 90, seconds, 6)
    edges = snaps(t, times, (470, 2400), 2, -9, wild=1.7)
    slide = rustle(t, t.between(0, .9 * seconds, 140), (280, 3200), .025, 1.1)
    scatter = low(mix(.61 * full(edges), .73 * full(slide)), 2600)
    stones = t.lay([(at, t.between(.27, .68) * strike(t, **STONE, size=t.between(.71, 1.28))) for at in times[::8]])
    return shape(mix(scatter, .75 * stones), (0, 0), (.14 * seconds, 1), (.6 * seconds, .55), (seconds, 0))


def rock_step(t, stuff, heavy=0.4, grit=0.13, pitch=(1300, 5400)):
    return mix(foot(t, lambda: strike(t, **stuff)), heavy * weight(t, .017), grit * full(grains(t, under(t, 26), pitch, 1.4, hard=True)),
               .012 * hush(t, .15, 800, 3800))


def rock_dig(t, stuff, chips, pitch=(900, 5200), heavy=0.6):
    # At half speed isolated ringing chips sound like drops. Break a few edges at once, then let the grit slide.
    crack = snaps(t, t.fading(22, .006), (900, 4900), 2.2, -7, wild=1.7)
    edges = snaps(t, tumble(t, 35, .14), chips, 3.1, -10, wild=1.9)
    grit = rustle(t, t.fading(65, .041, .008), pitch, .009, 1.1)
    rebound = later(.25 * strike(t, **stuff, size=.82), t.between(.03, .06))
    blow = mix(strike(t, **stuff, size=1.08), rebound, .31 * full(crack), .29 * full(edges), .22 * full(grit), heavy * weight(t, .019, 165))
    return echo(t, low(blow, 5300), .16, 2.8, 3500, .19)


@makes(4)
def stone_step(t):
    return rock_step(t, STONE)


@makes(3)
def stone_dig(t):
    return rock_dig(t, STONE, (650, 1700))


@makes(4)
def deepslate_step(t):
    return rock_step(t, DEEPSLATE, .6, .07, (1100, 4400))


@makes(3)
def deepslate_dig(t):
    return low(rock_dig(t, DEEPSLATE, (450, 1150), (700, 4200), .85), 2800)


@makes(4)
def basalt_step(t):
    return rock_step(t, BASALT, .5, .12, (1700, 6000))


@makes(3)
def basalt_dig(t):
    return rock_dig(t, BASALT, (900, 2400), (1200, 5600), .45)


@makes(4)
def nether_brick_step(t):
    return rock_step(t, NETHER_BRICK, .3, .08, (1700, 6000))


@makes(3)
def nether_brick_dig(t):
    return rock_dig(t, NETHER_BRICK, (1000, 2300), (1300, 5600), .4)


@makes(4)
def netherrack_step(t):
    """A dry crust on a porous rock. The holes collapse underfoot."""
    crunch = grains(t, under(t, 120, .058, .007), (560, 3600), 1.0, .8, 3, hard=True)
    holes = snaps(t, under(t, 26, .058, .007), (480, 1800), 1.4, -13, wild=2.5)
    return mix(foot(t, lambda: sole(t, .55, 560, 2, .0009, .4, .014, 175)), .6 * full(crunch), .55 * full(holes), .025 * hush(t, .14, 700, 3100))


@makes(3)
def netherrack_dig(t):
    crunch = grains(t, tumble(t, 260, .18), (460, 3800), 1.1, .8, 3, hard=True)
    holes = snaps(t, tumble(t, 60, .18), (400, 1800), 1.5, -13, wild=2.5)
    return mix(sole(t, .6, 420, 2.2, .0008, .55, .02, 160), .7 * full(crunch), .7 * full(holes), .05 * hush(t, .23, 450, 2300))


# ---- Loose ground ----

@makes(4)
def soil_step(t):
    crumbs = grains(t, under(t, 95, .055, .008), (380, 2300), .9, .8, 3)
    return mix(foot(t, lambda: sole(t, .5, 520, 1.4, .0009, .9, .017, 180)), .62 * full(crumbs), .3 * full(snaps(t, under(t, 20, .055, .008), (420, 1700), 1.1, -12, wild=2.5)))


@makes(3)
def soil_dig(t):
    crumbs = grains(t, tumble(t, 190, .17), (300, 2300), 1.0, .8, 3)
    clods = snaps(t, tumble(t, 40, .17), (330, 1500), 1.2, -12, wild=2.5)
    return mix(sole(t, .55, 330, 1.8, .0012, .85, .024, 150), .7 * full(crumbs), .5 * full(clods), .35 * lumps(t, 5, .05, (260, 620), 1.2), .02 * hush(t, .26, 320, 2000))


@makes(4)
def gravel_step(t):
    """Pebbles are hard, so each one clicks; what they push aside grinds below them."""
    pebbles = snaps(t, under(t, 34, .06, .007), (900, 3300), .9, -11, wild=2.6)
    fine = grains(t, under(t, 120, .06, .008), (900, 4600), 1.0, .8, 3, hard=True)
    return mix(foot(t, lambda: sole(t, .65, 740, 1.6, .001, .45, .019, 150)), .8 * full(pebbles), .6 * full(fine), .25 * full(grains(t, under(t, 40, .06, .009), (330, 1000), 1.0)))


@makes(3)
def gravel_dig(t):
    pebbles = snaps(t, tumble(t, 80, .19), (700, 2900), 1.1, -12, wild=2.8)
    fine = grains(t, tumble(t, 300, .19), (800, 4600), 1.0, .8, 3, hard=True)
    return mix(sole(t, .6, 520, 2, .0009, .6, .021, 150), full(pebbles), .7 * full(fine), .35 * full(grains(t, tumble(t, 80, .18), (280, 1000), 1.1)),
               .4 * lumps(t, 8, .06, (650, 1700), 1.6, .02))


@makes(4)
def sand_step(t):
    """Grains far too small to be heard one by one: only the flow of them."""
    fine = grains(t, under(t, 190, .064, .006), (1200, 5600), .9, .8, 3, hard=True)
    flow = even(band(t.noise(.2), 900, 4400)) * (1 + .3 * t.wander(70, .2)) * curve(samples(.2), (0, 0), (.02, 1), (.05, .5), (.075, .6), (.12, .15), (.19, 0))
    return mix(foot(t, lambda: sole(t, .5, 400, 2.4, .0012, .5, .021, 185), .064, .25), .6 * full(fine), .055 * treble(flow, 3000, -5),
               .2 * full(snaps(t, under(t, 10, .064, .006), (900, 3400), .9, -10)))


@makes(3)
def sand_dig(t):
    fine = grains(t, tumble(t, 380, .2, 3), (1000, 5200), .9, .8, 3, hard=True)
    flow = even(band(t.noise(.34), 700, 4200)) * (1 + .3 * t.wander(45, .34)) * curve(samples(.34), (0, 0), (.02, 1), (.06, .5), (.12, .6), (.2, .25), (.33, 0))
    return mix(sole(t, .45, 330, 2.2, .0014, .75, .023, 150), .75 * full(fine), .08 * treble(flow, 3000, -5), .3 * full(grains(t, tumble(t, 70, .18, 3), (280, 1200), .9)))


@makes(4)
def soul_step(t):
    """Sand that seems to breathe out under the foot."""
    fine = grains(t, under(t, 150, .062, .008), (520, 2800), 1.0, .8, 3)
    vowel = t.about(1, .05) * curve(samples(.27), (0, 500), (.26, 360))
    air = shape(even(throat(t.noise(.27), (vowel, 150, 1), (2.2 * vowel, 210, .55), (2300, 400, .08))), (0, 0), (.09, 1), (.15, .6), (.26, 0))
    return mix(foot(t, lambda: sole(t, .4, 430, 1.8, .0016, .75, .021, 130), .06, .3), .5 * full(fine), .085 * air)


@makes(3)
def soul_dig(t):
    vowel = curve(samples(.42), (0, 560), (.4, 330))
    air = shape(even(throat(t.noise(.42), (vowel, 140, 1), (2.15 * vowel, 200, .55), (2400, 400, .07))), (0, 0), (.11, 1), (.21, .7), (.41, 0))
    return mix(.14 * hush(t, .36, 280, 2000, .07), .14 * air, .65 * weight(t, .03, 105), .35 * thump(t.about(74), .045, .008))


def crystals(t, seconds, press, count, creaks):
    """Snow under pressure: its crystals break by the hundred, and where they stick and slip it creaks a little."""
    broken = grains(t, np.sort(t.between(0, .95 * seconds, count)), (560, 4200), .8, .7, 3, hard=True)
    creak = through(slips(t, curve(samples(seconds), (0, t.about(creaks[0], .1)), (seconds, t.about(creaks[1], .1))), .6), [(780, .0035, 1), (1290, .0025, .8), (2050, .0015, .4)])
    return full(shape(broken[:samples(seconds)], *press)), full(shape(creak, *press))


@makes(4)
def snow_step(t):
    broken, creak = crystals(t, .19, [(0, .25), (.012, 1), (.04, .55), (.062, .8), (.11, .4), (.18, 0)], 250, (310, 200))
    return mix(foot(t, lambda: sole(t, .4, 640, 1.5, .0018, .55, .018, 145), .055, .4), broken, .2 * creak, .02 * hush(t, .18, 400, 2200, .25))


@makes(3)
def snow_dig(t):
    broken = grains(t, tumble(t, 420, .22), (520, 3400), 1.0, .8, 3, hard=True)
    _, creak = crystals(t, .3, [(0, .4), (.015, 1), (.07, .5), (.12, .7), (.2, .28), (.29, 0)], 10, (270, 160))
    return mix(sole(t, .35, 460, 1.6, .002, .7, .024, 135), full(broken), .4 * full(snaps(t, tumble(t, 26, .2), (520, 2200), 1.2, -10, wild=2.5)), .2 * creak,
               .03 * hush(t, .3, 350, 2200, .1))


# ---- Earth with something on it, and plants ----

@makes(4)
def turf_step(t):
    """Short grass on earth: a soft thud, and over it the blades."""
    broken = snaps(t, under(t, 14, .058, .006), (800, 3000), .9, -9, wild=2.5)
    fine = grains(t, under(t, 210, .058, .006), (560, 3000), 1.0, .8, 3, hard=True)
    blades = rustle(t, under(t, 30, .06, .010), (1100, 4600), .008, 1.0, 2.2)
    return mix(foot(t, lambda: sole(t, .6, 650, 1.3, .0014, .6, .018, 155), .058, .22, 3000), .4 * full(broken), .36 * full(fine), .16 * full(blades))


@makes(3)
def turf_dig(t):
    """Roots tear, and earth crumbles off them."""
    crumbs = grains(t, tumble(t, 200, .17), (380, 2500), .9, .8, 3)
    torn = snaps(t, tumble(t, 34, .16), (600, 2600), 1.1, -10, wild=2.5)
    blades = rustle(t, tumble(t, 50, .17), (950, 4600), .010, 1.0, 2.2)
    return mix(sole(t, .6, 360, 1.6, .0012, .8, .024, 145), .55 * full(crumbs), .5 * full(torn), .2 * full(blades), .25 * lumps(t, 4, .05, (280, 640), 1.2))


@makes(4)
def plant_step(t):
    stalks = rustle(t, np.sort(t.chance.beta(1.3, 2.4, 40) * .14), (900, 4400), .011, 1.0, 2.2)
    return mix(full(stalks), .4 * full(snaps(t, np.sort(t.chance.beta(1.3, 2.4, 14) * .14), (800, 2600), 1.2, -11)), .05 * hush(t, .19, 1100, 4400, .3))


@makes(3)
def plant_dig(t):
    """The stalk snaps, and leaves brush past."""
    stalks = rustle(t, tumble(t, 60, .16, 3), (850, 4600), .012, 1.0, 2.2)
    snap = strike(t, (620, 6000, 1.8, .4), contact=.0004)
    return mix(.8 * snap, full(stalks), .5 * full(snaps(t, tumble(t, 30, .15, 3), (700, 2500), 1.1, -13, wild=2.8)), .3 * weight(t, .013, 220))


@makes(4)
def leaves_step(t):
    """Dry leaves crumple: their veins break with small ticks, and between those they rustle."""
    crisp = snaps(t, under(t, 46, .062, .010), (700, 2700), 1.0, -12, wild=3)
    fine = grains(t, under(t, 130, .062, .010), (1100, 4800), .8, .8, 3.5, hard=True)
    return mix(foot(t, lambda: sole(t, .35, 620, 1.3, .0016, .3, .014, 200)), full(crisp), .55 * full(fine), .3 * full(rustle(t, under(t, 40, .064, .012), (1100, 4800), .009, .9, 2.2)))


@makes(3)
def leaves_dig(t):
    crisp = snaps(t, tumble(t, 80, .19), (560, 2600), 1.1, -12, wild=3)
    fine = grains(t, tumble(t, 230, .19), (950, 4800), .9, .8, 3.5, hard=True)
    twig = strike(t, (450, 5000, 2.2, .6), contact=.0005)
    return mix(full(crisp), .5 * full(fine), .35 * full(rustle(t, tumble(t, 60, .19), (900, 4600), .011, .9, 2.2)), .5 * twig, .3 * weight(t, .018, 180))


# ---- Wood and other light things ----

@makes(4)
def wood_step(t):
    return mix(foot(t, lambda: strike(t, **WOOD), .062, .22, 1300), .75 * weight(t, .021), .03 * full(grains(t, under(t, 14), (1200, 4000), 1.5, hard=True)))


def split(t, pitch):
    """A crack across the grain followed by a few fibres tearing lengthwise."""
    crack = snaps(t, t.fading(16, .004), pitch, 2.7, -8, wild=1.6)
    fibres = snaps(t, tumble(t, 44, .14), pitch, 1.5, -12, wild=2)
    return mix(full(crack), later(.58 * full(fibres), t.between(.017, .035)))


@makes(3)
def wood_dig(t):
    return mix(strike(t, **WOOD, size=1.12), .53 * split(t, (540, 2900)), .55 * weight(t, .024, 130))


CANE = dict(dense=(1250, 6000, 3.2, 0.8), tones=[(610, 1), (1010, .6), (1690, .4), (2830, .15)], turns=9, share=0.75, contact=0.00025)


def canes(t, times, size=1.0):
    """Hollow canes that knock against each other, each with its own tone."""
    loud = [1, *t.between(.3, .7, len(times) - 1)]
    return t.lay([(at, amount * strike(t, **CANE, size=size * one)) for at, amount, one in zip(times, loud, t.octaves(.75, 1.25, len(times)))])


@makes(4)
def bamboo_step(t):
    return mix(full(canes(t, [0, t.between(.025, .05), t.between(.07, .1)])), .35 * weight(t, .014, 185), .05 * full(grains(t, under(t, 14), (1500, 5000), 1.4, hard=True)))


@makes(3)
def bamboo_dig(t):
    hollow = canes(t, [0, t.between(.024, .048), t.between(.09, .13)], 1.12)
    return mix(.52 * full(hollow), split(t, (950, 4200)), .3 * weight(t, .018, 170))


@makes(4)
def cloth_step(t):
    return mix(full(burst(t, .16, {100: (1, .020), 200: (.9, .022), 400: (.4, .018), 800: (.12, .014)}, .008)),
               .10 * full(rustle(t, t.between(0, .07, 12), (900, 3000), .014, 1.0)))


@makes(3)
def cloth_dig(t):
    return mix(full(burst(t, .26, {95: (1, .028), 200: (.95, .032), 400: (.5, .027), 800: (.2, .023)}, .007)),
               .2 * full(rustle(t, t.fading(26, .05), (800, 3200), .018, 1.0)))


@makes(4)
def bone_step(t):
    return mix(foot(t, lambda: strike(t, **BONE), .05, .5, 3500), later(.35 * strike(t, **BONE, size=t.between(.75, .95)), t.between(.085, .115)), .25 * weight(t, .013, 180))


@makes(3)
def bone_dig(t):
    times = [0, *t.fading(6, .07, .03)]
    clatter = t.lay([(at, loud * strike(t, **BONE, size=size)) for at, loud, size in zip(times, [1, *t.between(.2, .6, 6)], [1.15, *t.octaves(.65, 1.2, 6)])])
    return mix(clatter, .64 * split(t, (1100, 4100)), .35 * weight(t, .02, 160))


# ---- Metal, glass and crystal ----

@makes(4)
def metal_step(t):
    return mix(foot(t, lambda: strike(t, **METAL), .064, .24, 1600), .55 * weight(t, .02, 130))


@makes(3)
def metal_dig(t):
    return mix(strike(t, **METAL, size=1.06), later(.25 * strike(t, **METAL, size=.8), t.between(.05, .09)), .16 * full(grains(t, t.fading(22, .02), (1400, 5000), 3, hard=True)),
               .7 * weight(t, .028, 115))


@makes(4)
def copper_step(t):
    return mix(foot(t, lambda: strike(t, **COPPER), .064, .22, 2500), .4 * weight(t, .017, 165))


@makes(3)
def copper_dig(t):
    return mix(strike(t, **COPPER, size=1.06), later(.3 * strike(t, **COPPER, size=.8), t.between(.05, .09)), .13 * full(grains(t, t.fading(20, .02), (1700, 5600), 3, hard=True)),
               .5 * weight(t, .022, 140))


@makes(4)
def glass_step(t):
    """The foot on it swallows most of the ringing."""
    muffled = dict(GLASS, turns=20, contact=.0004)
    return mix(foot(t, lambda: strike(t, **muffled, size=1.1), .062, .3, 3500), .5 * weight(t, .017, 170), .01 * hush(t, .13, 900, 4000),
               .07 * full(grains(t, t.fading(10, .03), (2200, 6500), 5, hard=True)))


@makes(3)
def glass_dig(t):
    """It cracks, and the pieces ring as they fall, the small ones high and short."""
    crack = snaps(t, t.fading(32, .009), (1250, 4900), 2.8, -5, wild=1.8)
    times = t.fading(71, .083, .011)
    # Small splinters keep a few high tones. Limit their spectrum before scaling it up.
    shard = dict(GLASS, dense=(1200, 5100, 3, .2), turns=67)
    pieces = t.lay([(at, loud * strike(t, **shard, size=size)) for at, loud, size in zip(times, t.between(.1, 1, len(times)), t.octaves(.31, .78, len(times)))])
    shatter = mix(.27 * strike(t, **GLASS), 1.12 * full(crack), .82 * full(fade(pieces, .22)), .48 * weight(t, .016, 170))
    return echo(t, shatter, .27, 3, 4900, .24)


def chime(t, freq, fall=0.14):
    """A crystal: a soft tone with a second one just beside it, so that it shimmers, and overtones that go at once."""
    tones = [(1, 1, 1), (1.004, .9, .6), (2.01, .5, .22), (2.76, .3, .2), (5.4, .12, .12)]
    return full(touch(body([(freq * times, fall * lasts, loud * t.pick((-1, 1))) for times, lasts, loud in tones]), .0006))


@makes(4)
def crystal_step(t):
    first = t.number - 1
    tap = foot(t, lambda: strike(t, **dict(GLASS, turns=20, contact=.0004), size=1.0), .058, .3, 3500)
    return mix(.75 * chime(t, SCALE[first], .05), later(.34 * chime(t, SCALE[first + t.pick((1, 2))], .045), t.between(.03, .055)), .6 * tap, .4 * weight(t, .014, 175))


@makes(3)
def crystal_dig(t):
    """A small cascade of them, over the crack that set it off."""
    notes, times = t.chance.permutation(len(SCALE))[:5], np.cumsum(np.append(0, t.octaves(.022, .1, 4)))
    cascade = t.lay([(at, loud * chime(t, SCALE[n] * (2 if i > 2 else 1), .055)) for i, (n, at, loud) in enumerate(zip(notes, times, (1, .65, .5, .22, .15)))])
    splinters = t.lay([(at, loud * strike(t, **GLASS, size=size)) for at, loud, size in zip(t.fading(9, .07, .006), t.between(.2, 1, 9), t.octaves(.35, .9, 9))])
    return mix(.8 * cascade, .45 * full(snaps(t, t.fading(16, .006), (1100, 3800), 2.5, -4, wild=2)), .5 * strike(t, **GLASS, size=.9), .4 * full(splinters), .45 * weight(t, .018, 160))


# ---- Soft and living things ----

def squash(t, freq, fall=0.04, drop=0.5):
    """Rubbery flesh: its tones sink as it gives way. There are several at once, so that none of them can sing."""
    at, out = clock(6 * fall), 0
    for ratio, loud in ((1, 1), (1.52, .7), (2.17, .45), (3.05, .22)):
        turns = np.cumsum(t.about(ratio * freq, .05) * (1 - drop * (1 - np.exp(-at / (.5 * fall))))) / RATE
        out = out + loud * np.sin(2 * np.pi * turns + t.between(0, 1)) * np.exp(-at / fall * ratio ** .5)
    return full(out * (1 - np.exp(-at / .003)))


@makes(4)
def fungus_step(t):
    """Rubbery flesh gives way, and springs back a little."""
    return mix(foot(t, lambda: sole(t, .4, 460, 1.4, .0018, .7, .018, 170), .062, .3), .55 * squash(t, 285, .022), .35 * full(grains(t, under(t, 50, .06, .008), (420, 1900), .9, .8, 3)))


@makes(3)
def fungus_dig(t):
    tear = rustle(t, t.fading(22, .04, .008), (450, 2000), .012, .8)
    return mix(squash(t, 235, .036), .7 * weight(t, .026, 150), .4 * full(grains(t, t.fading(60, .04), (300, 1700), 1)), .35 * full(tear))


@makes(4)
def moss_step(t):
    return mix(full(burst(t, .18, {115: (1, .021), 220: (.95, .023), 430: (.5, .019), 860: (.16, .015)}, .007)), later(.3 * weight(t, .018, 170), t.about(.062, .15)),
               .16 * full(rustle(t, under(t, 22, .06, .010), (650, 2600), .012, 1.0)), .14 * crowd(t, 420, 3000, 1.2, .8))


@makes(3)
def moss_dig(t):
    return mix(full(burst(t, .28, {100: (1, .032), 210: (.95, .035), 420: (.5, .03), 850: (.18, .025)}, .009)),
               .24 * full(rustle(t, t.fading(30, .055), (650, 2700), .018, 1.0)))


def squelch(t, seconds, start, end, late):
    """Wet mud gives way or lets go. It is a rough breath whose two tones slide from `start` to `end`, torn by threads
    of mud that snap, and loudest at the share `late` of its time. No bubbles: those would make water of it."""
    freq = bend(seconds, (0, start), (.5, (start * end) ** .5), (1, end))
    wet = t.noise(seconds) * np.clip(1 + .88 * t.wander(44, seconds) + .53 * t.wander(119, seconds), 0, None) ** 1.6
    breath = even(tone(wet, freq, .15 * freq) + .82 * tone(wet, 2.38 * freq, .36 * freq))
    threads = snaps(t, np.sort(seconds * t.chance.beta(2 * late, 2, 60)), (500, 2600), 1.2, -10, wild=2.2)
    return mix(shape(breath, (0, 0), (.12 * seconds, .5), (late * seconds, 1), (min(.97, late + .25) * seconds, .5), (seconds, 0)), 1.2 * full(threads))


@makes(4)
def mud_step(t):
    """The shoe slaps in, and the mud sucks at it as it comes out again."""
    slap = mix(.9 * full(burst(t, .2, {133: (1, .02), 266: (.8, .014), 532: (.5, .009), 1064: (.37, .008)}, .003)), .7 * weight(t, .02, 150))
    return mix(slap, .115 * squelch(t, .158, 1450, 587, .3), later(.27 * squelch(t, .104, 350, t.about(630, .1), .73), t.about(.07, .1)))


@makes(3)
def mud_dig(t):
    """A whole lump of it comes loose."""
    slap = mix(full(burst(t, .3, {112: (1, .028), 224: (.8, .02), 448: (.55, .013), 896: (.35, .011)}, .003)), .6 * weight(t, .027, 135))
    return mix(slap, .13 * squelch(t, .17, 960, 640, .3), later(.27 * squelch(t, .16, 235, t.about(690, .12), .8), t.about(.13, .12)))


@makes(4)
def sculk_step(t):
    """A strange skin: wet ticks, and a hollow somewhere below."""
    ticks = bubbles(t, under(t, 14, .062, .012), (1.3, 3.4), .35, .5, 1.6)
    hollow = touch(body([(t.about(131), .026, 1), (t.about(217), .022, .8), (t.about(351), .015, .55), (t.about(543), .010, .35)]), .004)
    return mix(foot(t, lambda: sole(t, .5, 560, 1.5, .0012, .6, .017, 165), .058, .3), .32 * full(ticks), .45 * full(hollow), .35 * full(grains(t, under(t, 50, .06, .008), (480, 2400), .9, .8, 3)))


@makes(3)
def sculk_dig(t):
    ticks = bubbles(t, tumble(t, 30, .19), (1.3, 4.2), .35, .5, 1.6)
    hollow = touch(body([(t.about(122), .036, 1), (t.about(201), .03, .8), (t.about(327), .022, .55), (t.about(507), .014, .35)]), .003)
    skin = rustle(t, tumble(t, 26, .16), (600, 2400), .012, 1.0)
    return mix(sole(t, .55, 400, 1.8, .0011, .7, .023, 150), .38 * full(ticks), .55 * full(hollow), .5 * full(grains(t, tumble(t, 110, .17), (400, 2400), 1.0, .8, 3)), .28 * full(skin))


@makes(4)
def coral_step(t):
    brittle = snaps(t, under(t, 30, .058, .007), (800, 2500), 2.2, -14, wild=2.6)
    return mix(foot(t, lambda: sole(t, .4, 700, 2, .0009, .35, .013, 190)), full(brittle), .3 * full(bubbles(t, t.fading(6, .04, .01), (1.8, 4), .7)))


@makes(3)
def coral_dig(t):
    brittle = snaps(t, tumble(t, 70, .17), (700, 2500), 2.3, -14, wild=2.8)
    return mix(sole(t, .5, 560, 2.4, .0007, .5, .018, 175), full(brittle), .35 * full(bubbles(t, t.fading(12, .07, .02), (1.8, 5), .7)), .35 * lumps(t, 6, .05, (800, 1900), 2.6))
