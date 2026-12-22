#pragma once
#include "../core/block_mesh.h"
#include "core/math/aabb.h"
#include "modules/voxel/storage/voxel_buffer.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace cairn {
constexpr zylann::voxel::VoxelBuffer::ChannelId BLOCK_CHANNEL = zylann::voxel::VoxelBuffer::CHANNEL_TYPE;

// Copies out the blocks of one render region with the border around it. Returns
// false if nothing in it can have a face. The world ends in solid rock, above and
// below, so that nobody builds the faces on its outside.
inline bool copy_region(const zylann::voxel::VoxelBuffer &source, int origin_y, const AABB &world, std::vector<uint16_t> &blocks) {
    using zylann::voxel::VoxelBuffer;
    zylann::Span<const uint8_t> bytes;
    if (source.get_channel_compression(BLOCK_CHANNEL) != VoxelBuffer::COMPRESSION_NONE ||
            source.get_channel_depth(BLOCK_CHANNEL) != VoxelBuffer::DEPTH_16_BIT ||
            !source.get_channel_as_bytes_read_only(BLOCK_CHANNEL, bytes) || bytes.size() != REGION_CELLS * sizeof(uint16_t)) return false; // One block type everywhere.
    blocks.resize(REGION_CELLS);
    std::memcpy(blocks.data(), bytes.data(), bytes.size());
    const auto close = [&](int y) { for (int i = 0; i < REGION_SIDE * REGION_SIDE; ++i) blocks[size_t(i) * REGION_SIDE + y] = STONE; };
    if (origin_y == int(world.position.y)) close(0);
    if (origin_y + REGION == int(world.position.y + world.size.y) && is_cube(blocks[REGION_SIDE - 2 + size_t(REGION_SIDE) * (1 + REGION_SIDE)])) close(REGION_SIDE - 1);
    return true;
}
} // namespace cairn
