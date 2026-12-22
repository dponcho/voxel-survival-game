#include "cairn_world.h"
#include "engine_hooks.h"
#include "region_blocks.h"
#include "modules/voxel/storage/voxel_data.h"
#include "modules/voxel/terrain/fixed_lod/voxel_terrain.h"
#include "servers/rendering/rendering_server.h"

using cairn::BLOCK_CHANNEL;
using zylann::Box3i;
using zylann::voxel::VoxelBuffer;
using zylann::voxel::VoxelData;
using zylann::voxel::VoxelTerrain;

namespace {
// Visible faces in one render region as they would be after the edit.
int faces_after_edit(const VoxelData &data, Vector3i region, int region_size, Vector3i position, uint16_t after) {
    VoxelBuffer blocks(VoxelBuffer::ALLOCATOR_POOL);
    const Vector3i origin = region * region_size - Vector3i(1, 1, 1);
    const int side = region_size + 2;
    blocks.create(Vector3i(side, side, side));
    data.copy(origin, blocks, 1 << BLOCK_CHANNEL, false);
    if (origin.y + 1 == cairn::WORLD_BOTTOM) cairn::close_underside(blocks);
    blocks.set_voxel(after, position - origin, BLOCK_CHANNEL);
    return cairn::visible_faces(blocks);
}
} // namespace

void CairnWorld::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_world_seed", "seed"), &CairnWorld::set_world_seed);
    ClassDB::bind_method(D_METHOD("get_world_seed"), &CairnWorld::get_world_seed);
    ClassDB::bind_method(D_METHOD("try_edit", "terrain", "position", "before", "after"), &CairnWorld::try_edit);
    ClassDB::bind_method(D_METHOD("get_edit_count"), &CairnWorld::get_edit_count);
    ClassDB::bind_method(D_METHOD("find_spawn"), &CairnWorld::find_spawn);
    ClassDB::bind_method(D_METHOD("get_world_bounds"), &CairnWorld::get_world_bounds);
    ClassDB::bind_method(D_METHOD("matches_reference"), &CairnWorld::matches_reference);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "world_seed"), "set_world_seed", "get_world_seed");
    BIND_ENUM_CONSTANT(EDIT_DONE);
    BIND_ENUM_CONSTANT(EDIT_BUSY);
    BIND_ENUM_CONSTANT(EDIT_NOT_LOADED);
    BIND_ENUM_CONSTANT(EDIT_CHANGED);
    BIND_ENUM_CONSTANT(EDIT_TOO_DETAILED);
    BIND_ENUM_CONSTANT(EDIT_FULL);
    BIND_ENUM_CONSTANT(EDIT_OUTSIDE);
}

void CairnWorld::set_world_seed(int64_t value) {
    std::lock_guard<std::mutex> lock(edits_mutex);
    ERR_FAIL_COND_MSG(edits.size() > 0, "Choose the seed before changing any blocks");
    world_seed = uint32_t(value);
}
int64_t CairnWorld::get_edit_count() const {
    std::lock_guard<std::mutex> lock(edits_mutex);
    return int64_t(edits.size());
}
bool CairnWorld::is_region_edited(Vector3i region, int region_size) const {
    const Vector3i corner = region * region_size - Vector3i(1, 1, 1);
    std::lock_guard<std::mutex> lock(edits_mutex);
    return edits.near_box(corner.x, corner.y, corner.z, region_size + 2, region_size + 2, region_size + 2);
}

void cairn::limit_draw_distance(RID instance, Vector3i region, int region_size, const zylann::voxel::VoxelGenerator *generator) {
    if (!instance.is_valid() || (region.y + 1) * region_size > SURFACE_BOTTOM - 8) return;
    const CairnWorld *world = Object::cast_to<CairnWorld>(generator);
    const bool always = world == nullptr || world->is_region_edited(region, region_size);
    RenderingServer::get_singleton()->instance_geometry_set_visibility_range(
            instance, 0, always ? 0 : BURIED_VIEW_M, 0, 0, RenderingServerEnums::VISIBILITY_RANGE_FADE_DISABLED);
}

Vector3i CairnWorld::find_spawn() const {
    const cairn::Spawn spawn = cairn::world_spawn(world_seed);
    ERR_FAIL_COND_V_MSG(!spawn.found, Vector3i(), "No level ground near the world's centre");
    return Vector3i(spawn.x, spawn.y, spawn.z);
}
AABB CairnWorld::get_world_bounds() const {
    constexpr int r = cairn::WORLD_RADIUS;
    return AABB(Vector3(-r, cairn::WORLD_BOTTOM, -r), Vector3(2 * r, cairn::WORLD_TOP - cairn::WORLD_BOTTOM, 2 * r));
}
bool CairnWorld::matches_reference() const { return cairn::world_fingerprint() == cairn::REFERENCE_FINGERPRINT; }

int CairnWorld::try_edit(Object *object, Vector3i position, int before, int after) {
    auto *terrain = Object::cast_to<VoxelTerrain>(object);
    ERR_FAIL_COND_V(terrain == nullptr || terrain->get_generator().ptr() != this, EDIT_OUTSIDE);
    ERR_FAIL_COND_V(after < 0 || after >= cairn::BLOCK_COUNT || after == before, EDIT_OUTSIDE);
    // The outermost layers stay, so nobody can dig through the floor of the world.
    if (!Box3i(terrain->get_bounds()).padded(-1).contains(position)) return EDIT_OUTSIDE;

    VoxelData &data = terrain->get_storage();
    const int region_size = terrain->get_mesh_block_size();
    // The region being edited, plus the neighbours whose hidden faces it exposes.
    Vector3i regions[4];
    int region_count = 0;
    static const Vector3i around[] = { Vector3i(), Vector3i(1, 0, 0), Vector3i(-1, 0, 0), Vector3i(0, 1, 0),
        Vector3i(0, -1, 0), Vector3i(0, 0, 1), Vector3i(0, 0, -1) };
    for (const Vector3i &offset : around) {
        if (offset != Vector3i() && after != cairn::AIR) break;
        const Vector3i region = zylann::math::floordiv(position + offset, region_size);
        bool known = false;
        for (int i = 0; i < region_count; ++i) known = known || regions[i] == region;
        if (!known) regions[region_count++] = region;
    }
    const Box3i world = terrain->get_bounds();
    for (int i = 0; i < region_count; ++i) {
        const Box3i needed = Box3i(regions[i] * region_size, zylann::Vector3iUtil::create(region_size)).padded(1).clipped(world);
        if (!data.has_all_blocks_in_area(needed.downscaled(data.get_block_size()), 0)) return EDIT_NOT_LOADED;
    }
    zylann::voxel::VoxelSingleValue none;
    none.i = 0;
    if (data.get_voxel(position, BLOCK_CHANNEL, none).i != uint64_t(before)) return EDIT_CHANGED;
    for (int i = 0; i < region_count; ++i)
        if (faces_after_edit(data, regions[i], region_size, position, uint16_t(after)) > cairn::MAX_FACES) return EDIT_TOO_DETAILED;

    {
        // Neither lock is ever waited for: a busy worker means "ask again".
        std::unique_lock<std::mutex> lock(edits_mutex, std::try_to_lock);
        if (!lock.owns_lock()) return EDIT_BUSY;
        const uint16_t generated = cairn::world_block(world_seed, position.x, position.y, position.z);
        if (!edits.has_room() && uint16_t(after) != generated) return EDIT_FULL;
        if (!data.try_set_voxel(after, position, BLOCK_CHANNEL)) return EDIT_BUSY;
        edits.set(position.x, position.y, position.z, uint16_t(after), generated);
    }
    cairn::edit_visibility.begin(position.x, position.y, position.z, cairn::now_usec());
    terrain->post_edit_voxel(position);
    cairn::edit_visibility.end(cairn::now_usec());
    return EDIT_DONE;
}

int CairnWorld::get_used_channels_mask() const { return 1 << BLOCK_CHANNEL; }

// Runs on the terrain worker.
CairnWorld::Result CairnWorld::generate_block(VoxelQueryData input) {
    auto &buffer = input.voxel_buffer;
    const Vector3i origin = input.origin_in_voxels, size = buffer.get_size();
    cairn::build_box(world_seed, origin.x, origin.y, origin.z, size.x, size.y, size.z, [&](int x, int y, int z, uint16_t block) {
        buffer.set_voxel(block, x, y, z, BLOCK_CHANNEL);
    });
    {
        std::lock_guard<std::mutex> lock(edits_mutex);
        edits.for_box(origin.x, origin.y, origin.z, size.x, size.y, size.z, [&](int x, int y, int z, uint16_t block) {
            buffer.set_voxel(block, x - origin.x, y - origin.y, z - origin.z, BLOCK_CHANNEL);
        });
    }
    buffer.compress_uniform_channels();
    return Result();
}
