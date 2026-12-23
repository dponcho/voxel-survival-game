#pragma once
#include "blocks.h"
#include <algorithm>
#include <cmath>

namespace cairn {
// The surface of water and lava, for the picture and for whoever swims in it. All of
// it asks "get(x, y, z)" for the blocks around.

constexpr float SURFACE = 8 / 9.0f; // How high a source fills its cell.

// Which way a liquid runs, as a direction of length one, or zero where it stands still.
template <class Get>
void current(const Get &get, int x, int y, int z, float &along_x, float &along_z) {
    const uint16_t block = get(x, y, z);
    const Liquid kind = liquid_in(block);
    const int here = amount_in(block);
    int sum_x = 0, sum_z = 0;
    for (int side = 0; side < 4 && kind != Liquid::NONE; ++side) {
        const int i = side < 2 ? 2 * side - 1 : 0, k = side < 2 ? 0 : 2 * side - 5;
        const uint16_t beside = get(x + i, y, z + k);
        int down = 0;
        if (liquid_in(beside) == kind) down = here - amount_in(beside);
        else if (liquid_in(beside) == Liquid::NONE && !is_solid(beside)) {
            const uint16_t below = get(x + i, y - 1, z + k);
            if (liquid_in(below) == kind) down = here - amount_in(below) + 8; // It runs over an edge.
        }
        sum_x += down * i;
        sum_z += down * k;
    }
    const float length = std::sqrt(float(sum_x * sum_x + sum_z * sum_z));
    along_x = length > 0 ? float(sum_x) / length : 0;
    along_z = length > 0 ? float(sum_z) / length : 0;
}

// How high a liquid stands in a cell. Below zero if something solid is there.
template <class Get>
float height_in(const Get &get, int x, int y, int z, Liquid kind) {
    const uint16_t block = get(x, y, z);
    if (liquid_in(block) != kind) return is_solid(block) ? -1.0f : 0.0f;
    return liquid_in(get(x, y + 1, z)) == kind ? 1.0f : float(amount_in(block)) / 9;
}
// The same at a corner between four cells, which all count, and sources count most. "x"
// and "z" are those of the cell on its far side.
template <class Get>
float height_at_corner(const Get &get, int x, int y, int z, Liquid kind) {
    float sum = 0, weight = 0;
    for (int cell = 0; cell < 4; ++cell) {
        const float height = height_in(get, x - (cell & 1), y, z - (cell >> 1), kind);
        if (height >= 1) return 1;
        if (height < 0) continue;
        const float counts = height > 0.8f ? 10.0f : 1.0f;
        sum += height * counts;
        weight += counts;
    }
    return weight > 0 ? sum / weight : 0;
}
} // namespace cairn
