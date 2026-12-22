#include "cairn_mesher.h"
#include "engine_hooks.h"
#include "region_blocks.h"

using zylann::voxel::VoxelBuffer;

namespace {
template <class T>
T pick(const T &source, const cairn::IndexedMeshBatch &batch, int stride = 1) {
    T result;
    if (source.is_empty()) return result;
    result.resize(batch.vertices() * stride);
    auto *out = result.ptrw();
    const auto *in = source.ptr();
    for (uint32_t i = 0; i < batch.vertices(); ++i)
        for (int j = 0; j < stride; ++j) out[i * stride + j] = in[batch.source_vertex(i) * stride + j];
    return result;
}
} // namespace

// Runs on the terrain worker.
void CairnMesher::build(Output &output, const Input &input) {
    if (input.origin_in_voxels.y != cairn::WORLD_BOTTOM) return build_surfaces(output, input);
    // Nobody can see the underside of the world, so do not build it.
    VoxelBuffer closed(VoxelBuffer::ALLOCATOR_POOL);
    input.voxels.copy_to(closed, false);
    cairn::close_underside(closed);
    build_surfaces(output, { closed, input.generator, input.origin_in_voxels, input.lod_index, input.collision_hint,
            input.lod_hint, input.detail_texture_hint });
}

void CairnMesher::build_surfaces(Output &output, const Input &input) {
    const int faces = cairn::visible_faces(input.voxels);
    if (faces == 0) return;
    if (faces > cairn::MAX_FACES) ++cairn::faults; // Edits cannot cause this. Draw it anyway: a gap would be worse.

    VoxelMesherBlocky::build(output, input);

    zylann::StdVector<Output::Surface> split;
    for (const Output::Surface &surface : output.surfaces) {
        const Array &source = surface.arrays;
        const PackedVector3Array vertices = source[Mesh::ARRAY_VERTEX];
        const PackedInt32Array indices = source[Mesh::ARRAY_INDEX];
        if (indices.size() <= int64_t(cairn::MAX_BATCH_INDICES)) {
            split.push_back(surface);
            continue;
        }
        const PackedVector3Array normals = source[Mesh::ARRAY_NORMAL];
        const PackedVector2Array uvs = source[Mesh::ARRAY_TEX_UV];
        const PackedColorArray colors = source[Mesh::ARRAY_COLOR];
        const PackedFloat32Array tangents = source[Mesh::ARRAY_TANGENT];
        cairn::IndexedMeshBatch batch(vertices.size());
        for (int64_t begin = 0; begin < indices.size(); begin += cairn::MAX_BATCH_INDICES) {
            const uint32_t count = MIN(int64_t(cairn::MAX_BATCH_INDICES), indices.size() - begin);
            if (!batch.build(indices.ptr() + begin, count)) {
                // Only a broken source mesh gets here. Keep the unsplit surface.
                ++cairn::faults;
                split.push_back(surface);
                break;
            }
            PackedInt32Array remapped;
            remapped.resize(count);
            int32_t *out = remapped.ptrw();
            for (uint32_t i = 0; i < count; ++i) out[i] = batch.index(i);
            Array arrays;
            arrays.resize(Mesh::ARRAY_MAX);
            arrays[Mesh::ARRAY_VERTEX] = pick(vertices, batch);
            arrays[Mesh::ARRAY_NORMAL] = pick(normals, batch);
            arrays[Mesh::ARRAY_TEX_UV] = pick(uvs, batch);
            arrays[Mesh::ARRAY_COLOR] = pick(colors, batch);
            if (!tangents.is_empty()) arrays[Mesh::ARRAY_TANGENT] = pick(tangents, batch, 4);
            arrays[Mesh::ARRAY_INDEX] = remapped;
            split.push_back({ arrays, surface.material_index });
        }
    }
    output.surfaces = std::move(split);
}
