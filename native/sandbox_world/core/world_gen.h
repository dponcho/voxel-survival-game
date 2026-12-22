#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace cairn {
// World generator, version 2. The same seed must build the same blocks on every
// machine, so everything here is integer arithmetic. Existing worlds depend on
// these constants: a change to any of them needs a new version number.
constexpr int GENERATOR_VERSION = 2;

enum Block : uint16_t { AIR = 0, STONE = 1, TURF = 2, SOIL = 3, WOOD = 4, LEAVES = 5, BLOCK_COUNT = 6 };

constexpr int WORLD_BOTTOM = -64;
constexpr int WORLD_TOP = 192;
constexpr int WORLD_RADIUS = 8192; // X and Z run from -8192 to 8191.
constexpr int SURFACE_BOTTOM = 42; // No untouched ground is lower.

inline int floor_div(int n, int d) { return n / d - (n % d < 0); }

inline uint32_t hash_cell(uint32_t seed, int x, int z) {
    uint32_t h = seed ^ (uint32_t(x) * 0x9E3779B1u) ^ (uint32_t(z) * 0x85EBCA77u);
    h ^= h >> 15; h *= 0x2C1B3C6Du;
    h ^= h >> 12; h *= 0x297A2D39u;
    return h ^ (h >> 15);
}

// Smooth value noise from 0 to 65535. One block along X or Z changes it by at
// most 1.5 / period of the full range.
inline int64_t smooth_noise(uint32_t seed, int x, int z, int period) {
    const int cx = floor_div(x, period), cz = floor_div(z, period);
    const auto fade = [period](int64_t t) {
        return (65536 * (3 * t * t * period - 2 * t * t * t)) / (int64_t(period) * period * period);
    };
    const auto corner = [&](int i, int j) { return int64_t(hash_cell(seed, cx + i, cz + j) >> 16); };
    const int64_t wx = fade(x - cx * period), wz = fade(z - cz * period);
    const int64_t near_row = (corner(0, 0) * (65536 - wx) + corner(1, 0) * wx) / 65536;
    const int64_t far_row = (corner(0, 1) * (65536 - wx) + corner(1, 1) * wx) / 65536;
    return (near_row * (65536 - wz) + far_row * wz) / 65536;
}
// The same noise on a grid turned by a 3-4-5 triangle, so that layers do not all
// line up with the axes. One block changes it by at most 2.1 / period.
inline int64_t turned_noise(uint32_t seed, int x, int z, int period) {
    return smooth_noise(seed, 4 * x + 3 * z, 4 * z - 3 * x, 5 * period);
}

constexpr int CAVE_LAYERS = 3;
// Everything the generator knows about one X/Z column.
struct Column {
    int height = 0;         // First air block above the untouched ground.
    int soil = 0;           // Soil thickness, including turf. Zero is bare stone.
    int cave_floor[CAVE_LAYERS]{};
    int cave_top[CAVE_LAYERS]{};  // Equal to the floor where there is no cave.
    int ground = 0;         // Where the player stands: below height in a cave mouth.
};

// The first air block above the untouched ground. Each layer climbs at most its
// amplitude times the slope above: 40 * 1.5 / 128 + 14 * 2.1 / 64 + 1.5 / 24 = 0.99.
// Below one, neighbouring columns never differ by more than one block, so every
// hillside can be walked. The offsets keep the layers' flat spots apart; they
// would otherwise meet at the centre.
inline int surface_height(uint32_t seed, int x, int z) {
    return SURFACE_BOTTOM + int((40 * smooth_noise(seed ^ 0x51u, x + 71, z + 37, 128) +
            14 * turned_noise(seed ^ 0x52u, x + 23, z + 9, 64) + smooth_noise(seed ^ 0x53u, x + 5, z + 11, 24)) / 65536);
}
inline Column world_column(uint32_t seed, int x, int z) {
    Column c;
    c.height = surface_height(seed, x, z);
    const bool bare = 3 * turned_noise(seed ^ 0x54u, x + 17, z + 31, 44) + smooth_noise(seed ^ 0x56u, x + 3, z + 7, 13) > 200000;
    c.soil = bare ? 0 : 3 + int(2 * smooth_noise(seed ^ 0x55u, x + 9, z + 2, 16) / 65536);
    c.ground = c.height;
    // Three stacked cave networks. A tunnel follows a contour line of smooth
    // noise, and its floor obeys the same one-block rule as the surface.
    constexpr int base[CAVE_LAYERS] = { 30, -4, -52 };
    for (int i = 0; i < CAVE_LAYERS; ++i) {
        const uint32_t s = seed ^ (0x100u * uint32_t(i + 1));
        c.cave_floor[i] = base[i] + int((44 * smooth_noise(s ^ 1u, x + 29, z + 53, 96) + 6 * smooth_noise(s ^ 2u, x + 13, z + 5, 32)) / 65536);
        c.cave_top[i] = c.cave_floor[i];
        const int64_t line = (3 * smooth_noise(s ^ 3u, x + 31, z + 19, 72) + smooth_noise(s ^ 4u, x + 11, z + 15, 28)) / 4;
        const int64_t away = line > 32768 ? line - 32768 : 32768 - line;
        constexpr int64_t half_width = 1900;
        if (away >= half_width || c.cave_floor[i] >= c.ground) continue;
        c.cave_top[i] = c.cave_floor[i] + 3 + int((half_width - away) * 4 / half_width);
        // A roof thinner than two blocks is left open, which makes a cave mouth.
        if (c.cave_top[i] > c.ground - 2) c.ground = c.cave_floor[i];
    }
    return c;
}

inline uint16_t column_block(const Column &c, int y) {
    if (y < WORLD_BOTTOM || y >= WORLD_TOP || y >= c.ground) return AIR;
    for (int i = 0; i < CAVE_LAYERS; ++i) if (y >= c.cave_floor[i] && y < c.cave_top[i]) return AIR;
    if (y >= c.height - c.soil) return y == c.height - 1 ? TURF : SOIL;
    return STONE;
}

// The ground has room for one tree in every six-block cell. Trunks stand in the
// first four blocks of a cell each way, so there are always two free blocks
// between them, and every second row is shifted to hide the grid.
constexpr int TREE_CELL = 6;
constexpr int TREE_REACH = 2; // How far leaves reach from the trunk, along X and Z.
constexpr int TREES_BOTTOM = SURFACE_BOTTOM, TREES_TOP = 112; // No tree has a block outside.
struct Tree {
    int x = 0, z = 0;  // The trunk's column.
    int base = 0;      // The lowest log.
    int clear = 0;     // Logs below the leaves. Zero if nothing grows in this cell.
    int wide = 0;      // Wide layers of leaves, under a narrow one and a cap.
    uint32_t trim = 0; // Which corners of the leaves are missing.
};
inline int tree_row_shift(int row) { return row % 2 != 0 ? TREE_CELL / 2 : 0; }
inline Tree world_tree(uint32_t seed, int cell, int row) {
    const uint32_t roll = hash_cell(seed ^ 0x61u, cell, row);
    Tree t;
    t.x = cell * TREE_CELL + tree_row_shift(row) + int(roll & 3);
    t.z = row * TREE_CELL + int(roll >> 2 & 3);
    // Woods with glades between them, and here and there a tree standing alone.
    const int64_t woods = 4 * (smooth_noise(seed ^ 0x62u, t.x, t.z + 246, 72) - 27000);
    if (int64_t(roll >> 16) >= std::clamp<int64_t>(woods, 1500, 54000)) return t;
    const Column c = world_column(seed, t.x, t.z);
    if (c.soil == 0 || c.ground != c.height) return t;
    // On a slope the trunk is longer, so that the uphill side can be walked too.
    int rise = 0;
    for (const int d : { -TREE_REACH, TREE_REACH })
        rise = std::max({ rise, surface_height(seed, t.x + d, t.z) - c.height, surface_height(seed, t.x, t.z + d) - c.height });
    t.base = c.height;
    t.clear = 3 + rise + int(roll >> 4 & 1);
    t.wide = 2 + int(roll >> 5 & 1);
    t.trim = roll >> 6;
    return t;
}
inline uint16_t tree_block(const Tree &t, int x, int y, int z) {
    const int dx = std::abs(x - t.x), dz = std::abs(z - t.z), layer = y - t.base - t.clear;
    if (t.clear == 0 || y < t.base || layer > t.wide + 1) return AIR;
    if (dx == 0 && dz == 0 && layer <= t.wide) return WOOD;
    if (layer < 0) return AIR;
    if (layer > t.wide) return dx + dz <= 1 ? LEAVES : AIR;
    const int reach = layer < t.wide ? TREE_REACH : 1;
    if (dx > reach || dz > reach) return AIR;
    const int corner = 4 * std::min(layer, 1) + 2 * (x > t.x) + (z > t.z);
    return dx == reach && dz == reach && (t.trim >> corner & 1) ? AIR : LEAVES;
}
// Calls visit(tree) for every tree with a block in this rectangle of columns.
template <class Visit>
void trees_near(uint32_t seed, int x, int z, int size_x, int size_z, Visit visit) {
    for (int row = floor_div(z - TREE_REACH, TREE_CELL); row * TREE_CELL < z + size_z + TREE_REACH; ++row) {
        const int shift = tree_row_shift(row);
        for (int cell = floor_div(x - TREE_REACH - shift, TREE_CELL); cell * TREE_CELL + shift < x + size_x + TREE_REACH; ++cell) {
            const Tree t = world_tree(seed, cell, row);
            if (t.clear > 0 && t.x >= x - TREE_REACH && t.x < x + size_x + TREE_REACH &&
                    t.z >= z - TREE_REACH && t.z < z + size_z + TREE_REACH) visit(t);
        }
    }
}

// Calls set(x, y, z, block) for everything but air in a box, relative to its
// corner. Any split of the world into boxes gives the same blocks: trees are
// worked out from the seed alone, and where two of them meet, wood wins.
template <class Set>
void build_box(uint32_t seed, int x, int y, int z, int size_x, int size_y, int size_z, Set set) {
    std::vector<int> ground(size_t(size_x) * size_z);
    for (int j = 0; j < size_z; ++j) for (int i = 0; i < size_x; ++i) {
        const Column c = world_column(seed, x + i, z + j);
        ground[size_t(j) * size_x + i] = c.ground;
        for (int k = 0; k < size_y; ++k)
            if (const uint16_t block = column_block(c, y + k)) set(i, k, j, block);
    }
    if (y >= TREES_TOP || y + size_y <= TREES_BOTTOM) return;
    std::vector<Tree> trees;
    trees_near(seed, x, z, size_x, size_z, [&](const Tree &t) { trees.push_back(t); });
    for (const uint16_t part : { LEAVES, WOOD }) for (const Tree &t : trees) {
        const int reach = part == WOOD ? 0 : TREE_REACH, top = t.base + t.clear + t.wide + 2;
        for (int wz = std::max(z, t.z - reach); wz <= std::min(z + size_z - 1, t.z + reach); ++wz)
            for (int wx = std::max(x, t.x - reach); wx <= std::min(x + size_x - 1, t.x + reach); ++wx)
                for (int wy = std::max({ y, t.base, ground[size_t(wz - z) * size_x + wx - x] }); wy < std::min(y + size_y, top); ++wy)
                    if (tree_block(t, wx, wy, wz) == part) set(wx - x, wy - y, wz - z, part);
    }
}
inline uint16_t world_block(uint32_t seed, int x, int y, int z) {
    uint16_t result = AIR;
    build_box(seed, x, y, z, 1, 1, 1, [&](int, int, int, uint16_t block) { result = block; });
    return result;
}

// The nearest level, grassy five-block square to the world's centre, under open sky.
struct Spawn { int x = 0, y = 0, z = 0; bool found = false; };
inline Spawn world_spawn(uint32_t seed) {
    for (int ring = 0; ring <= 256; ++ring) for (int z = -ring; z <= ring; ++z)
            for (int x = -ring; x <= ring; x += (z == -ring || z == ring || ring == 0) ? 1 : 2 * ring) {
        const Column here = world_column(seed, x, z);
        bool level = true;
        for (int j = -2; j <= 2 && level; ++j) for (int i = -2; i <= 2 && level; ++i) {
            const Column c = world_column(seed, x + i, z + j);
            level = c.soil > 0 && c.ground == c.height && c.height == here.height;
        }
        if (level) trees_near(seed, x - 2, z - 2, 5, 5, [&](const Tree &) { level = false; });
        if (level) return { x, here.height, z, true };
    }
    return {};
}

// A checksum over sample chunks from three seeds, both sides of zero and the far
// corners. Tests compare it on Linux and Windows against the value below.
inline uint64_t world_fingerprint() {
    uint64_t hash = 0xCBF29CE484222325u;
    static constexpr int corner[][2] = { { 0, 0 }, { -48, -16 }, { 4096, -4099 }, { WORLD_RADIUS - 32, -WORLD_RADIUS }, { -WORLD_RADIUS, WORLD_RADIUS - 32 } };
    std::vector<uint16_t> blocks;
    for (const uint32_t seed : { 1u, 20261221u, 0xFFFFFFFFu }) for (const auto &at : corner) {
        constexpr int side = 32, height = 128 - WORLD_BOTTOM;
        blocks.assign(size_t(side) * side * height, AIR);
        build_box(seed, at[0], WORLD_BOTTOM, at[1], side, height, side, [&](int x, int y, int z, uint16_t block) {
            blocks[size_t(z * side + x) * height + y] = block;
        });
        for (const uint16_t block : blocks) hash = (hash ^ block) * 0x100000001B3u;
    }
    return hash;
}
constexpr uint64_t REFERENCE_FINGERPRINT = 0x63e2cfd8fd622d20u;
} // namespace cairn
