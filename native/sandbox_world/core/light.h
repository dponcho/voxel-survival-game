#pragma once
#include "blocks.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace cairn {
// Light, by the rules of Java Edition. There are two kinds, from 0 to 15: sunlight falls
// straight down from the sky without getting weaker, and lamplight comes from blocks that
// shine. From cell to cell both lose one, or more in what is not quite clear.
//
// Half blocks and stairs close whole sides of their cells, and no light gets through those.
//
// Nothing about light is kept. It follows from the blocks within 15 steps and from how
// far down the sky reaches, so whoever draws a region works it out anew.
constexpr int BRIGHTEST = 15;

// How much light a block takes away. Fifteen lets none through.
constexpr int dims(uint16_t block) {
    if (is_leaves(block)) return 1;
    switch (block) {
        case ICE: case POWDER_SNOW: case COBWEB: return 1;
        default: return liquid_in(block) != Liquid::NONE ? 1 : is_cube(block) ? BRIGHTEST : 0;
    }
}
constexpr int shines(uint16_t block) {
    switch (block) {
        case GLOWSTONE: case FUNGUS_LIGHT: case FIRE: case LANTERN: case LANTERN_HUNG: case END_PORTAL: case END_GATEWAY: return 15;
        case TORCH: case TORCH_WEST: case TORCH_EAST: case TORCH_NORTH: case TORCH_SOUTH: case GLOW_BERRIES: return 14;
        case END_ROD_WEST: case END_ROD_EAST: case END_ROD_NORTH: case END_ROD_SOUTH: case END_ROD_UP: case END_ROD_DOWN: return 14;
        case BURNING_FURNACE_WEST: case BURNING_FURNACE_EAST: case BURNING_FURNACE_NORTH: case BURNING_FURNACE_SOUTH: return 13;
        case SEA_PICKLES: return 12;
        case PORTAL_X: case PORTAL_Z: return 11;
        case SOUL_FIRE: case CRYING_OBSIDIAN: return 10;
        case LICHEN: case LICHEN_WEST: case LICHEN_EAST: case LICHEN_NORTH: case LICHEN_SOUTH: case LICHEN_ABOVE: return 7;
        case ENDER_CHEST_WEST: case ENDER_CHEST_EAST: case ENDER_CHEST_NORTH: case ENDER_CHEST_SOUTH: return 7;
        case SCULK_CATALYST: return 6;
        case CRYSTALS: case HANGING_CRYSTALS: return 5;
        case MAGMA: return 3;
        case BROWN_MUSHROOM: case SCULK_SENSOR: case END_FRAME: case END_FRAME_FILLED: return 1;
        default: return is_lava(block) ? 15 : 0;
    }
}
// Whether putting one block in place of another can change any light.
constexpr bool changes_light(uint16_t before, uint16_t after) { return dims(before) != dims(after) || shines(before) != shines(after) || closed_faces(before, true) != closed_faces(after, true); }
// What a block does to the light that falls straight down: 0 if it lets all of it through, 1 if
// it closes only the lower side of its cell, and 2 if its own cell gets no more of it either.
constexpr int shelters(uint16_t block) { return dims(block) > 0 ? 2 : (closed_faces(block, true) & 0b01) ? 2 : (closed_faces(block, true) & 0b10) ? 1 : 0; }

// The light in a cube of blocks that reaches 16 beyond what is asked for on every side,
// in which cells follow each other upwards, then along X, then Z.
class Light {
public:
    static constexpr int SIDE = 64, CELLS = SIDE * SIDE * SIDE;
    static constexpr int at(int x, int y, int z) { return y + SIDE * (x + SIDE * z); }

    // "open_from" says for each column, X first, from which cell up nothing at all is
    // between it and the sky. It may lie outside of the cube.
    void work_out(const uint16_t *blocks, const int *open_from) {
        // What each block takes away and how it shines. A number above that belongs to the sides that it closes.
        struct Traits { std::array<uint16_t, BLOCK_COUNT> of{}; std::array<uint8_t, 16> closed{}; };
        static const Traits known = [] {
            Traits t;
            size_t kinds = 1;
            for (int b = 0; b < BLOCK_COUNT; ++b) {
                size_t kind = 0;
                if (const uint8_t closed = uint8_t(closed_faces(uint16_t(b), true)); closed != 0) {
                    for (kind = 1; kind < kinds && t.closed[kind] != closed; ++kind) {}
                    if (kind == kinds && kinds < t.closed.size()) t.closed[kinds++] = closed;
                }
                t.of[size_t(b)] = uint16_t(dims(uint16_t(b)) | shines(uint16_t(b)) << 4 | kind << 8);
            }
            return t;
        }();
        const auto &traits = known.of;
        closed = known.closed.data();
        clear.resize(CELLS);
        sun.assign(CELLS, 0);
        lamps.assign(CELLS, 0);
        // Light from the outermost cells cannot reach what is asked for, and without them
        // every other cell has six neighbours.
        for (int z = 0; z < SIDE; ++z) for (int x = 0; x < SIDE; ++x) {
            const bool edge = x == 0 || z == 0 || x == SIDE - 1 || z == SIDE - 1;
            uint8_t *takes = &clear[size_t(at(x, 0, z))];
            const uint16_t *column = blocks + at(x, 0, z);
            if (edge) { std::fill_n(takes, SIDE, uint8_t(BRIGHTEST)); continue; }
            for (int y = 1; y < SIDE - 1; ++y) {
                const uint16_t t = traits[std::min<size_t>(column[y], BLOCK_COUNT - 1)];
                takes[y] = uint8_t(t >> 8 ? 15 + (t >> 8) : t & 15);
                if (const int own = t >> 4 & 15; own > 0) { lamps[size_t(at(x, y, z))] = uint8_t(own); queues[own].push_back(at(x, y, z)); }
            }
            takes[0] = takes[SIDE - 1] = BRIGHTEST;
        }
        spread(lamps);
        shine_down(open_from);
        spread(sun);
    }
    uint8_t sunlight(int x, int y, int z) const { return sun[size_t(at(x, y, z))]; }
    uint8_t lamplight(int x, int y, int z) const { return lamps[size_t(at(x, y, z))]; }
    uint8_t both(int x, int y, int z) const { return uint8_t(sunlight(x, y, z) << 4 | lamplight(x, y, z)); } // For the mesher.

private:
    static constexpr int WAYS[6] = { 1, -1, SIDE, -SIDE, SIDE * SIDE, -SIDE * SIDE }; // In the order of the faces of a block.

    void shine_down(const int *open_from) {
        for (int z = 1; z < SIDE - 1; ++z) for (int x = 1; x < SIDE - 1; ++x) {
            const int *here = open_from + z * SIDE + x, from = std::max(*here, 1);
            if (from > SIDE - 2) continue;
            const int first = at(x, 0, z);
            std::fill_n(&sun[size_t(first + from)], SIDE - 1 - from, uint8_t(BRIGHTEST));
            // Only cells beside darker ones pass light on.
            const int to = std::min(std::max({ here[1], here[-1], here[SIDE], here[-SIDE], from + 1 }), SIDE - 1);
            for (int y = from; y < to; ++y) queues[BRIGHTEST].push_back(first + y);
        }
    }
    // The strongest light goes first, so that every cell is reached at its best at once.
    void spread(std::vector<uint8_t> &light) {
        for (int level = BRIGHTEST; level > 0; --level) {
            std::vector<int32_t> &queue = queues[level];
            for (size_t i = 0; i < queue.size() && level > 1; ++i) {
                const int32_t cell = queue[i];
                if (light[size_t(cell)] != level) continue; // It turned out brighter.
                const int shut = clear[size_t(cell)] > BRIGHTEST ? closed[clear[size_t(cell)] - BRIGHTEST] : 0;
                for (int way = 0; way < 6; ++way) {
                    if (shut >> way & 1) continue;
                    const size_t beside = size_t(cell + WAYS[way]);
                    const int takes = clear[beside], left = level - (takes > BRIGHTEST ? 1 : std::max(takes, 1));
                    if (left <= light[beside] || (takes > BRIGHTEST && (closed[takes - BRIGHTEST] >> (way ^ 1) & 1))) continue;
                    light[beside] = uint8_t(left);
                    queues[left].push_back(int32_t(beside));
                }
            }
            queue.clear();
        }
    }

    std::vector<uint8_t> clear, sun, lamps; // What each cell takes away or, beyond that, which sides it closes, and both kinds of light in it.
    const uint8_t *closed = nullptr;        // Those sides.
    std::vector<int32_t> queues[BRIGHTEST + 1];
};

// The light in a single cell. It is looked for from there outwards, and a way ends where it has
// cost more than any light is worth.
class LightFinder {
public:
    // Sunlight at noon and lamplight. "get(x, y, z)" gives the blocks, and what is not loaded
    // lets nothing through. "is_open(x, y, z)" says whether nothing is above a cell.
    template <class Get, class Open>
    std::array<int, 2> find(const Get &get, const Open &is_open, int x, int y, int z) {
        cost.assign(size_t(SIDE) * SIDE * SIDE, 255);
        blocks.resize(cost.size());
        for (std::vector<int32_t> &cells : found) cells.clear();
        int sun = 0, lamp = 0;
        constexpr int32_t MIDDLE = REACH + SIDE * (REACH + SIDE * REACH), WAYS[6] = { 1, -1, SIDE, -SIDE, SIDE * SIDE, -SIDE * SIDE }; // In the order of the faces of a block.
        found[0].push_back(MIDDLE);
        cost[size_t(MIDDLE)] = 0;
        blocks[size_t(MIDDLE)] = get(x, y, z);
        for (int lost = 0; lost < REACH && (REACH - lost > sun || REACH - lost > lamp); ++lost) for (size_t i = 0; i < found[lost].size(); ++i) {
            const int32_t cell = found[lost][i];
            if (cost[size_t(cell)] != lost) continue; // There is a shorter way.
            const int up = cell % SIDE - REACH + y, at_x = cell / SIDE % SIDE - REACH + x, at_z = cell / (SIDE * SIDE) - REACH + z;
            const uint16_t block = blocks[size_t(cell)];
            if (block >= BLOCK_COUNT) continue;
            lamp = std::max(lamp, shines(block) - lost);
            if (REACH - lost > sun && is_open(at_x, up, at_z)) sun = REACH - lost;
            const int next = lost + std::max(dims(block), 1);
            if (next > REACH) continue;
            const int shut = closed_faces(block, true);
            for (int way = 0; way < 6; ++way) {
                uint8_t &beside = cost[size_t(cell + WAYS[way])];
                if (beside <= next || (shut >> way & 1)) continue;
                uint16_t &there = blocks[size_t(cell + WAYS[way])];
                if (const int32_t to = cell + WAYS[way]; beside == 255) there = get(to / SIDE % SIDE - REACH + x, to % SIDE - REACH + y, to / (SIDE * SIDE) - REACH + z);
                if (closed_faces(there, true) >> (way ^ 1) & 1) continue;
                beside = uint8_t(next);
                found[next].push_back(cell + WAYS[way]);
            }
        }
        return { sun, lamp };
    }

private:
    static constexpr int REACH = BRIGHTEST, SIDE = 2 * REACH + 1;
    std::vector<uint8_t> cost;
    std::vector<uint16_t> blocks;
    std::vector<int32_t> found[REACH + 1]; // By what light loses on its way here from there.
};
} // namespace cairn
