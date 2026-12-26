"""The monsters. Each sound is a warning first of all: one knows from behind and in the dark which of them it is.
Creepy, not disgusting."""
from bench import *  # noqa: F403
from materials import BONE, STONE, foot, lumps, sole
from player import flesh


# ---- Zombie ----

def moan(t, seconds, pitch, vowel, breath=0.9, creak=0.14, split=0.25, begins=0.45):
    """A slack throat that no one is in charge of. `vowel` goes from uh (0) to ah (1). From `begins` on, a share of the
    time, the folds lose their hold: the voice sinks into a dry `creak` of single uneven beats."""
    loose = bend(seconds, (0, 0), (begins, 0), (1, 1))
    folds = voice(t, pitch * (1 + .024 * t.wander(5, seconds)) * (1 - creak * loose), .56, .02 + .3 * creak * loose, split, breath, .08)
    size = t.about(1, .04)
    out = throat(folds, (size * (425 + 330 * vowel), 100, 1), (size * (920 + 320 * vowel), 180, .8), (size * 2500, 180, .15), (size * 3300, 450, .015))
    return low(out * (1 + .06 * t.wander(7, seconds)), 4000)


@makes(4)
def zombie_say(t):
    seconds, way = [(1.5, [(0, 76), (.3, 114), (.7, 96), (1, 66)]), (1.15, [(0, 114), (.35, 99), (1, 62)]), (1.8, [(0, 70), (.3, 82), (.58, 118), (1, 66)]),
                    (1.3, [(0, 92), (.2, 80), (.6, 111), (1, 64)])][t.number - 1]
    vowel = np.clip(.5 + .35 * t.wander(1.0, seconds), 0, 1)
    out = moan(t, seconds, t.about(1.12, .04) * bend(seconds, *way), vowel)
    return shape(out, (0, 0), (.2 * seconds, 1), (.6 * seconds, .9), (.85 * seconds, .5), (seconds, 0))


@makes(2)
def zombie_hurt(t):
    seconds = t.about(.55, .1)
    pitch = t.about(126) * bend(seconds, (0, .8), (.15, 1.15), (1, .7))
    out = moan(t, seconds, pitch, bend(seconds, (0, .3), (.2, 1), (1, .2)), 1.1, .3, .4, .3)
    return shape(out, (0, 0), (.025, 1), (.4 * seconds, .75), (seconds, 0))


@makes(1)
def zombie_death(t):
    """The voice sinks until only breath is left, and the body falls."""
    seconds = 1.45
    pitch = bend(seconds, (0, 112), (.15, 126), (.6, 84), (1, 62))
    out = moan(t, seconds, pitch, bend(seconds, (0, .6), (.2, .9), (1, .1)), bend(seconds, (0, .8), (.6, 1.4), (1, 3)), .45, .35, .3)
    return mix(shape(full(out), (0, 0), (.05, 1), (.6, .75), (1.44, 0)), later(.5 * flesh(t, .8, .032, 130, .6, .3), .98), later(.3 * flesh(t, .6, .02, 170, .6, .3), 1.1),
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
