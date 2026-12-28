#pragma once
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <array>
#include <cstdlib>

namespace cairn {
// Things bigger than one block that stand on the ground.
enum FeatureKind : uint8_t {
    OAK, BIG_OAK, SWAMP_OAK, BIRCH, TALL_BIRCH, SPRUCE, PINE, MEGA_SPRUCE, MEGA_PINE, JUNGLE_TREE, JUNGLE_BUSH,
    MEGA_JUNGLE, ACACIA_TREE, DARK_OAK_TREE, RED_GIANT_MUSHROOM, BROWN_GIANT_MUSHROOM, CACTUS_COLUMN, SUGAR_CANES,
    BOULDER, ICE_SPIKE, TALL_ICE_SPIKE, BAMBOO_POST, MANGROVE, TALL_MANGROVE, AZALEA_TREE, FEATURE_KINDS
};
struct Feature {
    uint8_t kind;
    int x, y, z;   // Its first block above the ground. A trunk two blocks wide covers x and x + 1, z and z + 1.
    uint32_t roll; // Decides its size and shape.
    bool nest = false; // Bees live on its trunk.
};
// The farthest any feature of a kind reaches from x, y and z.
struct Reach { int across, down, up; };
inline constexpr Reach FEATURE_REACH[FEATURE_KINDS] = {
    { 2, 0, 7 },  // OAK
    { 6, 0, 12 }, // BIG_OAK
    { 4, 0, 6 },  // SWAMP_OAK
    { 2, 0, 7 },  // BIRCH
    { 2, 0, 12 }, // TALL_BIRCH
    { 3, 0, 10 }, // SPRUCE
    { 2, 0, 11 }, // PINE
    { 5, 2, 23 }, // MEGA_SPRUCE
    { 4, 2, 23 }, // MEGA_PINE
    { 3, 0, 12 }, // JUNGLE_TREE
    { 2, 0, 2 },  // JUNGLE_BUSH
    { 7, 2, 25 }, // MEGA_JUNGLE
    { 6, 0, 7 },  // ACACIA_TREE
    { 4, 2, 7 },  // DARK_OAK_TREE
    { 3, 0, 6 },  // RED_GIANT_MUSHROOM
    { 3, 0, 6 },  // BROWN_GIANT_MUSHROOM
    { 0, 0, 2 },  // CACTUS_COLUMN
    { 0, 0, 3 },  // SUGAR_CANES
    { 2, 2, 2 },  // BOULDER
    { 3, 4, 13 }, // ICE_SPIKE
    { 3, 4, 33 }, // TALL_ICE_SPIKE
    { 0, 0, 15 }, // BAMBOO_POST
    { 7, 2, 9 },  // MANGROVE
    { 7, 2, 16 }, // TALL_MANGROVE
    { 5, 2, 8 },  // AZALEA_TREE
};
inline constexpr int MAX_FEATURE_REACH = 7;

// Random numbers that follow from a feature's kind and roll alone. Compilers work out the
// parts of one expression in different orders, so never draw two numbers in the same one.
struct FeatureDice {
    uint32_t state;
    uint32_t bits() { return mix_bits(state += 0x9E3779B9u); }
    uint32_t few_bits() { const uint32_t first = bits(); return first & bits(); } // One in four is set.
    int from(int low, int high) { return low + int((bits() >> 16) * uint32_t(high - low + 1) >> 16); }
    bool chance(int percent) { return from(1, 100) <= percent; }
};

// Draws one feature. A cell keeps what is put there first: wood, then leaves, then vines.
//
// The outline of a level layer is written as a number with a hex digit for each row. The
// last digit is the middle row, the ones before it are the rows further out, and each says
// how far its row reaches, counting the middle block. So 0x12 is a plus of five blocks,
// 0x22 a square of nine, and 0x233 one of twenty-five without its corners.
template <class Set>
struct FeatureBuilder {
    static constexpr int DEPTH = 2, LAYERS = 28, SIDE = 2 * MAX_FEATURE_REACH + 1;
    struct Point { int x, y, z; };
    using Cells = std::array<uint32_t, SIDE>; // One bit for each cell of a layer.

    Set &set;
    FeatureDice dice;
    uint16_t wood = AIR, leaves = AIR;
    int wide = 0; // 1 for a trunk two blocks wide.
    bool nest = false;
    std::array<Cells, LAYERS> taken = {};

    static bool is_in(const Cells &cells, const Point &p) { return cells[p.z + MAX_FEATURE_REACH] >> (p.x + MAX_FEATURE_REACH) & 1; }
    void put(const Point &p, uint16_t block) {
        Cells &cells = taken[p.y + DEPTH];
        if (is_in(cells, p)) return;
        cells[p.z + MAX_FEATURE_REACH] |= 1u << (p.x + MAX_FEATURE_REACH);
        if (block == AZALEA_LEAVES && dice.chance(25)) block = FLOWERING_LEAVES;
        set(p.x, p.y, p.z, block);
    }
    // A point `out` blocks away from one side of the trunk and `along` blocks along it.
    Point beside(int side, int out, int along, int y) const {
        const int at = side & 1 ? -out : out + wide;
        return side < 2 ? Point{ at, y, along } : Point{ along, y, at };
    }
    // A point `length` blocks away in one of sixteen directions.
    static Point toward(int turn, int length, int y) {
        constexpr int8_t COS[16] = { 32, 30, 23, 13, 0, -13, -23, -30, -32, -30, -23, -13, 0, 13, 23, 30 };
        return { floor_div(COS[turn & 15] * length + 16, 32), y, floor_div(COS[(turn + 12) & 15] * length + 16, 32) };
    }

    // A wide trunk goes a little into the ground, which may be lower under its far side.
    void trunk(int logs) {
        for (int y = wide ? -DEPTH : 0; y < logs; ++y) for (int z = 0; z <= wide; ++z) for (int x = 0; x <= wide; ++x) put({ x, y, z }, wood);
    }
    // Bees live on the trunk, right under the leaves.
    void hang_nest(int y) { if (nest) put(beside(dice.from(0, 3), 1, 0, y), BEE_NEST); }
    // Thin branches climb from corner to corner. Those of a wide trunk have no gaps.
    void branch(const Point &a, const Point &b) {
        const int steps = std::max({ std::abs(b.x - a.x), std::abs(b.y - a.y), std::abs(b.z - a.z) });
        const auto between = [steps](int from, int to, int step) { return from + floor_div(2 * (to - from) * step + steps, 2 * steps); };
        Point p = a;
        for (int s = 0; s <= steps; ++s) {
            const Point next = { between(a.x, b.x, s), between(a.y, b.y, s), between(a.z, b.z, s) };
            if (wide) { put({ next.x, p.y, p.z }, wood); put({ next.x, p.y, next.z }, wood); }
            put(next, wood);
            p = next;
        }
    }

    // One layer of leaves. Each quarter takes one of two outlines, so that crowns are not all
    // alike. The middle of a wide trunk lies between two blocks: there `gap` is 1. Otherwise
    // the middle row comes with the front quarters and the middle column with the right ones.
    void layer(const Point &p, int gap, uint32_t outline, uint32_t other, uint32_t choice) {
        for (int quarter = 0; quarter < 4; ++quarter) {
            const bool right = quarter & 1, front = quarter & 2;
            uint32_t rows = choice >> quarter & 1 ? other : outline;
            for (int j = 0; rows; ++j, rows >>= 4) {
                if (j == 0 && !front && !gap) continue;
                for (int i = right || gap ? 0 : 1; i < int(rows & 15); ++i)
                    put({ p.x + (right ? i + gap : -i), p.y, p.z + (front ? j + gap : -j) }, leaves);
            }
        }
    }
    void ring(int y, uint32_t outline) { layer({ 0, y, 0 }, wide, outline, outline, 0); }
    void ring(int y, uint32_t outline, uint32_t other) { layer({ 0, y, 0 }, wide, outline, other, dice.bits()); }
    // The same, a little off the middle.
    void loose_ring(int y, uint32_t outline, uint32_t other) {
        const int x = dice.from(-1, 1), z = dice.from(-1, 1);
        layer({ x, y, z }, wide, outline, other, dice.bits());
    }
    // A layer around the end of a branch, or `up` blocks above it.
    void pad(const Point &end, int up, uint32_t outline, uint32_t other) { layer({ end.x, end.y + up, end.z }, 0, outline, other, dice.bits()); }

    // The crown of most trees: two wide layers that miss some corners, a narrow one and a cap.
    void crown(int y, uint32_t corners, bool full) {
        layer({ 0, y, 0 }, 0, 0x233, 0x333, corners);
        layer({ 0, y + 1, 0 }, 0, 0x233, 0x333, corners >> 4);
        if (full) ring(y + 2, 0x22, 0x123);
        else ring(y + 2, 0x12, 0x22);
        ring(y + 3, 0x12);
    }
    // The branches of a conifer, from y down to `bottom`. They get longer on the way down, but
    // every `tier` layers they start shorter again. A tucked crown ends in a short layer.
    void cone(int y, int bottom, int widest, int tier, int drop, bool tucked) {
        static constexpr uint32_t RINGS[] = { 0x1, 0x12, 0x22, 0x123, 0x233, 0x2344, 0x3444, 0x24455, 0x34555 };
        const int height = y - bottom, longest = tucked ? height - 1 : tier - 1;
        ring(y, 0x12);
        for (int d = 1; d <= height; ++d) {
            const int size = 3 + ((widest - 3) * d + height / 2) / height - drop * ((longest + 30 - d) % tier) / (tier - 1);
            ring(y - d, RINGS[std::max(1, size)]);
        }
    }

    // A strand hangs flat against the block behind it, or from the vine above.
    void vines(int side, int out, int along, int y, int length) {
        for (; length > 0 && y >= 0; --length, --y) {
            const Point p = beside(side, out, along, y);
            if (is_in(taken[y + DEPTH], p)) return;
            put(p, uint16_t(VINE_WEST + side));
        }
    }
    // Strands around the rim of the layer at y.
    void fringe(int y, int reach, int percent, int longest) {
        const Cells crown = taken[y + DEPTH]; // Before any vine is there.
        for (int side = 0; side < 4; ++side) for (int along = 1 - reach; along < reach + wide; ++along) {
            if (!dice.chance(percent)) continue;
            int out = reach;
            while (out > 0 && !is_in(crown, beside(side, out, along, y))) --out;
            if (is_in(crown, beside(side, out, along, y))) vines(side, out + 1, along, y, dice.from(1, longest));
        }
    }

    // A root stands out from the trunk and arches down into the ground, which may be lower
    // than here. It takes up to `steps` more steps away from the trunk on its way.
    void prop_root(int side, int along, int y, int steps) {
        for (int out = 1; y >= -DEPTH; --y) {
            put(beside(side, out, along, y), MANGROVE_ROOTS);
            if (steps > 0 && y > 0 && dice.chance(65)) { ++out; --steps; put(beside(side, out, along, y), MANGROVE_ROOTS); }
        }
    }

    void build(int kind);
};

template <class Set>
void FeatureBuilder<Set>::build(int kind) {
    switch (kind) {
        case OAK: {
            wood = OAK_WOOD; leaves = OAK_LEAVES;
            const int clear = dice.from(2, 4);
            const bool full = dice.chance(35);
            trunk(clear == 4 ? 6 : clear + dice.from(2, 3));
            crown(clear, dice.bits(), full);
            const bool deep = clear > 2 && dice.chance(25);
            if (deep) ring(clear - 1, 0x12);
            hang_nest(clear - 1 - deep);
            break;
        }
        case BIG_OAK: {
            wood = OAK_WOOD; leaves = OAK_LEAVES;
            const int tall = dice.from(8, 13), top = tall - 3, low = tall < 10 ? 4 : 5, clumps = tall / 2;
            trunk(top + 1);
            // Branches wind down around the trunk, and each ends in a clump of leaves.
            Point ends[6];
            for (int k = 0, turn = dice.from(0, 15); k < clumps; ++k, turn += dice.from(5, 7)) {
                const int length = k == 0 ? 2 : dice.from(3, 4), y = top - 1 - k * (top - 1 - low) / (clumps - 1);
                ends[k] = toward(turn, length, y);
                branch({ 0, std::max(2, y - (length + 1) / 2), 0 }, ends[k]);
            }
            for (int k = 0; k < clumps; ++k) {
                pad(ends[k], -1, 0x12, 0x22);
                pad(ends[k], 0, 0x233, 0x333);
                pad(ends[k], 1, 0x123, 0x233);
                pad(ends[k], 2, 0x12, 0x22);
            }
            ring(top - 1, 0x233);
            ring(top, 0x233, 0x2344);
            ring(top + 1, 0x233, 0x333);
            ring(top + 2, 0x12, 0x22);
            hang_nest(2);
            break;
        }
        case SWAMP_OAK: {
            wood = OAK_WOOD; leaves = OAK_LEAVES;
            const int clear = dice.from(2, 4);
            trunk(clear + 2);
            ring(clear, 0x3444, 0x2344);
            ring(clear + 1, 0x3444, 0x2344);
            loose_ring(clear + 2, 0x233, 0x123);
            fringe(clear, 3, 40, 4);
            break;
        }
        case BIRCH: {
            wood = BIRCH_WOOD; leaves = BIRCH_LEAVES;
            const int logs = dice.from(5, 7);
            trunk(logs);
            crown(logs - 3, dice.few_bits(), false);
            const bool deep = logs > 5 && dice.chance(50);
            if (deep) ring(logs - 4, 0x12, 0x123);
            hang_nest(logs - 4 - deep);
            break;
        }
        case TALL_BIRCH: {
            wood = BIRCH_WOOD; leaves = BIRCH_LEAVES;
            const int logs = dice.from(8, 12);
            trunk(logs);
            crown(logs - 3, dice.few_bits(), false);
            if (dice.chance(50)) ring(logs - 4, 0x123, 0x233);
            break;
        }
        case SPRUCE: {
            wood = SPRUCE_WOOD; leaves = SPRUCE_LEAVES;
            const int tall = dice.from(7, 11), bottom = dice.chance(30) ? 1 : 2;
            const int widest = dice.from(4, tall < 9 ? 5 : 6), drop = dice.from(2, 3);
            trunk(tall - 1);
            ring(tall - 1, 0x1);
            cone(tall - 2, bottom, widest, 2, drop, false);
            break;
        }
        case PINE: {
            wood = SPRUCE_WOOD; leaves = SPRUCE_LEAVES;
            // From the top down, below a single block of leaves.
            static constexpr uint32_t CROWNS[4][5] = { { 0x12, 0x233, 0x12 }, { 0x12, 0x22, 0x233, 0x12 },
                { 0x12, 0x123, 0x22, 0x233, 0x12 }, { 0x12, 0x123, 0x12, 0x233, 0x22 } };
            const int tall = dice.from(8, 12);
            trunk(tall - 1);
            ring(tall - 1, 0x1);
            int y = tall - 2;
            for (const uint32_t outline : CROWNS[dice.from(0, 3)]) ring(y--, outline);
            break;
        }
        case MEGA_SPRUCE: case MEGA_PINE: {
            wood = SPRUCE_WOOD; leaves = SPRUCE_LEAVES;
            wide = 1;
            const bool pine = kind == MEGA_PINE;
            const int tall = dice.from(14, 24), tier = dice.from(2, 3);
            const int bottom = pine ? tall - (tall + 2) / 3 : dice.from(2, 4), widest = pine ? dice.from(5, 7) : tall < 18 ? 7 : 8;
            trunk(tall - 2);
            const uint32_t corner = dice.bits();
            put({ int(corner & 1), tall - 1, int(corner >> 1 & 1) }, leaves);
            ring(tall - 2, 0x1);
            cone(tall - 3, bottom, widest, tier, pine ? 3 : tier, pine);
            break;
        }
        case JUNGLE_TREE: {
            wood = JUNGLE_WOOD; leaves = JUNGLE_LEAVES;
            const int logs = dice.from(6, 12), bottom = logs > 8 ? logs - 4 : logs - 3;
            const bool full = dice.chance(50);
            trunk(logs);
            crown(logs - 3, dice.bits(), full);
            if (logs > 8) ring(bottom, 0x123, 0x233);
            if (dice.chance(25)) break;
            for (int side = 0; side < 4; ++side) if (dice.chance(75)) {
                const int y = dice.from(1, bottom - 1);
                vines(side, 1, 0, y, dice.from(1, y + 1));
            }
            fringe(bottom, 2, 25, 4);
            // Cocoa ripens on some trunks, between the vines.
            if (dice.chance(35)) for (int side = 0; side < 4; ++side) for (int y = std::max(1, bottom - 3); y < bottom; ++y)
                if (dice.chance(25)) put(beside(side, 1, 0, y), uint16_t(COCOA_WEST + side));
            break;
        }
        case JUNGLE_BUSH: {
            wood = JUNGLE_WOOD; leaves = OAK_LEAVES;
            trunk(1);
            ring(0, 0x233, 0x333);
            if (dice.chance(60)) ring(1, 0x22, 0x123);
            else { ring(1, 0x123, 0x233); ring(2, 0x12, 0x22); }
            break;
        }
        case MEGA_JUNGLE: {
            wood = JUNGLE_WOOD; leaves = JUNGLE_LEAVES;
            wide = 1;
            const int tall = dice.from(14, 26), bottom = tall - 4;
            trunk(tall - 2);
            Point ends[5];
            int pads = 0;
            for (int y = bottom - dice.from(2, 4), turn = dice.from(0, 15); y > 6 && pads < 5; y -= dice.from(3, 6), turn += dice.from(5, 11)) {
                Point &end = ends[pads++] = toward(turn, 4, y);
                const int right = end.x > 0, front = end.z > 0;
                end.x += right;
                end.z += front;
                branch({ right, y - 2, front }, end);
            }
            // Four more branches hold up the crown from inside.
            for (int k = 0; k < 4; ++k) branch({ k & 1, bottom - 1, k >> 1 }, { k & 1 ? 3 : -2, bottom, k >> 1 ? 3 : -2 });
            for (int k = 0; k < pads; ++k) { pad(ends[k], 0, 0x233, 0x333); pad(ends[k], 1, 0x12, 0x22); }
            ring(bottom, 0x245566, 0x24455);
            ring(bottom + 1, 0x245566, 0x24455);
            loose_ring(bottom + 2, 0x2344, 0x24455);
            loose_ring(bottom + 3, 0x123, 0x233);
            fringe(bottom, 5, 35, 7);
            for (int side = 0; side < 4; ++side) for (int along = 0; along < 2; ++along) for (int y = bottom - 1; y > 0;) {
                const int length = dice.from(1, 5);
                if (dice.chance(60)) vines(side, 1, along, y, length);
                y -= length;
            }
            break;
        }
        case ACACIA_TREE: {
            wood = ACACIA_WOOD; leaves = ACACIA_LEAVES;
            const int least = dice.from(3, 6), top = std::max(least, dice.from(3, 6)), side = dice.from(0, 3);
            const int lean = std::min(top - 1, dice.from(1, 3)), upright = lean < top - 1 ? dice.from(0, 1) : 0;
            const int bend = top - lean - upright;
            const Point high = beside(side, lean, 0, top);
            trunk(bend + 1);
            branch({ 0, bend, 0 }, { high.x, top - upright, high.z });
            put(high, wood);
            // A second branch leaves to another side, unless it would end above the first.
            const int length = dice.from(2, 3), fork = bend - dice.from(0, 1);
            const Point low = beside((side + dice.from(1, 3)) & 3, length, 0, fork + length);
            const bool forked = fork > 0 && low.y <= top;
            if (forked) branch({ 0, fork, 0 }, low);
            pad(high, 0, 0x3444, 0x3444);
            pad(high, 1, 0x123, 0x233);
            if (forked) { pad(low, 0, 0x233, 0x233); pad(low, 1, 0x12, 0x22); }
            break;
        }
        case DARK_OAK_TREE: {
            wood = DARK_OAK_WOOD; leaves = DARK_OAK_LEAVES;
            wide = 1;
            const int tall = dice.from(6, 8), clear = tall == 8 ? 4 : 3;
            trunk(tall - 1);
            // Knots under the crown, where its branches begin.
            for (int side = 0; side < 4; ++side) if (dice.chance(35)) put(beside(side, 1, dice.from(0, 1), clear - 1), wood);
            if (tall > 6) ring(clear, 0x3444, 0x2344);
            ring(tall - 3, 0x3444, 0x4444);
            ring(tall - 2, 0x2344, 0x3444);
            loose_ring(tall - 1, 0x123, 0x233);
            break;
        }
        case RED_GIANT_MUSHROOM: {
            wood = MUSHROOM_STEM; leaves = RED_CAP;
            const int stem = dice.from(4, 6), low = std::max(2, stem - dice.from(2, 3));
            const bool large = stem > 4 && dice.chance(40);
            trunk(stem);
            ring(stem, large ? 0x233 : 0x22);
            ring(stem - 1, large ? 0x2344 : 0x233);
            // The sides are hollow.
            for (int y = low; y < stem - 1; ++y) {
                for (int side = 0; side < 4; ++side) for (int along = -1; along <= 1; ++along) put(beside(side, large ? 3 : 2, along, y), leaves);
                if (large) for (int k = 0; k < 4; ++k) put({ k & 1 ? 2 : -2, y, k >> 1 ? 2 : -2 }, leaves);
            }
            break;
        }
        case BROWN_GIANT_MUSHROOM: {
            wood = MUSHROOM_STEM; leaves = BROWN_CAP;
            const int stem = dice.from(4, 6);
            trunk(stem);
            ring(stem, 0x3444);
            break;
        }
        case CACTUS_COLUMN: wood = CACTUS; trunk(dice.from(1, 3)); break;
        case SUGAR_CANES: wood = SUGAR_CANE; trunk(dice.from(2, 4)); break;
        case BOULDER: {
            // Two balls that have grown together, measured in half blocks. Below its middle
            // a ball goes straight down.
            const int ax = dice.from(0, 1), ay = dice.from(-1, 1), az = dice.from(0, 1), a = dice.from(8, 14);
            const int bx = ax + 2 * dice.from(-1, 1), by = ay - dice.from(0, 2), bz = az + 2 * dice.from(-1, 1), b = dice.from(4, 6);
            const auto in_ball = [](int x, int y, int z, int size) { return x * x + (y > 0 ? y * y : 0) + z * z <= size; };
            for (int y = -2; y <= 2; ++y) for (int z = -2; z <= 2; ++z) for (int x = -2; x <= 2; ++x)
                if (in_ball(2 * x - ax, 2 * y - ay, 2 * z - az, a) || in_ball(2 * x - bx, 2 * y - by, 2 * z - bz, b)) set(x, y, z, MOSSY_COBBLE);
            break;
        }
        case ICE_SPIKE: case TALL_ICE_SPIKE: {
            // How high the ice stands, in percent, by the square of the distance from the middle.
            static constexpr int8_t HEIGHTS[3][11] = { { 100, 62, 46, 0, 23, 15 },
                { 100, 72, 61, 0, 44, 39, 0, 0, 22, 17, 11 }, { 100, 75, 60, 0, 30, 25, 0, 0, 14, 8, 4 } };
            const bool needle = kind == TALL_ICE_SPIKE;
            const int tall = needle ? dice.from(20, 34) : dice.from(6, 14);
            const int8_t *share = HEIGHTS[needle ? 2 : tall > 9];
            for (int z = -3; z <= 3; ++z) for (int x = -3; x <= 3; ++x) {
                const int apart = x * x + z * z;
                if (apart > 10 || share[apart] == 0) continue;
                const int top = tall * share[apart] / 100 - (apart > 0 ? dice.from(0, needle ? 3 : 1) : 0);
                for (int y = -4; y < std::max(1, top); ++y) set(x, y, z, PACKED_ICE);
            }
            break;
        }
        case BAMBOO_POST: {
            const int tall = dice.from(5, 16), leafy = tall < 8 ? 2 : 3;
            for (int y = 0; y < tall; ++y) put({ 0, y, 0 }, y < tall - leafy ? BAMBOO : BAMBOO_TOP);
            break;
        }
        case MANGROVE: case TALL_MANGROVE: {
            wood = MANGROVE_WOOD; leaves = MANGROVE_LEAVES;
            // The trunk begins above the ground, on roots with room to walk or swim between them.
            const bool high = kind == TALL_MANGROVE;
            const int lift = high ? dice.from(3, 5) : dice.from(2, 3), top = lift + (high ? dice.from(5, 9) : dice.from(2, 4));
            put({ 0, lift - 1, 0 }, MANGROVE_ROOTS);
            for (int side = 0; side < 4; ++side) {
                const int start = lift - dice.from(0, 1);
                prop_root(side, 0, start, dice.from(1, lift - 1));
                if (!dice.chance(55)) continue;
                const int along = dice.chance(50) ? 1 : -1;
                prop_root(side, along, start - 1, dice.from(0, lift - 1));
            }
            const auto roots = taken;
            for (int y = lift; y <= top; ++y) put({ 0, y, 0 }, wood);
            // Every branch carries a flat cloud of leaves, and the trunk one more.
            Point ends[4];
            const int branches = high ? dice.from(3, 4) : dice.from(1, 2);
            for (int k = 0, turn = dice.from(0, 15); k < branches; ++k, turn += dice.from(3, 6)) {
                const int length = dice.from(2, high ? 4 : 3), low = top - 1 - (high ? k : 0) - dice.from(0, 1);
                ends[k] = toward(turn, length, low + dice.from(1, 2));
                branch({ 0, std::max(lift, low), 0 }, ends[k]);
            }
            for (int k = 0; k < branches; ++k) {
                pad(ends[k], 0, 0x2344, 0x3444);
                pad(ends[k], 1, 0x123, 0x233);
            }
            ring(top, 0x2344, 0x3444);
            ring(top + 1, 0x233, 0x2344);
            ring(top + 2, 0x12, 0x22);
            const auto clouds = taken;
            // Vines hang from the clouds, the lowest first: those from above hang past it.
            for (int y = lift; y <= top + 1; ++y)
                if (std::any_of(ends, ends + branches, [y](const Point &end) { return end.y == y; })) fringe(y, 6, high ? 12 : 8, high ? 5 : 3);
            // Young trees hang under the leaves until they are ready to fall.
            for (int y = lift + 2; y <= top; ++y) for (int z = -MAX_FEATURE_REACH; z <= MAX_FEATURE_REACH; ++z) for (int x = -MAX_FEATURE_REACH; x <= MAX_FEATURE_REACH; ++x)
                if (is_in(clouds[y + DEPTH], { x, y, z }) && !is_in(taken[y - 1 + DEPTH], { x, y - 1, z }) && dice.chance(7)) put({ x, y - 1, z }, PROPAGULE);
            // Moss lies on some of the roots.
            for (int y = 0; y <= lift; ++y) for (int z = -4; z <= 4; ++z) for (int x = -4; x <= 4; ++x) {
                const Point above = { x, y + 1, z };
                if (is_in(roots[y + DEPTH], { x, y, z }) && !is_in(taken[y + 1 + DEPTH], above) && dice.chance(40)) put(above, MOSS_COVER);
            }
            break;
        }
        case AZALEA_TREE: {
            wood = OAK_WOOD; leaves = AZALEA_LEAVES;
            for (const int y : { -1, -2 }) put({ 0, y, 0 }, ROOTED_SOIL);
            // At its top the trunk bends to one side, and the crown hangs over there.
            const int logs = dice.from(4, 6), side = dice.from(0, 3), length = dice.from(1, 2);
            trunk(logs);
            for (int out = 1; out <= length; ++out) put(beside(side, out, 0, logs - 1), wood);
            const Point end = beside(side, length, 0, logs);
            put(end, wood);
            pad(end, 0, 0x2344, 0x3444);
            pad(end, 1, 0x2344, 0x233);
            pad(end, 2, 0x12, 0x123);
            ring(logs, 0x123, 0x22);
            break;
        }
    }
}

// Calls set(dx, dy, dz, block) for each of its blocks, measured from x, y and z.
template <class Set>
void build_feature(const Feature &f, Set &&set) {
    FeatureBuilder<Set> builder{ set, { hash_cell(f.roll, f.kind, 0) } };
    builder.nest = f.nest;
    builder.build(f.kind);
}
} // namespace cairn
