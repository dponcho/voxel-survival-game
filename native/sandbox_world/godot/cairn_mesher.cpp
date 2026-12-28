#include "cairn_mesher.h"
#include "cairn_world.h"
#include "engine_hooks.h"
#include "region_blocks.h"
#include "../core/items.h"
#include "../core/light.h"
#include "core/object/class_db.h"
#include "modules/voxel/meshers/blocky/voxel_blocky_library.h"
#include "modules/voxel/meshers/blocky/voxel_blocky_model_empty.h"

using cairn::FaceCorner;
using cairn::Shape;
using zylann::voxel::VoxelBuffer;

void CairnMesher::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_materials", "materials"), &CairnMesher::set_materials);
    ClassDB::bind_method(D_METHOD("get_materials"), &CairnMesher::get_materials);
    ClassDB::bind_static_method("CairnMesher", D_METHOD("make_block", "block", "light", "cell"), &CairnMesher::make_block, DEFVAL(Vector3i()));
    ClassDB::bind_static_method("CairnMesher", D_METHOD("make_item", "item", "picture"), &CairnMesher::make_item);
    ClassDB::bind_static_method("CairnMesher", D_METHOD("make_flat", "number", "picture", "tint"), &CairnMesher::make_flat, DEFVAL(0));
    ClassDB::bind_static_method("CairnMesher", D_METHOD("get_item_picture", "item"), &CairnMesher::get_item_picture);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "materials"), "set_materials", "get_materials");
}

// The engine's mesher asks for one, but nobody looks anything up in it.
Ref<zylann::voxel::VoxelBlockyLibraryBase> CairnMesher::empty_library() {
    Ref<zylann::voxel::VoxelBlockyLibrary> library;
    library.instantiate();
    library->set_bake_tangents(false);
    Ref<zylann::voxel::VoxelBlockyModelEmpty> nothing;
    nothing.instantiate();
    library->add_model(nothing);
    library->bake();
    return library;
}

void CairnMesher::set_materials(const TypedArray<Material> &value) {
    if (get_library().is_null()) set_library(empty_library());
    for (int i = 0; i < cairn::MATERIALS; ++i) materials[i] = i < value.size() ? Ref<Material>(value[i]) : Ref<Material>();
}
TypedArray<Material> CairnMesher::get_materials() const {
    TypedArray<Material> result;
    for (const Ref<Material> &m : materials) result.push_back(m);
    return result;
}
Ref<Material> CairnMesher::get_material_by_index(unsigned int index) const { return index < cairn::MATERIALS ? materials[index] : Ref<Material>(); }
unsigned int CairnMesher::get_material_index_count() const { return cairn::MATERIALS; }

namespace {
// Collects the faces of one material into arrays of at most 1,024 triangles.
class Upload {
public:
    void add(const FaceCorner (&corners)[4]) {
        if (faces == 0) start();
        const int first = faces * 4;
        for (int i = 0; i < 4; ++i) {
            const FaceCorner &c = corners[i];
            position[first + i] = Vector3(c.x, c.y, c.z);
            uv[first + i] = Vector2(cairn::pack_light(c), c.v);
            colour[first + i] = Color(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.shade / 255.0f);
        }
        ++faces;
    }
    bool is_full() const { return faces == cairn::FACES_PER_UPLOAD; }
    bool is_empty() const { return faces == 0; }
    Array take() {
        const int vertices = faces * 4;
        positions.resize(vertices);
        uvs.resize(vertices);
        colours.resize(vertices);
        PackedInt32Array indices;
        indices.resize(faces * 6);
        int32_t *out = indices.ptrw();
        for (int face = 0; face < faces; ++face)
            for (const int corner : { 0, 1, 2, 0, 2, 3 }) *out++ = face * 4 + corner;
        Array arrays;
        arrays.resize(Mesh::ARRAY_MAX);
        arrays[Mesh::ARRAY_VERTEX] = positions;
        arrays[Mesh::ARRAY_TEX_UV] = uvs;
        arrays[Mesh::ARRAY_COLOR] = colours;
        arrays[Mesh::ARRAY_INDEX] = indices;
        faces = 0;
        return arrays;
    }

private:
    void start() {
        constexpr int vertices = cairn::FACES_PER_UPLOAD * 4;
        positions = PackedVector3Array();
        uvs = PackedVector2Array();
        colours = PackedColorArray();
        positions.resize(vertices);
        uvs.resize(vertices);
        colours.resize(vertices);
        position = positions.ptrw();
        uv = uvs.ptrw();
        colour = colours.ptrw();
    }
    PackedVector3Array positions;
    PackedVector2Array uvs;
    PackedColorArray colours;
    Vector3 *position = nullptr;
    Vector2 *uv = nullptr;
    Color *colour = nullptr;
    int faces = 0;
};
} // namespace

// What a region is made from: the blocks around it, up to 16 away, as far as light gets.
constexpr int MARGIN = (cairn::Light::SIDE - cairn::REGION) / 2;
CairnMesher::CairnMesher() { set_padding(MARGIN, MARGIN); }

namespace {
Ref<ArrayMesh> to_mesh(Upload &upload) {
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    if (!upload.is_empty()) mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, upload.take());
    return mesh;
}
} // namespace

Ref<ArrayMesh> CairnMesher::make_mesh(int block, Vector2i light, Vector3i cell, const cairn::Surroundings &around, Vector3 offset, int beside, float size) {
    const Vector3i origin = zylann::math::floordiv(cell, cairn::REGION) * cairn::REGION, at = cell - origin;
    std::vector<uint16_t> blocks(cairn::REGION_CELLS, cairn::AIR);
    blocks[size_t(cairn::detail::step_to(at.x + 1, at.y + 1, at.z + 1))] = uint16_t(block);
    if (beside != cairn::AIR) blocks[size_t(cairn::detail::step_to(at.x, at.y + 1, at.z + 1))] = uint16_t(beside);
    const std::vector<uint8_t> glow(cairn::REGION_CELLS, uint8_t(CLAMP(light.x, 0, 15) << 4 | CLAMP(light.y, 0, 15)));
    cairn::Surroundings place = around;
    place.height = origin.y;
    Upload upload;
    cairn::mesh_region(blocks.data(), glow.data(), place, cairn::hash_cell(1, origin.x, origin.z), [&](cairn::Material, const FaceCorner (&corners)[4]) {
        FaceCorner moved[4];
        for (int i = 0; i < 4; ++i) {
            moved[i] = corners[i];
            moved[i].x = size * float(moved[i].x + offset.x - at.x);
            moved[i].y = size * float(moved[i].y + offset.y - at.y);
            moved[i].z = size * float(moved[i].z + offset.z - at.z);
        }
        upload.add(moved);
    });
    return to_mesh(upload);
}
Ref<ArrayMesh> CairnMesher::make_block(int block, Vector2i light, Vector3i cell) {
    ERR_FAIL_INDEX_V(block, int(cairn::BLOCK_COUNT), Ref<ArrayMesh>());
    return make_mesh(block, light, cell, cairn::Surroundings(), Vector3());
}

Ref<ArrayMesh> CairnMesher::make_block_among(const uint16_t (&around)[27], Vector3i cell) {
    using cairn::detail::step_to;
    const Vector3i origin = zylann::math::floordiv(cell, cairn::REGION) * cairn::REGION, at = cell - origin;
    std::vector<uint16_t> blocks(cairn::REGION_CELLS, cairn::AIR);
    for (int n = 0; n < 27; ++n) blocks[size_t(step_to(at.x + n / 9, at.y + n % 3, at.z + n / 3 % 3))] = around[n];
    cairn::Surroundings place;
    place.height = origin.y;
    Upload upload;
    cairn::mesh_region(blocks.data(), nullptr, place, cairn::hash_cell(1, origin.x, origin.z), [&](cairn::Material, const FaceCorner (&corners)[4]) {
        FaceCorner moved[4];
        for (int i = 0; i < 4; ++i) { moved[i] = corners[i]; moved[i].x -= float(at.x); moved[i].y -= float(at.y); moved[i].z -= float(at.z); }
        upload.add(moved);
    }, step_to(at.x + 1, at.y + 1, at.z + 1));
    return to_mesh(upload);
}

int CairnMesher::get_item_picture(int item) {
    if (cairn::is_thing(uint16_t(item))) return cairn::tiles().count + item - cairn::FIRST_THING;
    ERR_FAIL_INDEX_V(item, int(cairn::BLOCK_COUNT), -1);
    switch (cairn::shape_of(uint16_t(item))) {
        case Shape::CUBE: case Shape::CACTUS: case Shape::LATTICE: case Shape::SLAB: case Shape::STAIRS: case Shape::FENCE: case Shape::WALL: case Shape::FENCE_GATE: case Shape::TRAPDOOR: case Shape::BRANCH: case Shape::POD: case Shape::CHEST: case Shape::POWDER: case Shape::BED: case Shape::FRAME: case Shape::ROD: return -1;
        case Shape::COVER: if (cairn::BLOCKS[item].side[0] != 0) return -1; break;
        default: break;
    }
    return cairn::tiles().top[item];
}
// As on a plain. The icons on the screen have the same colours (see tools/art/draw_icons.py).
static constexpr uint8_t TINTS[4][3] = { { 255, 255, 255 }, { 143, 187, 88 }, { 88, 156, 56 }, { 63, 116, 212 } };
Ref<ArrayMesh> CairnMesher::make_item(int item, const Ref<Image> &picture) {
    const bool is_block = !cairn::is_thing(uint16_t(item));
    const int number = get_item_picture(item);
    if (number < 0) {
        cairn::Surroundings plain;
        for (int kind = 0; kind < 3; ++kind) for (auto &colour : plain.colours[kind]) for (int part = 0; part < 3; ++part) colour[part] = TINTS[kind + 1][part];
        // Both halves of a bed, which is then as wide as a block is.
        if (cairn::is_bed(uint16_t(item))) return make_mesh(item, Vector2i(), Vector3i(1, 0, 0), plain, Vector3(0, -0.4, -0.5), cairn::other_bed_half(uint16_t(item)), 0.6f);
        // Two pieces of a fence or a wall, with what joins them.
        if (const Shape shape = cairn::shape_of(uint16_t(item)); shape == Shape::FENCE || shape == Shape::WALL) return make_mesh(item, Vector2i(), Vector3i(1, 0, 0), plain, Vector3(0, -0.5, -0.5), item, 0.7f);
        return make_mesh(item, Vector2i(), Vector3i(), plain, Vector3(-0.5, -0.5, -0.5));
    }
    return make_flat(number, picture, is_block ? int(cairn::BLOCKS[item].tint) : 0);
}
// A picture that is one pixel thick, with its number among all of them.
Ref<ArrayMesh> CairnMesher::make_flat(int number, const Ref<Image> &picture, int kind) {
    constexpr int SIZE = 16;
    ERR_FAIL_COND_V(picture.is_null() || picture->get_width() != SIZE || picture->get_height() != SIZE, Ref<ArrayMesh>());
    const auto is_there = [&](int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE && picture->get_pixel(x, y).a > 0.5f; };
    const uint8_t *tint = TINTS[CLAMP(kind, 0, 3)];
    Upload upload;
    // A face with its corners clockwise from the top left. X and Y are pixels of the picture.
    const auto add = [&](const float (&at)[4][3], const float (&uv)[4][2], uint8_t shade) {
        if (upload.is_full()) return;
        FaceCorner corners[4]{};
        for (int i = 0; i < 4; ++i) {
            FaceCorner &c = corners[i];
            c.x = at[i][0] / SIZE - 0.5f;
            c.y = 0.5f - at[i][1] / SIZE;
            c.z = at[i][2] / SIZE;
            c.u = uv[i][0] / SIZE;
            c.v = uv[i][1] / SIZE + float(number * 64);
            c.r = tint[0];
            c.g = tint[1];
            c.b = tint[2];
            c.shade = shade;
        }
        upload.add(corners);
    };
    constexpr float S = SIZE, FRONT = 0.5f, BACK = -0.5f;
    add({ { 0, 0, FRONT }, { S, 0, FRONT }, { S, S, FRONT }, { 0, S, FRONT } }, { { 0, 0 }, { S, 0 }, { S, S }, { 0, S } }, 240);
    add({ { S, 0, BACK }, { 0, 0, BACK }, { 0, S, BACK }, { S, S, BACK } }, { { S, 0 }, { 0, 0 }, { 0, S }, { S, S } }, 240);
    // The edges, a row of pixels at a time. They have the colours of the pixels they belong to.
    for (int line = 0; line < SIZE; ++line) for (const int way : { -1, 1 }) for (int from = 0, to; from < SIZE; from = to + 1) {
        for (to = from; to < SIZE && is_there(to, line) && !is_there(to, line + way); ++to) {}
        if (to == from) continue;
        const float a = float(from), b = float(to), y = float(line) + (way > 0 ? 1.0f : 0.0f), v = float(line) + 0.5f;
        if (way < 0) add({ { a, y, BACK }, { b, y, BACK }, { b, y, FRONT }, { a, y, FRONT } }, { { a, v }, { b, v }, { b, v }, { a, v } }, 255);
        else add({ { a, y, FRONT }, { b, y, FRONT }, { b, y, BACK }, { a, y, BACK } }, { { a, v }, { b, v }, { b, v }, { a, v } }, 150);
    }
    for (int line = 0; line < SIZE; ++line) for (const int way : { -1, 1 }) for (int from = 0, to; from < SIZE; from = to + 1) {
        for (to = from; to < SIZE && is_there(line, to) && !is_there(line + way, to); ++to) {}
        if (to == from) continue;
        const float a = float(from), b = float(to), x = float(line) + (way > 0 ? 1.0f : 0.0f), u = float(line) + 0.5f;
        if (way < 0) add({ { x, a, BACK }, { x, a, FRONT }, { x, b, FRONT }, { x, b, BACK } }, { { u, a }, { u, a }, { u, b }, { u, b } }, 190);
        else add({ { x, a, FRONT }, { x, a, BACK }, { x, b, BACK }, { x, b, FRONT } }, { { u, a }, { u, a }, { u, b }, { u, b } }, 190);
    }
    return to_mesh(upload);
}

namespace {
// Never zero.
uint64_t sum_up(const std::vector<uint16_t> &blocks, const std::vector<uint8_t> &light) {
    uint64_t hash = 0x9E3779B97F4A7C15u;
    const auto add = [&hash](const void *data, size_t size) {
        const uint8_t *bytes = static_cast<const uint8_t *>(data);
        for (size_t at = 0; at + 8 <= size; at += 8) {
            uint64_t word;
            std::memcpy(&word, bytes + at, 8);
            hash = (hash ^ word) * 0xFF51AFD7ED558CCDu;
            hash ^= hash >> 32;
        }
    };
    static_assert(cairn::REGION_CELLS % 8 == 0);
    add(blocks.data(), blocks.size() * sizeof(uint16_t));
    add(light.data(), light.size());
    return hash | 1;
}
} // namespace

// Runs on the terrain worker.
void CairnMesher::build(Output &output, const Input &input) {
    using cairn::Light;
    using cairn::REGION_SIDE;
    const Vector3i origin = input.origin_in_voxels;
    const CairnWorld *world = Object::cast_to<CairnWorld>(input.generator);
    ERR_FAIL_NULL(world);
    ERR_FAIL_COND(input.voxels.get_size() != zylann::Vector3iUtil::create(Light::SIDE));
    output.cairn_content = 1; // Nothing to see.
    struct Desk { std::vector<uint16_t> blocks; std::vector<uint8_t> glow; Light light; std::vector<int> open_from; };
    static thread_local Desk desk;
    const uint16_t *around = cairn::blocks_of(input.voxels);
    if (around == nullptr || !cairn::copy_region(around, MARGIN, origin.y, world->get_world_bounds(), desk.blocks)) return;

    desk.open_from.resize(Light::SIDE * Light::SIDE);
    world->find_open_sky(origin - Vector3i(MARGIN, MARGIN, MARGIN), desk.open_from.data());
    desk.light.work_out(around, desk.open_from.data());
    desk.glow.resize(cairn::REGION_CELLS);
    for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x) for (int y = 0; y < REGION_SIDE; ++y)
        desk.glow[size_t(cairn::detail::step_to(x, y, z))] = desk.light.both(x + MARGIN - 1, y + MARGIN - 1, z + MARGIN - 1);
    output.cairn_content = sum_up(desk.blocks, desk.glow);
    if (output.cairn_content == input.cairn_shown) return;

    cairn::Surroundings place;
    world->describe_region(origin, place);
    Upload uploads[cairn::MATERIALS];
    int faces = 0;
    cairn::mesh_region(desk.blocks.data(), desk.glow.data(), place, cairn::hash_cell(1, origin.x, origin.z), [&](cairn::Material material, const FaceCorner (&corners)[4]) {
        Upload &upload = uploads[material];
        upload.add(corners);
        ++faces;
        if (upload.is_full()) output.surfaces.push_back({ upload.take(), uint16_t(material) });
    });
    for (int i = 0; i < cairn::MATERIALS; ++i)
        if (!uploads[i].is_empty()) output.surfaces.push_back({ uploads[i].take(), uint16_t(i) });
    if (faces > cairn::MAX_FACES) ++cairn::faults; // Edits cannot cause this. It is drawn anyway: a gap would be worse.
}
