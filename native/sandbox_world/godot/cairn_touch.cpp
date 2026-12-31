#include "cairn_land.h"
#include "cairn_mesher.h"
#include "../core/building.h"
#include "../core/rays.h"
#include "../core/survival.h"

// What the player does with their body and their hands: bumping into blocks, aiming at them,
// putting them down and opening them.

using cairn::Box;
using zylann::voxel::VoxelTerrain;

namespace {
constexpr cairn::Margin MARGIN{ 0.001, 0.005 }; // Vector3 has only few digits far from the middle of the world.
Box to_box(const AABB &a) {
    const Vector3 end = a.get_end();
    return { { a.position.x, a.position.y, a.position.z }, { end.x, end.y, end.z } };
}
int face_of(Vector3i out) { return out.y > 0 ? 0 : out.y < 0 ? 1 : out.x > 0 ? 2 : out.x < 0 ? 3 : out.z > 0 ? 4 : 5; }
} // namespace

void CairnWorld::bind_touch() {
    ClassDB::bind_method(D_METHOD("move_boat", "terrain", "keel", "step", "ridden"), &CairnWorld::move_boat);
    ClassDB::bind_method(D_METHOD("move_body", "terrain", "feet", "step", "on_ground"), &CairnWorld::move_body);
    ClassDB::bind_method(D_METHOD("look", "terrain", "from", "way", "solid_only"), &CairnWorld::look, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("outline", "terrain", "position"), &CairnWorld::outline);
    ClassDB::bind_method(D_METHOD("make_shape", "terrain", "position"), &CairnWorld::make_shape);
    ClassDB::bind_method(D_METHOD("form_placed", "terrain", "position", "block", "side", "point", "facing"), &CairnWorld::form_placed);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("takes_in", "there", "slab", "side", "height"), &CairnWorld::takes_in);
    ClassDB::bind_method(D_METHOD("who_is_in_the_way", "terrain", "position", "block", "body"), &CairnWorld::who_is_in_the_way);
    ClassDB::bind_method(D_METHOD("open_by_hand", "terrain", "position", "facing"), &CairnWorld::open_by_hand);
    ClassDB::bind_method(D_METHOD("make_room", "terrain", "feet"), &CairnWorld::make_room);
}

// A hull floats below the waterline. It slides along the shore but cannot
// step up a bank. Check the passenger separately so a low bridge stops them.
Variant CairnWorld::move_boat(Object *object, Vector3 keel, Vector3 step, bool ridden) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Variant());
    Land land(*this, *terrain);
    const auto get = [&land](int x, int y, int z) { return land.get(x, y, z); };
    const double x = keel.x, y = keel.y, z = keel.z;
    const Box hull{ { x - 0.74, y, z - 0.74 }, { x + 0.74, y + 0.56, z + 0.74 } };
    const Box rider{ { x - 0.3, y + 0.24, z - 0.3 }, { x + 0.3, y + 0.24 + cairn::BODY_HIGH, z + 0.3 } };
    if (!cairn::has_room_for(get, hull) || (ridden && !cairn::has_room_for(get, rider))) return Variant();
    double way[3] = { step.x, step.y, step.z };
    cairn::slide(get, hull, way, MARGIN);
    if (ridden) {
        cairn::slide(get, rider, way, MARGIN);
        cairn::slide(get, hull, way, MARGIN);
    }
    return Vector3(real_t(way[0]), real_t(way[1]), real_t(way[2]));
}

Vector3 CairnWorld::move_body(Object *object, Vector3 feet, Vector3 step, bool on_ground) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Vector3());
    Land land(*this, *terrain);
    const auto get = [&land](int x, int y, int z) { return land.get(x, y, z); };
    constexpr double HALF = cairn::BODY_WIDE / 2;
    const Box body{ { feet.x - HALF, feet.y, feet.z - HALF }, { feet.x + HALF, feet.y + cairn::BODY_HIGH, feet.z + HALF } };
    double way[3] = { step.x, step.y, step.z };
    cairn::slide_and_step(get, body, way, on_ground, MARGIN);
    return Vector3(real_t(way[0]), real_t(way[1]), real_t(way[2]));
}
Array CairnWorld::look(Object *object, Vector3 from, Vector3 way, bool solid_only) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Array());
    Land land(*this, *terrain);
    const auto get = [&land](int x, int y, int z) { return land.get(x, y, z); };
    const double origin[3] = { from.x, from.y, from.z }, line[3] = { way.x, way.y, way.z };
    const cairn::Meeting met = solid_only ? cairn::first_solid(get, origin, line) : cairn::aimed_at(get, origin, line);
    const Vector3i cell(met.cell[0], met.cell[1], met.cell[2]);
    if (!met.happens() || met.block >= cairn::BLOCK_COUNT || !land.bounds.contains(cell)) return Array();
    Vector3i side;
    side[met.side / 2] = met.side & 1 ? -1 : 1;
    Array found;
    for (const Variant &part : { Variant(cell), Variant(side), Variant(from + way * real_t(met.share)), Variant(met.share), Variant(met.block) }) found.push_back(part);
    return found;
}
PackedVector3Array CairnWorld::outline(Object *object, Vector3i at) {
    PackedVector3Array corners;
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, corners);
    Land land(*this, *terrain);
    const uint16_t block = land.get(at.x, at.y, at.z);
    if (block >= cairn::BLOCK_COUNT) return corners;
    cairn::Boxes boxes;
    cairn::boxes_of([&land](int x, int y, int z) { return land.get(x, y, z); }, at.x, at.y, at.z, block, false, boxes);
    cairn::edges_of(boxes, [&](const double (&from)[3], const double (&to)[3]) {
        corners.push_back(Vector3(real_t(from[0]), real_t(from[1]), real_t(from[2])));
        corners.push_back(Vector3(real_t(to[0]), real_t(to[1]), real_t(to[2])));
    });
    return corners;
}
Ref<ArrayMesh> CairnWorld::make_shape(Object *object, Vector3i at) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Ref<ArrayMesh>());
    Land land(*this, *terrain);
    uint16_t around[27];
    for (int n = 0; n < 27; ++n) {
        const uint16_t block = land.get(at.x + n / 9 - 1, at.y + n % 3 - 1, at.z + n / 3 % 3 - 1);
        around[n] = block < cairn::BLOCK_COUNT ? block : uint16_t(cairn::AIR);
    }
    return CairnMesher::make_block_among(around, at);
}
int CairnWorld::form_placed(Object *object, Vector3i at, int block, Vector3i side, Vector3 point, int facing) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND_V(terrain == nullptr || block < 0 || block >= cairn::BLOCK_COUNT, block);
    Land land(*this, *terrain);
    const double in[3] = { point.x - at.x, point.y - at.y, point.z - at.z };
    return cairn::form_placed([&land](int x, int y, int z) { return land.get(x, y, z); }, at.x, at.y, at.z, uint16_t(block), face_of(side), in, facing & 3);
}
bool CairnWorld::takes_in(int there, int slab, Vector3i side, double height) { return cairn::takes_in(uint16_t(there), uint16_t(slab), face_of(side), height); }
int CairnWorld::who_is_in_the_way(Object *object, Vector3i at, int block, AABB body) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_COND_V(terrain == nullptr || block < 0 || block >= cairn::BLOCK_COUNT, 0);
    if (!cairn::is_solid(uint16_t(block))) return 0;
    Land land(*this, *terrain);
    cairn::Boxes boxes;
    cairn::boxes_of([&land](int x, int y, int z) { return land.get(x, y, z); }, at.x, at.y, at.z, uint16_t(block), true, boxes);
    int found = 0;
    for (int n = 0; n < boxes.count; ++n) {
        Box &box = boxes.list[n];
        for (int a = 0; a < 3; ++a) { box.from[a] += at[a]; box.to[a] += at[a]; }
        if (cairn::overlap(box, to_box(body))) return 1;
        for (const cairn::Creature &c : creatures.all) if (c.dying == 0 && cairn::overlap(box, c.box())) found = 2;
    }
    return found;
}
Variant CairnWorld::make_room(Object *object, Vector3 place) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, Variant());
    Land land(*this, *terrain);
    double feet[3] = { place.x, place.y, place.z };
    // A little wider than the body is, so that nobody gets stuck.
    if (!cairn::make_room([&land](int x, int y, int z) { return land.get(x, y, z); }, feet, cairn::BODY_WIDE + 2 * MARGIN.gap, cairn::BODY_HIGH + MARGIN.gap)) return Variant();
    return Vector3(real_t(feet[0]), real_t(feet[1] + MARGIN.gap), real_t(feet[2]));
}
bool CairnWorld::open_by_hand(Object *object, Vector3i at, int facing) {
    VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, false);
    Land land(*this, *terrain, true);
    const uint16_t before = land.get(at.x, at.y, at.z);
    if (before >= cairn::BLOCK_COUNT || !cairn::opens_by_hand(before)) return false;
    const uint16_t after = cairn::turned_by(before, facing & 3);
    // Both halves of a door at once.
    const int other_y = at.y + (cairn::is_door(before) ? (cairn::is_upper_door(before) ? -1 : 1) : 0);
    const bool has_other = other_y != at.y && land.get(at.x, other_y, at.z) == cairn::other_door_half(before);
    if (!land.set(at.x, at.y, at.z, after)) return false;
    if (has_other) land.set(at.x, other_y, at.z, cairn::other_door_half(after));
    physics->notice(land, at.x, at.y, at.z);
    if (has_other) physics->notice(land, at.x, other_y, at.z);
    return true;
}
