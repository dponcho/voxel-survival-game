#pragma once
#include "blocks.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace cairn {
// Buildings are drawn once, block by block, with their door to the south, and then stand in the
// world turned by quarter turns. All of them are Cairn's own.

constexpr uint16_t KEEP = 0xFFFE; // In such a cell the world stays as it is.

// Sides are counted as in clings_to(): west, east, north and south. This is where one of them is after
// some quarter turns to the right, seen from above.
constexpr int turned_side(int side, int turns) {
    constexpr int NEXT[4] = { 2, 3, 1, 0 };
    for (turns &= 3; turns > 0; --turns) side = NEXT[side];
    return side;
}
// How often to turn a building until its door looks to a side.
constexpr int turns_to(int side) { return side == 3 ? 0 : side == 0 ? 1 : side == 2 ? 2 : 3; }
// The side in the name of a block, if four of them differ only in that. Otherwise -1.
constexpr int side_in_name(uint16_t block) {
    if (block >= BLOCK_COUNT) return -1;
    if (const int side = clings_to(block); side >= 0) return side;
    if (const int side = front_of(block); side >= 0) return side;
    if (is_bed(block)) return bed_way(block);
    if (is_rod(block)) return block <= END_ROD_SOUTH ? block - END_ROD_WEST : -1;
    const Shape s = shape_of(block);
    return s == Shape::STAIRS || s == Shape::FENCE_GATE || s == Shape::DOOR || s == Shape::TRAPDOOR ? side_of(block) : -1;
}
constexpr uint16_t turned(uint16_t block, int turns) {
    if (block >= BLOCK_COUNT || (turns & 3) == 0) return block;
    if (const int side = side_in_name(block); side >= 0) return uint16_t(block - side + turned_side(side, turns));
    if (!(turns & 1)) return block;
    if (const int way = lies(block); way != 0) return uint16_t(way == 1 ? block + 1 : block - 1);
    return is_portal(block) ? uint16_t(block == PORTAL_X ? PORTAL_Z : PORTAL_X) : block;
}

// Somebody who lives in a building, and where they are at first (see pieces.h).
struct Spot { int x, y, z; uint8_t who, look; };

class Canvas {
public:
    Canvas(int x, int y, int z, uint16_t with = KEEP) : wide(x), high(y), deep(z), cells(size_t(x) * y * z, with) {}
    int wide, high, deep;
    int door = 0;   // Where the door is, counted from the west.
    int cellar = 0; // How many of its layers lie below the ground floor.
    std::vector<uint16_t> cells;
    std::vector<Spot> spots;

    bool has(int x, int y, int z) const { return x >= 0 && y >= 0 && z >= 0 && x < wide && y < high && z < deep; }
    uint16_t get(int x, int y, int z) const { return has(x, y, z) ? cells[size_t(y) + size_t(high) * (size_t(x) + size_t(wide) * size_t(z))] : KEEP; }
    void put(int x, int y, int z, uint16_t block) { if (has(x, y, z)) cells[size_t(y) + size_t(high) * (size_t(x) + size_t(wide) * size_t(z))] = block; }
    // The block at a place of the drawing after it has been turned.
    uint16_t seen(int x, int y, int z, int turns) const {
        switch (turns & 3) {
            case 1: return turned(get(z, y, deep - 1 - x), 1);
            case 2: return turned(get(wide - 1 - x, y, deep - 1 - z), 2);
            case 3: return turned(get(wide - 1 - z, y, x), 3);
            default: return get(x, y, z);
        }
    }
    // Where a place of the drawing is after that.
    void turn(int &x, int &z, int turns) const {
        const int i = x, k = z;
        switch (turns & 3) {
            case 1: x = deep - 1 - k; z = i; break;
            case 2: x = wide - 1 - i; z = deep - 1 - k; break;
            case 3: x = k; z = wide - 1 - i; break;
            default: break;
        }
    }

    // ---- Drawing. Both ends belong to it.
    void fill(int x0, int y0, int z0, int x1, int y1, int z1, uint16_t block) {
        for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) for (int y = y0; y <= y1; ++y) put(x, y, z, block);
    }
    void walls(int x0, int y0, int z0, int x1, int y1, int z1, uint16_t block) {
        fill(x0, y0, z0, x1, y1, z0, block);
        fill(x0, y0, z1, x1, y1, z1, block);
        fill(x0, y0, z0, x0, y1, z1, block);
        fill(x1, y0, z0, x1, y1, z1, block);
    }
    void corners(int x0, int y0, int z0, int x1, int y1, int z1, uint16_t block) {
        for (const int x : { x0, x1 }) for (const int z : { z0, z1 }) fill(x, y0, z, x, y1, z, block);
    }
    // Takes away what hangs in the air: all that no face or edge joins to something in the lowest layers.
    void drop_what_floats(int lowest) {
        std::vector<uint8_t> holds(cells.size(), 0);
        std::vector<std::array<int, 3>> next;
        const auto at = [&](int x, int y, int z) { return size_t(y) + size_t(high) * (size_t(x) + size_t(wide) * size_t(z)); };
        const auto take = [&](int x, int y, int z) {
            const uint16_t block = get(x, y, z);
            if (block == KEEP || block == AIR || holds[at(x, y, z)] != 0) return;
            holds[at(x, y, z)] = 1;
            next.push_back({ x, y, z });
        };
        for (int z = 0; z < deep; ++z) for (int x = 0; x < wide; ++x) for (int y = 0; y < lowest; ++y) take(x, y, z);
        while (!next.empty()) {
            const std::array<int, 3> cell = next.back();
            next.pop_back();
            for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) if (std::abs(i) + std::abs(j) + std::abs(k) < 3) take(cell[0] + i, cell[1] + j, cell[2] + k);
        }
        for (size_t n = 0; n < cells.size(); ++n) if (cells[n] != AIR && holds[n] == 0) cells[n] = KEEP;
    }
    // A door that somebody in front of its side sees with the hinge on the left or on the right.
    void set_door(int x, int y, int z, uint16_t wood, int side, bool right = false) {
        put(x, y, z, uint16_t(first_form(wood) + side + (right ? 4 : 0)));
        put(x, y + 1, z, uint16_t(first_form(wood) + side + (right ? 4 : 0) + 16));
    }
    // A bed whose head lies on that side of its foot.
    void set_bed(int x, int y, int z, uint16_t bed, int side) {
        const uint16_t foot = uint16_t(item_of(bed) + side);
        put(x, y, z, foot);
        put(x + (side == 1) - (side == 0), y, z + (side == 3) - (side == 2), other_bed_half(foot));
    }
    // Stairs with the high side there, right way up or upside down.
    static constexpr uint16_t step(uint16_t stairs, int side, bool hung = false) { return uint16_t(first_form(stairs) + side + (hung ? 4 : 0)); }
    // A roof with two slopes. Its ridge runs along X over the middle of the rows from z0 to z1, and
    // below it the ends are closed with a wall. "ridge" lies on top where the number of rows is odd.
    void gable_along_x(int x0, int x1, int y, int z0, int z1, uint16_t stairs, uint16_t ridge, uint16_t wall, int over) {
        for (int n = 0; z0 + n <= z1 - n; ++n) {
            const int front = z0 + n, back = z1 - n;
            if (front == back) fill(x0 - over, y + n, front, x1 + over, y + n, front, ridge);
            else {
                fill(x0 - over, y + n, front, x1 + over, y + n, front, step(stairs, 3));
                fill(x0 - over, y + n, back, x1 + over, y + n, back, step(stairs, 2));
            }
            if (wall != KEEP && back - front > 1) for (const int x : { x0, x1 }) fill(x, y + n, front + 1, x, y + n, back - 1, wall);
            if (back - front > 1 && x1 - x0 > 1) fill(x0 + 1, y + n, front + 1, x1 - 1, y + n, back - 1, AIR);
        }
    }
    // The same with the ridge along Z.
    void gable_along_z(int z0, int z1, int y, int x0, int x1, uint16_t stairs, uint16_t ridge, uint16_t wall, int over) {
        for (int n = 0; x0 + n <= x1 - n; ++n) {
            const int left = x0 + n, right = x1 - n;
            if (left == right) fill(left, y + n, z0 - over, left, y + n, z1 + over, ridge);
            else {
                fill(left, y + n, z0 - over, left, y + n, z1 + over, step(stairs, 1));
                fill(right, y + n, z0 - over, right, y + n, z1 + over, step(stairs, 0));
            }
            if (wall != KEEP && right - left > 1) for (const int z : { z0, z1 }) fill(left + 1, y + n, z, right - 1, y + n, z, wall);
            if (right - left > 1 && z1 - z0 > 1) fill(left + 1, y + n, z0 + 1, right - 1, y + n, z1 - 1, AIR);
        }
    }
    // A roof with four slopes.
    void hipped(int x0, int x1, int y, int z0, int z1, uint16_t stairs, uint16_t top) {
        for (int n = 0; x0 + n <= x1 - n && z0 + n <= z1 - n; ++n) {
            const int a = x0 + n, b = x1 - n, c = z0 + n, d = z1 - n;
            if (a == b || c == d) { fill(a, y + n, c, b, y + n, d, top); break; }
            fill(a + 1, y + n, c + 1, b - 1, y + n, d - 1, AIR);
            fill(a, y + n, c, b, y + n, c, step(stairs, 3));
            fill(a, y + n, d, b, y + n, d, step(stairs, 2));
            fill(a, y + n, c + 1, a, y + n, d - 1, step(stairs, 1));
            fill(b, y + n, c + 1, b, y + n, d - 1, step(stairs, 0));
        }
    }
};

// ---- What the years have done to a wall ----

enum class Wear : uint8_t { NONE, MOSSY, CRACKED, RUINED, OLD };
// "roll" is a random number of the cell.
constexpr uint16_t worn(uint16_t block, Wear wear, uint32_t roll) {
    if (wear == Wear::NONE) return block;
    const uint32_t luck = roll % 100;
    switch (block) {
        case COBBLE: return luck < (wear == Wear::CRACKED ? 20u : 55u) ? uint16_t(MOSSY_COBBLE) : block;
        case STONE_BRICKS: return luck < 30 ? uint16_t(MOSSY_STONE_BRICKS) : luck < 50 ? uint16_t(CRACKED_STONE_BRICKS) : luck < 55 && wear == Wear::OLD ? uint16_t(INFESTED_STONE_BRICKS) : block;
        case OBSIDIAN: return wear == Wear::RUINED && luck < 15 ? uint16_t(CRYING_OBSIDIAN) : block;
        default: return block;
    }
}
} // namespace cairn
