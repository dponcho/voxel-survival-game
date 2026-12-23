#include "cairn_world.h"
#include "engine_hooks.h"
#include "region_blocks.h"
#include "modules/voxel/storage/voxel_data.h"
#include "modules/voxel/terrain/fixed_lod/voxel_terrain.h"
#include "servers/rendering/rendering_server.h"
#include <algorithm>
#include <iterator>

using cairn::BLOCK_CHANNEL;
using zylann::Box3i;
using zylann::voxel::VoxelBuffer;
using zylann::voxel::VoxelData;
using zylann::voxel::VoxelTerrain;

namespace {
uint64_t column_key(int x, int z) { return (uint64_t(uint32_t(x) & 0xFFFFFu) << 20 | (uint32_t(z) & 0xFFFFFu)) + 1; } // Never zero.
// Visible faces in one render region as they would be after the edit.
int faces_after_edit(const VoxelData &data, const AABB &world, Vector3i region, int region_size, Vector3i position, uint16_t after) {
    VoxelBuffer buffer(VoxelBuffer::ALLOCATOR_POOL);
    const Vector3i origin = region * region_size - Vector3i(1, 1, 1);
    buffer.create(zylann::Vector3iUtil::create(cairn::REGION_SIDE));
    data.copy(origin, buffer, 1 << BLOCK_CHANNEL, false);
    buffer.set_voxel(after, position - origin, BLOCK_CHANNEL);
    std::vector<uint16_t> blocks;
    return cairn::copy_region(buffer, origin.y + 1, world, blocks) ? cairn::count_faces(blocks.data()) : 0;
}
} // namespace

void CairnWorld::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_world_seed", "seed"), &CairnWorld::set_world_seed);
    ClassDB::bind_method(D_METHOD("get_world_seed"), &CairnWorld::get_world_seed);
    ClassDB::bind_method(D_METHOD("set_dimension", "dimension"), &CairnWorld::set_dimension);
    ClassDB::bind_method(D_METHOD("get_dimension"), &CairnWorld::get_dimension);
    ClassDB::bind_method(D_METHOD("try_edit", "terrain", "position", "before", "after"), &CairnWorld::try_edit);
    ClassDB::bind_method(D_METHOD("get_edit_count"), &CairnWorld::get_edit_count);
    ClassDB::bind_method(D_METHOD("find_spawn"), &CairnWorld::find_spawn);
    ClassDB::bind_method(D_METHOD("find_landing", "near_position"), &CairnWorld::find_landing);
    ClassDB::bind_method(D_METHOD("find_biome", "biome", "near_position"), &CairnWorld::find_biome);
    ClassDB::bind_method(D_METHOD("get_biome", "position"), &CairnWorld::get_biome);
    ClassDB::bind_method(D_METHOD("get_depth", "position"), &CairnWorld::get_depth);
    ClassDB::bind_method(D_METHOD("get_world_bounds"), &CairnWorld::get_world_bounds);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_blocks"), &CairnWorld::list_blocks);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_tiles"), &CairnWorld::list_tiles);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_biomes"), &CairnWorld::list_biomes);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("matches_reference"), &CairnWorld::matches_reference);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "world_seed"), "set_world_seed", "get_world_seed");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "dimension"), "set_dimension", "get_dimension");
    BIND_ENUM_CONSTANT(OVERWORLD);
    BIND_ENUM_CONSTANT(NETHER);
    BIND_ENUM_CONSTANT(THE_END);
    BIND_ENUM_CONSTANT(EDIT_DONE);
    BIND_ENUM_CONSTANT(EDIT_BUSY);
    BIND_ENUM_CONSTANT(EDIT_NOT_LOADED);
    BIND_ENUM_CONSTANT(EDIT_CHANGED);
    BIND_ENUM_CONSTANT(EDIT_TOO_DETAILED);
    BIND_ENUM_CONSTANT(EDIT_FULL);
    BIND_ENUM_CONSTANT(EDIT_OUTSIDE);
}

void CairnWorld::set_world_seed(int64_t value) {
    ERR_FAIL_COND_MSG(get_edit_count() > 0, "Choose the seed before changing any blocks");
    world_seed = uint32_t(value);
    rebuild();
}
void CairnWorld::set_dimension(Dimension value) {
    ERR_FAIL_COND_MSG(get_edit_count() > 0, "Choose the world before changing any blocks");
    ERR_FAIL_INDEX(int(value), int(cairn::DIMENSIONS));
    dimension = value;
    rebuild();
}
void CairnWorld::rebuild() {
    std::lock_guard<std::mutex> lock(worker_mutex);
    worker_world = std::make_unique<cairn::World>(cairn::Dimension(dimension), world_seed, 64);
    main_world = std::make_unique<cairn::World>(cairn::Dimension(dimension), world_seed, 8);
    depths = std::make_unique<Depth[]>(DEPTHS_ACROSS * DEPTHS_ACROSS);
}

Array CairnWorld::list_blocks() {
    Array result;
    for (int b = 0; b < cairn::BLOCK_COUNT; ++b) {
        const cairn::BlockType &type = cairn::BLOCKS[b];
        Dictionary d;
        d["name"] = type.name;
        d["seconds"] = type.mining_ms / 1000.0;
        d["solid"] = cairn::is_solid(uint16_t(b));
        d["loose"] = cairn::is_loose(uint16_t(b));
        d["needs_ground"] = cairn::needs_ground(uint16_t(b));
        d["hangs"] = cairn::hangs(uint16_t(b));
        d["branches"] = type.shape == cairn::Shape::BRANCH;
        d["clings_to"] = type.shape == cairn::Shape::VINE ? cairn::clings_to(uint16_t(b)) : -1;
        d["trails"] = cairn::trails(uint16_t(b));
        d["yields"] = cairn::yields(uint16_t(b));
        d["hangs_as"] = cairn::hangs_as(uint16_t(b));
        d["water"] = cairn::is_water(uint16_t(b));
        d["lava"] = cairn::is_lava(uint16_t(b));
        result.push_back(d);
    }
    return result;
}
PackedStringArray CairnWorld::list_tiles() {
    PackedStringArray result;
    for (int i = 0; i < cairn::tiles().count; ++i) result.push_back(cairn::tiles().names[i]);
    return result;
}
Array CairnWorld::list_biomes() {
    Array result;
    for (int b = 0; b < cairn::BIOME_COUNT; ++b) {
        const cairn::BiomeType &type = cairn::BIOMES[b];
        Dictionary d;
        d["name"] = type.name;
        d["dimension"] = cairn::dimension_of(cairn::Biome(b));
        d["grass"] = Color::hex(type.grass << 8 | 255);
        result.push_back(d);
    }
    return result;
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

bool CairnWorld::is_region_buried(Vector3i region) const {
    if (dimension != OVERWORLD) return false;
    constexpr int mask = DEPTHS_ACROSS - 1;
    const uint64_t known = depths[size_t(region.z & mask) * DEPTHS_ACROSS + size_t(region.x & mask)].value.load(std::memory_order_relaxed);
    if (known >> 16 != column_key(region.x, region.z)) return false;
    const int lowest = int(known & 0xFFFF) + cairn::WORLD_BOTTOM;
    return (region.y + 1) * cairn::REGION <= lowest - 8;
}

void cairn::limit_draw_distance(RID instance, Vector3i region, int region_size, const zylann::voxel::VoxelGenerator *generator) {
    if (!instance.is_valid()) return;
    const CairnWorld *world = Object::cast_to<CairnWorld>(generator);
    if (world == nullptr || !world->is_region_buried(region)) return;
    RenderingServer::get_singleton()->instance_geometry_set_visibility_range(instance, 0,
            world->is_region_edited(region, region_size) ? 0 : BURIED_VIEW_M, 0, 0, RenderingServerEnums::VISIBILITY_RANGE_FADE_DISABLED);
}

namespace {
Variant to_variant(const cairn::Place &p) { return p.found ? Variant(Vector3i(p.x, p.y, p.z)) : Variant(); }
} // namespace
Variant CairnWorld::find_spawn() const { return to_variant(main_world->spawn()); }
Variant CairnWorld::find_landing(Vector3i near_position) const { return to_variant(main_world->landing(near_position.x, near_position.z)); }
Variant CairnWorld::find_biome(int biome, Vector3i near_position) const {
    ERR_FAIL_INDEX_V(biome, int(cairn::BIOME_COUNT), Variant());
    return to_variant(main_world->arrive_in(cairn::Biome(biome), near_position.x, near_position.z));
}
int CairnWorld::get_biome(Vector3i position) const { return main_world->biome(position.x, position.y, position.z); }
int CairnWorld::get_depth(Vector3i position) const { return main_world->depth(position.x, position.y, position.z); }
AABB CairnWorld::get_world_bounds() const {
    constexpr int r = cairn::WORLD_RADIUS;
    const cairn::Extent e = cairn::extent_of(cairn::Dimension(dimension));
    return AABB(Vector3(-r, e.bottom, -r), Vector3(2 * r, e.top - e.bottom, 2 * r));
}
bool CairnWorld::matches_reference() { return cairn::world_fingerprint() == cairn::REFERENCE_FINGERPRINT; }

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
        if (offset != Vector3i() && cairn::is_cube(uint16_t(after))) break;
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
        if (faces_after_edit(data, get_world_bounds(), regions[i], region_size, position, uint16_t(after)) > cairn::MAX_FACES) return EDIT_TOO_DETAILED;

    {
        // Neither lock is ever waited for: a busy worker means "ask again".
        std::unique_lock<std::mutex> lock(edits_mutex, std::try_to_lock);
        if (!lock.owns_lock()) return EDIT_BUSY;
        const uint16_t generated = main_world->block(position.x, position.y, position.z);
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

void CairnWorld::describe_region(Vector3i origin, cairn::Surroundings &place) const {
    std::lock_guard<std::mutex> lock(worker_mutex);
    worker_world->describe(origin.x, origin.y, origin.z, place);
    if (dimension != OVERWORLD) return;
    const Vector3i region = zylann::math::floordiv(origin, cairn::REGION);
    const int lowest = CLAMP(*std::min_element(std::begin(place.sky), std::end(place.sky)) - cairn::WORLD_BOTTOM, 0, 0xFFFF);
    constexpr int mask = DEPTHS_ACROSS - 1;
    depths[size_t(region.z & mask) * DEPTHS_ACROSS + size_t(region.x & mask)].value.store(column_key(region.x, region.z) << 16 | uint64_t(lowest), std::memory_order_relaxed);
}

// Runs on the terrain worker.
CairnWorld::Result CairnWorld::generate_block(VoxelQueryData input) {
    auto &buffer = input.voxel_buffer;
    const Vector3i origin = input.origin_in_voxels, size = buffer.get_size();
    std::vector<uint16_t> blocks(size_t(size.x) * size.y * size.z, cairn::AIR);
    {
        std::lock_guard<std::mutex> lock(worker_mutex);
        worker_world->build({ origin.x, origin.y, origin.z, size.x, size.y, size.z, blocks.data() });
    }
    {
        std::lock_guard<std::mutex> lock(edits_mutex);
        edits.for_box(origin.x, origin.y, origin.z, size.x, size.y, size.z, [&](int x, int y, int z, uint16_t block) {
            blocks[size_t(y - origin.y) + size_t(size.y) * (size_t(x - origin.x) + size_t(size.x) * size_t(z - origin.z))] = block;
        });
    }
    if (std::all_of(blocks.begin(), blocks.end(), [&](uint16_t b) { return b == blocks[0]; })) buffer.clear_channel(BLOCK_CHANNEL, blocks[0]);
    else buffer.set_channel_from_bytes(BLOCK_CHANNEL, zylann::Span<const uint16_t>(blocks.data(), blocks.size()).reinterpret_cast_to<const uint8_t>());
    return Result();
}
