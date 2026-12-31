#include "cairn_world.h"
#include "cairn_land.h"
#include "cairn_mesher.h"
#include "engine_hooks.h"
#include "region_blocks.h"
#include "../core/survival.h"
#include "../core/trees.h"
#include "../core/weather.h"
#include "servers/rendering/rendering_server.h"
#include <algorithm>
#include <iterator>
#include <unordered_map>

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
    const uint16_t *source = cairn::blocks_of(buffer);
    return source != nullptr && cairn::copy_region(source, 1, origin.y + 1, world, blocks) ? cairn::count_faces(blocks.data()) : 0;
}
} // namespace

void CairnWorld::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_world_seed", "seed"), &CairnWorld::set_world_seed);
    ClassDB::bind_method(D_METHOD("get_world_seed"), &CairnWorld::get_world_seed);
    ClassDB::bind_method(D_METHOD("set_dimension", "dimension"), &CairnWorld::set_dimension);
    ClassDB::bind_method(D_METHOD("get_dimension"), &CairnWorld::get_dimension);
    ClassDB::bind_method(D_METHOD("try_edit", "terrain", "position", "before", "after"), &CairnWorld::try_edit);
    ClassDB::bind_method(D_METHOD("set_save", "save"), &CairnWorld::set_save);
    ClassDB::bind_method(D_METHOD("get_save"), &CairnWorld::get_save);
    ClassDB::bind_method(D_METHOD("count_changes"), &CairnWorld::count_changes);
    ClassDB::bind_method(D_METHOD("feed_tree", "terrain", "position"), &CairnWorld::feed_tree);
    ClassDB::bind_method(D_METHOD("set_raining", "value"), &CairnWorld::set_raining);
    ClassDB::bind_method(D_METHOD("settle_snow", "terrain", "x", "z"), &CairnWorld::settle_snow);
    ClassDB::bind_method(D_METHOD("lightning", "terrain", "x", "z"), &CairnWorld::lightning);
    ClassDB::bind_method(D_METHOD("light_tnt", "terrain", "cell"), &CairnWorld::light_tnt);
    ClassDB::bind_method(D_METHOD("rain_height", "x", "z"), &CairnWorld::rain_height);
    ClassDB::bind_method(D_METHOD("precipitation_at", "cell"), &CairnWorld::precipitation_at);
    ClassDB::bind_method(D_METHOD("pass_time", "terrain", "seconds"), &CairnWorld::pass_time);
    ClassDB::bind_method(D_METHOD("settle", "terrain"), &CairnWorld::settle);
    ClassDB::bind_method(D_METHOD("drop", "item", "count", "wear", "position", "speed", "wait_ticks"), &CairnWorld::drop);
    ClassDB::bind_method(D_METHOD("harvest", "position", "block", "held"), &CairnWorld::harvest);
    ClassDB::bind_method(D_METHOD("find_drops", "box", "also_new"), &CairnWorld::find_drops, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("take_drop", "number", "count"), &CairnWorld::take_drop);
    ClassDB::bind_method(D_METHOD("count_drops"), &CairnWorld::count_drops);
    ClassDB::bind_method(D_METHOD("describe_drops"), &CairnWorld::describe_drops);
    ClassDB::bind_method(D_METHOD("resume_drops", "heaps"), &CairnWorld::resume_drops);
    ClassDB::bind_method(D_METHOD("show_drops", "origin", "eye", "to"), &CairnWorld::show_drops);
    ClassDB::bind_method(D_METHOD("burst", "terrain", "position", "block"), &CairnWorld::burst);
    ClassDB::bind_method(D_METHOD("chip", "terrain", "position", "block", "face"), &CairnWorld::chip);
    ClassDB::bind_method(D_METHOD("crumble", "terrain", "item", "eyes"), &CairnWorld::crumble);
    ClassDB::bind_method(D_METHOD("show_chips", "origin"), &CairnWorld::show_chips);
    ClassDB::bind_method(D_METHOD("get_falling"), &CairnWorld::get_falling);
    ClassDB::bind_method(D_METHOD("describe_motion"), &CairnWorld::describe_motion);
    ClassDB::bind_method(D_METHOD("resume_motion", "motion"), &CairnWorld::resume_motion);
    ClassDB::bind_method(D_METHOD("get_running"), &CairnWorld::get_running);
    ClassDB::bind_method(D_METHOD("set_running", "cubes"), &CairnWorld::set_running);
    ClassDB::bind_method(D_METHOD("wake_everything"), &CairnWorld::wake_everything);
    ClassDB::bind_method(D_METHOD("count_motion"), &CairnWorld::count_motion);
    ClassDB::bind_method(D_METHOD("has_support", "terrain", "position", "block"), &CairnWorld::has_support);
    ClassDB::bind_method(D_METHOD("light_portal", "terrain", "position"), &CairnWorld::light_portal);
    ClassDB::bind_method(D_METHOD("has_portal", "terrain", "portal"), &CairnWorld::has_portal);
    ClassDB::bind_method(D_METHOD("raise_portal", "terrain", "near_position", "along_x"), &CairnWorld::raise_portal);
    ClassDB::bind_method(D_METHOD("get_light", "terrain", "position"), &CairnWorld::get_light);
    ClassDB::bind_method(D_METHOD("feel", "terrain", "position", "eyes_m", "firmly"), &CairnWorld::feel);
    ClassDB::bind_method(D_METHOD("get_current", "terrain", "position"), &CairnWorld::get_current);
    ClassDB::bind_method(D_METHOD("find_spawn"), &CairnWorld::find_spawn);
    ClassDB::bind_method(D_METHOD("find_landing", "near_position"), &CairnWorld::find_landing);
    ClassDB::bind_method(D_METHOD("find_ground", "position"), &CairnWorld::find_ground);
    ClassDB::bind_method(D_METHOD("find_room", "position"), &CairnWorld::find_room);
    ClassDB::bind_method(D_METHOD("find_biome", "biome", "near_position"), &CairnWorld::find_biome);
    ClassDB::bind_method(D_METHOD("find_structure", "kind", "near_position"), &CairnWorld::find_structure);
    ClassDB::bind_method(D_METHOD("find_sight", "kind", "near_position"), &CairnWorld::find_sight);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_structures"), &CairnWorld::list_structures);
    ClassDB::bind_method(D_METHOD("get_biome", "position"), &CairnWorld::get_biome);
    ClassDB::bind_method(D_METHOD("get_depth", "position"), &CairnWorld::get_depth);
    ClassDB::bind_method(D_METHOD("get_ground", "eye", "away_m", "directions"), &CairnWorld::get_ground);
    ClassDB::bind_method(D_METHOD("get_world_bounds"), &CairnWorld::get_world_bounds);
    bind_creatures();
    bind_touch();
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_blocks"), &CairnWorld::list_blocks);
    ClassDB::bind_method(D_METHOD("fill_frame", "terrain", "position"), &CairnWorld::fill_frame);
    ClassDB::bind_method(D_METHOD("get_arrival"), &CairnWorld::get_arrival);
    ClassDB::bind_method(D_METHOD("raise_arrival", "terrain"), &CairnWorld::raise_arrival);
    ClassDB::bind_method(D_METHOD("raise_way_back", "terrain"), &CairnWorld::raise_way_back);
    ClassDB::bind_method(D_METHOD("list_gates"), &CairnWorld::list_gates);
    ClassDB::bind_method(D_METHOD("raise_gate", "terrain", "near_position"), &CairnWorld::raise_gate);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("get_structure_dimension", "kind"), &CairnWorld::get_structure_dimension);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_tiles"), &CairnWorld::list_tiles);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_biomes"), &CairnWorld::list_biomes);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("matches_reference"), &CairnWorld::matches_reference);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "world_seed"), "set_world_seed", "get_world_seed");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "dimension"), "set_dimension", "get_dimension");
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "save", PROPERTY_HINT_RESOURCE_TYPE, "CairnSave"), "set_save", "get_save");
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
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "NETHER_SCALE", cairn::Portal::SCALE);
}

void CairnWorld::set_world_seed(int64_t value) {
    ERR_FAIL_COND_MSG(save.is_valid() || count_changes() > 0, "Choose the seed before changing any blocks");
    world_seed = uint32_t(value);
    rebuild();
}
void CairnWorld::set_dimension(Dimension value) {
    ERR_FAIL_COND_MSG(save.is_valid() || count_changes() > 0, "Choose the world before changing any blocks");
    ERR_FAIL_INDEX(int(value), int(cairn::DIMENSIONS));
    dimension = value;
    rebuild();
}
void CairnWorld::set_save(const Ref<CairnSave> &value) {
    ERR_FAIL_COND_MSG(value.is_null() || save.is_valid() || count_changes() > 0, "Choose the file before changing any blocks");
    world_seed = uint32_t(value->get_world_seed());
    rebuild();
    save = value;
    changes = save->changes[dimension];
    worker_world->set_recall(save->recall(dimension));
    main_world->set_recall(save->recall(dimension));
}
void CairnWorld::rebuild() {
    std::lock_guard<std::mutex> lock(worker_mutex);
    worker_world = std::make_unique<cairn::World>(cairn::Dimension(dimension), world_seed, 64);
    main_world = std::make_unique<cairn::World>(cairn::Dimension(dimension), world_seed, 8);
    depths = std::make_unique<Depth[]>(DEPTHS_ACROSS * DEPTHS_ACROSS);
    physics = std::make_unique<cairn::Physics>(dimension == NETHER);
    has_start = false;
    dice.state = uint32_t(cairn::now_usec());
    skylines = dimension == OVERWORLD ? std::make_unique<cairn::Skylines>() : nullptr;
}

Array CairnWorld::list_blocks() {
    Array result;
    for (int b = 0; b < cairn::BLOCK_COUNT; ++b) {
        const cairn::BlockType &type = cairn::BLOCKS[b];
        Dictionary d;
        d["name"] = cairn::BLOCKS[cairn::host_of(uint16_t(b))].name; // Nobody can tell which blocks have silverfish in them.
        d["solid"] = cairn::is_solid(uint16_t(b));
        d["full"] = cairn::is_cube(uint16_t(b));
        d["loose"] = cairn::is_loose(uint16_t(b));
        d["hangs"] = cairn::hangs(uint16_t(b));
        d["clings_to"] = cairn::clings_to(uint16_t(b));
        d["item"] = cairn::carried_as(uint16_t(b)); // The number under which it is carried.
        d["icon"] = cairn::icon_of(uint16_t(b));
        d["form"] = cairn::form_of(uint16_t(b));
        d["snow"] = cairn::snow_layers(uint16_t(b));
        d["is_built"] = b == cairn::SNOW_COVER || b >= cairn::FIRST_FORMS || cairn::laid(uint16_t(b), 1) != b; // Which form it takes stands in core/building.h.
        d["is_slab"] = cairn::is_slab(uint16_t(b));
        d["is_door"] = cairn::is_door(uint16_t(b));
        d["opens"] = type.shape == cairn::Shape::DOOR ? "door" : type.shape == cairn::Shape::TRAPDOOR ? "trapdoor" : type.shape == cairn::Shape::FENCE_GATE ? "gate" : "";
        d["by_hand"] = cairn::opens_by_hand(uint16_t(b));
        d["open"] = cairn::is_open(uint16_t(b));
        d["tall"] = cairn::is_tall(uint16_t(b));
        d["joins"] = type.shape == cairn::Shape::STAIRS || type.shape == cairn::Shape::FENCE || type.shape == cairn::Shape::WALL || type.shape == cairn::Shape::PANE; // Its shape depends on what is beside it.
        d["front"] = cairn::front_of(uint16_t(b));
        d["loot"] = cairn::is_loot(uint16_t(b)); // A chest that nobody has opened yet.
        d["sapling"] = cairn::is_sapling(uint16_t(b)) || b == cairn::AZALEA || b == cairn::FLOWERING_AZALEA;
        d["crop"] = cairn::is_crop(uint16_t(b)) ? (cairn::is_ripe(uint16_t(b)) ? 2 : 1) : 0; // It still grows, or it is ripe.
        d["source"] = type.shape == cairn::Shape::LIQUID && cairn::is_source(uint16_t(b)); // A bucket can take it up.
        const cairn::Box room = cairn::box_of(uint16_t(b));
        d["box"] = AABB(Vector3(room.from[0], room.from[1], room.from[2]), Vector3(room.to[0] - room.from[0], room.to[1] - room.from[1], room.to[2] - room.from[2]));
        d["hangs_as"] = cairn::hangs_as(uint16_t(b));
        d["bed"] = cairn::is_bed(uint16_t(b)) ? cairn::bed_way(uint16_t(b)) + (cairn::is_bed_head(uint16_t(b)) ? 4 : 0) : -1; // Which way it lies, plus 4 for its head.
        d["water"] = cairn::is_water(uint16_t(b));
        d["lava"] = cairn::is_lava(uint16_t(b));
        d["grows_in_water"] = type.shape == cairn::Shape::WATER_PLANT;
        d["level"] = cairn::amount_in(uint16_t(b)) / 9.0; // How high a liquid fills its cell if nothing covers it.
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
int64_t CairnWorld::count_changes() const {
    std::lock_guard<std::mutex> lock(changes->mutex);
    return int64_t(changes->fresh.size() + changes->writing.size());
}
bool CairnWorld::is_region_edited(Vector3i region, int region_size) const {
    using cairn::CUBE;
    const Vector3i first = region * region_size - Vector3i(1, 1, 1), last = first + Vector3i(1, 1, 1) * (region_size + 1);
    {
        std::lock_guard<std::mutex> lock(changes->mutex);
        if (changes->near_box(first.x, first.y, first.z, region_size + 2, region_size + 2, region_size + 2)) return true;
    }
    if (save.is_null()) return false;
    const cairn::Extent e = cairn::extent_of(cairn::Dimension(dimension));
    uint32_t cubes = 0;
    for (int y = MAX(first.y, e.bottom); y <= MIN(last.y, e.top - 1); ++y) cubes |= 1u << ((y - e.bottom) / CUBE);
    for (int z = cairn::floor_div(first.z, CUBE); z <= cairn::floor_div(last.z, CUBE); ++z) for (int x = cairn::floor_div(first.x, CUBE); x <= cairn::floor_div(last.x, CUBE); ++x)
        if (save->is_edited(CairnSave::key(dimension, x, z), cubes)) return true;
    return false;
}

// Below this height the regions of a column are buried. Only the overworld has such regions.
int CairnWorld::get_burial_height(int region_x, int region_z) const {
    constexpr int mask = DEPTHS_ACROSS - 1;
    const uint64_t known = depths[size_t(region_z & mask) * DEPTHS_ACROSS + size_t(region_x & mask)].value.load(std::memory_order_relaxed);
    if (dimension != OVERWORLD || known >> 16 != column_key(region_x, region_z)) return INT_MIN;
    return int(known & 0xFFFF) + cairn::WORLD_BOTTOM - 8;
}
bool CairnWorld::is_region_buried(Vector3i region) const { return (region.y + 1) * cairn::REGION <= get_burial_height(region.x, region.z); }

PackedFloat32Array CairnWorld::get_ground(Vector3 eye, float away_m, int directions) const {
    PackedFloat32Array slopes;
    slopes.resize(MAX(directions, 0));
    for (int i = 0; i < slopes.size(); ++i) {
        const float angle = (float(i) / directions - 0.5f) * float(Math::TAU);
        const int x = int(Math::floor((eye.x + away_m * Math::cos(angle)) / cairn::REGION)), z = int(Math::floor((eye.z + away_m * Math::sin(angle)) / cairn::REGION));
        slopes.set(i, float(MAX(get_burial_height(x, z), cairn::WORLD_BOTTOM - 1000) - eye.y) / away_m);
    }
    return slopes;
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
Variant CairnWorld::find_ground(Vector3i position) const { return to_variant(main_world->ground(position.x, position.z)); }
Variant CairnWorld::find_room(Vector3i position) const { return to_variant(main_world->room(position.x, position.y, position.z)); }
Variant CairnWorld::find_biome(int biome, Vector3i near_position) const {
    ERR_FAIL_INDEX_V(biome, int(cairn::BIOME_COUNT), Variant());
    return to_variant(main_world->arrive_in(cairn::Biome(biome), near_position.x, near_position.z));
}
Variant CairnWorld::find_structure(int kind, Vector3i near_position) const {
    ERR_FAIL_INDEX_V(kind, int(cairn::STRUCTURE_KINDS), Variant());
    return to_variant(main_world->arrive_at(cairn::StructureKind(kind), near_position.x, near_position.z));
}
Variant CairnWorld::find_sight(int kind, Vector3i near_position) const {
    ERR_FAIL_INDEX_V(kind, int(cairn::STRUCTURE_KINDS), Variant());
    return to_variant(main_world->find_sight(cairn::StructureKind(kind), near_position.x, near_position.z));
}
PackedStringArray CairnWorld::list_structures() {
    PackedStringArray result;
    for (const char *name : cairn::STRUCTURE_NAMES) result.push_back(name);
    return result;
}
int CairnWorld::get_structure_dimension(int kind) {
    ERR_FAIL_INDEX_V(kind, int(cairn::STRUCTURE_KINDS), 0);
    return int(cairn::dimension_of(cairn::StructureKind(kind)));
}
int CairnWorld::get_biome(Vector3i position) const { return main_world->biome(position.x, position.y, position.z); }
int CairnWorld::get_depth(Vector3i position) const { return main_world->depth(position.x, position.y, position.z); }
AABB CairnWorld::get_world_bounds() const {
    constexpr int r = cairn::WORLD_RADIUS;
    const cairn::Extent e = cairn::extent_of(cairn::Dimension(dimension));
    return AABB(Vector3(-r, e.bottom, -r), Vector3(2 * r, e.top - e.bottom, 2 * r));
}
bool CairnWorld::matches_reference() { return cairn::world_fingerprint() == cairn::REFERENCE_FINGERPRINT; }

VoxelTerrain *CairnWorld::to_terrain(Object *object, const CairnWorld *world) {
    auto *terrain = Object::cast_to<VoxelTerrain>(object);
    ERR_FAIL_COND_V_MSG(terrain == nullptr || terrain->get_generator().ptr() != world, nullptr, "This is not the terrain of this world");
    return terrain;
}

CairnWorld::EditResult CairnWorld::write(Land &land, Vector3i position, uint16_t block, bool by_player) {
    const uint16_t before = land.get(position.x, position.y, position.z);
    // Neither lock is ever waited for: a busy worker means "ask again".
    std::unique_lock<std::mutex> lock(changes->mutex, std::try_to_lock);
    if (!lock.owns_lock()) return EDIT_BUSY;
    if (!changes->fresh.has_room()) return EDIT_FULL;
    if (!land.data.try_set_voxel(block, position, BLOCK_CHANNEL)) return EDIT_BUSY;
    changes->fresh.set(position.x, position.y, position.z, block);
    lock.unlock();
    if (by_player) cairn::edit_visibility.begin(position.x, position.y, position.z, cairn::now_usec());
    cairn::by_hand = by_player;
    land.terrain.post_edit_voxel(position);
    cairn::by_hand = false;
    if (by_player) cairn::edit_visibility.end(cairn::now_usec());
    if (cairn::supports_leaves(before) || (cairn::is_leaves(before) && (by_player || block == cairn::FIRE)))
        physics->lost_branch(land, position.x, position.y, position.z);
    const bool light = cairn::changes_light(before, block);
    if (light || cairn::clear_roof(before) != cairn::clear_roof(block)) relight(land, position, light);
    if (cairn::Growing::is_tended(block)) growing.add(position.x, position.y, position.z, block, dice);
    if (cairn::is_cage(block)) herds.note_cage(position.x, position.y, position.z);
    return EDIT_DONE;
}

void CairnWorld::relight(Land &land, Vector3i at, bool changes_light) {
    int low = at.y, high = at.y;
    const auto find_height = [&] {
        std::lock_guard<std::mutex> lock(sky_mutex);
        const int16_t *height = skylines == nullptr ? nullptr : skylines->column(at.x, at.z);
        return height == nullptr ? int(cairn::NO_SKY) : int(*height);
    };
    const int from = find_height();
    if (from != cairn::NO_SKY) {
        int now = from;
        if (at.y >= from - 1) {
            // The sky reaches down to the first block from here that keeps something away.
            uint16_t here = cairn::AIR;
            int16_t roof = cairn::Roofs::NONE;
            int y = MAX(at.y, from);
            for (; y >= land.bounds.position.y; --y) {
                here = land.get(at.x, y, at.z);
                if (here == Land::UNKNOWN || cairn::shelters(here) > 0) break;
                if (roof == cairn::Roofs::NONE && cairn::clear_roof(here)) roof = int16_t(y + 1);
            }
            now = y + (here == Land::UNKNOWN ? 0 : MAX(cairn::shelters(here), 1) - 1);
            if (here == Land::UNKNOWN) {
                look_up(cairn::floor_div(at.x, cairn::CUBE), cairn::floor_div(at.z, cairn::CUBE), *main_world, nullptr);
                now = find_height();
            } else {
                if (y < land.bounds.position.y) now = land.bounds.position.y;
                std::lock_guard<std::mutex> lock(sky_mutex);
                skylines->update_roof(at.x, at.y, at.z, roof);
            }
        }
        if (now != from) {
            std::lock_guard<std::mutex> lock(sky_mutex);
            if (int16_t *height = skylines->column(at.x, at.z)) *height = int16_t(now);
            low = MIN(low, MIN(from, now));
            high = MAX(high, MAX(from, now));
        }
    }
    if (!changes_light) return;
    constexpr int REACH = cairn::BRIGHTEST;
    land.terrain.update_cairn_light(Box3i(Vector3i(at.x - REACH, low - REACH, at.z - REACH), Vector3i(2 * REACH + 1, high - low + 2 * REACH + 1, 2 * REACH + 1)));
}

int CairnWorld::try_edit(Object *object, Vector3i position, int before, int after) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND_V(terrain == nullptr || after < 0 || after >= cairn::BLOCK_COUNT || after == before, EDIT_OUTSIDE);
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
    Land land(*this, *terrain);
    if (land.get(position.x, position.y, position.z) != before) return EDIT_CHANGED;
    for (int i = 0; i < region_count; ++i)
        if (faces_after_edit(data, get_world_bounds(), regions[i], region_size, position, uint16_t(after)) > cairn::MAX_FACES) return EDIT_TOO_DETAILED;

    const EditResult result = write(land, position, uint16_t(after), true);
    if (result == EDIT_DONE) physics->notice(land, position.x, position.y, position.z);
    return result;
}

bool CairnWorld::light_tnt(Object *object, Vector3i at) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, false);
    Land land(*this, *terrain);
    return physics->prime(land, at.x, at.y, at.z);
}

int CairnWorld::rain_height(int x, int z) const {
    std::lock_guard<std::mutex> lock(sky_mutex);
    return skylines ? skylines->rain_height(x, z) : int(cairn::NO_SKY);
}
int CairnWorld::precipitation_at(Vector3i cell) const {
    return dimension == OVERWORLD ? cairn::precipitation(get_biome(cell)) : cairn::DRY;
}

// Sample a single cached sky column. An open half-block of snow is deep
// enough for natural drifts. Players can pile eight layers by hand.
bool CairnWorld::settle_snow(Object *object, int x, int z) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, false);
    if (dimension != OVERWORLD) return false;
    const int y = rain_height(x, z);
    if (y == cairn::NO_SKY) return false;
    const Vector3i cell(x, y, z);
    Land land(*this, *terrain);
    if (!land.bounds.padded(-1).contains(cell)) return false;
    const uint16_t old = land.get(x, y, z);
    const int depth = cairn::snow_layers(old);
    if (old != cairn::AIR && !depth) return false;
    if (!depth && (!raining || precipitation_at(cell) != cairn::SNOWFALL)) return false;
    const uint16_t below = land.get(x, y - 1, z);
    if (below == Land::UNKNOWN || !cairn::bears(below, 0) || cairn::is_water(below) ||
            (!cairn::is_cube(below) && !cairn::clear_roof(below) && cairn::shape_of(below) != cairn::Shape::UPPER_SLAB)) return false;
    const bool melts = light_at(land, cell).y >= 12;
    if (melts && !depth) return false;
    if (!melts && (!raining || depth >= 4 || (depth && precipitation_at(cell) != cairn::SNOWFALL))) return false;
    if (!melts) {
        const cairn::Box layer{ { double(x), double(y), double(z) }, { x + 1.0, y + (depth + 1) * 0.125, z + 1.0 } };
        if (player.is_there && cairn::overlap(layer, player.box())) return false;
        for (const auto &c : creatures.all) if (!c.dying && cairn::overlap(layer, c.box())) return false;
    }
    const uint16_t block = cairn::layer_of_snow(depth + (melts ? -1 : 1));
    if (!land.set(x, y, z, block)) return false;
    physics->notice(land, x, y, z);
    return true;
}

// One strike has one endpoint for the bolt, sound and damage. An exposed
// copper rod attracts it even if a glass roof lies below the tip.
Variant CairnWorld::lightning(Object *object, int x, int z) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Variant());
    if (!raining || dimension != OVERWORLD) return Variant();
    Land land(*this, *terrain);
    Vector3i hit(x, rain_height(x, z), z);
    if (hit.y == cairn::NO_SKY || precipitation_at(hit) == cairn::DRY || land.get(x, hit.y - 1, z) == Land::UNKNOWN) return Variant();
    constexpr int RADIUS = 16;
    int best = RADIUS * RADIUS + 1;
    for (int i = -RADIUS; i <= RADIUS; ++i) for (int k = -RADIUS; k <= RADIUS; ++k) {
        const int d = i * i + k * k;
        if (d >= best) continue;
        const int top = rain_height(x + i, z + k);
        if (top == cairn::NO_SKY || !cairn::lightning_rod(land.get(x + i, top - 1, z + k))) continue;
        best = d;
        hit = Vector3i(x + i, top, z + k);
    }
    const double cx = hit.x + 0.5, cz = hit.z + 0.5;
    const auto struck = [&](double a, double eyes, double b) {
        const double dx = a - cx, dz = b - cz;
        return dx * dx + dz * dz <= 9 && eyes >= hit.y - 3 && eyes < hit.y + 9 &&
                eyes >= rain_height(int(std::floor(a)), int(std::floor(b)));
    };
    auto stage = stage_for(land);
    if (player.is_there && player.is_prey && struck(player.x, player.y + player.eyes, player.z))
        attacks.push_back({ cairn::Harm::THUNDERBOLT, 5, { cx, double(hit.y), cz }, {}, false, 0, 0, 80 });
    for (auto &c : creatures.all) {
        if (!struck(c.x, c.y + c.eyes(), c.z)) continue;
        if (creatures.hurt(stage, c, cairn::Harm::THUNDERBOLT, 5) && !cairn::is_fireproof(c.species)) c.burns = MAX(80, c.burns);
    }
    if (land.get(hit.x, hit.y - 1, hit.z) == cairn::TNT) physics->prime(land, hit.x, hit.y - 1, hit.z);
    return Vector3(real_t(cx), real_t(hit.y), real_t(cz));
}

// A single brush stroke, including the edit journal. The spatial lock keeps
// mesh readers out until the last leaf is in. Never wait for a busy worker.
bool CairnWorld::grow_tree(Land &land, Vector3i root) {
    cairn::Tree tree;
    if (!tree.plan(land, root.x, root.y, root.z, uint32_t(dice.roll(1 << 24)))) return false;
    Vector3i low = root, high = root;
    const Box3i allowed = land.bounds.padded(-1);
    for (const auto &p : tree.parts) {
        const Vector3i at(p.x, p.y, p.z);
        if (!allowed.contains(at)) return false;
        low = low.min(at);
        high = high.max(at);
        if (cairn::is_solid(p.block)) {
            const cairn::Box cell{ { double(p.x), double(p.y), double(p.z) }, { p.x + 1., p.y + 1., p.z + 1. } };
            if ((player.is_there && cairn::overlap(cell, player.box())) || is_crowded(AABB(Vector3(at), Vector3(1, 1, 1)), false)) return false;
        }
    }
    const Box3i area = Box3i::from_min_max(low, high + Vector3i(1, 1, 1));
    const zylann::BoxBounds3i cubes(area.downscaled(cairn::CUBE));
    std::unique_lock<std::mutex> journal(changes->mutex, std::try_to_lock);
    if (!journal.owns_lock() || changes->fresh.size() + tree.parts.size() > cairn::EditStore::CAPACITY) return false;
    auto &space = land.data.get_spatial_lock(0);
    if (!space.try_lock_write(cubes)) return false;
    // All touched cubes were found loaded during planning on this same main thread.
    std::vector<std::shared_ptr<VoxelBuffer>> buffers;
    buffers.reserve(tree.parts.size());
    for (const auto &p : tree.parts) {
        buffers.push_back(land.data.try_get_block_voxels(Vector3i(p.x >> 4, p.y >> 4, p.z >> 4)));
        if (!buffers.back()) { space.unlock_write(cubes); return false; }
    }
    for (size_t i = 0; i < tree.parts.size(); ++i) {
        const auto &p = tree.parts[i];
        buffers[i]->set_voxel(p.block, p.x & 15, p.y & 15, p.z & 15, BLOCK_CHANNEL);
        changes->fresh.set(p.x, p.y, p.z, p.block);
    }
    space.unlock_write(cubes);
    journal.unlock();
    if (skylines != nullptr) {
        std::lock_guard<std::mutex> lock(sky_mutex);
        for (const auto &p : tree.parts) {
            const int shade = cairn::shelters(p.block);
            if (shade == 0) continue;
            if (int16_t *height = skylines->column(p.x, p.z)) {
                low.y = MIN(low.y, int(*height));
                *height = int16_t(MAX(int(*height), p.y + shade - 1));
            }
        }
    }
    land.terrain.post_edit_area(area, true);
    land.terrain.update_cairn_light(Box3i::from_min_max(low, high + Vector3i(1, 1, 1)).padded(cairn::BRIGHTEST));
    for (const auto &p : tree.parts) if (!cairn::is_leaves(p.block)) physics->notice(land, p.x, p.y, p.z);
    return true;
}

bool CairnWorld::feed_tree(Object *object, Vector3i position) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, false);
    Land land(*this, *terrain);
    const uint16_t b = land.get(position.x, position.y, position.z);
    if (!cairn::is_sapling(b) && b != cairn::AZALEA && b != cairn::FLOWERING_AZALEA) return false;
    if (dice.roll(100) >= 45) return true;
    if (cairn::is_sapling(b) && cairn::seedling(b) == b) return land.set(position.x, position.y, position.z, uint16_t(b + 1));
    return grow_tree(land, position);
}

void CairnWorld::pass_time(Object *object, double seconds) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL(terrain);
    Land land(*this, *terrain);
    wake_arrivals(land);
    notice_bushes(land);
    for (clock = MIN(clock + seconds * TICKS_A_SECOND, MOST_TICKS); clock >= 1; clock -= 1) {
        physics->tick(land);
        drops.tick(land, land.bounds.position.y);
        chips.tick(land);
        growing.tick(land, [&](int x, int y, int z) { const Vector2i light = light_at(land, Vector3i(x, y, z)); return MAX(light.x - darkness, light.y); }, dice);
        live(land);
        for (Flight &f : flights) ++f.ticks;
        flights.erase(std::remove_if(flights.begin(), flights.end(), [](const Flight &f) { return f.ticks >= FLIGHT_TICKS; }), flights.end());
    }
    physics->work(land, THINGS_AT_ONCE);
    note_left();
    if (!tend_drops(land)) tend_creatures(land);
}
void CairnWorld::note_running(Vector3i cube) {
    if (running.size() < MOST_RUNNING && std::find(running.begin(), running.end(), cube) == running.end()) running.push_back(cube);
}
// What was planned for land that has been unloaded waits until it comes back.
void CairnWorld::note_left() {
    for (const cairn::Physics::Left &l : physics->left) {
        const Vector3i cell(l.cell.x, l.cell.y, l.cell.z);
        if (l.is_liquid) note_running(zylann::math::floordiv(cell, cairn::CUBE));
        else restless.push_back({ cell, 0 });
    }
    physics->left.clear();
}
PackedInt32Array CairnWorld::get_running() const {
    std::vector<Vector3i> cubes = running;
    for (const cairn::Physics::Cell &c : physics->restless(true)) cubes.push_back(zylann::math::floordiv(Vector3i(c.x, c.y, c.z), cairn::CUBE));
    std::sort(cubes.begin(), cubes.end());
    cubes.erase(std::unique(cubes.begin(), cubes.end()), cubes.end());
    PackedInt32Array result;
    for (const Vector3i &c : cubes) { result.push_back(c.x); result.push_back(c.y); result.push_back(c.z); }
    return result;
}
void CairnWorld::set_running(const PackedInt32Array &cubes) {
    ERR_FAIL_COND(cubes.size() % 3 != 0);
    for (int i = 0; i < cubes.size(); i += 3) note_running(Vector3i(cubes[i], cubes[i + 1], cubes[i + 2]));
}
void CairnWorld::wake_arrivals(Land &land) {
    for (int looks = MIN(int(running.size()), LOOKS_AT_ONCE); looks > 0; --looks) {
        if (next_running >= running.size()) next_running = 0;
        const Vector3i cube = running[next_running];
        if (!land.has(cube, 1)) { ++next_running; continue; }
        running[next_running] = running.back();
        running.pop_back();
        physics->resume(land, cube.x * cairn::CUBE, cube.y * cairn::CUBE, cube.z * cairn::CUBE, cairn::CUBE);
    }
    std::vector<Arrival> some;
    const auto take = [&some](std::vector<Arrival> &from) {
        const auto end = from.begin() + ptrdiff_t(MIN(from.size(), size_t(ARRIVALS_AT_ONCE)));
        some.assign(from.begin(), end);
        from.erase(from.begin(), end);
    };
    {
        std::lock_guard<std::mutex> lock(arrivals_mutex);
        take(arrivals);
    }
    const uint64_t now = cairn::now_usec();
    for (const Arrival &a : some) {
        const Vector3i cube = zylann::math::floordiv(a.place, cairn::CUBE);
        if (land.has(cube, 1)) physics->resume(land, a.place.x, a.place.y, a.place.z, cairn::CUBE);
        else if (land.has(cube, 0) || now - a.usec < 10000000) {
            std::lock_guard<std::mutex> lock(arrivals_mutex);
            arrivals.push_back(a); // It or what lies around it is still on its way.
        }
    }
    take(restless);
    for (const Arrival &a : some) {
        if (land.has(zylann::math::floordiv(a.place, cairn::CUBE), 1)) physics->wake(land, a.place.x, a.place.y, a.place.z);
        else restless.push_back(a);
    }
}
// Whether somebody has to look after a block as long as it is loaded.
static bool needs_care(uint16_t block) { return block >= cairn::BERRY_BUSH && (cairn::Growing::is_tended(block) || cairn::is_cage(block)); }
void CairnWorld::notice_bushes(Land &land) {
    Arrival a;
    {
        std::lock_guard<std::mutex> lock(arrivals_mutex);
        if (thickets.empty()) return;
        a = thickets.front();
        thickets.erase(thickets.begin());
    }
    if (land.has(zylann::math::floordiv(a.place, cairn::CUBE), 0)) {
        for (int z = 0; z < cairn::CUBE; ++z) for (int x = 0; x < cairn::CUBE; ++x) for (int y = 0; y < cairn::CUBE; ++y)
            if (const Vector3i at = a.place + Vector3i(x, y, z); needs_care(land.get(at.x, at.y, at.z))) {
                if (cairn::is_cage(land.get(at.x, at.y, at.z))) herds.note_cage(at.x, at.y, at.z);
                else growing.add(at.x, at.y, at.z, land.get(at.x, at.y, at.z), dice);
            }
    } else if (cairn::now_usec() - a.usec < 10000000) {
        std::lock_guard<std::mutex> lock(arrivals_mutex);
        thickets.push_back(a); // It is still on its way.
    }
}
void CairnWorld::settle(Object *object) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL(terrain);
    Land land(*this, *terrain, true);
    physics->settle(land);
    note_left();
    tend_drops(land);
}

// ---- What lies around -----------------------------------------------------

// Returns whether it has looked how light it is somewhere.
bool CairnWorld::tend_drops(Land &land) {
    for (const cairn::Physics::Loose &l : physics->loose) {
        harvest(Vector3i(l.cell.x, l.cell.y, l.cell.z), l.block, cairn::BY_ITSELF);
        noises.note(cairn::Noise::BREAKS, l.block, l.cell.x + 0.5, l.cell.y + 0.5, l.cell.z + 0.5);
    }
    physics->loose.clear();
    cairn::Drops::Drop *oldest = nullptr;
    for (cairn::Drops::Drop &d : drops.all) {
        d.light_age += cairn::Drops::moved_on(d) ? LIGHT_LASTS / 4 : 1;
        if (oldest == nullptr || d.light_age > oldest->light_age) oldest = &d;
    }
    if (oldest == nullptr || oldest->light_age < LIGHT_LASTS) return false;
    const Vector2i light = light_at(land, Vector3i(int(Math::floor(oldest->x)), int(Math::floor(oldest->y + 0.1)), int(Math::floor(oldest->z))));
    oldest->sun = uint8_t(light.x);
    oldest->lamp = uint8_t(light.y);
    oldest->light_age = 0;
    return true;
}
void CairnWorld::drop(int item, int count, int wear, Vector3 position, Vector3 speed, int wait_ticks) {
    ERR_FAIL_COND(!cairn::is_item(uint16_t(item)) || count <= 0);
    drops.add({ uint16_t(item), count, wear }, position.x, position.y, position.z, speed.x, speed.y, speed.z, wait_ticks).light_age = LIGHT_LASTS;
}
void CairnWorld::harvest(Vector3i position, int block, int held) {
    ERR_FAIL_INDEX(block, int(cairn::BLOCK_COUNT));
    cairn::harvest(uint16_t(block), uint16_t(held), dice, [&](uint16_t item, int count) { drops.pop({ item, count, 0 }, position.x, position.y, position.z, dice); });
    if (cairn::is_infested(uint16_t(block))) let_out(position);
}
Array CairnWorld::find_drops(AABB box, bool also_new) const {
    Array result;
    for (const cairn::Drops::Drop &d : drops.all) {
        const cairn::Box b = cairn::Drops::box_around(d);
        if ((d.wait == 0 || also_new) && box.intersects(AABB(Vector3(b.from[0], b.from[1], b.from[2]), Vector3(1, 1, 1) * cairn::Drops::WIDE))) result.push_back(varray(int64_t(d.number), d.what.item, d.what.count, d.what.wear));
    }
    return result;
}
void CairnWorld::take_drop(int64_t number, int count) {
    if (const cairn::Drops::Drop *d = drops.find(uint32_t(number))) flights.push_back({ *d, 0 });
    drops.take(uint32_t(number), count);
}
// Places and speeds are written in thousandths, which keeps the text short.
Array CairnWorld::describe_drops() const {
    const auto thousandths = [](double value) { return int64_t(Math::round(value * 1000)); };
    Array result;
    for (const cairn::Drops::Drop &d : drops.all) result.push_back(varray(d.what.item, d.what.count, d.what.wear, thousandths(d.x), thousandths(d.y), thousandths(d.z),
            thousandths(d.speed[0]), thousandths(d.speed[1]), thousandths(d.speed[2]), d.age, d.wait));
    return result;
}
void CairnWorld::resume_drops(const Array &heaps) {
    for (const Variant &each : heaps) {
        const Array h = each;
        ERR_CONTINUE(h.size() != 11);
        const uint16_t item = cairn::carried_as(uint16_t(int(h[0])));
        ERR_CONTINUE(!cairn::is_item(item) || int(h[1]) <= 0);
        cairn::Drops::Drop &d = drops.add({ item, int(h[1]), int(h[2]) }, double(h[3]) / 1000, double(h[4]) / 1000, double(h[5]) / 1000, double(h[6]) / 1000, double(h[7]) / 1000, double(h[8]) / 1000, int(h[10]));
        d.age = int(h[9]);
        d.light_age = LIGHT_LASTS;
    }
}
Dictionary CairnWorld::show_drops(Vector3i origin, Vector3 eye, Vector3 to) const {
    struct Looks { std::vector<float> numbers; };
    std::unordered_map<uint16_t, Looks> by_item;
    const double part = CLAMP(clock, 0.0, 1.0);
    const auto show = [&](const cairn::Drops::Drop &d, double x, double y, double z) {
        std::vector<float> &out = by_item[d.what.item].numbers;
        const bool flat = CairnMesher::get_item_picture(d.what.item) >= 0;
        const double phase = d.number % 64 * 0.1, scale = flat ? 0.5 : 0.25, turn = (d.age + part) / 20 + phase;
        const double cosine = Math::cos(turn) * scale, sine = Math::sin(turn) * scale;
        const int count = d.what.count, copies = count > 48 ? 5 : count > 32 ? 4 : count > 16 ? 3 : count > 1 ? 2 : 1;
        for (int copy = 0; copy < copies; ++copy) {
            // Several are drawn for a heap, side by side or one behind the other.
            const uint32_t roll = cairn::hash_cell(uint32_t(copy), d.what.item, copy);
            const auto aside = [&](int shift, double reach) { return copy == 0 ? 0.0 : (double(roll >> shift & 255) / 255 - 0.5) * 2 * reach; };
            double off_x = aside(0, flat ? 0.075 : 0.15), off_y = aside(8, flat ? 0.075 : 0.15), off_z = flat ? 0 : aside(16, 0.15);
            if (flat) off_z = 0.047 * (copy - (copies - 1) / 2.0);
            const double unit = 1 / scale;
            const float row[20] = { float(cosine), 0, float(sine), float(x + (off_x * cosine + off_z * sine) * unit - origin.x), 0, float(scale), 0, float(y + off_y - origin.y),
                float(-sine), 0, float(cosine), float(z + (off_z * cosine - off_x * sine) * unit - origin.z), 1, 1, 1, 1, float(d.sun * 4), float(d.lamp * 4), 0, 0 };
            out.insert(out.end(), std::begin(row), std::end(row));
        }
    };
    for (const cairn::Drops::Drop &d : drops.all) {
        const double x = Math::lerp(d.before[0], d.x, part), y = Math::lerp(d.before[1], d.y, part), z = Math::lerp(d.before[2], d.z, part);
        if (Vector3(x, y, z).distance_squared_to(eye) < DROPS_SHOW_M * DROPS_SHOW_M) show(d, x, y + 0.35 + 0.1 * Math::sin((d.age + part) / 10 + d.number % 64 * 0.1), z);
    }
    for (const cairn::Shots::Shot &shot : shots.all) {
        if (shot.item == cairn::ARROW || shot.item == cairn::SPARK) continue; // They are figures.
        cairn::Drops::Drop d;
        d.what = { shot.item, 1, 0 };
        d.number = shot.number;
        d.age = shot.age * 6;
        show(d, Math::lerp(shot.before[0], shot.x, part), Math::lerp(shot.before[1], shot.y, part), Math::lerp(shot.before[2], shot.z, part));
    }
    for (const Flight &f : flights) {
        const double way = MIN((f.ticks + part) / FLIGHT_TICKS, 1.0), share = way * way;
        show(f.from, Math::lerp(f.from.x, double(to.x), share), Math::lerp(f.from.y + 0.35, double(to.y), share), Math::lerp(f.from.z, double(to.z), share));
    }
    Dictionary result;
    for (const auto &[item, looks] : by_item) {
        PackedFloat32Array numbers;
        numbers.resize(int64_t(looks.numbers.size()));
        std::copy(looks.numbers.begin(), looks.numbers.end(), numbers.ptrw());
        result[item] = numbers;
    }
    return result;
}

cairn::Chips::Look CairnWorld::look_at(Land &land, Vector3i position, uint16_t block) {
    const Vector2i light = light_at(land, position);
    cairn::Chips::Look look;
    look.sun = uint8_t(light.x);
    look.lamp = uint8_t(light.y);
    const cairn::Tint tint = cairn::BLOCKS[block].tint;
    if (tint == cairn::Tint::PLAIN || block == cairn::TURF) return look; // Pieces of turf are soil.
    const cairn::BiomeType &here = cairn::BIOMES[get_biome(position)];
    const uint32_t colour = tint == cairn::Tint::GRASS ? here.grass : tint == cairn::Tint::LEAVES ? here.leaves : here.water;
    look.r = uint8_t(colour >> 16);
    look.g = uint8_t(colour >> 8);
    look.b = uint8_t(colour);
    return look;
}
void CairnWorld::burst(Object *object, Vector3i position, int block) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND(terrain == nullptr || block <= cairn::AIR || block >= cairn::BLOCK_COUNT);
    Land land(*this, *terrain);
    chips.burst(uint16_t(block), position.x, position.y, position.z, look_at(land, position, uint16_t(block)), dice);
}
void CairnWorld::chip(Object *object, Vector3i position, int block, Vector3i side) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND(terrain == nullptr || block <= cairn::AIR || block >= cairn::BLOCK_COUNT);
    Land land(*this, *terrain);
    int face = 0;
    for (int f = 0; f < 6; ++f) if (const int *out = cairn::detail::FACES[f].out; Vector3i(out[0], out[1], out[2]) == side) face = f;
    chips.chip(uint16_t(block), position.x, position.y, position.z, face, look_at(land, position + side, uint16_t(block)), dice);
}
void CairnWorld::crumble(Object *object, int item, const Transform3D &eyes) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND(terrain == nullptr || !cairn::is_thing(uint16_t(item)));
    Land land(*this, *terrain);
    const Vector3i at = Vector3i(eyes.origin.floor());
    const Vector2i light = light_at(land, at);
    cairn::Chips::Look look;
    look.sun = uint8_t(light.x);
    look.lamp = uint8_t(light.y);
    const auto about = [this](double middle, double reach) { return middle + reach * (dice.roll(2001) - 1000) / 1000.0; };
    // As in Java Edition they come from below the eyes and fly ahead and up.
    for (int n = 0; n < 5; ++n) {
        const Vector3 from = eyes.xform(Vector3(real_t(about(0, 0.15)), real_t(about(-0.6, 0.3)), -0.6f));
        const Vector3 way = eyes.basis.xform(Vector3(real_t(about(0, 0.05)), real_t(about(0.15, 0.05)), 0));
        chips.crumb(uint16_t(item), from.x, from.y, from.z, way.x, way.y + 0.05, way.z, look, dice);
    }
}
PackedFloat32Array CairnWorld::show_chips(Vector3i origin) const {
    PackedFloat32Array numbers;
    numbers.resize(int64_t(chips.all.size()) * 20);
    float *out = numbers.ptrw();
    const double part = CLAMP(clock, 0.0, 1.0);
    for (const cairn::Chips::Chip &c : chips.all) {
        const float x = float(Math::lerp(c.before[0], c.x, part) - origin.x), y = float(Math::lerp(c.before[1], c.y, part) - origin.y), z = float(Math::lerp(c.before[2], c.z, part) - origin.z);
        const cairn::Chips::Shown shown = cairn::Chips::shown(c);
        const float row[20] = { c.size, 0, 0, x, 0, c.size, 0, y, 0, 0, c.size, z, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.speck == cairn::Chips::PIECE ? 0.7f : 1.0f, // Pieces of blocks are a little darker than these.
            float(shown.picture), float(shown.left + 16 * shown.top + 256 * shown.zoom), float(c.sun * 4), float(c.lamp * 4) };
        out = std::copy(std::begin(row), std::end(row), out);
    }
    return numbers;
}

Array CairnWorld::get_falling() const {
    Array result;
    for (const cairn::Physics::Falling &f : physics->falling)
        result.push_back(varray(int64_t(f.number), f.block, Vector3(f.x, real_t(f.before + (f.y - f.before) * clock), f.z)));
    for (const auto &c : physics->charges)
        result.push_back(varray(int64_t(c.number), int(cairn::TNT), Vector3(c.x, real_t(c.before + (c.y - c.before) * clock), c.z), c.left));
    return result;
}
int64_t CairnWorld::count_motion() const { return int64_t(physics->falling.size() + physics->charges.size() + physics->planned()); }
Dictionary CairnWorld::describe_motion() const {
    Array falling, cells, fuses;
    for (const auto &c : physics->charges) fuses.push_back(varray(c.x, c.y, c.z, c.speed, c.left));
    for (const cairn::Physics::Falling &f : physics->falling) falling.push_back(varray(f.block, f.x, f.y, f.z, f.speed));
    for (const cairn::Physics::Cell &c : physics->restless(false)) cells.push_back(varray(c.x, c.y, c.z));
    for (const Arrival &a : restless) cells.push_back(varray(a.place.x, a.place.y, a.place.z));
    Dictionary result;
    result["falling"] = falling;
    result["restless"] = cells;
    if (!fuses.is_empty()) result["fuses"] = fuses;
    return result;
}
void CairnWorld::resume_motion(const Dictionary &motion) {
    for (const Variant &each : Array(motion.get("fuses", Array()))) {
        const Array f = each;
        if (f.size() != 5 || int(f[4]) < 1 || int(f[4]) > cairn::Physics::FUSE_TICKS) continue;
        physics->resume_charge(int(f[0]), double(f[1]), int(f[2]), double(f[3]), int(f[4]));
    }
    for (const Variant &each : Array(motion.get("falling", Array()))) {
        const Array f = each;
        ERR_CONTINUE(f.size() != 5 || int(f[0]) <= cairn::AIR || int(f[0]) >= cairn::BLOCK_COUNT);
        physics->drop(uint16_t(int(f[0])), int(f[1]), double(f[2]), int(f[3]), double(f[4]));
    }
    for (const Variant &each : Array(motion.get("restless", Array()))) {
        const Array c = each;
        ERR_CONTINUE(c.size() != 3);
        restless.push_back({ Vector3i(int(c[0]), int(c[1]), int(c[2])), 0 });
    }
}
bool CairnWorld::has_support(Object *object, Vector3i position, int block) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, false);
    Land land(*this, *terrain);
    return cairn::Physics::is_held(land, position.x, position.y, position.z, uint16_t(block));
}

namespace {
Array describe(const cairn::Portal &p) {
    Array numbers;
    if (p.is_there()) for (const int number : { p.x, p.y, p.z, int(p.along_x), p.wide, p.high }) numbers.push_back(number);
    return numbers;
}
} // namespace
Array CairnWorld::light_portal(Object *object, Vector3i position) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Array());
    Land land(*this, *terrain, true);
    const cairn::Portal portal = cairn::frame_around([&land](int x, int y, int z) { return land.get(x, y, z); }, position.x, position.y, position.z);
    portal.each_cell([&](int x, int y, int z, bool is_frame) { if (!is_frame && portal.is_there() && land.set(x, y, z, portal.film())) physics->notice(land, x, y, z); });
    return describe(portal);
}
bool CairnWorld::has_portal(Object *object, const Array &numbers) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND_V(terrain == nullptr || numbers.size() != 6, false);
    Land land(*this, *terrain);
    const cairn::Portal portal{ int(numbers[0]), int(numbers[1]), int(numbers[2]), int(numbers[3]) != 0, int(numbers[4]), int(numbers[5]) };
    return portal.wide <= cairn::Portal::MOST && portal.high <= cairn::Portal::MOST && cairn::is_whole([&land](int x, int y, int z) { return land.get(x, y, z); }, portal);
}
Array CairnWorld::raise_portal(Object *object, Vector3i position, bool along_x) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Array());
    Land land(*this, *terrain, true);
    const cairn::Site site = cairn::find_site([&land](int x, int y, int z) { return land.get(x, y, z); }, position.x, position.y, position.z, along_x,
            land.bounds.position.y + 1, land.bounds.position.y + land.bounds.size.y - 1);
    cairn::raise(site, [&](int x, int y, int z, uint16_t block) { replace(land, x, y, z, block); });
    return describe(site.portal);
}
void CairnWorld::replace(Land &land, int x, int y, int z, uint16_t block) {
    const uint16_t before = land.get(x, y, z);
    if (before == block || !land.set(x, y, z, block)) return;
    physics->notice(land, x, y, z);
    if (cairn::is_furnace(before) || cairn::is_chest(before) || cairn::is_loot(before)) ruins.push_back({ Vector3i(x, y, z), before });
}
int CairnWorld::fill_frame(Object *object, Vector3i at) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, 0);
    Land land(*this, *terrain, true);
    if (land.get(at.x, at.y, at.z) != cairn::END_FRAME || !land.set(at.x, at.y, at.z, cairn::END_FRAME_FILLED)) return 0;
    int middle[2]{};
    if (!cairn::ring_around([&land](int x, int y, int z) { return land.get(x, y, z); }, at.x, at.y, at.z, middle)) return 1;
    cairn::open_ring(middle[0], at.y, middle[1], [&](int x, int y, int z, uint16_t block) { replace(land, x, y, z, block); });
    return 2;
}
int CairnWorld::ground_at(int x, int z) const {
    const cairn::Place ground = main_world->ground(x, z);
    return ground.found ? ground.y : cairn::NO_GROUND;
}
Vector3i CairnWorld::get_arrival() const {
    const cairn::Arrival at = cairn::Arrival::find([this](int x, int z) { return ground_at(x, z); });
    return Vector3i(at.x, at.y, at.z);
}
void CairnWorld::raise_arrival(Object *object) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND(terrain == nullptr || dimension != THE_END);
    Land land(*this, *terrain, true);
    const Vector3i at = get_arrival();
    cairn::Arrival{ at.x, at.y, at.z }.raise([&](int x, int y, int z, uint16_t block) { replace(land, x, y, z, block); });
}
Variant CairnWorld::set_up(Object *object, Vector2i middle, const cairn::Spots &spots, uint16_t film, const std::function<void(Land &, Vector3i, const Put &)> &raise) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND_V(terrain == nullptr || dimension != THE_END, Variant());
    Land land(*this, *terrain, true);
    const int reach = spots.rings * spots.spacing + spots.reach + 1;
    const Vector3i low(middle.x - reach, land.bounds.position.y, middle.y - reach), high(middle.x + reach, land.bounds.position.y + land.bounds.size.y - 1, middle.y + reach);
    if (!land.data.has_all_blocks_in_area(Box3i::from_min_max(low, high + Vector3i(1, 1, 1)).downscaled(land.data.get_block_size()), 0)) return Variant();
    Vector3i found; // Where its film is.
    const auto look_at_place = [&](int x, int z) {
        found = Vector3i(x, cairn::level_around([this](int i, int k) { return ground_at(i, k); }, x, z, spots.reach), z);
        return found.y != cairn::NO_GROUND;
    };
    const auto stands_there = [&](int x, int z) { return look_at_place(x, z) && land.get(x, found.y, z) == film; };
    // Where everything is as it was made, or free, nobody has built anything.
    const auto is_untouched = [&](int x, int z) {
        const int side = 2 * spots.reach + 1, tall = spots.high + 1;
        if (!look_at_place(x, z)) return false;
        std::vector<uint16_t> natural(size_t(side) * tall * side);
        const cairn::BlockBox box{ x - spots.reach, found.y - 1, z - spots.reach, side, tall, side, natural.data() };
        main_world->build(box);
        for (int k = box.z; k < box.z + side; ++k) for (int i = box.x; i < box.x + side; ++i) for (int j = box.y; j < box.y + tall; ++j)
            if (const uint16_t now = land.get(i, j, k); now != cairn::AIR && now != box.at(i, j, k)) return false;
        return true;
    };
    if (spots.each(middle.x, middle.y, stands_there)) return found;
    // If there is something everywhere, it takes the first place all the same.
    if (!spots.each(middle.x, middle.y, is_untouched) && !look_at_place(middle.x, middle.y)) return Variant();
    raise(land, found, [&](int x, int y, int z, uint16_t block) { replace(land, x, y, z, block); });
    return found;
}
Variant CairnWorld::raise_way_back(Object *object) {
    return set_up(object, Vector2i(0, 0), cairn::WayBack::SPOTS, cairn::END_PORTAL, [](Land &land, Vector3i at, const Put &put) {
        cairn::WayBack::raise([&land](int x, int y, int z) { return land.get(x, y, z); }, at.x, at.y, at.z, put);
    });
}
Array CairnWorld::list_gates() {
    ERR_FAIL_COND_V(dimension != THE_END, Array());
    Array found;
    for (const bool is_far : { false, true }) for (int n = 0; n < cairn::Gate::COUNT; ++n) {
        const int x = cairn::Gate::PLACES[n][0], z = cairn::Gate::PLACES[n][1];
        const cairn::Place at = is_far ? main_world->far_gate(n) : cairn::Place{ x, ground_at(x, z), z, true };
        found.push_back(at.found ? Variant(Vector3i(at.x, at.y, at.z)) : Variant());
    }
    return found;
}
Variant CairnWorld::raise_gate(Object *object, Vector3i near_position) {
    return set_up(object, Vector2i(near_position.x, near_position.z), cairn::Gate::SPOTS, cairn::END_GATEWAY, [](Land &land, Vector3i at, const Put &put) {
        cairn::Gate::raise([&land](int x, int y, int z) { return land.get(x, y, z); }, at.x, at.y, at.z, put);
    });
}
Vector2i CairnWorld::get_light(Object *object, Vector3i position) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Vector2i());
    Land land(*this, *terrain);
    return light_at(land, position);
}
Vector2i CairnWorld::light_at(Land &land, Vector3i position) {
    std::lock_guard<std::mutex> lock(sky_mutex);
    const auto is_open = [this](int x, int y, int z) {
        const int16_t *open_from = skylines == nullptr ? nullptr : skylines->column(x, z);
        return open_from != nullptr && y >= *open_from;
    };
    const std::array<int, 2> light = finder.find([&land](int x, int y, int z) { return land.get(x, y, z); }, is_open, position.x, position.y, position.z);
    return Vector2i(light[0], light[1]);
}
int CairnWorld::feel(Object *object, Vector3 position, double eyes_m, bool firmly) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, 0);
    Land land(*this, *terrain);
    const auto get = [&land](int x, int y, int z) { const uint16_t b = land.get(x, y, z); return b == Land::UNKNOWN ? uint16_t(cairn::AIR) : b; };
    const int void_from = land.bounds.position.y - cairn::VOID_BEGINS;
    return cairn::feel(get, position.x, position.y, position.z, eyes_m, firmly) | (position.y < void_from ? int(cairn::IN_THE_VOID) : 0);
}
Vector3 CairnWorld::get_current(Object *object, Vector3i position) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Vector3());
    Land land(*this, *terrain);
    float x, z;
    cairn::current([&](int i, int j, int k) { return land.get(i, j, k); }, position.x, position.y, position.z, x, z);
    return Vector3(x, 0, z);
}

int CairnWorld::get_used_channels_mask() const { return 1 << BLOCK_CHANNEL; }

void CairnWorld::describe_region(Vector3i origin, cairn::Surroundings &place) const {
    std::lock_guard<std::mutex> lock(worker_mutex);
    worker_world->describe(origin.x, origin.y, origin.z, place);
    if (dimension != OVERWORLD) return;
    const Vector3i region = zylann::math::floordiv(origin, cairn::REGION);
    const int lowest = CLAMP(place.lowest - cairn::WORLD_BOTTOM, 0, 0xFFFF);
    constexpr int mask = DEPTHS_ACROSS - 1;
    depths[size_t(region.z & mask) * DEPTHS_ACROSS + size_t(region.x & mask)].value.store(column_key(region.x, region.z) << 16 | uint64_t(lowest), std::memory_order_relaxed);
}

void CairnWorld::find_open_sky(Vector3i origin, int *open_from) const {
    using cairn::CUBE;
    constexpr int SIDE = cairn::Light::SIDE;
    std::fill_n(open_from, SIDE * SIDE, skylines != nullptr ? -SIDE : int(cairn::NO_SKY));
    if (skylines == nullptr) return;
    std::lock_guard<std::mutex> lock(sky_mutex);
    for (int k = 0; k < SIDE; k += CUBE) for (int i = 0; i < SIDE; i += CUBE) {
        const int x = cairn::floor_div(origin.x + i, CUBE), z = cairn::floor_div(origin.z + k, CUBE);
        if (!skylines->has(x, z)) continue; // Beyond the edge of the world.
        const cairn::Skyline &line = skylines->get(x, z);
        for (int c = 0; c < CUBE; ++c) for (int a = 0; a < CUBE; ++a) open_from[(k + c) * SIDE + i + a] = line[c * CUBE + a] - origin.y;
    }
}
void CairnWorld::look_up(int square_x, int square_z, cairn::World &generator, std::mutex *generator_mutex) {
    using cairn::CUBE;
    const cairn::Extent e = cairn::extent_of(cairn::Dimension(dimension));
    std::vector<cairn::BlockChange> changed;
    {
        std::lock_guard<std::mutex> lock(changes->mutex);
        changes->for_box(square_x * CUBE, e.bottom, square_z * CUBE, CUBE, e.top - e.bottom, CUBE,
                [&](int x, int y, int z, uint16_t block) { changed.push_back({ x - square_x * CUBE, y - e.bottom, z - square_z * CUBE, block }); });
    }
    const CairnSave::Found column = save.is_valid() ? save->find(CairnSave::key(dimension, square_x, square_z)) : nullptr;
    std::unique_lock<std::mutex> hold = generator_mutex != nullptr ? std::unique_lock<std::mutex>(*generator_mutex) : std::unique_lock<std::mutex>();
    cairn::Skyline open_from;
    cairn::Roofs roofs;
    if (changed.empty() && (column == nullptr || (column->edited == 0 && column->generator == cairn::GENERATOR_VERSION))) generator.skyline(square_x, square_z, open_from, &roofs);
    else cairn::look_for_sky(e.bottom, (e.top - e.bottom) / CUBE, [&](int number, uint16_t *blocks) {
        if (column == nullptr || !cairn::read_cube(column->bytes, number, blocks)) {
            std::fill_n(blocks, cairn::CUBE_CELLS, uint16_t(cairn::AIR));
            generator.build({ square_x * CUBE, e.bottom + number * CUBE, square_z * CUBE, CUBE, CUBE, CUBE, blocks });
        }
        for (const cairn::BlockChange &c : changed) if (c.y / CUBE == number) blocks[c.y % CUBE + CUBE * (c.x + CUBE * c.z)] = c.block;
    }, open_from, &roofs);
    std::lock_guard<std::mutex> lock(sky_mutex);
    skylines->put(square_x, square_z, open_from, &roofs);
}

bool CairnWorld::is_cube_edited(Vector3i origin) const {
    using cairn::CUBE;
    const cairn::Extent e = cairn::extent_of(cairn::Dimension(dimension));
    if (save.is_null() || origin.y < e.bottom || origin.y >= e.top) return false;
    return save->is_edited(CairnSave::key(dimension, cairn::floor_div(origin.x, CUBE), cairn::floor_div(origin.z, CUBE)), 1u << ((origin.y - e.bottom) / CUBE));
}

// Terrain asks for one cube of a column at a time.
bool CairnWorld::read_saved(Vector3i origin, Vector3i size, uint16_t *blocks) const {
    using cairn::CUBE;
    if (save.is_null()) return false;
    const cairn::Extent e = cairn::extent_of(cairn::Dimension(dimension));
    if (origin.y >= e.top || origin.y + size.y <= e.bottom) return false; // Nothing but air.
    ERR_FAIL_COND_V(size != Vector3i(CUBE, CUBE, CUBE) || zylann::math::floordiv(origin, CUBE) * CUBE != origin, false);
    const int64_t id = CairnSave::key(dimension, cairn::floor_div(origin.x, CUBE), cairn::floor_div(origin.z, CUBE));
    if (const CairnSave::Found column = save->find(id)) {
        if (cairn::read_cube(column->bytes, (origin.y - e.bottom) / CUBE, blocks)) return true;
        save->discard(id);
        std::fill_n(blocks, cairn::CUBE_CELLS, uint16_t(cairn::AIR));
    }
    save->see(id);
    return false;
}

// Runs on the terrain worker.
CairnWorld::Result CairnWorld::generate_block(VoxelQueryData input) {
    auto &buffer = input.voxel_buffer;
    const Vector3i origin = input.origin_in_voxels, size = buffer.get_size();
    std::vector<uint16_t> blocks(size_t(size.x) * size.y * size.z, cairn::AIR);
    // What the player changed comes first, although it counts last: once it has reached
    // the file it is found there and no longer here.
    std::vector<cairn::BlockChange> changed;
    {
        std::lock_guard<std::mutex> lock(changes->mutex);
        changes->for_box(origin.x, origin.y, origin.z, size.x, size.y, size.z, [&](int x, int y, int z, uint16_t block) { changed.push_back({ x - origin.x, y - origin.y, z - origin.z, block }); });
    }
    const bool known_land = read_saved(origin, size, blocks.data());
    if (!known_land) {
        std::lock_guard<std::mutex> lock(worker_mutex);
        worker_world->build({ origin.x, origin.y, origin.z, size.x, size.y, size.z, blocks.data() });
    }
    if (skylines != nullptr) {
        const int square_x = cairn::floor_div(origin.x, cairn::CUBE), square_z = cairn::floor_div(origin.z, cairn::CUBE);
        bool known;
        {
            std::lock_guard<std::mutex> lock(sky_mutex);
            known = skylines->has(square_x, square_z);
        }
        if (!known) look_up(square_x, square_z, *worker_world, &worker_mutex);
    }
    if (wakes_everything && (!changed.empty() || is_cube_edited(origin))) {
        std::lock_guard<std::mutex> lock(arrivals_mutex);
        arrivals.push_back({ origin, cairn::now_usec() });
    }
    for (const cairn::BlockChange &c : changed) blocks[size_t(c.y) + size_t(size.y) * (size_t(c.x) + size_t(size.x) * size_t(c.z))] = c.block;
    // Bushes without berries, fields and crops that still grow, and cages that monsters come out of.
    if (std::any_of(blocks.begin(), blocks.end(), needs_care)) {
        std::lock_guard<std::mutex> lock(arrivals_mutex);
        thickets.push_back({ origin, cairn::now_usec() });
    }
    if (std::all_of(blocks.begin(), blocks.end(), [&](uint16_t b) { return b == blocks[0]; })) buffer.clear_channel(BLOCK_CHANNEL, blocks[0]);
    else buffer.set_channel_from_bytes(BLOCK_CHANNEL, zylann::Span<const uint16_t>(blocks.data(), blocks.size()).reinterpret_cast_to<const uint8_t>());
    return Result();
}
