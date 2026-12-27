#pragma once
#include "items.h"
#include "noise.h"
#include <array>
#include <utility>
#include <vector>

namespace cairn {
// What lies in the chests of old places and villages, by the odds of Java Edition 1.19. Each kind of
// chest has one or more lists. From each, something is drawn so many times, more often what weighs more.
// AIR stands for what Cairn does not have yet, so that everything else is as frequent as there.
struct Lot { uint16_t item; int weight, least, most; };
struct LootList { uint16_t chest; int least, most; Lot lots[20]; };
inline constexpr LootList LOOT[] = {
    // DUNGEON
    { DUNGEON_LOOT_WEST, 1, 3, { { GOLDEN_APPLE, 15, 1, 1 }, { BOOK, 10, 1, 1 }, { AIR, 104, 0, 0 } } },
    { DUNGEON_LOOT_WEST, 1, 4, { { IRON_INGOT, 10, 1, 4 }, { GOLD_INGOT, 5, 1, 4 }, { BREAD, 20, 1, 1 }, { WHEAT, 20, 1, 4 }, { BUCKET, 10, 1, 1 }, { REDSTONE, 15, 1, 4 }, { COAL, 15, 1, 4 }, {
            BEETROOT_SEEDS, 10, 2, 4 }, { AIR, 20, 0, 0 } } },
    { DUNGEON_LOOT_WEST, 3, 3, { { A_BONE, 10, 1, 8 }, { GUNPOWDER, 10, 1, 8 }, { ROTTEN_FLESH, 10, 1, 8 }, { STRING, 10, 1, 8 } } },
    // MINESHAFT
    { MINESHAFT_LOOT_WEST, 1, 1, { { GOLDEN_APPLE, 20, 1, 1 }, { BOOK, 10, 1, 1 }, { IRON_PICKAXE, 5, 1, 1 }, { AIR, 36, 0, 0 } } },
    { MINESHAFT_LOOT_WEST, 2, 4, { { IRON_INGOT, 10, 1, 5 }, { GOLD_INGOT, 5, 1, 3 }, { REDSTONE, 5, 4, 9 }, { LAPIS, 5, 4, 9 }, { DIAMOND, 3, 1, 2 }, { COAL, 10, 3, 8 }, { BREAD, 15, 1, 3 }, {
            GLOWING_BERRIES, 15, 3, 6 }, { BEETROOT_SEEDS, 10, 2, 4 }, { AIR, 20, 0, 0 } } },
    { MINESHAFT_LOOT_WEST, 3, 3, { { TORCH, 15, 1, 16 }, { AIR, 35, 0, 0 } } },
    // DESERT_TEMPLE
    { DESERT_TEMPLE_LOOT_WEST, 2, 4, { { DIAMOND, 5, 1, 3 }, { IRON_INGOT, 15, 1, 5 }, { GOLD_INGOT, 15, 2, 7 }, { EMERALD, 15, 1, 3 }, { A_BONE, 25, 4, 6 }, { SPIDER_EYE, 25, 1, 3 }, {
            ROTTEN_FLESH, 25, 3, 7 }, { BOOK, 20, 1, 1 }, { GOLDEN_APPLE, 20, 1, 1 }, { AIR, 67, 0, 0 } } },
    { DESERT_TEMPLE_LOOT_WEST, 4, 4, { { A_BONE, 10, 1, 8 }, { GUNPOWDER, 10, 1, 8 }, { ROTTEN_FLESH, 10, 1, 8 }, { STRING, 10, 1, 8 }, { SAND, 10, 1, 8 } } },
    // JUNGLE_TEMPLE
    { JUNGLE_TEMPLE_LOOT_WEST, 2, 6, { { DIAMOND, 3, 1, 3 }, { IRON_INGOT, 10, 1, 5 }, { GOLD_INGOT, 15, 2, 7 }, { BAMBOO, 15, 1, 3 }, { EMERALD, 2, 1, 3 }, { A_BONE, 20, 4, 6 }, { ROTTEN_FLESH,
            16, 3, 7 }, { BOOK, 1, 1, 1 }, { AIR, 6, 0, 0 } } },
    // IGLOO
    { IGLOO_LOOT_WEST, 2, 8, { { APPLE, 15, 1, 3 }, { COAL, 15, 1, 4 }, { GOLD_NUGGET, 10, 1, 3 }, { STONE_AXE, 2, 1, 1 }, { ROTTEN_FLESH, 10, 1, 1 }, { EMERALD, 1, 1, 1 }, { WHEAT, 10, 2, 3 } } },
    { IGLOO_LOOT_WEST, 1, 1, { { GOLDEN_APPLE, 1, 1, 1 } } },
    // RUINED_PORTAL
    { RUINED_PORTAL_LOOT_WEST, 4, 8, { { OBSIDIAN, 40, 1, 2 }, { FLINT, 40, 1, 4 }, { IRON_NUGGET, 40, 9, 18 }, { FLINT_AND_STEEL, 40, 1, 1 }, { GOLDEN_APPLE, 15, 1, 1 }, { GOLD_NUGGET, 15, 4,
            24 }, { GOLDEN_SWORD, 15, 1, 1 }, { GOLDEN_AXE, 15, 1, 1 }, { GOLDEN_HOE, 15, 1, 1 }, { GOLDEN_SHOVEL, 15, 1, 1 }, { GOLDEN_PICKAXE, 15, 1, 1 }, { GOLDEN_BOOTS, 15, 1, 1 }, {
            GOLDEN_CHESTPLATE, 15, 1, 1 }, { GOLDEN_HELMET, 15, 1, 1 }, { GOLDEN_LEGGINGS, 15, 1, 1 }, { GOLDEN_CARROT, 5, 4, 12 }, { GOLD_INGOT, 5, 2, 8 }, { GOLD_BLOCK, 1, 1, 2 }, { AIR, 62, 0, 0 } }
            },
    // SHIP_STORES
    { SHIP_STORES_LOOT_WEST, 3, 10, { { PAPER, 8, 1, 12 }, { POTATO, 7, 2, 6 }, { MOSS, 7, 1, 4 }, { POISONOUS_POTATO, 7, 2, 6 }, { CARROT, 7, 4, 8 }, { WHEAT, 7, 8, 21 }, { COAL, 6, 2, 8 }, {
            ROTTEN_FLESH, 5, 5, 24 }, { PUMPKIN, 2, 1, 3 }, { BAMBOO, 2, 1, 3 }, { GUNPOWDER, 3, 1, 5 }, { LEATHER_CAP, 3, 1, 1 }, { LEATHER_TUNIC, 3, 1, 1 }, { LEATHER_TROUSERS, 3, 1, 1 }, {
            LEATHER_BOOTS, 3, 1, 1 }, { AIR, 11, 0, 0 } } },
    // SHIP_TREASURE
    { SHIP_TREASURE_LOOT_WEST, 3, 6, { { IRON_INGOT, 90, 1, 5 }, { GOLD_INGOT, 10, 1, 5 }, { EMERALD, 40, 1, 5 }, { DIAMOND, 5, 1, 1 }, { AIR, 5, 0, 0 } } },
    { SHIP_TREASURE_LOOT_WEST, 2, 5, { { IRON_NUGGET, 50, 1, 10 }, { GOLD_NUGGET, 10, 1, 10 }, { LAPIS, 20, 1, 10 } } },
    // WEAPON_SMITH
    { WEAPON_SMITH_LOOT_WEST, 3, 8, { { DIAMOND, 3, 1, 3 }, { IRON_INGOT, 10, 1, 5 }, { GOLD_INGOT, 5, 1, 3 }, { BREAD, 15, 1, 3 }, { APPLE, 15, 1, 3 }, { IRON_PICKAXE, 5, 1, 1 }, { IRON_SWORD,
            5, 1, 1 }, { IRON_CHESTPLATE, 5, 1, 1 }, { IRON_HELMET, 5, 1, 1 }, { IRON_LEGGINGS, 5, 1, 1 }, { IRON_BOOTS, 5, 1, 1 }, { OBSIDIAN, 5, 3, 7 }, { AIR, 11, 0, 0 } } },
    // TOOL_SMITH
    { TOOL_SMITH_LOOT_WEST, 3, 8, { { DIAMOND, 1, 1, 3 }, { IRON_INGOT, 5, 1, 5 }, { GOLD_INGOT, 1, 1, 3 }, { BREAD, 15, 1, 3 }, { IRON_PICKAXE, 5, 1, 1 }, { COAL, 1, 1, 3 }, { STICK, 20, 1, 3
            }, { IRON_SHOVEL, 5, 1, 1 } } },
    // ARMOURER
    { ARMOURER_LOOT_WEST, 1, 5, { { IRON_INGOT, 2, 1, 3 }, { BREAD, 4, 1, 4 }, { IRON_HELMET, 1, 1, 1 }, { EMERALD, 1, 1, 1 } } },
    // PLAINS_HOUSE
    { PLAINS_HOUSE_LOOT_WEST, 3, 8, { { GOLD_NUGGET, 1, 1, 3 }, { DANDELION, 2, 1, 1 }, { POPPY, 1, 1, 1 }, { POTATO, 10, 1, 7 }, { BREAD, 10, 1, 4 }, { APPLE, 10, 1, 5 }, { BOOK, 1, 1, 1 }, {
            FEATHER, 1, 1, 1 }, { EMERALD, 2, 1, 4 }, { AIR, 5, 0, 0 } } },
    // DESERT_HOUSE
    { DESERT_HOUSE_LOOT_WEST, 3, 8, { { CLAY_BALL, 1, 1, 1 }, { GREEN_DYE, 1, 1, 1 }, { CACTUS, 10, 1, 4 }, { WHEAT, 10, 1, 7 }, { BREAD, 10, 1, 4 }, { BOOK, 1, 1, 1 }, { DEAD_BUSH, 2, 1, 3 }, {
            EMERALD, 1, 1, 3 } } },
    // SAVANNA_HOUSE
    { SAVANNA_HOUSE_LOOT_WEST, 3, 8, { { GOLD_NUGGET, 1, 1, 3 }, { GRASS, 5, 1, 1 }, { TALL_GRASS, 5, 1, 1 }, { BREAD, 10, 1, 4 }, { WHEAT_SEEDS, 10, 1, 5 }, { EMERALD, 2, 1, 4 }, { TORCH, 1, 1,
            2 }, { BUCKET, 1, 1, 1 }, { AIR, 11, 0, 0 } } },
    // TAIGA_HOUSE
    { TAIGA_HOUSE_LOOT_WEST, 3, 8, { { IRON_NUGGET, 1, 1, 5 }, { FERN, 2, 1, 1 }, { LARGE_FERN, 2, 1, 1 }, { POTATO, 10, 1, 7 }, { BERRIES, 5, 1, 7 }, { BREAD, 10, 1, 4 }, { PUMPKIN_PIE, 1, 1, 1
            }, { EMERALD, 2, 1, 4 }, { SPRUCE_WOOD, 10, 1, 5 }, { AIR, 11, 0, 0 } } },
    // SNOWY_HOUSE
    { SNOWY_HOUSE_LOOT_WEST, 3, 8, { { BLUE_ICE, 1, 1, 1 }, { SNOW, 4, 1, 1 }, { POTATO, 10, 1, 7 }, { BREAD, 10, 1, 4 }, { BEETROOT_SEEDS, 10, 1, 5 }, { BEETROOT_SOUP, 1, 1, 1 }, {
            FURNACE_WEST, 1, 1, 1 }, { EMERALD, 1, 1, 4 }, { SNOWBALL, 10, 1, 7 }, { COAL, 5, 1, 4 } } },
    // VILLAGE_TEMPLE
    { VILLAGE_TEMPLE_LOOT_WEST, 3, 8, { { REDSTONE, 2, 1, 4 }, { BREAD, 7, 1, 4 }, { ROTTEN_FLESH, 7, 1, 4 }, { LAPIS, 1, 1, 4 }, { GOLD_INGOT, 1, 1, 4 }, { EMERALD, 1, 1, 4 } } },
    // BUTCHER
    { BUTCHER_LOOT_WEST, 1, 5, { { EMERALD, 1, 1, 1 }, { RAW_PORK, 6, 1, 3 }, { WHEAT, 6, 1, 3 }, { RAW_BEEF, 6, 1, 3 }, { RAW_MUTTON, 6, 1, 3 }, { COAL, 3, 1, 3 } } },
    // FLETCHER
    { FLETCHER_LOOT_WEST, 1, 5, { { EMERALD, 1, 1, 1 }, { ARROW, 2, 1, 3 }, { FEATHER, 6, 1, 3 }, { EGG, 2, 1, 3 }, { FLINT, 6, 1, 3 }, { STICK, 6, 1, 3 } } },
    // MASON
    { MASON_LOOT_WEST, 1, 5, { { CLAY_BALL, 1, 1, 3 }, { STONE, 2, 1, 1 }, { STONE_BRICKS, 2, 1, 1 }, { BREAD, 4, 1, 4 }, { YELLOW_DYE, 1, 1, 1 }, { SMOOTH_STONE, 1, 1, 1 }, { EMERALD, 1, 1, 1
            }, { AIR, 1, 0, 0 } } },
    // SHEPHERD
    { SHEPHERD_LOOT_WEST, 1, 5, { { WHITE_WOOL, 6, 1, 8 }, { BLACK_WOOL, 3, 1, 3 }, { GREY_WOOL, 2, 1, 3 }, { BROWN_WOOL, 2, 1, 3 }, { LIGHT_GREY_WOOL, 2, 1, 3 }, { EMERALD, 1, 1, 1 }, { SHEARS,
            1, 1, 1 }, { WHEAT, 6, 1, 6 } } },
    // TANNER
    { TANNER_LOOT_WEST, 1, 5, { { LEATHER, 1, 1, 3 }, { LEATHER_TUNIC, 2, 1, 1 }, { LEATHER_BOOTS, 2, 1, 1 }, { LEATHER_CAP, 2, 1, 1 }, { BREAD, 5, 1, 4 }, { LEATHER_TROUSERS, 2, 1, 1 }, {
            EMERALD, 1, 1, 4 }, { AIR, 1, 0, 0 } } },
    // FISHER
    { FISHER_LOOT_WEST, 1, 5, { { EMERALD, 1, 1, 1 }, { WATER_BUCKET, 1, 1, 3 }, { WHEAT_SEEDS, 3, 1, 3 }, { COAL, 2, 1, 3 }, { AIR, 4, 0, 0 } } },
    // MAP_MAKER
    { MAP_MAKER_LOOT_WEST, 1, 5, { { PAPER, 15, 1, 5 }, { BREAD, 15, 1, 4 }, { STICK, 5, 1, 2 }, { AIR, 15, 0, 0 } } },
    // STRONGHOLD_HALL
    { STRONGHOLD_HALL_LOOT_WEST, 2, 3, { { ENDER_PEARL, 10, 1, 1 }, { DIAMOND, 3, 1, 3 }, { IRON_INGOT, 10, 1, 5 }, { GOLD_INGOT, 5, 1, 3 }, { REDSTONE, 5, 4, 9 }, { BREAD, 15, 1, 3 }, { APPLE, 15, 1, 3
            }, { IRON_PICKAXE, 5, 1, 1 }, { IRON_SWORD, 5, 1, 1 }, { IRON_CHESTPLATE, 5, 1, 1 }, { IRON_HELMET, 5, 1, 1 }, { IRON_LEGGINGS, 5, 1, 1 }, { IRON_BOOTS, 5, 1, 1 }, { GOLDEN_APPLE, 1, 1, 1 }, {
            AIR, 6, 0, 0 } } },
    // STRONGHOLD_STORE
    { STRONGHOLD_STORE_LOOT_WEST, 1, 4, { { IRON_INGOT, 10, 1, 5 }, { GOLD_INGOT, 5, 1, 3 }, { REDSTONE, 5, 4, 9 }, { COAL, 10, 3, 8 }, { BREAD, 15, 1, 3 }, { APPLE, 15, 1, 3 }, { IRON_PICKAXE, 1, 1, 1
            }, { AIR, 1, 0, 0 } } },
    // STRONGHOLD_LIBRARY
    { STRONGHOLD_LIBRARY_LOOT_WEST, 2, 10, { { BOOK, 20, 1, 3 }, { PAPER, 20, 2, 7 }, { AIR, 12, 0, 0 } } },
    // FORTRESS
    { FORTRESS_LOOT_WEST, 2, 4, { { DIAMOND, 5, 1, 3 }, { IRON_INGOT, 5, 1, 5 }, { GOLD_INGOT, 15, 1, 3 }, { GOLDEN_SWORD, 5, 1, 1 }, { GOLDEN_CHESTPLATE, 5, 1, 1 }, { FLINT_AND_STEEL, 5, 1, 1 }, {
            NETHER_WART, 5, 3, 7 }, { OBSIDIAN, 2, 2, 4 }, { AIR, 26, 0, 0 } } },
    // END_CITY
    { END_CITY_LOOT_WEST, 2, 6, { { DIAMOND, 5, 2, 7 }, { IRON_INGOT, 10, 4, 8 }, { GOLD_INGOT, 15, 2, 7 }, { EMERALD, 2, 2, 6 }, { BEETROOT_SEEDS, 5, 1, 10 }, { DIAMOND_SWORD, 3, 1, 1 }, { DIAMOND_BOOTS,
            3, 1, 1 }, { DIAMOND_CHESTPLATE, 3, 1, 1 }, { DIAMOND_LEGGINGS, 3, 1, 1 }, { DIAMOND_HELMET, 3, 1, 1 }, { DIAMOND_PICKAXE, 3, 1, 1 }, { DIAMOND_SHOVEL, 3, 1, 1 }, { IRON_SWORD, 3, 1, 1 }, {
            IRON_BOOTS, 3, 1, 1 }, { IRON_CHESTPLATE, 3, 1, 1 }, { IRON_LEGGINGS, 3, 1, 1 }, { IRON_HELMET, 3, 1, 1 }, { IRON_PICKAXE, 3, 1, 1 }, { IRON_SHOVEL, 3, 1, 1 }, { AIR, 6, 0, 0 } } },
};

constexpr int CHEST_ROOM = 27;
// Fills a chest that somebody opens for the first time. The same chest always holds the same.
inline std::array<Stack, CHEST_ROOM> fill_chest(uint16_t chest, uint32_t seed, int x, int y, int z) {
    Dice dice{ hash_cell(seed ^ 0x6c6f6f74u, x, y, z) };
    const uint16_t kind = uint16_t(chest - loot_side(chest));
    std::vector<Stack> found;
    for (const LootList &list : LOOT) if (list.chest == kind) for (int n = list.least + dice.roll(list.most - list.least + 1); n > 0; --n) {
        int sum = 0;
        for (const Lot &lot : list.lots) sum += lot.weight;
        int luck = dice.roll(sum);
        for (const Lot &lot : list.lots) if ((luck -= lot.weight) < 0) {
            int count = lot.item == AIR ? 0 : lot.least + dice.roll(lot.most - lot.least + 1);
            for (; count > 0; count -= stack_size(lot.item)) found.push_back({ lot.item, std::min(count, stack_size(lot.item)), 0 });
            break;
        }
    }
    // Stacks fall apart into smaller ones as long as there is room, and lie anywhere.
    std::array<Stack, CHEST_ROOM> places{};
    for (size_t tries = 0; tries < found.size() && found.size() < size_t(CHEST_ROOM); ++tries) {
        Stack &stack = found[size_t(dice.roll(int(found.size())))];
        if (stack.count < 2) continue;
        const Stack part{ stack.item, 1 + dice.roll(stack.count / 2), 0 };
        stack.count -= part.count;
        found.push_back(part);
    }
    int order[CHEST_ROOM];
    for (int n = 0; n < CHEST_ROOM; ++n) order[n] = n;
    for (int n = CHEST_ROOM; n > 1; --n) std::swap(order[n - 1], order[dice.roll(n)]);
    for (size_t n = 0; n < std::min(found.size(), size_t(CHEST_ROOM)); ++n) places[size_t(order[n])] = found[n];
    return places;
}
} // namespace cairn
