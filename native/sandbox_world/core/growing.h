#pragma once
#include "items.h"
#include "physics.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cairn {
// Bushes that lost their berries, or were planted without any, bear new ones in time. In Java
// Edition three blocks in every cube of 4,096 get a chance in each tick, a bush takes one of
// five such chances, and it takes two steps until it bears again. The next chance never
// depends on how long a bush has waited already, so nothing about it has to be saved: the
// bush itself is in the file, and whoever loads it lets it wait anew.
class Growing {
public:
    static constexpr double TICKS = 4096 / 3.0 * 5 * 2; // On average, about eleven minutes.
    static constexpr int NEEDS_LIGHT = 9, LOOKS_AGAIN = 200;
    static constexpr size_t MOST = 4096;
    struct Bush { int x, y, z, left; };

    void add(int x, int y, int z, Dice &dice) {
        if (all.size() >= MOST || std::any_of(all.begin(), all.end(), [&](const Bush &b) { return b.x == x && b.y == y && b.z == z; })) return;
        all.push_back({ x, y, z, wait(dice) });
    }
    // One tick passes. "light(x, y, z)" says how light it is at a place, by day.
    template <class Light>
    void tick(Physics::Ground &ground, Light &&light) {
        for (size_t i = 0; i < all.size();) {
            Bush &b = all[i];
            if (--b.left > 0) { ++i; continue; }
            // Whoever has dug it out or picked it up in the meantime is done with it, and what is
            // not loaded any more is noticed again when it comes back.
            if (ground.get(b.x, b.y, b.z) == BERRY_BUSH) {
                if (light(b.x, b.y, b.z) < NEEDS_LIGHT) { b.left = LOOKS_AGAIN; ++i; continue; }
                if (!ground.set(b.x, b.y, b.z, SWEET_BERRIES)) { b.left = 1; ++i; continue; }
            }
            b = all.back();
            all.pop_back();
        }
    }
    // How long one bush takes.
    static int wait(Dice &dice) { return std::max(20, int(-TICKS * std::log((dice.roll(100000) + 1) / 100001.0))); }

    std::vector<Bush> all;
};
} // namespace cairn
