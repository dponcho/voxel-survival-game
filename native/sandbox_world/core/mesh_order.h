#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace cairn {
// Chooses which waiting render regions are meshed next: regions the player just
// changed, then missing ones from the nearest outwards, then everything else.
constexpr size_t MESH_PENDING_CAP = 512;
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
// Writes the visiting order. Returns false, leaving first-come order in place,
// when the list is longer than the cap or the origin is not a real position.
inline bool mesh_order(const MeshCandidate *pending, size_t count, const double *origin, int side, uint16_t *order) {
    if (count > MESH_PENDING_CAP || side <= 0) return false;
    for (unsigned axis = 0; axis < 3; ++axis) if (!std::isfinite(origin[axis])) return false;
    std::array<double, MESH_PENDING_CAP> distance{};
    for (size_t i = 0; i < count; ++i) {
        order[i] = uint16_t(i);
        distance[i] = region_distance_squared(pending[i].x, pending[i].y, pending[i].z, origin, side);
    }
    // The original position breaks ties, so equal urgency stays first come, first served.
    std::sort(order, order + count, [&](uint16_t a, uint16_t b) {
        const unsigned ua = mesh_urgency(pending[a]), ub = mesh_urgency(pending[b]);
        if (ua != ub) return ua < ub;
        if (ua == 1 && distance[a] != distance[b]) return distance[a] < distance[b];
        return a < b;
    });
    return true;
}
} // namespace cairn
