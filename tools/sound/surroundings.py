"""Fire, water, lava, explosions, caves and the five lands of the Nether."""
from bench import *  # noqa: F403
from materials import STONE, rubble


# ---- Single sounds ----

@makes(1)
def fizz(t):
    """Water dies on the hot rock: it boils off at once, and the crust cracks."""
    seconds = 1.0
    freq = bend(seconds, (0, 3000), (.35, 2300), (1, 1300))
    steam = even(tone(t.noise(seconds), freq, .9 * freq)) * np.clip(1 + .35 * t.wander(45, seconds) + .3 * t.wander(9, seconds), 0, None)
    boil = bubbles(t, t.fading(90, .16), (1.2, 4.5), .4, .6, 2)
    crust = snaps(t, t.fading(60, .16), (700, 3000), 1.4, -9, wild=2.8)
    return mix(.2 * shape(steam, (0, 0), (.012, 1), (.25, .55), (.6, .25), (.98, 0)), .4 * full(boil), .8 * full(crust), .3 * weight(t, .03, 170))


@makes(1)
def fire_out(t):
    """A flame is put out: one short breath of steam and a few last sparks."""
    seconds = .5
    freq = bend(seconds, (0, 2700), (1, 1000))
    steam = even(tone(t.noise(seconds), freq, .9 * freq)) * (1 + .3 * t.wander(40, seconds))
    return mix(.2 * shape(steam, (0, 0), (.012, 1), (.14, .45), (.49, 0)), .6 * full(snaps(t, t.fading(26, .08), (800, 3000), 1.2, -9, wild=2.6)), .35 * weight(t, .022, 150))


def gloop(t, freq, size=1.0):
    """A heavy bubble in something like porridge. It swells, its skin gives way with a wet smack, the hollow behind it
    closes with a gulp that climbs, and the mass falls back. A larger `size` takes longer."""
    swell, gives, falls = .19 * size, .1 * size, .11 * size
    n = samples(swell + gives + falls)
    whole, up = n / RATE, t.about(1.96, .14)
    path = freq * curve(n, (0, .8), (swell, 1), (swell + gives, up), (whole, 1.15 * up)) * (1 + .06 * t.wander(30, whole))
    turns = 2 * np.pi * np.cumsum(path) / RATE
    # The wall tears in several places. The pitch of the pocket is only clear for a moment.
    tear = even(tone(t.noise(whole), path, .48 * path)) + .4 * even(tone(t.noise(whole), 2.5 * path, path))
    hollow = (.88 * np.sin(turns) + .21 * np.sin(2 * turns) + .145 * tear) * np.clip(1 + .58 * t.wander(38, whole), 0, None)
    smack = burst(t, .12, {370: (1, .013), 814: (.7, .009), 1665: (.3, .006)}, .002)
    return mix(.85 * shape(hollow, (0, 0), (.55 * swell, .28), (swell, .5), (swell + .35 * gives, 1), (swell + gives, .6), (whole, 0)),
               later(.78 * full(smack), swell), later(.98 * weight(t, .035, max(70, .7 * freq)), swell + gives + .3 * falls))


@makes(3)
def lava_pop(t):
    spit = snaps(t, .19 + t.fading(16, .05), (500, 1900), 1.5, -10, wild=2.5)
    return mix(full(gloop(t, t.about(129), t.about(.94, .15))), .37 * full(spit))


@makes(3)
def explosion(t):
    """The air itself is pushed: a burst, a deep body that rolls off, and then earth and stones come down."""
    seconds = 2.2
    blast = burst(t, seconds, {50: (.6, .39), 100: (1, .31), 200: (.48, .14), 400: (.5, .085), 800: (.15, .2), 1600: (.36, .12), 3200: (.13, .07)}, .005)
    crack = snaps(t, t.fading(40, .006), (260, 1900), 2, -8, wild=1.5)
    roll = even(low(t.noise(seconds), 620)) * np.clip(.55 + .6 * t.wander(5, seconds), 0, None)
    debris = t.lay([(at + t.spread(.07), loud * rubble(t, .63)) for at, loud in ((.26, .87), (.51, 1), (.85, .55), (1.16, .27))])
    return mix(full(warm(3.5 * full(blast))), .18 * full(crack), .25 * shape(roll, (0, 0), (.12, 1), (.7, .4), (seconds, 0)), .24 * full(debris))


def flames(t, seconds=None):
    """The soft, unsteady flutter of the flames themselves, much fainter than what they burn."""
    flutter = even(band(t.noise(seconds), 45, 95)) * np.clip(.5 + .6 * t.wander(3, seconds), 0, None) ** 2
    roar = even(band(t.noise(seconds), 160, 1000)) * np.clip(.5 + .55 * t.wander(3, seconds), 0, None) ** 2
    return .045 * flutter + .026 * roar


@makes(3)
def furnace(t):
    """A fire behind iron: the box swallows the highs and hums along a little."""
    seconds = t.about(1.25, .1)
    inside = mix(2.2 * flames(t, seconds), crackle(t, 20, seconds * .92))[:samples(seconds)]
    box = mix(low(inside, 900), .5 * tone(inside, 240, 90), .4 * tone(inside, 560, 200), .16 * inside)
    return shape(box, (0, .25), (.1, 1), (.7 * seconds, .85), (seconds, 0))


@makes(2)
def dive(t):
    """The water closes over the ears: it grows dull, and air slips past."""
    seconds = .62
    freq = bend(seconds, (0, 1900), (.14, 800), (.45, 330), (1, 220))
    rush = even(tone(t.noise(seconds), freq, .9 * freq)) * (1 + .4 * t.wander(28, seconds))
    slaps = snaps(t, t.fading(9, .02), (700, 3000), 1.6, -11, wild=1.6)
    air = low(bubbles(t, .03 + t.fading(82, .114), (1.7, 9), .085, .5, 1.4), 1350)
    return mix(.23 * shape(rush, (0, 0), (.03, 1), (.2, .55), (.61, 0)), .6 * full(slaps), .63 * full(air), .55 * weight(t, .04, 110))


@makes(2)
def surface(t):
    """Up again: the water runs off, and the world becomes bright."""
    seconds = .6
    freq = bend(seconds, (0, 500), (.25, 1700), (1, 1500))
    rush = even(tone(t.noise(seconds), freq, .9 * freq)) * (1 + .4 * t.wander(28, seconds))
    slaps = snaps(t, .03 + t.fading(9, .035), (900, 3600), 1.6, -10, wild=1.6)
    hollow = bubbles(t, .03 + t.fading(18, .06), (1.2, 5), .14, .7, 1.7)
    drops = bubbles(t, np.sort(.05 + .5 * t.chance.beta(1.3, 2.2, 160)), (.65, 2.1), 1.2, .4, 2.2)
    return mix(.17 * shape(rush, (0, 0), (.12, 1), (.3, .4), (.59, 0)), .7 * full(slaps), .7 * full(hollow), .25 * full(drops), .25 * weight(t, .03, 150))


# ---- Loops ----

@makes(1, loop=4)
def fire(t):
    return flames(t) + crackle(t, 34) + .002 * even(band(t.noise(), 1500, 6000))


@makes(1, loop=8)
def lava(t):
    """One slow, thick gloop after the other, large ones deep and small ones higher, over a rumble far down. In between
    the mass turns over, and its crust breaks here and there."""
    once, times = t.once, t.strewn(2.4)
    times = np.append(times, times[::3] + t.between(.09, .28, len(times[::3])))  # Many come in pairs.
    small = t.between(0, 1, len(times))
    slow = t.lay([(at, t.between(.1, 1) * size ** .5 * gloop(once, freq, size * t.about(1, .15)))
                  for at, freq, size in zip(times, 55 * 4.45 ** small, 1.6 ** (1 - 2 * small))])
    rumble = even(band(t.noise(), 34, 101)) * np.clip(.6 + .5 * t.wander(1), .1, None)
    path = 435 * (1 + .35 * t.wander(1.66))
    turn = even(tone(t.noise() * np.clip(1 + .8 * t.wander(17), 0, None), path, .5 * path)) * np.clip(.4 + .8 * t.wander(2.2), 0, None) ** 1.5
    crust = full(snaps(t, t.strewn(14), (750, 3400), 1.5, -11))
    return low(full(slow) + .062 * rumble + .032 * turn + .13 * crust, 2200)


@makes(1, loop=6)
def water(t):
    """A small brook: over the stones it draws in air, and every bubble gives a short chirp on its way up."""
    runs = np.concatenate([start + np.sort(t.between(0, .35, t.chance.randint(3, 11))) for start in t.strewn(2.2)])
    small = bubbles(t, t.strewn(420), (.67, 3.8), .12, .3, 1.6)
    large = bubbles(t, runs, (1.6, 7.4), .13, .3, 1.4)
    rush = even(band(t.noise(), 430, 3500)) * (.78 + .22 * t.wander(2.5))
    return low(full(small) * (.56 + .16 * t.wander(1.1)) + .14 * full(large), 5600) + .14 * rush + .047 * even(band(t.noise(), 120, 420))


@makes(1, loop=10)
def underwater(t):
    """Pressure on the ears, water that shifts slowly, and now and then a string of air bubbles somewhere."""
    press = even(low(t.noise(), 130, 2)) * (.75 + .25 * t.wander(.6))
    drift = 210 * (1 + .45 * t.wander(.5))
    shift = even(tone(low(t.noise(), 600), drift, .5 * drift)) * np.clip(.5 + .6 * t.wander(.9), 0, None) ** 1.5
    strings = np.concatenate([start + np.cumsum(t.between(.03, .11, t.chance.randint(4, 12))) for start in t.strewn(.8)])
    return press + .75 * shift + .5 * full(low(bubbles(t, strings, (3.2, 10), .2, .6, 1.6), 800))


# ---- Caves ----

@makes(8, far=True)
def cave(t):
    """Never the same twice, uneasy, and never a jump scare."""
    return [draught, stone_falls, drops, groan, breath, trickle, hollow_tone, far_steps][t.number - 1](t)


def bed(t, seconds, pitch=260, loud=.012):
    """The air of a cave: without it the silence between two sounds would be too clean."""
    return loud * even(tone(t.noise(seconds), pitch * (1 + .3 * t.wander(.6, seconds)), .6 * pitch)) * curve(samples(seconds), (0, .3), (.6, 1), (.75 * seconds, .8), (seconds, 0))


def draught(t):
    """Air finds a way through the rock; the opening hums a little when it comes harder."""
    seconds = 5.0
    push = np.clip(.55 + .5 * t.wander(.5, seconds), .1, 1)
    freq = 250 * (1 + .55 * push + .08 * t.wander(1.7, seconds))
    wind = even(tone(t.noise(seconds), freq, 55)) * push + .7 * even(tone(t.noise(seconds), 2.03 * freq, 150)) * push ** 2 + .7 * even(low(t.noise(seconds), 170))
    return echo(t, shape(wind, (0, .05), (1.5, 1), (3.1, .75), (seconds, 0)), 2.5, 14, 1500, .5)[:samples(seconds + .9)]


def stone_falls(t):
    """A stone comes loose somewhere below, strikes, and rolls out."""
    falls = zip((.0, .47, .79, 1.0, 1.13, 1.22, 1.29), (1, .6, .42, .3, .22, .15, .1), t.octaves(.9, 1.35, 7))
    clacks = t.lay([(at, loud * mix(strike(t, **STONE, size=size), .5 * weight(t, .03, 130))) for at, loud, size in falls])
    return mix(echo(t, away(mix(clacks, .33 * rubble(t, 1.4)), 35), 3.0, 20, 1700, 1.5), bed(t, 4.2, 220, .012))


def drops(t):
    """Water falls into water: a small knock, and the bubble it takes along."""
    fall = t.lay([(at, loud * mix(full(bubble(size, .08)), .5 * strike(t, (1500, 7000, 1.2, .3), contact=.0003)))
                  for at, loud, size in ((0, 1, 2.3), (1.45, .55, 2.7), (1.58, .3, 1.7), (2.35, .8, 2.1))])
    return mix(echo(t, away(fall, 10), 2.4, 15, 2000, .8), bed(t, 4.6, 300, .012))


def groan(t):
    """Rock under strain: it holds, gives way by a hair, and holds again."""
    seconds = 3.6
    slip = slips(t, bend(seconds, (0, 16), (.4, 34), (.7, 24), (1, 11)), .9) * np.clip(.5 + .9 * t.wander(3, seconds), 0, None)
    strain = through(slip, [(93, .045, 1), (158, .04, 1), (251, .028, .8), (412, .018, .6), (670, .01, .35), (1060, .006, .18)])
    grind = rustle(t, t.between(0, 3.3, 260), (120, 950), .039, .75)
    rock = mix(full(low(strain, 1300)), .23 * full(grind))
    return echo(t, shape(rock, (0, .1), (1.0, 1), (2.2, .8), (seconds, 0)), 2.8, 18, 1000, .8)[:samples(5.3)]


def breath(t):
    """In, a pause, and out. It is only air."""
    seconds = 4.6
    loud = curve(samples(seconds), (0, .03), (.95, .8), (1.5, .06), (2.1, .08), (3.0, 1), (seconds, 0))
    open_ = curve(samples(seconds), (0, 1.25), (1.6, 1.35), (2.2, .9), (seconds, .75))
    air = throat(t.noise(seconds), (390 * open_, 110, 1), (930 * open_, 170, .5), (2300, 420, .05)) + .25 * throat(t.noise(seconds), (190 * open_, 90, 1))
    return echo(t, even(air) * loud * (1 + .15 * t.wander(12, seconds)), 2.0, 10, 1300, .6)[:samples(seconds + .7)]


def trickle(t):
    """A little water runs down a wall and gathers."""
    times = np.sort(np.concatenate([t.between(.0, 3.6, 210), t.between(1.1, 2.5, 310)]))
    run = mix(full(bubbles(t, times, (.86, 4.1), .13, .4, 1.7)), .075 * even(band(t.noise(3.8), 500, 2200)) * bend(3.8, (0, .2), (.45, 1), (1, 0)))
    return mix(echo(t, away(run, 14), 2.4, 13, 2000, 1.0), bed(t, 4.6, 240, .012))


def hollow_tone(t):
    """Wind over the mouth of a shaft: a tone that never quite forms."""
    seconds = 5.2
    push = np.clip(.5 + .6 * t.wander(.6, seconds), .08, None)
    out = sum(loud * even(tone(t.noise(seconds), freq * (1 + .02 * t.wander(1.1, seconds)), width)) * push ** power
              for freq, width, loud, power in ((104, 11, 1, 1), (157, 17, .6, 1.5), (209, 26, .3, 2), (420, 70, .1, 2)))
    return echo(t, shape(out + .25 * even(low(t.noise(seconds), 260)), (0, .04), (1.8, 1), (3.2, .85), (seconds, 0)), 2.4, 16, 900, .5)[:samples(seconds + .7)]


def far_steps(t):
    """Something moves over loose stones, or perhaps they only settle."""
    def tread():
        # A sole slides across the grit before the weight comes down on heel and toe.
        drag = rustle(t, t.chance.beta(2, 3, 120) * .42, (350, 2500), .021, .94)
        heel = low(strike(t, **STONE), 1900)
        return mix(.46 * full(drag), later(.39 * full(heel), .11), later(.76 * weight(t, .014, 190), .121),
                   later(.52 * weight(t, .014, 220), t.between(.17, .22)), later(.28 * rubble(t, .22), .14))

    slides = t.lay([(at, loud * tread()) for at, loud in ((.12, .58), (.8, .74), (1.39, 1), (2.55, .43))])
    return mix(echo(t, away(slides, 18), 1.7, 12, 1550, .63), bed(t, 4.7, 200, .034))


# ---- Portals ----

@makes(1, loop=10)
def portal(t):
    """The film hums, deep and a little out of tune. Something turns inside of it, once in five seconds and once in three
    and a bit, and embers crackle at its edge."""
    at, hum = clock(20), 0
    for freq, loud in ((98.0, 1), (98.5, .8), (146.8, .55), (147.6, .5), (196.4, .35), (294.1, .16)):
        hum = hum + loud * (1 + .35 * t.wander(.6)) * np.sin(2 * np.pi * round(freq * 10) / 10 * at + .5 * t.wander(1.5) + t.between(0, 6))
    turn = 2 * np.pi * at
    whirl = 0
    for rounds, middle, wide, loud in ((2, 420, .45, 1), (3, 690, .35, .6)):
        path = middle * (1 + wide * np.sin(turn * rounds / 10))
        whirl = whirl + loud * even(tone(t.noise(), path, .16 * path) + .5 * tone(t.noise(), 2.1 * path, .3 * path)) * (.55 + .45 * np.cos(turn * rounds / 10 + 1)) ** 1.5
    embers = full(snaps(t, t.strewn(5), (900, 3600), 1.2, -11, wild=4))
    return .5 * even(warm(even(hum), .8)) + .3 * whirl + .5 * embers


@makes(1)
def portal_light(t):
    """The frame catches: air is drawn in, and with a soft blow the film stands there and rings."""
    seconds = 1.7
    path = bend(seconds, (0, 260), (.3, 1500), (1, 500))
    draught = shape(even(tone(t.noise(seconds), path, .5 * path)), (0, 0), (.42, 1), (.5, .35), (1.2, .1), (seconds, 0))
    ring = 0
    for freq, loud, start in ((147, 1, 0), (220.5, .8, .02), (294.6, .6, .05), (441, .35, .09), (588, .2, .12)):
        ring = mix(np.zeros(1) + ring, later(loud * fade(np.sin(2 * np.pi * freq * clock(1.2) * (1 + .002 * t.wander(5, 1.2))), .34, .03), start))
    blow = full(burst(t, .8, {70: (.8, .12), 140: (1, .08), 280: (.6, .05), 560: (.3, .03)}, .006))
    sparks = snaps(t, .44 + t.fading(40, .16), (900, 3800), 1.2, -10, wild=2.5)
    return echo(t, mix(.15 * draught, later(mix(.8 * blow, .5 * full(ring)), .43), .35 * full(sparks)), 1.2, 9, 2200, .25)[:samples(2.4)]


@makes(1)
def portal_pass(t):
    """Everything is pulled away, and somewhere else it comes to rest again."""
    seconds = 2.6
    path = bend(seconds, (0, 300), (.27, 1450), (.37, 280), (1, 170))
    pull = shape(even(tone(t.noise(seconds), path, .55 * path)) * (1 + .35 * t.wander(9, seconds)), (0, 0), (.69, 1), (.88, .28), (seconds, 0))
    # The hum folds down in pitch as the two sides meet.
    glide = np.cumsum(bend(seconds, (0, 147), (.23, 152), (.33, 67), (.62, 98))) / RATE * 2 * np.pi
    hum = shape(sum(loud * np.sin(times * glide + t.between(0, 6)) for times, loud in ((1, 1), (1.008, .8), (1.5, .5), (2.01, .35), (3, .15))), (0, 0), (.59, .7), (.87, 1), (seconds, 0))
    arrival = later(full(burst(t, 1.2, {66: (1, .22), 160: (.72, .14), 780: (.42, .1)}, .026)), .75)
    return echo(t, mix(.2 * pull, .18 * hum, .68 * arrival), 1.8, 14, 1700, .59)[:samples(3.2)]


# ---- The Nether ----

def distant_fire(t, seconds=None):
    return low(mix(2.5 * flames(t, seconds), crackle(t, 12, seconds)), 1300)


@makes(1, loop=12)
def nether_wastes(t):
    """Deep heat, and fires that burn far off."""
    rumble = even(band(t.noise(), 36, 110)) * np.clip(.65 + .45 * t.wander(.4), .1, None) ** 1.5
    heat = even(tone(t.noise(), 165 * (1 + .18 * t.wander(.35)), 60)) * np.clip(.5 + .55 * t.wander(.4), .05, None) ** 1.5
    crumble = echo(t, away(full(grains(t, t.strewn(3), (260, 1200), 1.5, .8, 4)), 20), 1.6, 16, 1100, 1)[:len(rumble)]
    return rumble + .5 * heat + .8 * even(distant_fire(t)) + 1.6 * crumble + 1.1 * far_bursts(t, ((4.1, 1), (9.7, .6)))


@makes(2, far=True)
def nether_wastes_far(t):
    """Something bursts beyond the horizon; or lava heaves, slow and heavy."""
    if t.number == 1:
        boom = mix(full(burst(t, 2.2, {50: (.8, .5), 100: (1, .42), 200: (.6, .26), 420: (.3, .16), 850: (.1, .1)}, .03)),
                   later(.24 * rubble(t, 1.7), .35))
        return echo(t, away(boom, 40), 2.4, 30, 900, .7)[:samples(3.6)]
    heaves = t.lay([(at, loud * gloop(t, freq, size)) for at, loud, freq, size in ((0, 1, 72, 1.5), (.55, .55, 104, 1.1), (.95, .85, 62, 1.6), (1.7, .4, 125, .9))])
    return echo(t, away(full(heaves), 26), 2.0, 25, 900, .7)[:samples(3.3)]


def breathing(t, rounds, seconds):
    """In and out, this many times in the loop."""
    turn = 2 * np.pi * rounds * clock(2 * seconds) / seconds
    return np.clip(np.sin(turn), 0, 1) ** 1.5, np.clip(-np.sin(turn), 0, 1) ** 2


@makes(1, loop=12)
def crimson_forest(t):
    """Warm and close. Something large breathes in its sleep, and small things tick in the dark."""
    in_, out = breathing(t, 3, 12)
    wide = 1 + .1 * t.wander(1.5)
    air = .55 * even(throat(t.noise(), (430 * wide, 150, 1), (1080 * wide, 260, .35))) * in_ + even(throat(t.noise(), (260 * wide, 100, 1), (640 * wide, 170, .35))) * out
    close = even(band(t.noise(), 70, 210)) * (.75 + .25 * t.wander(.5))
    ticks = snaps(t, np.sort(np.concatenate([start + np.cumsum(t.between(.04, .1, t.chance.randint(2, 6))) for start in t.strewn(.9)])), (800, 2400), 1.6, -12, wild=1.6)
    return .55 * close + .5 * air + 1.6 * echo(t, full(ticks), .9, 6, 1600, .5)[:len(air)]


@makes(2, far=True)
def crimson_forest_far(t):
    """A call from something large that does not mean us."""
    seconds, way = ((2.9, [(0, 82), (.35, 112), (.6, 104), (1, 70)]), (2.5, [(0, 96), (.2, 78), (.55, 88), (1, 58)]))[t.number - 1]
    folds = voice(t, bend(seconds, *way) * (1 + .02 * t.wander(3, seconds)), .7, .04, .3, .5, .1)
    call = throat(folds, (bend(seconds, (0, 300), (.45, 470), (1, 280)), 85, 1), (bend(seconds, (0, 760), (.45, 960), (1, 700)), 150, .4), (2300, 400, .04))
    return echo(t, away(shape(full(call), (0, .02), (.8, 1), (1.5, .7), (seconds, 0)), 35), 1.8, 18, 1000, .9)[:samples(seconds + .8)]


@makes(1, loop=12)
def warped_forest(t):
    """Tones that drift past each other, slightly out of tune. A warm breeze moves between the caps, something hollow
    howls along with it, and now and then small things trill in the distance. Nothing drips: there is no water here."""
    at, out = clock(24), 0
    for freq, loud in ((146.8, .8), (147.25, .7), (220.0, .8), (220.6, .6), (277.2, .3), (329.6, .5), (330.4, .4), (493.9, .22), (494.7, .16)):
        slow = np.clip(.4 + .75 * t.wander(.3), 0, None)
        out = out + loud * slow * np.sin(2 * np.pi * round(freq * 12) / 12 * at + .8 * t.wander(1.2) + t.between(0, 6))
    path = 350 * (1 + .4 * t.wander(.15))
    breeze = even(tone(t.noise(), path, .69 * path)) * np.clip(.4 + .7 * t.wander(.2), 0, None) ** 1.5
    path = 293 * (1 + .225 * t.wander(.35))
    howl = even(tone(t.noise(), path, 26) + .5 * tone(t.noise(), 2.02 * path, 60)) * np.clip(.35 + .8 * t.wander(.3), 0, None) ** 2
    trill = even(tone(t.noise(), 1240, 90)) * np.clip(np.sin(2 * np.pi * 27 * at), 0, 1) ** 2 * np.clip(-.35 + 1.2 * t.wander(.7), 0, None)
    in_, out_ = breathing(t, 3, 12)
    path = 178 * (1 + .12 * t.wander(1.2))
    sigh = even(throat(t.noise(), (path, .35 * path, 1), (2.5 * path, .5 * path, .4))) * (.6 * in_ + out_)
    glass = even(tone(t.noise(), 2490 * (1 + .02 * t.wander(3)), 40)) * np.clip(-.1 + .9 * t.wander(.6), 0, None) ** 2
    far = echo(t, .6 * howl + .25 * trill, 1.7, 14, 1500, .8)[:len(at)]
    return .36 * even(out) + .45 * breeze + far + .3 * sigh + .06 * glass + .2 * even(band(t.noise(), 80, 260))


@makes(2, far=True)
def warped_forest_far(t):
    """Three soft tones, like someone who has almost forgotten a tune."""
    notes = ((293.7, 440.0, 392.0), (329.6, 246.9, 370.0))[t.number - 1]
    out = 0
    for at, loud, freq in zip((0, .55, 1.2), (1, .75, .5), notes):
        sway = freq * bend(1.3, (0, .965), (.4, 1), (1, 1.015)) * (1 + .003 * t.wander(6, 1.3))
        ring = sum(share * np.sin(2 * np.pi * np.cumsum(times * sway) / RATE + t.between(0, 6)) for times, share in ((1, 1), (1.006, .6), (2.01, .14)))
        out = mix(later(loud * shape(full(ring), (0, .01), (.22, 1), (.6, .5), (1.3, 0)), at), np.zeros(1) + out)
    air = shape(even(tone(t.noise(2.6), 700, 260)), (0, .1), (.8, 1), (2.6, 0))
    return echo(t, mix(out, .05 * air), 2.2, 14, 1600, .9)[:samples(3.5)]


@makes(1, loop=12)
def soul_valley(t):
    """Slow dark wind, and voices almost in it: vowels that open, sink and are gone before one is sure."""
    push = np.clip(.5 + .55 * t.wander(.3), .08, None) ** 1.4
    wind = even(tone(t.noise(), 150 * (1 + .3 * t.wander(.3)), 40)) * push + .2 * even(low(t.noise(), 110))
    out = 0
    for low_, high_, start in ((390, 800, 0), (510, 1020, 1.9), (330, 1260, 3.8)):
        sings = np.clip(np.sin(2 * np.pi * (clock(24) - start) / 6) , 0, 1) ** 3 * np.clip(.55 + .6 * t.wander(.5), 0, None)
        sink = 1 + .16 * np.cos(2 * np.pi * (clock(24) - start) / 6) + .05 * t.wander(1.2)
        out = out + even(throat(t.noise(), (low_ * sink, 34, 1), (high_ * sink, 60, .5))) * sings
    return .45 * wind + .62 * echo(t, out, 1.6, 14, 1500, .5)[:len(wind)]


@makes(2, far=True)
def soul_valley_far(t):
    """Almost a word."""
    seconds, vowel = ((3.0, [(0, 430), (.35, 590), (.6, 480), (1, 350)]), (2.6, [(0, 610), (.3, 420), (.7, 500), (1, 330)]))[t.number - 1]
    first = bend(seconds, *vowel)
    air = throat(t.noise(seconds), (first, 38, 1), (bend(seconds, (0, 2.0), (.5, 2.6), (1, 1.8)) * first, 70, .6), (2500, 300, .04))
    hum = throat(voice(t, bend(seconds, (0, 118), (.4, 132), (1, 98)), .75, .03, .1, .2), (first, 80, 1), (2 * first, 120, .3))
    return echo(t, shape(mix(even(air), .35 * even(hum)), (0, .02), (.9, 1), (1.6, .7), (seconds, 0)), 2.0, 18, 1300, .8)[:samples(seconds + .7)]


@makes(1, loop=12)
def basalt_deltas(t):
    """Ash drifts, now and then loose stones slide down a column, and far away the ground bursts open. The stones come
    in slides and not one by one, because single clicks with an echo sound like drops in a cave."""
    wind = even(tone(t.noise(), 128 * (1 + .22 * t.wander(.25)), 26)) * (.75 + .25 * t.wander(.3))
    ash = grains(t, t.strewn(60), (900, 3600), 1, .7, 3, hard=True)
    once = t.once
    slides = t.lay([(at, loud * rubble(once, once.between(.46, .8))) for at, loud in ((1.2, .7), (5.1, 1), (6.6, .5), (10.3, .8))])
    return .22 * wind + .5 * full(ash) + .72 * echo(t, away(slides, 18), 1.2, 12, 1700, .4)[:len(wind)] + 2.4 * far_bursts(t, ((2.7, 1), (3.3, .35), (8.4, .7)))


@makes(2, far=True)
def basalt_deltas_far(t):
    """A burst with stones coming down after it; or columns that shed a few pieces."""
    if t.number == 1:
        boom = mix(full(burst(t, 1.9, {50: (.7, .42), 100: (1, .34), 200: (.7, .22), 420: (.35, .14), 850: (.14, .09)}, .015)), later(.38 * rubble(t, 1.25), .3))
        return echo(t, away(boom, 32), 2.0, 25, 1100, .6)[:samples(3.2)]
    slides = t.lay([(at, loud * rubble(t, .76)) for at, loud in ((0, 1), (.25, .7), (.78, .91), (1.34, .46))])
    return mix(echo(t, away(slides, 20), 2.2, 20, 1300, 1.0)[:samples(3.3)], bed(t, 3.1, 190, .026))


def crackle(t, rate, seconds=None):
    """Sap and air burst out of the wood: mostly faint ticks, now and then a run of them, and seldom a real snap."""
    runs = np.concatenate([start + t.chance.gamma(1.3, .012, t.chance.randint(1, 7)) for start in t.strewn(.075 * rate, seconds)])
    ticks = snaps(t, np.sort(np.concatenate([t.strewn(rate, seconds), runs])), (900, 4500), .8, -12, .7, 3)
    knots = snaps(t, t.strewn(max(1, .035 * rate), seconds), (300, 900), 2, -6, .8, 1.5)
    return mix(treble(full(ticks), 3200, -4), .33 * full(knots))


def far_bursts(t, times, seconds=1.6):
    """Something breaks open far away; only the low part of it arrives."""
    once = t.once
    return full(t.lay([(at, loud * full(burst(once, seconds, {50: (.8, .4), 100: (1, .33), 200: (.5, .2), 420: (.18, .1)}, .035))) for at, loud in times]))
