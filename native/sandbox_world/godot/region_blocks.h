#pragma once
#include "../core/region_mesh.h"
#include "../core/world_gen.h"
#include "modules/voxel/storage/voxel_buffer.h"

namespace cairn {
constexpr zylann::voxel::VoxelBuffer::ChannelId BLOCK_CHANNEL = zylann::voxel::VoxelBuffer::CHANNEL_TYPE;

// Faces that would be drawn for one render region. The buffer holds the region
// plus the one-block border around it.
inline int visible_faces(const zylann::voxel::VoxelBuffer &blocks) {
    using zylann::voxel::VoxelBuffer;
    zylann::Span<const uint8_t> bytes;
    if (blocks.get_channel_compression(BLOCK_CHANNEL) != VoxelBuffer::COMPRESSION_NONE ||
            blocks.get_channel_depth(BLOCK_CHANNEL) != VoxelBuffer::DEPTH_16_BIT ||
            !blocks.get_channel_as_bytes_read_only(BLOCK_CHANNEL, bytes)) return 0; // One block type everywhere.
    const Vector3i size = blocks.get_size();
    return count_faces(bytes.reinterpret_cast_to<const uint16_t>().data(), size.x, size.y, size.z);
}
// Fills the border row below the lowest region, which otherwise reads as air.
inline void close_underside(zylann::voxel::VoxelBuffer &blocks) {
    const Vector3i size = blocks.get_size();
    blocks.fill_area(STONE, Vector3i(), Vector3i(size.x, 1, size.z), BLOCK_CHANNEL);
}
} // namespace cairn
