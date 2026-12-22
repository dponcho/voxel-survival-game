#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace cairn {
// The most visible block faces one 32³ render region may hold. An edit that
// would pass it is refused before anything changes (see CairnWorld::try_edit).
constexpr int MAX_FACES = 16384;
constexpr uint32_t TRIANGLES_PER_UPLOAD = 1024;
constexpr uint32_t MAX_BATCH_INDICES = TRIANGLES_PER_UPLOAD * 3;
constexpr uint32_t MAX_SOURCE_VERTICES = MAX_FACES * 6;

// Faces between a solid block and air, for the inside of a block array that has
// a one-block border on every side. Memory order is Y, then X, then Z.
template <class T>
int count_faces(const T *blocks, int size_x, int size_y, int size_z) {
    const int along_x = size_y, along_z = size_y * size_x;
    int faces = 0;
    for (int z = 1; z < size_z - 1; ++z) for (int x = 1; x < size_x - 1; ++x) {
        const T *column = blocks + x * along_x + z * along_z;
        for (int y = 1; y < size_y - 1; ++y) {
            const T *b = column + y;
            const int open = (b[1] == 0) + (b[-1] == 0) + (b[along_x] == 0) + (b[-along_x] == 0) +
                    (b[along_z] == 0) + (b[-along_z] == 0);
            faces += b[0] != 0 ? open : 0;
        }
    }
    return faces;
}

// Largest vertex layout the mesher produces, plus 32-bit indices. This is the
// size of the data handed to the renderer, not what the driver allocates.
constexpr uint64_t mesh_payload_bytes(uint32_t vertices, uint32_t indices) {
    return uint64_t(vertices) * 64 + uint64_t(indices) * sizeof(int32_t);
}
static_assert(mesh_payload_bytes(MAX_BATCH_INDICES, MAX_BATCH_INDICES) <= 256 * 1024);

// Splits one large surface into uploads of at most 1,024 triangles. Vertices are
// matched by source index, which keeps shading, normals and texture seams. Only
// entries touched by the previous batch are reset.
class IndexedMeshBatch {
public:
    explicit IndexedMeshBatch(uint32_t source_vertices) :
            valid(source_vertices <= MAX_SOURCE_VERTICES),
            lookup(valid ? source_vertices : 0, -1) {}

    bool build(const int32_t *source_indices, uint32_t count) {
        clear();
        if (!valid || count > MAX_BATCH_INDICES || count % 3 != 0 ||
                (count > 0 && source_indices == nullptr)) return false;
        for (uint32_t i = 0; i < count; ++i) {
            const int32_t source = source_indices[i];
            if (source < 0 || uint32_t(source) >= lookup.size()) {
                clear();
                return false;
            }
            int32_t &local = lookup[source];
            if (local < 0) {
                local = int32_t(vertex_count++);
                sources[local] = source;
            }
            indices[i] = local;
        }
        index_count = count;
        return true;
    }
    uint32_t vertices() const { return vertex_count; }
    uint32_t index_size() const { return index_count; }
    int32_t source_vertex(uint32_t local) const { return sources[local]; }
    int32_t index(uint32_t corner) const { return indices[corner]; }

private:
    void clear() {
        for (uint32_t i = 0; i < vertex_count; ++i) lookup[sources[i]] = -1;
        vertex_count = index_count = 0;
    }
    bool valid;
    std::vector<int32_t> lookup;
    std::array<int32_t, MAX_BATCH_INDICES> sources;
    std::array<int32_t, MAX_BATCH_INDICES> indices;
    uint32_t vertex_count = 0, index_count = 0;
};
} // namespace cairn
