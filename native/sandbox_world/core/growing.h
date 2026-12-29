#pragma once
#include "items.h"
#include "physics.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cairn {
// What changes in fields and bushes by itself, by the rules of Java Edition: crops grow, tilled
// soil drinks or dries out, and bushes that lost their berries bear new ones. In Java Edition
// three blocks in every cube of 4,096 get a chance in each tick. Here every plant waits for its
// own next chance, which comes just as often. How long it has waited never says anything about
// the next one, so nothing about it has to be saved: the plants themselves are in the file, and
// whoever loads them lets them wait anew.
class Growing {
public:
    static constexpr double A_CHANCE = 4096 / 3.0; // For how many ticks a block waits, on average.
    static constexpr int NEEDS_LIGHT = 9, DRINKS_FROM = 4;
    static constexpr int BUSH_CHANCES = 5 * 2; // A bush takes one of five, and two steps until it bears again: about eleven minutes.
    static constexpr size_t MOST = 4096;
    struct Plant { int x, y, z, left; };

    static constexpr bool is_farmland(uint16_t block) { return block == FARMLAND || block == MOIST_FARMLAND; }
    // Whether anything can happen to a block by itself.
    static constexpr bool is_tended(uint16_t block) { return is_sapling(block) || block == BERRY_BUSH || is_farmland(block) || (is_crop(block) && !is_ripe(block)); }

    void add(int x, int y, int z, uint16_t block, Dice &dice) {
        if (all.size() >= MOST || std::any_of(all.begin(), all.end(), [&](const Plant &p) { return p.x == x && p.y == y && p.z == z; })) return;
        all.push_back({ x, y, z, wait(block, dice) });
    }
    // One tick passes. "light(x, y, z)" says how light it is at a place, by day.
    template <class Light>
    void tick(Physics::Ground &ground, Light &&light, Dice &dice) {
        bool grew_tree = false;
        for (size_t i = 0; i < all.size();) {
            Plant &p = all[i];
            if (--p.left > 0) { ++i; continue; }
            // Whoever has dug it out or picked it up in the meantime is done with it, and what is
            // not loaded any more is noticed again when it comes back.
            const uint16_t block = ground.get(p.x, p.y, p.z);
            if (is_tended(block)) {
                const bool tree = is_sapling(block);
                if (tree && grew_tree) { p.left = 1; ++i; continue; }
                uint16_t next = block;
                if (tree) {
                    if (dice.roll(7) == 0 && light(p.x, p.y + 1, p.z) >= NEEDS_LIGHT) {
                        if (seedling(block) == block) ++next;
                        else if (ground.grow_tree(p.x, p.y, p.z)) grew_tree = true;
                    }
                } else next = grown(ground, p.x, p.y, p.z, block, light, dice);
                if (next != block && !ground.set(p.x, p.y, p.z, next)) { p.left = 1; ++i; continue; }
                if (!(tree && grew_tree) && is_tended(next)) { p.left = wait(next, dice); ++i; continue; }
            }
            p = all.back();
            all.pop_back();
        }
    }
    // How long one of them waits.
    static int wait(uint16_t block, Dice &dice) {
        const double mean = A_CHANCE * (block == BERRY_BUSH ? BUSH_CHANCES : 1);
        return std::max(20, int(-mean * std::log((dice.roll(100000) + 1) / 100001.0)));
    }
    // What becomes of it when its chance has come.
    template <class Light>
    static uint16_t grown(Physics::Ground &ground, int x, int y, int z, uint16_t block, Light &&light, Dice &dice) {
        if (is_farmland(block)) {
            if (ground.rains_at(x, y + 1, z) || is_near_water(ground, x, y, z)) return MOIST_FARMLAND;
            // In Java Edition it dries in seven steps.
            if (block == MOIST_FARMLAND) return dice.roll(7) == 0 ? FARMLAND : MOIST_FARMLAND;
            return is_crop(ground.get(x, y + 1, z)) ? FARMLAND : SOIL;
        }
        if (is_wart(block)) return dice.roll(10) == 0 ? uint16_t(block + 1) : block;
        if (light(x, y, z) < NEEDS_LIGHT) return block;
        if (block == BERRY_BUSH) return SWEET_BERRIES;
        if (block >= BEETROOTS_0 && dice.roll(3) == 0) return block;
        return dice.roll(int(25 / speed_of(ground, x, y, z, block)) + 1) == 0 ? uint16_t(block + 1) : block;
    }
    // Bone meal brings a crop two to five steps on, beetroots one step at most.
    static uint16_t fed(uint16_t crop, Dice &dice) {
        const uint16_t ripe = uint16_t(first_form(crop) + (crop >= BEETROOTS_0 ? 3 : 7));
        return std::min<uint16_t>(ripe, uint16_t(crop + (crop >= BEETROOTS_0 ? int(dice.roll(4) != 0) : 2 + dice.roll(4))));
    }
    static bool is_near_water(Physics::Ground &ground, int x, int y, int z) {
        for (int j = y; j <= y + 1; ++j) for (int k = z - DRINKS_FROM; k <= z + DRINKS_FROM; ++k) for (int i = x - DRINKS_FROM; i <= x + DRINKS_FROM; ++i)
            if (const uint16_t b = ground.get(i, j, k); b != Physics::Ground::UNKNOWN && is_water(b)) return true;
        return false;
    }
    // Crops like moist soil around them, and rows better than a whole field of one kind.
    static float speed_of(Physics::Ground &ground, int x, int y, int z, uint16_t crop) {
        float speed = 1;
        for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) {
            const uint16_t soil = ground.get(x + i, y - 1, z + k);
            const float good = soil == MOIST_FARMLAND ? 3.0f : soil == FARMLAND ? 1.0f : 0.0f;
            speed += i == 0 && k == 0 ? good : good / 4;
        }
        const auto same = [&](int i, int k) { const uint16_t b = ground.get(x + i, y, z + k); return b != Physics::Ground::UNKNOWN && first_form(b) == first_form(crop); };
        const bool along_x = same(-1, 0) || same(1, 0), along_z = same(0, -1) || same(0, 1);
        if ((along_x && along_z) || same(-1, -1) || same(1, -1) || same(1, 1) || same(-1, 1)) speed /= 2;
        return speed;
    }
    // Whether somebody who has fallen so far tramples the soil under them.
    static bool tramples(uint16_t onto, double fallen, Dice &dice) { return is_farmland(onto) && dice.roll(1000) < (fallen - 0.5) * 1000; }

    std::vector<Plant> all;
};
} // namespace cairn
