#pragma once
#include <cstdint>

namespace cairn {
// How a block fills its cell. Only a CUBE hides what is behind it.
enum class Shape : uint8_t {
    NONE,       // Air.
    CUBE,       // A full, solid cube.
    LIQUID,     // Water or lava: seen through or into, and swum in.
    PLANT,      // Two crossed pictures, one block tall. Walked through.
    TALL_PLANT, // The same, two blocks tall, drawn from its lower block.
    COVER,      // A thin layer on the block below. Walked through.
    VINE,       // One picture flat against a side. Walked through.
    CACTUS,     // A solid cube, a little narrower than its cell.
};
// What colours a block besides its picture. The colour follows the biome.
enum class Tint : uint8_t { PLAIN, GRASS, LEAVES, WATER };

// Every block, in order of its number: name in code, name in the game, shape, tint,
// pictures in art/blocks.png for the top, the sides and the bottom, and how many
// milliseconds it takes to mine by hand.
#define CAIRN_BLOCKS(X) \
    X(AIR, "Air", NONE, PLAIN, "", "", "", 0) \
    X(STONE, "Stone", CUBE, PLAIN, "stone", "stone", "stone", 750) \
    X(TURF, "Turf", CUBE, GRASS, "turf_top", "turf_side", "soil", 350) \
    X(SOIL, "Soil", CUBE, PLAIN, "soil", "soil", "soil", 300) \
    X(OAK_WOOD, "Oak wood", CUBE, PLAIN, "oak_end", "oak_bark", "oak_end", 600) \
    X(OAK_LEAVES, "Oak leaves", CUBE, LEAVES, "oak_leaves", "oak_leaves", "oak_leaves", 150) \
    X(WATER, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_TOP, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(SAND, "Sand", CUBE, PLAIN, "sand", "sand", "sand", 300) \
    X(SANDSTONE, "Sandstone", CUBE, PLAIN, "sandstone_top", "sandstone_side", "sandstone_top", 700) \
    X(RED_SAND, "Red sand", CUBE, PLAIN, "red_sand", "red_sand", "red_sand", 300) \
    X(GRAVEL, "Gravel", CUBE, PLAIN, "gravel", "gravel", "gravel", 350) \
    X(CLAY, "Clay", CUBE, PLAIN, "clay", "clay", "clay", 350) \
    X(SNOW, "Snow", CUBE, PLAIN, "snow", "snow", "snow", 200) \
    X(SNOW_COVER, "Snow cover", COVER, PLAIN, "snow", "snow", "snow", 100) \
    X(SNOWY_TURF, "Snowy turf", CUBE, PLAIN, "snow", "snowy_turf_side", "soil", 350) \
    X(ICE, "Ice", CUBE, PLAIN, "ice", "ice", "ice", 400) \
    X(PACKED_ICE, "Packed ice", CUBE, PLAIN, "packed_ice", "packed_ice", "packed_ice", 500) \
    X(COARSE_SOIL, "Coarse soil", CUBE, PLAIN, "coarse_soil", "coarse_soil", "coarse_soil", 300) \
    X(PODZOL, "Podzol", CUBE, PLAIN, "podzol_top", "podzol_side", "soil", 350) \
    X(MYCELIUM, "Mycelium", CUBE, PLAIN, "mycelium_top", "mycelium_side", "soil", 350) \
    X(TERRACOTTA, "Terracotta", CUBE, PLAIN, "terracotta", "terracotta", "terracotta", 700) \
    X(WHITE_TERRACOTTA, "White terracotta", CUBE, PLAIN, "white_terracotta", "white_terracotta", "white_terracotta", 700) \
    X(ORANGE_TERRACOTTA, "Orange terracotta", CUBE, PLAIN, "orange_terracotta", "orange_terracotta", "orange_terracotta", 700) \
    X(YELLOW_TERRACOTTA, "Yellow terracotta", CUBE, PLAIN, "yellow_terracotta", "yellow_terracotta", "yellow_terracotta", 700) \
    X(BROWN_TERRACOTTA, "Brown terracotta", CUBE, PLAIN, "brown_terracotta", "brown_terracotta", "brown_terracotta", 700) \
    X(RED_TERRACOTTA, "Red terracotta", CUBE, PLAIN, "red_terracotta", "red_terracotta", "red_terracotta", 700) \
    X(GREY_TERRACOTTA, "Grey terracotta", CUBE, PLAIN, "grey_terracotta", "grey_terracotta", "grey_terracotta", 700) \
    X(MOSSY_COBBLE, "Mossy cobble", CUBE, PLAIN, "mossy_cobble", "mossy_cobble", "mossy_cobble", 800) \
    X(CALCITE, "Calcite", CUBE, PLAIN, "calcite", "calcite", "calcite", 700) \
    X(OBSIDIAN, "Obsidian", CUBE, PLAIN, "obsidian", "obsidian", "obsidian", 3000) \
    X(BEDROCK, "Bedrock", CUBE, PLAIN, "bedrock", "bedrock", "bedrock", 0) \
    X(LAVA, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_TOP, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(BIRCH_WOOD, "Birch wood", CUBE, PLAIN, "birch_end", "birch_bark", "birch_end", 600) \
    X(BIRCH_LEAVES, "Birch leaves", CUBE, PLAIN, "birch_leaves", "birch_leaves", "birch_leaves", 150) \
    X(SPRUCE_WOOD, "Spruce wood", CUBE, PLAIN, "spruce_end", "spruce_bark", "spruce_end", 600) \
    X(SPRUCE_LEAVES, "Spruce leaves", CUBE, PLAIN, "spruce_leaves", "spruce_leaves", "spruce_leaves", 150) \
    X(JUNGLE_WOOD, "Jungle wood", CUBE, PLAIN, "jungle_end", "jungle_bark", "jungle_end", 600) \
    X(JUNGLE_LEAVES, "Jungle leaves", CUBE, LEAVES, "jungle_leaves", "jungle_leaves", "jungle_leaves", 150) \
    X(ACACIA_WOOD, "Acacia wood", CUBE, PLAIN, "acacia_end", "acacia_bark", "acacia_end", 600) \
    X(ACACIA_LEAVES, "Acacia leaves", CUBE, LEAVES, "acacia_leaves", "acacia_leaves", "acacia_leaves", 150) \
    X(DARK_OAK_WOOD, "Dark oak wood", CUBE, PLAIN, "dark_oak_end", "dark_oak_bark", "dark_oak_end", 600) \
    X(DARK_OAK_LEAVES, "Dark oak leaves", CUBE, LEAVES, "dark_oak_leaves", "dark_oak_leaves", "dark_oak_leaves", 150) \
    X(BROWN_CAP, "Brown mushroom cap", CUBE, PLAIN, "brown_cap", "brown_cap", "cap_inside", 200) \
    X(RED_CAP, "Red mushroom cap", CUBE, PLAIN, "red_cap", "red_cap", "cap_inside", 200) \
    X(MUSHROOM_STEM, "Mushroom stem", CUBE, PLAIN, "cap_inside", "mushroom_stem", "cap_inside", 200) \
    X(PUMPKIN, "Pumpkin", CUBE, PLAIN, "pumpkin_top", "pumpkin_side", "pumpkin_top", 500) \
    X(MELON, "Melon", CUBE, PLAIN, "melon_top", "melon_side", "melon_top", 500) \
    X(CACTUS, "Cactus", CACTUS, PLAIN, "cactus_top", "cactus_side", "cactus_top", 300) \
    X(GRASS, "Grass", PLANT, GRASS, "grass", "grass", "grass", 50) \
    X(FERN, "Fern", PLANT, GRASS, "fern", "fern", "fern", 50) \
    X(DEAD_BUSH, "Dead bush", PLANT, PLAIN, "dead_bush", "dead_bush", "dead_bush", 50) \
    X(DANDELION, "Dandelion", PLANT, PLAIN, "dandelion", "dandelion", "dandelion", 50) \
    X(POPPY, "Poppy", PLANT, PLAIN, "poppy", "poppy", "poppy", 50) \
    X(BLUE_ORCHID, "Blue orchid", PLANT, PLAIN, "blue_orchid", "blue_orchid", "blue_orchid", 50) \
    X(ALLIUM, "Allium", PLANT, PLAIN, "allium", "allium", "allium", 50) \
    X(BLUET, "Azure bluet", PLANT, PLAIN, "bluet", "bluet", "bluet", 50) \
    X(RED_TULIP, "Red tulip", PLANT, PLAIN, "red_tulip", "red_tulip", "red_tulip", 50) \
    X(ORANGE_TULIP, "Orange tulip", PLANT, PLAIN, "orange_tulip", "orange_tulip", "orange_tulip", 50) \
    X(WHITE_TULIP, "White tulip", PLANT, PLAIN, "white_tulip", "white_tulip", "white_tulip", 50) \
    X(PINK_TULIP, "Pink tulip", PLANT, PLAIN, "pink_tulip", "pink_tulip", "pink_tulip", 50) \
    X(DAISY, "Oxeye daisy", PLANT, PLAIN, "daisy", "daisy", "daisy", 50) \
    X(BROWN_MUSHROOM, "Brown mushroom", PLANT, PLAIN, "brown_mushroom", "brown_mushroom", "brown_mushroom", 50) \
    X(RED_MUSHROOM, "Red mushroom", PLANT, PLAIN, "red_mushroom", "red_mushroom", "red_mushroom", 50) \
    X(SUGAR_CANE, "Sugar cane", PLANT, GRASS, "sugar_cane", "sugar_cane", "sugar_cane", 50) \
    X(TALL_GRASS, "Tall grass", TALL_PLANT, GRASS, "tall_grass_top", "tall_grass_bottom", "", 50) \
    X(LARGE_FERN, "Large fern", TALL_PLANT, GRASS, "large_fern_top", "large_fern_bottom", "", 50) \
    X(SUNFLOWER, "Sunflower", TALL_PLANT, PLAIN, "sunflower_top", "sunflower_bottom", "", 50) \
    X(LILAC, "Lilac", TALL_PLANT, PLAIN, "lilac_top", "lilac_bottom", "", 50) \
    X(ROSE_BUSH, "Rose bush", TALL_PLANT, PLAIN, "rose_bush_top", "rose_bush_bottom", "", 50) \
    X(PEONY, "Peony", TALL_PLANT, PLAIN, "peony_top", "peony_bottom", "", 50) \
    X(LILY_PAD, "Lily pad", COVER, LEAVES, "lily_pad", "", "", 50) \
    X(VINE_WEST, "Vines", VINE, LEAVES, "vine", "vine", "vine", 100) \
    X(VINE_EAST, "Vines", VINE, LEAVES, "vine", "vine", "vine", 100) \
    X(VINE_NORTH, "Vines", VINE, LEAVES, "vine", "vine", "vine", 100) \
    X(VINE_SOUTH, "Vines", VINE, LEAVES, "vine", "vine", "vine", 100) \
    X(NETHER_ROCK, "Nether rock", CUBE, PLAIN, "nether_rock", "nether_rock", "nether_rock", 250) \
    X(SOUL_SAND, "Soul sand", CUBE, PLAIN, "soul_sand", "soul_sand", "soul_sand", 350) \
    X(GLOWSTONE, "Glowstone", CUBE, PLAIN, "glowstone", "glowstone", "glowstone", 300) \
    X(QUARTZ_ORE, "Quartz ore", CUBE, PLAIN, "quartz_ore", "quartz_ore", "quartz_ore", 800) \
    X(MAGMA, "Magma", CUBE, PLAIN, "magma", "magma", "magma", 400) \
    X(END_STONE, "End stone", CUBE, PLAIN, "end_stone", "end_stone", "end_stone", 800)

// Numbers are for good once a world has been saved: add new blocks at the end.
enum Block : uint16_t {
#define X(id, name, shape, tint, top, side, bottom, ms) id,
    CAIRN_BLOCKS(X)
#undef X
    BLOCK_COUNT
};
struct BlockType {
    const char *name;
    Shape shape;
    Tint tint;
    const char *top, *side, *bottom;
    int mining_ms;
};
inline constexpr BlockType BLOCKS[BLOCK_COUNT] = {
#define X(id, name, shape, tint, top, side, bottom, ms) { name, Shape::shape, Tint::tint, top, side, bottom, ms },
    CAIRN_BLOCKS(X)
#undef X
};

constexpr Shape shape_of(uint16_t block) { return block < BLOCK_COUNT ? BLOCKS[block].shape : Shape::CUBE; }
constexpr bool is_cube(uint16_t block) { return shape_of(block) == Shape::CUBE; }
constexpr bool is_solid(uint16_t block) { return is_cube(block) || block == CACTUS; }
constexpr bool is_water(uint16_t block) { return block == WATER || block == WATER_TOP; }
constexpr bool is_lava(uint16_t block) { return block == LAVA || block == LAVA_TOP; }
// Grass, vines, water and a thin cover of snow give way to a block placed there,
// and leave nothing behind when mined.
constexpr bool is_loose(uint16_t block) {
    const Shape s = shape_of(block);
    return s == Shape::NONE || s == Shape::LIQUID || s == Shape::VINE || block == SNOW_COVER || block == GRASS || block == FERN ||
            block == DEAD_BUSH || block == TALL_GRASS || block == LARGE_FERN;
}
// What falls apart without a block below it.
constexpr bool needs_ground(uint16_t block) {
    const Shape s = shape_of(block);
    return s == Shape::PLANT || s == Shape::TALL_PLANT || s == Shape::COVER || s == Shape::CACTUS;
}
constexpr bool is_leaves(uint16_t block) {
    return block == OAK_LEAVES || block == BIRCH_LEAVES || block == SPRUCE_LEAVES || block == JUNGLE_LEAVES || block == ACACIA_LEAVES || block == DARK_OAK_LEAVES;
}
} // namespace cairn
