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
    std::vector<int> cover; // Where the lowest block of a tree over each column is.
    Patch(uint32_t seed, int x, int z, int side) : x0(x), z0(z), size(side), columns(size_t(side) * side), cover(size_t(side) * side, WORLD_TOP) {
        for (int j = 0; j < side; ++j) for (int i = 0; i < side; ++i) columns[size_t(j) * side + i] = world_column(seed, x + i, z + j);
        trees_near(seed, x, z, side, side, [&](const Tree &t) {
            for (int j = std::max(0, t.z - z - TREE_REACH); j <= std::min(side - 1, t.z - z + TREE_REACH); ++j)
                for (int i = std::max(0, t.x - x - TREE_REACH); i <= std::min(side - 1, t.x - x + TREE_REACH); ++i)
                    for (int y = at(i, j).ground; y < TREES_TOP; ++y)
                        if (tree_block(t, x + i, y, z + j) != AIR) cover[size_t(j) * side + i] = std::min(cover[size_t(j) * side + i], y);
        });
    }
    const Column &at(int i, int j) const { return columns[size_t(j) * size + i]; }
    // Free blocks above the ground here, or above a higher neighbour's ground.
    int room(int i, int j, int ground) const { return cover[size_t(j) * size + i] - std::max(ground, at(i, j).ground); }
    bool open(int i, int j) const { return room(i, j, 0) >= 2; }
};

static void check_shape(uint32_t seed, int x, int z, int size) {
    const Patch patch(seed, x, z, size);
    for (int j = 0; j < size; ++j) for (int i = 0; i < size; ++i) {
        const Column &c = patch.at(i, j);
        assert(c.height >= SURFACE_BOTTOM && c.height < 100 && c.ground <= c.height && c.ground > WORLD_BOTTOM + 1);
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

// Trees stand on turf, apart from each other, and are the same however the world
// is cut into boxes.
static void check_trees(uint32_t seed, int x, int z, int size) {
    std::vector<Tree> trees;
    trees_near(seed, x, z, size, size, [&](const Tree &t) { trees.push_back(t); });
    for (const Tree &t : trees) {
        const Column c = world_column(seed, t.x, t.z);
        assert(t.base == c.height && c.ground == c.height && column_block(c, t.base - 1) == TURF);
        assert(t.clear >= 3 && t.clear <= 6 && t.base >= TREES_BOTTOM && t.base + t.clear + t.wide + 2 <= TREES_TOP);
        for (const Tree &o : trees) assert((o.x == t.x && o.z == t.z) || std::max(std::abs(o.x - t.x), std::abs(o.z - t.z)) >= 3);
    }
    constexpr int side = 48, low = 40, height = 72;
    std::vector<uint16_t> whole(size_t(side) * side * height), pieces(whole.size());
    const auto into = [&](std::vector<uint16_t> &out, int ox, int oy, int oz) {
        return [&out, ox, oy, oz](int i, int j, int k, uint16_t block) { out[size_t((oz + k) * side + ox + i) * height + oy + j] = block; };
    };
    build_box(seed, x, low, z, side, height, side, into(whole, 0, 0, 0));
    // Uneven pieces, built from the far corner back.
    for (int k = side - 6; k >= 0; k -= 6) for (int i = side - 16; i >= 0; i -= 16) for (int j = height - 8; j >= 0; j -= 8)
        build_box(seed, x + i, low + j, z + k, 16, 8, 6, into(pieces, i, j, k));
    assert(whole == pieces);
    for (int n = 0; n < 4000; ++n) {
        const uint32_t h = hash_cell(seed ^ 0xBEEFu, n, 0);
        const int i = h % side, k = (h >> 8) % side, j = (h >> 16) % height;
        assert(world_block(seed, x + i, low + j, z + k) == whole[size_t(k * side + i) * height + j]);
    }
}

// Walk the surface from the spawn point: up one block at a time, down any drop,
// round every trunk and under the leaves. Counts the open columns reached, and of
// those, the share with a way back.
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
                if ((backwards ? -climb : climb) > 1 || !patch.open(a, b)) continue;
                // Hopping up needs one more free block over the lower column, and
                // stepping down needs room at the height of the upper one.
                const int lower_i = climb > 0 ? i : a, lower_j = climb > 0 ? j : b, upper = std::max(patch.at(a, b).ground, patch.at(i, j).ground);
                if (climb != 0 && patch.room(lower_i, lower_j, upper) < 2) continue;
                seen[size_t(b) * n + a] = 1;
                next.push(b * n + a);
            }
        }
        return seen;
    };
    const auto reached = flood(false), returns = flood(true);
    long open = 0, wooded = 0, total = 0, both = 0;
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
        const size_t at = size_t(j) * n + i;
        open += patch.open(i, j); wooded += patch.cover[at] < WORLD_TOP;
        total += reached[at]; both += reached[at] && returns[at];
    }
    const double reach = double(total) / open, back = double(both) / total, woods = double(wooded) / reached.size();
    std::cout << "Seed " << seed << ": " << std::setprecision(4) << 100 * woods << "% of the surface is under trees, " << 100 * reach
              << "% of the open ground can be walked to, " << 100 * back << "% of it back\n";
    assert(reach > 0.995 && back > 0.985);
    // Woods and open country, on every seed.
    assert(woods > 0.08 && woods < 0.4);
}

// The densest generated region stays far below the limit that refuses edits.
static void check_detail(uint32_t seed, int x, int z) {
    for (int bottom = WORLD_BOTTOM; bottom < 128; bottom += 32) {
        std::vector<uint16_t> blocks(34 * 34 * 34);
        build_box(seed, x - 1, bottom - 1, z - 1, 34, 34, 34, [&](int i, int y, int j, uint16_t block) { blocks[y + 34 * (i + 34 * j)] = block; });
        assert(count_faces(blocks.data(), 34, 34, 34) < MAX_FACES / 2);
    }
}

int main() {
    // Independent reference points for rounding below zero.
    assert(floor_div(-1, 16) == -1 && floor_div(-16, 16) == -1 && floor_div(-17, 16) == -2 && floor_div(15, 16) == 0);
    for (const uint32_t seed : { 1u, 2u, 7u, 738u, 20261221u, 0xFFFFFFFFu }) {
        check_shape(seed, -300, -300, 600);
        check_shape(seed, WORLD_RADIUS - 130, -WORLD_RADIUS, 130);
        check_shape(seed, -WORLD_RADIUS, WORLD_RADIUS - 130, 130);
        check_trees(seed, -90, -60, 200);
        check_trees(seed, WORLD_RADIUS - 100, -WORLD_RADIUS, 100);
        check_walkable(seed, 320);
        for (int z = -256; z < 256; z += 32) for (int x = -256; x < 256; x += 32) check_detail(seed, x, z);
    }
    if (world_fingerprint() != REFERENCE_FINGERPRINT) {
        std::cout << "Generated world changed: 0x" << std::hex << world_fingerprint() << "\n";
        return 1;
    }
    std::cout << "Generated worlds are walkable, bounded and unchanged\n";
}
