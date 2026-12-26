#pragma once
#include "blocks.h"
#include <algorithm>
#include <cmath>

namespace cairn {
// The room a block takes up in its cell, for whoever bumps into it or aims at it.
struct Box {
    double from[3], to[3];
};

// Sides are counted as in clings_to(): west, east, north and south. This is the one on the
// right of somebody who looks at a front on the given side.
constexpr int side_to_the_right(int front) { return front == 0 ? 3 : front == 1 ? 2 : front - 2; }
// For half of a double chest, the side on which its other half stands. Otherwise -1.
constexpr int other_half(uint16_t block) {
    if (block < CHEST_LEFT_WEST || block > CHEST_RIGHT_SOUTH) return -1;
    const int side = side_to_the_right(front_of(block));
    return block < CHEST_RIGHT_WEST ? side : side ^ 1;
}

constexpr Box box_of(uint16_t block) {
    constexpr double THIN = 0.0625;
    const auto narrow = [](double gap, double low, double high) { return Box{ { gap, low, gap }, { 1 - gap, high, 1 - gap } }; };
    const int side = clings_to(block), axis = side < 2 ? 0 : 2;
    switch (shape_of(block)) {
        case Shape::PLANT: case Shape::TALL_PLANT: return narrow(0.15, 0, 0.8);
        case Shape::HANGING: return narrow(0.15, 0.2, 1);
        case Shape::PAD: return narrow(0.05, 0, 0.95);
        case Shape::COVER: {
            const double high = block == SNOW_COVER || block == LILY_PAD ? 2 * THIN : THIN;
            return hangs(block) ? narrow(0, 1 - THIN, 1) : narrow(0, 0, high);
        }
        case Shape::SLAB: return narrow(0, 0, 0.5);
        case Shape::BED: return narrow(0, 0, 9 * THIN);
        case Shape::CACTUS: return narrow(THIN, 0, 1);
        case Shape::STALK: return narrow(0.3, 0, 1);
        case Shape::SPIKE: return narrow(0.25, 0, 1);
        case Shape::BRANCH: return narrow(0.1875, 0, 1);
        case Shape::TORCH: {
            if (side < 0) return narrow(0.375, 0, 0.625);
            Box box = narrow(0.35, 0.1875, 0.8125);
            box.from[axis] = side & 1 ? 0.7 : 0;
            box.to[axis] = side & 1 ? 1 : 0.3;
            return box;
        }
        case Shape::VINE: case Shape::POD: {
            const bool pod = shape_of(block) == Shape::POD;
            Box box = pod ? narrow(5 * THIN, 4 * THIN, 13 * THIN) : narrow(0, 0, 1);
            const double deep = pod ? 6 * THIN : THIN;
            box.from[axis] = side & 1 ? 1 - deep : 0;
            box.to[axis] = side & 1 ? 1 : deep;
            return box;
        }
        case Shape::CHEST: {
            Box box = narrow(THIN, 0, 14 * THIN);
            if (const int half = other_half(block); half >= 0) (half & 1 ? box.to : box.from)[half < 2 ? 0 : 2] = half & 1;
            return box;
        }
        default: return narrow(0, 0, 1);
    }
}

// Shortens the way of a box from its place to where something solid stops it: up and down
// first, then along X and Z, the longer way first, as in Java Edition. What is not loaded
// counts as solid. "get(x, y, z)" gives the blocks.
template <class Get>
void slide(const Get &get, const Box &body, double (&way)[3]) {
    constexpr double HAIR = 1e-7;
    int low[3], high[3];
    for (int a = 0; a < 3; ++a) {
        low[a] = int(std::floor(body.from[a] + std::min(way[a], 0.0) - HAIR));
        high[a] = int(std::floor(body.to[a] + std::max(way[a], 0.0) + HAIR));
    }
    Box around[64];
    int count = 0;
    for (int z = low[2]; z <= high[2]; ++z) for (int x = low[0]; x <= high[0]; ++x) for (int y = low[1]; y <= high[1]; ++y) {
        const uint16_t block = get(x, y, z);
        if (!is_solid(block) || count == 64) continue;
        Box &box = around[count++] = box_of(block);
        const int at[3] = { x, y, z };
        for (int a = 0; a < 3; ++a) { box.from[a] += at[a]; box.to[a] += at[a]; }
    }
    double moved[3]{};
    const bool z_first = std::abs(way[2]) > std::abs(way[0]);
    for (const int a : { 1, z_first ? 2 : 0, z_first ? 0 : 2 }) {
        const int b = (a + 1) % 3, c = (a + 2) % 3;
        for (int n = 0; n < count && way[a] != 0; ++n) {
            const Box &box = around[n];
            if (body.to[b] + moved[b] <= box.from[b] + HAIR || body.from[b] + moved[b] >= box.to[b] - HAIR || body.to[c] + moved[c] <= box.from[c] + HAIR || body.from[c] + moved[c] >= box.to[c] - HAIR) continue;
            if (way[a] > 0 && body.to[a] <= box.from[a] + HAIR) way[a] = std::max(0.0, std::min(way[a], box.from[a] - body.to[a]));
            if (way[a] < 0 && body.from[a] >= box.to[a] - HAIR) way[a] = std::min(0.0, std::max(way[a], box.to[a] - body.from[a]));
        }
        moved[a] = way[a];
    }
}
} // namespace cairn
