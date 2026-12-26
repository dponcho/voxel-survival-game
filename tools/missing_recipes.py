#!/usr/bin/env python3
"""Compares the crafting recipes of Java Edition 1.19 with those of Cairn, and writes down in
docs/MISSING_RECIPES.md what is still missing and what it waits for.

    python3 tools/missing_recipes.py <folder>

The folder is data/pc/1.19 of the npm package minecraft-data (MIT licence). Those files stay
out of the repository. The recipes of Cairn come from native/sandbox_world/core. Needs a C++
compiler. Fails if Cairn makes anything in another way than Java Edition, or lacks a recipe
that it has all the parts for.
"""
from collections import Counter, defaultdict
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/art"))
import lists  # noqa: E402

FIRST_THING = 4096
WOODS = ["oak", "birch", "spruce", "jungle", "acacia", "dark_oak", "mangrove", "crimson", "warped"]
COLOURS = ["white", "orange", "magenta", "light_blue", "yellow", "lime", "pink", "gray", "light_gray", "cyan", "purple", "blue", "brown", "green", "red", "black"]
# What Java Edition calls the things that have another name in Cairn's code.
CALLED = {
    "turf": "grass_block", "soil": "dirt", "snow": "snow_block", "snow_cover": "snow", "coarse_soil": "coarse_dirt", "mossy_cobble": "mossy_cobblestone", "brown_cap": "brown_mushroom_block",
    "red_cap": "red_mushroom_block", "bluet": "azure_bluet", "daisy": "oxeye_daisy", "vine_west": "vine", "nether_rock": "netherrack", "quartz_ore": "nether_quartz_ore", "magma": "magma_block",
    "muddy_roots": "muddy_mangrove_roots", "moss": "moss_block", "moss_cover": "moss_carpet", "flowering_leaves": "flowering_azalea_leaves", "rooted_soil": "rooted_dirt", "dripstone": "dripstone_block",
    "stalagmite_tip": "pointed_dripstone", "crimson_turf": "crimson_nylium", "warped_turf": "warped_nylium", "crimson_cap": "nether_wart_block", "warped_cap": "warped_wart_block", "fungus_light": "shroomlight",
    "blue_coral": "tube_coral", "pink_coral": "brain_coral", "purple_coral": "bubble_coral", "red_coral": "fire_coral", "yellow_coral": "horn_coral", "lichen": "glow_lichen", "amethyst": "amethyst_block",
    "crystals": "amethyst_cluster", "sea_pickles": "sea_pickle", "propagule": "mangrove_propagule", "cobble": "cobblestone", "furnace_west": "furnace", "chest_west": "chest", "kelp_block": "dried_kelp_block",
    "purpur": "purpur_block", "blackstone_bricks": "polished_blackstone_bricks", "cocoa_west": "cocoa_beans", "lapis": "lapis_lazuli", "berries": "sweet_berries", "glowing_berries": "glow_berries", "a_bone": "bone",
    "bone": "bone_block", "raw_beef": "beef", "steak": "cooked_beef", "raw_pork": "porkchop", "cooked_pork": "cooked_porkchop", "raw_mutton": "mutton", "raw_chicken": "chicken", "a_bow": "bow", "a_shield": "shield",
    "leather_cap": "leather_helmet", "leather_tunic": "leather_chestplate", "leather_trousers": "leather_leggings", "popped_fruit": "popped_chorus_fruit", "crimson_bark": "crimson_hyphae", "warped_bark": "warped_hyphae",
    "ladder_west": "ladder", "chiseled_quartz": "chiseled_quartz_block", "chiseled_blackstone": "chiseled_polished_blackstone", "cracked_blackstone_bricks": "cracked_polished_blackstone_bricks",
    **{f"{wood}_wood": f"{wood}_log" for wood in WOODS[:7]}, **{f"{wood}_bark": f"{wood}_wood" for wood in WOODS[:7]},
}
# The same for everything with one of these in its name. Of what has several forms it means the first.
ENDINGS = [(r"_bed_foot_west$", "_bed"), (r"_powder$", "_concrete_powder"), (r"_(stairs|trapdoor)_west$", r"_\1"), (r"_gate_west$", "_fence_gate"), (r"_door_left_west$", "_door"),
           (r"^(mossy_)?cobble_(stairs|slab|wall)", r"\1cobblestone_\2"), (r"^blackstone_brick_(stairs|slab|wall)", r"polished_blackstone_brick_\1")]
# These are no things to carry in Cairn.
NOTHING = {"air", "water", "lava", "fire", "soul_fire", "sweet_berries", "glow_berries"}

# What is missing, sorted by what it waits for. The first rule that fits counts. A rule is a
# pattern for the whole name in Java Edition. If it has a group, everything that differs only in
# that comes in one line.
GROUPS = [
    ("Copper that ages", "In Java Edition copper turns green over time, and wax from honeycombs stops that.",
     [r"waxed_(.*)", r"((?:exposed|weathered|oxidized)_cut_copper(?:_slab|_stairs)?)", r"lightning_rod"]),
    ("Slabs, stairs and walls", "The blocks that these are cut from are missing.",
     [r"(.*)_slab", r"(.*)_stairs", r"(.*)_wall"]),
    ("Things on walls and tables", "Small things with a shape of their own. Everything for most of these is there.",
     [r"(.*)_sign", r"scaffolding", r"chain", r"item_frame", r"glow_item_frame", r"painting", r"flower_pot", r"armor_stand"]),
    ("Light and fire", "Lamps, candles, and ways to light a fire.",
     [r"lantern", r"soul_lantern", r"campfire", r"soul_campfire", r"soul_torch", r"jack_o_lantern", r"candle", r"(.*)_candle", r"end_rod", r"fire_charge", r"tnt"]),
    ("Workshops and stores", "Blocks with a page of their own, or that hold something.",
     [r"barrel", r"smoker", r"blast_furnace", r"stonecutter", r"smithing_table", r"grindstone", r"anvil", r"loom", r"cartography_table", r"fletching_table", r"composter", r"cauldron", r"lectern", r"ender_chest", r"shulker_box", r"jukebox", r"lodestone", r"respawn_anchor", r"beacon", r"conduit"]),
    ("Coloured glass and banners", "Glass that light shines through in colours, and cloth with patterns.",
     [r"(.*)_stained_glass", r"(.*)_stained_glass_pane", r"tinted_glass", r"(.*)_banner", r"(.*)_banner_pattern"]),
    ("Farming, food and bees", "They wait for fields and seeds, breeding, fishing, rabbits and bees. That can take its time: on 2026-12-24 the user found that there is enough to eat.",
     [r"bread", r"cake", r"cookie", r"pumpkin_pie", r"sugar", r"wheat", r"hay_block", r"melon_seeds", r"pumpkin_seeds", r"beetroot_soup", r"rabbit_stew", r"golden_apple", r"golden_carrot", r"glistering_melon_slice", r"packed_mud", r"mud_bricks", r"fishing_rod", r"lead", r"honey_block", r"honey_bottle", r"honeycomb_block", r"beehive", r"glass_bottle", r"leather_horse_armor", r"turtle_helmet"]),
    ("Getting around", "Boats, carts and things that show the way.",
     [r"(.*)_chest_boat", r"(.*)_boat", r"minecart", r"chest_minecart", r"rail", r"map", r"compass", r"clock", r"recovery_compass", r"spyglass", r"carrot_on_a_stick", r"warped_fungus_on_a_stick", r"writable_book", r"music_disc_5"]),
    ("Things from the Nether, the End and the sea", "They wait for creatures and places that do not exist yet: blazes, endermen, slimes, fortresses and monuments.",
     [r"prismarine", r"prismarine_bricks", r"dark_prismarine", r"sea_lantern", r"red_nether_bricks", r"netherite_ingot", r"netherite_block", r"blaze_powder", r"magma_cream", r"ender_eye", r"end_crystal", r"slime_block", r"slime_ball", r"crossbow", r"spectral_arrow", r"firework_rocket"]),
    ("Redstone, after 1.0", "Everything that switches, moves or measures. The design leaves automation for later than version 1.0.",
     [r"(.*)_button", r"(.*)_pressure_plate", r"lever", r"redstone_torch", r"repeater", r"comparator", r"observer", r"piston", r"sticky_piston", r"dispenser", r"dropper", r"hopper", r"hopper_minecart", r"furnace_minecart", r"tnt_minecart", r"daylight_detector", r"redstone_lamp", r"note_block", r"target", r"trapped_chest", r"tripwire_hook", r"powered_rail", r"detector_rail", r"activator_rail"]),
    ("Enchanting and brewing, after 1.0", "The design leaves these for later than version 1.0 as well.",
     [r"enchanting_table", r"brewing_stand", r"fermented_spider_eye"]),
    ("Other ways to something that is there already", "Cairn has these things, and makes them in another way or finds them. Only the ways named here are missing.",
     [r"(.*)_planks", r"(stripped_.*)", r"copper_ingot", r"leather", r"magma_block", r"nether_wart_block", r"(.*)_dye"]),
]


def read_cairn():
    """The number and the name in the game of everything, by its name in Java Edition."""
    found = {}
    rows = [(row[0].lower(), row[1], number) for number, row in enumerate(lists.blocks())] + [(row[0].lower(), row[1], FIRST_THING + number) for number, row in enumerate(lists.things())]
    for code, name, number in rows:
        if code in NOTHING and number < FIRST_THING:
            continue
        java = CALLED.get(code) or code
        for pattern, instead in ENDINGS:
            java = re.sub(pattern, instead, java)
        found.setdefault(java.replace("grey", "gray"), (number, name))
    return found


def is_the_same(cases):
    """Asks Cairn's own code what each of these grids makes. Gives a yes or no for each."""
    source = f"""#include "{ROOT}/native/sandbox_world/core/recipes.h"
#include <iostream>
int main() {{
    int makes, count;
    while (std::cin >> makes >> count) {{
        uint16_t grid[9];
        for (uint16_t &cell : grid) {{ int item; std::cin >> item; cell = uint16_t(item); }}
        const int found = cairn::find_recipe(grid, 3);
        std::cout << (found >= 0 && cairn::RECIPES[found].makes == makes && cairn::RECIPES[found].count == count) << "\\n";
    }}
}}"""
    with tempfile.TemporaryDirectory() as folder:
        program = Path(folder) / "ask"
        (Path(folder) / "ask.cpp").write_text(source, encoding="utf-8")
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-w", str(Path(folder) / "ask.cpp"), "-o", str(program)], check=True)
        text = "\n".join(" ".join(map(str, [item, count, *grid])) for item, count, grid in cases)
        return [line == "1" for line in subprocess.run([str(program)], input=text, capture_output=True, text=True, check=True).stdout.split()]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    data = Path(sys.argv[1])
    java = {item["id"]: item["name"] for item in json.loads((data / "items.json").read_text(encoding="utf-8"))}
    cairn = read_cairn()

    def words(name):
        """What to call something: as in Cairn if it is there."""
        return cairn[name][1].lower() if name in cairn else name.replace("_", " ").replace("gray", "grey").replace("armor", "armour").replace("chiseled", "chiselled")

    recipes = defaultdict(list)  # For each thing: how many, the rows of the grid, and whether the places matter.
    for number, variants in json.loads((data / "recipes.json").read_text(encoding="utf-8")).items():
        for variant in variants:
            shaped = "inShape" in variant
            rows = variant["inShape"] if shaped else [variant["ingredients"]]
            rows = tuple(tuple(None if cell in (None, -1) else java[cell["id"] if isinstance(cell, dict) else cell] for cell in row) for row in rows)
            recipes[java[int(number)]].append((variant["result"]["count"], rows, shaped))

    cases, asked, missing, done = [], [], defaultdict(list), set()
    for name, variants in recipes.items():
        for count, rows, shaped in variants:
            used = [cell for row in rows for cell in row if cell]
            if name not in cairn or any(cell not in cairn for cell in used):
                missing[name].append((count, rows, shaped))
                continue
            grid = [0] * 9
            for y, row in enumerate(rows):
                for x, cell in enumerate(row):
                    if cell:
                        grid[y * 3 + x] = cairn[cell][0]
            cases.append((cairn[name][0], count, grid))
            asked.append((name, used))
    for (name, used), same in zip(asked, is_the_same(cases)):
        done.add(name)
        if not same:
            sys.exit(f"Cairn does not make {name} from {dict(Counter(used))} as Java Edition does")

    def plural(amount, text):
        """"3 sticks", but "3 planks" and "3 obsidian"."""
        if text == "the material":
            return f"{amount} of the material" if amount > 1 else "1 of the material"
        if amount > 1 and text.startswith("block of "):
            return f"{amount} blocks of {text[9:]}"
        ends = text.split()[-1]
        if amount > 1 and ends == "torch":
            text += "es"
        if amount > 1 and ends in ("log", "diamond", "bucket", "stick", "slab", "ingot", "nugget", "brick", "shell", "rod", "eye", "hide", "chest", "candle", "pane", "pillar", "bottle", "crystal", "egg", "scute", "shard", "pearl", "ball", "cap", "stand", "block", "mushroom", "seed", "berry"):
            text += "s"
        return f"{amount} {text}"

    # Kinds of wood and colours do not matter for what a recipe looks like.
    kinds = [(re.compile(rf"^(?:stripped_)?(?:{'|'.join(sorted(WOODS, key=len, reverse=True))})_(?=(planks|log|wood|stem|hyphae|slab|fence|door|sign|boat)\b)"), ""),
             (re.compile(rf"^(?:{'|'.join(sorted(COLOURS, key=len, reverse=True))})_(?=(dye|wool|stained_glass|banner)$)"), "")]

    def describe(name, group):
        """What it takes, in words, and the grid. Whatever belongs to the family is called by its kind."""
        texts = []
        for count, rows, shaped in missing[name]:
            def call(cell):
                if group and cell in (group, group + "s", group.replace("brick", "bricks"), group.replace("tile", "tiles"), "purpur_block" if group == "purpur" else "", "quartz_block" if group == "quartz" else ""):
                    return "the material"
                plain = cell
                for pattern, instead in kinds:
                    plain = pattern.sub(instead, plain)
                if plain in ("log", "stem", "wood", "hyphae"):
                    return "stripped log" if cell.startswith("stripped_") else "log"
                return "wooden slab" if plain == "slab" else words(cell) if plain == cell else plain.replace("_", " ")
            cells = [[call(cell) if cell else None for cell in row] for row in rows]
            order = list(dict.fromkeys(cell for row in cells for cell in row if cell))
            amounts = Counter(cell for row in cells for cell in row if cell)
            needs = ", ".join(plural(amounts[cell], cell) for cell in order)
            layout = "/".join("".join("ABCDEFGHI"[order.index(cell)] if cell else "." for cell in row) for row in cells) if shaped else ""
            texts.append((count, needs, layout))
        return list(dict.fromkeys(texts))

    def number(section):
        return re.match(r"## .*: (\d+)\n", section).group(1)

    def anchor(section):
        return re.sub(r"[^a-z0-9 -]", "", section.split("\n", 1)[0].removeprefix("## ").lower()).replace(" ", "-")

    def capital(text):
        text = {"tnt": "TNT", "tnt minecart": "TNT minecart", "jack o lantern": "Jack o'lantern"}.get(text, text)
        return text[:1].upper() + text[1:]

    left, sections = dict(missing), []
    for title, about, rules in GROUPS:
        lines, total = [], 0
        for rule in rules:
            family = {name: match for name in left if (match := re.fullmatch(rule, name))}
            if not family:
                sys.exit(f"Nothing is missing any more that is called {rule}. Take it off the list in tools/missing_recipes.py")
            total += len(family)
            by_way = defaultdict(list)  # Those that are made in the same way go into one line.
            for name, match in family.items():
                del left[name]
                group = match.group(1) if match.re.groups else ""
                by_way[tuple(describe(name, group))].append((name, group))
            for ways, members in by_way.items():
                name = members[0][0]
                if len(members) == 1:
                    label = capital(words(name))
                else:
                    ending = capital(name.replace(members[0][1], "").strip("_").replace("_", " ").replace("chiseled", "chiselled stone").replace("waxed", "waxed copper") or "wood without its bark")
                    label = f"{ending}, {len(members)} kinds: " + ", ".join(sorted(words(group) if group in cairn else group.replace("_", " ").replace("gray", "grey") for _, group in members))
                for count, needs, layout in ways:
                    lines.append(f"| {label} | {count} | {needs} | {f'`{layout}`' if layout else 'any order'} |")
                    label = "" if len(ways) > 1 else label
        sections.append(f"## {title}: {total}\n\n{about}\n\n| What | Gives | Needs | Grid |\n|---|---|---|---|\n" + "\n".join(lines))
    if left:
        sys.exit(f"No group in tools/missing_recipes.py fits {', '.join(sorted(left))}")

    # Copper is asked for first, so that its slabs and stairs do not count as shapes, but it comes later in the text.
    order = [n for n in range(len(GROUPS)) if GROUPS[n][0] != "Copper that ages"]
    order.insert(5, 0)
    whole = len(recipes)
    never = len([name for name in missing if name not in done])
    text = f"""# Crafting recipes of Java Edition that Cairn does not have yet

Java Edition 1.19 has recipes for {whole} things. Cairn makes {whole - never} of them today, each exactly as
there, and {never} are missing. The last group is about more ways to make some of the {whole - never}. The user wants
almost all recipes in the end. This list is made by `tools/missing_recipes.py`, which also checks that
Cairn has every recipe that it has all the parts for. Run it again after adding recipes.

**Gives** says how many one gets. **Grid** shows the rows of the crafting grid from the top, with "/"
between them: A is the first thing under **Needs**, B the second, and a dot is an empty place. Any kind of
planks, wool or dye will do where no kind is named.

{chr(10).join(f"- [{GROUPS[n][0]}](#{anchor(sections[n])}): {number(sections[n])}" for n in order)}

{(chr(10) * 2).join(sections[n] for n in order)}

## What is not on this list

Some things are made in other ways, which Cairn lacks as well: baked potatoes, cooked fish and rabbit,
glazed terracotta in 16 colours and netherite scrap in a furnace, everything at a stonecutter, netherite tools and armour at a smithing table, and patterns at a
loom. In Java Edition a crafting grid can also dye leather armour, copy maps, books and banners, fill
firework stars, tip arrows and mix strange stews. Joining two worn tools into a better one works in Cairn.
"""
    (ROOT / "docs/MISSING_RECIPES.md").write_text(text, encoding="utf-8", newline="\n")
    print(f"{whole - never} of {whole} things can be made, {never} cannot. {len(cases)} ways compared")


if __name__ == "__main__":
    main()
