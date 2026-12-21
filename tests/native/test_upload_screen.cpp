// Offline full-height H2 geometry check. No engine timing or driver estimates.
#include "../../native/sandbox_world/core/mesh_batch.h"
#include "../../native/sandbox_world/core/viewer_demand.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

#ifdef NDEBUG
#error This offline check requires assertions.
#endif

namespace {
constexpr int side = 32, radius = 96;
constexpr double route_x = 10 + 6.5 * 1220 / 60; // +X leg, tick 1220.
struct Region {
    int faces = 0;
    int lo[3], hi[3];
};

// Use exposed face vertices for the mesh AABB. Check neighbours across seams.
Region mesh(int bx, int by, int bz) {
    Region r{};
    for (int x = bx * side; x < (bx + 1) * side; ++x)
        for (int z = bz * side; z < (bz + 1) * side; ++z)
            for (int y = by * side; y < (by + 1) * side; ++y) {
                if (!cairn::full_height_fixture_voxel(x, y, z)) continue;
                for (int axis = 0; axis < 3; ++axis) for (int sign : {-1, 1}) {
                    int p[] = {x, y, z};
                    p[axis] += sign;
                    if (cairn::full_height_fixture_voxel(p[0], p[1], p[2])) continue;
                    if (sign < 0) ++p[axis];
                    for (int i = 0; i < 3; ++i) {
                        const int end = p[i] + (i != axis);
                        r.lo[i] = r.faces ? std::min(r.lo[i], p[i]) : p[i];
                        r.hi[i] = r.faces ? std::max(r.hi[i], end) : end;
                    }
                    ++r.faces;
                }
            }
    assert(r.faces <= cairn::MAX_FACES);
    return r;
}

// Compatibility culls the mesh instance against six planes before drawing
// its surfaces. Require positive clearance to avoid counting borderline boxes.
bool in_view(const Region &r) {
    const double c = std::cos(0.18), s = std::sin(0.18);
    const double vertical = std::tan(37.5 * std::acos(-1.0) / 180.0);
    const double horizontal = vertical * 16 / 9;
    bool inside[6]{};
    for (int x : {r.lo[0], r.hi[0]}) for (int y : {r.lo[1], r.hi[1]})
        for (int z : {r.lo[2], r.hi[2]}) {
            const double depth = c * (x - route_x) - s * (y - 65.65);
            const double up = s * (x - route_x) + c * (y - 65.65);
            const double plane[] = {depth - 0.05, radius - depth,
                vertical * depth - up, vertical * depth + up,
                horizontal * depth - (z - 10), horizontal * depth + (z - 10)};
            for (int i = 0; i < 6; ++i) inside[i] |= plane[i] > 0.05;
        }
    for (bool hit : inside) if (!hit) return false;
    return true;
}

struct Counts {
    int regions = 0, triangles = 0, surfaces = 0;
    uint64_t bytes = 0, peak = 0;
};

// One shared opaque material. Reconstruct each indexed quad stream, including
// the final partial batch, under each cap with the production remapper.
void split(Counts &out, const Region &r, int cap) {
    cairn::IndexedMeshBatch batch(r.faces * 4);
    std::vector<int32_t> indices;
    for (int i = 0; i < r.faces; ++i)
        for (int corner : {0, 1, 2, 0, 2, 3}) indices.push_back(4 * i + corner);
    ++out.regions;
    for (int offset = 0; offset < r.faces * 6; offset += cap * 3) {
        const int count = std::min(cap * 3, r.faces * 6 - offset);
        assert(batch.build(indices.data() + offset, count));
        assert(batch.index_size() == uint32_t(count));
        for (int i = 0; i < count; ++i) {
            assert(batch.index(i) >= 0 && uint32_t(batch.index(i)) < batch.vertices());
            assert(batch.source_vertex(batch.index(i)) == indices[offset + i]);
        }
        const auto bytes = cairn::mesh_payload_bytes(batch.vertices(), batch.index_size());
        out.bytes += bytes;
        out.peak = std::max(out.peak, bytes);
        out.triangles += count / 3;
        ++out.surfaces;
    }
}

void check(bool loading) {
    cairn::BlockSpan xs, ys, zs;
    assert(cairn::viewer_block_span(loading ? 10 : route_x, radius, side, {-128, 128}, xs));
    assert(cairn::viewer_block_span(loading ? 72 : 64.001, radius, side, {-2, 6}, ys));
    assert(cairn::viewer_block_span(10, radius, side, {-128, 128}, zs));
    if (loading) ++xs.end; // Union with the second viewer 32 m ahead.
    Counts current, smaller;
    for (int x = xs.begin; x < xs.end; ++x) for (int y = ys.begin; y < ys.end; ++y)
        for (int z = zs.begin; z < zs.end; ++z) {
            const Region r = mesh(x, y, z);
            if (!r.faces || (!loading && !in_view(r))) continue;
            split(current, r, cairn::TRIANGLES_PER_UPLOAD);
            split(smaller, r, 512);
        }
    assert(current.triangles == smaller.triangles && current.bytes == smaller.bytes);
    assert(current.peak == 143360 && smaller.peak == 71680);
    std::cout << (loading ? "Preparation" : "H2 view") << ": " << current.regions
              << " nonempty regions, " << current.triangles << " triangles, " << current.bytes
              << " bytes, " << current.surfaces << " vs " << smaller.surfaces << " surfaces\n";
    if (loading) {
        // Independent baseline in docs/M1_PREPARATION_FAILED_PREFIX_REVIEW.md.
        assert(current.surfaces == 659 && current.bytes == 73972640);
        assert(smaller.surfaces == 1157);
    } else {
        assert(current.regions == 73 && current.triangles == 184968);
        assert(current.surfaces == 229 && smaller.surfaces == 404);
        assert(current.surfaces <= 400 && smaller.surfaces > 400);
    }
}
} // namespace

int main() {
    check(true);
    check(false);
}
