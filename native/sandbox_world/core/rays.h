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
// The first block on a line that "counts(block)". What is not loaded has to count too. "get(x, y, z)" gives the blocks.
template <class Get, class Counts>
Meeting first_on_line(const Get &get, const double (&from)[3], const double (&way)[3], Counts &&counts) {
    Meeting m;
    double next[3], gap[3];
    for (int a = 0; a < 3; ++a) {
        m.cell[a] = int(std::floor(from[a]));
        gap[a] = way[a] == 0 ? 1e30 : std::abs(1 / way[a]);
        next[a] = way[a] == 0 ? 1e30 : (way[a] > 0 ? m.cell[a] + 1 - from[a] : from[a] - m.cell[a]) * gap[a];
    }
    for (double at = 0;;) {
        m.block = get(m.cell[0], m.cell[1], m.cell[2]);
        if (counts(m.block)) {
            if (is_cube(m.block)) { m.share = at; return m; }
            Boxes boxes;
            boxes_of(get, m.cell[0], m.cell[1], m.cell[2], m.block, false, boxes);
            const int came_from = m.side;
            for (int n = 0; n < boxes.count; ++n) {
                Box &box = boxes.list[n];
                for (int a = 0; a < 3; ++a) { box.from[a] += m.cell[a]; box.to[a] += m.cell[a]; }
                int side = came_from;
                if (const double share = enters(box, from, way, side); share < m.share) { m.share = share; m.side = side; }
            }
            if (m.happens()) return m;
            m.share = BEYOND;
            m.side = came_from;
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
template <class Get>
Meeting first_solid(const Get &get, const double (&from)[3], const double (&way)[3]) {
    return first_on_line(get, from, way, [](uint16_t block) { return is_solid(block); });
}
// Whether somebody can aim at a block: at everything but liquids, plants in water and the films of portals.
constexpr bool can_be_aimed_at(uint16_t block) {
    const Shape s = shape_of(block);
    return s != Shape::NONE && s != Shape::LIQUID && s != Shape::WATER_PLANT && s != Shape::PORTAL && s != Shape::POOL;
}
// What somebody aims at. Whoever has their eyes inside of a block has that one before them, and
// sees the side of it that lies behind them.
template <class Get>
Meeting aimed_at(const Get &get, const double (&from)[3], const double (&way)[3]) {
    const int cell[3] = { int(std::floor(from[0])), int(std::floor(from[1])), int(std::floor(from[2])) };
    if (const uint16_t here = get(cell[0], cell[1], cell[2]); is_cube(here) || here == POWDER_SNOW) {
        Meeting m;
        m.share = 0;
        m.block = here;
        double nearest = 1e30;
        for (int a = 0; a < 3; ++a) {
            m.cell[a] = cell[a];
            const double back = std::abs(way[a]) < 1e-12 ? 1e30 : (way[a] > 0 ? from[a] - cell[a] : cell[a] + 1 - from[a]) / std::abs(way[a]);
            if (back < nearest) { nearest = back; m.side = 2 * a + int(way[a] > 0); }
        }
        return m;
    }
    return first_on_line(get, from, way, can_be_aimed_at);
}

// The edges of everything that a block takes up, as pairs of corners. Where its parts lie side by
// side there is none. "give(from, to)" gets one edge after the other.
template <class Give>
void edges_of(const Boxes &boxes, Give &&give) {
    // The planes that bound the parts cut the cell into fields, which are full or empty.
    constexpr int MOST = 2 * Boxes::MOST;
    double at[3][MOST];
    int count[3]{};
    for (int a = 0; a < 3; ++a) {
        for (int n = 0; n < boxes.count; ++n) { at[a][count[a]++] = boxes.list[n].from[a]; at[a][count[a]++] = boxes.list[n].to[a]; }
        std::sort(at[a], at[a] + count[a]);
        count[a] = int(std::unique(at[a], at[a] + count[a], [](double p, double q) { return q - p < 1e-6; }) - at[a]);
    }
    const auto is_full = [&](const int (&field)[3]) {
        double middle[3];
        for (int a = 0; a < 3; ++a) {
            if (field[a] < 0 || field[a] + 1 >= count[a]) return false;
            middle[a] = (at[a][field[a]] + at[a][field[a] + 1]) / 2;
        }
        for (int n = 0; n < boxes.count; ++n) {
            const Box &b = boxes.list[n];
            if (middle[0] > b.from[0] && middle[0] < b.to[0] && middle[1] > b.from[1] && middle[1] < b.to[1] && middle[2] > b.from[2] && middle[2] < b.to[2]) return true;
        }
        return false;
    };
    for (int a = 0; a < 3; ++a) {
        const int b = (a + 1) % 3, c = (a + 2) % 3;
        for (int j = 0; j < count[b]; ++j) for (int k = 0; k < count[c]; ++k) {
            int began = -1;
            for (int i = 0; i < count[a]; ++i) {
                bool is_edge = false;
                if (i + 1 < count[a]) {
                    int full = 0;
                    for (int n = 0; n < 4; ++n) {
                        int field[3];
                        field[a] = i;
                        field[b] = j - (n & 1);
                        field[c] = k - (n >> 1);
                        full |= int(is_full(field)) << n;
                    }
                    is_edge = full != 0 && full != 0b1111 && full != 0b0011 && full != 0b1100 && full != 0b0101 && full != 0b1010;
                }
                if (is_edge && began < 0) began = i;
                if (is_edge || began < 0) continue;
                double from[3], to[3];
                from[a] = at[a][began];
                to[a] = at[a][i];
                from[b] = to[b] = at[b][j];
                from[c] = to[c] = at[c][k];
                give(from, to);
                began = -1;
            }
        }
    }
}
} // namespace cairn
