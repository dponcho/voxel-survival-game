#pragma once
#include "ruins.h"

namespace cairn {
// The houses of villages. There are five kinds of villages, by the biome they stand in, and each builds
// in its own way: half-timbered houses on the plains, flat roofs and white walls in the desert, acacia
// and clay in the savanna, cabins of whole trunks in the taiga, and steep roofs in the snow.
// All of it is Cairn's own.
enum VillageKind : uint8_t { PLAINS_VILLAGE, DESERT_VILLAGE, SAVANNA_VILLAGE, TAIGA_VILLAGE, SNOWY_VILLAGE, VILLAGE_KINDS };
struct Style {
    uint16_t post, wall, base, base_slab, floor, stairs, slab, ridge, gable, door, fence, gate, trapdoor;
    uint16_t path, loot, trim;
};
inline constexpr Style STYLES[VILLAGE_KINDS] = {
    { OAK_WOOD, WHITE_TERRACOTTA, COBBLE, COBBLE_SLAB, OAK_PLANKS, SPRUCE_STAIRS_WEST, SPRUCE_SLAB, SPRUCE_PLANKS, OAK_PLANKS, OAK_DOOR_LEFT_WEST, OAK_FENCE, OAK_GATE_WEST, SPRUCE_TRAPDOOR_WEST,
        TRODDEN_PATH, PLAINS_HOUSE_LOOT_WEST, OAK_PLANKS },
    { CUT_SANDSTONE, SMOOTH_SANDSTONE, SANDSTONE, SANDSTONE_SLAB, SMOOTH_SANDSTONE, SMOOTH_SANDSTONE_STAIRS_WEST, SMOOTH_SANDSTONE_SLAB, SMOOTH_SANDSTONE, SMOOTH_SANDSTONE, ACACIA_DOOR_LEFT_WEST, BIRCH_FENCE, BIRCH_GATE_WEST, ACACIA_TRAPDOOR_WEST,
        SMOOTH_SANDSTONE, DESERT_HOUSE_LOOT_WEST, ORANGE_TERRACOTTA },
    { ACACIA_WOOD, YELLOW_TERRACOTTA, TERRACOTTA, ACACIA_SLAB, ACACIA_PLANKS, ACACIA_STAIRS_WEST, ACACIA_SLAB, ACACIA_PLANKS, ORANGE_TERRACOTTA, ACACIA_DOOR_LEFT_WEST, ACACIA_FENCE, ACACIA_GATE_WEST, ACACIA_TRAPDOOR_WEST,
        TRODDEN_PATH, SAVANNA_HOUSE_LOOT_WEST, RED_TERRACOTTA },
    { SPRUCE_WOOD, SPRUCE_WOOD, COBBLE, COBBLE_SLAB, SPRUCE_PLANKS, DARK_OAK_STAIRS_WEST, DARK_OAK_SLAB, DARK_OAK_PLANKS, SPRUCE_PLANKS, SPRUCE_DOOR_LEFT_WEST, SPRUCE_FENCE, SPRUCE_GATE_WEST, SPRUCE_TRAPDOOR_WEST,
        TRODDEN_PATH, TAIGA_HOUSE_LOOT_WEST, SPRUCE_PLANKS },
    { DARK_OAK_WOOD, SPRUCE_PLANKS, STONE_BRICKS, STONE_BRICK_SLAB, SPRUCE_PLANKS, COBBLED_DEEPSLATE_STAIRS_WEST, COBBLED_DEEPSLATE_SLAB, COBBLED_DEEPSLATE, SPRUCE_PLANKS, SPRUCE_DOOR_LEFT_WEST, SPRUCE_FENCE, SPRUCE_GATE_WEST, SPRUCE_TRAPDOOR_WEST,
        TRODDEN_PATH, SNOWY_HOUSE_LOOT_WEST, LIGHT_BLUE_TERRACOTTA },
};

// Draws houses in one of these ways. The ground floor is the lowest layer, and the walls stand on it.
class House {
public:
    House(Canvas &canvas, VillageKind village, uint32_t luck) : c(canvas), kind(village), s(STYLES[village]), roll(luck) {}
    Canvas &c;
    const VillageKind kind;
    const Style &s;
    const uint32_t roll;

    uint16_t beam(int way) const { return kind == DESERT_VILLAGE ? s.post : laid(s.post, way); }
    // Four walls on a floor. They are "high" blocks high.
    void room(int x0, int z0, int x1, int z1, int high, int y = 0) {
        c.fill(x0, y, z0, x1, y, z1, s.base);
        c.fill(x0 + 1, y, z0 + 1, x1 - 1, y, z1 - 1, s.floor);
        c.fill(x0 + 1, y + 1, z0 + 1, x1 - 1, y + high, z1 - 1, AIR);
        if (kind == TAIGA_VILLAGE) { // Whole trunks on each other.
            c.fill(x0, y + 1, z0, x1, y + high, z0, laid(s.wall, 1));
            c.fill(x0, y + 1, z1, x1, y + high, z1, laid(s.wall, 1));
            c.fill(x0, y + 1, z0 + 1, x0, y + high, z1 - 1, laid(s.wall, 2));
            c.fill(x1, y + 1, z0 + 1, x1, y + high, z1 - 1, laid(s.wall, 2));
            for (int up = 2; up <= high; up += 2) c.corners(x0, y + up, z0, x1, y + up, z1, laid(s.wall, 2)); // Their ends cross in the corners.
            c.walls(x0, y + 1, z0, x1, y + 1, z1, s.base);
            return;
        }
        // In the desert one house is plastered and the next one is not, and each has a band of its own colour.
        constexpr Block BANDS[4] = { ORANGE_TERRACOTTA, CUT_SANDSTONE, LIGHT_BLUE_TERRACOTTA, RED_TERRACOTTA };
        c.walls(x0, y + 1, z0, x1, y + high, z1, kind == DESERT_VILLAGE && roll % 3 == 0 ? uint16_t(WHITE_TERRACOTTA) : s.wall);
        if (kind == SNOWY_VILLAGE || kind == PLAINS_VILLAGE) c.walls(x0, y + 1, z0, x1, y + 1, z1, s.base);
        if (kind == SAVANNA_VILLAGE) c.walls(x0, y + 1, z0, x1, y + 1, z1, s.trim);
        if (kind == DESERT_VILLAGE) c.walls(x0, y + high, z0, x1, y + high, z1, BANDS[(roll >> 4) % 4]);
        else {
            c.fill(x0, y + high, z0, x1, y + high, z0, beam(1));
            c.fill(x0, y + high, z1, x1, y + high, z1, beam(1));
            c.fill(x0, y + high, z0, x0, y + high, z1, beam(2));
            c.fill(x1, y + high, z0, x1, y + high, z1, beam(2));
        }
        c.corners(x0, y + 1, z0, x1, y + high, z1, s.post);
    }
    // The roof over such a room, whose walls end at this height.
    void roof(int x0, int z0, int x1, int z1, int top) {
        const int wide = x1 - x0, deep = z1 - z0;
        switch (kind) {
            case DESERT_VILLAGE: {
                c.fill(x0, top + 1, z0, x1, top + 1, z1, SMOOTH_SANDSTONE);
                for (int x = x0; x <= x1; ++x) for (const int z : { z0, z1 }) c.put(x, top + 2, z, (x - x0) % 2 == 0 ? SANDSTONE_WALL : SANDSTONE_SLAB);
                for (int z = z0; z <= z1; ++z) for (const int x : { x0, x1 }) c.put(x, top + 2, z, (z - z0) % 2 == 0 ? SANDSTONE_WALL : SANDSTONE_SLAB);
                c.fill(x0 + 1, top + 2, z0 + 1, x1 - 1, top + 3, z1 - 1, AIR);
                c.corners(x0, top + 2, z0, x1, top + 2, z1, CUT_SANDSTONE);
                break;
            }
            case SAVANNA_VILLAGE: {
                c.hipped(x0 - 1, x1 + 1, top, z0 - 1, z1 + 1, s.stairs, s.ridge);
                walls_again(x0, z0, x1, z1, top);
                break;
            }
            case TAIGA_VILLAGE: case SNOWY_VILLAGE:
                if (std::min(wide, deep) <= 6) { steep(x0, z0, x1, z1, top, wide >= deep); break; }
                [[fallthrough]];
            default:
                if (wide >= deep) c.gable_along_x(x0, x1, top, z0 - 1, z1 + 1, s.stairs, s.ridge, s.gable, 1);
                else c.gable_along_z(z0, z1, top, x0 - 1, x1 + 1, s.stairs, s.ridge, s.gable, 1);
                walls_again(x0, z0, x1, z1, top);
        }
    }
    void door(int x, int z, int side, int y = 0) {
        c.set_door(x, y + 1, z, s.door, side);
        c.put(x, y, z, s.base);
    }
    void window(int x, int y, int z) { c.put(x, y, z, GLASS_PANE); }
    // Shutters beside a window on the south or the north side.
    void shutters(int x, int y, int z, bool south) {
        for (const int side : { -1, 1 }) c.put(x + side, y, z + (south ? 1 : -1), uint16_t(s.trapdoor + 4 + (south ? 2 : 3)));
    }
    void lamp_on_wall(int x, int y, int z, int wall) { c.put(x, y, z, uint16_t(TORCH_WEST + wall)); }
    // Somebody sleeps here.
    void bed(int x, int z, int side, int y = 1, int colour = -1) {
        const int hue = colour >= 0 ? colour : int(hash_cell(roll, x, y, z) % COLOURS);
        c.set_bed(x, y, z, uint16_t(WHITE_BED_FOOT_WEST + 8 * hue), side);
        if (y == 1) somebody(x, z);
    }
    // Where somebody spends the night. Nobody climbs ladders, so that has to be downstairs.
    void somebody(int x, int z) { c.spots.push_back({ x, 1, z, uint8_t(Dweller::VILLAGER), 0 }); }
    void table(int x, int z, int y = 1) { c.put(x, y, z, s.fence); c.put(x, y + 1, z, kind == DESERT_VILLAGE ? WHITE_CARPET : BROWN_CARPET); }
    // The back of a chair is on that side.
    void chair(int x, int z, int side, int y = 1) { c.put(x, y, z, Canvas::step(kind == DESERT_VILLAGE ? uint16_t(SANDSTONE_STAIRS_WEST) : uint16_t(first_form(s.floor == ACACIA_PLANKS ? ACACIA_STAIRS_WEST : s.floor == OAK_PLANKS ? OAK_STAIRS_WEST : SPRUCE_STAIRS_WEST)), side)); }
    void chest(int x, int z, uint16_t loot, int front, int y = 1) { c.put(x, y, z, uint16_t(loot + front)); }
    void rug(int x0, int z0, int x1, int z1, int colour, int y = 1) {
        for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) if (c.get(x, y, z) == AIR) c.put(x, y, z, uint16_t(WHITE_CARPET + colour));
    }

private:
    // A roof reaches into the walls below it. This sets what belongs there back.
    void walls_again(int x0, int z0, int x1, int z1, int top) {
        const uint16_t along_x = kind == TAIGA_VILLAGE ? laid(s.wall, 1) : beam(1), along_z = kind == TAIGA_VILLAGE ? laid(s.wall, 2) : beam(2);
        c.fill(x0, top, z0, x1, top, z0, along_x);
        c.fill(x0, top, z1, x1, top, z1, along_x);
        c.fill(x0, top, z0 + 1, x0, top, z1 - 1, along_z);
        c.fill(x1, top, z0 + 1, x1, top, z1 - 1, along_z);
        if (kind != TAIGA_VILLAGE) c.corners(x0, top, z0, x1, top, z1, s.post);
        c.fill(x0 + 1, top, z0 + 1, x1 - 1, top, z1 - 1, AIR);
    }
    // Two blocks up for every one inwards. Snow does not stay on such a roof.
    void steep(int x0, int z0, int x1, int z1, int top, bool along_x) {
        const int a0 = along_x ? z0 : x0, a1 = along_x ? z1 : x1, b0 = along_x ? x0 : z0, b1 = along_x ? x1 : z1;
        const auto line = [&](int a, int y, uint16_t block, int from, int to) { for (int b = from; b <= to; ++b) along_x ? c.put(b, y, a, block) : c.put(a, y, b, block); };
        const uint16_t up = Canvas::step(s.stairs, along_x ? 3 : 1), down = Canvas::step(s.stairs, along_x ? 2 : 0);
        line(a0 - 1, top, up, b0 - 1, b1 + 1);
        line(a1 + 1, top, down, b0 - 1, b1 + 1);
        for (int n = 0; a0 + n <= a1 - n; ++n) {
            const int y = top + 1 + 2 * n, left = a0 + n, right = a1 - n;
            if (left == right) { line(left, y, s.ridge, b0 - 1, b1 + 1); line(left, y + 1, s.slab, b0 - 1, b1 + 1); break; }
            for (int a = left + 1; a < right; ++a) for (int j = y; j <= y + 1; ++j) { line(a, j, AIR, b0 + 1, b1 - 1); line(a, j, s.gable, b0, b0); line(a, j, s.gable, b1, b1); }
            line(left, y, s.ridge, b0 - 1, b1 + 1);
            line(right, y, s.ridge, b0 - 1, b1 + 1);
            line(left, y + 1, up, b0 - 1, b1 + 1);
            line(right, y + 1, down, b0 - 1, b1 + 1);
        }
    }
};

// ---- What a village has. "Look" is a random number that decides about details.
enum HouseKind : uint8_t { COTTAGE, HOUSE, LONG_HOUSE, TOWER_HOUSE, SMITHY, LIBRARY, CHAPEL, SHOP, FARM, PEN, HOUSE_KINDS };
struct HouseSize { int wide, high, deep; };
inline constexpr HouseSize HOUSE_SIZES[HOUSE_KINDS] = { { 9, 14, 9 }, { 11, 12, 10 }, { 14, 12, 11 }, { 9, 18, 10 }, { 13, 11, 10 }, { 13, 12, 10 }, { 11, 19, 15 }, { 9, 14, 10 }, { 11, 4, 9 }, { 11, 4, 9 } };

inline void draw_cottage(House &h) {
    // One room for one. The canvas has a rim of one block all around for the eaves.
    h.room(1, 1, 7, 7, 3);
    h.roof(1, 1, 7, 7, 3);
    h.door(4, 7, 3);
    for (const int x : { 2, 6 }) h.window(x, 2, 7);
    h.window(4, 2, 1);
    h.shutters(4, 2, 1, false);
    h.window(1, 2, 4);
    h.window(7, 2, 4);
    h.bed(2, 3, 2);
    h.chest(6, 2, h.s.loot, 0);
    h.table(6, 5);
    h.chair(6, 6, 3);
    h.c.put(2, 1, 6, h.kind == DESERT_VILLAGE ? uint16_t(CACTUS) : uint16_t(CRAFTING_TABLE));
    if (h.kind == DESERT_VILLAGE) { h.c.put(2, 0, 6, SAND); h.c.put(2, 1, 6, AIR); h.c.put(2, 1, 6, DEAD_BUSH); }
    h.rug(3, 3, 5, 5, int(h.roll % COLOURS));
    h.lamp_on_wall(4, 3, 6, 3);
    h.lamp_on_wall(5, 2, 8, 2);
    h.c.door = 4;
}
inline void draw_house(House &h) {
    h.room(1, 1, 9, 8, 3);
    h.roof(1, 1, 9, 8, 3);
    h.door(5, 8, 3);
    for (const int x : { 3, 7 }) { h.window(x, 2, 8); h.window(x, 2, 1); h.shutters(x, 2, 1, false); }
    for (const int z : { 3, 6 }) { h.window(1, 2, z); h.window(9, 2, z); }
    // Two beds behind a wall, and a kitchen on the other side.
    h.c.fill(4, 1, 2, 4, 3, 4, h.s.trim);
    h.bed(2, 3, 2);
    h.bed(3, 3, 2);
    h.chest(2, 7, h.s.loot, 1);
    h.c.put(8, 1, 2, FURNACE_SOUTH);
    h.c.put(7, 1, 2, CRAFTING_TABLE);
    h.c.put(8, 1, 3, h.kind == SNOWY_VILLAGE || h.kind == TAIGA_VILLAGE ? uint16_t(SPRUCE_SLAB_HUNG) : uint16_t(OAK_SLAB_HUNG));
    h.table(7, 6);
    h.chair(6, 6, 0);
    h.chair(8, 6, 1);
    h.rug(4, 5, 5, 6, int(h.roll % COLOURS));
    h.lamp_on_wall(5, 3, 4, 0);
    h.lamp_on_wall(8, 3, 7, 3);
    h.lamp_on_wall(4, 2, 9, 2);
    if (h.kind != DESERT_VILLAGE) { h.c.fill(9, 1, 2, 9, 7, 2, h.s.base); h.c.put(9, 8, 2, h.s.base); h.c.put(9, 9, 2, h.kind == SNOWY_VILLAGE ? uint16_t(STONE_BRICK_SLAB) : uint16_t(COBBLE_SLAB)); }
    h.c.door = 5;
}
inline void draw_long_house(House &h) {
    // Two wings at a right angle, with a sheltered corner between them.
    h.room(7, 1, 12, 9, 3);
    h.roof(7, 1, 12, 9, 3);
    h.room(1, 1, 8, 6, 3);
    h.roof(1, 1, 8, 6, 3);
    h.c.fill(8, 1, 2, 8, 2, 5, AIR);
    h.c.fill(8, 0, 2, 8, 0, 5, h.s.floor);
    h.c.fill(7, 1, 2, 7, 2, 5, AIR);
    h.c.fill(8, 3, 2, 8, 3, 5, AIR);
    h.door(4, 6, 3);
    for (const int x : { 2, 6 }) h.window(x, 2, 6);
    for (const int x : { 3, 5, 9, 10 }) h.window(x, 2, 1);
    h.window(1, 2, 3);
    h.window(1, 2, 4);
    for (const int z : { 4, 7 }) h.window(12, 2, z);
    for (const int x : { 9, 10 }) h.window(x, 2, 9);
    h.bed(9, 3, 2);
    h.bed(11, 3, 2);
    h.bed(11, 7, 3);
    h.chest(8, 7, h.s.loot, 1);
    h.c.put(8, 1, 8, BOOKSHELF);
    h.c.put(8, 2, 8, BOOKSHELF);
    h.c.put(2, 1, 2, FURNACE_SOUTH);
    h.c.put(3, 1, 2, CRAFTING_TABLE);
    h.table(6, 4);
    h.chair(5, 4, 0);
    h.chair(6, 3, 2);
    h.rug(3, 3, 5, 5, int(h.roll % COLOURS));
    h.lamp_on_wall(4, 3, 2, 2);
    h.lamp_on_wall(9, 3, 8, 3);
    h.lamp_on_wall(5, 2, 7, 2);
    // A garden in the corner.
    if (h.kind != DESERT_VILLAGE) {
        h.c.fill(1, 1, 9, 5, 1, 9, h.s.fence);
        h.c.fill(1, 1, 7, 1, 1, 9, h.s.fence);
        h.c.put(4, 1, 9, uint16_t(h.s.gate + 3));
        constexpr Block FLOWERS[8] = { POPPY, DANDELION, CORNFLOWER, DAISY, RED_TULIP, ALLIUM, BLUET, PINK_TULIP };
        for (const int x : { 2, 3 }) for (const int z : { 7, 8 }) { h.c.put(x, 0, z, h.kind == SNOWY_VILLAGE ? SOIL : TURF); h.c.put(x, 1, z, h.kind == TAIGA_VILLAGE ? uint16_t(SWEET_BERRIES) : uint16_t(FLOWERS[hash_cell(h.roll, x, z) % 8])); }
    } else for (const int x : { 2, 3 }) { h.c.put(x, 0, 8, SAND); h.c.put(x, 1, 8, CACTUS); if (x == 2) h.c.put(x, 2, 8, CACTUS); else h.c.put(x, 1, 8, DEAD_BUSH); }
    h.c.door = 4;
}
inline void draw_tower_house(House &h) {
    // Two floors, joined by a ladder.
    h.room(1, 2, 7, 8, 7);
    h.roof(1, 2, 7, 8, 7);
    h.c.fill(2, 4, 3, 6, 4, 7, h.s.floor);
    if (h.kind != TAIGA_VILLAGE) {
        h.c.fill(1, 4, 2, 7, 4, 2, h.beam(1));
        h.c.fill(1, 4, 8, 7, 4, 8, h.beam(1));
        h.c.fill(1, 4, 2, 1, 4, 8, h.beam(2));
        h.c.fill(7, 4, 2, 7, 4, 8, h.beam(2));
        h.c.corners(1, 1, 2, 7, 7, 8, h.s.post);
    }
    h.c.fill(6, 1, 3, 6, 4, 3, LADDER_NORTH);
    h.c.put(6, 5, 3, AIR);
    h.door(4, 8, 3);
    for (const int y : { 2, 6 }) {
        for (const int x : { 2, 6 }) if (y == 6 || x != 4) h.window(x, y, 8);
        h.window(4, y, 2);
        h.window(1, y, 5);
        h.window(7, y, 5);
    }
    h.shutters(4, 6, 2, false);
    h.c.put(2, 1, 3, FURNACE_SOUTH);
    h.c.put(3, 1, 3, CRAFTING_TABLE);
    h.table(2, 6);
    h.chair(2, 5, 2);
    h.chair(2, 7, 3);
    h.lamp_on_wall(5, 2, 7, 3);
    h.bed(2, 4, 2, 5);
    h.bed(4, 4, 2, 5);
    h.somebody(4, 5);
    h.somebody(5, 6);
    h.chest(6, 7, h.s.loot, 0, 5);
    h.c.put(2, 5, 7, BOOKSHELF);
    h.rug(3, 5, 5, 6, int(h.roll % COLOURS), 5);
    h.lamp_on_wall(4, 7, 7, 3);
    h.lamp_on_wall(5, 2, 9, 2);
    h.c.door = 4;
}
inline void draw_smithy(House &h) {
    // A workshop with a forge under a roof on posts, and the smith's room beside it.
    Canvas &c = h.c;
    const bool desert = h.kind == DESERT_VILLAGE;
    const uint16_t stone = desert ? uint16_t(SANDSTONE) : h.kind == SAVANNA_VILLAGE ? uint16_t(TERRACOTTA) : h.kind == SNOWY_VILLAGE ? uint16_t(STONE_BRICKS) : uint16_t(COBBLE);
    c.fill(1, 0, 1, 11, 0, 8, stone);
    h.room(1, 1, 5, 6, 3);
    h.door(5, 4, 1);
    h.window(3, 2, 6);
    h.window(1, 2, 3);
    h.window(3, 2, 1);
    c.fill(6, 1, 1, 11, 4, 8, AIR);
    c.fill(1, 1, 7, 5, 4, 8, AIR);
    c.fill(6, 1, 1, 11, 3, 1, stone);
    c.fill(11, 1, 1, 11, 1, 5, stone);
    for (const int x : { 6, 11 }) c.fill(x, 1, 8, x, 3, 8, h.s.fence);
    c.fill(1, 1, 8, 1, 3, 8, h.s.fence);
    c.fill(11, 2, 5, 11, 3, 5, h.s.fence);
    c.fill(0, 4, 0, 12, 4, 9, h.s.slab);
    c.fill(2, 4, 2, 10, 4, 7, h.s.ridge);
    c.fill(4, 5, 3, 8, 5, 6, h.s.slab);
    // The forge: a basin of lava behind bars, with its chimney.
    c.fill(8, 1, 2, 10, 1, 4, stone);
    c.fill(9, 0, 3, 9, 0, 3, stone);
    c.put(9, 1, 3, LAVA_TOP);
    c.put(9, 1, 2, LAVA_TOP);
    c.fill(8, 2, 2, 8, 3, 2, stone);
    c.fill(10, 2, 2, 10, 3, 2, stone);
    c.fill(9, 2, 4, 9, 2, 4, IRON_BARS);
    c.fill(8, 2, 3, 8, 2, 4, IRON_BARS);
    c.fill(10, 2, 3, 10, 2, 4, IRON_BARS);
    c.fill(8, 4, 1, 10, 7, 3, stone);
    c.fill(9, 4, 2, 9, 7, 2, AIR);
    c.fill(8, 8, 1, 10, 8, 3, desert ? uint16_t(SANDSTONE_SLAB) : uint16_t(h.s.base_slab));
    c.put(9, 8, 2, AIR);
    c.put(10, 1, 6, FURNACE_WEST);
    c.put(10, 1, 7, FURNACE_WEST);
    c.put(7, 1, 2, h.roll % 2 ? uint16_t(IRON_BLOCK) : uint16_t(SMOOTH_STONE)); // What he hammers on.
    c.put(7, 1, 7, CRAFTING_TABLE);
    h.bed(2, 3, 2);
    h.chest(2, 5, WEAPON_SMITH_LOOT_WEST, 1);
    h.table(4, 2);
    h.lamp_on_wall(4, 3, 5, 3);
    h.lamp_on_wall(6, 2, 3, 0);
    c.door = 6;
}
inline void draw_library(House &h) {
    Canvas &c = h.c;
    h.room(1, 1, 11, 8, 4);
    h.roof(1, 1, 11, 8, 4);
    c.put(6, 1, 8, AIR);
    h.door(6, 8, 3);
    for (const int x : { 3, 9 }) { h.window(x, 2, 8); h.window(x, 3, 8); }
    for (const int x : { 3, 6, 9 }) { h.window(x, 3, 1); }
    for (const int z : { 3, 6 }) for (const int x : { 1, 11 }) { h.window(x, 2, z); h.window(x, 3, z); }
    for (int x = 2; x <= 10; ++x) if (x != 6) { c.put(x, 1, 2, BOOKSHELF); c.put(x, 2, 2, BOOKSHELF); if (x % 3 != 0) c.put(x, 3, 2, BOOKSHELF); }
    for (const int x : { 4, 8 }) { c.put(x, 1, 5, BOOKSHELF); c.put(x, 2, 5, BOOKSHELF); c.put(x, 1, 4, BOOKSHELF); }
    h.table(2, 7);
    h.chair(3, 7, 1);
    h.table(10, 7);
    h.chair(9, 7, 0);
    h.chest(6, 2, MAP_MAKER_LOOT_WEST, 3);
    h.bed(10, 4, 2);
    h.rug(5, 4, 7, 6, int(h.roll % COLOURS));
    h.lamp_on_wall(5, 3, 7, 3);
    h.lamp_on_wall(7, 3, 7, 3);
    c.put(4, 3, 5, LANTERN);
    c.put(8, 3, 5, LANTERN);
    h.lamp_on_wall(7, 2, 9, 2);
    c.door = 6;
}
inline void draw_chapel(House &h) {
    // A high room with a tower at its side, in which a lamp hangs that can be seen from far away.
    Canvas &c = h.c;
    const uint16_t stone = h.kind == DESERT_VILLAGE ? uint16_t(SMOOTH_SANDSTONE) : h.kind == SAVANNA_VILLAGE ? uint16_t(ORANGE_TERRACOTTA) : h.kind == SNOWY_VILLAGE ? uint16_t(POLISHED_DIORITE) : uint16_t(STONE_BRICKS);
    h.room(1, 1, 7, 11, 5);
    c.walls(1, 1, 1, 7, 4, 11, stone);
    c.corners(1, 1, 1, 7, 5, 11, h.s.post);
    h.roof(1, 1, 7, 11, 5);
    h.door(4, 11, 3);
    for (const int z : { 3, 5, 7, 9 }) { for (int y = 2; y <= 3; ++y) { h.window(1, y, z); if (z < 7) h.window(7, y, z); } }
    c.put(4, 3, 1, GLASS_PANE);
    c.put(4, 4, 1, GLASS_PANE);
    c.fill(2, 0, 2, 6, 0, 10, h.kind == DESERT_VILLAGE ? uint16_t(CUT_SANDSTONE) : uint16_t(h.s.floor));
    c.fill(4, 1, 3, 4, 1, 10, RED_CARPET);
    c.put(4, 1, 2, stone);
    c.put(4, 2, 2, LANTERN);
    c.put(2, 1, 2, uint16_t(VILLAGE_TEMPLE_LOOT_WEST + 3));
    c.put(6, 1, 2, BOOKSHELF);
    for (const int z : { 5, 7, 9 }) { h.chair(2, z, 3); h.chair(3, z, 3); h.chair(5, z, 3); h.chair(6, z, 3); }
    h.bed(6, 4, 2);
    // The tower.
    c.fill(7, 0, 8, 10, 0, 11, stone);
    c.walls(7, 1, 8, 10, 11, 11, stone);
    c.fill(8, 1, 9, 9, 13, 10, AIR);
    c.corners(7, 1, 8, 10, 14, 11, h.s.post);
    for (const int y : { 8, 14 }) c.walls(7, y, 8, 10, y, 11, h.kind == DESERT_VILLAGE ? uint16_t(ORANGE_TERRACOTTA) : uint16_t(h.s.ridge));
    c.walls(7, 12, 8, 10, 12, 11, h.s.fence);
    c.corners(7, 12, 8, 10, 13, 11, h.s.post);
    c.fill(8, 11, 9, 9, 11, 10, h.s.floor);
    c.fill(8, 1, 9, 8, 11, 9, LADDER_NORTH);
    c.put(7, 1, 10, AIR);
    c.put(7, 2, 10, AIR);
    c.fill(7, 15, 8, 10, 15, 11, h.s.slab);
    c.fill(8, 14, 9, 9, 14, 10, h.s.ridge);
    c.put(9, 13, 10, LANTERN_HUNG);
    h.lamp_on_wall(3, 4, 10, 3);
    h.lamp_on_wall(5, 4, 10, 3);
    h.lamp_on_wall(5, 2, 12, 2);
    h.lamp_on_wall(9, 2, 10, 1);
    c.door = 4;
}
// The workshops of other trades: nine kinds that differ in what stands in them.
enum Trade : uint8_t { BUTCHERS, FLETCHERS, MASONS, SHEPHERDS, TANNERS, FISHERS, MAP_MAKERS, TOOL_SMITHS, ARMOURERS, TRADES };
inline void draw_shop(House &h, Trade trade) {
    Canvas &c = h.c;
    h.room(1, 1, 7, 7, 3);
    h.roof(1, 1, 7, 7, 3);
    h.door(3, 7, 3);
    h.window(5, 2, 7);
    h.window(6, 2, 7);
    h.window(1, 2, 4);
    h.window(7, 2, 4);
    // A counter under an awning of cloth.
    const uint16_t cloth = uint16_t(WHITE_WOOL + (trade * 5 + 3) % COLOURS);
    if (h.kind != SAVANNA_VILLAGE) for (int x = 5; x <= 7; ++x) c.put(x, 3, 8, x % 2 ? cloth : uint16_t(WHITE_WOOL));
    c.put(5, 1, 8, h.kind == DESERT_VILLAGE ? uint16_t(SANDSTONE_SLAB_HUNG) : uint16_t(OAK_SLAB_HUNG));
    c.put(6, 1, 8, h.kind == DESERT_VILLAGE ? uint16_t(SANDSTONE_SLAB_HUNG) : uint16_t(OAK_SLAB_HUNG));
    h.bed(2, 3, 2);
    constexpr Block CHESTS[TRADES] = { BUTCHER_LOOT_WEST, FLETCHER_LOOT_WEST, MASON_LOOT_WEST, SHEPHERD_LOOT_WEST, TANNER_LOOT_WEST, FISHER_LOOT_WEST, MAP_MAKER_LOOT_WEST, TOOL_SMITH_LOOT_WEST, ARMOURER_LOOT_WEST };
    h.chest(4, 2, CHESTS[trade], 3);
    const auto set = [&](std::initializer_list<uint16_t> list) { constexpr int AT[6][3] = { { 6, 1, 2 }, { 5, 1, 2 }, { 6, 1, 3 }, { 6, 2, 2 }, { 6, 1, 6 }, { 5, 1, 6 } }; int n = 0; for (const uint16_t b : list) { if (b != AIR) c.put(AT[n][0], AT[n][1], AT[n][2], b); ++n; } };
    switch (trade) {
        case BUTCHERS: set({ FURNACE_WEST, SMOOTH_STONE_SLAB, SMOOTH_STONE_SLAB }); break;
        case FLETCHERS: set({ CRAFTING_TABLE, HAY, OAK_WOOD, AIR, HAY_X }); break;
        case MASONS: set({ STONE_BRICKS, POLISHED_ANDESITE, POLISHED_GRANITE, CHISELED_STONE_BRICKS, BRICKS }); break;
        case SHEPHERDS: set({ WHITE_WOOL, GREY_WOOL, BROWN_WOOL, WHITE_WOOL, LIGHT_GREY_WOOL }); break;
        case TANNERS: set({ CRAFTING_TABLE, BROWN_WOOL, OAK_SLAB_HUNG }); break;
        case FISHERS: set({ KELP_BLOCK, CRAFTING_TABLE, KELP_BLOCK }); break;
        case MAP_MAKERS: set({ BOOKSHELF, BOOKSHELF, CRAFTING_TABLE, BOOKSHELF }); break;
        case TOOL_SMITHS: set({ FURNACE_WEST, FURNACE_SOUTH, SMOOTH_STONE }); break;
        default: set({ FURNACE_WEST, IRON_BARS, IRON_BARS, IRON_BARS }); break;
    }
    h.rug(3, 4, 5, 5, (trade * 5 + 3) % COLOURS);
    h.lamp_on_wall(4, 3, 6, 3);
    h.lamp_on_wall(2, 2, 8, 2);
    c.door = 3;
}
// Beds of tilled soil along a ditch, in a rim of trunks. Every village grows what does well there.
inline void draw_farm(House &h) {
    Canvas &c = h.c;
    const uint16_t rim = h.kind == DESERT_VILLAGE ? uint16_t(CUT_SANDSTONE) : h.s.post;
    c.fill(1, 1, 1, 9, 3, 7, AIR);
    c.fill(1, 0, 1, 9, 0, 1, rim == CUT_SANDSTONE ? rim : laid(rim, 1));
    c.fill(1, 0, 7, 9, 0, 7, rim == CUT_SANDSTONE ? rim : laid(rim, 1));
    c.fill(1, 0, 1, 1, 0, 7, rim == CUT_SANDSTONE ? rim : laid(rim, 2));
    c.fill(9, 0, 1, 9, 0, 7, rim == CUT_SANDSTONE ? rim : laid(rim, 2));
    c.corners(1, 0, 1, 9, 0, 7, rim);
    constexpr Block CROPS[VILLAGE_KINDS][4] = { { WHEAT_0, WHEAT_0, CARROTS_0, POTATOES_0 }, { WHEAT_0, WHEAT_0, WHEAT_0, BEETROOTS_0 }, { WHEAT_0, WHEAT_0, CARROTS_0, WHEAT_0 }, { WHEAT_0, POTATOES_0, POTATOES_0, BEETROOTS_0 }, { POTATOES_0, POTATOES_0, BEETROOTS_0, POTATOES_0 } };
    for (int half = 0; half < 2; ++half) {
        const Block crop = CROPS[h.kind][hash_cell(h.roll, half, 1) % 4];
        const int steps = crop == BEETROOTS_0 ? 3 : 7;
        for (int z = 2; z <= 6; ++z) if (z != 4) for (int x = 2; x <= 8; ++x) if ((z > 4) == (half == 1)) {
            c.put(x, 0, z, MOIST_FARMLAND);
            c.put(x, 1, z, uint16_t(crop + std::min<int>(steps, int(hash_cell(h.roll, x, z) % 10))));
        }
    }
    c.fill(2, 0, 4, 8, 0, 4, WATER_TOP);
    c.put(1, 1, 1, h.s.fence);
    c.put(1, 2, 1, TORCH);
    c.put(9, 1, 7, h.s.fence);
    c.put(9, 2, 7, TORCH);
    h.somebody(5, 7);
    c.door = 5;
}
inline void draw_pen(House &h) {
    Canvas &c = h.c;
    c.fill(1, 1, 1, 9, 3, 7, AIR);
    c.walls(1, 1, 1, 9, 1, 7, h.s.fence);
    c.put(5, 1, 7, uint16_t(h.s.gate + 3));
    c.put(2, 1, 2, HAY);
    c.put(3, 1, 2, HAY_X);
    c.put(8, 0, 2, WATER_TOP);
    c.put(7, 0, 2, WATER_TOP);
    for (const int x : { 1, 9 }) for (const int z : { 1, 7 }) c.put(x, 2, z, (x == 1) == (z == 1) ? TORCH : AIR);
    const Dweller who = h.kind == DESERT_VILLAGE ? Dweller::CHICKEN : Dweller(1 + h.roll % 4);
    for (int n = 0; n < 2 + int(h.roll >> 8) % 3; ++n) c.spots.push_back({ 3 + 2 * (n % 3), 1, 4 + n / 3, uint8_t(who), uint8_t(h.roll >> 12) });
    c.door = 5;
}

inline Drawing house_drawing(VillageKind village, HouseKind what, uint32_t look) {
    const HouseSize &size = HOUSE_SIZES[what];
    return drawn(size.wide, size.high, size.deep, [&](Canvas &c) {
        House h(c, village, look);
        switch (what) {
            case COTTAGE: return draw_cottage(h);
            case HOUSE: return draw_house(h);
            case LONG_HOUSE: return draw_long_house(h);
            case TOWER_HOUSE: return draw_tower_house(h);
            case SMITHY: return draw_smithy(h);
            case LIBRARY: return draw_library(h);
            case CHAPEL: return draw_chapel(h);
            case SHOP: return draw_shop(h, Trade(look % TRADES));
            case FARM: return draw_farm(h);
            default: return draw_pen(h);
        }
    });
}

// ---- What stands in the middle of a village, and along its streets ----

constexpr int MIDDLE_SIZE = 13;
inline Drawing middle_drawing(VillageKind village, uint32_t look) {
    return drawn(MIDDLE_SIZE, 10, MIDDLE_SIZE, [&](Canvas &c) {
        const Style &s = STYLES[village];
        constexpr int M = MIDDLE_SIZE / 2, LAST = MIDDLE_SIZE - 1;
        c.fill(0, 1, 0, LAST, 6, LAST, AIR);
        // A round place with a pattern of two stones.
        const uint16_t second = village == DESERT_VILLAGE ? uint16_t(CUT_SANDSTONE) : village == SNOWY_VILLAGE ? uint16_t(STONE_BRICKS) : village == SAVANNA_VILLAGE ? uint16_t(TERRACOTTA) : uint16_t(COBBLE);
        for (int z = 0; z <= LAST; ++z) for (int x = 0; x <= LAST; ++x) {
            const int away = (x - M) * (x - M) + (z - M) * (z - M);
            if (away <= 42) c.put(x, 0, z, away <= 12 || (away > 26 && away <= 34) ? second : s.path);
        }
        const uint16_t stone = village == DESERT_VILLAGE ? uint16_t(SMOOTH_SANDSTONE) : s.base;
        if (village == SNOWY_VILLAGE) {
            // A needle of ice with lamps around it.
            c.fill(M - 1, 1, M - 1, M + 1, 1, M + 1, PACKED_ICE);
            c.fill(M, 2, M, M, 6, M, BLUE_ICE);
            for (const int d : { -1, 1 }) { c.fill(M + d, 2, M, M + d, 3 + (d > 0), M, PACKED_ICE); c.fill(M, 2, M + d, M, 3 + (d < 0), M + d, PACKED_ICE); }
            for (const int a : { -1, 1 }) for (const int b : { -1, 1 }) c.put(M + a, 2, M + b, LANTERN);
        } else if (village == DESERT_VILLAGE) {
            // A fountain in two bowls.
            c.fill(M - 2, 1, M - 2, M + 2, 1, M + 2, CUT_SANDSTONE);
            c.fill(M - 1, 1, M - 1, M + 1, 1, M + 1, WATER_TOP);
            c.fill(M, 1, M, M, 2, M, CHISELED_SANDSTONE);
            c.put(M, 3, M, SMOOTH_SANDSTONE_SLAB);
            for (const int a : { -2, 2 }) for (const int b : { -2, 2 }) c.put(M + a, 2, M + b, SANDSTONE_SLAB);
        } else {
            // A well under a roof on posts.
            c.fill(M - 1, 1, M - 1, M + 1, 1, M + 1, stone);
            c.put(M, 1, M, WATER_TOP);
            c.put(M, 0, M, WATER);
            for (const int a : { -1, 1 }) for (const int b : { -1, 1 }) c.fill(M + a, 2, M + b, M + a, 3, M + b, s.fence);
            c.fill(M - 2, 4, M - 2, M + 2, 4, M + 2, s.slab);
            c.fill(M - 1, 4, M - 1, M + 1, 4, M + 1, s.ridge);
            c.fill(M - 1, 5, M - 1, M + 1, 5, M + 1, s.slab);
            c.put(M, 3, M, LANTERN_HUNG);
        }
        // Benches, and one or two stalls where something is sold.
        const uint16_t seat = first_form(village == DESERT_VILLAGE ? uint16_t(SANDSTONE_STAIRS_WEST) : s.fence == ACACIA_FENCE ? uint16_t(ACACIA_STAIRS_WEST) : s.fence == OAK_FENCE ? uint16_t(OAK_STAIRS_WEST) : uint16_t(SPRUCE_STAIRS_WEST));
        for (int x = M - 1; x <= M; ++x) c.put(x, 1, M + 4, Canvas::step(seat, 3));
        const auto stall = [&](int x, int z, int hue, uint16_t goods, uint16_t more) {
            for (const int a : { 0, 2 }) for (const int b : { 0, 2 }) c.fill(x + a, 1, z + b, x + a, 2, z + b, s.fence);
            for (int k = 0; k < 3; ++k) for (int i = 0; i < 3; ++i) c.put(x + i, 3, z + k, uint16_t(i % 2 ? WHITE_WOOL : WHITE_WOOL + hue));
            c.put(x + 1, 1, z + 2, goods);
            c.put(x + 1, 1, z, more);
        };
        constexpr Block GOODS[6] = { MELON, PUMPKIN, HAY, WHITE_WOOL, BRICKS, BOOKSHELF };
        stall(1, 2, 1 + int(look % 14), GOODS[look / 16 % 6], GOODS[look / 128 % 3]);
        if (look % 3 != 0) stall(9, 8, 1 + int(look / 5 % 14), GOODS[look / 32 % 6], GOODS[look / 64 % 3]);
        c.door = M;
    });
}
inline Drawing lamp_drawing(VillageKind village) {
    return drawn(1, 5, 1, [&](Canvas &c) {
        const uint16_t post = village == DESERT_VILLAGE ? uint16_t(SANDSTONE_WALL) : village == SNOWY_VILLAGE ? uint16_t(STONE_BRICK_WALL) : STYLES[village].fence;
        c.fill(0, 1, 0, 0, 2, 0, post);
        c.put(0, 3, 0, LANTERN);
    });
}
} // namespace cairn
