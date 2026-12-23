#pragma once
#include "../core/block_mesh.h"
#include "core/math/aabb.h"
#include "modules/voxel/storage/voxel_buffer.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace cairn {
constexpr zylann::voxel::VoxelBuffer::ChannelId BLOCK_CHANNEL = zylann::voxel::VoxelBuffer::CHANNEL_TYPE;

// Points to the blocks of a cube, or gives null if they are all the same.
inline const uint16_t *blocks_of(const zylann::voxel::VoxelBuffer &source) {
    using zylann::voxel::VoxelBuffer;
    zylann::Span<const uint8_t> bytes;
    const Vector3i size = source.get_size();
    if (source.get_channel_compression(BLOCK_CHANNEL) != VoxelBuffer::COMPRESSION_NONE ||
            source.get_channel_depth(BLOCK_CHANNEL) != VoxelBuffer::DEPTH_16_BIT ||
            !source.get_channel_as_bytes_read_only(BLOCK_CHANNEL, bytes) || bytes.size() != size_t(size.x) * size.y * size.z * sizeof(uint16_t)) return nullptr;
    return reinterpret_cast<const uint16_t *>(bytes.data());
}
// Copies one render region with a border of one block out of a cube of blocks around
// it, which reaches "margin" blocks beyond the region on every side. False if nothing in
// it can have a face. The world ends in solid rock, above and below, so that nobody
// builds the faces on its outside.
inline bool copy_region(const uint16_t *source, int margin, int origin_y, const AABB &world, std::vector<uint16_t> &blocks) {
    const int side = REGION + 2 * margin;
    blocks.resize(REGION_CELLS);
    for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x)
        std::copy_n(source + (margin - 1) + size_t(side) * ((x + margin - 1) + size_t(side) * (z + margin - 1)), REGION_SIDE, &blocks[size_t(z * REGION_SIDE + x) * REGION_SIDE]);
    const auto close = [&](int y) { for (int i = 0; i < REGION_SIDE * REGION_SIDE; ++i) blocks[size_t(i) * REGION_SIDE + y] = STONE; };
    if (origin_y == int(world.position.y)) close(0);
    if (origin_y + REGION == int(world.position.y + world.size.y) && is_cube(blocks[REGION_SIDE - 2 + size_t(REGION_SIDE) * (1 + REGION_SIDE)])) close(REGION_SIDE - 1);
    return std::any_of(blocks.begin(), blocks.end(), [&](uint16_t b) { return b != blocks[0]; });
}
} // namespace cairn
