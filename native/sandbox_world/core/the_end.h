#pragma once
#include "features.h"
#include "nether.h"
#include <array>

namespace cairn {
// The End: a large island of end stone around the middle with a ring of obsidian
// pillars on it, then nothing for hundreds of blocks, and from there on the wide
// and small islands of Java Edition 1.9, with chorus trees on the wide ones. Every
// column of end stone is one piece with a top and an underside, worked out from the
// seed and its X and Z alone.
constexpr int END_BOTTOM = 0, END_TOP = 128;
constexpr int END_LOWEST_TOP = 40, END_STONE_TOP = 88;      // No ground is lower, and no end stone higher.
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
// Far out, islands grow to their full size over the first stretch. None reaches farther in.
inline int end_fade(int x, int z) {
    constexpr int64_t full = 800;
    return int(std::max<int64_t>(0, full * full - int64_t(x) * x - int64_t(z) * z) * END_UNIT / full);
}
// The same distance for the wide islands, not counting their finest bays and capes.
inline int end_wide_inland(uint32_t seed, int x, int z) {
    return end_units(nether_turned(seed ^ 0xE4u, x + 71, z + 5, 310), 190) + end_units(noise2(seed ^ 0xE5u, x + 3, z + 57, 90), 40) - 48 * END_UNIT - end_fade(x, z);
}
inline int end_outer_inland(uint32_t seed, int x, int z) {
    const int64_t rough = noise2(seed ^ 0xE6u, x + 19, z + 23, 25);
    const int small = end_units(noise2(seed ^ 0xE7u, x + 41, z + 13, 60), 44) + end_units(rough, 6) - 24 * END_UNIT - end_fade(x, z);
    return std::max(end_wide_inland(seed, x, z) + end_units(rough, 12), small);
}

// The only place that chooses a biome. Those of 1.9 follow from how far inland a place is.
inline Biome end_biome(uint32_t seed, int x, int z) {
    if (int64_t(x) * x + int64_t(z) * z < 600 * 600) return THE_END_BIOME;
    const int inland = end_wide_inland(seed, x, z) / END_UNIT;
    return inland > 45 ? END_HIGHLANDS : inland > 14 ? END_MIDLANDS : inland > -12 ? END_BARRENS : SMALL_END_ISLANDS;
}

struct EndColumn { int bottom = 0, top = 0; }; // End stone from the bottom up to the block below the top.

// Smooth noise, known at every fourth block. The main island needs no "inland" here.
struct EndPoint { int inland = 0, ground = 0, belly = 0; };
constexpr int END_STEP = 4, END_LOOSE = 3; // The second is how far the finest noise moves a coast.
inline void end_heights(uint32_t seed, int x, int z, bool central, EndPoint &p) {
    constexpr int U = END_UNIT;
    // Gentle bumps, and far out a height of its own for every island. Its middle lies a little higher.
    p.ground = 62 * U + end_units(noise2(seed ^ 0xF2u, x + 23, z + 7, 62), 6) + end_units(noise2(seed ^ 0xF3u, x + 2, z + 31, 21), 2);
    if (!central) p.ground += end_units(nether_turned(seed ^ 0xF1u, x + 13, z + 43, 310), 13) + std::clamp((p.inland - 16 * U) / 7, 0, 5 * U);
    p.belly = int(noise2(seed ^ 0xF4u, x + 11, z + 61, 34));
}
// The column between four such points: two in a row, and the two behind them.
inline EndColumn end_column(uint32_t seed, int x, int z, bool central, const EndPoint *row, const EndPoint *behind) {
    constexpr int U = END_UNIT;
    const int u = x - floor_div(x, END_STEP) * END_STEP, v = z - floor_div(z, END_STEP) * END_STEP;
    const auto here = [&](int EndPoint::*part) {
        return ((row[0].*part * (END_STEP - u) + row[1].*part * u) * (END_STEP - v) + (behind[0].*part * (END_STEP - u) + behind[1].*part * u) * v) / (END_STEP * END_STEP);
    };
    int edge = central ? end_main_inland(seed, x, z) : here(&EndPoint::inland);
    // Uneven coasts. Stronger or finer noise would leave specks floating around them.
    if (!central && std::abs(edge) < END_LOOSE * U) edge += end_units(noise2(seed ^ 0xE8u, x + 9, z + 2, 14), END_LOOSE);
    if (edge <= 0) return {};
    // The belly hangs deeper further in, with ridges and spikes.
    const int deep = edge < 12 * U ? 2 * U + edge * 5 / 6 : edge < 30 * U ? 12 * U + (edge - 12 * U) * 2 / 3 : 24 * U + std::min((edge - 30 * U) / 2, 11 * U);
    const int64_t spikes = std::max<int64_t>(0, noise2(seed ^ 0xF6u, x + 5, z + 77, 9) - ONE / 5);
    const int64_t rough = ONE + (6 * here(&EndPoint::belly) + 5 * noise2(seed ^ 0xF5u, x + 47, z + 9, 14) + 6 * spikes) / 10;
    const int full = int(deep * rough >> 16), hang = std::min(full, 38 * U + std::max(0, full - 38 * U) / 3);
    const int level = here(&EndPoint::ground), shore = std::max(0, 9 * U - edge) * 4 / 9; // The ground sinks towards the edge.
    // Every column holds this block and the one below it. Next to each other they are
    // never more than one block apart, so neighbouring columns always touch.
    const int keel = level / U - 5;
    return { std::clamp((level - hang) / U, END_BOTTOM, keel - 1), std::max(keel + 1, (level - shore) / U) };
}
// One column far out by itself.
inline EndColumn end_outer_column(uint32_t seed, int x, int z) {
    EndPoint points[2][2];
    for (int k = 0; k < 2; ++k) for (int i = 0; i < 2; ++i) {
        const int px = (floor_div(x, END_STEP) + i) * END_STEP, pz = (floor_div(z, END_STEP) + k) * END_STEP;
        points[k][i].inland = end_outer_inland(seed, px, pz);
        end_heights(seed, px, pz, false, points[k][i]);
    }
    return end_column(seed, x, z, false, points[0], points[1]);
}

// The end stone of one 16 x 16 square of columns, always worked out as a whole.
class EndLand {
public:
    static constexpr int SIZE = 16, POINTS = SIZE / END_STEP + 1;
    bool empty = true;
    EndColumn columns[SIZE][SIZE]; // Z, then X.

    EndLand(uint32_t seed, int x0, int z0) {
        // The squared distances of the square's nearest and farthest columns from the middle.
        const auto least = [](int from) { return int64_t(from > 0 ? from : from + SIZE - 1 < 0 ? from + SIZE - 1 : 0); };
        const auto most_of = [](int from) { return int64_t(std::max(std::abs(from), std::abs(from + SIZE - 1))); };
        const bool central = least(x0) * least(x0) + least(z0) * least(z0) < END_EMPTY_FROM * END_EMPTY_FROM;
        if (!central && most_of(x0) * most_of(x0) + most_of(z0) * most_of(z0) < END_ISLANDS_FROM * END_ISLANDS_FROM) return;
        EndPoint points[POINTS][POINTS];
        if (!central) {
            int most = -END_LOOSE * END_UNIT;
            for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i)
                most = std::max(most, points[k][i].inland = end_outer_inland(seed, x0 + END_STEP * i, z0 + END_STEP * k));
            if (most == -END_LOOSE * END_UNIT) return;
        }
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) end_heights(seed, x0 + END_STEP * i, z0 + END_STEP * k, central, points[k][i]);
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
            EndColumn &c = columns[k][i];
            c = end_column(seed, x0 + i, z0 + k, central, &points[k / END_STEP][i / END_STEP], &points[k / END_STEP + 1][i / END_STEP]);
            empty = empty && c.top == 0;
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

// A chorus tree. Every stem ends in a flower or in arms to the sides, and from each arm
// the next stem goes up. In each cell of a grid on the highlands stands one at most.
class ChorusTree {
public:
    static constexpr int CELL = 8, REACH = 5, TALL = 22; // How far it reaches from its foot, and its most blocks in height.
    bool found = false;
    int x, z; // Its foot.

    ChorusTree(uint32_t seed, int cell_x, int cell_z) : dice{ hash_cell(seed ^ 0xFAu, cell_x, cell_z) } {
        const uint32_t roll = dice.bits();
        x = cell_x * CELL + int(roll & 7);
        z = cell_z * CELL + int(roll >> 3 & 7);
        if (roll >> 31 == 0 || end_biome(seed, x, z) != END_HIGHLANDS) return;
        // It keeps to the columns that are nearer to it than to the foot of any other, and
        // away from the border between them. So no two trees ever grow together.
        room.fill((1u << SIDE) - 1);
        for (int k = -2; k <= 2; ++k) for (int i = -2; i <= 2; ++i) {
            const uint32_t other = FeatureDice{ hash_cell(seed ^ 0xFAu, cell_x + i, cell_z + k) }.bits();
            if ((i == 0 && k == 0) || other >> 31 == 0) continue;
            const int dx = (cell_x + i) * CELL + int(other & 7) - x, dz = (cell_z + k) * CELL + int(other >> 3 & 7) - z;
            const int apart = std::max(std::abs(dx), std::abs(dz));
            if (apart > 2 * REACH + 1) continue;
            for (int c = -REACH; c <= REACH; ++c) for (int a = -REACH; a <= REACH; ++a)
                if (a * a + c * c + apart >= (a - dx) * (a - dx) + (c - dz) * (c - dz)) room[c + REACH] &= ~(1u << (a + REACH));
        }
        found = room[REACH] >> REACH & 1;
    }
    // Calls set(x, y, z, block) for each of its blocks, counted from its foot.
    template <class Set>
    void grow(Set set) {
        put(0, 0, 0, CHORUS_PLANT, set);
        stem(0, 0, 0, 0, set);
    }

private:
    static constexpr int SIDE = 2 * REACH + 1;
    FeatureDice dice;
    std::array<uint32_t, SIDE> room;                  // The columns it may use, one bit for each.
    std::array<std::array<uint32_t, SIDE>, SIDE> taken{}; // One bit for each height.

    // Whether a cell and those around it are free, except for the one it grows from.
    bool is_free(int i, int j, int k, int from_i, int from_k) const {
        if (std::max(std::abs(i), std::abs(k)) > REACH || !(room[k + REACH] >> (i + REACH) & 1)) return false;
        const auto has = [&](int a, int c) { return std::max(std::abs(a), std::abs(c)) <= REACH && taken[c + REACH][a + REACH] >> j & 1; };
        if (has(i, k)) return false;
        for (int way = 0; way < 4; ++way) {
            const int a = i + (way == 0) - (way == 1), c = k + (way == 2) - (way == 3);
            if ((a != from_i || c != from_k) && has(a, c)) return false;
        }
        return true;
    }
    template <class Set>
    void put(int i, int j, int k, Block block, Set &set) {
        taken[k + REACH][i + REACH] |= 1u << j;
        set(i, j, k, block);
    }
    // Goes up from a block that is already there.
    template <class Set>
    void stem(int i, int j, int k, int level, Set &set) {
        int high = dice.from(1, 4) + (level == 0);
        for (int n = 2; n <= high; ++n) if (!is_free(i, j + n, k, i, k)) high = n - 1;
        for (int n = 1; n < high; ++n) put(i, j + n, k, CHORUS_PLANT, set);
        const int top = j + high;
        taken[k + REACH][i + REACH] |= 1u << top;
        bool ends = true;
        for (int arms = level < 4 ? dice.from(0, 3) + (level == 0) : 0; arms > 0; --arms) {
            const int way = dice.from(0, 3), a = i + (way == 0) - (way == 1), c = k + (way == 2) - (way == 3);
            // An arm needs room for itself, for the flower above it, and none of the tree right below.
            if (!is_free(a, top, c, i, k) || !is_free(a, top + 1, c, a, c) || taken[c + REACH][a + REACH] >> (top - 1) & 1) continue;
            ends = false;
            put(a, top, c, CHORUS_PLANT, set);
            stem(a, top, c, level + 1, set);
        }
        set(i, top, k, ends ? CHORUS_FLOWER : CHORUS_PLANT);
    }
};

// Calls set(x, y, z, block) for everything but air in a box, relative to its corner. "may_grow(x, y, z)" says
// whether there is space for a tree whose foot is there.
template <class Set, class May>
void build_end_box(uint32_t seed, int x, int y, int z, int size_x, int size_y, int size_z, Set set, May may_grow) {
    constexpr int S = EndLand::SIZE;
    if (y >= END_TOP || y + size_y <= END_BOTTOM) return;
    const auto pillars = end_pillars(seed);
    for (int cz = floor_div(z, S) * S; cz < z + size_z; cz += S) for (int cx = floor_div(x, S) * S; cx < x + size_x; cx += S) {
        const bool by_pillars = std::max(std::abs(2 * cx + S), std::abs(2 * cz + S)) <= 2 * END_PILLARS_REACH + S;
        const int first_x = std::max(x, cx), first_z = std::max(z, cz), end_x = std::min(x + size_x, cx + S), end_z = std::min(z + size_z, cz + S);
        // The trees that reach into this part of the box, and the ground they stand on.
        std::vector<std::pair<ChorusTree, int>> trees;
        constexpr int C = ChorusTree::CELL, R = ChorusTree::REACH;
        for (int k = floor_div(first_z - R, C); k * C < end_z + R && y + size_y > END_LOWEST_TOP; ++k) for (int i = floor_div(first_x - R, C); i * C < end_x + R; ++i) {
            const ChorusTree tree(seed, i, k);
            if (!tree.found || tree.x + R < first_x || tree.z + R < first_z || tree.x - R >= end_x || tree.z - R >= end_z) continue;
            const int ground = end_outer_column(seed, tree.x, tree.z).top;
            if (y < ground + ChorusTree::TALL && y + size_y > ground && may_grow(tree.x, ground, tree.z)) trees.push_back({ tree, ground });
        }
        if (y >= END_STONE_TOP && !by_pillars && trees.empty()) continue;
        const EndLand land(seed, cx, cz);
        if (land.empty) continue;
        for (auto &[tree, ground] : trees) {
            const int foot_x = tree.x, foot_y = ground, foot_z = tree.z;
            tree.grow([&](int a, int b, int c, uint16_t block) {
                a += foot_x; b += foot_y; c += foot_z;
                if (a < first_x || c < first_z || a >= end_x || c >= end_z || b < y || b >= y + size_y || b >= END_TOP) return;
                if (b >= land.columns[c - cz][a - cx].top) set(a - x, b - y, c - z, block); // Not inside a hill.
            });
        }
        for (int k = first_z; k < end_z; ++k) for (int i = first_x; i < end_x; ++i) {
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

template <class Set>
void build_end_box(uint32_t seed, int x, int y, int z, int size_x, int size_y, int size_z, Set set) {
    build_end_box(seed, x, y, z, size_x, size_y, size_z, set, [](int, int, int) { return true; });
}

// The first free block above ground that is level for `side` blocks each way, with
// nothing overhead. Zero if it is not.
inline int end_level_ground(uint32_t seed, int x, int z, int side) {
    int top[5][5]{};
    build_end_box(seed, x - side / 2, END_LOWEST_TOP, z - side / 2, side, END_TOP - END_LOWEST_TOP, side, [&](int i, int j, int k, uint16_t) {
        top[k][i] = std::max(top[k][i], END_LOWEST_TOP + j + 1);
    });
    for (int k = 0; k < side; ++k) for (int i = 0; i < side; ++i) if (top[k][i] != top[0][0]) return 0;
    return top[0][0];
}

// A place on the main island, 60 to 80 blocks from the middle, out of reach of the
// coast and the pillars.
inline Place end_spawn(uint32_t seed) {
    for (int n = 0; n < 4000; ++n) {
        const uint32_t roll = hash_cell(seed ^ 0xF9u, n, 0);
        const int x = int((roll & 0xFFFF) % 161) - 80, z = int((roll >> 16) % 161) - 80, away = x * x + z * z;
        if (away < 62 * 62 || away > 78 * 78 || end_main_inland(seed, x, z) < 14 * END_UNIT) continue;
        if (const int y = end_level_ground(seed, x, z, 5)) return { x, y, z, true };
    }
    return {};
}
// Where to arrive in the nearest patch of a biome, a little away from its border.
// "is_free(x, z)" says whether nothing is built there.
template <class Is>
Place find_end_biome(uint32_t seed, Biome wanted, int near_x, int near_z, Is is_free) {
    if (wanted == THE_END_BIOME) return end_spawn(seed);
    constexpr int step = 16, edge = 8192 - 32;
    const int inside = wanted == END_BARRENS ? 3 : 10;
    for (int ring = 0; ring <= 2 * edge / step; ++ring) for (int row = -ring; row <= ring; ++row)
        for (int along = -ring; along <= ring; along += std::abs(row) == ring ? 1 : 2 * ring) {
            const int x = near_x + step * along, z = near_z + step * row;
            if (std::max(std::abs(x), std::abs(z)) > edge) continue;
            const auto is_there = [&](int i, int k) { return end_biome(seed, x + i, z + k) == wanted; };
            if (!is_there(0, 0) || !is_there(inside, 0) || !is_there(-inside, 0) || !is_there(0, inside) || !is_there(0, -inside) || !is_free(x, z)) continue;
            if (const int y = end_level_ground(seed, x, z, 3)) return { x, y, z, true };
        }
    return {};
}
inline Place find_end_biome(uint32_t seed, Biome wanted, int near_x, int near_z) { return find_end_biome(seed, wanted, near_x, near_z, [](int, int) { return true; }); }
} // namespace cairn
