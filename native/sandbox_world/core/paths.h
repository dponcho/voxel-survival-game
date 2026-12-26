#pragma once
#include "physics.h"
#include "survival.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cairn {
// Finds ways for creatures from cell to cell: over the ground, up steps of one block, down
// small cliffs and through water, around everything that hurts. It looks at a limited number
// of places and then settles for the nearest one that it has found.
class Paths {
public:
    struct Cell { int x, y, z; };
    struct Walker {
        int wide = 1, high = 2; // In cells. The place of a wide one is its corner with the lowest X and Z.
        int falls = 3;          // So many blocks down it dares to jump.
        bool opens_doors = false;
    };
    static constexpr int MOST_NODES = 1400;

    // Whether a body can be in a cell with this block. There is room beside an open door, a ladder or a board that stands at a side.
    static constexpr bool is_free(uint16_t block) {
        if (block == Physics::Ground::UNKNOWN || hurts(block)) return false;
        const Shape s = shape_of(block);
        return !is_solid(block) || s == Shape::LADDER || (is_open(block) && (s == Shape::DOOR || s == Shape::TRAPDOOR));
    }
    // Whether it can stand on one. Fences and the like are too high to get onto, and boards at a side carry nobody.
    static constexpr bool carries(uint16_t block) {
        const Shape s = shape_of(block);
        return is_solid(block) && !is_free(block) && s != Shape::FENCE && s != Shape::WALL && s != Shape::FENCE_GATE && s != Shape::PANE && s != Shape::DOOR;
    }
    static constexpr bool hurts(uint16_t block) {
        return is_lava(block) || block == FIRE || block == SOUL_FIRE || block == CACTUS || block == MAGMA || is_berry_bush(block) || block == POWDER_SNOW;
    }
    static bool fits(Physics::Ground &ground, const Walker &who, int x, int y, int z) {
        for (int k = 0; k < who.wide; ++k) for (int i = 0; i < who.wide; ++i) for (int j = 0; j < who.high; ++j)
            if (const uint16_t block = ground.get(x + i, y + j, z + k); !is_free(block) && !(who.opens_doors && shape_of(block) == Shape::DOOR && opens_by_hand(block))) return false;
        return true;
    }
    // Whether it has something harmless to stand on, or water to swim in.
    static bool rests(Physics::Ground &ground, const Walker &who, int x, int y, int z) {
        bool found = false;
        for (int k = 0; k < who.wide; ++k) for (int i = 0; i < who.wide; ++i) {
            const uint16_t below = ground.get(x + i, y - 1, z + k);
            if (hurts(below)) return false;
            found = found || carries(below) || is_water(ground.get(x + i, y, z + k));
        }
        return found;
    }

    // Looks for a way that ends within so many steps of the goal. It leaves out the first cell.
    // Returns whether it gets there. If not, it leads as near as possible, or nowhere. "looks"
    // becomes the number of cells it has looked at.
    bool find(Physics::Ground &ground, const Walker &who, Cell from, Cell to, int within, int most_looks, std::vector<Cell> &way, int &looks) {
        way.clear();
        nodes.clear();
        heap.clear();
        std::fill(std::begin(table), std::end(table), int16_t(-1));
        origin = from;
        const auto left = [&](const Cell &c) { // How far it is from there at least.
            const float x = float(std::abs(c.x - to.x)), y = float(std::abs(c.y - to.y)), z = float(std::abs(c.z - to.z));
            return std::max(x, z) + 0.414f * std::min(x, z) + 0.5f * y;
        };
        visit(from, -1, 0, left(from));
        int best = 0;
        bool arrives = false;
        for (looks = 0; !heap.empty() && looks < most_looks;) {
            std::pop_heap(heap.begin(), heap.end());
            const int here = heap.back().node;
            heap.pop_back();
            if (nodes[size_t(here)].done) continue;
            nodes[size_t(here)].done = true;
            ++looks;
            const Cell c = nodes[size_t(here)].cell;
            const float spent = nodes[size_t(here)].spent;
            if (nodes[size_t(here)].left < nodes[size_t(best)].left) best = here;
            if (std::abs(c.x - to.x) + std::abs(c.y - to.y) + std::abs(c.z - to.z) <= within) { best = here; arrives = true; break; }
            const bool can_jump = fits(ground, who, c.x, c.y + 1, c.z);
            bool level[4]{};
            for (int side = 0; side < 4; ++side) {
                Cell n{ c.x + WAYS[side][0], c.y, c.z + WAYS[side][1] };
                if (!arrive(ground, who, n, can_jump)) continue;
                level[side] = n.y == c.y;
                visit(n, here, spent + 1 + trouble(ground, n) + 0.5f * float(std::abs(n.y - c.y)), left(n));
            }
            for (int side = 0; side < 4; ++side) {
                const int next = (side + 1) & 3;
                if (!level[side] || !level[next]) continue;
                const Cell n{ c.x + WAYS[side][0] + WAYS[next][0], c.y, c.z + WAYS[side][1] + WAYS[next][1] };
                if (fits(ground, who, n.x, n.y, n.z) && rests(ground, who, n.x, n.y, n.z)) visit(n, here, spent + 1.414f + trouble(ground, n), left(n));
            }
        }
        for (int at = best; at > 0; at = nodes[size_t(at)].from) way.push_back(nodes[size_t(at)].cell);
        std::reverse(way.begin(), way.end());
        return arrives;
    }

private:
    static constexpr int WAYS[4][2] = { { -1, 0 }, { 0, -1 }, { 1, 0 }, { 0, 1 } }; // Each beside the next.
    struct Node { Cell cell; float spent, left; int from; bool done; };
    struct Entry {
        float worth;
        int node;
        bool operator<(const Entry &other) const { return worth > other.worth; } // The cheapest on top.
    };
    static constexpr int SLOTS = 4096, FAR_AWAY = 64;

    // Somebody steps into this cell from beside it. They climb up a block, or go down to the
    // ground or up to the surface of the water. False if they cannot.
    static bool arrive(Physics::Ground &ground, const Walker &who, Cell &n, bool can_jump) {
        if (!fits(ground, who, n.x, n.y, n.z)) {
            if (!can_jump || !fits(ground, who, n.x, n.y + 1, n.z) || !rests(ground, who, n.x, n.y + 1, n.z)) return false;
            ++n.y;
            return true;
        }
        for (int down = 0; !rests(ground, who, n.x, n.y, n.z); ++down) {
            if (down == who.falls || !fits(ground, who, n.x, n.y - 1, n.z)) return false;
            --n.y;
        }
        for (int up = 0; up < 4 && is_water(ground.get(n.x, n.y, n.z)) && is_water(ground.get(n.x, n.y + 1, n.z)) && fits(ground, who, n.x, n.y + 1, n.z); ++up) ++n.y;
        return true;
    }
    // Nobody likes to get wet, or to walk right beside something that hurts.
    static float trouble(Physics::Ground &ground, const Cell &n) {
        float sum = is_water(ground.get(n.x, n.y, n.z)) ? 4 : 0;
        for (const int(&way)[2] : WAYS) if (hurts(ground.get(n.x + way[0], n.y, n.z + way[1])) || hurts(ground.get(n.x + way[0], n.y - 1, n.z + way[1]))) return sum + 6;
        return sum;
    }
    void visit(const Cell &c, int from, float spent, float left) {
        const int x = c.x - origin.x + FAR_AWAY, y = c.y - origin.y + FAR_AWAY, z = c.z - origin.z + FAR_AWAY;
        if (x < 0 || y < 0 || z < 0 || x >= 2 * FAR_AWAY || y >= 2 * FAR_AWAY || z >= 2 * FAR_AWAY) return;
        size_t slot = size_t(uint32_t(x | y << 7 | z << 14) * 2654435761u >> 20);
        for (;; slot = (slot + 1) % SLOTS) {
            const int known = table[slot];
            if (known < 0) break;
            Node &n = nodes[size_t(known)];
            if (n.cell.x != c.x || n.cell.y != c.y || n.cell.z != c.z) continue;
            if (n.done || n.spent <= spent) return;
            n.spent = spent;
            n.from = from;
            heap.push_back({ spent + left, known });
            std::push_heap(heap.begin(), heap.end());
            return;
        }
        if (nodes.size() >= size_t(MOST_NODES)) return;
        table[slot] = int16_t(nodes.size());
        heap.push_back({ spent + left, int(nodes.size()) });
        std::push_heap(heap.begin(), heap.end());
        nodes.push_back({ c, spent, left, from, false });
    }

    Cell origin{ 0, 0, 0 };
    std::vector<Node> nodes;
    std::vector<Entry> heap;
    int16_t table[SLOTS];
};
} // namespace cairn
