#include "../../native/sandbox_world/core/mesh_order.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

using namespace cairn;

// Independent distance: clamp the point into the box and measure to it.
static double box_distance_squared(const MeshCandidate &c, const double *eye, int side) {
    const int32_t region[] = { c.x, c.y, c.z };
    double sum = 0;
    for (int a = 0; a < 3; ++a) {
        const double lo = double(region[a]) * side, hi = lo + side;
        const double nearest = eye[a] < lo ? lo : (eye[a] > hi ? hi : eye[a]);
        sum += (nearest - eye[a]) * (nearest - eye[a]);
    }
    return sum;
}

int main() {
    std::vector<MeshCandidate> pending;
    std::vector<uint32_t> order;
    std::mt19937 random(6109);
    const double eye[] = { 165.998474121094, 65.6510009765625, -10 };
    for (int side : { 16, 32 }) for (size_t count : { 1u, 3u, 500u, 6000u }) for (size_t first : { 0u, 4u, 32u, 7000u }) {
        pending.assign(count, {});
        size_t i = 0;
        for (auto &c : pending) {
            c = { int(random() % 51) - 25, int(random() % 8) - 2, int(random() % 51) - 25, i % 13 != 0, i % 11 == 0, i % 137 == 5 };
            ++i;
        }
        assert(mesh_order(pending, eye, side, first, order) && order.size() == count);
        std::vector<char> seen(count);
        const size_t urgent = std::min(first, count);
        for (size_t position = 0; position < count; ++position) {
            const size_t chosen = order[position];
            assert(chosen < count && !seen[chosen]++);
            if (position >= urgent) {
                // The rest wait in the order they came.
                assert(position == urgent || order[position - 1] < chosen);
                continue;
            }
            if (count > 500 && position >= 4) continue; // Checked against everything below, so keep it short.
            // Nothing left behind may be more urgent than what was chosen.
            for (size_t j = 0; j < count; ++j) if (!seen[j]) {
                const MeshUrgency a = mesh_urgency(pending[chosen]), b = mesh_urgency(pending[j]);
                assert(a <= b);
                if (a != b) continue;
                const double da = a == MISSING ? box_distance_squared(pending[chosen], eye, side) : 0;
                const double db = a == MISSING ? box_distance_squared(pending[j], eye, side) : 0;
                assert(da < db || (da == db && chosen < j));
            }
        }
    }
    assert(mesh_urgency({ 0, 0, 0, true, true, true }) < mesh_urgency({ 0, 0, 0, true, true, false }));
    pending.assign(600, { 7, 0, -1, true, false, false });
    assert(mesh_order(pending, eye, 32, 600, order));
    for (size_t i = 0; i < order.size(); ++i) assert(order[i] == i); // Ties keep their place in line.
    pending.clear();
    assert(mesh_order(pending, eye, 32, 4, order) && order.empty());
    for (double broken : { std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() }) {
        const double nowhere[] = { broken, 0, 0 };
        assert(!mesh_order(pending, nowhere, 32, 4, order));
    }
    std::cout << "Mesh order verified: the player's own work, then other changes, then nearest first, then first come\n";
}
