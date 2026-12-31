#pragma once
#include "items.h"
#include <algorithm>
#include <iterator>

namespace cairn {
// What can be made from what: by hand, at a crafting table and in a furnace. The recipes
// are those of Java Edition 1.19 for everything there is in the game so far.

// Where a recipe takes any of several things.
enum Kind : uint16_t { ANY_PLANKS = 0xF000, ANY_SAND, ANY_ROCK, ANY_COAL, ANY_MOSS, ROUGH_SANDSTONE, ANY_SANDSTONE, ROUGH_RED_SANDSTONE, ANY_RED_SANDSTONE, ANY_QUARTZ, ANY_PURPUR, ANY_OAK, ANY_BIRCH, ANY_SPRUCE, ANY_JUNGLE, ANY_ACACIA, ANY_DARK_OAK, ANY_MANGROVE, ANY_CRIMSON, ANY_WARPED };
// The logs in the order in which blocks with bark on all sides have their numbers. Planks can be made from either.
inline constexpr uint16_t LOGS[] = { OAK_WOOD, BIRCH_WOOD, SPRUCE_WOOD, JUNGLE_WOOD, ACACIA_WOOD, DARK_OAK_WOOD, MANGROVE_WOOD, CRIMSON_STEM, WARPED_STEM };
static_assert(ANY_WARPED - ANY_OAK == WARPED_BARK - OAK_BARK && std::size(LOGS) == WARPED_BARK - OAK_BARK + 1);
constexpr bool fits(uint16_t wanted, uint16_t item) {
    switch (wanted) {
        case ANY_SAND: return item == SAND || item == RED_SAND;
        case ANY_PLANKS: return is_planks(item);
        case ANY_ROCK: return item == COBBLE || item == COBBLED_DEEPSLATE || item == BLACKSTONE;
        case ANY_COAL: return item == COAL || item == CHARCOAL;
        case ANY_MOSS: return item == VINE_WEST || item == MOSS;
        case ROUGH_SANDSTONE: return item == SANDSTONE || item == CHISELED_SANDSTONE;
        case ANY_SANDSTONE: return item == SANDSTONE || item == CHISELED_SANDSTONE || item == CUT_SANDSTONE;
        case ROUGH_RED_SANDSTONE: return item == RED_SANDSTONE || item == CHISELED_RED_SANDSTONE;
        case ANY_RED_SANDSTONE: return item == RED_SANDSTONE || item == CHISELED_RED_SANDSTONE || item == CUT_RED_SANDSTONE;
        case ANY_QUARTZ: return item == QUARTZ_BLOCK || item == CHISELED_QUARTZ || item == QUARTZ_PILLAR;
        case ANY_PURPUR: return item == PURPUR || item == PURPUR_PILLAR;
        default: return wanted >= ANY_OAK ? item == LOGS[wanted - ANY_OAK] || item == OAK_BARK + wanted - ANY_OAK : item == wanted;
    }
}

// What to call one of them.
constexpr const char *name_of(uint16_t wanted) {
    switch (wanted) {
        case ANY_SAND: return "Sand or red sand";
        case ANY_PLANKS: return "Planks";
        case ANY_ROCK: return "Cobblestone";
        case ANY_COAL: return "Coal or charcoal";
        case ANY_MOSS: return "Vines or moss";
        case ROUGH_SANDSTONE: case ANY_SANDSTONE: return "Sandstone";
        case ROUGH_RED_SANDSTONE: case ANY_RED_SANDSTONE: return "Red sandstone";
        case ANY_QUARTZ: return "Block of quartz";
        case ANY_PURPUR: return "Purpur";
        default: return is_thing(wanted) ? THINGS[wanted - FIRST_THING].name : BLOCKS[wanted >= ANY_OAK ? LOGS[wanted - ANY_OAK] : wanted].name;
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
#define CAIRN_ARMOUR(of, head, body, legs, feet) \
    { head, 1, "AAA/A.A", { of } }, { body, 1, "A.A/AAA/AAA", { of } }, { legs, 1, "AAA/A.A/A.A", { of } }, { feet, 1, "A.A/A.A", { of } }
// Everything of one colour, and how to dye what is white.
#define CAIRN_BED_RECIPE(X, id, name, picture) { id##_BED_FOOT_WEST, 1, "AAA/BBB", { id##_WOOL, ANY_PLANKS } },
#define CAIRN_CARPET_RECIPE(X, id, name, picture) { id##_CARPET, 3, "AA", { id##_WOOL } },
#define CAIRN_DYED_WOOL(X, id, name, picture) { id##_WOOL, 1, "+AB", { WHITE_WOOL, id##_DYE } },
#define CAIRN_DYED_BED(X, id, name, picture) { id##_BED_FOOT_WEST, 1, "+AB", { WHITE_BED_FOOT_WEST, id##_DYE } },
#define CAIRN_DYED_CARPET(X, id, name, picture) { id##_CARPET, 8, "AAA/ABA/AAA", { WHITE_CARPET, id##_DYE } },
#define CAIRN_DYED_TERRACOTTA(X, id, name, picture) { id##_TERRACOTTA, 8, "AAA/ABA/AAA", { TERRACOTTA, id##_DYE } },
#define CAIRN_POWDER_RECIPE(X, id, name, picture) { id##_POWDER, 8, "+ABBBBCCCC", { id##_DYE, SAND, GRAVEL } },
#define CAIRN_STAIN(X, id, name, picture) \
    { id##_GLASS, 8, "AAA/ABA/AAA", { GLASS, id##_DYE } }, \
    { id##_GLASS_PANE, 16, "AAA/AAA", { id##_GLASS } }, \
    { id##_GLASS_PANE, 8, "AAA/ABA/AAA", { GLASS_PANE, id##_DYE } },
#define CAIRN_BARK_RECIPE(wood, log) { wood##_BARK, 3, "AA/AA", { log } }
// What houses are built from.
#define CAIRN_JOINERY(X, wood, name, picture) \
    { wood##_DOOR_LEFT_WEST, 3, "AA/AA/AA", { wood##_PLANKS } }, { wood##_TRAPDOOR_WEST, 2, "AAA/AAA", { wood##_PLANKS } }, { wood##_FENCE, 3, "ABA/ABA", { wood##_PLANKS, STICK } }, \
    { wood##_GATE_WEST, 1, "ABA/ABA", { STICK, wood##_PLANKS } }, { wood##_STAIRS_WEST, 4, "A../AA./AAA", { wood##_PLANKS } }, { wood##_SLAB, 6, "AAA", { wood##_PLANKS } },
#define CAIRN_CUT_FROM(id, whole) { id##_STAIRS_WEST, 4, "A../AA./AAA", { whole } }, { id##_SLAB, 6, "AAA", { whole } }
#define CAIRN_WALL_FROM(id, whole) { id##_WALL, 6, "AAA/AAA", { whole } }
// In the order in which the recipe book shows them.
inline constexpr Recipe RECIPES[] = {
    { OAK_PLANKS, 4, "A", { ANY_OAK } },
    { BIRCH_PLANKS, 4, "A", { ANY_BIRCH } },
    { SPRUCE_PLANKS, 4, "A", { ANY_SPRUCE } },
    { JUNGLE_PLANKS, 4, "A", { ANY_JUNGLE } },
    { ACACIA_PLANKS, 4, "A", { ANY_ACACIA } },
    { DARK_OAK_PLANKS, 4, "A", { ANY_DARK_OAK } },
    { MANGROVE_PLANKS, 4, "A", { ANY_MANGROVE } },
    { CRIMSON_PLANKS, 4, "A", { ANY_CRIMSON } },
    { WARPED_PLANKS, 4, "A", { ANY_WARPED } },
    CAIRN_BARK_RECIPE(OAK, OAK_WOOD), CAIRN_BARK_RECIPE(BIRCH, BIRCH_WOOD), CAIRN_BARK_RECIPE(SPRUCE, SPRUCE_WOOD), CAIRN_BARK_RECIPE(JUNGLE, JUNGLE_WOOD), CAIRN_BARK_RECIPE(ACACIA, ACACIA_WOOD),
    CAIRN_BARK_RECIPE(DARK_OAK, DARK_OAK_WOOD), CAIRN_BARK_RECIPE(MANGROVE, MANGROVE_WOOD), CAIRN_BARK_RECIPE(CRIMSON, CRIMSON_STEM), CAIRN_BARK_RECIPE(WARPED, WARPED_STEM),
    { STICK, 4, "A/A", { ANY_PLANKS } },
    { STICK, 1, "A/A", { BAMBOO } },
    { CRAFTING_TABLE, 1, "AA/AA", { ANY_PLANKS } },
    { TORCH, 4, "A/B", { ANY_COAL, STICK } },
    { FURNACE_WEST, 1, "AAA/A.A/AAA", { ANY_ROCK } },
    { CHEST_WEST, 1, "AAA/A.A/AAA", { ANY_PLANKS } },
    { BOWL, 4, "A.A/.A.", { ANY_PLANKS } },
    { MUSHROOM_STEW, 1, "+ABC", { RED_MUSHROOM, BROWN_MUSHROOM, BOWL } },
    { BREAD, 1, "AAA", { WHEAT } },
    { BEETROOT_SOUP, 1, "+ABBBBBB", { BOWL, BEETROOT } },
    { SUGAR, 1, "A", { SUGAR_CANE } },
    { COOKIE, 8, "ABA", { WHEAT, COCOA_WEST } },
    { PUMPKIN_PIE, 1, "+ABC", { PUMPKIN, SUGAR, EGG } },
    { GOLDEN_APPLE, 1, "AAA/ABA/AAA", { GOLD_INGOT, APPLE } },
    { GOLDEN_CARROT, 1, "AAA/ABA/AAA", { GOLD_NUGGET, CARROT } },
    CAIRN_PACKED(HAY, WHEAT),
    { LANTERN, 1, "AAA/ABA/AAA", { IRON_NUGGET, TORCH } },
    { RED_DYE, 1, "A", { BEETROOT } },
    { BLAZE_POWDER, 2, "A", { BLAZE_ROD } },
    { EYE_OF_ENDER, 1, "+AB", { ENDER_PEARL, BLAZE_POWDER } },
    { FIRE_CHARGE, 3, "+ABC", { GUNPOWDER, BLAZE_POWDER, ANY_COAL } },
    { END_ROD_WEST, 4, "A/B", { BLAZE_ROD, POPPED_FRUIT } },
    { ENDER_CHEST_WEST, 1, "AAA/ABA/AAA", { OBSIDIAN, EYE_OF_ENDER } },
    CAIRN_TOOLS(ANY_PLANKS, WOODEN),
    CAIRN_TOOLS(ANY_ROCK, STONE),
    CAIRN_TOOLS(IRON_INGOT, IRON),
    CAIRN_TOOLS(GOLD_INGOT, GOLDEN),
    CAIRN_TOOLS(DIAMOND, DIAMOND),
    { SHEARS, 1, ".A/A.", { IRON_INGOT } },
    { BUCKET, 1, "A.A/.A.", { IRON_INGOT } },
    { FLINT_AND_STEEL, 1, "+AB", { IRON_INGOT, FLINT } },
    { A_BOW, 1, ".AB/A.B/.AB", { STICK, STRING } },
    { ARROW, 4, "A/B/C", { FLINT, STICK, FEATHER } },
    { A_SHIELD, 1, "ABA/AAA/.A.", { ANY_PLANKS, IRON_INGOT } },
    CAIRN_ARMOUR(LEATHER, LEATHER_CAP, LEATHER_TUNIC, LEATHER_TROUSERS, LEATHER_BOOTS),
    CAIRN_ARMOUR(IRON_INGOT, IRON_HELMET, IRON_CHESTPLATE, IRON_LEGGINGS, IRON_BOOTS),
    CAIRN_ARMOUR(GOLD_INGOT, GOLDEN_HELMET, GOLDEN_CHESTPLATE, GOLDEN_LEGGINGS, GOLDEN_BOOTS),
    CAIRN_ARMOUR(DIAMOND, DIAMOND_HELMET, DIAMOND_CHESTPLATE, DIAMOND_LEGGINGS, DIAMOND_BOOTS),
    CAIRN_WOODS(CAIRN_JOINERY, _)
    { LADDER_WEST, 3, "A.A/AAA/A.A", { STICK } },
    { GLASS_PANE, 16, "AAA/AAA", { GLASS } },
    CAIRN_COLOURS(CAIRN_STAIN, _)
    { TNT, 1, "ABA/BAB/ABA", { GUNPOWDER, ANY_SAND } },
    { LIGHTNING_ROD_WEST, 1, "A/A/A", { COPPER_INGOT } },
    { SPYGLASS, 1, "A/B/B", { AMETHYST_SHARD, COPPER_INGOT } },
    { OAK_BOAT, 1, "A.A/AAA", { OAK_PLANKS } },
    { SPRUCE_BOAT, 1, "A.A/AAA", { SPRUCE_PLANKS } },
    { BIRCH_BOAT, 1, "A.A/AAA", { BIRCH_PLANKS } },
    { JUNGLE_BOAT, 1, "A.A/AAA", { JUNGLE_PLANKS } },
    { ACACIA_BOAT, 1, "A.A/AAA", { ACACIA_PLANKS } },
    { DARK_OAK_BOAT, 1, "A.A/AAA", { DARK_OAK_PLANKS } },
    { MANGROVE_BOAT, 1, "A.A/AAA", { MANGROVE_PLANKS } },
    { IRON_BARS, 16, "AAA/AAA", { IRON_INGOT } },
    { IRON_DOOR_LEFT_WEST, 3, "AA/AA/AA", { IRON_INGOT } },
    { IRON_TRAPDOOR_WEST, 1, "AA/AA", { IRON_INGOT } },
    { STONE_BRICKS, 4, "AA/AA", { STONE } },
    { MOSSY_STONE_BRICKS, 1, "+AB", { STONE_BRICKS, ANY_MOSS } },
    { MOSSY_COBBLE, 1, "+AB", { COBBLE, ANY_MOSS } },
    { BRICKS, 1, "AA/AA", { BRICK } },
    { NETHER_BRICKS, 1, "AA/AA", { NETHER_BRICK } },
    { RED_NETHER_BRICKS, 1, "AB/BA", { NETHER_BRICK, NETHER_WART } },
    { CRIMSON_CAP, 1, "AAA/AAA/AAA", { NETHER_WART } },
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
    { QUARTZ_PILLAR, 2, "A/A", { QUARTZ_BLOCK } },
    { PURPUR, 4, "AA/AA", { POPPED_FRUIT } },
    { CUT_COPPER, 4, "AA/AA", { COPPER_BLOCK } },
    CAIRN_CUT_FROM(STONE, STONE), CAIRN_CUT_FROM(COBBLE, COBBLE), CAIRN_CUT_FROM(MOSSY_COBBLE, MOSSY_COBBLE), CAIRN_CUT_FROM(STONE_BRICK, STONE_BRICKS), CAIRN_CUT_FROM(MOSSY_STONE_BRICK, MOSSY_STONE_BRICKS),
    CAIRN_CUT_FROM(GRANITE, GRANITE), CAIRN_CUT_FROM(POLISHED_GRANITE, POLISHED_GRANITE), CAIRN_CUT_FROM(DIORITE, DIORITE), CAIRN_CUT_FROM(POLISHED_DIORITE, POLISHED_DIORITE), CAIRN_CUT_FROM(ANDESITE, ANDESITE),
    CAIRN_CUT_FROM(POLISHED_ANDESITE, POLISHED_ANDESITE), CAIRN_CUT_FROM(COBBLED_DEEPSLATE, COBBLED_DEEPSLATE), CAIRN_CUT_FROM(POLISHED_DEEPSLATE, POLISHED_DEEPSLATE), CAIRN_CUT_FROM(DEEPSLATE_BRICK, DEEPSLATE_BRICKS), CAIRN_CUT_FROM(DEEPSLATE_TILE, DEEPSLATE_TILES),
    CAIRN_CUT_FROM(BRICK, BRICKS), CAIRN_CUT_FROM(SMOOTH_SANDSTONE, SMOOTH_SANDSTONE), CAIRN_CUT_FROM(SMOOTH_RED_SANDSTONE, SMOOTH_RED_SANDSTONE), CAIRN_CUT_FROM(NETHER_BRICK, NETHER_BRICKS), CAIRN_CUT_FROM(BLACKSTONE, BLACKSTONE),
    CAIRN_CUT_FROM(POLISHED_BLACKSTONE, POLISHED_BLACKSTONE), CAIRN_CUT_FROM(BLACKSTONE_BRICK, BLACKSTONE_BRICKS), CAIRN_CUT_FROM(END_STONE_BRICK, END_STONE_BRICKS), CAIRN_CUT_FROM(PURPUR, ANY_PURPUR), CAIRN_CUT_FROM(QUARTZ, ANY_QUARTZ),
    CAIRN_CUT_FROM(SMOOTH_QUARTZ, SMOOTH_QUARTZ), CAIRN_CUT_FROM(CUT_COPPER, CUT_COPPER), CAIRN_CUT_FROM(RED_NETHER_BRICK, RED_NETHER_BRICKS),
    { SANDSTONE_STAIRS_WEST, 4, "A../AA./AAA", { ANY_SANDSTONE } }, { SANDSTONE_SLAB, 6, "AAA", { ROUGH_SANDSTONE } }, { CUT_SANDSTONE_SLAB, 6, "AAA", { CUT_SANDSTONE } },
    { RED_SANDSTONE_STAIRS_WEST, 4, "A../AA./AAA", { ANY_RED_SANDSTONE } }, { RED_SANDSTONE_SLAB, 6, "AAA", { ROUGH_RED_SANDSTONE } }, { CUT_RED_SANDSTONE_SLAB, 6, "AAA", { CUT_RED_SANDSTONE } },
    { SMOOTH_STONE_SLAB, 6, "AAA", { SMOOTH_STONE } },
    CAIRN_WALL_FROM(COBBLE, COBBLE), CAIRN_WALL_FROM(MOSSY_COBBLE, MOSSY_COBBLE), CAIRN_WALL_FROM(STONE_BRICK, STONE_BRICKS), CAIRN_WALL_FROM(MOSSY_STONE_BRICK, MOSSY_STONE_BRICKS), CAIRN_WALL_FROM(GRANITE, GRANITE),
    CAIRN_WALL_FROM(DIORITE, DIORITE), CAIRN_WALL_FROM(ANDESITE, ANDESITE), CAIRN_WALL_FROM(COBBLED_DEEPSLATE, COBBLED_DEEPSLATE), CAIRN_WALL_FROM(POLISHED_DEEPSLATE, POLISHED_DEEPSLATE), CAIRN_WALL_FROM(DEEPSLATE_BRICK, DEEPSLATE_BRICKS),
    CAIRN_WALL_FROM(DEEPSLATE_TILE, DEEPSLATE_TILES), CAIRN_WALL_FROM(BRICK, BRICKS), CAIRN_WALL_FROM(SANDSTONE, SANDSTONE), CAIRN_WALL_FROM(RED_SANDSTONE, RED_SANDSTONE), CAIRN_WALL_FROM(NETHER_BRICK, NETHER_BRICKS),
    CAIRN_WALL_FROM(BLACKSTONE, BLACKSTONE), CAIRN_WALL_FROM(POLISHED_BLACKSTONE, POLISHED_BLACKSTONE), CAIRN_WALL_FROM(BLACKSTONE_BRICK, BLACKSTONE_BRICKS), CAIRN_WALL_FROM(END_STONE_BRICK, END_STONE_BRICKS), CAIRN_WALL_FROM(RED_NETHER_BRICK, RED_NETHER_BRICKS),
    { NETHER_BRICK_FENCE, 6, "ABA/ABA", { NETHER_BRICKS, NETHER_BRICK } },
    { CHISELED_STONE_BRICKS, 1, "A/A", { STONE_BRICK_SLAB } },
    { CHISELED_SANDSTONE, 1, "A/A", { SANDSTONE_SLAB } },
    { CHISELED_RED_SANDSTONE, 1, "A/A", { RED_SANDSTONE_SLAB } },
    { CHISELED_QUARTZ, 1, "A/A", { QUARTZ_SLAB } },
    { CHISELED_DEEPSLATE, 1, "A/A", { COBBLED_DEEPSLATE_SLAB } },
    { CHISELED_BLACKSTONE, 1, "A/A", { POLISHED_BLACKSTONE_SLAB } },
    { CHISELED_NETHER_BRICKS, 1, "A/A", { NETHER_BRICK_SLAB } },
    { PURPUR_PILLAR, 1, "A/A", { PURPUR_SLAB } },
    { DRIPSTONE, 1, "AA/AA", { STALAGMITE_TIP } },
    { GLOWSTONE, 1, "AA/AA", { GLOWSTONE_DUST } },
    { AMETHYST, 1, "AA/AA", { AMETHYST_SHARD } },
    { CLAY, 1, "AA/AA", { CLAY_BALL } },
    { COARSE_SOIL, 4, "AB/BA", { SOIL, GRAVEL } },
    { MUDDY_ROOTS, 1, "+AB", { MUD, MANGROVE_ROOTS } },
    { SNOW, 1, "AA/AA", { SNOWBALL } },
    { SNOW_COVER, 6, "AAA", { SNOW } },
    { MOSS_COVER, 3, "AA", { MOSS } },
    { MELON, 1, "AAA/AAA/AAA", { MELON_SLICE } },
    { PACKED_ICE, 1, "AAA/AAA/AAA", { ICE } },
    { BLUE_ICE, 1, "AAA/AAA/AAA", { PACKED_ICE } },
    { PAPER, 3, "AAA", { SUGAR_CANE } },
    { BOOK, 1, "+AAAB", { PAPER, LEATHER } },
    { BOOKSHELF, 1, "AAA/BBB/AAA", { ANY_PLANKS, BOOK } },
    { WHITE_WOOL, 1, "AA/AA", { STRING } },
    CAIRN_COLOURS(CAIRN_BED_RECIPE, _)
    CAIRN_COLOURS(CAIRN_CARPET_RECIPE, _)
    { BONE_MEAL, 3, "A", { A_BONE } },
    { BONE_MEAL, 9, "A", { BONE } },
    { BONE, 1, "AAA/AAA/AAA", { BONE_MEAL } },
    { WHITE_DYE, 1, "A", { BONE_MEAL } },
    { WHITE_DYE, 1, "A", { LILY_OF_THE_VALLEY } },
    { LIGHT_GREY_DYE, 1, "A", { BLUET } },
    { LIGHT_GREY_DYE, 1, "A", { DAISY } },
    { LIGHT_GREY_DYE, 1, "A", { WHITE_TULIP } },
    { LIGHT_GREY_DYE, 2, "+AB", { GREY_DYE, WHITE_DYE } },
    { LIGHT_GREY_DYE, 3, "+ABB", { BLACK_DYE, WHITE_DYE } },
    // Ground charcoal supplies black pigment in Cairn.
    { BLACK_DYE, 1, "A", { CHARCOAL } },
    { GREY_DYE, 2, "+AB", { BLACK_DYE, WHITE_DYE } },
    { BROWN_DYE, 1, "A", { COCOA_WEST } },
    { RED_DYE, 1, "A", { POPPY } },
    { RED_DYE, 1, "A", { RED_TULIP } },
    { RED_DYE, 2, "A", { ROSE_BUSH } },
    { ORANGE_DYE, 1, "A", { ORANGE_TULIP } },
    { ORANGE_DYE, 2, "+AB", { RED_DYE, YELLOW_DYE } },
    { YELLOW_DYE, 1, "A", { DANDELION } },
    { YELLOW_DYE, 2, "A", { SUNFLOWER } },
    { LIME_DYE, 2, "+AB", { GREEN_DYE, WHITE_DYE } },
    { CYAN_DYE, 2, "+AB", { BLUE_DYE, GREEN_DYE } },
    { LIGHT_BLUE_DYE, 1, "A", { BLUE_ORCHID } },
    { LIGHT_BLUE_DYE, 2, "+AB", { BLUE_DYE, WHITE_DYE } },
    { BLUE_DYE, 1, "A", { LAPIS } },
    { BLUE_DYE, 1, "A", { CORNFLOWER } },
    { PURPLE_DYE, 2, "+AB", { BLUE_DYE, RED_DYE } },
    { MAGENTA_DYE, 1, "A", { ALLIUM } },
    { MAGENTA_DYE, 2, "A", { LILAC } },
    { MAGENTA_DYE, 2, "+AB", { PURPLE_DYE, PINK_DYE } },
    { MAGENTA_DYE, 3, "+ABC", { BLUE_DYE, RED_DYE, PINK_DYE } },
    { MAGENTA_DYE, 4, "+ABBC", { BLUE_DYE, RED_DYE, WHITE_DYE } },
    { PINK_DYE, 1, "A", { PINK_TULIP } },
    { PINK_DYE, 2, "A", { PEONY } },
    { PINK_DYE, 2, "+AB", { RED_DYE, WHITE_DYE } },
    CAIRN_OTHER_COLOURS(CAIRN_DYED_WOOL, _)
    CAIRN_OTHER_COLOURS(CAIRN_DYED_CARPET, _)
    CAIRN_OTHER_COLOURS(CAIRN_DYED_BED, _)
    CAIRN_COLOURS(CAIRN_DYED_TERRACOTTA, _)
    CAIRN_COLOURS(CAIRN_POWDER_RECIPE, _)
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
    CAIRN_PACKED(KELP_BLOCK, DRIED_KELP),
};
#undef CAIRN_TOOLS
#undef CAIRN_PACKED
#undef CAIRN_ARMOUR
#undef CAIRN_BED_RECIPE
#undef CAIRN_CARPET_RECIPE
#undef CAIRN_DYED_WOOL
#undef CAIRN_DYED_BED
#undef CAIRN_DYED_CARPET
#undef CAIRN_DYED_TERRACOTTA
#undef CAIRN_POWDER_RECIPE
#undef CAIRN_BARK_RECIPE
#undef CAIRN_JOINERY
#undef CAIRN_CUT_FROM
#undef CAIRN_WALL_FROM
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
        case DEEPSLATE_BRICKS: return CRACKED_DEEPSLATE_BRICKS;
        case DEEPSLATE_TILES: return CRACKED_DEEPSLATE_TILES;
        case NETHER_BRICKS: return CRACKED_NETHER_BRICKS;
        case BLACKSTONE_BRICKS: return CRACKED_BLACKSTONE_BRICKS;
        case BASALT: return SMOOTH_BASALT;
        case QUARTZ_BLOCK: return SMOOTH_QUARTZ;
        case CLAY: return TERRACOTTA;
        case CLAY_BALL: return BRICK;
        case NETHER_ROCK: return NETHER_BRICK;
        case KELP: return DRIED_KELP;
        case CHORUS_FRUIT: return POPPED_FRUIT;
        case POTATO: return BAKED_POTATO;
        case RAW_BEEF: return STEAK;
        case RAW_PORK: return COOKED_PORK;
        case RAW_MUTTON: return COOKED_MUTTON;
        case RAW_CHICKEN: return COOKED_CHICKEN;
        case CACTUS: return GREEN_DYE;
        case SEA_PICKLES: return LIME_DYE;
        case OAK_WOOD: case BIRCH_WOOD: case SPRUCE_WOOD: case JUNGLE_WOOD: case ACACIA_WOOD: case DARK_OAK_WOOD: case MANGROVE_WOOD: return CHARCOAL;
        case OAK_BARK: case BIRCH_BARK: case SPRUCE_BARK: case JUNGLE_BARK: case ACACIA_BARK: case DARK_OAK_BARK: case MANGROVE_BARK: return CHARCOAL;
        default: return AIR;
    }
}
// For how many ticks one of these burns. Zero if it is no fuel.
constexpr int burns_for(uint16_t item) {
    if (is_boat(item)) return 1200;
    if (is_log(item) || is_planks(item)) return item == CRIMSON_STEM || item == WARPED_STEM || item == CRIMSON_PLANKS || item == WARPED_PLANKS ? 0 : 300;
    if (make_of(item).grade == Grade::WOOD && item <= WOODEN_SWORD) return 200;
    if (is_wool(item) || is_carpet(item)) return is_wool(item) ? 100 : 67;
    if (item >= OAK_BARK && item <= MANGROVE_BARK) return 300;
    // Everything made of wood that grows in the overworld.
    if (item >= FIRST_FORMS && item < CRIMSON_STAIRS_WEST) return shape_of(item) == Shape::SLAB ? 150 : is_door(item) ? 200 : 300;
    switch (item) {
        case LAVA_BUCKET: return 20000;
        case COAL_BLOCK: return 16000;
        case KELP_BLOCK: return 4000;
        case BLAZE_ROD: return 2400;
        case COAL: case CHARCOAL: return 1600;
        case CRAFTING_TABLE: case CHEST_WEST: case LADDER_WEST: case MANGROVE_ROOTS: case BOOKSHELF: case A_BOW: return 300;
        case STICK: case BOWL: case DEAD_BUSH: case AZALEA: case FLOWERING_AZALEA: case PROPAGULE: return 100;
        case BAMBOO: return 50;
        default: return 0;
    }
}
// What is left of fuel that has been used up.
constexpr uint16_t leaves_behind(uint16_t item) { return item == LAVA_BUCKET ? uint16_t(BUCKET) : uint16_t(AIR); }
} // namespace cairn
