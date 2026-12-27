"""The guards of End cities. They are buds of stone with a light inside: stone grinds when their petals move, and what
is in there hums and chimes like a glass that somebody rubs."""
from bench import *  # noqa: F403
from materials import GLASS, STONE
from strangers import bowl, dust, grind


def rubbed(t, path, seconds, loud, rough=.5):
    """A wet finger runs around the rim of a glass: a tone that swells and trembles, and the skin that sticks and slips."""
    turn = 1 + .006 * t.wander(5, seconds)
    out = 0
    for times, share in ((1, 1), (2.32, .32), (4.25, .13)):
        for beside in (1, 1.0035):
            out = out + share * hum_of(path * times * beside * turn, seconds)
    skin = even(tone(t.noise(seconds), 2.32 * path, .5 * path)) * np.clip(.6 + .8 * t.wander(38, seconds), 0, None)
    return (even(out) + rough * .3 * skin) * loud * (1 + .22 * t.wander(6.5, seconds))


def hum_of(freq, seconds):
    return np.sin(2 * np.pi * np.cumsum(np.broadcast_to(freq, samples(seconds))) / RATE)


@makes(3)
def guard_say(t):
    """A question without words."""
    seconds, base, way = [(.95, 392, [(0, .96), (.35, 1), (.6, 1.13), (1, 1.12)]), (.7, 440, [(0, 1.04), (.4, 1), (1, .89)]), (1.2, 370, [(0, 1), (.3, 1.12), (.6, 1), (1, 1.2)])][t.number - 1]
    loud = bend(seconds, (0, 0), (.22, 1), (.55, .7), (.75, .9), (1, 0))
    return echo(t, rubbed(t, base * bend(seconds, *way), seconds, loud), .5, 6, 4200, .22)[:samples(seconds + .3)]


@makes(2)
def guard_hurt(t):
    """A chip flies off, and the light inside cries out."""
    seconds, base = ((.34, 830), (.4, 740))[t.number - 1]
    cry = rubbed(t, base * bend(seconds, (0, 1), (.15, 1.35), (1, .82)), seconds, bend(seconds, (0, 0), (.03, 1), (.5, .5), (1, 0)), .9)
    crack = mix(strike(t, **STONE, size=.8), .7 * full(snaps(t, t.fading(14, .008), (900, 3800), 1.8, -8, wild=1.6)))
    return mix(.8 * crack, .5 * full(cry), .3 * weight(t, .014, 190))


@makes(1)
def guard_death(t):
    """The petals fall one by one, and the light goes out."""
    cry = rubbed(t, 880 * bend(.3, (0, 1.2), (1, .8)), .3, bend(.3, (0, 0), (.05, 1), (1, 0)), .9)
    glass = 0
    for number, freq in enumerate((880, 740, 554)):
        glass = mix(np.zeros(1) + glass, later(.85 ** number * bowl(t, freq, .2, .9, .003), .1 + .19 * number))
    crack = full(snaps(t, np.sort(np.append(t.fading(26, .012), [0])), (900, 4200), 2.2, -6, wild=1.6))
    petals = 0
    for at, loud, count in ((.16, .7, 16), (.36, 1, 26), (.62, .6, 14), (.74, .35, 9)):  # Each of them breaks when it lands.
        petals = mix(np.zeros(1) + petals, later(loud * full(snaps(t, t.fading(count, .014), (800, 3600), 1.8, -8, wild=1.8)), at))
    return mix(.45 * full(cry), .9 * crack, .8 * full(petals), .4 * full(glass), .22 * dust(t, .3, 70, .22), later(.3 * weight(t, .02, 150), .36))


@makes(2)
def guard_open(t):
    """Stone slides over stone, and light comes out."""
    chime = later(.3 * bowl(t, (587, 659)[t.number - 1], .3, .9, .05), .14)
    return mix(.8 * grind(t, t.about(.34, .1), 120, (520, 3000)), chime, later(.35 * strike(t, **STONE, size=.7), .3))


@makes(2)
def guard_close(t):
    """The same the other way, and it ends with a clack."""
    at = t.about(.2, .06)
    clack = mix(strike(t, **STONE, size=1.05), .5 * full(snaps(t, t.fading(10, .005), (700, 3200), 1.6, -9, wild=1.5)))
    return mix(.6 * grind(t, at, 70, (520, 3000)), later(clack, at), later(.45 * weight(t, .02, 130), at))


@makes(2)
def guard_shoot(t):
    """The light gathers for a moment and leaps out."""
    seconds = .62
    top = (1568, 1397)[t.number - 1]
    path = bend(seconds, (0, .32 * top), (.18, top), (.45, .8 * top), (1, .52 * top))
    leap = rubbed(t, path, seconds, bend(seconds, (0, 0), (.14, .8), (.2, 1), (.5, .35), (1, 0)), 1.1)
    air = shape(even(tone(t.noise(seconds), 1.6 * path, .9 * path)), (0, 0), (.1, 1), (.2, .5), (seconds, 0))
    kick = later(mix(.7 * thump(170, .03, .002, 1.2), .4 * full(snaps(t, t.fading(12, .006), (900, 3600), 1.5, -8, wild=1.6))), .09)
    return mix(.6 * full(leap), .2 * air, .6 * kick, later(.2 * dust(t, 0, 40, .12, (3000, 8000)), .1))


@makes(2)
def spark_hit(t):
    """It strikes, and all of its light flies apart."""
    blow = full(burst(t, .4, {110: (.8, .05), 220: (1, .045), 440: (.7, .035), 900: (.4, .025), 1800: (.2, .02)}, .006))
    fizz = shape(even(high(t.noise(.4), 2600)), (0, 0), (.006, 1), (.09, .35), (.4, 0))
    ring = bowl(t, (988, 880)[t.number - 1], .14, .6, .002)
    return mix(.9 * blow, .16 * fizz, .4 * ring, .3 * dust(t, 0, 50, .1, (2800, 8000)))


@makes(2)
def spark_break(t):
    """Somebody hits it, and it bursts like a thin glass ball."""
    crack = full(snaps(t, np.sort(np.append(t.fading(26, .006), [0])), (1300, 5200), 2.6, -3, wild=1.8))
    times, sizes = np.append(0, t.fading(20, .05, .005)), t.octaves(.22, .7, 21)
    pieces = t.lay([(at, loud * np.exp(-at / .12) * strike(t, **GLASS, size=size)) for at, loud, size in zip(times, t.between(.1, 1, 21) ** 1.4, sizes)])
    return mix(.5 * crack, full(pieces), .3 * weight(t, .012, 210))
