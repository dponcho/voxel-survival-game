#pragma once
#include "blocks.h"

namespace cairn {
// Everything the player can carry and use. A block has the same number there as in the
// world. What is no block has a number from FIRST_THING on. All numbers are for good once a
// world has been saved: add new things at the end.
constexpr uint16_t FIRST_THING = 4096;

// What tools and armour are made of, all as in Java Edition: how hard a block a tool gets
// something out of, how many times faster than a bare hand it is, how many blocks it lasts, and
// how many points harder its blows are. For armour, what it lasts compared to other kinds, how
// many of the 20 points a helmet, a chestplate, leggings and boots give, and how little hard
// blows get through each of them.
enum class Made : uint8_t { OTHERWISE, OF_WOOD, OF_STONE, OF_IRON, OF_GOLD, OF_DIAMOND, OF_LEATHER };
struct Make { Grade grade; int speed, uses, harder; int lasts; int covers[4]; int toughness; };
inline constexpr Make MAKES[] = {
    { Grade::ANY, 1, 0, 0, 0, {}, 0 },
    { Grade::WOOD, 2, 59, 0, 0, {}, 0 },
    { Grade::STONE, 4, 131, 1, 0, {}, 0 },
    { Grade::IRON, 6, 250, 2, 15, { 2, 6, 5, 2 }, 0 },
    { Grade::WOOD, 12, 32, 0, 7, { 2, 5, 3, 1 }, 0 },
    { Grade::DIAMOND, 8, 1561, 3, 33, { 3, 8, 6, 3 }, 2 },
    { Grade::ANY, 1, 0, 0, 5, { 1, 3, 2, 1 }, 0 },
};
constexpr int SHEARS_USES = 238, BOW_USES = 384, SHIELD_USES = 336, LIGHTER_USES = 64;

#define CAIRN_DYE(X, id, name, picture) X(id##_DYE, name " dye", 64, NONE, OTHERWISE)
// Name in code, which is also the name of its picture in tools/art/draw_items.py, name in
// the game, how many make a stack, and for tools their kind and what they are made of.
#define CAIRN_THINGS(X) \
    X(STICK, "Stick", 64, NONE, OTHERWISE) \
    X(COAL, "Coal", 64, NONE, OTHERWISE) \
    X(CHARCOAL, "Charcoal", 64, NONE, OTHERWISE) \
    X(RAW_IRON, "Raw iron", 64, NONE, OTHERWISE) \
    X(RAW_COPPER, "Raw copper", 64, NONE, OTHERWISE) \
    X(RAW_GOLD, "Raw gold", 64, NONE, OTHERWISE) \
    X(IRON_INGOT, "Iron ingot", 64, NONE, OTHERWISE) \
    X(COPPER_INGOT, "Copper ingot", 64, NONE, OTHERWISE) \
    X(GOLD_INGOT, "Gold ingot", 64, NONE, OTHERWISE) \
    X(IRON_NUGGET, "Iron nugget", 64, NONE, OTHERWISE) \
    X(GOLD_NUGGET, "Gold nugget", 64, NONE, OTHERWISE) \
    X(DIAMOND, "Diamond", 64, NONE, OTHERWISE) \
    X(EMERALD, "Emerald", 64, NONE, OTHERWISE) \
    X(LAPIS, "Lapis lazuli", 64, NONE, OTHERWISE) \
    X(REDSTONE, "Redstone dust", 64, NONE, OTHERWISE) \
    X(QUARTZ, "Quartz", 64, NONE, OTHERWISE) \
    X(GLOWSTONE_DUST, "Glowstone dust", 64, NONE, OTHERWISE) \
    X(AMETHYST_SHARD, "Amethyst shard", 64, NONE, OTHERWISE) \
    X(CLAY_BALL, "Clay ball", 64, NONE, OTHERWISE) \
    X(BRICK, "Brick", 64, NONE, OTHERWISE) \
    X(NETHER_BRICK, "Nether brick", 64, NONE, OTHERWISE) \
    X(SNOWBALL, "Snowball", 16, NONE, OTHERWISE) \
    X(WOODEN_PICKAXE, "Wooden pickaxe", 1, PICKAXE, OF_WOOD) \
    X(WOODEN_AXE, "Wooden axe", 1, AXE, OF_WOOD) \
    X(WOODEN_SHOVEL, "Wooden shovel", 1, SHOVEL, OF_WOOD) \
    X(WOODEN_HOE, "Wooden hoe", 1, HOE, OF_WOOD) \
    X(WOODEN_SWORD, "Wooden sword", 1, SWORD, OF_WOOD) \
    X(STONE_PICKAXE, "Stone pickaxe", 1, PICKAXE, OF_STONE) \
    X(STONE_AXE, "Stone axe", 1, AXE, OF_STONE) \
    X(STONE_SHOVEL, "Stone shovel", 1, SHOVEL, OF_STONE) \
    X(STONE_HOE, "Stone hoe", 1, HOE, OF_STONE) \
    X(STONE_SWORD, "Stone sword", 1, SWORD, OF_STONE) \
    X(IRON_PICKAXE, "Iron pickaxe", 1, PICKAXE, OF_IRON) \
    X(IRON_AXE, "Iron axe", 1, AXE, OF_IRON) \
    X(IRON_SHOVEL, "Iron shovel", 1, SHOVEL, OF_IRON) \
    X(IRON_HOE, "Iron hoe", 1, HOE, OF_IRON) \
    X(IRON_SWORD, "Iron sword", 1, SWORD, OF_IRON) \
    X(GOLDEN_PICKAXE, "Golden pickaxe", 1, PICKAXE, OF_GOLD) \
    X(GOLDEN_AXE, "Golden axe", 1, AXE, OF_GOLD) \
    X(GOLDEN_SHOVEL, "Golden shovel", 1, SHOVEL, OF_GOLD) \
    X(GOLDEN_HOE, "Golden hoe", 1, HOE, OF_GOLD) \
    X(GOLDEN_SWORD, "Golden sword", 1, SWORD, OF_GOLD) \
    X(DIAMOND_PICKAXE, "Diamond pickaxe", 1, PICKAXE, OF_DIAMOND) \
    X(DIAMOND_AXE, "Diamond axe", 1, AXE, OF_DIAMOND) \
    X(DIAMOND_SHOVEL, "Diamond shovel", 1, SHOVEL, OF_DIAMOND) \
    X(DIAMOND_HOE, "Diamond hoe", 1, HOE, OF_DIAMOND) \
    X(DIAMOND_SWORD, "Diamond sword", 1, SWORD, OF_DIAMOND) \
    X(SHEARS, "Shears", 1, SHEARS, OTHERWISE) \
    X(BUCKET, "Bucket", 16, NONE, OTHERWISE) \
    X(WATER_BUCKET, "Water bucket", 1, NONE, OTHERWISE) \
    X(LAVA_BUCKET, "Lava bucket", 1, NONE, OTHERWISE) \
    X(APPLE, "Apple", 64, NONE, OTHERWISE) \
    X(MELON_SLICE, "Melon slice", 64, NONE, OTHERWISE) \
    X(BERRIES, "Sweet berries", 64, NONE, OTHERWISE) \
    X(GLOWING_BERRIES, "Glow berries", 64, NONE, OTHERWISE) \
    X(DRIED_KELP, "Dried kelp", 64, NONE, OTHERWISE) \
    X(BOWL, "Bowl", 64, NONE, OTHERWISE) \
    X(MUSHROOM_STEW, "Mushroom stew", 1, NONE, OTHERWISE) \
    X(CHORUS_FRUIT, "Chorus fruit", 64, NONE, OTHERWISE) \
    X(POWDER_SNOW_BUCKET, "Powder snow bucket", 1, NONE, OTHERWISE) \
    X(LEATHER, "Leather", 64, NONE, OTHERWISE) \
    X(FEATHER, "Feather", 64, NONE, OTHERWISE) \
    X(EGG, "Egg", 16, NONE, OTHERWISE) \
    X(STRING, "String", 64, NONE, OTHERWISE) \
    X(A_BONE, "Bone", 64, NONE, OTHERWISE) \
    X(BONE_MEAL, "Bone meal", 64, NONE, OTHERWISE) \
    X(SPIDER_EYE, "Spider eye", 64, NONE, OTHERWISE) \
    X(GUNPOWDER, "Gunpowder", 64, NONE, OTHERWISE) \
    X(FLINT, "Flint", 64, NONE, OTHERWISE) \
    X(PAPER, "Paper", 64, NONE, OTHERWISE) \
    X(BOOK, "Book", 64, NONE, OTHERWISE) \
    X(MILK_BUCKET, "Milk bucket", 1, NONE, OTHERWISE) \
    X(RAW_BEEF, "Raw beef", 64, NONE, OTHERWISE) \
    X(STEAK, "Steak", 64, NONE, OTHERWISE) \
    X(RAW_PORK, "Raw pork chop", 64, NONE, OTHERWISE) \
    X(COOKED_PORK, "Cooked pork chop", 64, NONE, OTHERWISE) \
    X(RAW_MUTTON, "Raw mutton", 64, NONE, OTHERWISE) \
    X(COOKED_MUTTON, "Cooked mutton", 64, NONE, OTHERWISE) \
    X(RAW_CHICKEN, "Raw chicken", 64, NONE, OTHERWISE) \
    X(COOKED_CHICKEN, "Cooked chicken", 64, NONE, OTHERWISE) \
    X(ROTTEN_FLESH, "Rotten flesh", 64, NONE, OTHERWISE) \
    X(ARROW, "Arrow", 64, NONE, OTHERWISE) \
    X(A_BOW, "Bow", 1, BOW, OTHERWISE) \
    X(A_SHIELD, "Shield", 1, SHIELD, OTHERWISE) \
    X(LEATHER_CAP, "Leather cap", 1, HELMET, OF_LEATHER) \
    X(LEATHER_TUNIC, "Leather tunic", 1, CHESTPLATE, OF_LEATHER) \
    X(LEATHER_TROUSERS, "Leather trousers", 1, LEGGINGS, OF_LEATHER) \
    X(LEATHER_BOOTS, "Leather boots", 1, BOOTS, OF_LEATHER) \
    X(IRON_HELMET, "Iron helmet", 1, HELMET, OF_IRON) \
    X(IRON_CHESTPLATE, "Iron chestplate", 1, CHESTPLATE, OF_IRON) \
    X(IRON_LEGGINGS, "Iron leggings", 1, LEGGINGS, OF_IRON) \
    X(IRON_BOOTS, "Iron boots", 1, BOOTS, OF_IRON) \
    X(GOLDEN_HELMET, "Golden helmet", 1, HELMET, OF_GOLD) \
    X(GOLDEN_CHESTPLATE, "Golden chestplate", 1, CHESTPLATE, OF_GOLD) \
    X(GOLDEN_LEGGINGS, "Golden leggings", 1, LEGGINGS, OF_GOLD) \
    X(GOLDEN_BOOTS, "Golden boots", 1, BOOTS, OF_GOLD) \
    X(DIAMOND_HELMET, "Diamond helmet", 1, HELMET, OF_DIAMOND) \
    X(DIAMOND_CHESTPLATE, "Diamond chestplate", 1, CHESTPLATE, OF_DIAMOND) \
    X(DIAMOND_LEGGINGS, "Diamond leggings", 1, LEGGINGS, OF_DIAMOND) \
    X(DIAMOND_BOOTS, "Diamond boots", 1, BOOTS, OF_DIAMOND) \
    CAIRN_COLOURS(CAIRN_DYE, X) \
    X(POPPED_FRUIT, "Popped chorus fruit", 64, NONE, OTHERWISE) \
    X(FLINT_AND_STEEL, "Flint and steel", 1, LIGHTER, OTHERWISE) \
    X(WHEAT, "Wheat", 64, NONE, OTHERWISE) \
    X(WHEAT_SEEDS, "Wheat seeds", 64, NONE, OTHERWISE) \
    X(BREAD, "Bread", 64, NONE, OTHERWISE) \
    X(CARROT, "Carrot", 64, NONE, OTHERWISE) \
    X(POTATO, "Potato", 64, NONE, OTHERWISE) \
    X(BAKED_POTATO, "Baked potato", 64, NONE, OTHERWISE) \
    X(POISONOUS_POTATO, "Poisonous potato", 64, NONE, OTHERWISE) \
    X(BEETROOT, "Beetroot", 64, NONE, OTHERWISE) \
    X(BEETROOT_SEEDS, "Beetroot seeds", 64, NONE, OTHERWISE) \
    X(BEETROOT_SOUP, "Beetroot soup", 1, NONE, OTHERWISE) \
    X(SUGAR, "Sugar", 64, NONE, OTHERWISE) \
    X(COOKIE, "Cookie", 64, NONE, OTHERWISE) \
    X(PUMPKIN_PIE, "Pumpkin pie", 64, NONE, OTHERWISE) \
    X(GOLDEN_APPLE, "Golden apple", 64, NONE, OTHERWISE) \
    X(GOLDEN_CARROT, "Golden carrot", 64, NONE, OTHERWISE) \
    X(BLAZE_ROD, "Blaze rod", 64, NONE, OTHERWISE) \
    X(BLAZE_POWDER, "Blaze powder", 64, NONE, OTHERWISE) \
    X(ENDER_PEARL, "Ender pearl", 16, NONE, OTHERWISE) \
    X(EYE_OF_ENDER, "Eye of ender", 64, NONE, OTHERWISE) \
    X(FIRE_CHARGE, "Fire charge", 64, NONE, OTHERWISE) \
    X(NETHER_WART, "Nether wart", 64, NONE, OTHERWISE) \
    X(GUARD_SHELL, "Guard's shell", 64, NONE, OTHERWISE) \
    X(OAK_BOAT, "Oak boat", 1, NONE, OTHERWISE) \
    X(SPRUCE_BOAT, "Spruce boat", 1, NONE, OTHERWISE) \
    X(BIRCH_BOAT, "Birch boat", 1, NONE, OTHERWISE) \
    X(JUNGLE_BOAT, "Jungle boat", 1, NONE, OTHERWISE) \
    X(ACACIA_BOAT, "Acacia boat", 1, NONE, OTHERWISE) \
    X(DARK_OAK_BOAT, "Dark oak boat", 1, NONE, OTHERWISE) \
    X(MANGROVE_BOAT, "Mangrove boat", 1, NONE, OTHERWISE) \
    X(SPYGLASS, "Spyglass", 1, NONE, OTHERWISE)

enum Thing : uint16_t {
    BEFORE_THINGS = FIRST_THING - 1,
#define X(id, name, stack, tool, made) id,
    CAIRN_THINGS(X)
#undef X
    AFTER_THINGS
};
constexpr int THING_COUNT = AFTER_THINGS - FIRST_THING;
struct ThingType {
    const char *name;
    int stack;
    Tool tool;
    Made made;
};
inline constexpr ThingType THINGS[THING_COUNT] = {
#define X(id, name, stack, tool, made) { name, stack, Tool::tool, Made::made },
    CAIRN_THINGS(X)
#undef X
};
static_assert(BLOCK_COUNT < FIRST_THING);

// So many of one kind. Tools remember how often they were used. No item is nothing.
struct Stack {
    uint16_t item = AIR;
    int count = 0;
    int wear = 0;
};

constexpr bool is_boat(uint16_t item) { return item >= OAK_BOAT && item <= MANGROVE_BOAT; }
constexpr bool is_thing(uint16_t item) { return item >= FIRST_THING && item < AFTER_THINGS; }
constexpr bool is_item(uint16_t item) { return is_thing(item) || (item > AIR && item < BLOCK_COUNT && item_of(item) == item); }
constexpr int stack_size(uint16_t item) { return is_thing(item) ? THINGS[item - FIRST_THING].stack : 64; }
constexpr Tool tool_of(uint16_t item) { return is_thing(item) ? THINGS[item - FIRST_THING].tool : Tool::NONE; }
constexpr const Make &make_of(uint16_t item) { return MAKES[is_thing(item) ? int(THINGS[item - FIRST_THING].made) : 0]; }
// What a crop grows from: carrots and potatoes from themselves, the others from seeds.
constexpr bool is_crop(uint16_t block) { return shape_of(block) == Shape::CROP; }
constexpr uint16_t seed_of(uint16_t crop) {
    switch (first_form(crop)) { case WHEAT_0: return WHEAT_SEEDS; case CARROTS_0: return CARROT; case POTATOES_0: return POTATO; case BEETROOTS_0: return BEETROOT_SEEDS; case NETHER_WART_0: return NETHER_WART; default: return AIR; }
}
constexpr uint16_t sown(uint16_t item) {
    switch (item) { case WHEAT_SEEDS: return WHEAT_0; case CARROT: return CARROTS_0; case POTATO: return POTATOES_0; case BEETROOT_SEEDS: return BEETROOTS_0; case NETHER_WART: return NETHER_WART_0; default: return AIR; }
}
constexpr bool is_ripe(uint16_t block) { return block == WHEAT_7 || block == CARROTS_7 || block == POTATOES_7 || block == BEETROOTS_3 || block == NETHER_WART_3; }
constexpr bool is_wart(uint16_t block) { return block >= NETHER_WART_0 && block <= NETHER_WART_3; } // It grows on soul sand, in any light.

// What somebody who wants a block takes into their hand for it. Berries stand for what they
// grow on. Before format 4 of the file the plants themselves were carried.
constexpr uint16_t carried_as(uint16_t block) {
    switch (block) {
        case SWEET_BERRIES: case BERRY_BUSH: return BERRIES;
        case GLOW_BERRIES: case CAVE_VINES: return GLOWING_BERRIES;
        default: return is_thing(block) ? block : is_crop(block) ? seed_of(block) : item_of(block);
    }
}
// The block that one of these becomes when it is put somewhere, or AIR if it stays what it
// is. Berries become plants that have none yet.
constexpr uint16_t becomes(uint16_t item) {
    if (item == PROPAGULE) return MANGROVE_SAPLING;
    if (is_leaves(item)) return kept_leaves(item);
    return item == BERRIES ? uint16_t(BERRY_BUSH) : item == GLOWING_BERRIES ? uint16_t(CAVE_VINES) : is_thing(item) ? sown(item) : item;
}
// Where armour is worn: 0 on the head, then on the body, the legs and the feet. -1 for the rest.
constexpr int worn_on(uint16_t item) { return tool_of(item) >= Tool::HELMET ? int(tool_of(item)) - int(Tool::HELMET) : -1; }
// How many blocks a tool lasts, or how many blows a piece of armour. Zero for what does not wear out.
constexpr int uses_of(uint16_t item) {
    constexpr int WORN[4] = { 11, 16, 15, 13 };
    switch (tool_of(item)) {
        case Tool::NONE: return 0;
        case Tool::SHEARS: return SHEARS_USES;
        case Tool::LIGHTER: return LIGHTER_USES;
        case Tool::BOW: return BOW_USES;
        case Tool::SHIELD: return SHIELD_USES;
        case Tool::HELMET: case Tool::CHESTPLATE: case Tool::LEGGINGS: case Tool::BOOTS: return WORN[worn_on(item)] * make_of(item).lasts;
        default: return make_of(item).uses;
    }
}

// ---- Mining ---------------------------------------------------------------

// Whether breaking a block with this in the hand leaves anything of it.
constexpr bool gets_through(uint16_t held, uint16_t block) {
    const BlockType &b = BLOCKS[block];
    if (block == COBWEB) return tool_of(held) == Tool::SWORD || tool_of(held) == Tool::SHEARS;
    return b.grade == Grade::ANY || (tool_of(held) == b.tool && make_of(held).grade >= b.grade);
}
// How many times faster than a bare hand it is, in tenths.
constexpr int speed_on(uint16_t held, uint16_t block) {
    const Shape s = shape_of(block);
    switch (tool_of(held)) {
        case Tool::NONE: return 10;
        case Tool::SHEARS: return is_leaves(block) || block == COBWEB ? 150 : is_wool(block) ? 50 : trails(block) || item_of(block) == LICHEN ? 20 : 10;
        case Tool::SWORD:
            if (s == Shape::STALK) return 100000;
            if (block == COBWEB) return 150;
            return is_leaves(block) || s == Shape::PLANT || s == Shape::VINE || s == Shape::POD || block == PUMPKIN || block == MELON || block == CHORUS_PLANT ? 15 : 10;
        default: return tool_of(held) == BLOCKS[block].tool ? 10 * make_of(held).speed : 10;
    }
}
// How many ticks (of which there are 20 in a second) it takes to break a block, or -1 if it
// never breaks. "slower" says how many times longer than on firm ground it takes.
constexpr int ticks_to_mine(uint16_t held, uint16_t block, int slower = 1) {
    const int64_t hardness = BLOCKS[block].hardness;
    if (hardness < 0) return -1;
    const int64_t work = hardness * (gets_through(held, block) ? 30 : 100) * slower, a_tick = 10 * speed_on(held, block);
    return work <= a_tick ? 0 : int((work + a_tick - 1) / a_tick);
}
// How much breaking a block wears out a tool.
constexpr int wear_from(uint16_t held, uint16_t block) {
    if (uses_of(held) == 0 || tool_of(held) >= Tool::BOW || (BLOCKS[block].hardness == 0 && tool_of(held) != Tool::SHEARS)) return 0;
    return tool_of(held) == Tool::SWORD ? 2 : 1;
}

struct Dice {
    uint32_t state;
    int roll(int sides) { return int((state = state * 1664525u + 1013904223u) >> 8) % sides; }
};
constexpr uint16_t BY_ITSELF = 0xFFFE; // Nobody has broken it. It has lost its hold.
// Calls give(item, count) for everything that a block leaves when it is broken with
// something in the hand, or by itself. These are
// the rules of Java Edition without enchantments, for what there is in the game so far.
template <class Give>
void harvest(uint16_t block, uint16_t held, Dice &dice, Give &&give) {
    if (held != BY_ITSELF && !gets_through(held, block)) return;
    if (stained_glass(block) || (block >= WHITE_GLASS_PANE && block <= BLACK_GLASS_PANE)) return;
    if (snow_layers(block)) {
        if (tool_of(held) == Tool::SHOVEL) give(uint16_t(SNOWBALL), snow_layers(block));
        return;
    }
    const bool cut = tool_of(held) == Tool::SHEARS;
    const auto some = [&dice](int least, int most) { return least + dice.roll(most - least + 1); };
    if (is_crop(block)) {
        const uint16_t seed = seed_of(block);
        const auto more = [&dice] { int count = 1; for (int n = 0; n < 3; ++n) count += dice.roll(7) < 4; return count; };
        if (!is_ripe(block)) return give(seed, 1);
        if (is_wart(block)) return give(seed, some(2, 4));
        give(seed == WHEAT_SEEDS ? uint16_t(WHEAT) : seed == BEETROOT_SEEDS ? uint16_t(BEETROOT) : seed, 1);
        give(seed, more());
        if (seed == POTATO && dice.roll(50) == 0) give(uint16_t(POISONOUS_POTATO), 1);
        return;
    }
    if (is_leaves(block)) {
        block = first_form(block);
        if (cut) return give(block, 1);
        if (const uint16_t seed = sapling_from(block); seed != AIR && dice.roll(block == JUNGLE_LEAVES ? 40 : 20) == 0) give(seed, 1);
        if (dice.roll(50) == 0) give(uint16_t(STICK), some(1, 2));
        if ((block == OAK_LEAVES || block == DARK_OAK_LEAVES) && dice.roll(200) == 0) give(uint16_t(APPLE), 1);
        return;
    }
    switch (block) {
        case STONE: return give(uint16_t(COBBLE), 1);
        case DEEPSLATE: return give(uint16_t(COBBLED_DEEPSLATE), 1);
        case TURF: case SNOWY_TURF: case PODZOL: case MYCELIUM: return give(uint16_t(SOIL), 1);
        case CRIMSON_TURF: case WARPED_TURF: return give(uint16_t(NETHER_ROCK), 1);
        case CLAY: return give(uint16_t(CLAY_BALL), 4);
        case GRAVEL: return give(uint16_t(dice.roll(10) == 0 ? uint16_t(FLINT) : block), 1);
        case BOOKSHELF: return give(uint16_t(BOOK), 3);
        case ENDER_CHEST_WEST: case ENDER_CHEST_EAST: case ENDER_CHEST_NORTH: case ENDER_CHEST_SOUTH: return give(uint16_t(OBSIDIAN), 8);
        case SNOW: return give(uint16_t(SNOWBALL), 4);
        case GLOWSTONE: return give(uint16_t(GLOWSTONE_DUST), some(2, 4));
        case MELON: return give(uint16_t(MELON_SLICE), some(3, 7));
        case SWEET_BERRIES: return give(uint16_t(BERRIES), some(2, 3));
        case GLOW_BERRIES: return give(uint16_t(GLOWING_BERRIES), 1);
        case CHORUS_PLANT: if (dice.roll(2) == 0) give(uint16_t(CHORUS_FRUIT), 1); return;
        case COAL_ORE: case DEEP_COAL_ORE: return give(uint16_t(COAL), 1);
        case COPPER_ORE: case DEEP_COPPER_ORE: return give(uint16_t(RAW_COPPER), some(2, 5));
        case IRON_ORE: case DEEP_IRON_ORE: return give(uint16_t(RAW_IRON), 1);
        case GOLD_ORE: case DEEP_GOLD_ORE: return give(uint16_t(RAW_GOLD), 1);
        case REDSTONE_ORE: case DEEP_REDSTONE_ORE: return give(uint16_t(REDSTONE), some(4, 5));
        case LAPIS_ORE: case DEEP_LAPIS_ORE: return give(uint16_t(LAPIS), some(4, 9));
        case DIAMOND_ORE: case DEEP_DIAMOND_ORE: return give(uint16_t(DIAMOND), 1);
        case EMERALD_ORE: case DEEP_EMERALD_ORE: return give(uint16_t(EMERALD), 1);
        case QUARTZ_ORE: return give(uint16_t(QUARTZ), 1);
        case NETHER_GOLD_ORE: return give(uint16_t(GOLD_NUGGET), some(2, 6));
        case CRYSTALS: case HANGING_CRYSTALS: return give(uint16_t(AMETHYST_SHARD), tool_of(held) == Tool::PICKAXE ? 4 : 2);
        case BROWN_CAP: case RED_CAP:
            if (const int count = some(-6, 2); count > 0) give(uint16_t(block == RED_CAP ? RED_MUSHROOM : BROWN_MUSHROOM), count);
            return;
        case DEAD_BUSH:
            if (cut) return give(block, 1);
            if (const int count = some(0, 2); count > 0) give(uint16_t(STICK), count);
            return;
        // Now and then there are seeds in the grass.
        case TALL_GRASS: case LARGE_FERN: case GRASS: case FERN:
            if (cut) return give(block == TALL_GRASS ? uint16_t(GRASS) : block == LARGE_FERN ? uint16_t(FERN) : block, block == TALL_GRASS || block == LARGE_FERN ? 2 : 1);
            if (dice.roll(8) == 0) give(uint16_t(WHEAT_SEEDS), 1);
            return;
        case COBWEB: return give(cut ? block : uint16_t(STRING), 1);
        // Only shears get these whole.
        case VINE_WEST: case VINE_EAST: case VINE_NORTH: case VINE_SOUTH: case HANGING_ROOTS: case NETHER_SPROUTS: case SEAGRASS: case SMALL_DRIPLEAF:
        case LICHEN: case LICHEN_WEST: case LICHEN_EAST: case LICHEN_NORTH: case LICHEN_SOUTH: case LICHEN_ABOVE:
            if (cut) give(item_of(block), 1);
            return;
        case WEEPING_VINES: case TWISTING_VINES: if (cut || dice.roll(3) == 0) give(block, 1); return;
        // These need an enchantment.
        case ICE: case PACKED_ICE: case BLUE_ICE: case GLASS: case MUSHROOM_STEM: case BEE_NEST: case SCULK: case SCULK_VEIN: case SCULK_SENSOR: case SCULK_SHRIEKER: case SCULK_CATALYST:
        case BLUE_CORAL: case PINK_CORAL: case PURPLE_CORAL: case RED_CORAL: case YELLOW_CORAL: case BLUE_FAN: case PINK_FAN: case PURPLE_FAN: case RED_FAN: case YELLOW_FAN:
        case GLASS_PANE: case INFESTED_STONE: case INFESTED_COBBLE: case INFESTED_STONE_BRICKS: case INFESTED_MOSSY_STONE_BRICKS: case INFESTED_CRACKED_STONE_BRICKS: case INFESTED_CHISELED_STONE_BRICKS:
            return;
        // Only one half of a bed or a door leaves one. Two slabs on each other are two.
        default: if (item_of(block) != AIR && (!is_bed(block) || is_bed_head(block)) && !is_upper_door(block)) give(item_of(block), is_both_slabs(block) ? 2 : 1);
    }
}
} // namespace cairn
