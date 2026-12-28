#pragma once
#include "pieces.h"

namespace cairn {
// Old places: temples, huts, wrecks, ruined portals and the rooms that monsters come from. How
// often there are any, where, and what lies in their chests is as in Java Edition 1.19. The
// buildings themselves are Cairn's own.

using Drawing = std::shared_ptr<const Canvas>;
template <class Draw>
Drawing drawn(int wide, int high, int deep, Draw draw, uint16_t with = KEEP) {
    auto canvas = std::make_shared<Canvas>(wide, high, deep, with);
    draw(*canvas);
    return canvas;
}

// Turns a place in front of the door along with the drawing.
inline Place before_the_door(const Piece &p, int in_front) {
    int x = p.plan->door, z = p.plan->deep - 1 + in_front;
    p.plan->turn(x, z, p.turns);
    return { p.x + x, 0, p.z + z, true };
}

// ---- In the desert --------------------------------------------------------

inline Drawing well_drawing() {
    static const Drawing well = drawn(7, 8, 7, [](Canvas &c) {
        // The rim is round, and the water stands three blocks deep in the middle.
        c.cellar = 3;
        c.door = 3;
        c.fill(1, 0, 1, 5, 3, 5, SANDSTONE);
        c.fill(1, 3, 0, 5, 3, 6, SMOOTH_SANDSTONE);
        c.fill(0, 3, 1, 6, 3, 5, SMOOTH_SANDSTONE);
        c.fill(2, 1, 2, 4, 2, 4, WATER);
        c.fill(2, 3, 2, 4, 3, 4, WATER_TOP);
        c.fill(0, 4, 0, 6, 7, 6, AIR);
        for (const int a : { 2, 4 }) for (const int side : { 1, 5 }) { c.put(a, 4, side, SANDSTONE_SLAB); c.put(side, 4, a, SANDSTONE_SLAB); }
        for (const int x : { 1, 5 }) for (const int z : { 1, 5 }) { c.put(x, 4, z, CUT_SANDSTONE); c.put(x, 5, z, SANDSTONE_WALL); }
        c.fill(1, 6, 1, 5, 6, 5, SMOOTH_SANDSTONE_SLAB);
        c.fill(2, 6, 2, 4, 6, 4, SMOOTH_SANDSTONE);
        c.put(3, 7, 3, CHISELED_SANDSTONE);
    });
    return well;
}
inline bool plan_well(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    const Rect r{ x + chance.roll(8), z + chance.roll(8), 7, 7 };
    const Lie lie = lie_of(squares, r);
    if (lie.high - lie.low > 2 || lie.wet > 0 || lie.open > 0 || !is_fresh(squares, r)) return false;
    out.add({ well_drawing(), r.x, lie.middle - 3, r.z, 0, Wear::NONE, SANDSTONE });
    out.place = before_the_door(out.pieces.back(), 2);
    return true;
}

// A temple of the sun: a hill of steps with a hall inside it, and far below a star in its floor the
// chamber with the treasure. Nothing but the pattern gives it away.
inline Drawing desert_temple_drawing() {
    static const Drawing temple = drawn(25, 32, 25, [](Canvas &c) {
        constexpr int FLOOR = 14, MIDDLE = 12;
        c.cellar = FLOOR;
        c.door = MIDDLE;
        // Four broad steps, each three blocks high and three narrower than the one below, and a shrine on top.
        for (int step = 0; step < 4; ++step) {
            const int low = 3 * step, high = 24 - low, y = FLOOR + 3 * step;
            c.fill(low, y, low, high, y + 2, high, SANDSTONE);
            c.walls(low, y + 2, low, high, y + 2, high, SMOOTH_SANDSTONE);
            c.walls(low, y + 1, low, high, y + 1, high, step % 2 == 0 ? CUT_SANDSTONE : ORANGE_TERRACOTTA);
            for (const int x : { low, high }) for (const int z : { low, high }) { c.put(x, y + 1, z, CHISELED_SANDSTONE); c.put(x, y + 3, z, SANDSTONE_WALL); }
        }
        c.fill(0, FLOOR, 0, 24, FLOOR, 24, SANDSTONE);
        // The hall. It gets narrower with every step, as the hill around it does.
        for (int y = 1; y <= 10; ++y) {
            const int edge = std::max(3 * (y / 3) + 2, 3 * ((y + 1) / 3) + 1);
            c.fill(edge, FLOOR + y, edge, 24 - edge, FLOOR + y, 24 - edge, AIR);
            if (y % 3 == 1) c.walls(edge - 1, FLOOR + y, edge - 1, 25 - edge, FLOOR + y, 25 - edge, y == 1 ? SMOOTH_SANDSTONE : CUT_SANDSTONE);
        }
        for (const int a : { 7, 17 }) for (const int b : { 7, 12, 17 }) for (const bool swapped : { false, true }) {
            const int x = swapped ? b : a, z = swapped ? a : b;
            c.fill(x, FLOOR + 1, z, x, FLOOR + 5, z, CUT_SANDSTONE);
            c.put(x, FLOOR + 1, z, CHISELED_SANDSTONE);
            c.put(x, FLOOR + 4, z, ORANGE_TERRACOTTA);
        }
        c.fill(MIDDLE, FLOOR + 10, MIDDLE, MIDDLE, FLOOR + 10, MIDDLE, CHISELED_SANDSTONE);
        // The star in the floor. Its blue heart lies over the shaft.
        for (int z = 6; z <= 18; ++z) for (int x = 6; x <= 18; ++x) {
            const int a = std::abs(x - MIDDLE), b = std::abs(z - MIDDLE), most = std::max(a, b), least = std::min(a, b);
            const bool ray = least == 0 || a == b, ring = a * a + b * b >= 14 && a * a + b * b <= 20;
            if (most <= 6 && (ray || ring)) c.put(x, FLOOR, z, most <= 1 ? BLUE_TERRACOTTA : ORANGE_TERRACOTTA);
        }
        c.put(MIDDLE, FLOOR, MIDDLE, BLUE_TERRACOTTA);
        // The way in, with steps up to it and two towers beside it.
        c.fill(11, FLOOR + 1, 18, 13, FLOOR + 3, 24, AIR);
        c.fill(11, FLOOR + 4, 18, 13, FLOOR + 4, 24, SMOOTH_SANDSTONE);
        for (const int x : { 9, 15 }) {
            c.fill(x - 1, FLOOR + 1, 21, x + 1, FLOOR + 8, 24, SANDSTONE);
            c.fill(x - 1, FLOOR + 6, 24, x + 1, FLOOR + 6, 24, ORANGE_TERRACOTTA);
            c.put(x, FLOOR + 6, 24, BLUE_TERRACOTTA);
            for (int n = -1; n <= 1; ++n) c.put(x + n, FLOOR + 9, 24, SMOOTH_SANDSTONE_SLAB);
            c.put(x, FLOOR + 9, 22, SANDSTONE_WALL);
            c.put(x, FLOOR + 10, 22, TORCH);
        }
        c.put(10, FLOOR + 3, 19, TORCH_SOUTH); // Somebody still looks after two of the lights.
        c.put(14, FLOOR + 3, 19, TORCH_SOUTH);
        c.fill(10, FLOOR + 3, 20, 10, FLOOR + 3, 20, SANDSTONE);
        c.fill(14, FLOOR + 3, 20, 14, FLOOR + 3, 20, SANDSTONE);
        // The shrine at the top, open to all sides.
        c.fill(9, FLOOR + 11, 9, 15, FLOOR + 11, 15, SMOOTH_SANDSTONE);
        c.fill(9, FLOOR + 12, 9, 15, FLOOR + 17, 15, KEEP);
        c.fill(10, FLOOR + 12, 10, 14, FLOOR + 14, 14, AIR);
        c.corners(10, FLOOR + 12, 10, 14, FLOOR + 14, 14, CUT_SANDSTONE);
        c.fill(10, FLOOR + 15, 10, 14, FLOOR + 15, 14, SMOOTH_SANDSTONE);
        c.fill(11, FLOOR + 16, 11, 13, FLOOR + 16, 13, SMOOTH_SANDSTONE_SLAB);
        c.put(MIDDLE, FLOOR + 16, MIDDLE, GOLD_BLOCK);
        c.put(MIDDLE, FLOOR + 12, MIDDLE, CHISELED_SANDSTONE);
        c.put(MIDDLE, FLOOR + 13, MIDDLE, SANDSTONE_SLAB);
        // The shaft and the chamber below.
        c.fill(8, 0, 8, 16, 5, 16, SANDSTONE);
        c.fill(MIDDLE - 1, 1, MIDDLE - 1, MIDDLE + 1, FLOOR - 1, MIDDLE + 1, AIR);
        c.walls(MIDDLE - 2, 1, MIDDLE - 2, MIDDLE + 2, FLOOR - 1, MIDDLE + 2, SANDSTONE);
        c.walls(MIDDLE - 2, 5, MIDDLE - 2, MIDDLE + 2, 5, MIDDLE + 2, CUT_SANDSTONE);
        c.fill(MIDDLE - 3, 1, MIDDLE - 3, MIDDLE + 3, 4, MIDDLE + 3, AIR);
        c.corners(MIDDLE - 3, 1, MIDDLE - 3, MIDDLE + 3, 4, MIDDLE + 3, CHISELED_SANDSTONE);
        c.corners(MIDDLE - 2, 4, MIDDLE - 2, MIDDLE + 2, 4, MIDDLE + 2, CUT_SANDSTONE);
        c.put(MIDDLE, 0, MIDDLE, BLUE_TERRACOTTA);
        for (int side = 0; side < 4; ++side) {
            const int dx = (side == 1) - (side == 0), dz = (side == 3) - (side == 2);
            c.put(MIDDLE + 3 * dx, 1, MIDDLE + 3 * dz, uint16_t(DESERT_TEMPLE_LOOT_WEST + (side ^ 1))); // Their fronts look to the middle.
            c.put(MIDDLE + dx, 0, MIDDLE + dz, ORANGE_TERRACOTTA);
            c.put(MIDDLE + 4 * dx, 2, MIDDLE + 4 * dz, CHISELED_SANDSTONE);
        }
    });
    return temple;
}
inline bool plan_desert_temple(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    const Rect r{ x, z, 25, 25 };
    const Lie lie = lie_of(squares, r);
    if (lie.wet > 60 || lie.open > 40 || lie.high - lie.low > 14 || !is_fresh(squares, r)) return false;
    const Drawing plan = desert_temple_drawing();
    const int turns = chance.roll(4), floor = std::max(lie.middle, SEA - 1);
    out.add({ plan, x, floor - plan->cellar, z, turns, Wear::NONE, SANDSTONE });
    out.place = before_the_door(out.pieces.back(), 3);
    return true;
}

// ---- In the jungle --------------------------------------------------------

// Two steps of old stone with a shrine on top. A ladder leads down through its floor into a hall with
// a chest at the end, and behind that wall lies a second one.
inline Drawing jungle_temple_drawing() {
    static const Drawing temple = drawn(17, 20, 22, [](Canvas &c) {
        constexpr int GROUND = 2;
        c.cellar = GROUND;
        c.door = 8;
        for (int step = 0; step < 2; ++step) {
            const int low = 1 + 2 * step, high = 16 - low, y = GROUND + 1 + 4 * step;
            c.fill(low, step == 0 ? 0 : y, low, high, y + 3, high, COBBLE);
            c.walls(low, y + 3, low, high, y + 3, high, STONE_BRICKS);
            c.corners(low, y, low, high, y + 3, high, STONE_BRICKS);
            for (const int x : { low, high }) for (const int z : { low, high }) { c.put(x, y + 4, z, COBBLE_WALL); }
        }
        const int top = GROUND + 9;
        // The shrine: pillars, a roof with four slopes, and an altar in front of the way down.
        c.fill(4, top, 4, 12, top + 7, 12, AIR);
        for (const int a : { 5, 8, 11 }) for (const int b : { 5, 11 }) for (const bool swapped : { false, true }) if (a != 8 || swapped || b == 5) {
            const int x = swapped ? b : a, z = swapped ? a : b;
            c.fill(x, top, z, x, top + 2, z, STONE_BRICKS);
            c.put(x, top + 2, z, CHISELED_STONE_BRICKS);
        }
        c.hipped(4, 12, top + 3, 4, 12, COBBLE_STAIRS_WEST, STONE_BRICKS);
        c.fill(5, top + 3, 5, 11, top + 3, 11, AIR);
        c.walls(5, top + 3, 5, 11, top + 3, 11, STONE_BRICKS);
        // Steps up from the south, three wide between two low walls.
        for (int n = 0; n < 8; ++n) {
            const int z = 21 - n, y = GROUND + 1 + n;
            if (n > 0) c.fill(6, GROUND + 1, z, 10, y - 1, z, COBBLE);
            c.fill(7, y, z, 9, y, z, Canvas::step(MOSSY_COBBLE_STAIRS_WEST, 2));
            c.fill(7, y + 1, z, 9, y + 3, z, AIR);
            for (const int x : { 6, 10 }) { c.put(x, y, z, COBBLE); c.put(x, y + 1, z, n % 3 == 0 ? COBBLE_WALL : COBBLE_SLAB); }
        }
        c.fill(7, top, 12, 9, top + 2, 13, AIR);
        // The way down and the hall.
        c.fill(4, GROUND + 1, 4, 12, GROUND + 3, 12, AIR);
        for (const int x : { 6, 10 }) for (const int z : { 6, 10 }) c.fill(x, GROUND + 1, z, x, GROUND + 3, z, STONE_BRICKS);
        c.fill(8, GROUND + 4, 9, 8, top - 1, 9, AIR);
        c.put(8, top - 1, 9, AIR);
        c.fill(8, GROUND + 1, 10, 8, GROUND + 8, 10, STONE_BRICKS);
        c.fill(8, GROUND + 1, 9, 8, top - 1, 9, LADDER_SOUTH);
        c.put(8, GROUND, 9, CHISELED_STONE_BRICKS);
        c.put(8, GROUND + 1, 4, JUNGLE_TEMPLE_LOOT_SOUTH);
        for (const int x : { 7, 9 }) { c.put(x, GROUND + 1, 4, STONE_BRICKS); c.put(x, GROUND + 2, 4, STONE_BRICK_SLAB); }
        c.put(5, GROUND + 3, 4, COBWEB);
        c.put(12, GROUND + 3, 7, COBWEB);
        c.put(4, GROUND + 3, 11, COBWEB);
        // The hidden cell lies to the west of the hall, two blocks deeper. One stone in the wall looks different.
        c.fill(2, GROUND - 1, 7, 2, GROUND + 2, 9, AIR);
        c.fill(2, GROUND - 2, 7, 2, GROUND - 2, 9, MOSSY_COBBLE);
        c.put(2, GROUND - 1, 7, JUNGLE_TEMPLE_LOOT_SOUTH);
        c.put(3, GROUND + 2, 8, CHISELED_STONE_BRICKS);
        // The jungle has come back.
        for (int z = 0; z < 22; ++z) for (int x = 0; x < 17; ++x) for (int y = GROUND + 1; y < 16; ++y) {
            if (c.get(x, y, z) != KEEP || hash_cell(77u, x >> 1, y >> 2, z >> 1) % 100 >= 38) continue;
            for (int side = 0; side < 4; ++side) {
                const uint16_t wall = c.get(x + (side == 1) - (side == 0), y, z + (side == 3) - (side == 2));
                if (wall == COBBLE || wall == STONE_BRICKS) { c.put(x, y, z, uint16_t(VINE_WEST + side)); break; }
            }
        }
    });
    return temple;
}
inline bool plan_jungle_temple(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    const Drawing plan = jungle_temple_drawing();
    Piece p{ plan, x, 0, z, chance.roll(4), Wear::MOSSY, MOSSY_COBBLE };
    const Lie lie = lie_of(squares, p.rect());
    if (lie.wet > 40 || lie.open > 20 || lie.high - lie.low > 14 || !is_fresh(squares, p.rect())) return false;
    p.y = std::max(lie.middle, SEA - 1) - plan->cellar;
    out.add(p);
    out.place = before_the_door(p, 2);
    return true;
}

// ---- In the snow ----------------------------------------------------------

inline Drawing igloo_drawing(bool cellar) {
    static const Drawing igloos[2] = { drawn(9, 6, 12, [](Canvas &c) {
        // A dome of blocks of snow: how far it reaches in each layer, squared, outside and inside.
        constexpr int OUTER[6] = { 18, 18, 18, 13, 6, 1 }, INNER[6] = { -1, 10, 10, 5, 1, -1 };
        for (int z = 0; z < 9; ++z) for (int x = 0; x < 9; ++x) for (int y = 0; y < 6; ++y) {
            const int away = (x - 4) * (x - 4) + (z - 4) * (z - 4);
            if (away <= OUTER[y]) c.put(x, y, z, away <= INNER[y] ? AIR : SNOW);
        }
        c.fill(3, 0, 8, 5, 0, 11, SNOW);
        c.fill(3, 1, 8, 5, 3, 11, SNOW);
        c.fill(4, 1, 7, 4, 2, 11, AIR);
        c.fill(3, 3, 11, 5, 3, 11, KEEP);
        c.put(4, 3, 11, SNOW);
        for (const int side : { 1, 7 }) { c.put(side, 2, 4, ICE); }
        c.put(4, 2, 1, ICE);
        // A home for one.
        c.set_bed(2, 1, 3, RED_BED_FOOT_WEST, 2);
        c.put(3, 1, 2, FURNACE_SOUTH);
        c.put(6, 1, 3, CRAFTING_TABLE);
        c.put(6, 1, 5, CHEST_WEST);
        c.put(2, 3, 5, KEEP);
        for (int z = 3; z <= 6; ++z) for (int x = 3; x <= 5; ++x) c.put(x, 1, z, (x + z) % 2 == 0 ? WHITE_CARPET : LIGHT_GREY_CARPET);
        c.put(6, 1, 5, AIR);
        c.put(5, 1, 2, LANTERN);
        c.door = 4;
    }), nullptr };
    static const Drawing with_cellar = [] {
        // The same above an old laboratory, at the end of a long ladder.
        constexpr int DEEP = 16;
        const Canvas &above = *igloos[0];
        auto canvas = std::make_shared<Canvas>(11, DEEP + 6, 13);
        Canvas &c = *canvas;
        for (int z = 0; z < 12; ++z) for (int x = 0; x < 9; ++x) for (int y = 0; y < 6; ++y) c.put(x + 1, DEEP + y, z + 1, above.get(x, y, z));
        c.cellar = DEEP;
        c.door = 5;
        c.walls(4, 4, 5, 6, DEEP - 1, 7, STONE_BRICKS);
        c.fill(5, 4, 6, 5, DEEP - 1, 6, LADDER_WEST);
        c.put(5, DEEP, 6, SPRUCE_TRAPDOOR_HUNG_WEST);
        c.fill(0, 0, 0, 10, 5, 12, STONE_BRICKS);
        c.fill(1, 1, 1, 9, 4, 11, AIR);
        c.fill(5, 1, 6, 5, 5, 6, LADDER_WEST);
        c.fill(4, 1, 6, 4, 5, 6, STONE_BRICKS);
        // Two cells that somebody has left in a hurry, and what they kept beside them.
        c.fill(1, 1, 4, 9, 4, 4, STONE_BRICKS);
        c.fill(5, 1, 1, 5, 4, 4, STONE_BRICKS);
        for (const int x : { 2, 7 }) { c.fill(x, 1, 4, x + 1, 3, 4, IRON_BARS); c.put(x + (x == 7), 1, 4, AIR); c.put(x + (x == 7), 2, 4, AIR); }
        c.put(1, 1, 1, HAY);
        c.put(9, 1, 1, COBWEB);
        c.put(8, 4, 2, COBWEB);
        c.put(1, 1, 10, IGLOO_LOOT_EAST);
        c.put(1, 1, 8, CRAFTING_TABLE);
        c.put(1, 1, 7, BOOKSHELF);
        c.put(1, 2, 7, BOOKSHELF);
        c.put(9, 1, 9, FURNACE_WEST);
        c.put(9, 1, 10, SPRUCE_SLAB_HUNG);
        c.put(9, 2, 10, RED_MUSHROOM);
        c.put(9, 1, 11, SPRUCE_SLAB_HUNG);
        c.put(3, 3, 11, TORCH_SOUTH);
        c.put(7, 3, 11, TORCH_SOUTH);
        c.put(5, 3, 5, TORCH_NORTH);
        return Drawing(canvas);
    }();
    return cellar ? with_cellar : igloos[0];
}
inline bool plan_igloo(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    Piece p{ igloo_drawing(chance.one_in(2)), x, 0, z, chance.roll(4), Wear::CRACKED, SNOW };
    const Lie lie = lie_of(squares, p.rect());
    if (lie.wet > 0 || lie.open > 0 || lie.high - lie.low > 6 || !is_fresh(squares, p.rect())) return false;
    p.y = lie.middle - p.plan->cellar;
    out.add(p);
    out.place = before_the_door(p, 2);
    return true;
}

// ---- In the swamp ---------------------------------------------------------

inline Drawing swamp_hut_drawing() {
    static const Drawing hut = drawn(9, 13, 12, [](Canvas &c) {
        // It stands on four trunks, and nobody has mended its roof for a long time.
        for (const int x : { 1, 7 }) for (const int z : { 1, 8 }) c.fill(x, 0, z, x, 7, z, DARK_OAK_WOOD);
        c.fill(1, 4, 1, 7, 4, 10, SPRUCE_PLANKS);
        c.fill(2, 5, 2, 6, 8, 7, AIR);
        c.walls(1, 5, 1, 7, 7, 8, SPRUCE_PLANKS);
        c.corners(1, 5, 1, 7, 7, 8, DARK_OAK_WOOD);
        c.gable_along_z(1, 8, 8, 0, 8, DARK_OAK_STAIRS_WEST, DARK_OAK_PLANKS, SPRUCE_PLANKS, 1);
        for (const int x : { 1, 7 }) { c.put(x, 6, 4, SPRUCE_FENCE); c.put(x, 6, 5, SPRUCE_FENCE); }
        c.put(4, 6, 1, SPRUCE_FENCE);
        c.set_door(4, 5, 8, SPRUCE_DOOR_LEFT_WEST, 3);
        // The porch, with a ladder down to the water.
        c.fill(2, 5, 9, 6, 7, 11, AIR);
        c.fill(1, 5, 10, 7, 5, 10, SPRUCE_FENCE);
        c.put(1, 5, 9, SPRUCE_FENCE);
        c.put(7, 5, 9, SPRUCE_FENCE);
        c.put(4, 5, 10, AIR);
        for (const int x : { 1, 7 }) { c.fill(x, 0, 10, x, 3, 10, SPRUCE_FENCE); c.fill(x, 6, 10, x, 7, 10, SPRUCE_FENCE); }
        c.fill(4, 1, 11, 4, 4, 11, LADDER_NORTH);
        c.fill(4, 0, 10, 4, 3, 10, SPRUCE_WOOD);
        // What somebody needs who brews strange things.
        c.put(2, 5, 2, CRAFTING_TABLE);
        c.put(3, 5, 2, SPRUCE_SLAB_HUNG);
        c.put(3, 6, 2, RED_MUSHROOM);
        c.put(5, 5, 2, SPRUCE_SLAB_HUNG);
        c.put(5, 6, 2, BROWN_MUSHROOM);
        c.put(6, 5, 2, BOOKSHELF);
        c.put(6, 6, 2, BOOKSHELF);
        c.set_bed(2, 5, 6, PURPLE_BED_FOOT_WEST, 2);
        c.put(6, 5, 7, FURNACE_WEST);
        c.put(2, 7, 7, COBWEB);
        c.put(6, 7, 3, COBWEB);
        c.fill(1, 8, 5, 7, 8, 5, DARK_OAK_WOOD_X);
        c.put(4, 7, 5, LANTERN_HUNG);
        c.put(2, 6, 10, LANTERN);
        c.door = 4;
    });
    return hut;
}
inline bool plan_swamp_hut(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    Piece p{ swamp_hut_drawing(), x, 0, z, chance.roll(4), Wear::NONE, AIR };
    const Lie lie = lie_of(squares, p.rect());
    if (lie.open > 0 || lie.high > SEA + 3 || lie.low < SEA - 9 || !is_fresh(squares, p.rect())) return false;
    p.y = std::max(lie.middle, SEA - 1) - 1;
    p.foundation = DARK_OAK_WOOD;
    out.add(p);
    out.place = before_the_door(p, 3);
    return true;
}

// ---- Under water ----------------------------------------------------------

// A ship of one kind of wood, whole or with one end broken off, and heeled over to a side. It is made
// of whole blocks only, because nothing else could stand in water without a bubble of air around it.
inline Drawing ship_drawing(uint16_t planks, uint16_t log, int lost, int heel, uint32_t rot) {
    constexpr int LONG = 27, HALF = 4, WIDE = 2 * HALF + 1 + 8, MIDDLE = WIDE / 2, HIGH = 17;
    return drawn(WIDE, HIGH, LONG, [&](Canvas &c) {
        const auto half_at = [&](int z) { return z < 5 ? (z + 1) * 4 / 5 : z > 23 ? HALF - 1 : HALF; }; // The bow lies to the north.
        const auto put = [&](int x, int y, int z, uint16_t block, int sound = 100) {
            if ((lost == 1 && z < 9 + int(hash_cell(rot, x, y) % 4)) || (lost == 2 && z > 17 - int(hash_cell(rot, x, y) % 4))) return;
            if (int(hash_cell(rot ^ 9u, x, y, z) % 100) >= sound) return;
            c.put(MIDDLE + x + heel * (y / 3), y, z, block);
        };
        for (int z = 0; z < LONG; ++z) {
            const int half = half_at(z);
            if (z > 1) put(0, 0, z, laid(log, 2));
            for (int y = 1; y <= 5; ++y) {
                const int out = std::max(0, half - (y == 1 ? 2 : y == 2 ? 1 : 0));
                for (const int side : { -1, 1 }) put(side * out, y, z, y == 4 ? laid(log, 2) : planks, 92);
                if (z == 0 || z == LONG - 1) for (int x = -out; x <= out; ++x) put(x, y, z, planks, 92);
                if (y == 1) for (int x = -out; x <= out; ++x) put(x, y, z, planks, 96);
            }
            // The deck, with a hatch in the middle, and a cabin at the stern.
            if (z > 0 && z < LONG - 1) for (int x = 1 - half; x < half; ++x) if (!(z >= 10 && z <= 12 && std::abs(x) < 2)) put(x, 4, z, planks, 84);
            if (z >= 20) for (int y = 5; y <= 8; ++y) {
                const bool is_end = z == 20 || z == LONG - 1;
                for (int x = -half; x <= half; ++x) {
                    const bool is_wall = std::abs(x) == half || is_end, is_gap = (z == 20 && x == 0 && y < 7) || (y == 6 && std::abs(x) == half && (z == 22 || z == 24));
                    if (y == 8 ? true : is_wall && !is_gap) put(x, y, z, y == 8 ? planks : (std::abs(x) == half && is_end) ? log : planks, 88);
                }
            }
        }
        const auto mast = [&](int z) { return 9 + int(hash_cell(rot, z, 1) % 8); };
        for (const int z : { 7, 16 }) for (int y = 2; y < mast(z); ++y) {
            put(0, y, z, log);
            if (y % 3 == 0) put(-heel, y, z, log); // Where it leans over, both halves touch.
        }
        if (mast(16) > 12) for (int x = -3 + int(rot % 3); x <= 3; ++x) if (x != 0) put(x, 11, 16, laid(log, 1));
        c.drop_what_floats(2);
        // The stores lie in the hold, and what was worth more in the cabin.
        put(1, 2, lost == 1 ? 14 : 9, SHIP_STORES_LOOT_WEST);
        put(-2, 5, 25, SHIP_TREASURE_LOOT_NORTH);
    });
}
inline bool plan_shipwreck(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    constexpr Block WOODS[5][2] = { { OAK_PLANKS, OAK_WOOD }, { SPRUCE_PLANKS, SPRUCE_WOOD }, { DARK_OAK_PLANKS, DARK_OAK_WOOD }, { JUNGLE_PLANKS, JUNGLE_WOOD }, { BIRCH_PLANKS, BIRCH_WOOD } };
    const Block *wood = WOODS[chance.roll(5)];
    const int lost = chance.roll(3), heel = chance.roll(3) - 1, turns = chance.roll(4);
    Piece p{ ship_drawing(wood[0], wood[1], lost, heel, uint32_t(chance.roll(1 << 20))), x, 0, z, turns, Wear::NONE, AIR };
    const Lie lie = lie_of(squares, p.rect());
    const bool on_land = !is_ocean(biome_of_land(squares, x + 8, z + 8));
    if (lie.high - lie.low > 12 || lie.open > 0 || (on_land ? lie.wet * 4 > p.wide() * p.deep() * 3 : lie.middle > SEA - 5) || !is_fresh(squares, p.rect())) return false;
    p.y = lie.middle - (on_land ? chance.from(1, 3) : chance.from(0, 1));
    out.add(p);
    out.place = { x + p.wide() / 2, 0, z + p.deep() / 2, true };
    return true;
}

// ---- Ruined portals -------------------------------------------------------

// Part of a frame of obsidian on ground from the Nether, with a chest that somebody has left behind.
// In dry places it sinks in, and in the jungle everything grows over it.
inline Drawing ruined_portal_drawing(Chance &chance, bool is_giant, bool is_overgrown) {
    const int inner = is_giant ? chance.from(4, 6) : chance.from(2, 3), high = is_giant ? chance.from(7, 9) : chance.from(3, 4);
    const int reach = is_giant ? 8 : 5, wide = 2 * reach + inner + 2, deep = 2 * reach + 1, middle = reach, sunk = 3;
    const uint32_t roll = uint32_t(chance.roll(1 << 20));
    return drawn(wide, high + sunk + 5, deep, [&](Canvas &c) {
        c.cellar = sunk;
        const int left = reach, right = reach + inner + 1, base = sunk;
        // The ground around it, torn at the edges.
        for (int z = 0; z < deep; ++z) for (int x = 0; x < wide; ++x) {
            const int dx = std::max({ left - x, x - right, 0 }), dz = std::abs(z - middle), away = dx * dx + dz * dz, luck = int(hash_cell(roll, x, z) % 100);
            const int edge = (reach - 1) * (reach - 1);
            if (away > edge || (away * 2 > edge && luck < 45)) continue;
            for (int y = std::max(0, away * sunk / edge); y <= sunk; ++y) c.put(x, y, z, hash_cell(roll ^ 1u, x, y, z) % 100 < 9 ? MAGMA : NETHER_ROCK);
            c.fill(x, sunk + 1, z, x, sunk + 2, z, AIR);
            if (luck >= 92 && away * 2 < edge && dz > 1) c.put(x, sunk, z, LAVA_TOP);
            else if (luck < 14 && dz > 0) c.put(x, sunk + 1, z, hash_cell(roll ^ 2u, x, z) % 3 == 0 ? STONE_BRICK_SLAB : NETHER_ROCK);
        }
        // A platform of bricks, and what is left of two pillars.
        for (int x = left - 1; x <= right + 1; ++x) for (int z = middle - 1; z <= middle + 1; ++z) if (hash_cell(roll ^ 3u, x, z) % 100 < 72) c.put(x, base, z, STONE_BRICKS);
        for (const int x : { left - 2, right + 2 }) {
            const int tall = 1 + int(hash_cell(roll ^ 4u, x, 0) % 4);
            c.fill(x, base, middle, x, base + tall, middle, STONE_BRICKS);
            c.put(x, base + tall + 1, middle, tall > 2 ? STONE_BRICK_WALL : STONE_BRICK_SLAB);
        }
        // The frame. It has crumbled from the top: one of its sides at least, and what lay on that.
        c.fill(left, base + 1, middle, right, base + high + 1, middle, AIR);
        const int whole = chance.roll(4); // Which sides still stand: 0 both, 1 the left one, 2 the right one, 3 neither.
        const int left_side = whole < 2 ? high + 1 : chance.from(1, high - 1), right_side = whole == 0 || whole == 2 ? high + 1 : chance.from(1, high - 1);
        c.fill(left, base + 1, middle, left, base + left_side, middle, OBSIDIAN);
        c.fill(right, base + 1, middle, right, base + right_side, middle, OBSIDIAN);
        if (left_side > high) c.fill(left, base + high + 1, middle, left + chance.roll(inner), base + high + 1, middle, OBSIDIAN);
        if (right_side > high) c.fill(right - chance.roll(inner), base + high + 1, middle, right, base + high + 1, middle, OBSIDIAN);
        for (int x = left; x <= right; ++x) if (chance.roll(100) >= 12) c.put(x, base, middle, OBSIDIAN);
        // Gold shines from it now and then.
        for (int n = chance.from(0, is_giant ? 4 : 2); n > 0; --n) c.put(chance.from(left - 1, right + 1), base + 1, middle + (chance.one_in(2) ? 1 : -1), GOLD_BLOCK);
        const int side = chance.one_in(2) ? 1 : -1, at = chance.from(left, right);
        c.put(at, base + 1, middle + 2 * side, uint16_t(side > 0 ? RUINED_PORTAL_LOOT_SOUTH : RUINED_PORTAL_LOOT_NORTH));
        c.put(at, base, middle + 2 * side, NETHER_ROCK);
        c.put(at, base + 2, middle + 2 * side, AIR);
        if (is_overgrown) for (int z = 0; z < deep; ++z) for (int x = 0; x < wide; ++x) for (int y = sunk + 1; y < c.high; ++y) {
            if (c.get(x, y, z) != KEEP || hash_cell(roll ^ 6u, x, y >> 2, z) % 100 >= 45) continue;
            for (int way = 0; way < 4; ++way) if (const uint16_t wall = c.get(x + (way == 1) - (way == 0), y, z + (way == 3) - (way == 2)); wall == OBSIDIAN || wall == STONE_BRICKS) { c.put(x, y, z, uint16_t(VINE_WEST + way)); break; }
        }
    });
}
inline bool plan_ruined_portal(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    const Biome b = biome_of_land(squares, x + 8, z + 8);
    const bool is_jungle = b == JUNGLE || b == SPARSE_JUNGLE || b == BAMBOO_JUNGLE;
    const bool is_giant = chance.roll(100) < 5;
    Piece p{ ruined_portal_drawing(chance, is_giant, is_jungle || is_swamp(b)), x, 0, z, chance.roll(4), Wear::RUINED, AIR };
    const Lie lie = lie_of(squares, p.rect());
    if (lie.open > 6 || lie.high - lie.low > 12 || !is_fresh(squares, p.rect())) return false;
    p.y = lie.middle - p.plan->cellar - (b == DESERT ? chance.from(1, 3) : 0);
    p.foundation = NETHER_ROCK;
    out.add(p);
    out.place = { x + p.wide() / 2, 0, z + p.deep() + 1, true };
    return true;
}

// ---- Under the ground -----------------------------------------------------

// Rooms with a cage in the middle that monsters come out of. By the rule of Java Edition one stays where it
// has a firm floor and ceiling and between one and five ways in. There fourteen places are tried in every
// square of land, wherever they are. Caves are wider here, so that this would hardly ever succeed.
// Therefore the places that are tried lie beside caves.
inline bool plan_monster_rooms(SquareCache &squares, int x, int z, Chance &chance, Structure &out) {
    constexpr int TRIES = 22;
    out.on_surface = false;
    for (int n = 0; n < TRIES; ++n) {
        const int cave_x = x + chance.roll(16), cave_z = z + chance.roll(16), which = chance.roll(HOLLOWS);
        const int side = chance.roll(4), off = chance.from(3, 7), along = chance.from(-3, 3);
        const int half_x = chance.from(2, 3), half_z = chance.from(2, 3); // Of the room inside, beside its middle.
        const Square &s = squares.around(cave_x, cave_z);
        const Span hollow = s.hollows[which][(cave_z - s.z) * Square::SIZE + cave_x - s.x];
        const int px = cave_x + (side == 0 ? -off : side == 1 ? off : along), pz = cave_z + (side == 2 ? -off : side == 3 ? off : along), py = hollow.floor;
        if (!hollow.is_open() || py < WORLD_BOTTOM + 6 || py + 6 > top_of(squares, px, pz)) continue;
        const Rect r{ px - half_x - 1, pz - half_z - 1, 2 * half_x + 3, 2 * half_z + 3 };
        int ways = 0;
        bool firm = true;
        for (int k = r.z; k < r.z + r.deep && firm; ++k) for (int i = r.x; i < r.x + r.wide && firm; ++i) {
            const bool is_wall = i == r.x || k == r.z || i == r.x + r.wide - 1 || k == r.z + r.deep - 1;
            firm = py + 6 <= top_of(squares, i, k) && !is_open(squares, i, py - 1, k) && !is_open(squares, i, py + 4, k);
            ways += firm && is_wall && is_open(squares, i, py, k) && is_open(squares, i, py + 1, k);
        }
        if (!firm || ways < 1 || ways > 5 || !is_fresh(squares, r)) continue;
        constexpr Block CAGES[4] = { ZOMBIE_CAGE, ZOMBIE_CAGE, SKELETON_CAGE, SPIDER_CAGE };
        const Block cage = CAGES[chance.roll(4)];
        out.add({ drawn(r.wide, 6, r.deep, [&](Canvas &c) {
            for (int k = 0; k < c.deep; ++k) for (int i = 0; i < c.wide; ++i) for (int y = 0; y < 5; ++y) {
                const bool is_wall = i == 0 || k == 0 || i == c.wide - 1 || k == c.deep - 1;
                if (!is_wall && y > 0) c.put(i, y, k, AIR);
                else if (!is_open(squares, r.x + i, py - 1 + y, r.z + k)) c.put(i, y, k, y == 0 && chance.roll(4) != 0 ? MOSSY_COBBLE : COBBLE);
            }
            const int mx = half_x + 1, mz = half_z + 1;
            c.put(mx, 1, mz, cage);
            for (int chest = 0; chest < 2; ++chest) for (int attempt = 0; attempt < 3; ++attempt) {
                const int i = 1 + chance.roll(2 * half_x + 1), k = 1 + chance.roll(2 * half_z + 1);
                if (c.get(i, 1, k) != AIR) continue;
                int walls = 0, wall = 0;
                for (int way = 0; way < 4; ++way) if (c.get(i + (way == 1) - (way == 0), 1, k + (way == 3) - (way == 2)) == COBBLE) { ++walls; wall = way; }
                if (walls != 1) continue;
                c.put(i, 1, k, uint16_t(DUNGEON_LOOT_WEST + (wall ^ 1)));
                break;
            }
        }), r.x, py - 1, r.z });
        if (!out.place.found) out.place = { px, py, pz + 1, true };
    }
    return !out.pieces.empty();
}
} // namespace cairn
