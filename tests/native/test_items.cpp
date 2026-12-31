#include "../../native/sandbox_world/core/creatures.h"
#include "../../native/sandbox_world/core/loot.h"
#include "../../native/sandbox_world/core/recipes.h"
#include <cassert>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace cairn;

// The times and wear that Java Edition has for these.
static void check_mining() {
    struct Case { uint16_t held, block; int ticks; };
    for (const Case &c : std::initializer_list<Case>{
            { AIR, STONE, 150 }, { WOODEN_PICKAXE, STONE, 23 }, { STONE_PICKAXE, STONE, 12 }, { IRON_PICKAXE, STONE, 8 }, { DIAMOND_PICKAXE, STONE, 6 }, { GOLDEN_PICKAXE, STONE, 4 },
            { AIR, SOIL, 15 }, { AIR, TURF, 18 }, { DIAMOND_SHOVEL, SOIL, 2 }, { WOODEN_SHOVEL, SAND, 8 }, { AIR, OAK_WOOD, 60 }, { IRON_AXE, OAK_WOOD, 10 }, { AIR, OBSIDIAN, 5000 },
            { DIAMOND_PICKAXE, OBSIDIAN, 188 }, { IRON_PICKAXE, OBSIDIAN, 834 }, { WOODEN_PICKAXE, DIAMOND_ORE, 150 }, { IRON_PICKAXE, DIAMOND_ORE, 15 }, { AIR, BEDROCK, -1 },
            { AIR, POPPY, 0 }, { AIR, TORCH, 0 }, { SHEARS, OAK_LEAVES, 0 }, { AIR, OAK_LEAVES, 6 }, { STONE_SWORD, BAMBOO, 0 }, { WOODEN_AXE, STONE, 150 }, { AIR, CRAFTING_TABLE, 75 },
            { AIR, WHITE_WOOL, 24 }, { SHEARS, RED_WOOL, 5 }, { AIR, BLACK_CARPET, 3 }, { AIR, WHITE_BED_HEAD_EAST, 6 }, { AIR, BOOKSHELF, 45 }, { IRON_PICKAXE, CYAN_CONCRETE, 9 }, { AIR, CYAN_POWDER, 15 } })
        if (ticks_to_mine(c.held, c.block) != c.ticks) {
            std::cerr << BLOCKS[c.block].name << " takes " << ticks_to_mine(c.held, c.block) << " instead of " << c.ticks << std::endl;
            assert(false);
        }
    assert(ticks_to_mine(IRON_PICKAXE, STONE, 5) == 38 && ticks_to_mine(IRON_PICKAXE, STONE, 25) == 188);
    assert(!gets_through(AIR, STONE) && !gets_through(WOODEN_PICKAXE, IRON_ORE) && gets_through(STONE_PICKAXE, IRON_ORE) && !gets_through(GOLDEN_PICKAXE, IRON_ORE) && !gets_through(DIAMOND_AXE, STONE) && gets_through(AIR, OAK_WOOD));
    assert(wear_from(IRON_PICKAXE, STONE) == 1 && wear_from(IRON_PICKAXE, SOIL) == 1 && wear_from(IRON_PICKAXE, POPPY) == 0 && wear_from(IRON_SWORD, SOIL) == 2 && wear_from(SHEARS, GRASS) == 1 && wear_from(AIR, STONE) == 0 && wear_from(BUCKET, STONE) == 0);
    assert(uses_of(WOODEN_AXE) == 59 && uses_of(GOLDEN_HOE) == 32 && uses_of(DIAMOND_PICKAXE) == 1561 && uses_of(SHEARS) == 238 && uses_of(STICK) == 0 && uses_of(STONE) == 0);
    // Armour is worn where it belongs, and lasts as long as in Java Edition.
    const std::vector<std::vector<int>> lasts = { { 55, 80, 75, 65 }, { 165, 240, 225, 195 }, { 77, 112, 105, 91 }, { 363, 528, 495, 429 } };
    for (int make = 0; make < 4; ++make) for (int piece = 0; piece < 4; ++piece) {
        const uint16_t item = uint16_t(LEATHER_CAP + 4 * make + piece);
        assert(worn_on(item) == piece && uses_of(item) == lasts[size_t(make)][size_t(piece)] && stack_size(item) == 1 && wear_from(item, STONE) == 0);
    }
    assert(worn_on(DIAMOND_HOE) == -1 && worn_on(STONE) == -1 && worn_on(A_SHIELD) == -1 && uses_of(A_BOW) == 384 && uses_of(A_SHIELD) == 336 && wear_from(A_BOW, STONE) == 0 && wear_from(A_SHIELD, STONE) == 0);
}

// Everything that breaks leaves only things that exist, and what Java Edition says.
static void check_harvest() {
    Dice dice{ 1 };
    const auto gets = [&](uint16_t block, uint16_t held, int rounds = 1) {
        std::map<uint16_t, int> found;
        for (int n = 0; n < rounds; ++n) harvest(block, held, dice, [&](uint16_t item, int count) {
            assert(is_item(item) && count > 0 && count <= stack_size(item));
            found[item] += count;
        });
        return found;
    };
    using Found = std::map<uint16_t, int>;
    for (int b = 1; b < BLOCK_COUNT; ++b) for (const uint16_t held : { uint16_t(AIR), uint16_t(DIAMOND_PICKAXE), uint16_t(DIAMOND_SHOVEL), uint16_t(SHEARS), uint16_t(STICK) }) gets(uint16_t(b), held, 50);
    assert(gets(STONE, AIR).empty() && gets(STONE, WOODEN_PICKAXE) == (Found{ { COBBLE, 1 } }) && gets(DEEP_IRON_ORE, STONE_PICKAXE) == (Found{ { RAW_IRON, 1 } }));
    assert(gets(TURF, AIR) == (Found{ { SOIL, 1 } }) && gets(CLAY, AIR) == (Found{ { CLAY_BALL, 4 } }) && gets(TORCH_EAST, AIR) == (Found{ { TORCH, 1 } }));
    assert(gets(GRASS, SHEARS) == (Found{ { GRASS, 1 } }) && gets(ICE, DIAMOND_PICKAXE).empty() && gets(WATER, AIR).empty() && gets(FIRE, AIR).empty());
    assert(gets(BURNING_FURNACE_NORTH, STONE_PICKAXE) == (Found{ { FURNACE_WEST, 1 } }) && gets(CHEST_RIGHT_EAST, AIR) == (Found{ { CHEST_WEST, 1 } }) && gets(FURNACE_WEST, AIR).empty());
    assert(gets(GLOW_BERRIES, AIR) == (Found{ { GLOWING_BERRIES, 1 } }) && gets(CAVE_VINES, AIR).empty() && gets(BERRY_BUSH, AIR).empty() && gets(POWDER_SNOW, STONE_SHOVEL).empty());
    assert(gets(SNOW_5, STONE_SHOVEL) == (Found{ { SNOWBALL, 5 } }) && gets(RED_GLASS, AIR).empty() && gets(BLUE_GLASS_PANE, DIAMOND_PICKAXE).empty());
    assert(gets(VINE_NORTH, SHEARS) == (Found{ { VINE_WEST, 1 } }) && gets(SNOW_COVER, AIR).empty() && gets(SNOW_COVER, STONE_SHOVEL) == (Found{ { SNOWBALL, 1 } }));
    const auto within = [&](uint16_t block, uint16_t held, uint16_t item, double each, size_t kinds = 1) {
        const Found found = gets(block, held, 20000);
        assert(found.size() == kinds && std::abs(found.at(item) / 20000.0 - each) < each * 0.1);
    };
    within(OAK_LEAVES, AIR, STICK, 0.03, 3);
    within(BIRCH_LEAVES, AIR, STICK, 0.03, 2);
    within(BIRCH_LEAVES, BY_ITSELF, BIRCH_SAPLING, 0.05, 2);
    within(JUNGLE_LEAVES, AIR, JUNGLE_SAPLING, 0.025, 2);
    int apples = 0;
    for (int n = 0; n < 200000; ++n) harvest(n & 1 ? OAK_LEAVES : DARK_OAK_LEAVES, AIR, dice, [&](uint16_t item, int count) { apples += item == APPLE ? count : 0; });
    assert(apples > 900 && apples < 1100);
    within(MELON, AIR, MELON_SLICE, 5);
    within(SWEET_BERRIES, AIR, BERRIES, 2.5);
    within(CHORUS_PLANT, AIR, CHORUS_FRUIT, 0.5);
    within(COPPER_ORE, STONE_PICKAXE, RAW_COPPER, 3.5);
    within(LAPIS_ORE, STONE_PICKAXE, LAPIS, 6.5);
    within(GLOWSTONE, AIR, GLOWSTONE_DUST, 3);
    within(RED_CAP, AIR, RED_MUSHROOM, 1 / 3.0);
    within(DEAD_BUSH, AIR, STICK, 1);
    // Seeds are in the grass, and whoever reaps too early gets them back and nothing else.
    within(GRASS, AIR, WHEAT_SEEDS, 0.125);
    within(FERN, AIR, WHEAT_SEEDS, 0.125);
    within(WHEAT_7, AIR, WHEAT_SEEDS, 2.714, 2);
    within(WHEAT_7, AIR, WHEAT, 1, 2);
    within(BEETROOTS_3, AIR, BEETROOT_SEEDS, 2.714, 2);
    within(CARROTS_7, AIR, CARROT, 3.714);
    int poisonous = 0;
    for (int n = 0; n < 200000; ++n) harvest(POTATOES_7, AIR, dice, [&](uint16_t item, int count) { poisonous += item == POISONOUS_POTATO ? count : 0; });
    assert(poisonous > 3600 && poisonous < 4400);
    assert(gets(WHEAT_3, AIR) == (Found{ { WHEAT_SEEDS, 1 } }) && gets(CARROTS_0, AIR) == (Found{ { CARROT, 1 } }) && gets(BEETROOTS_2, DIAMOND_HOE) == (Found{ { BEETROOT_SEEDS, 1 } }));
    assert(gets(FARMLAND, AIR) == (Found{ { SOIL, 1 } }) && gets(MOIST_FARMLAND, DIAMOND_SHOVEL) == (Found{ { SOIL, 1 } }) && gets(TRODDEN_PATH, AIR) == (Found{ { SOIL, 1 } }) && gets(HAY_X, AIR) == (Found{ { HAY, 1 } }));
    // A chest that nobody has opened is a chest. What was in it is a matter of core/loot.h.
    assert(gets(MINESHAFT_LOOT_NORTH, AIR) == (Found{ { CHEST_WEST, 1 } }) && gets(SPIDER_CAGE, DIAMOND_PICKAXE).empty() && gets(LANTERN_HUNG, WOODEN_PICKAXE) == (Found{ { LANTERN, 1 } }) && gets(CRYING_OBSIDIAN, IRON_PICKAXE).empty());
    assert(gets(COBWEB, AIR).empty() && gets(COBWEB, WOODEN_SWORD) == (Found{ { STRING, 1 } }) && gets(COBWEB, SHEARS) == (Found{ { COBWEB, 1 } }) && ticks_to_mine(IRON_SWORD, COBWEB) == 8 && ticks_to_mine(AIR, COBWEB) == 400);
    // Only one half of a bed leaves the bed, or there would be two.
    assert(gets(RED_BED_HEAD_NORTH, AIR) == (Found{ { RED_BED_FOOT_WEST, 1 } }) && gets(RED_BED_FOOT_NORTH, AIR).empty() && gets(BOOKSHELF, AIR) == (Found{ { BOOK, 3 } }) && gets(LIME_CARPET, AIR) == (Found{ { LIME_CARPET, 1 } }));
    // The same goes for doors, two slabs on each other are two, and whatever form something has, it is the same thing.
    assert(gets(OAK_DOOR_UPPER_LEFT_WEST, AIR).empty() && gets(OAK_DOOR_RIGHT_OPEN_SOUTH, AIR) == (Found{ { OAK_DOOR_LEFT_WEST, 1 } }) && gets(BIRCH_SLAB_BOTH, AIR) == (Found{ { BIRCH_SLAB, 2 } }) && gets(BIRCH_SLAB_HUNG, AIR) == (Found{ { BIRCH_SLAB, 1 } }));
    assert(gets(STONE_STAIRS_HUNG_EAST, STONE_PICKAXE) == (Found{ { STONE_STAIRS_WEST, 1 } }) && gets(STONE_STAIRS_EAST, AIR).empty() && gets(OAK_WOOD_X, AIR) == (Found{ { OAK_WOOD, 1 } }) && gets(LADDER_SOUTH, AIR) == (Found{ { LADDER_WEST, 1 } }));
    assert(gets(GLASS_PANE, DIAMOND_PICKAXE).empty() && gets(IRON_BARS, WOODEN_PICKAXE) == (Found{ { IRON_BARS, 1 } }) && gets(IRON_DOOR_LEFT_WEST, AIR).empty() && gets(IRON_DOOR_LEFT_WEST, BY_ITSELF) == (Found{ { IRON_DOOR_LEFT_WEST, 1 } }) && gets(SNOW_COVER, BY_ITSELF).empty());
    const Found stones = gets(GRAVEL, AIR, 20000);
    assert(stones.size() == 2 && stones.at(FLINT) > 1800 && stones.at(FLINT) < 2200 && stones.at(FLINT) + stones.at(GRAVEL) == 20000);
}

static int find(std::initializer_list<uint16_t> grid) {
    std::vector<uint16_t> cells(grid);
    return find_recipe(cells.data(), cells.size() == 4 ? 2 : 3);
}
static uint16_t made(std::initializer_list<uint16_t> grid) {
    const int n = find(grid);
    return n < 0 ? uint16_t(AIR) : RECIPES[n].makes;
}

static void check_recipes() {
    constexpr uint16_t _ = AIR, P = OAK_PLANKS, S = STICK, C = COBBLE;
    assert(made({ OAK_WOOD, _, _, _ }) == OAK_PLANKS && made({ _, _, _, BIRCH_WOOD }) == BIRCH_PLANKS && made({ OAK_WOOD, OAK_WOOD, _, _ }) == AIR);
    assert(made({ P, _, P, _ }) == STICK && made({ _, BIRCH_PLANKS, _, P }) == STICK && made({ P, P, _, _ }) == AIR && made({ P, P, WARPED_PLANKS, P }) == CRAFTING_TABLE);
    assert(made({ COAL, _, S, _ }) == TORCH && made({ _, CHARCOAL, _, S }) == TORCH && made({ S, _, COAL, _ }) == AIR);
    assert(made({ P, P, P, _, S, _, _, S, _ }) == WOODEN_PICKAXE && made({ C, C, BLACKSTONE, _, S, _, _, S, _ }) == STONE_PICKAXE && made({ C, P, C, _, S, _, _, S, _ }) == AIR);
    assert(made({ C, C, _, C, S, _, _, S, _ }) == STONE_AXE && made({ _, C, C, _, S, C, _, S, _ }) == STONE_AXE && made({ C, C, _, S, C, _, S, _, _ }) == STONE_AXE);
    assert(made({ _, C, _, _, S, _, _, S, _ }) == STONE_SHOVEL && made({ _, _, C, _, _, S, _, _, S }) == STONE_SHOVEL && made({ C, _, _, S, _, _, _, _, _ }) == AIR);
    assert(made({ C, C, C, C, _, C, C, C, C }) == FURNACE_WEST && made({ P, P, P, P, _, P, P, P, P }) == CHEST_WEST && made({ P, P, P, P, S, P, P, P, P }) == AIR);
    assert(made({ _, IRON_INGOT, IRON_INGOT, _ }) == SHEARS && made({ IRON_INGOT, _, _, IRON_INGOT }) == SHEARS);
    assert(made({ C, _, _, _, _, _, _, _, VINE_WEST }) == MOSSY_COBBLE && made({ MOSS, C, _, _ }) == MOSSY_COBBLE && made({ MOSS, C, C, _ }) == AIR);
    assert(made({ C, QUARTZ, QUARTZ, C }) == DIORITE && made({ QUARTZ, C, C, QUARTZ }) == DIORITE);
    assert(made({ P, _, P, _, P, _, _, _, _ }) == BOWL && RECIPES[find({ P, _, P, _, BIRCH_PLANKS, _, _, _, _ })].count == 4);
    assert(made({ BOWL, RED_MUSHROOM, _, BROWN_MUSHROOM }) == MUSHROOM_STEW && made({ BROWN_MUSHROOM, BOWL, RED_MUSHROOM, _ }) == MUSHROOM_STEW && made({ BOWL, RED_MUSHROOM, _, RED_MUSHROOM }) == AIR);

    // The way round matters for a bow only in height, and not at all for dyes.
    constexpr uint16_t T = STRING, W = WHITE_WOOL, I = IRON_INGOT;
    assert(made({ _, S, T, S, _, T, _, S, T }) == A_BOW && made({ T, S, _, T, _, S, T, S, _ }) == A_BOW && made({ S, _, T, _, S, T, S, _, T }) == AIR);
    assert(made({ P, I, P, P, P, P, _, P, _ }) == A_SHIELD && made({ FLINT, _, _, S, _, _, FEATHER, _, _ }) == ARROW && made({ W, W, W, P, P, WARPED_PLANKS, _, _, _ }) == WHITE_BED_FOOT_WEST && made({ W, W, RED_WOOL, P, P, P, _, _, _ }) == AIR);
    assert(made({ I, I, I, I, _, I, _, _, _ }) == IRON_HELMET && made({ I, _, I, I, I, I, I, I, I }) == IRON_CHESTPLATE && made({ I, I, I, I, _, I, I, _, I }) == IRON_LEGGINGS && made({ _, _, _, I, _, I, I, _, I }) == IRON_BOOTS);
    assert(made({ RED_DYE, W, _, _ }) == RED_WOOL && made({ _, W, W, _ }) == AIR && made({ W, W, _, _ }) == WHITE_CARPET && made({ PURPLE_BED_FOOT_WEST, RED_DYE, _, _ }) == AIR);
    assert(made({ GRAVEL, SAND, GRAVEL, SAND, BLUE_DYE, SAND, GRAVEL, SAND, GRAVEL }) == BLUE_POWDER && made({ GRAVEL, SAND, GRAVEL, SAND, SAND, SAND, GRAVEL, SAND, GRAVEL }) == AIR);
    assert(made({ OAK_WOOD, OAK_WOOD, OAK_WOOD, OAK_WOOD }) == OAK_BARK && made({ OAK_BARK, _, _, _ }) == OAK_PLANKS && made({ OAK_BARK, OAK_BARK, OAK_BARK, OAK_BARK }) == AIR && made({ OAK_WOOD, BIRCH_WOOD, OAK_WOOD, OAK_WOOD }) == AIR);

    constexpr uint16_t G = GUNPOWDER, O = OAK_PLANKS;
    assert(made({ G, SAND, G, RED_SAND, G, SAND, G, SAND, G }) == TNT);
    assert(made({ G, SAND, G, RED_SAND, SAND, SAND, G, SAND, G }) == AIR);
    assert(made({ O, _, O, O, O, O, _, _, _ }) == OAK_BOAT && made({ O, _, O, O, BIRCH_PLANKS, O, _, _, _ }) == AIR);
    assert(burns_for(SPRUCE_BOAT) == 1200 && stack_size(BIRCH_BOAT) == 1 && stack_size(SPYGLASS) == 1);

    // Every recipe is found when it lies in a table, whatever way round, and no other one is.
    std::set<std::string> seen;
    for (int n = 0; n < RECIPE_COUNT; ++n) {
        const Recipe &r = RECIPES[n];
        const Layout l = lay_out(r);
        assert(is_item(r.makes) && r.count > 0 && r.count <= stack_size(r.makes) && l.across >= 1 && l.across <= (l.any_order ? 9 : 3) && l.down >= 1 && l.down <= (l.any_order ? 1 : 3));
        uint16_t grid[9]{};
        for (int y = 0; y < l.down; ++y) for (int x = 0; x < l.across; ++x) {
            const uint16_t need = l.needs[y * l.across + x];
            for (int item = 1; item < AFTER_THINGS && need != AIR; ++item) if (is_item(uint16_t(item)) && fits(need, uint16_t(item))) { grid[y * 3 + x] = uint16_t(item); break; }
            assert((need == AIR) == (grid[y * 3 + x] == AIR));
        }
        assert(find_recipe(grid, 3) == n);
        std::string key(reinterpret_cast<const char *>(grid), sizeof grid);
        assert(seen.insert(key).second);
    }

    // Starting with bare hands, everything that can be made can be reached. Nothing can be
    // turned round and round into more of itself.
    std::set<uint16_t> have;
    Dice dice{ 7 };
    for (size_t before = 0; before != have.size() || before == 0;) {
        before = have.size();
        std::vector<uint16_t> tools{ AIR };
        for (const uint16_t item : have) if (tool_of(item) != Tool::NONE) tools.push_back(item);
        for (const Species kind : { COW, PIG, SHEEP, CHICKEN, ZOMBIE, SKELETON, SPIDER, SMOULDER, ENDER_WALKER, BLAZE, CHARRED_SKELETON, CITY_GUARD }) for (int n = 0; n < 60; ++n) {
            Creature c;
            c.species = kind;
            c.colour = natural_colour(dice);
            c.hit_by_player = 1;
            loot(c, dice, [&](const Stack &what) { have.insert(what.item); });
        }
        have.insert(EGG);
        for (int b = 1; b < OAK_PLANKS; ++b) for (const uint16_t held : tools) for (int n = 0; n < 60; ++n) harvest(uint16_t(b), held, dice, [&](uint16_t item, int) { have.insert(item); });
        // What grows in the gardens of villages, and what lies in the chests of old places.
        for (int b = WHEAT_0; b <= BEETROOTS_3; ++b) for (int n = 0; n < 60; ++n) harvest(uint16_t(b), AIR, dice, [&](uint16_t item, int) { have.insert(item); });
        for (int b = NETHER_WART_0; b <= NETHER_WART_3; ++b) for (int n = 0; n < 60; ++n) harvest(uint16_t(b), AIR, dice, [&](uint16_t item, int) { have.insert(item); });
        for (int chest = DUNGEON_LOOT_WEST; chest <= END_CITY_LOOT_WEST; chest += 4) if (is_loot(uint16_t(chest)) && loot_side(uint16_t(chest)) == 0) for (int n = 0; n < 200; ++n) for (const Stack &found : fill_chest(uint16_t(chest), uint32_t(n), n, 60, chest)) if (found.item != AIR) have.insert(found.item);
        const auto has = [&](uint16_t need) { return need == AIR || std::any_of(have.begin(), have.end(), [&](uint16_t item) { return fits(need, item); }); };
        for (const Recipe &r : RECIPES) if (has(r.needs[0]) && has(r.needs[1]) && has(r.needs[2])) have.insert(r.makes);
        for (const uint16_t item : std::vector<uint16_t>(have.begin(), have.end())) if (smelts_into(item) != AIR && have.count(FURNACE_WEST)) have.insert(smelts_into(item));
        if (have.count(BUCKET)) { have.insert(WATER_BUCKET); have.insert(LAVA_BUCKET); have.insert(POWDER_SNOW_BUCKET); have.insert(MILK_BUCKET); }
        for (const uint16_t item : std::vector<uint16_t>(have.begin(), have.end())) if (is_powder(item)) have.insert(set_powder(item));
    }
    assert(have.count(BLACK_DYE) && have.count(GREY_DYE) && have.count(BLACK_GLASS_PANE));
    for (int item = 1; item < AFTER_THINGS; ++item) {
        const bool craftable = std::any_of(std::begin(RECIPES), std::end(RECIPES), [&](const Recipe &r) { return r.makes == item; });
        if ((is_thing(uint16_t(item)) || (craftable && item != PACKED_ICE && item != BLUE_ICE)) && !have.count(uint16_t(item))) {
            std::cerr << "Nobody can get " << (is_thing(uint16_t(item)) ? THINGS[item - FIRST_THING].name : BLOCKS[item].name) << std::endl;
            assert(false);
        }
    }
    // Give everything a value, as much as what it is made from. If this does not come to an
    // end, something can be made out of nothing.
    std::map<uint16_t, double> worth;
    for (int item = 1; item < AFTER_THINGS; ++item) worth[uint16_t(item)] = 1e9;
    for (const uint16_t raw : have) if (std::none_of(std::begin(RECIPES), std::end(RECIPES), [&](const Recipe &r) { return r.makes == raw; })) worth[raw] = 1;
    for (int round = 0; round < 200; ++round) {
        bool changed = false;
        for (const Recipe &r : RECIPES) {
            const Layout l = lay_out(r);
            double cost = 0;
            for (const uint16_t need : l.needs) if (need != AIR) {
                double least = 1e9;
                for (const auto &[item, value] : worth) if (fits(need, item)) least = std::min(least, value);
                cost += least;
            }
            if (cost / r.count < worth[r.makes] * 0.999999) { worth[r.makes] = cost / r.count; changed = true; }
        }
        if (!changed) break;
        assert(round < 100);
    }
}

static void check_furnace() {
    assert(smelts_into(RAW_IRON) == IRON_INGOT && smelts_into(SAND) == GLASS && smelts_into(OAK_WOOD) == CHARCOAL && smelts_into(CRIMSON_STEM) == AIR && smelts_into(STICK) == AIR);
    assert(burns_for(COAL) == 1600 && burns_for(OAK_PLANKS) == 300 && burns_for(WARPED_PLANKS) == 0 && burns_for(WOODEN_HOE) == 200 && burns_for(STONE_HOE) == 0 && burns_for(GOLDEN_HOE) == 0 &&
            burns_for(STICK) == 100 && burns_for(BOWL) == 100 && smelts_into(KELP) == DRIED_KELP && burns_for(LAVA_BUCKET) == 20000 && burns_for(STONE) == 0 && burns_for(AIR) == 0);
    assert(burns_for(OAK_STAIRS_WEST) == 300 && burns_for(BIRCH_SLAB) == 150 && burns_for(MANGROVE_DOOR_LEFT_WEST) == 200 && burns_for(SPRUCE_FENCE) == 300 && burns_for(OAK_TRAPDOOR_WEST) == 300 && burns_for(CRIMSON_DOOR_LEFT_WEST) == 0 && burns_for(WARPED_SLAB) == 0 &&
            burns_for(LADDER_WEST) == 300 && burns_for(STONE_SLAB) == 0 && smelts_into(NETHER_BRICKS) == CRACKED_NETHER_BRICKS && smelts_into(CHISELED_STONE_BRICKS) == AIR);
    for (int item = 0; item < AFTER_THINGS; ++item) if (smelts_into(uint16_t(item)) != AIR) assert(is_item(uint16_t(item)) && is_item(smelts_into(uint16_t(item))));
}

int main() {
    for (int b = 0; b < BLOCK_COUNT; ++b) {
        const uint16_t item = carried_as(uint16_t(b));
        assert(item_of(item_of(uint16_t(b))) == item_of(uint16_t(b)) && carried_as(item) == item && (item == AIR || is_item(item)));
        // What is taken up somewhere can be put down again, as the same kind of thing.
        assert(item == AIR || (is_thing(becomes(item)) == false && carried_as(becomes(item)) == item));
    }
    assert(becomes(APPLE) == AIR && becomes(BERRIES) == BERRY_BUSH && becomes(GLOWING_BERRIES) == CAVE_VINES && becomes(STONE) == STONE);
    assert(is_item(STONE) && !is_item(AIR) && !is_item(WATER) && !is_item(TORCH_WEST) && is_item(STICK) && !is_item(uint16_t(AFTER_THINGS)) && !is_item(FIRST_THING - 1));
    check_mining();
    check_harvest();
    check_recipes();
    check_furnace();
    std::cout << RECIPE_COUNT << " recipes, " << THING_COUNT << " things, " << BLOCK_COUNT << " blocks" << std::endl;
}
