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
    std::array<MeshCandidate, MESH_PENDING_CAP> pending{};
    std::array<uint16_t, MESH_PENDING_CAP> order{};
    std::mt19937 random(6109);
    const double eye[] = { 165.998474121094, 65.6510009765625, -10 };
    for (int side : { 16, 32 }) for (int trial = 0; trial < 60; ++trial) {
        for (size_t i = 0; i < pending.size(); ++i)
            pending[i] = { int(random() % 31) - 15, int(random() % 8) - 2, int(random() % 31) - 15, i % 13 != 0, i % 11 == 0 };
        assert(mesh_order(pending.data(), pending.size(), eye, side, order.data()));
        std::vector<char> seen(pending.size());
        for (size_t position = 0; position < order.size(); ++position) {
            const size_t chosen = order[position];
            assert(chosen < seen.size() && !seen[chosen]++);
            // Nothing left behind may be more urgent than what was chosen.
            for (size_t i = 0; i < pending.size(); ++i) if (!seen[i]) {
                const unsigned a = mesh_urgency(pending[chosen]), b = mesh_urgency(pending[i]);
                assert(a <= b);
                if (a != b) continue;
                const double da = a == 1 ? box_distance_squared(pending[chosen], eye, side) : 0;
                const double db = a == 1 ? box_distance_squared(pending[i], eye, side) : 0;
                assert(da < db || (da == db && chosen < i));
            }
        }
    }
    for (auto &c : pending) c = { 7, 0, -1, true, false };
    assert(mesh_order(pending.data(), pending.size(), eye, 32, order.data()));
    for (size_t i = 0; i < order.size(); ++i) assert(order[i] == i); // Ties keep their place in line.
    assert(!mesh_order(pending.data(), pending.size() + 1, eye, 32, order.data()));
    assert(!mesh_order(pending.data(), 1, eye, 0, order.data()));
    assert(mesh_order(pending.data(), 0, eye, 32, order.data()));
    for (double broken : { std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() }) {
        const double nowhere[] = { broken, 0, 0 };
        assert(!mesh_order(pending.data(), 1, nowhere, 32, order.data()));
    }
    std::cout << "Mesh order verified: changed regions, then nearest first, then first come\n";
}
