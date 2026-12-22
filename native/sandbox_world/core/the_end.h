#pragma once
#include "nether.h"
#include <array>

namespace cairn {
// The End: a large island of end stone around the middle with a ring of obsidian
// pillars on it, then nothing for hundreds of blocks, and from there on the many
// smaller islands of Java Edition 1.9. Every column of blocks is one piece with a
// top and an underside, worked out from the seed and its X and Z alone.
constexpr int END_BOTTOM = 0, END_TOP = 128;
constexpr int END_STONE_TOP = 88;                           // No end stone is higher, only pillars.
constexpr int END_RADIUS = 100;                             // Of the main island, on average.
constexpr int END_EMPTY_FROM = 140, END_ISLANDS_FROM = 680; // Distances from the middle.

constexpr int END_UNIT = 4096; // Lengths are counted in 4096ths of a block.
constexpr int end_units(int64_t noise, int blocks) { return int(noise * blocks >> 4); }
inline int64_t end_root(int64_t n) { // The square root of a number below 2^24, rounded down.
    int64_t root = 0;
    for (int64_t bit = 1 << 11; bit > 0; bit >>= 1) if ((root + bit) * (root + bit) <= n) root += bit;
    return root;
}

// About how many blocks it is to the nearest edge of the island here. Zero and
// below is empty.
inline int end_main_inland(uint32_t seed, int x, int z) {
    const int64_t away = int64_t(x) * x + int64_t(z) * z;
    const int inland = int((END_RADIUS * END_RADIUS - away) * END_UNIT / (2 * END_RADIUS));
    if (away < 60 * 60 || away >= END_EMPTY_FROM * END_EMPTY_FROM) return inland;
    // The coast bends with the direction from the middle only. A straight walk to the
    // middle never leaves the island that way, so no crumbs come loose from it.
    const int64_t sixteenths = end_root(away * 256);
    // The same direction 100 blocks out, in eighths of a block.
    const int a = int(x * 12800 / sixteenths), b = int(z * 12800 / sixteenths);
    const int coast = end_units(noise2(seed ^ 0xE1u, a + 57, b + 23, 512), 15) + end_units(noise2(seed ^ 0xE2u, a + 248, b + 136, 184), 8) +
            end_units(noise2(seed ^ 0xE3u, a + 40, b + 88, 72), 3);
    return inland + int(coast * std::min<int64_t>(away - 60 * 60, 1600) / 1600);
}
inline int end_outer_inland(uint32_t seed, int x, int z) {
    constexpr int64_t full = 760; // Islands grow to their full size over the first stretch.
    const int fade = int(std::max<int64_t>(0, full * full - int64_t(x) * x - int64_t(z) * z) * END_UNIT / (2 * full));
    const int64_t rough = noise2(seed ^ 0xE6u, x + 19, z + 23, 25);
    const int large = end_units(nether_turned(seed ^ 0xE4u, x + 71, z + 5, 150), 105) + end_units(noise2(seed ^ 0xE5u, x + 3, z + 57, 60), 30) +
            end_units(rough, 12) - 44 * END_UNIT;
    const int little = end_units(noise2(seed ^ 0xE7u, x + 41, z + 13, 60), 44) + end_units(rough, 6) - 21 * END_UNIT;
    return std::max(large, little) - fade;
}

struct EndColumn { int bottom = 0, top = 0; }; // End stone from the bottom up to the block below the top.

// The end stone of one 16 x 16 square of columns, always worked out as a whole.
// Smooth noise is known at every fourth block and interpolated between.
class EndLand {
public:
    static constexpr int SIZE = 16, STEP = 4, POINTS = SIZE / STEP + 1;
    bool empty = true;
    EndColumn columns[SIZE][SIZE]; // Z, then X.

    EndLand(uint32_t seed, int x0, int z0) {
        // The squared distances of the square's nearest and farthest columns from the middle.
        const auto least = [](int from) { return int64_t(from > 0 ? from : from + SIZE - 1 < 0 ? from + SIZE - 1 : 0); };
        const auto most_of = [](int from) { return int64_t(std::max(std::abs(from), std::abs(from + SIZE - 1))); };
        const bool central = least(x0) * least(x0) + least(z0) * least(z0) < END_EMPTY_FROM * END_EMPTY_FROM;
        if (!central && most_of(x0) * most_of(x0) + most_of(z0) * most_of(z0) < END_ISLANDS_FROM * END_ISLANDS_FROM) return;
        constexpr int U = END_UNIT, loose = 3; // How far the finest noise moves a coast.
        int inland[POINTS][POINTS]{}, ground[POINTS][POINTS], belly[POINTS][POINTS], most = -loose * U;
        if (!central) {
            for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) {
                inland[k][i] = end_outer_inland(seed, x0 + STEP * i, z0 + STEP * k);
                most = std::max(most, inland[k][i]);
            }
            if (most == -loose * U) return;
        }
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) {
            const int x = x0 + STEP * i, z = z0 + STEP * k;
            // Gentle bumps, and far out a height of its own for every island.
            ground[k][i] = 62 * U + end_units(noise2(seed ^ 0xF2u, x + 23, z + 7, 62), 6) + end_units(noise2(seed ^ 0xF3u, x + 2, z + 31, 21), 2) +
                    (central ? 0 : end_units(nether_turned(seed ^ 0xF1u, x + 13, z + 43, 310), 13));
            belly[k][i] = int(noise2(seed ^ 0xF4u, x + 11, z + 61, 34));
        }
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
            const int x = x0 + i, z = z0 + k, u = i % STEP, v = k % STEP;
            const auto here = [&](const int (&grid)[POINTS][POINTS]) {
                const int *a = &grid[k / STEP][i / STEP], *b = &grid[k / STEP + 1][i / STEP];
                return ((a[0] * (STEP - u) + a[1] * u) * (STEP - v) + (b[0] * (STEP - u) + b[1] * u) * v) / (STEP * STEP);
            };
            int edge = central ? end_main_inland(seed, x, z) : here(inland);
            // Uneven coasts. Stronger or finer noise would leave specks floating around them.
            if (!central && std::abs(edge) < loose * U) edge += end_units(noise2(seed ^ 0xE8u, x + 9, z + 2, 14), loose);
            if (edge <= 0) continue;
            // The belly hangs deeper further in, with ridges and spikes.
            const int deep = edge < 12 * U ? 2 * U + edge * 5 / 6 : edge < 30 * U ? 12 * U + (edge - 12 * U) * 2 / 3 :
                    24 * U + std::min((edge - 30 * U) / 2, 11 * U);
            const int64_t spikes = std::max<int64_t>(0, noise2(seed ^ 0xF6u, x + 5, z + 77, 9) - ONE / 5);
            const int64_t rough = ONE + (6 * here(belly) + 5 * noise2(seed ^ 0xF5u, x + 47, z + 9, 14) + 6 * spikes) / 10;
            const int full = int(deep * rough >> 16), hang = std::min(full, 38 * U + std::max(0, full - 38 * U) / 3);
            const int level = here(ground), shore = std::max(0, 9 * U - edge) * 4 / 9; // The ground sinks towards the edge.
            // Every column holds this block and the one below it. Next to each other they are
            // never more than one block apart, so neighbouring columns always touch.
            const int keel = level / U - 5;
            columns[k][i] = { std::clamp((level - hang) / U, END_BOTTOM, keel - 1), std::max(keel + 1, (level - shore) / U) };
            empty = false;
        }
    }
};

// Ten pillars in a rough ring, from low and thin to tall and thick, dealt out
// differently in every world.
constexpr int END_PILLARS = 10, END_PILLARS_REACH = 52; // The farthest any of their blocks is from the middle along X or Z.
struct EndPillar { int x, z, radius, top; };
inline std::array<EndPillar, END_PILLARS> end_pillars(uint32_t seed) {
    static constexpr int ring[END_PILLARS][2] = { { 40, 0 }, { 32, 24 }, { 12, 38 }, { -12, 38 }, { -32, 24 },
        { -40, 0 }, { -32, -24 }, { -12, -38 }, { 12, -38 }, { 32, -24 } };
    std::array<EndPillar, END_PILLARS> pillars{};
    int order[END_PILLARS]{};
    for (int n = 0; n < END_PILLARS; ++n) {
        const uint32_t roll = hash_cell(seed ^ 0xF7u, n, 0);
        const int other = int((roll >> 16) % uint32_t(n + 1));
        order[n] = order[other];
        order[other] = n;
        pillars[n].x = ring[n][0] + int(roll % 9) - 4;
        pillars[n].z = ring[n][1] + int(roll / 9 % 9) - 4;
    }
    for (int n = 0; n < END_PILLARS; ++n) {
        pillars[n].radius = 2 + order[n] / 4;
        pillars[n].top = 76 + 3 * order[n];
    }
    return pillars;
}

// Calls set(x, y, z, block) for everything but air in a box, relative to its corner.
template <class Set>
void build_end_box(uint32_t seed, int x, int y, int z, int size_x, int size_y, int size_z, Set set) {
    constexpr int S = EndLand::SIZE;
    if (y >= END_TOP || y + size_y <= END_BOTTOM) return;
    const auto pillars = end_pillars(seed);
    for (int cz = floor_div(z, S) * S; cz < z + size_z; cz += S) for (int cx = floor_div(x, S) * S; cx < x + size_x; cx += S) {
        const bool by_pillars = std::max(std::abs(2 * cx + S), std::abs(2 * cz + S)) <= 2 * END_PILLARS_REACH + S;
        if (y >= END_STONE_TOP && !by_pillars) continue;
        const EndLand land(seed, cx, cz);
        if (land.empty) continue;
        for (int k = std::max(z, cz); k < std::min(z + size_z, cz + S); ++k) for (int i = std::max(x, cx); i < std::min(x + size_x, cx + S); ++i) {
            const EndColumn &c = land.columns[k - cz][i - cx];
            for (int j = std::max(y, c.bottom); j < std::min(y + size_y, c.top); ++j) set(i - x, j - y, k - z, uint16_t(END_STONE));
            if (by_pillars) for (const EndPillar &p : pillars) {
                const int dx = i - p.x, dz = k - p.z;
                if (dx * dx + dz * dz > p.radius * (p.radius + 1)) continue;
                for (int j = std::max(y, c.top); j < std::min(y + size_y, p.top); ++j) set(i - x, j - y, k - z, uint16_t(OBSIDIAN));
            }
        }
    }
}

// Level ground on the main island, 60 to 80 blocks from the middle, out of reach of
// the coast and the pillars.
inline Place end_spawn(uint32_t seed) {
    constexpr int side = 5, low = 40;
    for (int n = 0; n < 4000; ++n) {
        const uint32_t roll = hash_cell(seed ^ 0xF9u, n, 0);
        const int x = int((roll & 0xFFFF) % 161) - 80, z = int((roll >> 16) % 161) - 80, away = x * x + z * z;
        if (away < 62 * 62 || away > 78 * 78 || end_main_inland(seed, x, z) < 14 * END_UNIT) continue;
        int top[side][side]{};
        build_end_box(seed, x - side / 2, low, z - side / 2, side, END_TOP - low, side, [&](int i, int j, int k, uint16_t) {
            top[k][i] = std::max(top[k][i], low + j + 1);
        });
        bool level = true;
        for (const auto &row : top) for (const int here : row) level = level && here == top[0][0];
        if (level) return { x, top[0][0], z, true };
    }
    return {};
}
// The only place that chooses a biome.
inline Biome end_biome(uint32_t seed, int x, int z) {
    (void)seed; (void)x; (void)z;
    return THE_END_BIOME;
}
// Where to arrive in the nearest patch of a biome.
inline Place find_end_biome(uint32_t seed, Biome wanted, int near_x, int near_z) {
    (void)near_x; (void)near_z;
    return wanted == THE_END_BIOME ? end_spawn(seed) : Place();
}
} // namespace cairn
