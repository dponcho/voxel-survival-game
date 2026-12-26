#pragma once
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <vector>

namespace cairn {
// Veins of ore and lumps of other rock, with the numbers of Java Edition 1.19. In every
// square of 16 x 16 columns there are so many of each kind, each around a point at a
// height by chance. Where two meet, the one farther down in the list wins.
struct Lode {
    enum Spread : uint8_t { EVEN, PEAK };  // Equally likely at all its heights, or likeliest halfway between them.
    enum Home : uint8_t { ANYWHERE, MOUNTAINS, BADLANDS, LUSH, DRIPPING, ELSEWHERE, VALLEY, DELTAS, NO_DELTAS };
    enum Shape : uint8_t { VEIN, CRUMBS }; // Crumbs are single blocks near each other.
    Block in_stone, in_slate; // What it turns stone and deepslate into.
    int16_t lowest, highest;  // Where its middle can be. Some of these heights lie outside of the world.
    Spread spread;
    uint8_t tries, one_in;    // So many in every square, or one in every so many squares.
    uint8_t size;
    uint8_t shy;              // Of 100 of its blocks that would touch the air, so many are not there.
    Home home;
    Shape shape;
};
inline constexpr Lode OVERWORLD_LODES[] = {
    { SOIL, SOIL, 0, 160, Lode::EVEN, 7, 1, 33, 0, Lode::ANYWHERE, Lode::VEIN },
    { GRAVEL, GRAVEL, -64, 319, Lode::EVEN, 14, 1, 33, 0, Lode::ANYWHERE, Lode::VEIN },
    { GRANITE, GRANITE, 64, 128, Lode::EVEN, 1, 6, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { GRANITE, GRANITE, 0, 60, Lode::EVEN, 2, 1, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { DIORITE, DIORITE, 64, 128, Lode::EVEN, 1, 6, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { DIORITE, DIORITE, 0, 60, Lode::EVEN, 2, 1, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { ANDESITE, ANDESITE, 64, 128, Lode::EVEN, 1, 6, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { ANDESITE, ANDESITE, 0, 60, Lode::EVEN, 2, 1, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { TUFF, TUFF, -64, 0, Lode::EVEN, 2, 1, 64, 0, Lode::ANYWHERE, Lode::VEIN },
    { COAL_ORE, DEEP_COAL_ORE, 136, 319, Lode::EVEN, 30, 1, 17, 0, Lode::ANYWHERE, Lode::VEIN },
    { COAL_ORE, DEEP_COAL_ORE, 0, 192, Lode::PEAK, 20, 1, 17, 50, Lode::ANYWHERE, Lode::VEIN },
    { IRON_ORE, DEEP_IRON_ORE, 80, 384, Lode::PEAK, 90, 1, 9, 0, Lode::ANYWHERE, Lode::VEIN },
    { IRON_ORE, DEEP_IRON_ORE, -24, 56, Lode::PEAK, 10, 1, 9, 0, Lode::ANYWHERE, Lode::VEIN },
    { IRON_ORE, DEEP_IRON_ORE, -64, 72, Lode::EVEN, 10, 1, 4, 0, Lode::ANYWHERE, Lode::VEIN },
    { GOLD_ORE, DEEP_GOLD_ORE, -64, 32, Lode::PEAK, 4, 1, 9, 50, Lode::ANYWHERE, Lode::VEIN },
    { GOLD_ORE, DEEP_GOLD_ORE, -64, -48, Lode::EVEN, 1, 2, 9, 50, Lode::ANYWHERE, Lode::VEIN },
    { REDSTONE_ORE, DEEP_REDSTONE_ORE, -64, 15, Lode::EVEN, 4, 1, 8, 0, Lode::ANYWHERE, Lode::VEIN },
    { REDSTONE_ORE, DEEP_REDSTONE_ORE, -96, -32, Lode::PEAK, 8, 1, 8, 0, Lode::ANYWHERE, Lode::VEIN },
    { DIAMOND_ORE, DEEP_DIAMOND_ORE, -144, 16, Lode::PEAK, 7, 1, 4, 50, Lode::ANYWHERE, Lode::VEIN },
    { DIAMOND_ORE, DEEP_DIAMOND_ORE, -144, 16, Lode::PEAK, 1, 9, 12, 70, Lode::ANYWHERE, Lode::VEIN },
    { DIAMOND_ORE, DEEP_DIAMOND_ORE, -144, 16, Lode::PEAK, 4, 1, 8, 100, Lode::ANYWHERE, Lode::VEIN },
    { LAPIS_ORE, DEEP_LAPIS_ORE, -32, 32, Lode::PEAK, 2, 1, 7, 0, Lode::ANYWHERE, Lode::VEIN },
    { LAPIS_ORE, DEEP_LAPIS_ORE, -64, 64, Lode::EVEN, 4, 1, 7, 100, Lode::ANYWHERE, Lode::VEIN },
    { COPPER_ORE, DEEP_COPPER_ORE, -16, 112, Lode::PEAK, 16, 1, 10, 0, Lode::ELSEWHERE, Lode::VEIN },
    { COPPER_ORE, DEEP_COPPER_ORE, -16, 112, Lode::PEAK, 16, 1, 20, 0, Lode::DRIPPING, Lode::VEIN },
    { CLAY, CLAY, -64, 256, Lode::EVEN, 46, 1, 33, 0, Lode::LUSH, Lode::VEIN },
    { GOLD_ORE, DEEP_GOLD_ORE, 32, 256, Lode::EVEN, 50, 1, 9, 0, Lode::BADLANDS, Lode::VEIN },
    { EMERALD_ORE, DEEP_EMERALD_ORE, -16, 480, Lode::PEAK, 100, 1, 3, 0, Lode::MOUNTAINS, Lode::VEIN },
};
// In the Nether they lie in nether rock only, except for the debris.
inline constexpr Lode NETHER_LODES[] = {
    { MAGMA, MAGMA, 27, 36, Lode::EVEN, 4, 1, 33, 0, Lode::ANYWHERE, Lode::VEIN },
    { SOUL_SAND, SOUL_SAND, 0, 31, Lode::EVEN, 12, 1, 12, 0, Lode::VALLEY, Lode::VEIN },
    { GRAVEL, GRAVEL, 5, 41, Lode::EVEN, 2, 1, 33, 0, Lode::NO_DELTAS, Lode::VEIN },
    { BLACKSTONE, BLACKSTONE, 5, 31, Lode::EVEN, 2, 1, 33, 0, Lode::NO_DELTAS, Lode::VEIN },
    { NETHER_GOLD_ORE, NETHER_GOLD_ORE, 10, 117, Lode::EVEN, 10, 1, 10, 0, Lode::NO_DELTAS, Lode::VEIN },
    { NETHER_GOLD_ORE, NETHER_GOLD_ORE, 10, 117, Lode::EVEN, 20, 1, 10, 0, Lode::DELTAS, Lode::VEIN },
    { QUARTZ_ORE, QUARTZ_ORE, 10, 117, Lode::EVEN, 16, 1, 14, 0, Lode::NO_DELTAS, Lode::VEIN },
    { QUARTZ_ORE, QUARTZ_ORE, 10, 117, Lode::EVEN, 32, 1, 14, 0, Lode::DELTAS, Lode::VEIN },
    { ANCIENT_DEBRIS, ANCIENT_DEBRIS, 8, 24, Lode::PEAK, 1, 1, 3, 100, Lode::ANYWHERE, Lode::CRUMBS },
    { ANCIENT_DEBRIS, ANCIENT_DEBRIS, 8, 119, Lode::EVEN, 1, 1, 2, 100, Lode::ANYWHERE, Lode::CRUMBS },
};

// ---- The shape of a vein --------------------------------------------------

// In which of 16 heights a vein fills a column of blocks. The first bit stands for eight
// blocks below its middle.
struct VeinColumn {
    int8_t x, z; // From the middle.
    uint16_t cells;
};
constexpr int VEIN_BELOW = 8, VEIN_ABOVE = 7, VEIN_REACH = 13; // No vein reaches farther from its middle, down, up and sideways.

// The sine of half a turn, from 0 to ONE and back again.
constexpr int64_t half_wave(int64_t t) {
    const int64_t p = t * (ONE - t) >> 16;
    return 16 * p * ONE / (5 * ONE - 4 * p);
}
// The largest whole number whose square is less, for balls divided coarsely.
constexpr int COARSE = 4, FINE = 10, LARGEST_BALL = 73; // A block is divided into two to the power of these.
inline constexpr auto BELOW_ROOT = [] {
    std::array<uint8_t, LARGEST_BALL * LARGEST_BALL + 1> roots{};
    for (int n = 1, root = 0; n < int(roots.size()); ++n) {
        while ((root + 1) * (root + 1) < n) ++root;
        roots[size_t(n)] = uint8_t(root);
    }
    return roots;
}();

// How thick a vein of a size can be at every step along it, before chance makes it thinner.
struct Swell {
    explicit Swell(int size = 1) { for (int n = 0; n < size; ++n) at[n] = uint32_t((ONE + half_wave(n * ONE / size)) * size); }
    uint32_t at[64];
};
// A string of balls along a slanting line, thickest in the middle, all of a random size. For a
// vein of a few blocks a hair's breadth decides whether there is a block at all, for a lump of
// hundreds a sixteenth of a block is enough.
template <int PARTS>
inline void shape_balls(int size, const Swell &swell, uint32_t roll, std::vector<VeinColumn> &out) {
    constexpr int BLOCK_SIZE = 1 << PARTS, MOST_HIGH = 6; // No ball of a small vein is higher.
    struct Ball { int x, y, z, radius; } balls[64];
    const auto next = [&] { return roll = mix_bits(roll + 0x9E3779B9u); };
    const auto down = [](int at) { return at >> PARTS; };
    const auto up = [](int at) { return (at + BLOCK_SIZE - 1) >> PARTS; };
    const int64_t turn = next() >> 16;
    const int along_x = int(half_wave(turn)), along_z = int(turn < ONE / 2 ? half_wave(turn + ONE / 2) : -half_wave(turn - ONE / 2));
    const int first_y = (int((roll & 0xFF) * 3 >> 8) - 2) * BLOCK_SIZE, last_y = (int((roll >> 8 & 0xFF) * 3 >> 8) - 2) * BLOCK_SIZE;
    for (int n = 0; n < size; ++n)
        balls[n] = { along_x * (size - 2 * n) >> (19 - PARTS), first_y + (last_y - first_y) * n / size, along_z * (size - 2 * n) >> (19 - PARTS),
                     int((uint64_t(swell.at[n]) * (next() >> 16) + (1ull << (36 - PARTS))) >> (37 - PARTS)) + BLOCK_SIZE / 2 };
    // Most balls lie inside of a thicker one. From one to the next it is a quarter of a block
    // sideways. What is certain to be hidden from one side or the other is left out.
    const int step = BLOCK_SIZE / 4 + std::abs(last_y - first_y) / size + 1;
    int count = 0;
    for (int n = size - 1, thick = 0; n >= 0; --n) {
        thick -= step;
        if (balls[n].radius <= thick) balls[n].radius = -balls[n].radius;
        else thick = balls[n].radius;
    }
    for (int n = 0, thick = 0; n < size; ++n) {
        thick -= step;
        if (std::abs(balls[n].radius) <= thick) continue;
        thick = std::abs(balls[n].radius);
        if (balls[n].radius > 0) balls[count++] = balls[n];
    }
    int first_x = VEIN_REACH, end_x = -VEIN_REACH, first_z = VEIN_REACH, end_z = -VEIN_REACH; // What the balls span.
    for (int n = 0; n < count; ++n) {
        const Ball &b = balls[n];
        first_x = std::min(first_x, down(b.x - b.radius));
        first_z = std::min(first_z, down(b.z - b.radius));
        end_x = std::max(end_x, up(b.x + b.radius));
        end_z = std::max(end_z, up(b.z + b.radius));
    }
    const int deep = end_z - first_z;
    uint16_t cells[4 * VEIN_REACH * VEIN_REACH];
    std::fill_n(cells, (end_x - first_x) * deep, uint16_t(0));
    for (int n = 0; n < count; ++n) {
        const Ball &b = balls[n];
        const auto off = [](int block, int middle) { const int d = block * BLOCK_SIZE + BLOCK_SIZE / 2 - middle; return d * d; };
        const int from_z = down(b.z - b.radius), to_z = up(b.z + b.radius), from_y = down(b.y - b.radius), high = up(b.y + b.radius) - from_y;
        int off_y[MOST_HIGH];
        if constexpr (PARTS == FINE) for (int y = 0; y < high; ++y) off_y[y] = off(from_y + y, b.y);
        for (int x = down(b.x - b.radius); x < up(b.x + b.radius); ++x) {
            const int left_x = b.radius * b.radius - off(x, b.x);
            uint16_t *row = cells + (x - first_x) * deep - first_z;
            for (int z = from_z; z < to_z; ++z) {
                const int left = left_x - off(z, b.z);
                if (left <= 0) continue;
                if constexpr (PARTS == FINE) {
                    uint32_t filled = 0;
                    for (int y = 0; y < high; ++y) filled |= uint32_t(off_y[y] < left) << y;
                    row[z] |= uint16_t(filled << (from_y + VEIN_BELOW));
                } else {
                    const int half = BELOW_ROOT[size_t(left)], from = up(b.y - BLOCK_SIZE / 2 - half), to = down(b.y - BLOCK_SIZE / 2 + half);
                    if (to >= from) row[z] |= uint16_t(((2u << (to - from)) - 1) << (from + VEIN_BELOW));
                }
            }
        }
    }
    const uint16_t *cell = cells;
    for (int x = first_x; x < end_x; ++x) for (int z = first_z; z < end_z; ++z, ++cell) if (*cell != 0) out.push_back({ int8_t(x), int8_t(z), *cell });
}
inline void shape_vein(int size, const Swell &swell, uint32_t roll, std::vector<VeinColumn> &out) {
    if (size > 20) shape_balls<COARSE>(size, swell, roll, out);
    else shape_balls<FINE>(size, swell, roll, out);
}
// None to "size" single blocks, each a little farther from the first one than the last.
inline void shape_crumbs(int size, uint32_t roll, std::vector<VeinColumn> &out) {
    const int count = int((roll >> 16) * uint32_t(size + 1) >> 16);
    for (int n = 0; n < count; ++n) {
        const auto away = [&] {
            roll = mix_bits(roll + 0x9E3779B9u);
            return ((int(roll & 0xFFFF) - int(roll >> 16)) * n + 0x8000) >> 16;
        };
        const int x = away(), y = away(), z = away();
        out.push_back({ int8_t(x), int8_t(z), uint16_t(1u << (y + VEIN_BELOW)) });
    }
}

// ---- The veins of a square ------------------------------------------------

struct Vein {
    int16_t x, y, z; // Its middle.
    uint16_t count = 0; // Of its columns, once they are known.
    uint32_t roll, first = 0;
};
// The veins that have their middle in one square of 16 x 16 columns, in the order of the list
// and then from the bottom up.
struct SquareVeins {
    static constexpr int MOST_LODES = 32;
    int x = 1 << 30, z = 0; // Its first block.
    std::vector<Vein> all;
    std::vector<VeinColumn> columns; // Of those that have been needed so far.
    uint16_t first[MOST_LODES + 1];  // Where each lode begins in the list.

    const VeinColumn *columns_of(Vein &v, const Lode &lode, const Swell &swell) {
        if (v.count == 0) {
            v.first = uint32_t(columns.size());
            if (lode.shape == Lode::CRUMBS) shape_crumbs(lode.size, v.roll, columns);
            else shape_vein(lode.size, swell, v.roll, columns);
            v.count = uint16_t(columns.size() - v.first);
        }
        return columns.data() + v.first;
    }
    // The first vein of a lode at a height or above.
    int begin(int lode, int y) const {
        const auto from = all.begin() + first[lode];
        return int(std::partition_point(from, all.begin() + first[lode + 1], [&](const Vein &v) { return v.y < y; }) - all.begin());
    }
};

// Keeps the veins of the squares worked on lately. Not for use by two threads at once.
class VeinCache {
public:
    template <int N>
    VeinCache(uint32_t world_seed, const Lode (&list)[N], int side) : seed(world_seed), lodes(list), count(N), mask(std::max(side, 4) - 1), slots(size_t(mask + 1) * (mask + 1)) {
        static_assert(N <= SquareVeins::MOST_LODES);
        for (const Lode &lode : list) swells.push_back(Swell(lode.size));
    }

    // Lays all veins into a box that lies within one square. "column(x, z)" gives the cells of
    // a column so that they can be found by their height, "is_home(lode, x, y, z)" says whether a
    // lode occurs somewhere, and "put(cell, lode, touches_air)" changes a cell if it is rock. It
    // gets a function that tells whether the cell lies next to the open.
    template <class ColumnAt, class IsHome, class TouchesAir, class Put>
    void lay(int x0, int y0, int z0, int size_x, int size_y, int size_z, ColumnAt column, IsHome is_home, TouchesAir touches_air, Put put) {
        constexpr int SIZE = 16;
        const int square_x = floor_div(x0, SIZE), square_z = floor_div(z0, SIZE), y1 = y0 + size_y - 1;
        SquareVeins *around[9];
        for (int n = 0; n < 9; ++n) around[n] = &at(square_x + n % 3 - 1, square_z + n / 3 - 1, is_home);
        for (int number = 0; number < count; ++number) {
            const Lode &lode = lodes[number];
            if (lode.lowest - VEIN_BELOW > y1 || lode.highest + VEIN_ABOVE < y0) continue;
            const int reach = std::min(VEIN_REACH, lode.size / 8 + lode.size / 16 + 2);
            for (SquareVeins *veins : around) for (int n = veins->begin(number, y0 - VEIN_ABOVE); n < veins->first[number + 1]; ++n) {
                Vein &v = veins->all[size_t(n)];
                if (v.y - VEIN_BELOW > y1) break;
                if (v.x + reach < x0 || v.z + reach < z0 || v.x - reach >= x0 + size_x || v.z - reach >= z0 + size_z) continue;
                const VeinColumn *c = veins->columns_of(v, lode, swells[size_t(number)]);
                const int bottom = v.y - VEIN_BELOW, below = std::max(0, y0 - bottom), above = std::max(0, bottom + 15 - y1);
                const uint32_t inside = (0xFFFFu << below) & (0xFFFFu >> above); // The part of the 16 heights that lies in the box.
                for (int left = v.count; left > 0; --left, ++c) {
                    const int x = v.x + c->x, z = v.z + c->z;
                    uint32_t cells = c->cells & inside;
                    if (cells == 0 || uint32_t(x - x0) >= uint32_t(size_x) || uint32_t(z - z0) >= uint32_t(size_z)) continue;
                    uint16_t *at_bottom = column(x, z) + bottom;
                    for (; cells != 0; cells &= cells - 1) {
                        const int bit = __builtin_ctz(cells);
                        put(at_bottom[bit], lode, [&] { return lode.shy > 0 && int(hash_cell(v.roll, x, bottom + bit, z) % 100) < lode.shy && touches_air(x, bottom + bit, z); });
                    }
                }
            }
        }
    }

private:
    template <class IsHome>
    SquareVeins &at(int square_x, int square_z, IsHome is_home) {
        constexpr int SIZE = 16;
        auto &slot = slots[size_t(square_z & mask) * size_t(mask + 1) + size_t(square_x & mask)];
        if (!slot) slot = std::make_unique<SquareVeins>();
        SquareVeins &s = *slot;
        if (s.x == square_x * SIZE && s.z == square_z * SIZE) return s;
        s.x = square_x * SIZE;
        s.z = square_z * SIZE;
        s.all.clear();
        s.columns.clear();
        for (int number = 0; number < count; ++number) {
            const Lode &lode = lodes[number];
            s.first[number] = uint16_t(s.all.size());
            uint32_t roll = hash_cell(seed ^ 0x371u, square_x, number, square_z);
            if (lode.one_in > 1 && roll % lode.one_in != 0) continue;
            for (int n = 0; n < lode.tries; ++n) {
                const uint32_t place = mix_bits(roll + 0x85EBCA77u), height = roll = mix_bits(roll + 0x9E3779B9u);
                const int range = lode.highest - lode.lowest, half = lode.spread == Lode::PEAK ? range / 2 : 0;
                const int y = lode.lowest + int((height >> 16) * uint32_t(range - half + 1) >> 16) + int((height & 0xFFFF) * uint32_t(half + 1) >> 16);
                const int x = s.x + int(place & 15), z = s.z + int(place >> 4 & 15);
                if (lode.home == Lode::ANYWHERE || is_home(lode, x, y, z)) s.all.push_back({ int16_t(x), int16_t(y), int16_t(z), 0, mix_bits(place), 0 });
            }
            std::sort(s.all.begin() + s.first[number], s.all.end(), [](const Vein &a, const Vein &b) { return a.y != b.y ? a.y < b.y : a.roll < b.roll; });
        }
        s.first[count] = uint16_t(s.all.size());
        return s;
    }

    const uint32_t seed;
    const Lode *lodes;
    const int count, mask;
    std::vector<Swell> swells; // Of each lode.
    std::vector<std::unique_ptr<SquareVeins>> slots;
};

// ---- Great veins ----------------------------------------------------------

// Rarely a tangle of ore winds through the rock for a hundred blocks and more: copper in
// granite above zero, and iron in tuff below. Two fields that are near zero together make
// the strands, and a very wide one says where there are any and of which of the two.
class GreatVeins {
public:
    static constexpr int BOTTOM = -60, TOP = 50, COPPER_FROM = 0, IRON_TO = -8;
    // Calls put(x, y, z, block) for all their blocks in a box of the world.
    template <class Put>
    static void lay(uint32_t seed, int x0, int y0, int z0, int size_x, int size_y, int size_z, Put put) {
        const int from = std::max(y0, BOTTOM), to = std::min(y0 + size_y - 1, TOP);
        // Everything is worked out on a grid and blended, so that all boxes find the same.
        for (int cy = floor_div(from, CUBE); cy * CUBE <= to; ++cy) for (int cz = floor_div(z0, CUBE); cz * CUBE < z0 + size_z; ++cz) for (int cx = floor_div(x0, CUBE); cx * CUBE < x0 + size_x; ++cx) {
            const int ox = cx * CUBE, oy = cy * CUBE, oz = cz * CUBE;
            Corners rich;
            int64_t most = 0;
            for (int n = 0; n < 8; ++n) {
                rich.at[n] = field(seed ^ 0x381u, ox + (n & 1) * CUBE, oy + (n >> 1 & 1) * CUBE, oz + (n >> 2) * CUBE, 171, 168);
                most = std::max(most, std::abs(rich.at[n]));
            }
            if (most < part(0.4)) continue; // Nothing between them can be more.
            int64_t first[27], second[27];
            for (int n = 0; n < 27; ++n) first[n] = field(seed ^ 0x382u, ox + n % 3 * HALF, oy + n / 9 * HALF, oz + n / 3 % 3 * HALF, 32, 31);
            bool known = false;
            for (int n = 0; n < 8; ++n) {
                const int px = ox + (n & 1) * HALF, py = oy + (n >> 1 & 1) * HALF, pz = oz + (n >> 2) * HALF;
                if (px >= x0 + size_x || pz >= z0 + size_z || py > to || px + HALF <= x0 || pz + HALF <= z0 || py + HALF <= from) continue;
                const Corners a = part_of(first, n);
                if (!a.may_be_thin()) continue;
                if (!known) for (int i = 0; i < 27; ++i) second[i] = field(seed ^ 0x383u, ox + i % 3 * HALF, oy + i / 9 * HALF, oz + i / 3 % 3 * HALF, 32, 31);
                known = true;
                const Corners b = part_of(second, n);
                if (!b.may_be_thin()) continue;
                for (int z = std::max(pz, z0); z < std::min(pz + HALF, z0 + size_z); ++z) for (int x = std::max(px, x0); x < std::min(px + HALF, x0 + size_x); ++x) {
                    const Line one = a.above<3>(x - px, z - pz);
                    if (!one.may_be_thin()) continue;
                    const Line other = b.above<3>(x - px, z - pz);
                    if (!other.may_be_thin()) continue;
                    const Line amount = rich.above<4>(x - ox, z - oz);
                    for (int y = std::max(py, from); y < std::min(py + HALF, to + 1); ++y) {
                        if (std::abs(one.at<3>(y - py)) >= THIN || std::abs(other.at<3>(y - py)) >= THIN) continue;
                        const uint16_t block = block_at(seed, x, y, z, amount.at<4>(y - oy));
                        if (block != AIR) put(x, y, z, block);
                    }
                }
            }
        }
    }

private:
    static constexpr int CUBE = 16, HALF = 8;
    // Java Edition has 0.08 here, but blends between places half as far apart.
    static constexpr int64_t THIN = ONE * 76 / 1000;
    static constexpr int64_t part(double share) { return int64_t(share * ONE); }
    // The sum of two noises of nearly the same size is how Java Edition makes its fields.
    static int64_t field(uint32_t seed, int x, int y, int z, int period, int other_period) {
        return (noise3(seed, x, y, z, period, period) + noise3(seed ^ 0x9E3779B9u, x, y, z, other_period, other_period)) * 5 / 6;
    }
    // A field between two points above each other,
    struct Line {
        int64_t low, high;
        template <int SHIFT> int64_t at(int up) const { return low + ((high - low) * up >> SHIFT); }
        bool may_be_thin() const { return !(low >= THIN && high >= THIN) && !(low <= -THIN && high <= -THIN); }
    };
    // and between the eight corners of a cube. X counts first, then height, then Z.
    struct Corners {
        int64_t at[8];
        bool may_be_thin() const {
            return !std::all_of(at, at + 8, [](int64_t n) { return n >= THIN; }) && !std::all_of(at, at + 8, [](int64_t n) { return n <= -THIN; });
        }
        // The cube is as large as two to the power of SHIFT.
        template <int SHIFT> Line above(int x, int z) const {
            constexpr int SIZE = 1 << SHIFT;
            const auto level = [&](int n) { return ((at[n] * (SIZE - x) + at[n + 1] * x) * (SIZE - z) + (at[n + 4] * (SIZE - x) + at[n + 5] * x) * z) >> (2 * SHIFT); };
            return { level(0), level(2) };
        }
    };
    static Corners part_of(const int64_t (&grid)[27], int n) {
        const int64_t *g = &grid[(n & 1) + 9 * (n >> 1 & 1) + 3 * (n >> 2)];
        return { { g[0], g[1], g[9], g[10], g[3], g[4], g[12], g[13] } };
    }
    static uint16_t block_at(uint32_t seed, int x, int y, int z, int64_t rich) {
        const bool copper = rich > 0;
        const int inside = copper ? std::min(TOP - y, y - COPPER_FROM) : std::min(IRON_TO - y, y - BOTTOM); // From its nearer end.
        if (inside < 0) return AIR;
        // Towards both ends only the richest parts remain.
        const int64_t amount = std::abs(rich);
        if (amount - part(0.2) * (20 - std::min(inside, 20)) / 20 < part(0.4)) return AIR;
        const uint32_t roll = hash_cell(seed ^ 0x384u, x, y, z), other = mix_bits(roll);
        if (roll % 100 >= 70) return AIR;
        const int64_t share = part(0.1) + (std::clamp(amount, part(0.4), part(0.6)) - part(0.4)); // Of ore, from a tenth to three.
        if (int64_t(other & 0xFFFF) >= share || field(seed ^ 0x385u, x, y, z, 32, 31) <= -part(0.3)) return copper ? GRANITE : TUFF;
        if ((other >> 16) % 100 < 2) return copper ? RAW_COPPER_BLOCK : RAW_IRON_BLOCK;
        return copper ? COPPER_ORE : DEEP_IRON_ORE;
    }
};

// What ore can lie in.
enum class Rock : uint8_t { NONE, STONE, SLATE };
inline constexpr auto ROCKS = [] {
    std::array<Rock, BLOCK_COUNT> rocks{};
    for (const Block b : { STONE, GRANITE, DIORITE, ANDESITE }) rocks[size_t(b)] = Rock::STONE;
    for (const Block b : { DEEPSLATE, TUFF }) rocks[size_t(b)] = Rock::SLATE;
    return rocks;
}();
} // namespace cairn
