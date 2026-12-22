#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace cairn {
// Chooses which waiting render regions are meshed next: regions the player just
// changed, then missing ones from the nearest outwards, then everything else.
struct MeshCandidate {
    int32_t x = 0, y = 0, z = 0;
    bool wanted = false;  // Something is looking at this region.
    bool loaded = false;  // It already shows a mesh, possibly an older one.
};
inline unsigned mesh_urgency(const MeshCandidate &c) {
    if (!c.wanted) return 2;
    return c.loaded ? 0 : 1;
}
// Distance from a point to the nearest part of a region.
inline double region_distance_squared(int32_t x, int32_t y, int32_t z, const double *origin, int side) {
    const int32_t region[] = { x, y, z };
    double sum = 0;
    for (unsigned axis = 0; axis < 3; ++axis) {
        const double begin = double(region[axis]) * side;
        const double gap = std::max({ begin - origin[axis], origin[axis] - (begin + side), 0.0 });
        sum += gap * gap;
    }
    return sum;
}
// Writes the visiting order: the `first` most urgent regions, then all others as
// they came. Thousands may be waiting at a large render distance, and only a few
// start in each frame. Returns false if the origin is not a real position.
inline bool mesh_order(const std::vector<MeshCandidate> &pending, const double *origin, int side, size_t first,
        std::vector<uint32_t> &order) {
    for (unsigned axis = 0; axis < 3; ++axis) if (!std::isfinite(origin[axis])) return false;
    const uint32_t count = uint32_t(pending.size());
    first = std::min<size_t>(first, count);
    std::vector<double> distance(count);
    order.resize(count);
    for (uint32_t i = 0; i < count; ++i) {
        order[i] = i;
        distance[i] = region_distance_squared(pending[i].x, pending[i].y, pending[i].z, origin, side);
    }
    // The original position breaks ties, so equal urgency stays first come, first served.
    std::partial_sort(order.begin(), order.begin() + first, order.end(), [&](uint32_t a, uint32_t b) {
        const unsigned ua = mesh_urgency(pending[a]), ub = mesh_urgency(pending[b]);
        if (ua != ub) return ua < ub;
        if (ua == 1 && distance[a] != distance[b]) return distance[a] < distance[b];
        return a < b;
    });
    std::vector<char> chosen(count);
    for (size_t i = 0; i < first; ++i) chosen[order[i]] = 1;
    for (uint32_t i = 0; i < count; ++i) if (!chosen[i]) order[first++] = i;
    return true;
}
} // namespace cairn
