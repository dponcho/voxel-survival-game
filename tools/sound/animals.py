"""The voices and steps of the animals: friendly, short and natural. The game plays calves and chicks higher and faster.

A voice is made as the animal makes it: folds in the throat that open and close, and a tube of flesh above them whose
length and opening decide the vowel. The numbers follow what such animals do: a cow hums with a closed mouth before
it opens it, a pig grunts in single slow puffs, a sheep's folds tremble a dozen times a second."""
from bench import *  # noqa: F403
from materials import tumble, under


# ---- Cow ----

def moo(t, seconds, pitch, opening, breath=0.01, rough=0.004):
    """`opening` is how far the mouth opens over time: closed is an m, open is something between o and u. The throat
    of a cow helps the second overtone most, which makes her sound hollow and large."""
    folds = voice(t, pitch * (1 + 0.009 * t.wander(4, seconds)), 0.7, rough, 0.08, breath)
    size = t.about(1, 0.03)
    out = throat(folds, (size * (225 + 130 * opening), 95, 1), (size * (710 + 270 * opening), 220, 0.15 + 1.35 * opening),
                 (size * 1640, 360, 0.08 + 1.2 * opening), (size * 2550, 350, 0.02 + 0.3 * opening))
    return low(out, 2700)


@makes(4)
def cow_say(t):
    seconds, way = [(1.35, [(0, .58), (.22, .97), (.5, 1.05), (.8, 1), (1, .55)]), (1.05, [(0, .7), (.18, 1.03), (.5, .99), (.78, .92), (1, .58)]),
                    (1.6, [(0, .56), (.3, .92), (.6, 1), (.84, 1.07), (1, .62)]), (1.2, [(0, .62), (.2, 1.05), (.45, .97), (.8, .94), (1, .52)])][t.number - 1]
    pitch = t.about(143, 0.05) * bend(seconds, *way)
    opening = bend(seconds, (0, 0), (.07, .05), (t.between(.22, .34), 1), (.78, .85), (1, .1))
    return shape(moo(t, seconds, pitch, opening), (0, 0), (.12 * seconds, .55), (t.between(.3, .45) * seconds, 1), (.75 * seconds, .85), (seconds, 0))


@makes(2)
def cow_hurt(t):
    """The same voice, higher and out of breath."""
    seconds = t.about(0.92, 0.05)
    pitch = t.about(182, .05) * bend(seconds, (0, .83), (.28, 1.08), (.6, 1), (1, .65))
    opening = bend(seconds, (0, .09), (.24, 1), (.7, .9), (1, .12))
    return shape(moo(t, seconds, pitch, opening, 0.1, 0.003), (0, 0), (.09 * seconds, .8), (.3 * seconds, 1), (.7 * seconds, .85), (seconds, 0))


def hoof(t, click, heavy, freq):
    """A hoof on earth: horn that knocks, short and dry, and ground that gives way a little."""
    knock = strike(t, (click, 5000, 2, .5), [(1.15 * click, 1), (1.95 * click, .5)], 4, .5, .001)
    return mix(.6 * knock, heavy * weight(t, .018, freq), .35 * full(grains(t, under(t, 50, .05, .007), (380, 2200), .9, .8, 3)))


@makes(3)
def cow_step(t):
    return mix(hoof(t, 430, .9, 135), later(.45 * hoof(t, 470, .8, 150), t.between(.055, .08)))


@makes(3)
def pig_step(t):
    return mix(hoof(t, 640, .6, 165), later(.4 * hoof(t, 700, .5, 180), t.between(.04, .06)))


@makes(3)
def sheep_step(t):
    return mix(hoof(t, 760, .55, 175), later(.35 * hoof(t, 830, .45, 190), t.between(.045, .065)))


# ---- Pig ----

def grunt(t, seconds, start, end, loud=1.0):
    """Single puffs of air, slow enough to be counted at first. Each sets the snout ringing."""
    pitch = bend(seconds, (0, t.about(start, .12)), (.45, 1.75 * start), (1, t.about(end, .12)))
    turns = np.cumsum(pitch * (1 + .08 * t.wander(50, seconds))) / RATE
    number, phase = turns.astype(int), turns % 1
    puff = np.exp(-phase / .23) * (1 - np.exp(-phase / .02)) * (1 + .4 * t.spread(1, number[-1] + 1)[number])
    air = np.diff(puff, prepend=0) * RATE / 940 + 1.4 * t.noise(seconds) * puff
    size = t.about(1, 0.04)
    snout = throat(air, (size * 395, 110, 1), (size * 995, 95, 1.7), (size * 1560, 240, .22), (size * 3500, 480, .4))
    return loud * shape(full(snout), (0, .02), (.6 * seconds, .7), (.85 * seconds, 1), (seconds, 0))


@makes(3)
def pig_say(t):
    """One to three grunts. The puffs come faster and stronger towards the end of each."""
    out, at = [], 0
    for seconds, loud in ([(.25, .8), (.3, 1)], [(.42, 1)], [(.16, .6), (.18, .75), (.27, 1)])[t.number - 1]:
        out.append((at, grunt(t, seconds, 25, 72, loud)))
        at += seconds + t.between(.05, .09)
    return low(t.lay(out), 6500)


@makes(2)
def pig_hurt(t):
    """A grunt that breaks into a squeal, rough and low in the throat, so that it is not shrill."""
    seconds = t.about(0.27, 0.08)
    pitch = t.about(281) * bend(seconds, (0, .5), (.22, 1.1), (.55, 1), (1, .95)) * (1 + .11 * t.wander(45, seconds))
    out = throat(voice(t, pitch, 0.75, 0.12, 0.6, 1.1), (518, 85, 1), (1460, 200, 1.4), (1870, 250, .1), (3500, 480, .32))
    squeal = shape(full(out), (0, 0), (.03, 1), (.55 * seconds, .8), (seconds, 0))
    return low(mix(grunt(t, .19, 38, 62, .85), later(squeal, .13)), 4800)


# ---- Sheep ----

@makes(3)
def sheep_say(t):
    """The tremor is in both the pitch and the strength, and never quite even."""
    seconds = [.85, .68, 1.0][t.number - 1]
    tremor = np.sin(2 * np.pi * np.cumsum(t.about(11.5, .08) * (1 + .15 * t.wander(5, seconds))) / RATE)
    pitch = t.about(164, .06) * bend(seconds, (0, .76), (.16, 1.02), (.6, 1), (1, .88)) * (1 + .012 * tremor + .008 * t.wander(9, seconds))
    folds = voice(t, pitch, 0.56, 0.013, 0.2, 0.09)
    opening, size = bend(seconds, (0, 0), (.08, 1), (.8, .95), (1, .5)), t.about(1, 0.035)
    out = throat(folds, (size * (330 + 350 * opening), 75, 1), (size * (1100 + 320 * opening), 200, .1 + 1.05 * opening),
                 (size * 2450, 480, .05 + 1.05 * opening), (size * 3400, 450, .03 * opening))
    steady = np.clip(np.arange(len(out)) / RATE / .12, 0, 1)
    return low(shape(out * (1 + .24 * tremor * steady), (0, 0), (.04, .6), (.2 * seconds, 1), (.7 * seconds, .75), (seconds, 0)), 4600)


# ---- Hen ----

def cluck(t, seconds, loud=1.0, up=1.0):
    """A hen's voice box lies deep in the breast. One narrow tone comes out, and every second turn of it is weaker."""
    up = up * t.about(1, .05)
    folds = voice(t, 504 * up * bend(seconds, (0, 1.08), (.38, 1), (1, .94)), 0.8, 0.014, 0.38, 0.75)
    glide = up ** .5 * bend(seconds, (0, .89), (.38, 1), (1, .91))
    out = throat(folds, (834 * glide, 75, 1), (2050 * glide, 170, .09), (2850, 260, .08))
    return loud * shape(full(out), (0, 0), (.36 * seconds, 1), (.66 * seconds, .7), (seconds, 0))


@makes(3)
def hen_say(t):
    out, at = [], 0
    for seconds, loud, up in ([(.08, .6, .95), (.09, .7, .98), (.2, 1, 1.22)], [(.09, .75, 1), (.24, 1, 1.26)],
                              [(.075, .5, .93), (.075, .6, .96), (.085, .7, 1), (.21, 1, 1.22)])[t.number - 1]:
        out.append((at, cluck(t, t.about(seconds, .08), loud, up)))
        at += seconds + t.between(.075, .13)
    return low(t.lay(out), 6000)


@makes(2)
def hen_hurt(t):
    flap = rustle(t, tumble(t, 16, .2, 3), (700, 2600), .016, 1.0, 1.5)
    return mix(low(cluck(t, t.about(0.24, 0.1), 1, 1.5), 5000), .14 * full(flap))


@makes(2)
def hen_step(t):
    """Three toes and a claw, and hardly any weight."""
    toes = t.lay([(at, loud * strike(t, (1200 * size, 7000, 1.6, .4), contact=.0004)) for at, loud, size in
                  zip((0, t.between(.009, .014), t.between(.024, .034)), (1, .7, .45), t.octaves(.8, 1.5, 3))])
    return mix(full(toes), .4 * weight(t, .009, 260), .2 * full(grains(t, t.fading(16, .012), (700, 3200), 1, hard=True)))


@makes(1)
def egg(t):
    return mix(full(bubble(7.5, 0.9)), 0.35 * full(burst(t, 0.1, {220: (1, .015), 500: (.5, .012)}, 0.003)))
