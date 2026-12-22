#include "../../native/sandbox_world/core/region_mesh.h"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

static void reconstruct(cairn::IndexedMeshBatch &batch, const std::vector<int32_t> &source) {
    assert(batch.index_size() == source.size());
    for (uint32_t i = 0; i < source.size(); ++i) {
        assert(batch.index(i) >= 0 && uint32_t(batch.index(i)) < batch.vertices());
        assert(batch.source_vertex(batch.index(i)) == source[i]);
    }
}

static void batches() {
    cairn::IndexedMeshBatch batch(cairn::MAX_SOURCE_VERTICES);
    std::vector<int32_t> quads;
    for (uint32_t face = 0; face < cairn::MAX_BATCH_INDICES / 6; ++face)
        for (int corner : { 0, 1, 2, 0, 2, 3 }) quads.push_back(face * 4 + corner);
    assert(batch.build(quads.data(), quads.size()));
    reconstruct(batch, quads);
    assert(batch.vertices() == cairn::MAX_BATCH_INDICES / 6 * 4);

    // The same source vertices in a new order must not keep the old mapping.
    std::vector<int32_t> seam = { 5, 1, 5, 5, 2, 1 };
    assert(batch.build(seam.data(), seam.size()));
    reconstruct(batch, seam);
    assert(batch.vertices() == 3 && batch.source_vertex(0) == 5);
    const int32_t negative[] = { 0, 1, -1 };
    const int32_t high[] = { 0, 1, int32_t(cairn::MAX_SOURCE_VERTICES) };
    for (const auto *invalid : { negative, high }) {
        assert(!batch.build(invalid, 3));
        assert(batch.vertices() == 0 && batch.index_size() == 0);
        assert(batch.build(seam.data(), seam.size()));
        reconstruct(batch, seam);
    }
    assert(!batch.build(nullptr, 3));
    assert(!batch.build(seam.data(), 2));
    assert(!batch.build(seam.data(), cairn::MAX_BATCH_INDICES + 3));
    assert(batch.build(nullptr, 0) && batch.vertices() == 0);
    cairn::IndexedMeshBatch oversized(cairn::MAX_SOURCE_VERTICES + 1);
    assert(!oversized.build(seam.data(), seam.size()));
}

static void faces() {
    std::mt19937 random(4411);
    for (int trial = 0; trial < 60; ++trial) {
        const int sx = 3 + random() % 6, sy = 3 + random() % 6, sz = 3 + random() % 6;
        std::vector<uint16_t> blocks(size_t(sx) * sy * sz);
        for (auto &b : blocks) b = random() % 3 ? uint16_t(random() % 4) : 0;
        const auto at = [&](int x, int y, int z) { return blocks[y + sy * (x + sx * z)]; };
        int expected = 0;
        for (int z = 1; z < sz - 1; ++z) for (int x = 1; x < sx - 1; ++x) for (int y = 1; y < sy - 1; ++y) {
            if (at(x, y, z) == 0) continue;
            for (const auto &d : { std::array<int, 3>{ 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } })
                expected += at(x + d[0], y + d[1], z + d[2]) == 0;
        }
        assert(cairn::count_faces(blocks.data(), sx, sy, sz) == expected);
    }
}

int main() {
    batches();
    faces();
    std::cout << "Mesh batches and face counts verified\n";
}
