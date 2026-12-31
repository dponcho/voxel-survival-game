#!/usr/bin/env python3
"""The one command for the sounds of the game. Everything in game/sound is synthesised by the scripts beside this one.

    make [NAME...]     makes sounds and writes them to game/sound; all of them without a name
    see NAME...        a picture of every variant: the waveform, and below it the frequencies over time
    check              goes through every file: format, loudness, start, end, loops, variants, and what is missing
    board FILE.html [NAME...]
                       one page to listen to everything, also on a phone, and to mark what does not fit; the sounds
                       that are named, those that need a listener most, are all that it shows at first

NAME is a sound (stone_step), a family (animals.py) or a pattern ('stone_*'). To add a sound, write a function with its
name into the file of its family, mark it with @makes(how many variants) and add it to the list below.
Needs numpy, scipy and Pillow; board also needs ffmpeg.
"""
import argparse
import fnmatch
import json
import os
import sys
import time
from pathlib import Path

os.environ.setdefault("OMP_NUM_THREADS", "1")  # More threads do not help with arrays this small.

import numpy as np  # noqa: E402

import animals  # noqa: E402, F401
import guards  # noqa: E402, F401
import materials  # noqa: E402, F401
import monsters  # noqa: E402, F401
import player  # noqa: E402, F401
import strangers  # noqa: E402, F401
import surroundings  # noqa: E402, F401
import things  # noqa: E402, F401
import villagers  # noqa: E402, F401
import qoa  # noqa: E402
from bench import FAR_LOUDNESS, LOUDNESS, PEAK, SOUNDS, Take, finish, loudness  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
FOLDER = ROOT / "game/sound"
WORK = ROOT / ".work/sound"

# What the game asks for: how many variants, and about how long the shortest and the longest may be.
MATERIALS = """stone deepslate soil gravel turf plant leaves sand snow wood bamboo cloth glass metal copper netherrack soul
basalt bone fungus moss mud crystal sculk coral nether_brick""".split()
LIST = {f"{name}_{what}": (count, shortest, longest) for name in MATERIALS for what, count, shortest, longest in (("step", 4, 0.1, 0.32), ("dig", 3, 0.13, 0.5))}
LIST.update({name: (int(count), float(shortest), float(longest)) for name, count, shortest, longest in (line.split() for line in """
cow_say 4 0.9 1.8
cow_hurt 2 0.3 1
cow_step 3 0.1 0.35
pig_say 3 0.3 0.8
pig_hurt 2 0.2 0.7
pig_step 3 0.08 0.3
sheep_say 3 0.6 1.1
sheep_step 3 0.08 0.3
hen_say 3 0.3 0.9
hen_hurt 2 0.15 0.6
hen_step 2 0.04 0.2
egg 1 0.05 0.3
zombie_say 4 1 2.3
zombie_hurt 2 0.3 0.9
zombie_death 1 0.8 2.2
zombie_step 4 0.15 0.5
skeleton_say 4 0.5 1
skeleton_hurt 2 0.2 0.6
skeleton_death 1 0.6 1.6
skeleton_step 4 0.08 0.35
spider_say 4 0.5 1
spider_death 1 0.5 1.4
spider_step 4 0.08 0.35
smoulder_fuse 1 1.5 1.5
smoulder_hurt 2 0.2 0.7
smoulder_death 1 0.7 1.8
walker_say 4 0.7 1.8
walker_hurt 2 0.3 1.2
walker_death 1 1 2.8
walker_stare 1 1.6 2.8
vanish 2 0.3 0.9
blaze_say 4 0.9 1.6
blaze_hurt 2 0.2 0.7
blaze_death 1 0.9 1.9
fireball 2 0.4 1
silverfish_say 3 0.25 0.7
silverfish_death 1 0.15 0.6
silverfish_step 3 0.05 0.25
guard_say 3 0.6 1.6
guard_hurt 2 0.2 0.7
guard_death 1 0.8 1.8
guard_open 2 0.3 1.2
guard_close 2 0.15 0.7
guard_shoot 2 0.4 0.9
spark_hit 2 0.2 0.8
spark_break 2 0.15 0.7
villager_say 5 0.4 1.3
villager_hurt 2 0.2 0.6
villager_death 1 0.7 1.6
hurt 3 0.12 0.3
hurt_fire 2 0.2 0.6
hurt_water 2 0.2 0.7
hurt_cold 2 0.2 0.6
hurt_thorn 2 0.12 0.45
fall_small 1 0.12 0.4
fall_big 1 0.2 0.6
death 1 0.6 1.1
eat 3 0.15 0.35
drink 2 0.15 0.6
burp 1 0.2 0.6
swim 4 0.4 0.75
splash 2 0.3 0.9
splash_big 1 0.5 1.7
swing 3 0.1 0.35
blow 3 0.1 0.35
blow_weak 3 0.06 0.25
blow_crit 2 0.12 0.45
blow_sprint 2 0.15 0.45
blow_sweep 2 0.2 0.6
pop 2 0.05 0.12
tool_break 1 0.15 0.6
wear_cloth 2 0.25 0.6
wear_iron 2 0.25 0.6
wear_gold 2 0.25 0.6
wear_diamond 2 0.25 0.6
bow 2 0.15 0.5
arrow_hit 3 0.1 0.4
shield 3 0.12 0.45
throw 2 0.1 0.35
bucket_fill 3 0.6 1.2
bucket_empty 2 0.3 0.9
bucket_fill_lava 2 0.5 1.3
bucket_empty_lava 2 0.5 1.3
milk 2 0.3 0.9
shears 2 0.15 0.5
dye 1 0.08 0.4
strike_flint 3 0.2 0.8
chest_open 3 0.5 0.9
chest_close 2 0.12 0.5
door_open 3 0.3 0.7
door_close 3 0.2 0.6
trapdoor_open 2 0.2 0.5
trapdoor_close 2 0.1 0.4
gate_open 2 0.25 0.6
gate_close 2 0.15 0.45
click 1 0.02 0.09
page 3 0.15 0.6
berries 2 0.1 0.4
fizz 1 0.8 1.7
fire_out 1 0.35 0.65
lava_pop 3 0.15 0.7
explosion 3 1.5 2.5
furnace 3 1 1.5
dive 2 0.3 1.5
surface 2 0.3 1.3
eye_throw 1 0.4 0.9
eye_break 1 0.4 1.6
frame_fill 2 0.4 1.6
end_portal_open 1 2 3.8
vault_open 1 0.4 1.2
vault_close 1 0.2 0.9
portal_light 1 1.2 2.6
portal_pass 1 2 3.4
rain 1 8 8
thunder 2 3 5
fire 1 4 4
lava 1 8 8
water 1 6 6
portal 1 10 10
underwater 1 10 10
cave 8 3 6
nether_wastes 1 12 12
crimson_forest 1 12 12
warped_forest 1 12 12
soul_valley 1 12 12
basalt_deltas 1 12 12
nether_wastes_far 2 2 4
crimson_forest_far 2 2 4
warped_forest_far 2 2 4
soul_valley_far 2 2 4
basalt_deltas_far 2 2 4
""".strip().splitlines())})


# ---- Files ----

def chosen(words):
    """The sounds that these words mean."""
    names = []
    for word in words:
        found = [name for name, recipe in SOUNDS.items() if recipe.family == word.removesuffix(".py") or fnmatch.fnmatch(name, word)]
        if not found:
            sys.exit(f"Nothing is called {word}. Families: " + " ".join(sorted({recipe.family + ".py" for recipe in SOUNDS.values()})))
        names += found
    return list(dict.fromkeys(names)) if words else list(SOUNDS)


def write(path, data):
    """In one step, so that the folder can be copied at any moment."""
    path.parent.mkdir(parents=True, exist_ok=True)
    half = path.with_name(f".{path.name}.half")
    half.write_bytes(data)
    half.replace(path)


def files_of(name):
    return sorted(FOLDER.glob(f"{name}_[0-9]*.qoa"), key=lambda path: int(path.stem.rsplit("_", 1)[1]))


def made(name, number):
    """One variant, as samples in 16 bits."""
    recipe = SOUNDS[name]
    x = finish(recipe.make(Take(name, number, recipe.loop)), recipe)
    return np.round(x * 32767).astype(np.int16)


# ---- Commands ----

def make(names):
    begun, sounds = time.time(), {}
    for name in names:
        since = time.time()
        for number in range(1, SOUNDS[name].count + 1):
            sounds[name, number] = made(name, number), SOUNDS[name].rate, bool(SOUNDS[name].loop)
        if time.time() - since > 4:
            print(f"{name} took {time.time() - since:.0f} s")
    for (name, number), data in zip(sounds, qoa.encode(list(sounds.values()))):
        write(FOLDER / f"{name}_{number}.qoa", data)
    listed = FOLDER / "sounds.json"
    table = json.loads(listed.read_text()) if listed.exists() else {}
    for name in names:
        longest = max(len(samples) / rate for (one, _), (samples, rate, _) in sounds.items() if one == name)
        table[name] = {"count": SOUNDS[name].count, "seconds": round(longest, 3), "loop": bool(SOUNDS[name].loop)}
    order = list(SOUNDS)
    table = {name: table[name] for name in sorted(table, key=lambda name: order.index(name) if name in order else 999) if name in SOUNDS}
    write(listed, ("{\n" + ",\n".join(f'  "{name}": {json.dumps(row)}' for name, row in table.items()) + "\n}\n").encode())
    for path in FOLDER.glob("*.qoa"):  # What no function makes any more.
        name, number = path.stem.rsplit("_", 1)
        if name not in SOUNDS or int(number) > SOUNDS[name].count:
            path.unlink()
    size = sum(path.stat().st_size for path in FOLDER.glob("*.qoa"))
    print(f"{len(sounds)} files in {time.time() - begun:.0f} s. {len(list(FOLDER.glob('*.qoa')))} in game/sound now, {size / 1e6:.2f} MB")


def read(name):
    return [(samples / 32768, rate) for samples, rate in qoa.decode([path.read_bytes() for path in files_of(name)])]


def see(names, out):
    import picture
    path = Path(out) if out else WORK / "see.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    image = picture.sheet([picture.row(name, read(name)) for name in names if files_of(name)])
    image.save(path)
    print(f"{path} ({image.width} x {image.height})")


def faults(name, sounds):
    """What is wrong with the files of one sound."""
    count, shortest, longest = LIST.get(name, (len(sounds), 0, 99))
    recipe = SOUNDS[name]
    if len(sounds) != count:
        yield f"{len(sounds)} variants instead of {count}"
    levels, lengths = [], []
    for number, (x, rate) in enumerate(sounds, 1):
        whole, loop = recipe.far or bool(recipe.loop), bool(recipe.loop)
        level, wanted, peak = loudness(x, rate, whole, loop), FAR_LOUDNESS if whole else LOUDNESS, np.abs(x).max()
        levels.append(level)
        lengths.append(len(x) / rate)
        if rate != recipe.rate:
            yield f"{number}: {rate} samples a second instead of {recipe.rate}"
        if abs(level - wanted) > 1 and not (level < wanted and peak > 10 ** ((PEAK - 0.4) / 20)):
            yield f"{number}: level {level:.1f} dB instead of {wanted:.0f}"
        if peak > 10 ** (-1.5 / 20):
            yield f"{number}: peak {20 * np.log10(peak):.1f} dB"
        if abs(x.mean()) > 0.002:
            yield f"{number}: off centre by {x.mean():.4f}"
        if not shortest * 0.95 <= len(x) / rate <= longest * 1.05:
            yield f"{number}: {len(x) / rate:.2f} s long"
        if loop:
            yield from (f"{number}: {fault}" for fault in seam(x, rate))
            continue
        begins = np.flatnonzero(np.abs(x) > 0.001)[0] / rate
        if begins > 0.005:
            yield f"{number}: begins after {1000 * begins:.0f} ms"
        if np.abs(x[-rate // 500:]).max() > 0.001:
            yield f"{number}: does not end in silence"
    if not recipe.far and max(levels) - min(levels) > 2:
        yield f"levels from {min(levels):.1f} to {max(levels):.1f} dB"
    if not recipe.far and max(lengths) > 2.2 * min(lengths):
        yield f"lengths from {min(lengths):.2f} to {max(lengths):.2f} s"
    for i in range(len(sounds)):
        for j in range(i):
            alike = likeness(sounds[i][0], sounds[j][0])
            if alike > 0.85:
                yield f"{j + 1} and {i + 1} are {100 * alike:.0f}% alike"


def likeness(a, b):
    """How well one waveform fits over the other at the best place: 1 is the same file."""
    size = len(a) + len(b)
    together = np.fft.irfft(np.fft.rfft(a, size) * np.conj(np.fft.rfft(b, size)), size)
    return np.abs(together).max() / np.sqrt((a ** 2).sum() * (b ** 2).sum())


def seam(x, rate):
    """Looks for a click, a gap or a swell where a loop's end meets its beginning, by comparing with the rest of it."""
    round_ = np.roll(x, len(x) // 2)  # The seam is in the middle now.
    middle = len(x) // 2
    jump, usual = abs(round_[middle] - round_[middle - 1]), np.abs(np.diff(round_))
    if jump > max(1.5 * np.quantile(usual, 0.999), 4 / 32768):
        yield f"jumps by {jump:.4f} at the seam"
    for name, sound, window in (("level", round_, rate // 5), ("sharpness", np.diff(round_, 2), rate // 200)):
        power = np.convolve(sound ** 2, np.ones(window) / window, "valid")
        here = power[middle - window // 2]
        lowest, highest = np.quantile(power, (0.002, 0.998))
        if not lowest / 1.3 <= here <= highest * 1.3:
            yield f"{name} at the seam {10 * np.log10(here / np.median(power)):+.1f} dB"


def check():
    wrong = 0
    missing = [name for name in LIST if name not in SOUNDS or not files_of(name)]
    listed = json.loads((FOLDER / "sounds.json").read_text())
    total, seconds = 0, 0
    for name in SOUNDS:
        paths = files_of(name)
        if not paths:
            continue
        try:
            sounds = read(name)
        except AssertionError as fault:
            print(f"{name}: {fault}")
            wrong += 1
            continue
        found = list(faults(name, sounds))
        row = {"count": len(paths), "seconds": round(max(len(x) / rate for x, rate in sounds), 3), "loop": bool(SOUNDS[name].loop)}
        if listed.get(name) != row:
            found.append(f"sounds.json says {listed.get(name)} instead of {row}")
        if name not in LIST:
            found.append("is not on the list")
        for fault in found:
            print(f"{name}: {fault}")
        wrong += len(found)
        total += len(paths)
        seconds += sum(len(x) / rate for x, rate in sounds)
    size = sum(path.stat().st_size for path in FOLDER.glob("*.qoa"))
    if missing:
        print(f"Missing: {' '.join(missing)}")
    print(f"{total} files, {seconds:.0f} s, {size / 1e6:.2f} MB, {wrong} faults, {len(missing)} of {len(LIST)} sounds missing")
    return 1 if wrong or missing else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("make").add_argument("names", nargs="*")
    one = commands.add_parser("see")
    one.add_argument("names", nargs="+")
    one.add_argument("--out")
    commands.add_parser("check")
    page = commands.add_parser("board")
    page.add_argument("file")
    page.add_argument("names", nargs="*")
    options = parser.parse_args()
    if options.command == "make":
        make(chosen(options.names))
    elif options.command == "see":
        see(chosen(options.names), options.out)
    elif options.command == "check":
        sys.exit(check())
    else:
        import board
        board.write_page(Path(options.file), {name: (SOUNDS[name], read(name)) for name in SOUNDS if files_of(name)}, set(chosen(options.names)) if options.names else set())


if __name__ == "__main__":
    main()
