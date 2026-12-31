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

// Doors, trapdoors and ladders are so thick. This one stands at a side of its cell.
constexpr double BOARD = 0.1875;
constexpr Box board_at(int side) {
    Box box{ { 0, 0, 0 }, { 1, 1, 1 } };
    const int axis = side < 2 ? 0 : 2;
    if (side & 1) box.from[axis] = 1 - BOARD;
    else box.to[axis] = BOARD;
    return box;
}
// The side of its cell at which a door stands now.
constexpr int stands_at(uint16_t door) {
    const int side = side_of(door);
    return !is_open(door) ? side : (form_of(door) & 4) != 0 ? side_to_the_right(side) : side_to_the_right(side ^ 1);
}

// How high a crop stands above the soil, by its steps towards the harvest.
constexpr double height_of_crop(uint16_t block) {
    const int step = form_of(block);
    return (block >= NETHER_WART_0 && block <= NETHER_WART_3 ? 5 + 3 * step : (block >= BEETROOTS_0 && block <= BEETROOTS_3) || block <= WHEAT_7 ? 2 + 2 * step : 2 + step) / 16.0;
}

// The room that a block takes up by itself. What joins others beside it takes up more; see below.
constexpr Box box_of(uint16_t block) {
    constexpr double THIN = 0.0625;
    const auto narrow = [](double gap, double low, double high) { return Box{ { gap, low, gap }, { 1 - gap, high, 1 - gap } }; };
    const int side = clings_to(block), axis = side < 2 ? 0 : 2;
    switch (shape_of(block)) {
        case Shape::PLANT: case Shape::TALL_PLANT: return narrow(0.15, 0, 0.8);
        case Shape::HANGING: return narrow(0.15, 0.2, 1);
        case Shape::PAD: return narrow(0.05, 0, 0.95);
        case Shape::COVER: {
            const double high = snow_layers(block) ? snow_layers(block) * 0.125 : block == LILY_PAD ? 2 * THIN : THIN;
            return hangs(block) ? narrow(0, 1 - THIN, 1) : narrow(0, 0, high);
        }
        case Shape::SLAB: return narrow(0, 0, 0.5);
        case Shape::UPPER_SLAB: return narrow(0, 0.5, 1);
        case Shape::FENCE: return narrow(0.375, 0, 1);
        case Shape::WALL: return narrow(0.25, 0, 1);
        case Shape::PANE: return narrow(0.4375, 0, 1);
        case Shape::FENCE_GATE: { // Across the way that it opens.
            Box box = narrow(0, 0, 1);
            const int across = side_of(block) < 2 ? 0 : 2;
            box.from[across] = 0.375;
            box.to[across] = 0.625;
            return box;
        }
        case Shape::DOOR: case Shape::LADDER: return board_at(shape_of(block) == Shape::LADDER ? side : stands_at(block));
        case Shape::TRAPDOOR: return is_open(block) ? board_at(side_of(block)) : hangs_upside_down(block) ? narrow(0, 1 - BOARD, 1) : narrow(0, 0, BOARD);
        case Shape::BED: return narrow(0, 0, 9 * THIN);
        case Shape::TILLED: return narrow(0, 0, 15 * THIN);
        case Shape::FRAME: return narrow(0, 0, 13 * THIN);
        case Shape::POOL: return narrow(0, 0, 12 * THIN);
        case Shape::ROD: {
            Box box = narrow(6 * THIN, 0, 1);
            if (form_of(block) < 4) {
                const int along = form_of(block) < 2 ? 0 : 2;
                box.from[1] = 6 * THIN;
                box.to[1] = 10 * THIN;
                box.from[along] = 0;
                box.to[along] = 1;
            }
            return box;
        }
        case Shape::CROP: return narrow(0, 0, height_of_crop(block));
        case Shape::LANTERN: return narrow(5 * THIN, 0, hangs(block) ? 1 : 11 * THIN);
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

// ---- Blocks that join others ----

struct Boxes {
    static constexpr int MOST = 5;
    Box list[MOST];
    int count = 0;
    void add(const Box &box) { if (count < MOST) list[count++] = box; }
};
constexpr int SIDE_WAYS[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } }; // Along X and Z to each side.

// The sides to which a fence, a wall or a pane reaches out: one bit for each, west first.
template <class Get>
int arms_of(const Get &get, int x, int y, int z, uint16_t block) {
    const Shape shape = shape_of(block);
    int arms = 0;
    for (int side = 0; side < 4; ++side) {
        const uint16_t beside = get(x + SIDE_WAYS[side][0], y, z + SIDE_WAYS[side][1]);
        if (beside >= BLOCK_COUNT) continue; // It is not loaded.
        const Shape other = shape_of(beside);
        bool joins = bears(beside, 2 + (side ^ 1)) && !is_leaves(beside) && beside != PUMPKIN && beside != MELON && (is_cube(beside) || is_stairs(beside) || beside == GLASS);
        if (other == Shape::FENCE_GATE) joins = joins || (shape != Shape::PANE && (side_of(beside) < 2) != (side < 2));
        else if (shape == Shape::FENCE) joins = joins || (other == Shape::FENCE && BLOCKS[beside].tool == BLOCKS[block].tool); // Wood does not join bricks.
        else joins = joins || other == Shape::WALL || other == Shape::PANE;
        arms |= int(joins) << side;
    }
    return arms;
}
// Whether a wall has its post there. It is left out where a wall runs straight on or two of them cross.
template <class Get>
bool has_post(const Get &get, int x, int y, int z, int arms) {
    const uint16_t above = get(x, y + 1, z);
    if (above == TORCH || (arms != 0b0011 && arms != 0b1100 && arms != 0b1111)) return true;
    if (shape_of(above) != Shape::WALL) return false;
    const int over = arms_of(get, x, y + 1, z, above);
    return over != 0b0011 && over != 0b1100 && over != 0b1111;
}
// Which quarters of the high half of stairs are there: one bit for each, by X and then Z. Where they
// meet others of the same kind at a right angle, they go around the corner.
template <class Get>
int quarters_of(const Get &get, int x, int y, int z, uint16_t block) {
    constexpr int HALF[4] = { 0b0101, 0b1010, 0b0011, 0b1100 }; // The two at each side.
    const int side = side_of(block);
    const auto beside = [&](int way) { return uint16_t(get(x + SIDE_WAYS[way][0], y, z + SIDE_WAYS[way][1])); };
    const auto joins = [&](uint16_t other) { return is_stairs(other) && hangs_upside_down(other) == hangs_upside_down(block); };
    // A neighbour that runs the same way keeps the corner straight.
    const auto is_same = [&](int way) { const uint16_t other = beside(way); return joins(other) && side_of(other) == side; };
    if (const uint16_t behind = beside(side); joins(behind) && (side_of(behind) < 2) != (side < 2) && !is_same(side_of(behind) ^ 1)) return HALF[side] & HALF[side_of(behind)];
    if (const uint16_t before = beside(side ^ 1); joins(before) && (side_of(before) < 2) != (side < 2) && !is_same(side_of(before))) return HALF[side] | HALF[side_of(before)];
    return HALF[side];
}

// All the room that a block takes up, for whoever bumps into it ("tall") or looks at it. Bodies find
// fences, walls and closed gates half a block higher than they look, so that nobody jumps over them.
template <class Get>
void boxes_of(const Get &get, int x, int y, int z, uint16_t block, bool tall, Boxes &out) {
    const auto put = [&](double x0, double y0, double z0, double x1, double y1, double z1) { out.add({ { x0, y0, z0 }, { x1, y1, z1 } }); };
    const Shape shape = shape_of(block);
    const double high = tall ? 1.5 : 1;
    // A bar from the middle to one side, or from one side to the other.
    const auto put_arms = [&](int arms, double from, double low, double top) {
        const double to = 1 - from;
        if (arms & 0b0011) put(arms & 1 ? 0 : from, low, from, arms & 2 ? 1 : to, top, to);
        if (arms & 0b1100) put(from, low, arms & 4 ? 0 : from, to, top, arms & 8 ? 1 : to);
    };
    switch (shape) {
        case Shape::STAIRS: {
            const bool hung = hangs_upside_down(block);
            const double low = hung ? 0 : 0.5;
            put(0, 0.5 - low, 0, 1, 1 - low, 1);
            const int quarters = quarters_of(get, x, y, z, block);
            const auto put_part = [&](double x0, double z0, double x1, double z1) { put(x0, low, z0, x1, low + 0.5, z1); };
            // First a row along X, or along Z if there is none, and then the quarter that is left.
            int left = quarters;
            for (int row = 0; row < 2 && left == quarters; ++row) if ((quarters >> 2 * row & 3) == 3) { put_part(0, row * 0.5, 1, row * 0.5 + 0.5); left &= ~(3 << 2 * row); }
            for (int row = 0; row < 2 && left == quarters; ++row) if ((quarters >> row & 0b101) == 0b101) { put_part(row * 0.5, 0, row * 0.5 + 0.5, 1); left &= ~(0b101 << row); }
            for (int n = 0; n < 4; ++n) if (left >> n & 1) put_part((n & 1) * 0.5, (n >> 1) * 0.5, (n & 1) * 0.5 + 0.5, (n >> 1) * 0.5 + 0.5);
            return;
        }
        case Shape::FENCE: {
            const int arms = arms_of(get, x, y, z, block);
            if (arms == 0) return put(0.375, 0, 0.375, 0.625, high, 0.625);
            return put_arms(arms, 0.375, 0, high);
        }
        case Shape::WALL: {
            const int arms = arms_of(get, x, y, z, block);
            if (has_post(get, x, y, z, arms)) put(0.25, 0, 0.25, 0.75, high, 0.75);
            return put_arms(arms, 0.3125, 0, tall ? 1.5 : 1);
        }
        case Shape::PANE: {
            const int arms = arms_of(get, x, y, z, block);
            if (arms == 0) return put(0.4375, 0, 0.4375, 0.5625, 1, 0.5625);
            return put_arms(arms, 0.4375, 0, 1);
        }
        case Shape::FENCE_GATE: {
            Box box = box_of(block);
            box.to[1] = high;
            return out.add(box);
        }
        case Shape::FRAME:
            out.add(box_of(block));
            if (block == END_FRAME_FILLED) put(0.25, 0.8125, 0.25, 0.75, 1, 0.75);
            return;
        default: return out.add(box_of(block));
    }
}

// Shortens the way of a box from its place to where something solid stops it: up and down
// first, then along X and Z, the longer way first, as in Java Edition. What is not loaded
// counts as solid. "get(x, y, z)" gives the blocks. Whoever keeps their place in few digits
// needs a gap before everything they meet, and may be so deep in it that it does not count.
struct Margin { double gap = 0, depth = 1e-7; };
template <class Get>
void slide(const Get &get, const Box &body, double (&way)[3], const Margin &margin = {}) {
    const double HAIR = margin.depth;
    int low[3], high[3];
    for (int a = 0; a < 3; ++a) {
        low[a] = int(std::floor(body.from[a] + std::min(way[a], 0.0) - HAIR));
        high[a] = int(std::floor(body.to[a] + std::max(way[a], 0.0) + HAIR));
    }
    constexpr int MOST = 128;
    Box around[MOST];
    int count = 0;
    // One row more below: a fence there reaches up into this one.
    for (int z = low[2]; z <= high[2]; ++z) for (int x = low[0]; x <= high[0]; ++x) for (int y = low[1] - 1; y <= high[1]; ++y) {
        const uint16_t block = get(x, y, z);
        if (!is_solid(block) || (y < low[1] && !is_tall(block))) continue;
        Boxes boxes;
        boxes_of(get, x, y, z, block, true, boxes);
        const int at[3] = { x, y, z };
        for (int n = 0; n < boxes.count && count < MOST; ++n) {
            Box &box = around[count++] = boxes.list[n];
            for (int a = 0; a < 3; ++a) { box.from[a] += at[a]; box.to[a] += at[a]; }
        }
    }
    double moved[3]{};
    const bool z_first = std::abs(way[2]) > std::abs(way[0]);
    for (const int a : { 1, z_first ? 2 : 0, z_first ? 0 : 2 }) {
        const int b = (a + 1) % 3, c = (a + 2) % 3;
        for (int n = 0; n < count && way[a] != 0; ++n) {
            const Box &box = around[n];
            if (body.to[b] + moved[b] <= box.from[b] + HAIR || body.from[b] + moved[b] >= box.to[b] - HAIR || body.to[c] + moved[c] <= box.from[c] + HAIR || body.from[c] + moved[c] >= box.to[c] - HAIR) continue;
            if (way[a] > 0 && body.to[a] <= box.from[a] + HAIR) way[a] = std::max(0.0, std::min(way[a], box.from[a] - body.to[a] - margin.gap));
            if (way[a] < 0 && body.from[a] >= box.to[a] - HAIR) way[a] = std::min(0.0, std::max(way[a], box.to[a] - body.from[a] + margin.gap));
        }
        moved[a] = way[a];
    }
}

// Whether a body has room there. What is not loaded counts as solid.
template <class Get>
bool has_room_for(const Get &get, const Box &body) {
    constexpr double HAIR = 1e-4;
    int low[3], high[3];
    for (int a = 0; a < 3; ++a) { low[a] = int(std::floor(body.from[a] + HAIR)); high[a] = int(std::floor(body.to[a] - HAIR)); }
    for (int z = low[2]; z <= high[2]; ++z) for (int x = low[0]; x <= high[0]; ++x) for (int y = low[1] - 1; y <= high[1]; ++y) {
        const uint16_t block = get(x, y, z);
        if (!is_solid(block) || (y < low[1] && !is_tall(block))) continue;
        Boxes boxes;
        boxes_of(get, x, y, z, block, true, boxes);
        const int at[3] = { x, y, z };
        for (int n = 0; n < boxes.count; ++n) {
            bool meets = true;
            for (int a = 0; a < 3; ++a) meets = meets && body.to[a] - HAIR > boxes.list[n].from[a] + at[a] && body.from[a] + HAIR < boxes.list[n].to[a] + at[a];
            if (meets) return false;
        }
    }
    return true;
}
// Moves the feet of a body from a free point beside walls, a ceiling or the ground to the nearest
// place where all of it has room. False if there is none.
template <class Get>
bool make_room(const Get &get, double (&feet)[3], double wide, double high) {
    constexpr double FINE = 0.1;
    constexpr int ASIDE = 4, UP = 10;
    const int down = int(high / FINE) + 1;
    double best = 1e9, found[3]{};
    for (int j = -down; j <= UP; ++j) for (int k = -ASIDE; k <= ASIDE; ++k) for (int i = -ASIDE; i <= ASIDE; ++i) {
        const double away = (i * i + j * j + k * k) * FINE * FINE;
        if (away >= best) continue;
        const double x = feet[0] + i * FINE, y = feet[1] + j * FINE, z = feet[2] + k * FINE;
        if (!has_room_for(get, { { x - wide / 2, y, z - wide / 2 }, { x + wide / 2, y + high, z + wide / 2 } })) continue;
        best = away;
        found[0] = x;
        found[1] = y;
        found[2] = z;
    }
    if (best > 1e8) return false;
    for (int a = 0; a < 3; ++a) feet[a] = found[a];
    return true;
}

constexpr double STEP = 0.6; // Bodies walk up onto what is no higher, such as slabs and stairs.
// The same for somebody who walks: where they stand on the ground, or are just coming down to it,
// they step up onto low things in their way. Returns whether they did.
template <class Get>
bool slide_and_step(const Get &get, const Box &body, double (&way)[3], bool on_ground, const Margin &margin = {}) {
    const double wanted[3] = { way[0], way[1], way[2] };
    slide(get, body, way, margin);
    const auto stops = [&](int a) { return std::abs(way[a] - wanted[a]) > 1e-9; };
    if (!(stops(0) || stops(2)) || !(on_ground || (stops(1) && wanted[1] < 0))) return false;
    // First as high as there is room above the body, and then only as high as there is room in front
    // of it too: a doorway whose floor is a little higher has its lintel right above the head.
    double least = way[0] * way[0] + way[2] * way[2] + 1e-9, on[3]{}, up[3]{};
    Box higher = body;
    bool found = false;
    for (const bool is_low : { false, true }) {
        Box base = body;
        if (is_low) for (int a = 0; a < 3; a += 2) (wanted[a] < 0 ? base.from : base.to)[a] += wanted[a];
        double lift[3] = { 0, STEP, 0 }, along[3] = { wanted[0], 0, wanted[2] };
        slide(get, base, lift, margin);
        if (is_low && lift[1] >= STEP) break;
        Box there = body;
        there.from[1] += lift[1];
        there.to[1] += lift[1];
        slide(get, there, along, margin);
        if (along[0] * along[0] + along[2] * along[2] <= least) continue;
        least = along[0] * along[0] + along[2] * along[2] + 1e-9;
        found = true;
        higher = there;
        for (int a = 0; a < 3; ++a) { on[a] = along[a]; up[a] = lift[a]; }
    }
    if (!found) return false;
    for (int a = 0; a < 3; a += 2) { higher.from[a] += on[a]; higher.to[a] += on[a]; }
    double down[3] = { 0, -up[1] + std::min(wanted[1], 0.0), 0 };
    slide(get, higher, down, margin);
    way[0] = on[0];
    way[1] = up[1] + down[1];
    way[2] = on[2];
    return true;
}
} // namespace cairn
