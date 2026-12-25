#pragma once
#include "blocks.h"
#include "touch.h"
#include <algorithm>
#include <cmath>

namespace cairn {
// Straight lines: what somebody looks at, whether a creature sees the player, and where an
// arrow gets stuck. A line begins at a place and leads along "way". Shares of it run from 0,
// where it begins, to 1, where it ends.
constexpr double BEYOND = 2; // For what it never meets.

// The share of the line after which it enters a box, 0 if it begins inside, or BEYOND. "side"
// becomes the axis of the face it goes through, times two, plus one if that is the lower face.
inline double enters(const Box &box, const double (&from)[3], const double (&way)[3], int &side) {
    double first = 0, last = 1;
    for (int a = 0; a < 3; ++a) {
        if (std::abs(way[a]) < 1e-12) {
            if (from[a] <= box.from[a] || from[a] >= box.to[a]) return BEYOND;
            continue;
        }
        double in = (box.from[a] - from[a]) / way[a], out = (box.to[a] - from[a]) / way[a];
        if (in > out) std::swap(in, out);
        if (in > first) { first = in; side = 2 * a + int(way[a] > 0); }
        last = std::min(last, out);
    }
    return first <= last ? first : BEYOND;
}

struct Meeting {
    double share = BEYOND;
    int cell[3]{};
    int side = 0;
    uint16_t block = AIR;
    bool happens() const { return share <= 1; }
};
// The first solid block on a line. What is not loaded counts as solid. "get(x, y, z)" gives the blocks.
template <class Get>
Meeting first_solid(const Get &get, const double (&from)[3], const double (&way)[3]) {
    Meeting m;
    double next[3], gap[3];
    for (int a = 0; a < 3; ++a) {
        m.cell[a] = int(std::floor(from[a]));
        gap[a] = way[a] == 0 ? 1e30 : std::abs(1 / way[a]);
        next[a] = way[a] == 0 ? 1e30 : (way[a] > 0 ? m.cell[a] + 1 - from[a] : from[a] - m.cell[a]) * gap[a];
    }
    for (double at = 0;;) {
        m.block = get(m.cell[0], m.cell[1], m.cell[2]);
        if (is_cube(m.block)) { m.share = at; return m; }
        if (is_solid(m.block)) {
            Box box = box_of(m.block);
            for (int a = 0; a < 3; ++a) { box.from[a] += m.cell[a]; box.to[a] += m.cell[a]; }
            if (const double share = enters(box, from, way, m.side); share <= 1) { m.share = share; return m; }
        }
        const int a = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : next[1] < next[2] ? 1 : 2;
        if (next[a] > 1) break;
        at = next[a];
        next[a] += gap[a];
        m.cell[a] += way[a] > 0 ? 1 : -1;
        m.side = 2 * a + int(way[a] > 0);
    }
    return Meeting();
}
} // namespace cairn
