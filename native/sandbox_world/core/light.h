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
// Nothing about light is kept. It follows from the blocks within 15 steps and from how
// far down the sky reaches, so whoever draws a region works it out anew.
constexpr int BRIGHTEST = 15;

// How much light a block takes away. Fifteen lets none through.
constexpr int dims(uint16_t block) {
    if (is_leaves(block)) return 1;
    switch (block) {
        case ICE: case POWDER_SNOW: return 1;
        default: return liquid_in(block) != Liquid::NONE ? 1 : is_cube(block) ? BRIGHTEST : 0;
    }
}
constexpr int shines(uint16_t block) {
    switch (block) {
        case GLOWSTONE: case FUNGUS_LIGHT: case FIRE: return 15;
        case TORCH: case TORCH_WEST: case TORCH_EAST: case TORCH_NORTH: case TORCH_SOUTH: case GLOW_BERRIES: return 14;
        case BURNING_FURNACE_WEST: case BURNING_FURNACE_EAST: case BURNING_FURNACE_NORTH: case BURNING_FURNACE_SOUTH: return 13;
        case SEA_PICKLES: return 12;
        case SOUL_FIRE: return 10;
        case LICHEN: case LICHEN_WEST: case LICHEN_EAST: case LICHEN_NORTH: case LICHEN_SOUTH: case LICHEN_ABOVE: return 7;
        case SCULK_CATALYST: return 6;
        case CRYSTALS: case HANGING_CRYSTALS: return 5;
        case MAGMA: return 3;
        case BROWN_MUSHROOM: case SCULK_SENSOR: return 1;
        default: return is_lava(block) ? 15 : 0;
    }
}
// Whether putting one block in place of another can change any light.
constexpr bool changes_light(uint16_t before, uint16_t after) { return dims(before) != dims(after) || shines(before) != shines(after); }

// The light in a cube of blocks that reaches 16 beyond what is asked for on every side,
// in which cells follow each other upwards, then along X, then Z.
class Light {
public:
    static constexpr int SIDE = 64, CELLS = SIDE * SIDE * SIDE;
    static constexpr int at(int x, int y, int z) { return y + SIDE * (x + SIDE * z); }

    // "open_from" says for each column, X first, from which cell up nothing at all is
    // between it and the sky. It may lie outside of the cube.
    void work_out(const uint16_t *blocks, const int *open_from) {
        static const std::array<uint8_t, BLOCK_COUNT> traits = [] {
            std::array<uint8_t, BLOCK_COUNT> t{};
            for (int b = 0; b < BLOCK_COUNT; ++b) t[size_t(b)] = uint8_t(dims(uint16_t(b)) | shines(uint16_t(b)) << 4);
            return t;
        }();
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
                const uint8_t t = traits[std::min<size_t>(column[y], BLOCK_COUNT - 1)];
                takes[y] = t & 15;
                if (t >> 4) { lamps[size_t(at(x, y, z))] = t >> 4; queues[t >> 4].push_back(at(x, y, z)); }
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
    static constexpr int WAYS[6] = { 1, -1, SIDE, -SIDE, SIDE * SIDE, -SIDE * SIDE };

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
                for (const int way : WAYS) {
                    const size_t beside = size_t(cell + way);
                    const int left = level - std::max<int>(clear[beside], 1);
                    if (left <= light[beside]) continue;
                    light[beside] = uint8_t(left);
                    queues[left].push_back(int32_t(beside));
                }
            }
            queue.clear();
        }
    }

    std::vector<uint8_t> clear, sun, lamps; // What each cell takes away, and both kinds of light in it.
    std::vector<int32_t> queues[BRIGHTEST + 1];
};
} // namespace cairn
