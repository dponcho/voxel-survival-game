#include "../../native/sandbox_world/core/features.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <vector>

using namespace cairn;

struct Cell {
    int x, y, z;
    uint16_t block;
    bool operator==(const Cell &o) const { return x == o.x && y == o.y && z == o.z && block == o.block; }
};
static std::vector<Cell> blocks_of(int kind, uint32_t roll, int x, int y, int z, bool nest = false) {
    std::vector<Cell> cells;
    build_feature({ uint8_t(kind), x, y, z, roll, nest }, [&](int dx, int dy, int dz, uint16_t block) { cells.push_back({ dx, dy, dz, block }); });
    return cells;
}
static bool is_vine(uint16_t block) { return shape_of(block) == Shape::VINE; }

// What each kind has to look like.
struct Rule {
    uint16_t wood, leaves;
    int least, most;
    bool by_logs;  // Whether that is the length of the trunk or the height of the whole.
    int clear;     // No leaves are lower.
    bool wide;     // The trunk is two blocks wide.
    bool diagonal; // Logs may touch at their edges and corners only.
};
static const Rule RULES[FEATURE_KINDS] = {
    { OAK_WOOD, OAK_LEAVES, 4, 6, true, 2, false, false },           // OAK
    { OAK_WOOD, OAK_LEAVES, 8, 13, false, 2, false, true },          // BIG_OAK
    { OAK_WOOD, OAK_LEAVES, 5, 7, false, 2, false, false },          // SWAMP_OAK
    { BIRCH_WOOD, BIRCH_LEAVES, 5, 7, true, 2, false, false },       // BIRCH
    { BIRCH_WOOD, BIRCH_LEAVES, 8, 12, true, 2, false, false },      // TALL_BIRCH
    { SPRUCE_WOOD, SPRUCE_LEAVES, 7, 11, false, 1, false, false },   // SPRUCE
    { SPRUCE_WOOD, SPRUCE_LEAVES, 8, 12, false, 2, false, false },   // PINE
    { SPRUCE_WOOD, SPRUCE_LEAVES, 14, 24, false, 2, true, false },   // MEGA_SPRUCE
    { SPRUCE_WOOD, SPRUCE_LEAVES, 14, 24, false, 2, true, false },   // MEGA_PINE
    { JUNGLE_WOOD, JUNGLE_LEAVES, 6, 12, true, 2, false, false },    // JUNGLE_TREE
    { JUNGLE_WOOD, OAK_LEAVES, 2, 3, false, 0, false, false },       // JUNGLE_BUSH
    { JUNGLE_WOOD, JUNGLE_LEAVES, 14, 26, false, 2, true, false },   // MEGA_JUNGLE
    { ACACIA_WOOD, ACACIA_LEAVES, 5, 8, false, 2, false, true },     // ACACIA_TREE
    { DARK_OAK_WOOD, DARK_OAK_LEAVES, 6, 8, false, 2, true, false }, // DARK_OAK_TREE
    { MUSHROOM_STEM, RED_CAP, 4, 6, true, 2, false, false },         // RED_GIANT_MUSHROOM
    { MUSHROOM_STEM, BROWN_CAP, 4, 6, true, 2, false, false },       // BROWN_GIANT_MUSHROOM
    { CACTUS, AIR, 1, 3, true, 0, false, false },                    // CACTUS_COLUMN
    { SUGAR_CANE, AIR, 2, 4, true, 0, false, false },                // SUGAR_CANES
    { MOSSY_COBBLE, AIR, 1, 3, false, 0, false, false },             // BOULDER
    { PACKED_ICE, AIR, 6, 14, false, 0, false, false },              // ICE_SPIKE
    { PACKED_ICE, AIR, 20, 34, false, 0, false, false },             // TALL_ICE_SPIKE
    { BAMBOO, BAMBOO_TOP, 5, 16, false, 3, false, false },           // BAMBOO_POST
    { MANGROVE_WOOD, MANGROVE_LEAVES, 3, 5, true, 3, false, true },  // MANGROVE
    { MANGROVE_WOOD, MANGROVE_LEAVES, 6, 10, true, 4, false, true }, // TALL_MANGROVE
    { OAK_WOOD, AZALEA_LEAVES, 4, 6, true, 3, false, false },        // AZALEA_TREE
};
// Mangroves stand on roots that go into the ground around an open middle.
static bool is_rooted(int kind) { return kind == MANGROVE || kind == TALL_MANGROVE; }

// One feature in a box with a free border all around.
struct Drawing {
    static constexpr int SIDE = 2 * MAX_FEATURE_REACH + 3, LOW = -6, TALL = 42;
    std::vector<uint16_t> blocks = std::vector<uint16_t>(SIDE * SIDE * TALL);
    static size_t index(int x, int y, int z) { return size_t(((y - LOW) * SIDE + z + SIDE / 2) * SIDE + x + SIDE / 2); }
    static size_t index(const Cell &c) { return index(c.x, c.y, c.z); }
    uint16_t at(int x, int y, int z) const { return blocks[index(x, y, z)]; }
    // How many steps each cell is away from the nearest cell that starts, or -1 if no way leads there.
    template <class Start, class Opens>
    std::vector<int> walk(const std::vector<Cell> &cells, Start starts, Opens opens) const {
        std::vector<int> steps(blocks.size(), -1);
        std::vector<Cell> line;
        for (const Cell &c : cells) if (starts(c)) { steps[index(c)] = 0; line.push_back(c); }
        for (size_t n = 0; n < line.size(); ++n) {
            const Cell from = line[n];
            for (int dy = -1; dy <= 1; ++dy) for (int dz = -1; dz <= 1; ++dz) for (int dx = -1; dx <= 1; ++dx) {
                const Cell to = { from.x + dx, from.y + dy, from.z + dz, at(from.x + dx, from.y + dy, from.z + dz) };
                const bool beside = std::abs(dx) + std::abs(dy) + std::abs(dz) == 1;
                if (to.block == AIR || steps[index(to)] >= 0 || !opens(from, to, beside)) continue;
                steps[index(to)] = steps[index(from)] + 1;
                line.push_back(to);
            }
        }
        return steps;
    }
};

static void check_kind(int kind, int rolls, int close_looks) {
    const Rule &rule = RULES[kind];
    const Reach &reach = FEATURE_REACH[kind];
    const bool is_tree = kind <= DARK_OAK_TREE || kind >= MANGROVE;
    int across = 0, down = 0, up = 0, least = 99, most = 0;
    std::vector<Drawing> different;
    Drawing d;
    for (int n = 0; n < rolls; ++n) {
        const uint32_t roll = uint32_t(n) * 2654435761u;
        const std::vector<Cell> cells = blocks_of(kind, roll, 0, 0, 0);
        for (const Cell &c : cells) {
            assert(std::abs(c.x) <= reach.across && std::abs(c.z) <= reach.across && -c.y <= reach.down && c.y <= reach.up);
            across = std::max({ across, std::abs(c.x), std::abs(c.z) });
            down = std::max(down, -c.y);
            up = std::max(up, c.y);
        }
        if (n >= close_looks) continue; // Rare shapes only have to stay in bounds.

        assert(cells == blocks_of(kind, roll, -8192, 191, 12345));
        std::fill(d.blocks.begin(), d.blocks.end(), uint16_t(AIR));
        int top = 0, logs = 0, lowest = 99, west = 0, east = 0, north = 0, south = 0;
        for (const Cell &c : cells) {
            assert(c.block != AIR && (c.block == rule.wood || c.block == rule.leaves || is_vine(c.block) ||
                    (kind == JUNGLE_TREE && shape_of(c.block) == Shape::POD) || (is_rooted(kind) && (c.block == MANGROVE_ROOTS || c.block == MOSS_COVER || c.block == PROPAGULE)) ||
                    (kind == AZALEA_TREE && (c.block == FLOWERING_LEAVES || (c.block == ROOTED_SOIL && c.x == 0 && c.y < 0 && c.z == 0)))));
            assert(d.blocks[Drawing::index(c)] == AIR); // Each cell is set once.
            d.blocks[Drawing::index(c)] = c.block;
            top = std::max(top, c.y);
            if (c.block == rule.leaves || c.block == FLOWERING_LEAVES) lowest = std::min(lowest, c.y);
            west = std::min(west, c.x); east = std::max(east, c.x); north = std::min(north, c.z); south = std::max(south, c.z);
        }
        int foot = 0; // The lowest block of the trunk.
        while (is_rooted(kind) && d.at(0, foot, 0) != rule.wood) ++foot;
        while (d.at(0, foot + logs, 0) == rule.wood) ++logs;
        if (is_rooted(kind)) assert(foot >= 2 && foot <= 5 && d.at(0, foot - 1, 0) == MANGROVE_ROOTS && d.at(0, 0, 0) != rule.wood);
        const int height = rule.by_logs ? logs : top + 1;
        least = std::min(least, height); most = std::max(most, height);
        assert(logs > 0 && lowest >= rule.clear);
        // Wide trunks reach a little into the ground. Nothing else that grows does.
        if (rule.wide) for (int y = -2; y < logs; ++y)
            assert(d.at(0, y, 0) == rule.wood && d.at(1, y, 0) == rule.wood && d.at(0, y, 1) == rule.wood && d.at(1, y, 1) == rule.wood);
        if (kind <= SUGAR_CANES) for (const Cell &c : cells) assert(c.y >= 0 || (rule.wide && c.x >= 0 && c.x <= 1 && c.z >= 0 && c.z <= 1));
        if (kind == MEGA_PINE) assert(lowest * 3 >= (top + 1) * 2 - 2); // Its leaves keep to the top third.
        const int span = std::max(east - west, south - north) + 1;
        if (kind == BOULDER) assert(span >= 2 && span <= 4 && d.at(0, -1, 0) == MOSSY_COBBLE);

        // Everything holds together, down to the first block or to the ends of the roots.
        const std::vector<int> held = d.walk(cells, [&](const Cell &c) { return is_rooted(kind) ? c.y == -reach.down : c.x == 0 && c.y == 0 && c.z == 0; },
                [&](const Cell &from, const Cell &to, bool beside) { return beside || (rule.diagonal && from.block == rule.wood && to.block == rule.wood); });
        // Leaves too far from a log of their tree would wither.
        const std::vector<int> fed = d.walk(cells, [&](const Cell &c) { return c.block == rule.wood; },
                [&](const Cell &, const Cell &to, bool beside) { return beside && is_leaves(to.block); });
        for (const Cell &c : cells) {
            assert(held[Drawing::index(c)] >= 0);
            if (is_leaves(c.block)) assert(fed[Drawing::index(c)] >= 0 && fed[Drawing::index(c)] <= 6);
            if (c.block == MOSS_COVER) assert(d.at(c.x, c.y - 1, c.z) == MANGROVE_ROOTS);
            if (c.block == PROPAGULE) assert(is_cube(d.at(c.x, c.y + 1, c.z)));
            const int side = clings_to(c.block);
            if (side < 0) continue;
            const uint16_t behind = d.at(c.x + (side == 1) - (side == 0), c.y, c.z + (side == 3) - (side == 2));
            assert(is_vine(c.block) ? is_cube(behind) || d.at(c.x, c.y + 1, c.z) == c.block : behind == rule.wood);
        }

        // Look for four trees of which any two differ in at least a fifth of their blocks.
        if (is_tree && different.size() < 4 && std::all_of(different.begin(), different.end(), [&](const Drawing &o) {
                size_t changed = 0;
                for (size_t i = 0; i < d.blocks.size(); ++i) changed += d.blocks[i] != o.blocks[i];
                return 5 * changed >= cells.size(); }))
            different.push_back(d);
    }
    // The table cuts nothing off, and asks for no more than is needed.
    assert(across == reach.across && down == reach.down && up == reach.up && across <= MAX_FEATURE_REACH);
    assert(least == rule.least && most == rule.most);
    assert(!is_tree || different.size() == 4);
}

// A nest hangs on the trunk below the leaves and changes nothing else about the tree.
static void check_nests() {
    int found = 0;
    for (const int kind : { OAK, BIG_OAK, BIRCH }) for (uint32_t n = 0; n < 500; ++n) {
        const std::vector<Cell> bare = blocks_of(kind, n * 2654435761u, 0, 0, 0);
        std::vector<Cell> cells = blocks_of(kind, n * 2654435761u, 0, 0, 0, true);
        if (cells.size() == bare.size()) continue; // A branch is in the way.
        const Cell nest = cells.back();
        cells.pop_back();
        ++found;
        assert(cells == bare && nest.block == BEE_NEST && nest.y >= 1 && std::abs(nest.x) + std::abs(nest.z) == 1);
        assert(std::any_of(bare.begin(), bare.end(), [&](const Cell &c) { return c == Cell{ 0, nest.y, 0, c.block } && !is_leaves(c.block); }));
        for (const Cell &c : bare) assert(!is_leaves(c.block) || c.y > nest.y);
    }
    assert(found > 1400);
}

int main() {
    constexpr int ROLLS = 6000;
    check_nests();
    for (int kind = 0; kind < FEATURE_KINDS; ++kind) check_kind(kind, ROLLS, 1000);
    std::cout << "Features hold together, vary, stay in reach and leave room to walk: " << int(FEATURE_KINDS) << " kinds, " << ROLLS << " of each\n";
}
