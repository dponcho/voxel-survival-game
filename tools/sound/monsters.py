"""The monsters. Each sound is a warning first of all: one knows from behind and in the dark which of them it is.
Creepy, not disgusting."""
from bench import *  # noqa: F403
from materials import BONE, STONE, foot, lumps, sole
from player import flesh


# ---- Zombie ----

def corpse(t, pitch, vowel, rate, size=1.0, rasp=.7, split=.65, rough=.136):
    """A throat that nobody lives in any more. Its folds are slack: every second beat fails (`split`), and no two are
    alike (`rough`). Dead flesh above them slaps shut `rate` times a second and chops up what breath there is. Nothing
    in it is held or shaped, as a living voice is. `pitch`, `rate` and `vowel`, from uh (0) to ah (1), are curves."""
    seconds = len(pitch) / RATE
    folds = voice(t, pitch * (1 + .05 * t.wander(3.5, seconds) + .025 * t.wander(14, seconds)), .5, rough, split, .5 * rasp, .1)
    beats = slips(t, rate * (1 + .35 * t.wander(4, seconds)), .34)
    clap = clock(.05)
    flap = signal.fftconvolve(beats, np.exp(-clap / .0075) * (1 - np.exp(-clap / .0012)))[:len(pitch)]
    flap = np.clip(flap / np.percentile(flap, 98), 0, 1.6)
    air = band(t.noise(seconds), 180, 3600) * (.12 + flap)
    torn = np.tanh(2.75 * (even(folds) * (.52 + .64 * flap) + rasp * even(air)))
    first, second = (330 + 300 * vowel) / size, (820 + 330 * vowel) / size
    out = throat(torn, (first, 88, 1), (second, 128, .75), (2150 / size, 208, .19), (3000 / size, 336, .1))
    falters = np.clip(1 + .36 * t.wander(6.5, seconds), .15, None) * np.clip(1 + .8 * np.minimum(t.wander(2.6, seconds) + .1, 0), .08, None)
    return low(out * falters, 4600)


def undead(t, pitch, vowel, rate):
    """Two such throats at once. The second is almost an octave below and never in step: that is what no living thing does."""
    return mix(even(corpse(t, pitch, vowel, rate)), .52 * even(corpse(t, .55 * pitch * (1 + .03 * t.wander(2, len(pitch) / RATE)), vowel, .8 * rate, 1.18, .95, rough=.19)))


def last_breath(t, seconds, rate):
    """What air is left comes out over folds that only knock."""
    clap = clock(.06)
    knocks = signal.fftconvolve(slips(t, rate * bend(seconds, (0, 1.2), (1, .6)), .6), np.exp(-clap / .006) * (1 - np.exp(-clap / .0008)))[:samples(seconds)]
    air = band(t.noise(seconds), 150, 3000) * (.1 + knocks / np.percentile(knocks, 99))
    return shape(even(throat(air, (410, 190, 1), (1060, 260, .6), (2250, 500, .2))), (0, 0), (.16 * seconds, 1), (.6 * seconds, .6), (seconds, 0))


@makes(4)
def zombie_say(t):
    seconds, way, mouth = [(1.77, [(0, .85), (.25, 1.12), (.7, .95), (1, .7)], [(0, .1), (.35, .8), (1, .1)]), (1.38, [(0, 1.1), (.3, 1), (1, .66)], [(0, .7), (.5, .4), (1, .1)]),
                           (2.1, [(0, .8), (.35, .86), (.6, 1.18), (1, .72)], [(0, .1), (.6, .9), (1, .2)]), (1.55, [(0, .95), (.2, .82), (.6, 1.08), (1, .7)], [(0, .4), (.3, .1), (.65, .7), (1, .1)])][t.number - 1]
    out = undead(t, 67 * bend(seconds, *way), bend(seconds, *mouth), 27 * bend(seconds, (0, 1.1), (.5, 1), (1, .7)))
    return mix(shape(out, (0, 0), (.16 * seconds, .9), (.55 * seconds, 1), (.82 * seconds, .8), (seconds, 0)), later(.4 * last_breath(t, .75, 19), .72 * seconds))


@makes(2)
def zombie_hurt(t):
    seconds = t.about(.62, .1)
    out = undead(t, t.about(96) * bend(seconds, (0, .8), (.18, 1.15), (1, .62)), bend(seconds, (0, .3), (.22, 1), (1, .2)), 34 * bend(seconds, (0, 1.1), (1, .7)))
    return shape(out, (0, 0), (.03, 1), (.45 * seconds, .75), (seconds, 0))


@makes(1)
def zombie_death(t):
    """The throats sink until only breath is left, and the body falls."""
    seconds = 1.35
    out = undead(t, bend(seconds, (0, 82), (.15, 92), (.6, 60), (1, 42)), bend(seconds, (0, .6), (.2, .9), (1, .1)), 30 * bend(seconds, (0, 1.1), (1, .5)))
    return mix(shape(full(out), (0, 0), (.05, 1), (.6, .75), (seconds, 0)), later(.16 * last_breath(t, 1.0, 17), .85), later(.5 * flesh(t, .8, .032, 130, .6, .3), .98), later(.3 * flesh(t, .6, .02, 170, .6, .3), 1.1),
               later(.1 * full(rustle(t, t.fading(16, .06), (600, 2400), .018, 1.0)), .98))


@makes(4)
def zombie_step(t):
    """One foot is set down, the other is dragged after it."""
    length, start = t.between(.17, .23), t.between(.045, .07)
    path = start + length * np.sort(t.chance.beta(1.7, 1.9, 150))
    drag = mix(full(grains(t, path, (620, 3400), 1.0, .8, 2.5, hard=True)), .45 * full(rustle(t, path[::4], (500, 2200), .014, 1.0)))
    return mix(foot(t, lambda: sole(t, .5, 470, 1.5, .0014, .8, .019, 145), .05, .2), .42 * drag)


# ---- Skeleton ----

def bones(t, times, loud, pitch=(0.8, 1.35)):
    """Dry hollow bones that knock against each other, long ones low and short ones high."""
    dry = grains(t, np.sort(np.repeat(times, 3) + t.between(0, .012, 3 * len(times))), (1200, 5200), 1.2, hard=True)
    return mix(t.lay([(at, amount * strike(t, **BONE, size=1 / size)) for at, amount, size in zip(times, loud, t.octaves(*pitch, len(times)))]), .28 * full(dry))


@makes(4)
def skeleton_say(t):
    """Two to four quick rattles with short rests between them."""
    times, at = [], 0.0
    for count in ([5, 4, 6], [7, 5], [4, 3, 4, 5], [6, 8])[t.number - 1]:
        for _ in range(count):
            times.append(at)
            at += t.between(.02, .052)
        at += t.between(.055, .12)
    return bones(t, np.array(times), t.between(.4, 1, len(times)))


@makes(2)
def skeleton_hurt(t):
    times = np.append(0, t.fading(9, .07, .012))
    return mix(bones(t, times, [1, *t.between(.3, .8, 9)], (.65, 1.25)), .4 * full(snaps(t, t.fading(16, .006), (700, 2600), 2, -9, wild=2)), .4 * weight(t, .016, 190))


@makes(1)
def skeleton_death(t):
    """All of it comes down in a heap; a few bones still roll."""
    times = np.sort(np.concatenate([[0, .03, .05], t.fading(20, .13, .02), .38 + t.fading(16, .10), .8 + t.fading(6, .10)]))
    times = times[times < 1.25]
    loud = t.between(.35, 1, len(times)) * np.exp(-times / 1.0)
    thuds = t.lay([(at, loud * weight(t, .02, freq)) for at, loud, freq in ((.02, .5, 170), (.14, .7, 140), (.4, .45, 160))])
    return mix(bones(t, times, loud, (.55, 1.3)), .7 * thuds, .3 * full(snaps(t, times[times < .7], (600, 2200), 1.6, -10, wild=2)))


@makes(4)
def skeleton_step(t):
    """Bare bones of a foot: heel, ball, and the toes after them."""
    return mix(bones(t, np.array([0, t.between(.045, .065), t.between(.085, .11)]), [1, t.between(.35, .55), t.between(.2, .4)], (.75, 1.15)), .45 * weight(t, .013, 185))


# ---- Spider ----

def chitter(t, times, pitch=(1100, 2600), turns=2.2):
    """Small hard parts of a shell that tap together."""
    return grains(t, times, pitch, turns, .5, wild=.6, hard=True)


@makes(4)
def spider_say(t):
    """Air through narrow openings, chopped up by jaws that chatter some thirty times a second."""
    seconds = [.75, .6, .9, .68][t.number - 1]
    rate = t.about(34, .1) * bend(seconds, (0, .75), (.35, 1.15), (1, .7))
    turns = np.cumsum(rate * (1 + .15 * t.wander(9, seconds))) / RATE
    freq = bend(seconds, (0, 1550), (.3, t.about(2100)), (1, 1350))
    hiss = even(tone(t.noise(seconds), freq, .38 * freq) + .05 * high(t.noise(seconds), 4500)) * (.55 + .45 * np.sin(2 * np.pi * turns))
    taps = int(1.6 * turns[-1])
    times = np.searchsorted(turns, np.sort(t.chance.randint(1, int(turns[-1]), taps) + t.spread(.12, taps))) / RATE
    jaws = t.lay([(at, loud * strike(t, (1500 * size, 7000, 2.6, .4), contact=.0002)) for at, loud, size in zip(times, t.between(.4, 1, taps), t.octaves(.8, 1.5, taps))])
    whole = [(0, .15), (.09, .85), (.4 * seconds, 1), (.7 * seconds, .6), (seconds, 0)]
    return mix(.3 * shape(hiss, *whole), shape(full(jaws[:samples(seconds)]), *whole))


@makes(1)
def spider_death(t):
    """The air goes out of it, and its legs fold up."""
    seconds = .95
    hiss = even(tone(t.noise(seconds), bend(seconds, (0, 2600), (1, 700)), bend(seconds, (0, 1700), (1, 500)))) * (1 + .4 * t.wander(30, seconds))
    legs = chitter(t, np.sort(np.concatenate([t.fading(18, .13), .42 + t.fading(12, .11)])), (800, 2600))
    return mix(.2 * shape(hiss, (0, .3), (.04, 1), (.4, .45), (.94, 0)), .75 * full(legs), .4 * weight(t, .018, 170), later(.45 * weight(t, .024, 140), .46))


@makes(4)
def spider_step(t):
    """Eight feet, each no more than a tap."""
    times = np.sort(np.append(0, t.between(.012, .15, 8)))
    feet = t.lay([(at, loud * strike(t, (900 * size, 6000, 1.6, .5), contact=.0004)) for at, loud, size in zip(times, t.between(.3, 1, 9), t.octaves(.8, 1.9, 9))])
    return mix(full(feet), .3 * weight(t, .012, 210), .12 * full(grains(t, t.between(0, .16, 26), (1300, 4800), 1, hard=True)))


# ---- Smoulder: a walking heap of stones with embers inside ----

@makes(1)
def smoulder_fuse(t):
    """It is about to burst. Everything swells and rises, most of all in the last fifth of a second."""
    seconds = 1.5
    swell = bend(seconds, (0, .11), (.3, .2), (.6, .42), (.84, .68), (.97, 1), (1, .95))
    freq = bend(seconds, (0, 740), (.55, 1250), (.85, 2500), (1, 3350))
    hiss = even(tone(t.noise(seconds), freq, .74 * freq) + .07 * high(t.noise(seconds), 5000))
    crackle = snaps(t, np.sort(seconds * t.between(0, .985, 150) ** .56), (675, 2700), 1.4, -6, wild=2.9)[:samples(seconds)]
    grind = grains(t, np.sort(seconds * t.between(0, .97, 134) ** .6), (190, 1100), 2.6, .5, 2)[:samples(seconds)]
    quake = even(band(t.noise(seconds), 60, 170)) * bend(seconds, (0, 0), (.5, .15), (.85, .5), (1, 1))
    return mix(.085 * hiss * swell, full(crackle * swell[:len(crackle)]), .4 * full(grind * swell[:len(grind)]), .1 * quake)


@makes(2)
def smoulder_hurt(t):
    """A stone cracks, and embers fly out of the gap."""
    crack = snaps(t, t.fading(26, .005), (700, 3000), 2.2, -8, wild=2)
    embers = snaps(t, .015 + t.chance.gamma(1.6, .045, 46), (900, 3600), 1.2, -9, wild=3)
    hiss = shape(even(band(t.noise(.34), 1100, 4200)), (0, 0), (.03, 1), (.12, .4), (.33, 0))
    return mix(strike(t, **STONE, size=1.3), .7 * full(crack), .5 * lumps(t, 4, .05, (450, 1100)), .5 * full(embers), .05 * hiss, .5 * weight(t, .024, 140))


@makes(1)
def smoulder_death(t):
    """The heap falls in on itself, and steam sighs out of it."""
    times = np.append(0, np.sort(np.concatenate([t.fading(9, .12, .04), .45 + t.fading(8, .13)])))
    stones = t.lay([(at, loud * np.exp(-at / .7) * strike(t, **STONE, size=size)) for at, loud, size in zip(times, t.between(.35, 1, 18), t.octaves(.9, 2.3, 18))])
    thuds = t.lay([(at, loud * weight(t, .03, freq)) for at, loud, freq in ((0, .7, 120), (.13, .6, 150), (.47, .7, 110), (.62, .4, 140))])
    seconds = 1.35
    steam = even(tone(t.noise(seconds), bend(seconds, (0, 2400), (1, 1100)), 1500)) * (1 + .25 * t.wander(18, seconds))
    return mix(full(stones), .8 * thuds, .45 * full(grains(t, times[t.chance.randint(18, size=200)] + t.chance.gamma(1.6, .02, 200), (420, 3200), 1.3, .8, 3, hard=True)),
               .085 * shape(steam, (0, 0), (.3, .1), (.55, 1), (.85, .4), (1.34, 0)))
