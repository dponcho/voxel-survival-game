#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cairn {
// How a column of the world, 16 x 16 blocks from the bottom to the top, is written to a
// file: the number of cubes in it, cube after cube from below, then notes about the
// place. A cube is a list of the kinds of blocks in it and, for every cell, the place of
// its kind in that list, in as few bits as will do. A cube of one kind needs no cells.
// Numbers start with their lowest byte, and cells follow each other as in memory:
// upwards, then along X, then Z.
constexpr int CUBE = 16, CUBE_CELLS = CUBE * CUBE * CUBE;
using Bytes = std::vector<uint8_t>;

inline void put_number(Bytes &out, uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) out.push_back(uint8_t(value >> 8 * i));
}
inline uint32_t get_number(const uint8_t *in, int bytes) {
    uint32_t value = 0;
    for (int i = 0; i < bytes; ++i) value |= uint32_t(in[i]) << 8 * i;
    return value;
}
constexpr int bits_for(int kinds) { return kinds <= 1 ? 0 : kinds <= 2 ? 1 : kinds <= 4 ? 2 : kinds <= 16 ? 4 : kinds <= 256 ? 8 : 16; }

inline void pack_cube(const uint16_t *blocks, Bytes &out) {
    uint16_t kinds[CUBE_CELLS], cells[CUBE_CELLS];
    std::vector<uint16_t> place; // Of every kind in the list, plus one.
    int count = 0;
    for (int n = 0; n < CUBE_CELLS; ++n) {
        const uint16_t block = blocks[n];
        if (n > 0 && block == blocks[n - 1]) { cells[n] = cells[n - 1]; continue; }
        if (block >= place.size()) place.resize(block + 1);
        if (place[block] == 0) { kinds[count] = block; place[block] = uint16_t(++count); }
        cells[n] = uint16_t(place[block] - 1);
    }
    put_number(out, uint32_t(count), 2);
    for (int i = 0; i < count; ++i) put_number(out, kinds[i], 2);
    const int bits = bits_for(count);
    uint32_t waiting = 0;
    for (int n = 0, held = 0; n < CUBE_CELLS && bits > 0; ++n) {
        waiting |= uint32_t(cells[n]) << held;
        for (held += bits; held >= 8; held -= 8, waiting >>= 8) out.push_back(uint8_t(waiting));
    }
}
// Gives the end of the cube that begins here, or null if it is damaged. Without a place
// for the blocks it is only skipped.
inline const uint8_t *unpack_cube(const uint8_t *in, const uint8_t *end, uint16_t *blocks) {
    if (end - in < 2) return nullptr;
    const int count = int(get_number(in, 2)), bits = bits_for(count);
    const uint8_t *kinds = in + 2, *cells = kinds + 2 * count;
    if (count < 1 || count > CUBE_CELLS || end - in < 2 + 2 * count + CUBE_CELLS / 8 * bits) return nullptr;
    if (blocks == nullptr) return cells + CUBE_CELLS / 8 * bits;
    if (bits == 0) { std::fill_n(blocks, CUBE_CELLS, uint16_t(get_number(kinds, 2))); return cells; }
    const uint32_t mask = (1u << bits) - 1;
    uint32_t held = 0;
    for (int n = 0, have = 0; n < CUBE_CELLS; ++n) {
        for (; have < bits; have += 8) held |= uint32_t(*cells++) << have;
        const uint32_t place = held & mask;
        if (int(place) >= count) return nullptr;
        blocks[n] = uint16_t(get_number(kinds + 2 * place, 2));
        held >>= bits;
        have -= bits;
    }
    return cells;
}

struct BlockChange { int x, y, z; uint16_t block; }; // Counted from the column's lowest corner.

// The blocks of a whole column lie in memory in the same order as those of a cube.
inline Bytes pack_column(const uint16_t *blocks, int height) {
    Bytes out{ uint8_t(height / CUBE) };
    uint16_t cube[CUBE_CELLS];
    for (int bottom = 0; bottom < height; bottom += CUBE) {
        for (int column = 0; column < CUBE * CUBE; ++column) std::copy_n(blocks + size_t(column) * height + bottom, CUBE, cube + column * CUBE);
        pack_cube(cube, out);
    }
    return out;
}
// Where a cube begins, counted from the bottom, or the notes behind the last one. Null
// if the column is damaged.
inline const uint8_t *find_cube(const Bytes &column, int number) {
    if (column.empty()) return nullptr;
    const uint8_t *at = column.data() + 1;
    for (int n = 0; n < number && at != nullptr; ++n) at = unpack_cube(at, column.data() + column.size(), nullptr);
    return at;
}
inline const uint8_t *find_notes(const Bytes &column) { return column.empty() ? nullptr : find_cube(column, column[0]); }
// False if the column is damaged or does not reach that high.
inline bool read_cube(const Bytes &column, int number, uint16_t *blocks) {
    const uint8_t *at = column.empty() || number >= column[0] ? nullptr : find_cube(column, number);
    return at != nullptr && unpack_cube(at, column.data() + column.size(), blocks) != nullptr;
}
// Puts changed blocks into a column. Later changes win. Gives an empty one if it is damaged.
inline Bytes change_column(const Bytes &column, const std::vector<BlockChange> &changes) {
    if (column.empty()) return {};
    Bytes out{ column[0] };
    const uint8_t *at = column.data() + 1, *end = column.data() + column.size();
    uint16_t blocks[CUBE_CELLS];
    for (int n = 0; n < column[0]; ++n) {
        const bool changed = std::any_of(changes.begin(), changes.end(), [n](const BlockChange &c) { return c.y / CUBE == n; });
        const uint8_t *next = unpack_cube(at, end, changed ? blocks : nullptr);
        if (next == nullptr) return {};
        if (changed) {
            for (const BlockChange &c : changes) if (c.y / CUBE == n) blocks[c.y % CUBE + CUBE * (c.x + CUBE * c.z)] = c.block;
            pack_cube(blocks, out);
        } else out.insert(out.end(), at, next);
        at = next;
    }
    out.insert(out.end(), at, end); // The notes.
    return out;
}
} // namespace cairn
