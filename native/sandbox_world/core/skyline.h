#pragma once
#include "light.h"
#include "noise.h"
#include "saved_column.h"
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace cairn {
constexpr int16_t NO_SKY = 32000; // Higher than any world.

// For every column of a square of 16 x 16, along X first: from which height up nothing at
// all takes light away. The lowest of these cells may close its own lower side.
using Skyline = int16_t[CUBE * CUBE];

// Finds it from the cubes of a square, given from the top one down. Stops asking for more
// once it knows. "read(number, blocks)" fills in one cube, counted from the bottom.
template <class Read>
void look_for_sky(int bottom, int cubes, Read read, Skyline &open_from) {
    std::fill_n(open_from, CUBE * CUBE, int16_t(bottom));
    uint16_t blocks[CUBE_CELLS];
    bool found[CUBE * CUBE]{};
    for (int number = cubes - 1, left = CUBE * CUBE; number >= 0 && left > 0; --number) {
        read(number, blocks);
        for (int column = 0; column < CUBE * CUBE; ++column) if (!found[column])
            for (int y = CUBE - 1; y >= 0; --y) if (const int closes = shelters(blocks[column * CUBE + y]); closes > 0) {
                found[column] = true;
                open_from[column] = int16_t(bottom + number * CUBE + y + closes - 1);
                --left;
                break;
            }
    }
}

// The skylines of all squares around the player. It has a place for every square within
// 64 of any other, so that what is loaded never gets into each other's way.
class Skylines {
public:
    static constexpr int ACROSS = 128;
    bool has(int square_x, int square_z) const { const Entry &e = at(square_x, square_z); return e.known && e.x == square_x && e.z == square_z; }
    // Only for a square it has.
    const Skyline &get(int square_x, int square_z) const { return at(square_x, square_z).open_from; }
    void put(int square_x, int square_z, const Skyline &open_from) {
        Entry &e = entries[place(square_x, square_z)];
        e.x = square_x;
        e.z = square_z;
        e.known = true;
        std::copy_n(open_from, CUBE * CUBE, e.open_from);
    }
    // The height for one column of blocks, or null if its square is not here.
    int16_t *column(int x, int z) {
        const int square_x = floor_div(x, CUBE), square_z = floor_div(z, CUBE);
        return has(square_x, square_z) ? &entries[place(square_x, square_z)].open_from[(x & 15) + CUBE * (z & 15)] : nullptr;
    }

private:
    struct Entry { int x = 0, z = 0; bool known = false; Skyline open_from; };
    static size_t place(int x, int z) { return size_t(z & (ACROSS - 1)) * ACROSS + size_t(x & (ACROSS - 1)); }
    const Entry &at(int x, int z) const { return entries[place(x, z)]; }
    std::unique_ptr<Entry[]> entries = std::make_unique<Entry[]>(ACROSS * ACROSS);
};
} // namespace cairn
