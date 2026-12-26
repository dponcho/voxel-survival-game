#pragma once
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <cstdlib>

namespace cairn {
// Geodes lie deep in the rock: hollow lumps with crystals inside, lined with amethyst
// within a shell of calcite and one of basalt. There is at most one in every cell of
// a grid, away from the cell's borders.
struct Geode {
    static constexpr int CELL = 72, REACH = 9; // How far it may extend from its middle.
    int x = 0, y = 0, z = 0;
    bool cracked = false; // A gap runs from its hollow through the shells.
    uint32_t roll = 0;

    bool is_near(int wx, int wy, int wz, int border) const {
        const int reach = REACH + border;
        return std::abs(wx - x) <= reach && std::abs(wy - y) <= reach && std::abs(wz - z) <= reach;
    }
    // How far a cell lies inside, in 16ths of a block. Three balls have grown together.
    // From one cell to the next this changes by 16 at most, so that no shell has holes.
    int depth(int dx, int dy, int dz) const {
        const auto within = [&](int ox, int oy, int oz, int radius) {
            const int a = dx - ox, b = dy - oy, c = dz - oz, square = 256 * (a * a + b * b + c * c);
            int away = 0;
            for (int bit = 256; bit > 0; bit /= 2) if ((away + bit) * (away + bit) <= square) away += bit;
            return radius - away;
        };
        const auto off = [&](int shift) { return int(roll >> shift & 3) - (roll >> (shift + 2) & 1 ? 1 : 2); };
        const int radius = 84 + int(roll >> 27) % 17;
        return std::max({ within(0, 0, 0, radius), within(off(0), off(3), off(6), radius - 8), within(off(9), off(12), off(15), radius - 16) });
    }
    // What it puts into a cell, or BLOCK_COUNT if the cell is outside.
    uint16_t block(int wx, int wy, int wz) const {
        const int dx = wx - x, dy = wy - y, dz = wz - z, inside = depth(dx, dy, dz);
        if (inside < 0) return BLOCK_COUNT;
        if (cracked && in_crack(dx, dy, dz)) return AIR;
        if (inside < 48) return inside < 16 ? SMOOTH_BASALT : inside < 32 ? CALCITE : AMETHYST;
        const uint32_t h = hash_cell(roll, wx, wy, wz);
        const auto is_lining = [&](int above) { const int d = depth(dx, dy + above, dz); return d >= 32 && d < 48 && !(cracked && in_crack(dx, dy + above, dz)); };
        if (h % 100 < 45 && is_lining(-1)) return CRYSTALS;
        return h % 100 >= 60 && is_lining(1) ? HANGING_CRYSTALS : AIR;
    }

private:
    bool in_crack(int dx, int dy, int dz) const {
        const int ax = int(roll >> 18 & 7) * 2 - 7, az = int(roll >> 21 & 7) * 2 - 7, ay = int(roll >> 24 & 3) * 2 - 3; // Never level, never zero.
        if (dx * ax + dy * ay + dz * az <= 0) return false;
        const int a = dy * az - dz * ay, b = dz * ax - dx * az, c = dx * ay - dy * ax;
        return 2 * (a * a + b * b + c * c) < 5 * (ax * ax + ay * ay + az * az);
    }
};
} // namespace cairn
