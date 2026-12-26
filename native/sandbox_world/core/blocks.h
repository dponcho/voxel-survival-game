#pragma once
#include <cstdint>
#include <initializer_list>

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
    LATTICE,    // A solid cube with holes in its picture. It hides nothing.
    SLAB,       // The lower half of a cube, solid.
    STALK,      // A thin, solid post. Blocks above each other are drawn as one.
    SPIKE,      // Two crossed pictures around a thin, solid middle.
    BRANCH,     // A thick, solid post that reaches out to its own kind and to the ground.
    HANGING,    // Two crossed pictures that hang from the block above. Walked through.
    PAD,        // A flat leaf on top of two crossed pictures. Walked through.
    WATER_PLANT, // Water with two crossed pictures in it.
    POD,        // A small solid box that hangs on a side.
    TORCH,      // A stick on the ground or, leaning, on a side. Walked through.
    CHEST,      // A solid box, a little smaller than its cell, or half of a wider one.
    POWDER,     // Looks like a cube, but whoever steps on it sinks in.
    BED,        // Half of a bed: a solid box on short legs, a little higher than half its cell.
    PORTAL,     // A shining film that stands upright in the middle of its cell. Walked through.
};
// What colours a block besides its picture. The colour follows the biome.
enum class Tint : uint8_t { PLAIN, GRASS, LEAVES, WATER };

// What a block is best taken apart with, and what that has to be made of at least for the
// player to get anything out of it. Bare hands do for ANY. The last ones are for no block: they
// say what else wears out with use.
enum class Tool : uint8_t { NONE, PICKAXE, AXE, SHOVEL, HOE, SWORD, SHEARS, BOW, LIGHTER, SHIELD, HELMET, CHESTPLATE, LEGGINGS, BOOTS };
enum class Grade : uint8_t { ANY, WOOD, STONE, IRON, DIAMOND };

// The sixteen colours that wool can have, in the order of their numbers: name in code, name in
// the game and in the names of pictures.
#define CAIRN_COLOURS(FORM, X) FORM(X, WHITE, "White", "white") CAIRN_OTHER_COLOURS(FORM, X)
#define CAIRN_OTHER_COLOURS(FORM, X) \
    FORM(X, ORANGE, "Orange", "orange") FORM(X, MAGENTA, "Magenta", "magenta") FORM(X, LIGHT_BLUE, "Light blue", "light_blue") \
    FORM(X, YELLOW, "Yellow", "yellow") FORM(X, LIME, "Lime", "lime") FORM(X, PINK, "Pink", "pink") FORM(X, GREY, "Grey", "grey") \
    FORM(X, LIGHT_GREY, "Light grey", "light_grey") FORM(X, CYAN, "Cyan", "cyan") FORM(X, PURPLE, "Purple", "purple") FORM(X, BLUE, "Blue", "blue") \
    FORM(X, BROWN, "Brown", "brown") FORM(X, GREEN, "Green", "green") FORM(X, RED, "Red", "red") FORM(X, BLACK, "Black", "black")
constexpr int COLOURS = 16;
#define CAIRN_WOOL(X, id, name, picture) X(id##_WOOL, name " wool", CUBE, PLAIN, picture "_wool", picture "_wool", picture "_wool", 80, NONE, ANY)
#define CAIRN_CARPET(X, id, name, picture) X(id##_CARPET, name " carpet", COVER, PLAIN, picture "_wool", picture "_wool", picture "_wool", 10, NONE, ANY)
// Colours of clay that is nowhere in the land, in the same order.
#define CAIRN_POTTERS_COLOURS(FORM, X) \
    FORM(X, MAGENTA, "Magenta", "magenta") FORM(X, LIGHT_BLUE, "Light blue", "light_blue") FORM(X, LIME, "Lime", "lime") FORM(X, PINK, "Pink", "pink") \
    FORM(X, LIGHT_GREY, "Light grey", "light_grey") FORM(X, CYAN, "Cyan", "cyan") FORM(X, PURPLE, "Purple", "purple") FORM(X, BLUE, "Blue", "blue") \
    FORM(X, GREEN, "Green", "green") FORM(X, BLACK, "Black", "black")
#define CAIRN_TERRACOTTA(X, id, name, picture) X(id##_TERRACOTTA, name " terracotta", CUBE, PLAIN, picture "_terracotta", picture "_terracotta", picture "_terracotta", 125, PICKAXE, WOOD)
// A powder falls like sand, and sets as soon as water touches it.
#define CAIRN_POWDER(X, id, name, picture) X(id##_POWDER, name " concrete powder", CUBE, PLAIN, picture "_powder", picture "_powder", picture "_powder", 50, SHOVEL, ANY)
#define CAIRN_CONCRETE(X, id, name, picture) X(id##_CONCRETE, name " concrete", CUBE, PLAIN, picture "_concrete", picture "_concrete", picture "_concrete", 180, PICKAXE, WOOD)
// Wood with bark on all its sides.
#define CAIRN_BARK(X, id, name, picture) X(id##_BARK, name " bark", CUBE, PLAIN, picture, picture, picture, 200, AXE, ANY)
// The sides stand for the way from its foot to its head.
#define CAIRN_BED_PART(X, id, name, top, side) \
    X(id##_WEST, name, BED, PLAIN, top, side, "bed_legs", 20, NONE, ANY) X(id##_EAST, name, BED, PLAIN, top, side, "bed_legs", 20, NONE, ANY) \
    X(id##_NORTH, name, BED, PLAIN, top, side, "bed_legs", 20, NONE, ANY) X(id##_SOUTH, name, BED, PLAIN, top, side, "bed_legs", 20, NONE, ANY)
#define CAIRN_BED(X, id, name, picture) \
    CAIRN_BED_PART(X, id##_BED_FOOT, name " bed", picture "_bed_foot", picture "_bed_side") CAIRN_BED_PART(X, id##_BED_HEAD, name " bed", picture "_bed_head", picture "_bed_side")

// Every block, in order of its number: name in code, name in the game, shape, tint,
// pictures in art/blocks.png for the top, the sides and the bottom (or for the front, if it
// has one), its hardness in Java Edition times 100, or -1 if nothing gets through it, and
// the tool for it.
#define CAIRN_BLOCKS(X) \
    X(AIR, "Air", NONE, PLAIN, "", "", "", 0, NONE, ANY) \
    X(STONE, "Stone", CUBE, PLAIN, "stone", "stone", "stone", 150, PICKAXE, WOOD) \
    X(TURF, "Turf", CUBE, GRASS, "turf_top", "turf_side", "soil", 60, SHOVEL, ANY) \
    X(SOIL, "Soil", CUBE, PLAIN, "soil", "soil", "soil", 50, SHOVEL, ANY) \
    X(OAK_WOOD, "Oak wood", CUBE, PLAIN, "oak_end", "oak_bark", "oak_end", 200, AXE, ANY) \
    X(OAK_LEAVES, "Oak leaves", CUBE, LEAVES, "oak_leaves", "oak_leaves", "oak_leaves", 20, HOE, ANY) \
    X(WATER, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_TOP, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(SAND, "Sand", CUBE, PLAIN, "sand", "sand", "sand", 50, SHOVEL, ANY) \
    X(SANDSTONE, "Sandstone", CUBE, PLAIN, "sandstone_top", "sandstone_side", "sandstone_top", 80, PICKAXE, WOOD) \
    X(RED_SAND, "Red sand", CUBE, PLAIN, "red_sand", "red_sand", "red_sand", 50, SHOVEL, ANY) \
    X(GRAVEL, "Gravel", CUBE, PLAIN, "gravel", "gravel", "gravel", 60, SHOVEL, ANY) \
    X(CLAY, "Clay", CUBE, PLAIN, "clay", "clay", "clay", 60, SHOVEL, ANY) \
    X(SNOW, "Snow", CUBE, PLAIN, "snow", "snow", "snow", 20, SHOVEL, WOOD) \
    X(SNOW_COVER, "Snow cover", COVER, PLAIN, "snow", "snow", "snow", 10, SHOVEL, WOOD) \
    X(SNOWY_TURF, "Snowy turf", CUBE, PLAIN, "snow", "snowy_turf_side", "soil", 60, SHOVEL, ANY) \
    X(ICE, "Ice", CUBE, PLAIN, "ice", "ice", "ice", 50, PICKAXE, ANY) \
    X(PACKED_ICE, "Packed ice", CUBE, PLAIN, "packed_ice", "packed_ice", "packed_ice", 50, PICKAXE, ANY) \
    X(COARSE_SOIL, "Coarse soil", CUBE, PLAIN, "coarse_soil", "coarse_soil", "coarse_soil", 50, SHOVEL, ANY) \
    X(PODZOL, "Podzol", CUBE, PLAIN, "podzol_top", "podzol_side", "soil", 50, SHOVEL, ANY) \
    X(MYCELIUM, "Mycelium", CUBE, PLAIN, "mycelium_top", "mycelium_side", "soil", 60, SHOVEL, ANY) \
    X(TERRACOTTA, "Terracotta", CUBE, PLAIN, "terracotta", "terracotta", "terracotta", 125, PICKAXE, WOOD) \
    X(WHITE_TERRACOTTA, "White terracotta", CUBE, PLAIN, "white_terracotta", "white_terracotta", "white_terracotta", 125, PICKAXE, WOOD) \
    X(ORANGE_TERRACOTTA, "Orange terracotta", CUBE, PLAIN, "orange_terracotta", "orange_terracotta", "orange_terracotta", 125, PICKAXE, WOOD) \
    X(YELLOW_TERRACOTTA, "Yellow terracotta", CUBE, PLAIN, "yellow_terracotta", "yellow_terracotta", "yellow_terracotta", 125, PICKAXE, WOOD) \
    X(BROWN_TERRACOTTA, "Brown terracotta", CUBE, PLAIN, "brown_terracotta", "brown_terracotta", "brown_terracotta", 125, PICKAXE, WOOD) \
    X(RED_TERRACOTTA, "Red terracotta", CUBE, PLAIN, "red_terracotta", "red_terracotta", "red_terracotta", 125, PICKAXE, WOOD) \
    X(GREY_TERRACOTTA, "Grey terracotta", CUBE, PLAIN, "grey_terracotta", "grey_terracotta", "grey_terracotta", 125, PICKAXE, WOOD) \
    X(MOSSY_COBBLE, "Mossy cobble", CUBE, PLAIN, "mossy_cobble", "mossy_cobble", "mossy_cobble", 200, PICKAXE, WOOD) \
    X(CALCITE, "Calcite", CUBE, PLAIN, "calcite", "calcite", "calcite", 75, PICKAXE, WOOD) \
    X(OBSIDIAN, "Obsidian", CUBE, PLAIN, "obsidian", "obsidian", "obsidian", 5000, PICKAXE, DIAMOND) \
    X(BEDROCK, "Bedrock", CUBE, PLAIN, "bedrock", "bedrock", "bedrock", -1, NONE, ANY) \
    X(LAVA, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_TOP, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(BIRCH_WOOD, "Birch wood", CUBE, PLAIN, "birch_end", "birch_bark", "birch_end", 200, AXE, ANY) \
    X(BIRCH_LEAVES, "Birch leaves", CUBE, PLAIN, "birch_leaves", "birch_leaves", "birch_leaves", 20, HOE, ANY) \
    X(SPRUCE_WOOD, "Spruce wood", CUBE, PLAIN, "spruce_end", "spruce_bark", "spruce_end", 200, AXE, ANY) \
    X(SPRUCE_LEAVES, "Spruce leaves", CUBE, PLAIN, "spruce_leaves", "spruce_leaves", "spruce_leaves", 20, HOE, ANY) \
    X(JUNGLE_WOOD, "Jungle wood", CUBE, PLAIN, "jungle_end", "jungle_bark", "jungle_end", 200, AXE, ANY) \
    X(JUNGLE_LEAVES, "Jungle leaves", CUBE, LEAVES, "jungle_leaves", "jungle_leaves", "jungle_leaves", 20, HOE, ANY) \
    X(ACACIA_WOOD, "Acacia wood", CUBE, PLAIN, "acacia_end", "acacia_bark", "acacia_end", 200, AXE, ANY) \
    X(ACACIA_LEAVES, "Acacia leaves", CUBE, LEAVES, "acacia_leaves", "acacia_leaves", "acacia_leaves", 20, HOE, ANY) \
    X(DARK_OAK_WOOD, "Dark oak wood", CUBE, PLAIN, "dark_oak_end", "dark_oak_bark", "dark_oak_end", 200, AXE, ANY) \
    X(DARK_OAK_LEAVES, "Dark oak leaves", CUBE, LEAVES, "dark_oak_leaves", "dark_oak_leaves", "dark_oak_leaves", 20, HOE, ANY) \
    X(BROWN_CAP, "Brown mushroom cap", CUBE, PLAIN, "brown_cap", "brown_cap", "cap_inside", 20, AXE, ANY) \
    X(RED_CAP, "Red mushroom cap", CUBE, PLAIN, "red_cap", "red_cap", "cap_inside", 20, AXE, ANY) \
    X(MUSHROOM_STEM, "Mushroom stem", CUBE, PLAIN, "cap_inside", "mushroom_stem", "cap_inside", 20, AXE, ANY) \
    X(PUMPKIN, "Pumpkin", CUBE, PLAIN, "pumpkin_top", "pumpkin_side", "pumpkin_top", 100, AXE, ANY) \
    X(MELON, "Melon", CUBE, PLAIN, "melon_top", "melon_side", "melon_top", 100, AXE, ANY) \
    X(CACTUS, "Cactus", CACTUS, PLAIN, "cactus_top", "cactus_side", "cactus_top", 40, NONE, ANY) \
    X(GRASS, "Grass", PLANT, GRASS, "grass", "grass", "grass", 0, NONE, ANY) \
    X(FERN, "Fern", PLANT, GRASS, "fern", "fern", "fern", 0, NONE, ANY) \
    X(DEAD_BUSH, "Dead bush", PLANT, PLAIN, "dead_bush", "dead_bush", "dead_bush", 0, NONE, ANY) \
    X(DANDELION, "Dandelion", PLANT, PLAIN, "dandelion", "dandelion", "dandelion", 0, NONE, ANY) \
    X(POPPY, "Poppy", PLANT, PLAIN, "poppy", "poppy", "poppy", 0, NONE, ANY) \
    X(BLUE_ORCHID, "Blue orchid", PLANT, PLAIN, "blue_orchid", "blue_orchid", "blue_orchid", 0, NONE, ANY) \
    X(ALLIUM, "Allium", PLANT, PLAIN, "allium", "allium", "allium", 0, NONE, ANY) \
    X(BLUET, "Azure bluet", PLANT, PLAIN, "bluet", "bluet", "bluet", 0, NONE, ANY) \
    X(RED_TULIP, "Red tulip", PLANT, PLAIN, "red_tulip", "red_tulip", "red_tulip", 0, NONE, ANY) \
    X(ORANGE_TULIP, "Orange tulip", PLANT, PLAIN, "orange_tulip", "orange_tulip", "orange_tulip", 0, NONE, ANY) \
    X(WHITE_TULIP, "White tulip", PLANT, PLAIN, "white_tulip", "white_tulip", "white_tulip", 0, NONE, ANY) \
    X(PINK_TULIP, "Pink tulip", PLANT, PLAIN, "pink_tulip", "pink_tulip", "pink_tulip", 0, NONE, ANY) \
    X(DAISY, "Oxeye daisy", PLANT, PLAIN, "daisy", "daisy", "daisy", 0, NONE, ANY) \
    X(BROWN_MUSHROOM, "Brown mushroom", PLANT, PLAIN, "brown_mushroom", "brown_mushroom", "brown_mushroom", 0, NONE, ANY) \
    X(RED_MUSHROOM, "Red mushroom", PLANT, PLAIN, "red_mushroom", "red_mushroom", "red_mushroom", 0, NONE, ANY) \
    X(SUGAR_CANE, "Sugar cane", PLANT, GRASS, "sugar_cane", "sugar_cane", "sugar_cane", 0, NONE, ANY) \
    X(TALL_GRASS, "Tall grass", TALL_PLANT, GRASS, "tall_grass_top", "tall_grass_bottom", "", 0, NONE, ANY) \
    X(LARGE_FERN, "Large fern", TALL_PLANT, GRASS, "large_fern_top", "large_fern_bottom", "", 0, NONE, ANY) \
    X(SUNFLOWER, "Sunflower", TALL_PLANT, PLAIN, "sunflower_top", "sunflower_bottom", "", 0, NONE, ANY) \
    X(LILAC, "Lilac", TALL_PLANT, PLAIN, "lilac_top", "lilac_bottom", "", 0, NONE, ANY) \
    X(ROSE_BUSH, "Rose bush", TALL_PLANT, PLAIN, "rose_bush_top", "rose_bush_bottom", "", 0, NONE, ANY) \
    X(PEONY, "Peony", TALL_PLANT, PLAIN, "peony_top", "peony_bottom", "", 0, NONE, ANY) \
    X(LILY_PAD, "Lily pad", COVER, LEAVES, "lily_pad", "", "", 0, NONE, ANY) \
    X(VINE_WEST, "Vines", VINE, LEAVES, "vine", "vine", "vine", 20, AXE, ANY) \
    X(VINE_EAST, "Vines", VINE, LEAVES, "vine", "vine", "vine", 20, AXE, ANY) \
    X(VINE_NORTH, "Vines", VINE, LEAVES, "vine", "vine", "vine", 20, AXE, ANY) \
    X(VINE_SOUTH, "Vines", VINE, LEAVES, "vine", "vine", "vine", 20, AXE, ANY) \
    X(NETHER_ROCK, "Nether rock", CUBE, PLAIN, "nether_rock", "nether_rock", "nether_rock", 40, PICKAXE, WOOD) \
    X(SOUL_SAND, "Soul sand", CUBE, PLAIN, "soul_sand", "soul_sand", "soul_sand", 50, SHOVEL, ANY) \
    X(GLOWSTONE, "Glowstone", CUBE, PLAIN, "glowstone", "glowstone", "glowstone", 30, NONE, ANY) \
    X(QUARTZ_ORE, "Quartz ore", CUBE, PLAIN, "quartz_ore", "quartz_ore", "quartz_ore", 300, PICKAXE, WOOD) \
    X(MAGMA, "Magma", CUBE, PLAIN, "magma", "magma", "magma", 50, PICKAXE, WOOD) \
    X(END_STONE, "End stone", CUBE, PLAIN, "end_stone", "end_stone", "end_stone", 300, PICKAXE, WOOD) \
    X(BAMBOO, "Bamboo", STALK, PLAIN, "bamboo_end", "bamboo", "bamboo_leaves", 100, AXE, ANY) \
    X(BAMBOO_TOP, "Bamboo", STALK, PLAIN, "bamboo_end", "bamboo", "bamboo_leaves", 100, AXE, ANY) \
    X(MANGROVE_WOOD, "Mangrove wood", CUBE, PLAIN, "mangrove_end", "mangrove_bark", "mangrove_end", 200, AXE, ANY) \
    X(MANGROVE_LEAVES, "Mangrove leaves", CUBE, LEAVES, "mangrove_leaves", "mangrove_leaves", "mangrove_leaves", 20, HOE, ANY) \
    X(MANGROVE_ROOTS, "Mangrove roots", LATTICE, PLAIN, "mangrove_roots_top", "mangrove_roots", "mangrove_roots_top", 70, AXE, ANY) \
    X(MUD, "Mud", CUBE, PLAIN, "mud", "mud", "mud", 50, SHOVEL, ANY) \
    X(MUDDY_ROOTS, "Muddy roots", CUBE, PLAIN, "muddy_roots_top", "muddy_roots", "muddy_roots_top", 70, SHOVEL, ANY) \
    X(MOSS, "Moss", CUBE, PLAIN, "moss", "moss", "moss", 10, HOE, ANY) \
    X(MOSS_COVER, "Moss carpet", COVER, PLAIN, "moss", "moss", "moss", 10, HOE, ANY) \
    X(AZALEA, "Azalea", LATTICE, PLAIN, "azalea_top", "azalea_side", "azalea_top", 0, NONE, ANY) \
    X(FLOWERING_AZALEA, "Flowering azalea", LATTICE, PLAIN, "flowering_azalea_top", "flowering_azalea_side", "azalea_top", 0, NONE, ANY) \
    X(AZALEA_LEAVES, "Azalea leaves", CUBE, PLAIN, "azalea_leaves", "azalea_leaves", "azalea_leaves", 20, HOE, ANY) \
    X(FLOWERING_LEAVES, "Flowering azalea leaves", CUBE, PLAIN, "flowering_leaves", "flowering_leaves", "flowering_leaves", 20, HOE, ANY) \
    X(ROOTED_SOIL, "Rooted soil", CUBE, PLAIN, "rooted_soil", "rooted_soil", "rooted_soil", 50, SHOVEL, ANY) \
    X(HANGING_ROOTS, "Hanging roots", HANGING, PLAIN, "hanging_roots", "", "", 0, NONE, ANY) \
    X(CAVE_VINES, "Cave vines", HANGING, PLAIN, "cave_vines", "", "", 0, NONE, ANY) \
    X(GLOW_BERRIES, "Glow berries", HANGING, PLAIN, "glow_berries", "", "", 0, NONE, ANY) \
    X(SPORE_BLOSSOM, "Spore blossom", HANGING, PLAIN, "spore_blossom", "", "", 0, NONE, ANY) \
    X(SMALL_DRIPLEAF, "Small dripleaf", TALL_PLANT, PLAIN, "small_dripleaf_top", "small_dripleaf_bottom", "", 0, NONE, ANY) \
    X(BIG_DRIPLEAF, "Big dripleaf", PAD, PLAIN, "big_dripleaf", "dripleaf_stem", "", 10, AXE, ANY) \
    X(DRIPSTONE, "Dripstone", CUBE, PLAIN, "dripstone", "dripstone", "dripstone", 150, PICKAXE, WOOD) \
    X(STALAGMITE, "Stalagmite", SPIKE, PLAIN, "stalagmite", "", "", 150, PICKAXE, ANY) \
    X(STALAGMITE_TIP, "Stalagmite", SPIKE, PLAIN, "stalagmite_tip", "", "", 150, PICKAXE, ANY) \
    X(STALACTITE, "Stalactite", SPIKE, PLAIN, "stalactite", "", "", 150, PICKAXE, ANY) \
    X(STALACTITE_TIP, "Stalactite", SPIKE, PLAIN, "stalactite_tip", "", "", 150, PICKAXE, ANY) \
    X(DEEPSLATE, "Deepslate", CUBE, PLAIN, "deepslate_top", "deepslate", "deepslate_top", 300, PICKAXE, WOOD) \
    X(SCULK, "Sculk", CUBE, PLAIN, "sculk", "sculk", "sculk", 20, HOE, ANY) \
    X(SCULK_VEIN, "Sculk vein", COVER, PLAIN, "sculk_vein", "", "", 20, HOE, ANY) \
    X(SCULK_SENSOR, "Sculk sensor", SLAB, PLAIN, "sculk_sensor_top", "sculk_sensor_side", "sculk", 150, HOE, ANY) \
    X(SCULK_SHRIEKER, "Sculk shrieker", SLAB, PLAIN, "sculk_shrieker_top", "sculk_shrieker_side", "sculk", 300, HOE, ANY) \
    X(SCULK_CATALYST, "Sculk catalyst", CUBE, PLAIN, "sculk_catalyst_top", "sculk_catalyst_side", "sculk", 300, HOE, ANY) \
    X(SOUL_SOIL, "Soul soil", CUBE, PLAIN, "soul_soil", "soul_soil", "soul_soil", 50, SHOVEL, ANY) \
    X(BASALT, "Basalt", CUBE, PLAIN, "basalt_top", "basalt_side", "basalt_top", 125, PICKAXE, WOOD) \
    X(BLACKSTONE, "Blackstone", CUBE, PLAIN, "blackstone", "blackstone", "blackstone", 150, PICKAXE, WOOD) \
    X(BONE, "Bone block", CUBE, PLAIN, "bone_top", "bone_side", "bone_top", 200, PICKAXE, WOOD) \
    X(CRIMSON_TURF, "Crimson turf", CUBE, PLAIN, "crimson_turf_top", "crimson_turf_side", "nether_rock", 40, PICKAXE, WOOD) \
    X(WARPED_TURF, "Warped turf", CUBE, PLAIN, "warped_turf_top", "warped_turf_side", "nether_rock", 40, PICKAXE, WOOD) \
    X(CRIMSON_STEM, "Crimson stem", CUBE, PLAIN, "crimson_stem_end", "crimson_stem_side", "crimson_stem_end", 200, AXE, ANY) \
    X(WARPED_STEM, "Warped stem", CUBE, PLAIN, "warped_stem_end", "warped_stem_side", "warped_stem_end", 200, AXE, ANY) \
    X(CRIMSON_CAP, "Crimson wart", CUBE, PLAIN, "crimson_cap", "crimson_cap", "crimson_cap", 100, HOE, ANY) \
    X(WARPED_CAP, "Warped wart", CUBE, PLAIN, "warped_cap", "warped_cap", "warped_cap", 100, HOE, ANY) \
    X(FUNGUS_LIGHT, "Fungus light", CUBE, PLAIN, "fungus_light", "fungus_light", "fungus_light", 100, HOE, ANY) \
    X(CRIMSON_ROOTS, "Crimson roots", PLANT, PLAIN, "crimson_roots", "crimson_roots", "crimson_roots", 0, NONE, ANY) \
    X(WARPED_ROOTS, "Warped roots", PLANT, PLAIN, "warped_roots", "warped_roots", "warped_roots", 0, NONE, ANY) \
    X(NETHER_SPROUTS, "Nether sprouts", PLANT, PLAIN, "nether_sprouts", "nether_sprouts", "nether_sprouts", 0, NONE, ANY) \
    X(CRIMSON_FUNGUS, "Crimson fungus", PLANT, PLAIN, "crimson_fungus", "crimson_fungus", "crimson_fungus", 0, NONE, ANY) \
    X(WARPED_FUNGUS, "Warped fungus", PLANT, PLAIN, "warped_fungus", "warped_fungus", "warped_fungus", 0, NONE, ANY) \
    X(WEEPING_VINES, "Weeping vines", HANGING, PLAIN, "weeping_vines", "", "", 0, NONE, ANY) \
    X(TWISTING_VINES, "Twisting vines", PLANT, PLAIN, "twisting_vines", "twisting_vines", "twisting_vines", 0, NONE, ANY) \
    X(FIRE, "Fire", PLANT, PLAIN, "fire", "fire", "fire", 0, NONE, ANY) \
    X(SOUL_FIRE, "Soul fire", PLANT, PLAIN, "soul_fire", "soul_fire", "soul_fire", 0, NONE, ANY) \
    X(CHORUS_PLANT, "Chorus plant", BRANCH, PLAIN, "chorus_plant", "chorus_plant", "chorus_plant", 40, AXE, ANY) \
    X(CHORUS_FLOWER, "Chorus flower", CACTUS, PLAIN, "chorus_flower", "chorus_flower", "chorus_flower", 40, AXE, ANY) \
    X(SEAGRASS, "Seagrass", WATER_PLANT, PLAIN, "seagrass", "", "", 0, NONE, ANY) \
    X(KELP, "Kelp", WATER_PLANT, PLAIN, "kelp_top", "kelp", "", 0, NONE, ANY) \
    X(BLUE_CORAL, "Blue coral", CUBE, PLAIN, "blue_coral", "blue_coral", "blue_coral", 150, PICKAXE, WOOD) \
    X(PINK_CORAL, "Pink coral", CUBE, PLAIN, "pink_coral", "pink_coral", "pink_coral", 150, PICKAXE, WOOD) \
    X(PURPLE_CORAL, "Purple coral", CUBE, PLAIN, "purple_coral", "purple_coral", "purple_coral", 150, PICKAXE, WOOD) \
    X(RED_CORAL, "Red coral", CUBE, PLAIN, "red_coral", "red_coral", "red_coral", 150, PICKAXE, WOOD) \
    X(YELLOW_CORAL, "Yellow coral", CUBE, PLAIN, "yellow_coral", "yellow_coral", "yellow_coral", 150, PICKAXE, WOOD) \
    X(BLUE_FAN, "Blue coral fan", WATER_PLANT, PLAIN, "blue_fan", "", "", 0, NONE, ANY) \
    X(PINK_FAN, "Pink coral fan", WATER_PLANT, PLAIN, "pink_fan", "", "", 0, NONE, ANY) \
    X(PURPLE_FAN, "Purple coral fan", WATER_PLANT, PLAIN, "purple_fan", "", "", 0, NONE, ANY) \
    X(RED_FAN, "Red coral fan", WATER_PLANT, PLAIN, "red_fan", "", "", 0, NONE, ANY) \
    X(YELLOW_FAN, "Yellow coral fan", WATER_PLANT, PLAIN, "yellow_fan", "", "", 0, NONE, ANY) \
    X(GRANITE, "Granite", CUBE, PLAIN, "granite", "granite", "granite", 150, PICKAXE, WOOD) \
    X(DIORITE, "Diorite", CUBE, PLAIN, "diorite", "diorite", "diorite", 150, PICKAXE, WOOD) \
    X(ANDESITE, "Andesite", CUBE, PLAIN, "andesite", "andesite", "andesite", 150, PICKAXE, WOOD) \
    X(TUFF, "Tuff", CUBE, PLAIN, "tuff", "tuff", "tuff", 150, PICKAXE, WOOD) \
    X(COAL_ORE, "Coal ore", CUBE, PLAIN, "coal_ore", "coal_ore", "coal_ore", 300, PICKAXE, WOOD) \
    X(DEEP_COAL_ORE, "Coal ore", CUBE, PLAIN, "deep_coal_ore", "deep_coal_ore", "deep_coal_ore", 450, PICKAXE, WOOD) \
    X(COPPER_ORE, "Copper ore", CUBE, PLAIN, "copper_ore", "copper_ore", "copper_ore", 300, PICKAXE, STONE) \
    X(DEEP_COPPER_ORE, "Copper ore", CUBE, PLAIN, "deep_copper_ore", "deep_copper_ore", "deep_copper_ore", 450, PICKAXE, STONE) \
    X(IRON_ORE, "Iron ore", CUBE, PLAIN, "iron_ore", "iron_ore", "iron_ore", 300, PICKAXE, STONE) \
    X(DEEP_IRON_ORE, "Iron ore", CUBE, PLAIN, "deep_iron_ore", "deep_iron_ore", "deep_iron_ore", 450, PICKAXE, STONE) \
    X(GOLD_ORE, "Gold ore", CUBE, PLAIN, "gold_ore", "gold_ore", "gold_ore", 300, PICKAXE, IRON) \
    X(DEEP_GOLD_ORE, "Gold ore", CUBE, PLAIN, "deep_gold_ore", "deep_gold_ore", "deep_gold_ore", 450, PICKAXE, IRON) \
    X(REDSTONE_ORE, "Redstone ore", CUBE, PLAIN, "redstone_ore", "redstone_ore", "redstone_ore", 300, PICKAXE, IRON) \
    X(DEEP_REDSTONE_ORE, "Redstone ore", CUBE, PLAIN, "deep_redstone_ore", "deep_redstone_ore", "deep_redstone_ore", 450, PICKAXE, IRON) \
    X(LAPIS_ORE, "Lapis ore", CUBE, PLAIN, "lapis_ore", "lapis_ore", "lapis_ore", 300, PICKAXE, STONE) \
    X(DEEP_LAPIS_ORE, "Lapis ore", CUBE, PLAIN, "deep_lapis_ore", "deep_lapis_ore", "deep_lapis_ore", 450, PICKAXE, STONE) \
    X(DIAMOND_ORE, "Diamond ore", CUBE, PLAIN, "diamond_ore", "diamond_ore", "diamond_ore", 300, PICKAXE, IRON) \
    X(DEEP_DIAMOND_ORE, "Diamond ore", CUBE, PLAIN, "deep_diamond_ore", "deep_diamond_ore", "deep_diamond_ore", 450, PICKAXE, IRON) \
    X(EMERALD_ORE, "Emerald ore", CUBE, PLAIN, "emerald_ore", "emerald_ore", "emerald_ore", 300, PICKAXE, IRON) \
    X(DEEP_EMERALD_ORE, "Emerald ore", CUBE, PLAIN, "deep_emerald_ore", "deep_emerald_ore", "deep_emerald_ore", 450, PICKAXE, IRON) \
    X(CORNFLOWER, "Cornflower", PLANT, PLAIN, "cornflower", "cornflower", "cornflower", 0, NONE, ANY) \
    X(LILY_OF_THE_VALLEY, "Lily of the valley", PLANT, PLAIN, "lily_of_the_valley", "lily_of_the_valley", "lily_of_the_valley", 0, NONE, ANY) \
    X(SWEET_BERRIES, "Sweet berry bush", PLANT, PLAIN, "sweet_berries", "sweet_berries", "sweet_berries", 0, NONE, ANY) \
    X(LICHEN, "Glow lichen", COVER, PLAIN, "glow_lichen", "", "", 20, AXE, ANY) \
    X(LICHEN_WEST, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 20, AXE, ANY) \
    X(LICHEN_EAST, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 20, AXE, ANY) \
    X(LICHEN_NORTH, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 20, AXE, ANY) \
    X(LICHEN_SOUTH, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 20, AXE, ANY) \
    X(SMOOTH_BASALT, "Smooth basalt", CUBE, PLAIN, "smooth_basalt", "smooth_basalt", "smooth_basalt", 125, PICKAXE, WOOD) \
    X(AMETHYST, "Amethyst", CUBE, PLAIN, "amethyst", "amethyst", "amethyst", 150, PICKAXE, WOOD) \
    X(CRYSTALS, "Amethyst crystals", PLANT, PLAIN, "crystals", "crystals", "crystals", 150, PICKAXE, ANY) \
    X(HANGING_CRYSTALS, "Amethyst crystals", HANGING, PLAIN, "hanging_crystals", "", "", 150, PICKAXE, ANY) \
    X(SEA_PICKLES, "Sea pickles", WATER_PLANT, PLAIN, "sea_pickles", "", "", 0, NONE, ANY) \
    X(BLUE_ICE, "Blue ice", CUBE, PLAIN, "blue_ice", "blue_ice", "blue_ice", 280, PICKAXE, ANY) \
    X(BEE_NEST, "Bee nest", CUBE, PLAIN, "bee_nest_top", "bee_nest", "bee_nest_top", 30, AXE, ANY) \
    X(NETHER_GOLD_ORE, "Nether gold ore", CUBE, PLAIN, "nether_gold_ore", "nether_gold_ore", "nether_gold_ore", 300, PICKAXE, WOOD) \
    X(ANCIENT_DEBRIS, "Ancient debris", CUBE, PLAIN, "ancient_debris_top", "ancient_debris", "ancient_debris_top", 3000, PICKAXE, DIAMOND) \
    X(PROPAGULE, "Mangrove propagule", HANGING, PLAIN, "propagule", "", "", 0, NONE, ANY) \
    X(LICHEN_ABOVE, "Glow lichen", COVER, PLAIN, "glow_lichen", "", "", 20, AXE, ANY) \
    X(COCOA_WEST, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 20, AXE, ANY) \
    X(COCOA_EAST, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 20, AXE, ANY) \
    X(COCOA_NORTH, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 20, AXE, ANY) \
    X(COCOA_SOUTH, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 20, AXE, ANY) \
    X(WATER_1, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_2, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_3, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_4, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_5, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_6, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_7, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(WATER_FALL, "Water", LIQUID, WATER, "water", "water", "water", -1, NONE, ANY) \
    X(LAVA_1, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_2, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_3, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_4, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_5, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_6, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_7, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(LAVA_FALL, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", -1, NONE, ANY) \
    X(COBBLE, "Cobblestone", CUBE, PLAIN, "cobble", "cobble", "cobble", 200, PICKAXE, WOOD) \
    X(TORCH, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 0, NONE, ANY) \
    X(TORCH_WEST, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 0, NONE, ANY) \
    X(TORCH_EAST, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 0, NONE, ANY) \
    X(TORCH_NORTH, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 0, NONE, ANY) \
    X(TORCH_SOUTH, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 0, NONE, ANY) \
    X(OAK_PLANKS, "Oak planks", CUBE, PLAIN, "oak_planks", "oak_planks", "oak_planks", 200, AXE, ANY) \
    X(BIRCH_PLANKS, "Birch planks", CUBE, PLAIN, "birch_planks", "birch_planks", "birch_planks", 200, AXE, ANY) \
    X(SPRUCE_PLANKS, "Spruce planks", CUBE, PLAIN, "spruce_planks", "spruce_planks", "spruce_planks", 200, AXE, ANY) \
    X(JUNGLE_PLANKS, "Jungle planks", CUBE, PLAIN, "jungle_planks", "jungle_planks", "jungle_planks", 200, AXE, ANY) \
    X(ACACIA_PLANKS, "Acacia planks", CUBE, PLAIN, "acacia_planks", "acacia_planks", "acacia_planks", 200, AXE, ANY) \
    X(DARK_OAK_PLANKS, "Dark oak planks", CUBE, PLAIN, "dark_oak_planks", "dark_oak_planks", "dark_oak_planks", 200, AXE, ANY) \
    X(MANGROVE_PLANKS, "Mangrove planks", CUBE, PLAIN, "mangrove_planks", "mangrove_planks", "mangrove_planks", 200, AXE, ANY) \
    X(CRIMSON_PLANKS, "Crimson planks", CUBE, PLAIN, "crimson_planks", "crimson_planks", "crimson_planks", 200, AXE, ANY) \
    X(WARPED_PLANKS, "Warped planks", CUBE, PLAIN, "warped_planks", "warped_planks", "warped_planks", 200, AXE, ANY) \
    X(CRAFTING_TABLE, "Crafting table", CUBE, PLAIN, "crafting_table_top", "crafting_table_side", "oak_planks", 250, AXE, ANY) \
    X(FURNACE_WEST, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "furnace_front", 350, PICKAXE, WOOD) \
    X(FURNACE_EAST, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "furnace_front", 350, PICKAXE, WOOD) \
    X(FURNACE_NORTH, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "furnace_front", 350, PICKAXE, WOOD) \
    X(FURNACE_SOUTH, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "furnace_front", 350, PICKAXE, WOOD) \
    X(BURNING_FURNACE_WEST, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "burning_furnace_front", 350, PICKAXE, WOOD) \
    X(BURNING_FURNACE_EAST, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "burning_furnace_front", 350, PICKAXE, WOOD) \
    X(BURNING_FURNACE_NORTH, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "burning_furnace_front", 350, PICKAXE, WOOD) \
    X(BURNING_FURNACE_SOUTH, "Furnace", CUBE, PLAIN, "furnace_top", "furnace_side", "burning_furnace_front", 350, PICKAXE, WOOD) \
    X(CHEST_WEST, "Chest", CHEST, PLAIN, "chest_top", "chest_side", "chest_latch", 250, AXE, ANY) \
    X(CHEST_EAST, "Chest", CHEST, PLAIN, "chest_top", "chest_side", "chest_latch", 250, AXE, ANY) \
    X(CHEST_NORTH, "Chest", CHEST, PLAIN, "chest_top", "chest_side", "chest_latch", 250, AXE, ANY) \
    X(CHEST_SOUTH, "Chest", CHEST, PLAIN, "chest_top", "chest_side", "chest_latch", 250, AXE, ANY) \
    X(CHEST_LEFT_WEST, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_LEFT_EAST, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_LEFT_NORTH, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_LEFT_SOUTH, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_RIGHT_WEST, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_RIGHT_EAST, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_RIGHT_NORTH, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(CHEST_RIGHT_SOUTH, "Chest", CHEST, PLAIN, "wide_chest_top", "wide_chest_side", "chest_side", 250, AXE, ANY) \
    X(GLASS, "Glass", LATTICE, PLAIN, "glass", "glass", "glass", 30, NONE, ANY) \
    X(COBBLED_DEEPSLATE, "Cobbled deepslate", CUBE, PLAIN, "cobbled_deepslate", "cobbled_deepslate", "cobbled_deepslate", 350, PICKAXE, WOOD) \
    X(COAL_BLOCK, "Block of coal", CUBE, PLAIN, "coal_block", "coal_block", "coal_block", 500, PICKAXE, WOOD) \
    X(IRON_BLOCK, "Block of iron", CUBE, PLAIN, "iron_block", "iron_block", "iron_block", 500, PICKAXE, STONE) \
    X(GOLD_BLOCK, "Block of gold", CUBE, PLAIN, "gold_block", "gold_block", "gold_block", 300, PICKAXE, IRON) \
    X(DIAMOND_BLOCK, "Block of diamond", CUBE, PLAIN, "diamond_block", "diamond_block", "diamond_block", 500, PICKAXE, IRON) \
    X(EMERALD_BLOCK, "Block of emerald", CUBE, PLAIN, "emerald_block", "emerald_block", "emerald_block", 500, PICKAXE, IRON) \
    X(LAPIS_BLOCK, "Block of lapis lazuli", CUBE, PLAIN, "lapis_block", "lapis_block", "lapis_block", 300, PICKAXE, STONE) \
    X(REDSTONE_BLOCK, "Block of redstone", CUBE, PLAIN, "redstone_block", "redstone_block", "redstone_block", 500, PICKAXE, WOOD) \
    X(COPPER_BLOCK, "Block of copper", CUBE, PLAIN, "copper_block", "copper_block", "copper_block", 300, PICKAXE, STONE) \
    X(RAW_IRON_BLOCK, "Block of raw iron", CUBE, PLAIN, "raw_iron_block", "raw_iron_block", "raw_iron_block", 500, PICKAXE, STONE) \
    X(RAW_COPPER_BLOCK, "Block of raw copper", CUBE, PLAIN, "raw_copper_block", "raw_copper_block", "raw_copper_block", 500, PICKAXE, STONE) \
    X(RAW_GOLD_BLOCK, "Block of raw gold", CUBE, PLAIN, "raw_gold_block", "raw_gold_block", "raw_gold_block", 500, PICKAXE, IRON) \
    X(QUARTZ_BLOCK, "Block of quartz", CUBE, PLAIN, "quartz_top", "quartz_side", "quartz_top", 80, PICKAXE, WOOD) \
    X(POLISHED_GRANITE, "Polished granite", CUBE, PLAIN, "polished_granite", "polished_granite", "polished_granite", 150, PICKAXE, WOOD) \
    X(POLISHED_DIORITE, "Polished diorite", CUBE, PLAIN, "polished_diorite", "polished_diorite", "polished_diorite", 150, PICKAXE, WOOD) \
    X(POLISHED_ANDESITE, "Polished andesite", CUBE, PLAIN, "polished_andesite", "polished_andesite", "polished_andesite", 150, PICKAXE, WOOD) \
    X(POLISHED_DEEPSLATE, "Polished deepslate", CUBE, PLAIN, "polished_deepslate", "polished_deepslate", "polished_deepslate", 350, PICKAXE, WOOD) \
    X(POLISHED_BLACKSTONE, "Polished blackstone", CUBE, PLAIN, "polished_blackstone", "polished_blackstone", "polished_blackstone", 200, PICKAXE, WOOD) \
    X(POLISHED_BASALT, "Polished basalt", CUBE, PLAIN, "polished_basalt_top", "polished_basalt_side", "polished_basalt_top", 125, PICKAXE, WOOD) \
    X(STONE_BRICKS, "Stone bricks", CUBE, PLAIN, "stone_bricks", "stone_bricks", "stone_bricks", 150, PICKAXE, WOOD) \
    X(MOSSY_STONE_BRICKS, "Mossy stone bricks", CUBE, PLAIN, "mossy_stone_bricks", "mossy_stone_bricks", "mossy_stone_bricks", 150, PICKAXE, WOOD) \
    X(CRACKED_STONE_BRICKS, "Cracked stone bricks", CUBE, PLAIN, "cracked_stone_bricks", "cracked_stone_bricks", "cracked_stone_bricks", 150, PICKAXE, WOOD) \
    X(DEEPSLATE_BRICKS, "Deepslate bricks", CUBE, PLAIN, "deepslate_bricks", "deepslate_bricks", "deepslate_bricks", 350, PICKAXE, WOOD) \
    X(DEEPSLATE_TILES, "Deepslate tiles", CUBE, PLAIN, "deepslate_tiles", "deepslate_tiles", "deepslate_tiles", 350, PICKAXE, WOOD) \
    X(BLACKSTONE_BRICKS, "Blackstone bricks", CUBE, PLAIN, "blackstone_bricks", "blackstone_bricks", "blackstone_bricks", 150, PICKAXE, WOOD) \
    X(END_STONE_BRICKS, "End stone bricks", CUBE, PLAIN, "end_stone_bricks", "end_stone_bricks", "end_stone_bricks", 300, PICKAXE, WOOD) \
    X(QUARTZ_BRICKS, "Quartz bricks", CUBE, PLAIN, "quartz_bricks", "quartz_bricks", "quartz_bricks", 80, PICKAXE, WOOD) \
    X(NETHER_BRICKS, "Nether bricks", CUBE, PLAIN, "nether_bricks", "nether_bricks", "nether_bricks", 200, PICKAXE, WOOD) \
    X(BRICKS, "Bricks", CUBE, PLAIN, "bricks", "bricks", "bricks", 200, PICKAXE, WOOD) \
    X(RED_SANDSTONE, "Red sandstone", CUBE, PLAIN, "red_sandstone_top", "red_sandstone_side", "red_sandstone_top", 80, PICKAXE, WOOD) \
    X(CUT_SANDSTONE, "Cut sandstone", CUBE, PLAIN, "sandstone_top", "cut_sandstone", "sandstone_top", 80, PICKAXE, WOOD) \
    X(CUT_RED_SANDSTONE, "Cut red sandstone", CUBE, PLAIN, "red_sandstone_top", "cut_red_sandstone", "red_sandstone_top", 80, PICKAXE, WOOD) \
    X(SMOOTH_SANDSTONE, "Smooth sandstone", CUBE, PLAIN, "sandstone_top", "sandstone_top", "sandstone_top", 200, PICKAXE, WOOD) \
    X(SMOOTH_RED_SANDSTONE, "Smooth red sandstone", CUBE, PLAIN, "red_sandstone_top", "red_sandstone_top", "red_sandstone_top", 200, PICKAXE, WOOD) \
    X(SMOOTH_STONE, "Smooth stone", CUBE, PLAIN, "smooth_stone", "smooth_stone", "smooth_stone", 200, PICKAXE, WOOD) \
    X(SMOOTH_QUARTZ, "Smooth quartz", CUBE, PLAIN, "quartz_top", "quartz_top", "quartz_top", 200, PICKAXE, WOOD) \
    X(BERRY_BUSH, "Sweet berry bush", PLANT, PLAIN, "berry_bush", "berry_bush", "berry_bush", 0, NONE, ANY) \
    X(POWDER_SNOW, "Powder snow", POWDER, PLAIN, "powder_snow", "powder_snow", "powder_snow", 25, NONE, ANY) \
    CAIRN_COLOURS(CAIRN_WOOL, X) \
    CAIRN_COLOURS(CAIRN_CARPET, X) \
    CAIRN_COLOURS(CAIRN_BED, X) \
    X(BOOKSHELF, "Bookshelf", CUBE, PLAIN, "oak_planks", "bookshelf", "oak_planks", 150, AXE, ANY) \
    CAIRN_POTTERS_COLOURS(CAIRN_TERRACOTTA, X) \
    CAIRN_COLOURS(CAIRN_POWDER, X) \
    CAIRN_COLOURS(CAIRN_CONCRETE, X) \
    CAIRN_BARK(X, OAK, "Oak", "oak_bark") CAIRN_BARK(X, BIRCH, "Birch", "birch_bark") CAIRN_BARK(X, SPRUCE, "Spruce", "spruce_bark") \
    CAIRN_BARK(X, JUNGLE, "Jungle", "jungle_bark") CAIRN_BARK(X, ACACIA, "Acacia", "acacia_bark") CAIRN_BARK(X, DARK_OAK, "Dark oak", "dark_oak_bark") \
    CAIRN_BARK(X, MANGROVE, "Mangrove", "mangrove_bark") CAIRN_BARK(X, CRIMSON, "Crimson", "crimson_stem_side") CAIRN_BARK(X, WARPED, "Warped", "warped_stem_side") \
    X(KELP_BLOCK, "Block of dried kelp", CUBE, PLAIN, "kelp_block_top", "kelp_block_side", "kelp_block_top", 50, HOE, ANY) \
    X(CUT_COPPER, "Cut copper", CUBE, PLAIN, "cut_copper", "cut_copper", "cut_copper", 300, PICKAXE, STONE) \
    X(PURPUR, "Purpur", CUBE, PLAIN, "purpur", "purpur", "purpur", 150, PICKAXE, WOOD) \
    X(QUARTZ_PILLAR, "Quartz pillar", CUBE, PLAIN, "quartz_pillar_top", "quartz_pillar_side", "quartz_pillar_top", 80, PICKAXE, WOOD) \
    /* What fills a frame of obsidian. Its film runs along X or along Z. */ \
    X(PORTAL_X, "Nether portal", PORTAL, PLAIN, "", "", "", -1, NONE, ANY) \
    X(PORTAL_Z, "Nether portal", PORTAL, PLAIN, "", "", "", -1, NONE, ANY)

// Numbers are for good once a world has been saved: add new blocks at the end.
enum Block : uint16_t {
#define X(id, name, shape, tint, top, side, bottom, hardness, tool, grade) id,
    CAIRN_BLOCKS(X)
#undef X
    BLOCK_COUNT
};
struct BlockType {
    const char *name;
    Shape shape;
    Tint tint;
    const char *top, *side, *bottom;
    int hardness;
    Tool tool;
    Grade grade;
};
inline constexpr BlockType BLOCKS[BLOCK_COUNT] = {
#define X(id, name, shape, tint, top, side, bottom, hardness, tool, grade) { name, Shape::shape, Tint::tint, top, side, bottom, hardness, Tool::tool, Grade::grade },
    CAIRN_BLOCKS(X)
#undef X
};

constexpr Shape shape_of(uint16_t block) { return block < BLOCK_COUNT ? BLOCKS[block].shape : Shape::CUBE; }
constexpr bool is_cube(uint16_t block) { return shape_of(block) == Shape::CUBE; }
constexpr bool is_solid(uint16_t block) {
    switch (shape_of(block)) {
        case Shape::CUBE: case Shape::CACTUS: case Shape::LATTICE: case Shape::SLAB: case Shape::STALK: case Shape::SPIKE: case Shape::BRANCH: case Shape::POD: case Shape::CHEST: case Shape::BED: return true;
        default: return false;
    }
}
constexpr bool is_water(uint16_t block) { return block == WATER || block == WATER_TOP || (block >= WATER_1 && block <= WATER_FALL) || shape_of(block) == Shape::WATER_PLANT; }
constexpr bool is_lava(uint16_t block) { return block == LAVA || block == LAVA_TOP || (block >= LAVA_1 && block <= LAVA_FALL); }
// How much of a liquid a cell holds, in eighths. A source holds eight and lasts. What
// runs out of it loses some with every block. What falls holds eight again, but only as
// long as more comes from above.
enum class Liquid : uint8_t { NONE, WATER, LAVA };
constexpr Liquid liquid_in(uint16_t block) { return is_water(block) ? Liquid::WATER : is_lava(block) ? Liquid::LAVA : Liquid::NONE; }
constexpr bool is_falling(uint16_t block) { return block == WATER_FALL || block == LAVA_FALL; }
constexpr bool is_source(uint16_t block) { return liquid_in(block) != Liquid::NONE && !(block >= WATER_1 && block <= LAVA_FALL); }
constexpr int amount_in(uint16_t block) {
    for (const uint16_t least : { WATER_1, LAVA_1 }) if (block >= least && block < least + 7) return block - least + 1;
    return liquid_in(block) == Liquid::NONE ? 0 : 8;
}
constexpr uint16_t flowing(Liquid kind, int amount) { return uint16_t((kind == Liquid::WATER ? WATER_1 : LAVA_1) + amount - 1); } // Eight is what falls.
// Without anything below them these fall down.
constexpr bool is_powder(uint16_t block) { return block >= WHITE_POWDER && block <= BLACK_POWDER; }
constexpr uint16_t set_powder(uint16_t block) { return uint16_t(block - WHITE_POWDER + WHITE_CONCRETE); } // What water makes of it.
constexpr bool is_heavy(uint16_t block) { return block == SAND || block == RED_SAND || block == GRAVEL || is_powder(block); }
// The side of its cell that something clings to: 0 for west, then east, north and
// south. The blocks for the four sides have numbers in this order. Others give -1.
constexpr int clings_to(uint16_t block) {
    for (const uint16_t first : { VINE_WEST, LICHEN_WEST, COCOA_WEST, TORCH_WEST }) if (block >= first && block < first + 4) return block - first;
    return -1;
}
// The side of its cell that the front of a block is on, in the same order. -1 if it has none.
constexpr int front_of(uint16_t block) { return block >= FURNACE_WEST && block <= CHEST_RIGHT_SOUTH ? (block - FURNACE_WEST) % 4 : -1; }
constexpr bool is_burning(uint16_t block) { return block >= BURNING_FURNACE_WEST && block <= BURNING_FURNACE_SOUTH; }
constexpr bool is_furnace(uint16_t block) { return block >= FURNACE_WEST && block <= BURNING_FURNACE_SOUTH; }
constexpr bool is_portal(uint16_t block) { return block == PORTAL_X || block == PORTAL_Z; }
constexpr bool is_chest(uint16_t block) { return block >= CHEST_WEST && block <= CHEST_RIGHT_SOUTH; }
constexpr bool is_wool(uint16_t block) { return block >= WHITE_WOOL && block <= BLACK_WOOL; }
constexpr bool is_carpet(uint16_t block) { return block >= WHITE_CARPET && block <= BLACK_CARPET; }
// A bed takes two cells. Its head lies next to its foot, on the side that bed_way() says,
// counted as in front_of().
constexpr bool is_bed(uint16_t block) { return block >= WHITE_BED_FOOT_WEST && block <= BLACK_BED_HEAD_SOUTH; }
constexpr int bed_way(uint16_t block) { return is_bed(block) ? (block - WHITE_BED_FOOT_WEST) % 4 : -1; }
constexpr bool is_bed_head(uint16_t block) { return is_bed(block) && (block - WHITE_BED_FOOT_WEST) % 8 >= 4; }
constexpr uint16_t other_bed_half(uint16_t block) { return uint16_t(is_bed_head(block) ? block - 4 : block + 4); }
// Vines also hold on to the vine above them.
constexpr bool trails(uint16_t block) { return block >= VINE_WEST && block <= VINE_SOUTH; }
// Grass, vines, water and a thin cover of snow give way to a block placed there.
constexpr bool is_loose(uint16_t block) {
    const Shape s = shape_of(block);
    return s == Shape::NONE || s == Shape::LIQUID || s == Shape::WATER_PLANT || s == Shape::VINE || block == SNOW_COVER || block == GRASS || block == FERN ||
            block == DEAD_BUSH || block == TALL_GRASS || block == LARGE_FERN || block == HANGING_ROOTS || block == SCULK_VEIN || block == LICHEN || block == LICHEN_ABOVE ||
            block == CRIMSON_ROOTS || block == WARPED_ROOTS || block == NETHER_SPROUTS || block == FIRE || block == SOUL_FIRE;
}
// What falls apart without a block above it.
constexpr bool hangs(uint16_t block) { return shape_of(block) == Shape::HANGING || block == STALACTITE || block == STALACTITE_TIP || block == LICHEN_ABOVE; }
// What falls apart without a block below it.
constexpr bool needs_ground(uint16_t block) {
    const Shape s = shape_of(block);
    return !hangs(block) && (block == TORCH || s == Shape::PLANT || s == Shape::TALL_PLANT || s == Shape::COVER || s == Shape::CACTUS || s == Shape::STALK || s == Shape::PAD ||
            s == Shape::WATER_PLANT || s == Shape::SPIKE || s == Shape::BRANCH);
}
// Fire goes out after a while, but not on these.
constexpr bool burns_forever(uint16_t ground) { return ground == NETHER_ROCK || ground == MAGMA || ground == BEDROCK || ground == 0xFFFF; } // The last is what is not loaded.
// Plants that also stand on their own kind, and those that float on water.
constexpr bool stacks(uint16_t block) { return block == SUGAR_CANE || block == KELP || block == TWISTING_VINES; }
constexpr bool floats(uint16_t block) { return block == LILY_PAD; }
constexpr bool is_leaves(uint16_t block) {
    switch (block) {
        case OAK_LEAVES: case BIRCH_LEAVES: case SPRUCE_LEAVES: case JUNGLE_LEAVES: case ACACIA_LEAVES: case DARK_OAK_LEAVES: case MANGROVE_LEAVES:
        case AZALEA_LEAVES: case FLOWERING_LEAVES: return true;
        default: return false;
    }
}
constexpr bool is_log(uint16_t block) {
    switch (block) {
        case OAK_WOOD: case BIRCH_WOOD: case SPRUCE_WOOD: case JUNGLE_WOOD: case ACACIA_WOOD: case DARK_OAK_WOOD: case MANGROVE_WOOD:
        case CRIMSON_STEM: case WARPED_STEM: return true;
        default: return false;
    }
}
// What a block turns into when it is put under another one instead of on the ground. Zero is nothing.
constexpr uint16_t hangs_as(uint16_t block) { return block == STALAGMITE_TIP ? STALACTITE_TIP : block == CRYSTALS ? HANGING_CRYSTALS : 0; }
// The number under which a block is carried, the same for all its forms. Zero for what
// nobody can carry as a block. What grows berries is carried as those (see items.h).
constexpr uint16_t item_of(uint16_t block) {
    if (is_furnace(block)) return FURNACE_WEST;
    if (is_chest(block)) return CHEST_WEST;
    if (is_bed(block)) return uint16_t(block - (block - WHITE_BED_FOOT_WEST) % 8);
    if (is_source(block) || amount_in(block) > 0) return shape_of(block) == Shape::WATER_PLANT ? block : uint16_t(AIR);
    switch (block) {
        case FIRE: case SOUL_FIRE: case PORTAL_X: case PORTAL_Z: case POWDER_SNOW: case SWEET_BERRIES: case BERRY_BUSH: case GLOW_BERRIES: case CAVE_VINES: return AIR;
        case BAMBOO_TOP: return BAMBOO;
        case HANGING_CRYSTALS: return CRYSTALS;
        case VINE_EAST: case VINE_NORTH: case VINE_SOUTH: return VINE_WEST;
        case LICHEN_WEST: case LICHEN_EAST: case LICHEN_NORTH: case LICHEN_SOUTH: case LICHEN_ABOVE: return LICHEN;
        case COCOA_EAST: case COCOA_NORTH: case COCOA_SOUTH: return COCOA_WEST;
        case TORCH_WEST: case TORCH_EAST: case TORCH_NORTH: case TORCH_SOUTH: return TORCH;
        case STALAGMITE: case STALACTITE: case STALACTITE_TIP: return STALAGMITE_TIP;
        case DEEP_COAL_ORE: case DEEP_COPPER_ORE: case DEEP_IRON_ORE: case DEEP_GOLD_ORE: case DEEP_REDSTONE_ORE: case DEEP_LAPIS_ORE:
        case DEEP_DIAMOND_ORE: case DEEP_EMERALD_ORE: return uint16_t(block - 1);
        default: return block;
    }
}
} // namespace cairn
