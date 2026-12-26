"""Fire, water, lava, explosions, caves and the five lands of the Nether."""
from bench import *  # noqa: F403
from materials import STONE, lumps
from player import wash


# ---- Single sounds ----

@makes(1)
def fizz(t):
    seconds = 1.0
    hiss = tone(t.noise(seconds), bend(seconds, (0, 3200), (.4, 2300), (1, 1300)), 2600)
    return mix(.2 * shape(even(hiss) * (1 + .3 * t.wander(40, seconds)), (0, 0), (.015, 1), (.3, .5), (.98, 0)), .4 * full(bubbles(t, t.fading(60, .2), (1.4, 5), .5)),
               .4 * full(grains(t, t.fading(40, .15), (900, 3800), 1.6)))


@makes(1)
def fire_out(t):
    seconds = .5
    hiss = tone(t.noise(seconds), bend(seconds, (0, 2600), (1, 1000)), 2000)
    return mix(.22 * shape(even(hiss), (0, 0), (.012, 1), (.16, .4), (.49, 0)), .3 * full(grains(t, t.fading(20, .08), (900, 3500), 1.6)), .3 * thump(120, .03))


def blup(t, freq, seconds=.2):
    """A thick bubble bursts: its skin holds, gives way, and slaps back."""
    tone_ = np.sin(2 * np.pi * np.cumsum(freq * bend(seconds, (0, .8), (.5, 1.1), (1, 2))) / RATE)
    return mix(shape(tone_, (0, 0), (.3 * seconds, 1), (.6 * seconds, .6), (seconds, 0)), later(.3 * full(burst(t, .12, {240: (1, .016), 560: (.6, .013)}, .003)), .55 * seconds))


@makes(3)
def lava_pop(t):
    return mix(blup(t, t.about(112, .15), t.about(.22, .15)), .12 * full(grains(t, t.fading(14, .06, .1), (700, 2600), 1.5)))


@makes(3)
def explosion(t):
    """The air itself is pushed: a burst, a deep body that rolls off, and then earth and stones come down."""
    seconds = 2.2
    blast = burst(t, seconds, {50: (.6, .39), 100: (1, .31), 200: (.48, .14), 400: (.5, .085), 800: (.15, .2), 1600: (.36, .12), 3200: (.13, .07)}, .005)
    crack = snaps(t, t.fading(40, .006), (260, 1900), 2, -8, wild=1.5)
    roll = even(low(t.noise(seconds), 620)) * np.clip(.55 + .6 * t.wander(5, seconds), 0, None)
    times = .3 + t.chance.gamma(2.4, .21, 170)
    debris = mix(full(grains(t, times[times < 1.9], (260, 2200), 1.6, .9, 3)), 1.1 * lumps(t, 14, .3, (240, 900), 2, .38))
    return mix(full(warm(3.5 * full(blast))), .18 * full(crack), .25 * shape(roll, (0, 0), (.12, 1), (.7, .4), (seconds, 0)), .8 * low(full(debris), 2400))


def flames(t, seconds=None):
    """The soft, unsteady flutter of the flames themselves, much fainter than what they burn."""
    flutter = even(band(t.noise(seconds), 45, 95)) * np.clip(.5 + .6 * t.wander(3, seconds), 0, None) ** 2
    roar = even(band(t.noise(seconds), 160, 1000)) * np.clip(.5 + .55 * t.wander(3, seconds), 0, None) ** 2
    return .035 * flutter + .02 * roar


@makes(3)
def furnace(t):
    """A fire behind iron: the box swallows the highs and hums along a little."""
    seconds = t.about(1.25, .1)
    inside = mix(2.2 * flames(t, seconds), crackle(t, 20, seconds * .92))[:samples(seconds)]
    box = mix(low(inside, 900), .5 * tone(inside, 240, 90), .4 * tone(inside, 560, 200), .16 * inside)
    return shape(box, (0, .25), (.1, 1), (.7 * seconds, .85), (seconds, 0))


@makes(2)
def dive(t):
    """The water closes over the ears."""
    seconds = .6
    rush = wash(t, seconds, [(0, 1100), (.3, 420), (1, 220)], [(0, 0), (.06, 1), (.35, .5), (1, 0)], 1.2)
    return mix(.32 * rush, .7 * full(low(bubbles(t, t.fading(40, .13, .03), (3, 12), .6), 900)), .6 * thump(t.about(95), .05, .006))


@makes(2)
def surface(t):
    seconds = .55
    rush = wash(t, seconds, [(0, 300), (.4, 1200), (1, 900)], [(0, 0), (.25, 1), (.5, .5), (1, 0)], 1.3)
    return mix(.3 * rush, .8 * full(bubbles(t, t.fading(46, .13, .06), (1.5, 5), .6)))


# ---- Loops ----

@makes(1, loop=4)
def fire(t):
    return flames(t) + crackle(t, 34) + .002 * even(band(t.noise(), 1500, 6000))


@makes(1, loop=6)
def lava(t):
    deep = even(band(t.noise(), 30, 110)) * (.65 + .35 * t.wander(1.2)) ** 2
    slow = t.lay([(at, loud * blup(t, freq, span)) for at, loud, freq, span in
                  zip(t.strewn(3.2), t.between(.2, 1, 99), t.octaves(62, 150, 99), t.between(.2, .4, 99))])
    return deep + 1.6 * full(slow) + .12 * even(band(t.noise(), 200, 700)) * (.6 + .4 * t.wander(3)) + .25 * full(grains(t, t.strewn(5), (500, 1800), 1.4))


@makes(1, loop=6)
def water(t):
    """A small brook: over the stones it draws in air, and every bubble gives a short chirp on its way up."""
    runs = np.concatenate([start + np.sort(t.between(0, .35, t.chance.randint(3, 11))) for start in t.strewn(2.2)])
    small = bubbles(t, t.strewn(157), (.95, 4.4), .33, .3, 3.2)
    large = bubbles(t, runs, (1.4, 8.5), .5, .3, 1.5)
    rush = even(band(t.noise(), 480, 2400)) * (.7 + .3 * t.wander(2.5))
    return low(full(small) * np.clip(.65 + .5 * t.wander(1.1), .1, None) + .18 * full(large), 5600) + .085 * rush + .004 * even(band(t.noise(), 120, 420))


@makes(1, loop=10)
def underwater(t):
    press = even(low(t.noise(), 160)) * (.7 + .3 * t.wander(.7))
    slosh = even(band(t.noise(), 160, 480)) * (.5 + .5 * t.wander(1.3)) ** 2
    return press + .25 * slosh + .5 * full(low(bubbles(t, t.strewn(3), (4, 13), .5), 600))


# ---- Caves ----

@makes(8, far=True)
def cave(t):
    """Never the same twice, uneasy, and never a jump scare."""
    return [draught, stone_falls, drops, groan, breath, trickle, hollow_tone, far_steps][t.number - 1](t)


def bed(t, seconds, pitch=260, loud=.12):
    """The air of a cave: without it, silence between two sounds would be too clean."""
    return loud * shape(even(tone(t.noise(seconds), pitch * (1 + .3 * t.wander(.6, seconds)), .5 * pitch)), (0, 0), (.6, 1), (.75 * seconds, .8), (seconds, 0))


def draught(t):
    seconds = 5.0
    freq = 300 * (1 + .35 * t.wander(.7, seconds))
    wind = even(tone(t.noise(seconds), freq, 45)) + .7 * even(tone(t.noise(seconds), 2.02 * freq, 110)) + .6 * even(low(t.noise(seconds), 150))
    return echo(t, shape(wind, (0, 0), (1.6, 1), (3.0, .7), (seconds, 0)), 2.5, 14, 1500, .5)[:samples(seconds + 1)]


def stone_falls(t):
    clacks = t.lay([(at, loud * strike(t, **STONE)) for at, loud in zip((.25, .72, 1.02, 1.21, 1.33, 1.41), (1, .55, .4, .28, .2, .12))])
    return mix(echo(t, away(clacks, 40), 3.2, 20, 1600, 1.6), bed(t, 4.2, 220, .03))


def drops(t):
    fall = t.lay([(at, loud * full(bubble(size, .5))) for at, loud, size in ((.2, 1, 3.1), (1.5, .6, 3.6), (2.1, .8, 2.9))])
    return mix(echo(t, away(fall, 12), 3.0, 16, 2600, 1.4), bed(t, 5.0, 300, .025))


def groan(t):
    """Rock under strain."""
    seconds = 3.6
    slip = through(slips(t, bend(seconds, (0, 24), (.4, 41), (.7, 30), (1, 19)), .3), [(74, .09, 1), (131, .06, .8), (210, .04, .5), (345, .03, .25)])[:samples(seconds)]
    return echo(t, shape(full(low(slip, 500)), (0, 0), (1.0, 1), (2.2, .7), (seconds, 0)), 3, 18, 900, 1.0)[:samples(5.4)]


def breath(t):
    seconds = 4.6
    loud = curve(samples(seconds), (0, 0), (1.0, 1), (1.7, .1), (2.3, .15), (3.1, .8), (seconds, 0))
    air = throat(t.noise(seconds), (330 * (1 + .12 * t.wander(1, seconds)), 90, 1), (760, 160, .5), (1700, 400, .1))
    return echo(t, even(air) * loud, 2.2, 10, 1200, .7)[:samples(seconds + .8)]


def trickle(t):
    seconds = 4.4
    run = low(bubbles(t, np.sort(np.concatenate([t.between(.3, 3.6, 60), t.between(1.2, 2.4, 60)])), (1.8, 5), .4), 2600)
    return mix(echo(t, away(run, 25), 2.6, 14, 1800, 1.3), bed(t, seconds, 240, .02))


def hollow_tone(t):
    """Wind over the mouth of a shaft."""
    seconds = 5.2
    out = sum(loud * even(tone(t.noise(seconds), freq * (1 + .012 * t.wander(1.5, seconds)), width)) for freq, width, loud in ((117, 5, 1), (176, 8, .5), (351, 14, .16)))
    return echo(t, shape(out, (0, 0), (2.0, 1), (3.2, .8), (seconds, 0)), 2.5, 16, 900, .6)[:samples(seconds + .8)]


def far_steps(t):
    """Something moves, or perhaps only gravel settles."""
    slides = [(at, loud * full(grains(t, t.fading(50, .1), (300, 1600), 1.8))) for at, loud in ((.2, .6), (1.15, .8), (1.9, 1), (3.0, .35))]
    return mix(echo(t, away(t.lay(slides), 35), 2.8, 18, 1300, 1.5), bed(t, 4.8, 200, .03))


# ---- The Nether ----

def distant_fire(t, seconds=None):
    return low(mix(2.5 * flames(t, seconds), crackle(t, 12, seconds)), 1300)


@makes(1, loop=12)
def nether_wastes(t):
    rumble = even(band(t.noise(), 32, 95)) * (.7 + .3 * t.wander(.5)) ** 2
    heat = even(tone(t.noise(), 140 * (1 + .15 * t.wander(.4)), 40)) * (.55 + .45 * t.wander(.35)) ** 2
    return rumble + .55 * heat + .3 * even(distant_fire(t)) * (.6 + .4 * t.wander(.3))


@makes(2, far=True)
def nether_wastes_far(t):
    if t.number == 1:
        boom = burst(t, 2, {45: (1, .5), 95: (.8, .4), 200: (.4, .25), 420: (.15, .15)}, .06)
        return echo(t, away(full(boom), 60), 2.5, 30, 700, .8)[:samples(3.6)]
    pops = t.lay([(at, loud * blup(t, freq, .4)) for at, loud, freq in ((0, 1, 70), (.55, .6, 88), (.9, .8, 62), (1.6, .4, 95))])
    return echo(t, away(pops, 40), 2.2, 25, 700, .9)[:samples(3.4)]


def breathing(t, rounds, seconds):
    """In and out, this many times in the loop."""
    at = clock(2 * seconds)
    turn = 2 * np.pi * rounds * at / seconds
    return np.clip(np.sin(turn), 0, 1) ** 1.5, np.clip(-np.sin(turn), 0, 1) ** 2


@makes(1, loop=12)
def crimson_forest(t):
    in_, out = breathing(t, 3, 12)
    air = .5 * even(throat(t.noise(), (420, 140, 1), (1050, 260, .4))) * in_ + .8 * even(throat(t.noise(), (270, 100, 1), (720, 200, .35))) * out
    warmth = even(band(t.noise(), 60, 190)) * (.7 + .3 * t.wander(.6))
    ticks = low(grains(t, t.strewn(5), (700, 2200), 2.5, wild=2), 2400)
    return .8 * warmth + .55 * air + .6 * full(ticks) + .5 * full(low(bubbles(t, t.strewn(1.2), (6, 14), .6), 700))


@makes(2, far=True)
def crimson_forest_far(t):
    seconds = [3.0, 2.6][t.number - 1]
    pitch = [bend(seconds, (0, 72), (.4, 96), (1, 64)), bend(seconds, (0, 58), (.6, 70), (1, 50))][t.number - 1]
    call = throat(voice(t, pitch, .7, .04, .3, .4), (bend(seconds, (0, 300), (.5, 420), (1, 280)), 90, 1), (820, 160, .3))
    return echo(t, away(shape(full(call), (0, 0), (.9, 1), (1.6, .6), (seconds, 0)), 50), 2, 20, 700, 1.1)[:samples(seconds + .9)]


def turning(seconds, freq):
    """A frequency that fits a whole number of times into the loop."""
    return round(freq * seconds) / seconds


@makes(1, loop=12)
def warped_forest(t):
    """Tones that drift past each other, slightly out of tune."""
    at, out = clock(24), 0
    for freq, loud in ((146.8, 1), (147.3, .8), (220.0, .7), (220.6, .5), (329.6, .35), (330.4, .3), (493.9, .16)):
        out = out + loud * np.sin(2 * np.pi * turning(12, freq) * at + t.between(0, 6)) * (.5 + .5 * t.wander(.25))
    air = even(tone(t.noise(), 900 * (1 + .4 * t.wander(.3)), 420)) * (.5 + .5 * t.wander(.4)) ** 2
    drip = echo(t, full(low(bubbles(t, t.strewn(.6), (2.6, 6), .8), 2200)), 1.8, 10, 1800, 1.0)
    return .5 * out + .28 * air + .9 * drip[:len(air)]


@makes(2, far=True)
def warped_forest_far(t):
    seconds, notes = 2.6, ([293.7, 440, 392], [329.6, 246.9, 370])[t.number - 1]
    out = t.lay([(at, loud * shape(np.sin(2 * np.pi * np.cumsum(freq * bend(1.1, (0, .97), (.5, 1), (1, 1.02))) / RATE), (0, 0), (.3, 1), (1.1, 0))) for at, loud, freq in zip((0, .5, 1.1), (1, .7, .5), notes)])
    return echo(t, out, 2.2, 14, 1500, 1.1)[:samples(seconds + 1)]


@makes(1, loop=12)
def soul_valley(t):
    """Wind, and vowels almost in it."""
    gust = (.6 + .4 * t.wander(.35)) ** 1.5
    a, e = 1 + .35 * t.wander(.45), 1 + .3 * t.wander(.5)
    voices = throat(t.noise(), (430 * a, 60, 1), (940 * e, 90, .7), (2350, 260, .12))
    wind = even(tone(t.noise(), 210 * (1 + .4 * t.wander(.3)), 90)) + .5 * even(low(t.noise(), 120))
    return wind * gust + .6 * even(voices) * (.4 + .6 * t.wander(.3)) ** 2


@makes(2, far=True)
def soul_valley_far(t):
    seconds = [3.0, 2.6][t.number - 1]
    vowel = [((0, 420), (.5, 560), (1, 360)), ((0, 560), (.4, 400), (1, 330))][t.number - 1]
    air = throat(t.noise(seconds), (bend(seconds, *vowel), 45, 1), (2.1 * bend(seconds, *vowel), 80, .6), (2400, 300, .06))
    return echo(t, shape(even(air), (0, 0), (1.0, 1), (1.7, .7), (seconds, 0)), 2.2, 18, 1200, .9)[:samples(seconds + .8)]


@makes(1, loop=12)
def basalt_deltas(t):
    ash = even(band(t.noise(), 500, 2600)) * (.45 + .55 * t.wander(.5)) ** 2
    wind = even(tone(t.noise(), 170 * (1 + .35 * t.wander(.35)), 80)) * (.6 + .4 * t.wander(.4))
    clicks = t.lay([(at, loud ** 2 * strike(t, **STONE)) for at, loud in zip(t.strewn(1.6), t.between(.1, 1, 60))])
    bursts = t.lay([(at, full(burst(t, 1.4, {50: (1, .35), 110: (.8, .25), 260: (.3, .15)}, .03))) for at in (2.7, 8.4)])
    return .3 * ash + wind + .9 * echo(t, full(away(clicks, 20)), 1.4, 12, 1800, .8)[:len(ash)] + 1.6 * bursts


@makes(2, far=True)
def basalt_deltas_far(t):
    if t.number == 1:
        boom = burst(t, 1.8, {42: (1, .4), 90: (.9, .35), 210: (.5, .2), 480: (.2, .1)}, .02)
        return echo(t, away(mix(full(boom), .3 * full(grains(t, t.fading(60, .3, .2), (300, 1500), 1.6))), 45), 2.2, 25, 800, .7)[:samples(3.2)]
    clicks = t.lay([(at, loud * strike(t, **STONE)) for at, loud in zip(np.cumsum([0, .33, .24, .17, .3, .12, .1]), (1, .7, .6, .5, .5, .3, .2))])
    return mix(echo(t, away(clicks, 30), 2.4, 20, 1700, 1.3)[:samples(3.2)], bed(t, 3.0, 190, .03))


def crackle(t, rate, seconds=None):
    """Sap and air burst out of the wood: mostly faint ticks, now and then a run of them, and seldom a real snap."""
    runs = np.concatenate([start + t.chance.gamma(1.3, .012, t.chance.randint(1, 7)) for start in t.strewn(.075 * rate, seconds)])
    ticks = snaps(t, np.sort(np.concatenate([t.strewn(rate, seconds), runs])), (900, 4500), .8, -12, .7, 3)
    knots = snaps(t, t.strewn(max(1, .035 * rate), seconds), (300, 900), 2, -6, .8, 1.5)
    return mix(treble(full(ticks), 3200, -4), .45 * full(knots))
