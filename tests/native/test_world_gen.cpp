#include "../../native/sandbox_world/core/region_mesh.h"
#include "../../native/sandbox_world/core/world_gen.h"
#include <cassert>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <queue>
#include <vector>

using namespace cairn;

// A square of the world, with every column's shape kept for repeated lookups.
struct Patch {
    int x0, z0, size;
    std::vector<Column> columns;
    Patch(uint32_t seed, int x, int z, int side) : x0(x), z0(z), size(side), columns(size_t(side) * side) {
        for (int j = 0; j < side; ++j) for (int i = 0; i < side; ++i) columns[size_t(j) * side + i] = world_column(seed, x + i, z + j);
    }
    const Column &at(int i, int j) const { return columns[size_t(j) * size + i]; }
};

static void check_shape(uint32_t seed, int x, int z, int size) {
    const Patch patch(seed, x, z, size);
    for (int j = 0; j < size; ++j) for (int i = 0; i < size; ++i) {
        const Column &c = patch.at(i, j);
        assert(c.height > 40 && c.height < 100 && c.ground <= c.height && c.ground > WORLD_BOTTOM + 1);
        if (i) assert(std::abs(c.height - patch.at(i - 1, j).height) <= 1);
        if (j) assert(std::abs(c.height - patch.at(i, j - 1).height) <= 1);
        // Tunnel floors can be walked too, and leave room to stand.
        for (int k = 0; k < CAVE_LAYERS; ++k) {
            const bool open = c.cave_top[k] > c.cave_floor[k];
            assert(!open || c.cave_top[k] - c.cave_floor[k] >= 3);
            if (i) assert(std::abs(c.cave_floor[k] - patch.at(i - 1, j).cave_floor[k]) <= 1);
            if (j) assert(std::abs(c.cave_floor[k] - patch.at(i, j - 1).cave_floor[k]) <= 1);
        }
        assert(column_block(c, WORLD_BOTTOM) == STONE && column_block(c, WORLD_BOTTOM - 1) == AIR);
        assert(column_block(c, c.ground) == AIR && column_block(c, WORLD_TOP - 1) == AIR);
        if (c.ground == c.height) {
            assert(column_block(c, c.height - 1) == (c.soil > 0 ? TURF : STONE));
            // Soil lies under the turf, unless a cave roof cuts it short.
            for (int d = 2; d <= c.soil && column_block(c, c.height - d) != AIR; ++d) assert(column_block(c, c.height - d) == SOIL);
            if (c.soil > 0) assert(column_block(c, c.height - 2) == SOIL);
        }
    }
}

// Walk the surface from the spawn point: up one block at a time, down any drop.
// Returns the share of columns reached, and of those, the share with a way back.
static void check_walkable(uint32_t seed, int radius) {
    const Spawn spawn = world_spawn(seed);
    assert(spawn.found && std::abs(spawn.x) < 64 && std::abs(spawn.z) < 64);
    const Patch patch(seed, spawn.x - radius, spawn.z - radius, 2 * radius);
    const int n = patch.size;
    const auto flood = [&](bool backwards) {
        std::vector<char> seen(size_t(n) * n);
        std::queue<int> next;
        next.push(radius * n + radius);
        seen[next.front()] = 1;
        while (!next.empty()) {
            const int here = next.front(), i = here % n, j = here / n;
            next.pop();
            const int steps[][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
            for (const auto &s : steps) {
                const int a = i + s[0], b = j + s[1];
                if (a < 0 || b < 0 || a >= n || b >= n || seen[size_t(b) * n + a]) continue;
                const int climb = patch.at(a, b).ground - patch.at(i, j).ground;
                if ((backwards ? -climb : climb) > 1) continue;
                seen[size_t(b) * n + a] = 1;
                next.push(b * n + a);
            }
        }
        return seen;
    };
    const auto reached = flood(false), returns = flood(true);
    long total = 0, both = 0;
    for (size_t i = 0; i < reached.size(); ++i) { total += reached[i]; both += reached[i] && returns[i]; }
    const double reach = double(total) / reached.size(), back = double(both) / total;
    std::cout << "Seed " << seed << ": " << std::setprecision(5) << 100 * reach << "% of the surface can be walked to, " << 100 * back << "% of it back\n";
    assert(reach > 0.995 && back > 0.985);
}

// The densest generated region stays far below the limit that refuses edits.
static void check_detail(uint32_t seed, int x, int z) {
    const Patch patch(seed, x - 1, z - 1, 34);
    std::vector<uint16_t> blocks(34 * 34 * 34);
    for (int bottom = WORLD_BOTTOM; bottom < 128; bottom += 32) {
        for (int j = 0; j < 34; ++j) for (int i = 0; i < 34; ++i) for (int y = 0; y < 34; ++y)
            blocks[y + 34 * (i + 34 * j)] = column_block(patch.at(i, j), bottom - 1 + y);
        assert(count_faces(blocks.data(), 34, 34, 34) < MAX_FACES / 2);
    }
}

int main() {
    // Independent reference points for rounding below zero.
    assert(floor_div(-1, 16) == -1 && floor_div(-16, 16) == -1 && floor_div(-17, 16) == -2 && floor_div(15, 16) == 0);
    for (const uint32_t seed : { 1u, 2u, 7u, 20261221u, 0xFFFFFFFFu }) {
        check_shape(seed, -300, -300, 600);
        check_shape(seed, WORLD_RADIUS - 130, -WORLD_RADIUS, 130);
        check_shape(seed, -WORLD_RADIUS, WORLD_RADIUS - 130, 130);
        check_walkable(seed, 320);
        for (int z = -256; z < 256; z += 32) for (int x = -256; x < 256; x += 32) check_detail(seed, x, z);
    }
    if (world_fingerprint() != REFERENCE_FINGERPRINT) {
        std::cout << "Generated world changed: 0x" << std::hex << world_fingerprint() << "\n";
        return 1;
    }
    std::cout << "Generated worlds are walkable, bounded and unchanged\n";
}
