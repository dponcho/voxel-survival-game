#pragma once
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <cstdint>

namespace cairn {
// Portals between the overworld and the Nether, by the rules of Java Edition: a frame of
// obsidian around at least 2 x 3 free blocks and at most 21 x 21. Its corners do not matter.
// One block in the Nether is as far as eight in the overworld.
struct Portal {
    static constexpr int LEAST_WIDE = 2, LEAST_HIGH = 3, MOST = 21, SCALE = 8;
    int x = 0, y = 0, z = 0; // The lowest block of its film with the smallest X and Z.
    bool along_x = true;     // Otherwise it runs along Z.
    int wide = 0, high = 0;
    bool is_there() const { return wide > 0; }
    uint16_t film() const { return along_x ? PORTAL_X : PORTAL_Z; }
    // Calls visit(x, y, z, is_frame) for its film and the frame around it, which begins one
    // block before it. Corners are left out.
    template <class Visit>
    void each_cell(Visit visit) const {
        for (int j = -1; j <= high; ++j) for (int i = -1; i <= wide; ++i) {
            const bool aside = i < 0 || i == wide, above = j < 0 || j == high;
            if (!(aside && above)) visit(x + (along_x ? i : 0), y + j, z + (along_x ? 0 : i), aside || above);
        }
    }
};

constexpr bool gives_way_to_film(uint16_t block) { return block == AIR || block == FIRE || block == SOUL_FIRE; }

// The frame around a free block, or nothing. "get(x, y, z)" gives the blocks.
template <class Get>
Portal frame_around(const Get &get, int x, int y, int z, bool along_x) {
    const auto block = [&](int i, int j) { return uint16_t(get(x + (along_x ? i : 0), y + j, z + (along_x ? 0 : i))); };
    const auto is_free = [&](int i, int j) { return gives_way_to_film(block(i, j)); };
    const auto is_frame = [&](int i, int j) { return block(i, j) == OBSIDIAN; };
    int floor = 0;
    while (floor > -Portal::MOST && is_free(0, floor - 1)) --floor;
    if (!is_free(0, 0) || !is_frame(0, floor - 1)) return {};
    // Along the sill to both sides.
    int from = 0, to = 0;
    while (to - from < Portal::MOST && is_free(from - 1, floor) && is_frame(from - 1, floor - 1)) --from;
    while (to - from < Portal::MOST && is_free(to + 1, floor) && is_frame(to + 1, floor - 1)) ++to;
    const int wide = to - from + 1;
    if (wide < Portal::LEAST_WIDE || wide > Portal::MOST) return {};
    for (int high = 0; high <= Portal::MOST; ++high) {
        int frame = 0, free = 0;
        for (int i = from; i <= to; ++i) { frame += is_frame(i, floor + high); free += is_free(i, floor + high); }
        if (frame == wide) return high < Portal::LEAST_HIGH ? Portal() : Portal{ x + (along_x ? from : 0), y + floor, z + (along_x ? 0 : from), along_x, wide, high };
        if (free < wide || !is_frame(from - 1, floor + high) || !is_frame(to + 1, floor + high)) return {};
    }
    return {};
}
// The same in both directions.
template <class Get>
Portal frame_around(const Get &get, int x, int y, int z) {
    const Portal found = frame_around(get, x, y, z, true);
    return found.is_there() ? found : frame_around(get, x, y, z, false);
}
// Whether all of its film is there.
template <class Get>
bool is_whole(const Get &get, const Portal &portal) {
    bool whole = portal.is_there();
    portal.each_cell([&](int x, int y, int z, bool is_frame) { whole = whole && (is_frame || get(x, y, z) == portal.film()); });
    return whole;
}

// Where a new portal comes out: the place nearest to a point, up to 16 blocks aside, where
// one of the smallest size stands free on solid ground, if possible with free ground before
// and behind it too. Between the heights "lowest" and "highest" everything has to be loaded.
// If there is none it has to be built into the air or the rock, on a platform of its own.
struct Site { Portal portal; bool needs_platform = false; };
template <class Get>
Site find_site(const Get &get, int x, int y, int z, bool along_x, int lowest, int highest) {
    constexpr int REACH = 16;
    const auto is_firm = [&](int i, int j, int k) { const uint16_t b = get(i, j, k); return b < BLOCK_COUNT && is_solid(b); };
    const auto is_free = [&](int i, int j, int k) { return get(i, j, k) == AIR; };
    // Room for the frame: four blocks wide and four high over solid ground, so far before it.
    const auto has_room = [&](int i, int j, int k, int before) {
        for (int a = -1; a < 3; ++a) {
            const int at_x = i + (along_x ? a : before), at_z = k + (along_x ? before : a);
            if (!is_firm(at_x, j - 1, at_z)) return false;
            for (int b = 0; b < 4; ++b) if (!is_free(at_x, j + b, at_z)) return false;
        }
        return true;
    };
    int64_t best = INT64_MAX, best_narrow = INT64_MAX;
    Portal wide, narrow;
    for (int k = z - REACH; k <= z + REACH; ++k) for (int i = x - REACH; i <= x + REACH; ++i) for (int j = lowest + 1; j + 4 <= highest; ++j) {
        const int64_t away = int64_t(i - x) * (i - x) + int64_t(j - y) * (j - y) + int64_t(k - z) * (k - z);
        if ((away >= best && away >= best_narrow) || !is_free(i, j, k) || !is_firm(i, j - 1, k) || !has_room(i, j, k, 0)) continue;
        const Portal here{ i, j, k, along_x, Portal::LEAST_WIDE, Portal::LEAST_HIGH };
        if (away < best && has_room(i, j, k, -1) && has_room(i, j, k, 1)) { best = away; wide = here; }
        if (away < best_narrow) { best_narrow = away; narrow = here; }
    }
    if (wide.is_there() || narrow.is_there()) return { wide.is_there() ? wide : narrow, false };
    return { { x, std::clamp(y, std::min(std::max(lowest + 1, 70), highest - 9), highest - 9), z, along_x, Portal::LEAST_WIDE, Portal::LEAST_HIGH }, true };
}
// Calls put(x, y, z, block) for everything that has to change so that a portal stands there.
template <class Put>
void raise(const Site &site, Put put) {
    const Portal &p = site.portal;
    if (site.needs_platform) for (int before = -1; before < 2; ++before) for (int a = 0; a < p.wide; ++a) for (int b = -1; b < p.high; ++b)
        put(p.x + (p.along_x ? a : before), p.y + b, p.z + (p.along_x ? before : a), uint16_t(b < 0 ? OBSIDIAN : AIR));
    // The frame with its corners first. A film without a frame would vanish.
    for (int b = -1; b <= p.high; ++b) for (int a = -1; a <= p.wide; ++a) if (a < 0 || a == p.wide || b < 0 || b == p.high) put(p.x + (p.along_x ? a : 0), p.y + b, p.z + (p.along_x ? 0 : a), uint16_t(OBSIDIAN));
    for (int b = 0; b < p.high; ++b) for (int a = 0; a < p.wide; ++a) put(p.x + (p.along_x ? a : 0), p.y + b, p.z + (p.along_x ? 0 : a), p.film());
}
} // namespace cairn
