#pragma once
#include "blocks.h"
#include "noise.h"
#include <algorithm>

namespace cairn {
// Veins of ore and lumps of other rock in the overworld. Each lies inside one cube of
// a grid, so a box of blocks can be filled in without looking around it.
struct Ore {
    Block block;                  // The same ore in deepslate has the next number.
    int lowest, richest, highest; // It gets more common towards its richest height.
    int share;                    // Of 1000 cubes there.
    int size;                     // 1 is a single block, 2 about four, 3 nine, 4 thirteen and 5 seventeen.
};
// Heights as in Java Edition since 1.18.
inline constexpr Ore ORES[] = {
    { COAL_ORE, 0, 96, 190, 300, 5 }, { IRON_ORE, -40, 16, 100, 200, 3 }, { COPPER_ORE, -16, 48, 112, 170, 4 }, { GOLD_ORE, -64, -16, 32, 85, 3 },
    { REDSTONE_ORE, -90, -64, 16, 150, 3 }, { LAPIS_ORE, -50, 0, 50, 45, 3 }, { DIAMOND_ORE, -90, -64, 14, 70, 2 }, { EMERALD_ORE, 20, 160, 320, 130, 1 },
};
constexpr int ORE_CUBE = 8, LUMP_CUBE = 16;

// "finds_emeralds" says whether a column lies in the mountains.
template <class Box, class Finds>
void add_ores(const Box &box, uint32_t seed, int highest, Finds finds_emeralds) {
    const auto each_cube = [&](int size, auto visit) {
        const int top = std::min(box.y + box.size_y - 1, highest);
        for (int cz = floor_div(box.z, size); cz * size < box.z + box.size_z; ++cz) for (int cx = floor_div(box.x, size); cx * size < box.x + box.size_x; ++cx)
            for (int cy = floor_div(box.y, size); cy * size <= top; ++cy) visit(cx * size, cy * size, cz * size);
    };
    // Turns the rock around a point into something else, where near(squared distance, random number) says so.
    const auto replace = [&](int x, int y, int z, int radius, uint32_t roll, uint16_t in_stone, uint16_t in_deepslate, auto near) {
        for (int k = std::max(z - radius, box.z); k <= std::min(z + radius, box.z + box.size_z - 1); ++k)
            for (int i = std::max(x - radius, box.x); i <= std::min(x + radius, box.x + box.size_x - 1); ++i)
                for (int j = std::max(y - radius, box.y); j <= std::min(y + radius, box.y + box.size_y - 1); ++j) {
                    uint16_t &cell = box.at(i, j, k);
                    if ((cell == STONE || cell == DEEPSLATE) && near((i - x) * (i - x) + (j - y) * (j - y) + (k - z) * (k - z), hash_cell(roll, i, j, k)))
                        cell = cell == STONE ? in_stone : in_deepslate;
                }
    };
    each_cube(LUMP_CUBE, [&](int x, int y, int z) {
        const uint32_t roll = hash_cell(seed ^ 0x371u, x, y, z);
        if (roll % 100 >= 45) return;
        constexpr Block kinds[5] = { GRANITE, DIORITE, ANDESITE, GRAVEL, SOIL };
        const Block kind = y < 0 ? (roll >> 8 & 3) == 0 ? GRAVEL : TUFF : kinds[(roll >> 8 & 0xFFFF) * 5 >> 16];
        const int radius = 3 + int(roll >> 24) % 3;
        replace(x + 5 + int(roll >> 10) % 6, y + 5 + int(roll >> 14) % 6, z + 5 + int(roll >> 18) % 6, radius, roll, kind, kind,
                [&](int away, uint32_t h) { return 4 * away + int(h & 15) <= 4 * radius * radius; });
    });
    each_cube(ORE_CUBE, [&](int x, int y, int z) {
        const uint32_t roll = hash_cell(seed ^ 0x372u, x, y, z);
        int left = int(roll % 1000);
        for (const Ore &ore : ORES) {
            const int height = y + ORE_CUBE / 2;
            if (height <= ore.lowest || height >= ore.highest) continue;
            const int range = height < ore.richest ? ore.richest - ore.lowest : ore.highest - ore.richest;
            left -= ore.share * (range - std::abs(height - ore.richest)) / range;
            if (left >= 0) continue;
            if (ore.block == EMERALD_ORE && !finds_emeralds(x, z)) return;
            replace(x + 2 + int(roll >> 12 & 3), y + 2 + int(roll >> 14 & 3), z + 2 + int(roll >> 16 & 3), 2, roll, ore.block, uint16_t(ore.block + 1),
                    [&](int away, uint32_t h) { return away <= int(h % uint32_t(ore.size)); });
            return;
        }
    });
}
} // namespace cairn
