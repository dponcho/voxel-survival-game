#!/usr/bin/env python3
"""The one command for work on the looks of the game. docs/ART.md says how to go about it.

    find [TEXT]        where a picture is drawn, and which blocks use it; without a text, all files
    see NAME...        redraws every sheet and shows pictures, blocks, things or creatures, before and after
    land BIOME[,...]   a real piece of the world, as the game would draw it; several biomes as small pictures
    check              redraws every sheet and lists what differs from the last commit
    all                redraws every sheet

NAME is a picture (oak_bark), a block or thing (OAK_WOOD, STICK), a creature (cow) or a file (rock.py).
Needs Pillow and a C++ compiler, but neither the engine nor the game.
"""
import argparse
import ast
import hashlib
import io
import os
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

import lists

ROOT = lists.ROOT
HERE = Path(__file__).resolve().parent
ART = ROOT / "game/art"
WORK = ROOT / ".work/art"
PER_ROW, SIZE, ICON = 16, 16, 32
BACKDROP = (92, 104, 118)
SPECIES = ["cow", "pig", "sheep", "chicken", "zombie", "skeleton", "spider", "smoulder", "villager", "cave_spider", "ender_walker", "blaze", "charred_skeleton", "silverfish", "city_guard"]  # As in creatures.h.
OTHER_NAMES = {"hen": "chicken"}
# In the order in which they have to run: the icons show the blocks and things.
SCRIPTS = ["draw_blocks", "draw_creatures", "draw_items", "draw_specks", "draw_gauges", "draw_icons"]
SELDOM = ["draw_liquids", "draw_sky"]  # Only if they were changed. The first needs numpy, whose versions may round differently.
SHEETS = ["blocks", "creatures", "items", "icons", "bow", "cracks", "arm", "specks", "gauges", "figure", "flames", "frost", "water", "lava", "portal", "sky"]


# ---- Where everything is ----

class Index:
    """The pictures of blocks with the blocks that use them, and where each is drawn."""

    def __init__(self):
        self.blocks = lists.blocks()
        self.numbers = {row[0]: number for number, row in enumerate(self.blocks)}
        self.used_by = {}
        for row in self.blocks:
            for name in filter(None, row[4:]):
                self.used_by.setdefault(name, [])
                if row not in self.used_by[name]:
                    self.used_by[name].append(row)
        # Only where every block that shows it takes the colour of the biome.
        self.tints = {name: rows[0][3] if len({row[3] for row in rows}) == 1 else "PLAIN" for name, rows in self.used_by.items()}
        self.tiles = {name: number for number, name in enumerate(self.used_by)}
        self.things = {row[0]: number for number, row in enumerate(lists.things())}
        self.parts = {name.lower(): name for name, *_ in lists.parts()}
        self.lines = {}
        self.families = {}
        loose = []
        for folder, wanted in (("blocks", self.tiles), ("creatures", self.parts)):
            for path in sorted((HERE / folder).glob("[!_]*.py")):
                found, patterns = drawn_in(path, wanted)
                loose += [(path, wanted, *pattern) for pattern in patterns]
                if path.stem != "brush":
                    self.families[path.stem] = (path, list(found))
                for name, line in found.items():
                    self.lines[name] = f"{path.relative_to(ROOT)}:{line}"
        for path, wanted, text, line in loose:
            for name in wanted:
                if name not in self.lines and (text.startswith("_") and name.endswith(text) or text.endswith("_") and name.startswith(text)):
                    self.lines[name] = f"{path.relative_to(ROOT)}:{line}"
                    self.families[path.stem][1].append(name)


def drawn_in(path, wanted):
    """The names that a file draws, each with its line, and the ends of those that a loop makes up, such as f"{colour}_wool"."""
    found, patterns, tables = {}, [], {}
    for node in ast.parse(path.read_text(encoding="utf-8")).body:
        words = [(part.value, part.lineno) for part in ast.walk(node) if isinstance(part, ast.Constant) and isinstance(part.value, str)]
        if isinstance(node, ast.FunctionDef):
            for mark in node.decorator_list:
                kind = ast.unparse(mark)
                if kind == "draws":
                    found[node.name] = node.lineno
                elif kind == "draws_tall":
                    found[node.name + "_top"] = found[node.name + "_bottom"] = node.lineno
                elif isinstance(mark, ast.Call):
                    for arg in mark.args:
                        for name in tables[arg.value.id] if isinstance(arg, ast.Starred) else [arg.value]:
                            found[name.lower()] = node.lineno
        elif "DRAWINGS" in ast.unparse(node):
            for part in ast.walk(node):
                if isinstance(part, ast.keyword) and part.arg:
                    found.setdefault(part.arg, part.value.lineno)
                elif isinstance(part, ast.Subscript) and isinstance(part.ctx, ast.Store) and isinstance(part.slice, ast.Constant):
                    found[part.slice.value] = part.lineno
            patterns += [(text, node.lineno) for text, _ in words if re.fullmatch(r"_\w{3,}|\w{3,}_", text)]
        elif isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name):
            tables[node.targets[0].id] = [text for text, _ in words if text.lower() in wanted]
    return {name: line for name, line in found.items() if name in wanted}, patterns


# ---- Sheets, as they are and as they were ----

def git(*words):
    return subprocess.run(["git", "-C", str(ROOT), *words], capture_output=True)


def sheet_of(name, since=None):
    if since is None:
        return Image.open(ART / f"{name}.png").convert("RGBA")
    result = git("show", f"{since}:game/art/{name}.png")
    if result.returncode != 0:
        sys.exit(f"There is no {name}.png in {since}")
    return Image.open(io.BytesIO(result.stdout)).convert("RGBA")


def cell(sheet, number, size=SIZE):
    return sheet.crop((number % PER_ROW * size, number // PER_ROW * size, number % PER_ROW * size + size, number // PER_ROW * size + size))


def redraw():
    changed = [name for name in SELDOM if git("diff", "--quiet", "HEAD", "--", f"tools/art/{name}.py").returncode != 0]
    for script in SCRIPTS + changed:
        result = subprocess.run([sys.executable, str(HERE / f"{script}.py")], capture_output=True, text=True)
        if result.returncode != 0:
            lines = (result.stdout + result.stderr).strip().splitlines()
            sys.exit("\n".join([f"{script}.py fails:"] + [line for line in lines if "/tools/art/" in line][-3:] + lines[-1:]))


def looks(tile):
    """The mean colour, the contrast (how far the light spreads, of 255) and the noise: how much a pixel differs
    from the next, along rows or columns, whichever is calmer. Pure chance gives about 113%, clear shapes 30-85%."""
    pixels = [[tile.getpixel((x, y)) for x in range(tile.width)] for y in range(tile.height)]
    seen = [p for row in pixels for p in row if p[3] > 0]
    if not seen:
        return "empty"
    mean = "".join(f"{round(sum(p[i] for p in seen) / len(seen)):02x}" for i in range(3))
    light = {(x, y): 0.3 * p[0] + 0.59 * p[1] + 0.11 * p[2] for y, row in enumerate(pixels) for x, p in enumerate(row) if p[3] > 0}
    middle = sum(light.values()) / len(light)
    contrast = (sum((value - middle) ** 2 for value in light.values()) / len(light)) ** 0.5
    calmest = 9e9
    for i, j in ((1, 0), (0, 1)):
        steps = [abs(value - light[beside]) for (x, y), value in light.items() if (beside := ((x + i) % tile.width, (y + j) % tile.height)) in light]
        calmest = min(calmest, sum(steps) / max(1, len(steps)))
    return f"#{mean} contrast {contrast:.0f} noise {100 * calmest / max(contrast, 0.5):.0f}%"


# ---- The preview in space ----

def preview_of(since=None):
    """Compiles preview.cpp with the game's core, as it is or as it was. Gives the program."""
    WORK.mkdir(parents=True, exist_ok=True)
    if since and git("diff", "--quiet", since, "--", "native/sandbox_world/core").returncode == 0:
        since = None
    place = ROOT
    if since:
        place = WORK / ("core-" + git("rev-parse", since).stdout.decode().strip())
        if not place.exists():
            place.mkdir()
            packed = git("archive", since, "native/sandbox_world/core").stdout
            subprocess.run(["tar", "-x", "-C", str(place)], input=packed, check=True)
            (place / "tools/art").mkdir(parents=True)
        (place / "tools/art/preview.cpp").write_bytes((HERE / "preview.cpp").read_bytes())
    source = place / "tools/art/preview.cpp"
    key = hashlib.sha256()
    for path in [source, *sorted((place / "native/sandbox_world/core").glob("*.h"))]:
        key.update(path.read_bytes())
    program = WORK / f"preview-{key.hexdigest()[:16]}"
    if not program.exists():
        for old in WORK.glob("preview-*"):
            if len(list(WORK.glob("preview-*"))) > 3:
                old.unlink()
        result = subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O2", "-w", "-o", str(program), str(source)], capture_output=True, text=True)
        if result.returncode != 0:
            sys.exit("\n".join(line for line in result.stderr.splitlines() if "error" in line)[:2000])
    return program


def drawn_by_preview(wide, high, words, since, night, air, zenith):
    program = preview_of(since)
    with tempfile.TemporaryDirectory() as folder:
        sheets, out = Path(folder) / "sheets", Path(folder) / "out"
        with sheets.open("wb") as file:
            for image in (sheet_of("blocks", since), sheet_of("creatures", since), sheet_of("water", since).crop((0, 0, 128, 128)), sheet_of("lava", since).crop((0, 0, 128, 128))):
                file.write(struct.pack("<2i", *image.size) + image.tobytes())
        result = subprocess.run([str(program), str(sheets), str(out), str(wide), str(high), str(int(night)), air, zenith, *map(str, words)], capture_output=True, text=True)
        if result.returncode != 0:
            sys.exit(f"The preview fails ({result.returncode}): {result.stderr.strip()}")
        return out.read_bytes(), result.stdout.strip()


def picture_of(wide, high, words, since=None, night=False, air="5c6876", zenith="5c6876"):
    drawn, says = drawn_by_preview(wide, high, words, since, night, air, zenith)
    return Image.frombytes("RGB", (wide, high), drawn), says


def icons_of(numbers):
    """The icons of blocks that are more than a cube, drawn as the game would draw the blocks themselves."""
    drawn, _ = drawn_by_preview(ICON, ICON, ["icons", *numbers], None, False, "000000", "000000")
    sheet = Image.frombytes("RGBA", (PER_ROW * ICON, -(-len(numbers) // PER_ROW) * ICON), drawn)
    return [cell(sheet, place, ICON) for place in range(len(numbers))]


GROUND = {"CACTUS": "SAND", "WATER_PLANT": "SAND", "SPIKE": "DRIPSTONE", "SLAB": "SCULK", "TORCH": "OAK_PLANKS", "CHEST": "OAK_PLANKS", "BED": "OAK_PLANKS"}


def stand(index, row, across):
    """How a block is set up to be looked at: words for preview.cpp."""
    code, _, shape, *_ = row
    numbers = index.numbers

    def number(*names):
        return next((numbers[name] for name in names if name in numbers), numbers["STONE"])
    stem = re.sub(r"_(WEST|EAST|NORTH|SOUTH)$", "", code)
    if shape in ("CUBE", "LATTICE", "POWDER", "LIQUID"):
        return ["wall", numbers[code], 0, 0]
    if shape == "BED":
        colour = code.split("_BED_")[0]
        return ["bed", numbers[f"{colour}_BED_FOOT_NORTH"], numbers[f"{colour}_BED_HEAD_NORTH"], number(GROUND[shape])]
    if shape == "HANGING" or code.startswith("STALACTITE") or code == "LICHEN_ABOVE":
        return ["hangs", numbers[code], 0, number({"PROPAGULE": "MANGROVE_LEAVES", "WEEPING_VINES": "NETHER_ROCK", "HANGING_CRYSTALS": "AMETHYST"}.get(code, "STONE"))]
    if shape in ("VINE", "POD"):
        return ["front", numbers[stem + "_NORTH"], number("JUNGLE_WOOD") if shape == "POD" else number("STONE"), 0]
    if shape == "CHEST":
        return ["one", numbers["ENDER_CHEST_SOUTH" if row[0].startswith("ENDER") else "CHEST_SOUTH"], 0, number(GROUND[shape])]
    ground = GROUND.get(shape, "TURF")
    for start, under in (("CRIMSON", "CRIMSON_TURF"), ("WARPED", "WARPED_TURF"), ("NETHER", "WARPED_TURF"), ("TWISTING", "WARPED_TURF"), ("DEAD", "SAND"), ("CHORUS", "END_STONE"),
                         ("CRYSTALS", "AMETHYST"), ("SCULK", "STONE"), ("LICHEN", "STONE"), ("SOUL_FIRE", "SOUL_SOIL")):
        if code.startswith(start):
            ground = under
    return ["one" if shape in ("CACTUS", "TORCH", "STALK", "BRANCH") else "on", numbers[code], 0, number(ground)]


# ---- Commands ----

def find(index, text):
    if not text:
        for name, (path, drawn) in index.families.items():
            print(f"{path.relative_to(ROOT)} ({len(drawn)}): {path.read_text(encoding='utf-8').splitlines()[0].strip(chr(34))}")
        return
    text = text.lower()
    if text.endswith(".py") and text[:-3] in index.families:
        path, drawn = index.families[text[:-3]]
        sheet, numbers = sheet_of("blocks"), []
        for name in drawn:
            found = re.search(r"contrast (\d+) noise (\d+)", looks(tinted(cell(sheet, index.tiles[name]), index.tints[name]))) if name in index.tiles else None
            numbers.append(name + (f" {found[1]}/{found[2]}%" if found else ""))
        print(f"{path.relative_to(ROOT)} (contrast/noise): {', '.join(numbers)}")
        return
    sheet, count = sheet_of("blocks"), 0
    for name, rows in index.used_by.items():
        codes = [row[0] for row in rows]
        if text in name or any(text in row[0].lower() or text in row[1].lower() for row in rows):
            count += 1
            if count <= 30:
                more = f" and {len(codes) - 4} more" if len(codes) > 4 else ""
                print(f"{name}  {index.lines.get(name, '?')}  {rows[0][2]} {index.tints[name]}  {looks(tinted(cell(sheet, index.tiles[name]), index.tints[name]))}  {', '.join(codes[:4])}{more}")
    if count > 30:
        print(f"and {count - 30} more")
    for name in index.parts:
        if text in name:
            print(f"{name}  {index.lines.get(name, '?')}")
    things = [name for name in index.things if text in name.lower()]
    if things:
        print(f"tools/art/draw_items.py: {" ".join(things)}")


def resolve(index, names):
    """Pictures of blocks, blocks to stand, things and creatures that these names mean."""
    tiles, rows, things, species = [], [], [], []
    for name in names:
        low, code = OTHER_NAMES.get(name.lower(), name.lower()), name.upper()
        if low in SPECIES:
            species.append(SPECIES.index(low))
        elif low in index.tiles:
            tiles.append(low)
        elif code in index.numbers:
            row = index.blocks[index.numbers[code]]
            tiles += [tile for tile in dict.fromkeys(filter(None, row[4:]))]
            rows.append(row)
        elif code in index.things:
            things.append(code)
        elif low.removesuffix(".py") in index.families:
            path, drawn = index.families[low.removesuffix(".py")]
            kind = OTHER_NAMES.get(path.stem, path.stem)
            if kind in SPECIES:
                species.append(SPECIES.index(kind))
            elif path.parent.name == "creatures":
                sys.exit("See a creature instead: " + " ".join(SPECIES))
            tiles += [name for name in drawn if name in index.tiles]
        else:
            sys.exit(f"Nothing is called {name}. Try: art.py find {name}")
    tiles = list(dict.fromkeys(tiles))
    shown = {tile for row in rows for tile in row[4:]}
    for tile in tiles:
        if tile not in shown:
            row = index.used_by[tile][0]
            rows.append(row)
            shown.update(row[4:])
    seen = set()
    rows = [row for row in rows if not (row[0] in seen or seen.add(row[0]))]
    return tiles, rows, things, species


def tinted(tile, tint):
    colour = {"GRASS": (143, 187, 88), "LEAVES": (111, 162, 67), "WATER": (63, 116, 212)}.get(tint)
    if colour:
        tile = tile.copy()
        for x in range(SIZE):
            for y in range(SIZE):
                *rgb, alpha = tile.getpixel((x, y))
                if alpha == 255:
                    tile.putpixel((x, y), (*(round(a * b / 255) for a, b in zip(rgb, colour)), 255))
    return tile


def flat(tile, copies, zoom, is_plant):
    """Copies of a tile side by side, as on a wall."""
    side = SIZE * copies
    wall = Image.new("RGB", (side, side), BACKDROP)
    for x in range(copies):
        for y in range(copies):
            mask = tile.getchannel("A").point(lambda a: 255 if a > 127 or not is_plant else 0)
            wall.paste(tile.convert("RGB"), (x * SIZE, y * SIZE), mask)
    return wall.resize((side * zoom, side * zoom), Image.NEAREST)


def see(index, names, since, out):
    redraw()
    tiles, rows, things, species = resolve(index, names)
    before, after = sheet_of("blocks", since), sheet_of("blocks")
    old_places = places_in(since)
    many = len(tiles) > 12
    copies, zoom = (2, 2) if many else (3, 3)
    strips, changed_any = [], False
    cells = []
    for name in tiles:
        is_plant = 0 in cell(after, index.tiles[name]).getchannel("A").tobytes()
        new = tinted(cell(after, index.tiles[name]), index.tints[name])
        old = tinted(cell(before, old_places[name]), index.tints[name]) if name in old_places else None
        changed = old is not None and old.tobytes() != new.tobytes()
        changed_any = changed_any or changed
        pictures = [flat(tile, copies, zoom, is_plant) for tile in ([old] if changed else []) + [new]]
        cells.append((name, pictures))
        if not many or changed:
            print(f"{name}: {looks(new)}" + (f", before {looks(old)}" if changed else ""))
    if cells:
        strips.append(shelf(cells, 960))
    if rows and not many:
        across = 4 if len(rows) <= 3 else 2
        for start in range(0, len(rows), 6):
            words = ["stand", 8, across]
            for row in rows[start:start + 6]:
                words += stand(index, row, across)
            size = (min(960, 240 * len(rows[start:start + 6]) + 120), 250)
            for moment in ([since] if changed_any else []) + [None]:
                strips.append(titled(picture_of(*size, words, moment)[0], "before" if moment else "now"))
    if things:
        old_items, new_items = sheet_of("items", since), sheet_of("items")
        cells = []
        for code in things:
            old, new = (cell(sheet, index.things[code]) for sheet in (old_items, new_items))
            cells.append((code, [flat(tile, 1, 8, True) for tile in ([old] if old.tobytes() != new.tobytes() else []) + [new]]))
        strips.append(shelf(cells, 960))
    for start in range(0, len(species), 3):
        some = species[start:start + 3]
        words = ["stand", 8, 2]
        for which in some:
            words += ["creature", which]
        changed = sheet_of("creatures", since).tobytes() != sheet_of("creatures").tobytes() or git("diff", "--quiet", since, "--", "native/sandbox_world/core/figures.h").returncode != 0
        for moment in ([since] if changed else []) + [None]:
            strips.append(titled(picture_of(320 * len(some), 240, words, moment)[0], "before" if moment else "now"))
    save(strips, out)


def places_in(since):
    """The number of every picture in an older sheet, whose list may have been shorter."""
    if git("diff", "--quiet", since, "--", "native/sandbox_world/core/blocks.h").returncode == 0:
        return {name: number for number, name in enumerate(dict.fromkeys(name for row in lists.blocks() for name in row[4:] if name))}
    text = git("show", f"{since}:native/sandbox_world/core/blocks.h").stdout
    with tempfile.NamedTemporaryFile(suffix=".h", dir=lists.CORE) as file:
        file.write(text)
        file.flush()
        rows = [row[:7] for row in lists.read(Path(file.name).name, "CAIRN_BLOCKS", 10)]
    return {name: number for number, name in enumerate(dict.fromkeys(name for row in rows for name in row[4:] if name))}


def titled(image, text):
    ImageDraw.Draw(image).text((5, 3), text, fill="white", stroke_width=1, stroke_fill="black")
    return image


def shelf(cells, wide):
    """Pictures with their names below, in rows. Two pictures are before and now."""
    boxes = []
    for name, pictures in cells:
        box = Image.new("RGB", (max(sum(p.width + 3 for p in pictures) - 3, 6 * len(name)), pictures[0].height + 13), "black")
        x = 0
        for picture in pictures:
            box.paste(picture, (x, 0))
            x += picture.width + 3
        ImageDraw.Draw(box).text((0, pictures[0].height + 1), name, fill="white")
        boxes.append(box)
    x, y, places = 0, 0, []
    for box in boxes:
        if x + box.width > wide and x > 0:
            x, y = 0, y + boxes[0].height + 4
        places.append((x, y))
        x += box.width + 8
    result = Image.new("RGB", (max(px + box.width for (px, _), box in zip(places, boxes)), y + boxes[0].height), "black")
    for place, box in zip(places, boxes):
        result.paste(box, place)
    return result


def save(strips, out):
    result = Image.new("RGB", (max(strip.width for strip in strips), sum(strip.height + 6 for strip in strips) - 6), "black")
    y = 0
    for strip in strips:
        result.paste(strip, (0, y))
        y += strip.height + 6
    WORK.mkdir(parents=True, exist_ok=True)
    path = Path(out) if out else WORK / "see.png"
    result.save(path)
    print(f"{path} ({result.width} x {result.height})")


def land(options):
    redraw()
    wanted = [name.strip() for name in options.biome.split(",")]
    moments = ([options.since] if options.before else []) + [None]
    if len(wanted) == 1:
        pictures = [picture_of_land(wanted[0], options, options.wide, moment) for moment in moments]
        save([titled(picture, "before" if moment else "now") if options.before else picture for picture, moment in zip(pictures, moments)], options.out)
        return
    strips = []
    for first in range(0, len(wanted), 3):
        for moment in moments:
            some = [titled(picture_of_land(name, options, 320, moment), name + (", before" if moment else "")) for name in wanted[first:first + 3]]
            strip = Image.new("RGB", (324 * len(some) - 4, 180))
            for n, picture in enumerate(some):
                strip.paste(picture, (324 * n, 0))
            strips.append(strip)
    save(strips, options.out)


def picture_of_land(biome, options, wide, moment):
    biomes = [row[1] for row in lists.read("biomes.h", "CAIRN_BIOMES", 5)]
    wanted, names = biome.lower().replace("_", " "), [name.lower() for name in biomes]
    if wanted not in names:
        sys.exit("Biomes: " + ", ".join(names))
    sky, explore = ((ROOT / f"game/scripts/{name}.gd").read_text(encoding="utf-8") for name in ("sky", "explore"))

    def colour(name):
        return re.search(rf'const {name} := Color\("(\w+)"\)', sky)[1]
    air, zenith = (colour("NIGHT_HORIZON"), colour("NIGHT_ZENITH")) if options.night else (colour("HORIZON"), colour("ZENITH"))
    number = names.index(wanted)
    own = re.search(rf'"{re.escape(biomes[number])}": Color\("(\w+)"\)', explore)
    if own:
        air = own[1]
    elif wanted == "nether wastes":
        air = re.search(r'"name": "Nether", "sky": Color\("(\w+)"\)', explore)[1]
    elif wanted in ("the end", "small end islands", "end midlands", "end highlands", "end barrens"):
        air = re.search(r'"name": "The End", "sky": Color\("(\w+)"\)', explore)[1]
    elif wanted in ("lush caves", "dripstone caves", "deep dark"):
        air = colour("CAVE_AIR")
    words = ["land", number, *options.near, options.view, int(options.turn is None), options.turn or 0, options.tilt, options.up, *(options.at or (0, 0, 0))]
    for name in filter(None, options.creatures.split(",")):
        name = OTHER_NAMES.get(name.lower(), name.lower())
        if name not in SPECIES:
            sys.exit("Creatures: " + ", ".join(SPECIES))
        words.append(SPECIES.index(name))
    picture, where = picture_of(wide, wide * 9 // 16, words, moment, options.night, air, zenith)
    if moment is None and wide > 320:
        print(where)
    return picture


def check(index, since):
    committed = {name: (ART / f"{name}.png").read_bytes() for name in SHEETS}
    redraw()
    stale = [name for name in SHEETS if (ART / f"{name}.png").read_bytes() != committed[name]]
    if stale:
        print(f"Redrawn just now: {" ".join(stale)}")
    old, new, places = sheet_of("blocks", since), sheet_of("blocks"), places_in(since)
    changed = [name for name, number in index.tiles.items() if name not in places or cell(old, places[name]).tobytes() != cell(new, number).tobytes()]
    for name in changed:
        now, was = (tinted(cell(sheet, there[name]), index.tints[name]) if name in there else None for sheet, there in ((new, index.tiles), (old, places)))
        print(f"{name}: {looks(now)}" + (f", before {looks(was)}" if was else ", new"))
    others = [name for name in SHEETS[1:] if sheet_of(name, since).tobytes() != sheet_of(name).tobytes()]
    print(f"{len(changed)} pictures of blocks differ from {since}; other sheets: {" ".join(others) or 'none'}")
    native = git("diff", "--name-only", since, "--", "native").stdout.decode().split()
    if native:
        print(f"The Windows engine has to be built again (about an hour more): {" ".join(native)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    one = commands.add_parser("find")
    one.add_argument("text", nargs="?", default="")
    one = commands.add_parser("see")
    one.add_argument("names", nargs="+")
    one.add_argument("--out")
    one.add_argument("--since", default="HEAD", help="what to compare with, a commit or branch")
    one = commands.add_parser("land")
    one.add_argument("biome")
    one.add_argument("--creatures", default="", help="cow,zombie: they stand in a row ahead")
    one.add_argument("--night", action="store_true")
    one.add_argument("--before", action="store_true", help="also as it was")
    one.add_argument("--since", default="HEAD")
    one.add_argument("--near", nargs=2, type=int, default=(0, 0), metavar=("X", "Z"), help="another place with this biome")
    one.add_argument("--turn", type=float, help="degrees to the left of north; otherwise the widest view")
    one.add_argument("--tilt", type=float, default=-14, help="degrees upwards")
    one.add_argument("--up", type=float, default=2, help="how far above the eyes of a player")
    one.add_argument("--at", nargs=3, type=float, metavar=("X", "Y", "Z"))
    one.add_argument("--view", type=int, default=128, help="metres")
    one.add_argument("--wide", type=int, default=960, help="pixels")
    one.add_argument("--out")
    one = commands.add_parser("check")
    one.add_argument("--since", default="HEAD")
    commands.add_parser("all")
    options = parser.parse_args()
    if options.command == "all":
        return redraw()
    index = Index()
    if options.command == "find":
        find(index, options.text)
    elif options.command == "see":
        see(index, options.names, options.since, options.out)
    elif options.command == "land":
        land(options)
    else:
        check(index, options.since)


if __name__ == "__main__":
    main()
