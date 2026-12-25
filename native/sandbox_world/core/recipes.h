#pragma once
#include "items.h"
#include <algorithm>
#include <iterator>

namespace cairn {
// What can be made from what: by hand, at a crafting table and in a furnace. The recipes
// are those of Java Edition 1.19 for everything there is in the game so far.

// Where a recipe takes any of several things.
enum Kind : uint16_t { ANY_PLANKS = 0xF000, ANY_ROCK, ANY_COAL, ANY_MOSS };
constexpr bool is_planks(uint16_t item) { return item >= OAK_PLANKS && item <= WARPED_PLANKS; }
constexpr bool fits(uint16_t wanted, uint16_t item) {
    switch (wanted) {
        case ANY_PLANKS: return is_planks(item);
        case ANY_ROCK: return item == COBBLE || item == COBBLED_DEEPSLATE || item == BLACKSTONE;
        case ANY_COAL: return item == COAL || item == CHARCOAL;
        case ANY_MOSS: return item == VINE_WEST || item == MOSS;
        default: return item == wanted;
    }
}

// What to call one of them.
constexpr const char *name_of(uint16_t wanted) {
    switch (wanted) {
        case ANY_PLANKS: return "Planks";
        case ANY_ROCK: return "Cobblestone";
        case ANY_COAL: return "Coal or charcoal";
        case ANY_MOSS: return "Vines or moss";
        default: return is_thing(wanted) ? THINGS[wanted - FIRST_THING].name : BLOCKS[wanted].name;
    }
}

struct Recipe {
    uint16_t makes;
    int count;
    // The grid from its upper row down, with "/" between the rows. A to C stand for what is
    // needed and a dot for an empty place. After a "+" the places do not matter.
    const char *grid;
    uint16_t needs[3];
};
#define CAIRN_TOOLS(of, name) \
    { name##_PICKAXE, 1, "AAA/.B./.B.", { of, STICK } }, { name##_AXE, 1, "AA/AB/.B", { of, STICK } }, { name##_SHOVEL, 1, "A/B/B", { of, STICK } }, \
    { name##_HOE, 1, "AA/.B/.B", { of, STICK } }, { name##_SWORD, 1, "A/A/B", { of, STICK } }
#define CAIRN_PACKED(whole, part) { whole, 1, "AAA/AAA/AAA", { part } }, { part, 9, "A", { whole } }
// In the order in which the recipe book shows them.
inline constexpr Recipe RECIPES[] = {
    { OAK_PLANKS, 4, "A", { OAK_WOOD } },
    { BIRCH_PLANKS, 4, "A", { BIRCH_WOOD } },
    { SPRUCE_PLANKS, 4, "A", { SPRUCE_WOOD } },
    { JUNGLE_PLANKS, 4, "A", { JUNGLE_WOOD } },
    { ACACIA_PLANKS, 4, "A", { ACACIA_WOOD } },
    { DARK_OAK_PLANKS, 4, "A", { DARK_OAK_WOOD } },
    { MANGROVE_PLANKS, 4, "A", { MANGROVE_WOOD } },
    { CRIMSON_PLANKS, 4, "A", { CRIMSON_STEM } },
    { WARPED_PLANKS, 4, "A", { WARPED_STEM } },
    { STICK, 4, "A/A", { ANY_PLANKS } },
    { STICK, 1, "A/A", { BAMBOO } },
    { CRAFTING_TABLE, 1, "AA/AA", { ANY_PLANKS } },
    { TORCH, 4, "A/B", { ANY_COAL, STICK } },
    { FURNACE_WEST, 1, "AAA/A.A/AAA", { ANY_ROCK } },
    { CHEST_WEST, 1, "AAA/A.A/AAA", { ANY_PLANKS } },
    { BOWL, 4, "A.A/.A.", { ANY_PLANKS } },
    { MUSHROOM_STEW, 1, "+ABC", { RED_MUSHROOM, BROWN_MUSHROOM, BOWL } },
    CAIRN_TOOLS(ANY_PLANKS, WOODEN),
    CAIRN_TOOLS(ANY_ROCK, STONE),
    CAIRN_TOOLS(IRON_INGOT, IRON),
    CAIRN_TOOLS(GOLD_INGOT, GOLDEN),
    CAIRN_TOOLS(DIAMOND, DIAMOND),
    { SHEARS, 1, ".A/A.", { IRON_INGOT } },
    { BUCKET, 1, "A.A/.A.", { IRON_INGOT } },
    { STONE_BRICKS, 4, "AA/AA", { STONE } },
    { MOSSY_STONE_BRICKS, 1, "+AB", { STONE_BRICKS, ANY_MOSS } },
    { MOSSY_COBBLE, 1, "+AB", { COBBLE, ANY_MOSS } },
    { BRICKS, 1, "AA/AA", { BRICK } },
    { NETHER_BRICKS, 1, "AA/AA", { NETHER_BRICK } },
    { POLISHED_DEEPSLATE, 4, "AA/AA", { COBBLED_DEEPSLATE } },
    { DEEPSLATE_BRICKS, 4, "AA/AA", { POLISHED_DEEPSLATE } },
    { DEEPSLATE_TILES, 4, "AA/AA", { DEEPSLATE_BRICKS } },
    { POLISHED_BLACKSTONE, 4, "AA/AA", { BLACKSTONE } },
    { BLACKSTONE_BRICKS, 4, "AA/AA", { POLISHED_BLACKSTONE } },
    { POLISHED_BASALT, 4, "AA/AA", { BASALT } },
    { END_STONE_BRICKS, 4, "AA/AA", { END_STONE } },
    { DIORITE, 2, "AB/BA", { COBBLE, QUARTZ } },
    { ANDESITE, 2, "+AB", { DIORITE, COBBLE } },
    { GRANITE, 1, "+AB", { DIORITE, QUARTZ } },
    { POLISHED_GRANITE, 4, "AA/AA", { GRANITE } },
    { POLISHED_DIORITE, 4, "AA/AA", { DIORITE } },
    { POLISHED_ANDESITE, 4, "AA/AA", { ANDESITE } },
    { SANDSTONE, 1, "AA/AA", { SAND } },
    { CUT_SANDSTONE, 4, "AA/AA", { SANDSTONE } },
    { RED_SANDSTONE, 1, "AA/AA", { RED_SAND } },
    { CUT_RED_SANDSTONE, 4, "AA/AA", { RED_SANDSTONE } },
    { QUARTZ_BLOCK, 1, "AA/AA", { QUARTZ } },
    { QUARTZ_BRICKS, 4, "AA/AA", { QUARTZ_BLOCK } },
    { GLOWSTONE, 1, "AA/AA", { GLOWSTONE_DUST } },
    { AMETHYST, 1, "AA/AA", { AMETHYST_SHARD } },
    { DRIPSTONE, 1, "AA/AA", { STALAGMITE_TIP } },
    { CLAY, 1, "AA/AA", { CLAY_BALL } },
    { COARSE_SOIL, 4, "AB/BA", { SOIL, GRAVEL } },
    { MUDDY_ROOTS, 1, "+AB", { MUD, MANGROVE_ROOTS } },
    { SNOW, 1, "AA/AA", { SNOWBALL } },
    { SNOW_COVER, 6, "AAA", { SNOW } },
    { MOSS_COVER, 3, "AA", { MOSS } },
    { MELON, 1, "AAA/AAA/AAA", { MELON_SLICE } },
    { PACKED_ICE, 1, "AAA/AAA/AAA", { ICE } },
    { BLUE_ICE, 1, "AAA/AAA/AAA", { PACKED_ICE } },
    CAIRN_PACKED(COAL_BLOCK, COAL),
    CAIRN_PACKED(IRON_BLOCK, IRON_INGOT),
    CAIRN_PACKED(GOLD_BLOCK, GOLD_INGOT),
    CAIRN_PACKED(COPPER_BLOCK, COPPER_INGOT),
    CAIRN_PACKED(DIAMOND_BLOCK, DIAMOND),
    CAIRN_PACKED(EMERALD_BLOCK, EMERALD),
    CAIRN_PACKED(LAPIS_BLOCK, LAPIS),
    CAIRN_PACKED(REDSTONE_BLOCK, REDSTONE),
    CAIRN_PACKED(RAW_IRON_BLOCK, RAW_IRON),
    CAIRN_PACKED(RAW_COPPER_BLOCK, RAW_COPPER),
    CAIRN_PACKED(RAW_GOLD_BLOCK, RAW_GOLD),
    CAIRN_PACKED(IRON_INGOT, IRON_NUGGET),
    CAIRN_PACKED(GOLD_INGOT, GOLD_NUGGET),
};
#undef CAIRN_TOOLS
#undef CAIRN_PACKED
constexpr int RECIPE_COUNT = int(std::size(RECIPES));

// A recipe spread out over its smallest grid, with zeros for empty places.
struct Layout {
    int across = 0, down = 0;
    bool any_order = false;
    uint16_t needs[9]{};
};
constexpr Layout lay_out(const Recipe &r) {
    Layout out;
    const char *c = r.grid;
    if (*c == '+') { out.any_order = true; ++c; }
    int across = 0, count = 0;
    for (; ; ++c) {
        if (*c == '/' || *c == 0) {
            ++out.down;
            out.across = across;
            across = 0;
            if (*c == 0) return out;
            continue;
        }
        out.needs[count++] = *c == '.' ? uint16_t(AIR) : r.needs[*c - 'A'];
        ++across;
    }
}

// The recipe for what lies in a square grid, row by row from the top, or -1.
inline int find_recipe(const uint16_t *grid, int side) {
    int first_x = side, last_x = -1, first_y = side, last_y = -1, things = 0;
    for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) if (grid[y * side + x] != AIR) {
        first_x = std::min(first_x, x);
        last_x = std::max(last_x, x);
        first_y = std::min(first_y, y);
        last_y = y;
        ++things;
    }
    if (things == 0) return -1;
    for (int n = 0; n < RECIPE_COUNT; ++n) {
        const Layout r = lay_out(RECIPES[n]);
        if (r.any_order) {
            if (things != r.across) continue;
            bool used[9]{};
            int found = 0;
            for (int need = 0; need < r.across; ++need) for (int at = 0; at < side * side; ++at)
                if (!used[at] && fits(r.needs[need], grid[at])) { used[at] = true; ++found; break; }
            if (found == r.across) return n;
            continue;
        }
        if (last_x - first_x + 1 != r.across || last_y - first_y + 1 != r.down) continue;
        for (const bool mirrored : { false, true }) {
            bool same = true;
            for (int y = 0; y < r.down && same; ++y) for (int x = 0; x < r.across && same; ++x) {
                const uint16_t wanted = r.needs[y * r.across + (mirrored ? r.across - 1 - x : x)], there = grid[(first_y + y) * side + first_x + x];
                same = wanted == AIR ? there == AIR : fits(wanted, there);
            }
            if (same) return n;
        }
    }
    return -1;
}

// ---- The furnace ----------------------------------------------------------

constexpr int SMELTING_TICKS = 200;
// What a furnace makes of one of these, or AIR.
constexpr uint16_t smelts_into(uint16_t item) {
    switch (item) {
        case RAW_IRON: case IRON_ORE: return IRON_INGOT;
        case RAW_COPPER: case COPPER_ORE: return COPPER_INGOT;
        case RAW_GOLD: case GOLD_ORE: case NETHER_GOLD_ORE: return GOLD_INGOT;
        case COAL_ORE: return COAL;
        case REDSTONE_ORE: return REDSTONE;
        case LAPIS_ORE: return LAPIS;
        case DIAMOND_ORE: return DIAMOND;
        case EMERALD_ORE: return EMERALD;
        case QUARTZ_ORE: return QUARTZ;
        case SAND: case RED_SAND: return GLASS;
        case COBBLE: return STONE;
        case STONE: return SMOOTH_STONE;
        case COBBLED_DEEPSLATE: return DEEPSLATE;
        case SANDSTONE: return SMOOTH_SANDSTONE;
        case RED_SANDSTONE: return SMOOTH_RED_SANDSTONE;
        case STONE_BRICKS: return CRACKED_STONE_BRICKS;
        case BASALT: return SMOOTH_BASALT;
        case QUARTZ_BLOCK: return SMOOTH_QUARTZ;
        case CLAY: return TERRACOTTA;
        case CLAY_BALL: return BRICK;
        case NETHER_ROCK: return NETHER_BRICK;
        case KELP: return DRIED_KELP;
        case OAK_WOOD: case BIRCH_WOOD: case SPRUCE_WOOD: case JUNGLE_WOOD: case ACACIA_WOOD: case DARK_OAK_WOOD: case MANGROVE_WOOD: return CHARCOAL;
        default: return AIR;
    }
}
// For how many ticks one of these burns. Zero if it is no fuel.
constexpr int burns_for(uint16_t item) {
    if (is_log(item) || is_planks(item)) return item == CRIMSON_STEM || item == WARPED_STEM || item == CRIMSON_PLANKS || item == WARPED_PLANKS ? 0 : 300;
    if (make_of(item).grade == Grade::WOOD && item <= WOODEN_SWORD) return 200;
    switch (item) {
        case LAVA_BUCKET: return 20000;
        case COAL_BLOCK: return 16000;
        case COAL: case CHARCOAL: return 1600;
        case CRAFTING_TABLE: case CHEST_WEST: case MANGROVE_ROOTS: return 300;
        case STICK: case BOWL: case DEAD_BUSH: case AZALEA: case FLOWERING_AZALEA: case PROPAGULE: return 100;
        case BAMBOO: return 50;
        default: return 0;
    }
}
// What is left of fuel that has been used up.
constexpr uint16_t leaves_behind(uint16_t item) { return item == LAVA_BUCKET ? uint16_t(BUCKET) : uint16_t(AIR); }
} // namespace cairn
