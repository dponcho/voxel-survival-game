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
    X(END_STONE, "End stone", CUBE, PLAIN, "end_stone", "end_stone", "end_stone", 800) \
    X(BAMBOO, "Bamboo", STALK, PLAIN, "bamboo_end", "bamboo", "bamboo_leaves", 200) \
    X(BAMBOO_TOP, "Bamboo", STALK, PLAIN, "bamboo_end", "bamboo", "bamboo_leaves", 200) \
    X(MANGROVE_WOOD, "Mangrove wood", CUBE, PLAIN, "mangrove_end", "mangrove_bark", "mangrove_end", 600) \
    X(MANGROVE_LEAVES, "Mangrove leaves", CUBE, LEAVES, "mangrove_leaves", "mangrove_leaves", "mangrove_leaves", 150) \
    X(MANGROVE_ROOTS, "Mangrove roots", LATTICE, PLAIN, "mangrove_roots_top", "mangrove_roots", "mangrove_roots_top", 400) \
    X(MUD, "Mud", CUBE, PLAIN, "mud", "mud", "mud", 300) \
    X(MUDDY_ROOTS, "Muddy roots", CUBE, PLAIN, "muddy_roots_top", "muddy_roots", "muddy_roots_top", 400) \
    X(MOSS, "Moss", CUBE, PLAIN, "moss", "moss", "moss", 250) \
    X(MOSS_COVER, "Moss carpet", COVER, PLAIN, "moss", "moss", "moss", 100) \
    X(AZALEA, "Azalea", LATTICE, PLAIN, "azalea_top", "azalea_side", "azalea_top", 100) \
    X(FLOWERING_AZALEA, "Flowering azalea", LATTICE, PLAIN, "flowering_azalea_top", "flowering_azalea_side", "azalea_top", 100) \
    X(AZALEA_LEAVES, "Azalea leaves", CUBE, PLAIN, "azalea_leaves", "azalea_leaves", "azalea_leaves", 150) \
    X(FLOWERING_LEAVES, "Flowering azalea leaves", CUBE, PLAIN, "flowering_leaves", "flowering_leaves", "flowering_leaves", 150) \
    X(ROOTED_SOIL, "Rooted soil", CUBE, PLAIN, "rooted_soil", "rooted_soil", "rooted_soil", 300) \
    X(HANGING_ROOTS, "Hanging roots", HANGING, PLAIN, "hanging_roots", "", "", 50) \
    X(CAVE_VINES, "Cave vines", HANGING, PLAIN, "cave_vines", "", "", 50) \
    X(GLOW_BERRIES, "Glow berries", HANGING, PLAIN, "glow_berries", "", "", 50) \
    X(SPORE_BLOSSOM, "Spore blossom", HANGING, PLAIN, "spore_blossom", "", "", 50) \
    X(SMALL_DRIPLEAF, "Small dripleaf", TALL_PLANT, PLAIN, "small_dripleaf_top", "small_dripleaf_bottom", "", 50) \
    X(BIG_DRIPLEAF, "Big dripleaf", PAD, PLAIN, "big_dripleaf", "dripleaf_stem", "", 50) \
    X(DRIPSTONE, "Dripstone", CUBE, PLAIN, "dripstone", "dripstone", "dripstone", 750) \
    X(STALAGMITE, "Stalagmite", SPIKE, PLAIN, "stalagmite", "", "", 400) \
    X(STALAGMITE_TIP, "Stalagmite", SPIKE, PLAIN, "stalagmite_tip", "", "", 400) \
    X(STALACTITE, "Stalactite", SPIKE, PLAIN, "stalactite", "", "", 400) \
    X(STALACTITE_TIP, "Stalactite", SPIKE, PLAIN, "stalactite_tip", "", "", 400) \
    X(DEEPSLATE, "Deepslate", CUBE, PLAIN, "deepslate_top", "deepslate", "deepslate_top", 1100) \
    X(SCULK, "Sculk", CUBE, PLAIN, "sculk", "sculk", "sculk", 200) \
    X(SCULK_VEIN, "Sculk vein", COVER, PLAIN, "sculk_vein", "", "", 100) \
    X(SCULK_SENSOR, "Sculk sensor", SLAB, PLAIN, "sculk_sensor_top", "sculk_sensor_side", "sculk", 400) \
    X(SCULK_SHRIEKER, "Sculk shrieker", SLAB, PLAIN, "sculk_shrieker_top", "sculk_shrieker_side", "sculk", 600) \
    X(SCULK_CATALYST, "Sculk catalyst", CUBE, PLAIN, "sculk_catalyst_top", "sculk_catalyst_side", "sculk", 600) \
    X(SOUL_SOIL, "Soul soil", CUBE, PLAIN, "soul_soil", "soul_soil", "soul_soil", 350) \
    X(BASALT, "Basalt", CUBE, PLAIN, "basalt_top", "basalt_side", "basalt_top", 700) \
    X(BLACKSTONE, "Blackstone", CUBE, PLAIN, "blackstone", "blackstone", "blackstone", 750) \
    X(BONE, "Bone block", CUBE, PLAIN, "bone_top", "bone_side", "bone_top", 700) \
    X(CRIMSON_TURF, "Crimson turf", CUBE, PLAIN, "crimson_turf_top", "crimson_turf_side", "nether_rock", 300) \
    X(WARPED_TURF, "Warped turf", CUBE, PLAIN, "warped_turf_top", "warped_turf_side", "nether_rock", 300) \
    X(CRIMSON_STEM, "Crimson stem", CUBE, PLAIN, "crimson_stem_end", "crimson_stem_side", "crimson_stem_end", 600) \
    X(WARPED_STEM, "Warped stem", CUBE, PLAIN, "warped_stem_end", "warped_stem_side", "warped_stem_end", 600) \
    X(CRIMSON_CAP, "Crimson wart", CUBE, PLAIN, "crimson_cap", "crimson_cap", "crimson_cap", 300) \
    X(WARPED_CAP, "Warped wart", CUBE, PLAIN, "warped_cap", "warped_cap", "warped_cap", 300) \
    X(FUNGUS_LIGHT, "Fungus light", CUBE, PLAIN, "fungus_light", "fungus_light", "fungus_light", 300) \
    X(CRIMSON_ROOTS, "Crimson roots", PLANT, PLAIN, "crimson_roots", "crimson_roots", "crimson_roots", 50) \
    X(WARPED_ROOTS, "Warped roots", PLANT, PLAIN, "warped_roots", "warped_roots", "warped_roots", 50) \
    X(NETHER_SPROUTS, "Nether sprouts", PLANT, PLAIN, "nether_sprouts", "nether_sprouts", "nether_sprouts", 50) \
    X(CRIMSON_FUNGUS, "Crimson fungus", PLANT, PLAIN, "crimson_fungus", "crimson_fungus", "crimson_fungus", 50) \
    X(WARPED_FUNGUS, "Warped fungus", PLANT, PLAIN, "warped_fungus", "warped_fungus", "warped_fungus", 50) \
    X(WEEPING_VINES, "Weeping vines", HANGING, PLAIN, "weeping_vines", "", "", 50) \
    X(TWISTING_VINES, "Twisting vines", PLANT, PLAIN, "twisting_vines", "twisting_vines", "twisting_vines", 50) \
    X(FIRE, "Fire", PLANT, PLAIN, "fire", "fire", "fire", 50) \
    X(SOUL_FIRE, "Soul fire", PLANT, PLAIN, "soul_fire", "soul_fire", "soul_fire", 50) \
    X(CHORUS_PLANT, "Chorus plant", BRANCH, PLAIN, "chorus_plant", "chorus_plant", "chorus_plant", 200) \
    X(CHORUS_FLOWER, "Chorus flower", CACTUS, PLAIN, "chorus_flower", "chorus_flower", "chorus_flower", 200) \
    X(SEAGRASS, "Seagrass", WATER_PLANT, PLAIN, "seagrass", "", "", 50) \
    X(KELP, "Kelp", WATER_PLANT, PLAIN, "kelp_top", "kelp", "", 50) \
    X(BLUE_CORAL, "Blue coral", CUBE, PLAIN, "blue_coral", "blue_coral", "blue_coral", 600) \
    X(PINK_CORAL, "Pink coral", CUBE, PLAIN, "pink_coral", "pink_coral", "pink_coral", 600) \
    X(PURPLE_CORAL, "Purple coral", CUBE, PLAIN, "purple_coral", "purple_coral", "purple_coral", 600) \
    X(RED_CORAL, "Red coral", CUBE, PLAIN, "red_coral", "red_coral", "red_coral", 600) \
    X(YELLOW_CORAL, "Yellow coral", CUBE, PLAIN, "yellow_coral", "yellow_coral", "yellow_coral", 600) \
    X(BLUE_FAN, "Blue coral fan", WATER_PLANT, PLAIN, "blue_fan", "", "", 50) \
    X(PINK_FAN, "Pink coral fan", WATER_PLANT, PLAIN, "pink_fan", "", "", 50) \
    X(PURPLE_FAN, "Purple coral fan", WATER_PLANT, PLAIN, "purple_fan", "", "", 50) \
    X(RED_FAN, "Red coral fan", WATER_PLANT, PLAIN, "red_fan", "", "", 50) \
    X(YELLOW_FAN, "Yellow coral fan", WATER_PLANT, PLAIN, "yellow_fan", "", "", 50) \
    X(GRANITE, "Granite", CUBE, PLAIN, "granite", "granite", "granite", 750) \
    X(DIORITE, "Diorite", CUBE, PLAIN, "diorite", "diorite", "diorite", 750) \
    X(ANDESITE, "Andesite", CUBE, PLAIN, "andesite", "andesite", "andesite", 750) \
    X(TUFF, "Tuff", CUBE, PLAIN, "tuff", "tuff", "tuff", 750) \
    X(COAL_ORE, "Coal ore", CUBE, PLAIN, "coal_ore", "coal_ore", "coal_ore", 1000) \
    X(DEEP_COAL_ORE, "Coal ore", CUBE, PLAIN, "deep_coal_ore", "deep_coal_ore", "deep_coal_ore", 1500) \
    X(COPPER_ORE, "Copper ore", CUBE, PLAIN, "copper_ore", "copper_ore", "copper_ore", 1000) \
    X(DEEP_COPPER_ORE, "Copper ore", CUBE, PLAIN, "deep_copper_ore", "deep_copper_ore", "deep_copper_ore", 1500) \
    X(IRON_ORE, "Iron ore", CUBE, PLAIN, "iron_ore", "iron_ore", "iron_ore", 1000) \
    X(DEEP_IRON_ORE, "Iron ore", CUBE, PLAIN, "deep_iron_ore", "deep_iron_ore", "deep_iron_ore", 1500) \
    X(GOLD_ORE, "Gold ore", CUBE, PLAIN, "gold_ore", "gold_ore", "gold_ore", 1000) \
    X(DEEP_GOLD_ORE, "Gold ore", CUBE, PLAIN, "deep_gold_ore", "deep_gold_ore", "deep_gold_ore", 1500) \
    X(REDSTONE_ORE, "Redstone ore", CUBE, PLAIN, "redstone_ore", "redstone_ore", "redstone_ore", 1000) \
    X(DEEP_REDSTONE_ORE, "Redstone ore", CUBE, PLAIN, "deep_redstone_ore", "deep_redstone_ore", "deep_redstone_ore", 1500) \
    X(LAPIS_ORE, "Lapis ore", CUBE, PLAIN, "lapis_ore", "lapis_ore", "lapis_ore", 1000) \
    X(DEEP_LAPIS_ORE, "Lapis ore", CUBE, PLAIN, "deep_lapis_ore", "deep_lapis_ore", "deep_lapis_ore", 1500) \
    X(DIAMOND_ORE, "Diamond ore", CUBE, PLAIN, "diamond_ore", "diamond_ore", "diamond_ore", 1000) \
    X(DEEP_DIAMOND_ORE, "Diamond ore", CUBE, PLAIN, "deep_diamond_ore", "deep_diamond_ore", "deep_diamond_ore", 1500) \
    X(EMERALD_ORE, "Emerald ore", CUBE, PLAIN, "emerald_ore", "emerald_ore", "emerald_ore", 1000) \
    X(DEEP_EMERALD_ORE, "Emerald ore", CUBE, PLAIN, "deep_emerald_ore", "deep_emerald_ore", "deep_emerald_ore", 1500) \
    X(CORNFLOWER, "Cornflower", PLANT, PLAIN, "cornflower", "cornflower", "cornflower", 50) \
    X(LILY_OF_THE_VALLEY, "Lily of the valley", PLANT, PLAIN, "lily_of_the_valley", "lily_of_the_valley", "lily_of_the_valley", 50) \
    X(SWEET_BERRIES, "Sweet berry bush", PLANT, PLAIN, "sweet_berries", "sweet_berries", "sweet_berries", 100) \
    X(LICHEN, "Glow lichen", COVER, PLAIN, "glow_lichen", "", "", 100) \
    X(LICHEN_WEST, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 100) \
    X(LICHEN_EAST, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 100) \
    X(LICHEN_NORTH, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 100) \
    X(LICHEN_SOUTH, "Glow lichen", VINE, PLAIN, "glow_lichen", "glow_lichen", "glow_lichen", 100) \
    X(SMOOTH_BASALT, "Smooth basalt", CUBE, PLAIN, "smooth_basalt", "smooth_basalt", "smooth_basalt", 700) \
    X(AMETHYST, "Amethyst", CUBE, PLAIN, "amethyst", "amethyst", "amethyst", 750) \
    X(CRYSTALS, "Amethyst crystals", PLANT, PLAIN, "crystals", "crystals", "crystals", 400) \
    X(HANGING_CRYSTALS, "Amethyst crystals", HANGING, PLAIN, "hanging_crystals", "", "", 400) \
    X(SEA_PICKLES, "Sea pickles", WATER_PLANT, PLAIN, "sea_pickles", "", "", 50) \
    X(BLUE_ICE, "Blue ice", CUBE, PLAIN, "blue_ice", "blue_ice", "blue_ice", 600) \
    X(BEE_NEST, "Bee nest", CUBE, PLAIN, "bee_nest_top", "bee_nest", "bee_nest_top", 300) \
    X(NETHER_GOLD_ORE, "Nether gold ore", CUBE, PLAIN, "nether_gold_ore", "nether_gold_ore", "nether_gold_ore", 800) \
    X(ANCIENT_DEBRIS, "Ancient debris", CUBE, PLAIN, "ancient_debris_top", "ancient_debris", "ancient_debris_top", 3000) \
    X(PROPAGULE, "Mangrove propagule", HANGING, PLAIN, "propagule", "", "", 50) \
    X(LICHEN_ABOVE, "Glow lichen", COVER, PLAIN, "glow_lichen", "", "", 100) \
    X(COCOA_WEST, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 200) \
    X(COCOA_EAST, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 200) \
    X(COCOA_NORTH, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 200) \
    X(COCOA_SOUTH, "Cocoa", POD, PLAIN, "cocoa", "cocoa", "cocoa", 200) \
    X(WATER_1, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_2, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_3, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_4, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_5, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_6, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_7, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(WATER_FALL, "Water", LIQUID, WATER, "water", "water", "water", 0) \
    X(LAVA_1, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_2, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_3, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_4, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_5, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_6, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_7, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(LAVA_FALL, "Lava", LIQUID, PLAIN, "lava", "lava", "lava", 0) \
    X(COBBLE, "Cobblestone", CUBE, PLAIN, "cobble", "cobble", "cobble", 800) \
    X(TORCH, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 50) \
    X(TORCH_WEST, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 50) \
    X(TORCH_EAST, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 50) \
    X(TORCH_NORTH, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 50) \
    X(TORCH_SOUTH, "Torch", TORCH, PLAIN, "torch", "torch", "torch", 50)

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
constexpr bool is_solid(uint16_t block) {
    switch (shape_of(block)) {
        case Shape::CUBE: case Shape::CACTUS: case Shape::LATTICE: case Shape::SLAB: case Shape::STALK: case Shape::SPIKE: case Shape::BRANCH: case Shape::POD: return true;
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
constexpr bool is_heavy(uint16_t block) { return block == SAND || block == RED_SAND || block == GRAVEL; }
// The side of its cell that something clings to: 0 for west, then east, north and
// south. The blocks for the four sides have numbers in this order. Others give -1.
constexpr int clings_to(uint16_t block) {
    for (const uint16_t first : { VINE_WEST, LICHEN_WEST, COCOA_WEST, TORCH_WEST }) if (block >= first && block < first + 4) return block - first;
    return -1;
}
// Vines also hold on to the vine above them.
constexpr bool trails(uint16_t block) { return block >= VINE_WEST && block <= VINE_SOUTH; }
// Grass, vines, water and a thin cover of snow give way to a block placed there,
// and leave nothing behind when mined.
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
// What the player gets for a block, where that is not the block itself.
constexpr uint16_t yields(uint16_t block) {
    switch (block) {
        case BAMBOO_TOP: return BAMBOO;
        case CAVE_VINES: return GLOW_BERRIES;
        case HANGING_CRYSTALS: return CRYSTALS;
        case COCOA_EAST: case COCOA_NORTH: case COCOA_SOUTH: return COCOA_WEST;
        case TORCH_WEST: case TORCH_EAST: case TORCH_NORTH: case TORCH_SOUTH: return TORCH;
        case COAL_ORE: case DEEP_COAL_ORE: return TORCH; // Until the player can make them.
        case STALAGMITE: case STALACTITE: case STALACTITE_TIP: return STALAGMITE_TIP;
        case DEEP_COPPER_ORE: case DEEP_IRON_ORE: case DEEP_GOLD_ORE: case DEEP_REDSTONE_ORE: case DEEP_LAPIS_ORE:
        case DEEP_DIAMOND_ORE: case DEEP_EMERALD_ORE: return uint16_t(block - 1);
        default: return block;
    }
}
constexpr int yield_count(uint16_t block) { return block == COAL_ORE || block == DEEP_COAL_ORE ? 4 : 1; }
} // namespace cairn
