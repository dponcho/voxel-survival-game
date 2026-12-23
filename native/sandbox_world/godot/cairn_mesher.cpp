#include "cairn_mesher.h"
#include "cairn_world.h"
#include "engine_hooks.h"
#include "region_blocks.h"
#include "core/object/class_db.h"
#include "modules/voxel/meshers/blocky/voxel_blocky_library.h"
#include "modules/voxel/meshers/blocky/voxel_blocky_model_cube.h"
#include "modules/voxel/meshers/blocky/voxel_blocky_model_empty.h"

using cairn::FaceCorner;
using cairn::Shape;
using zylann::voxel::VoxelBuffer;

void CairnMesher::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_materials", "materials"), &CairnMesher::set_materials);
    ClassDB::bind_method(D_METHOD("get_materials"), &CairnMesher::get_materials);
    ClassDB::bind_static_method("CairnMesher", D_METHOD("make_block", "block"), &CairnMesher::make_block);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "materials"), "set_materials", "get_materials");
    BIND_ENUM_CONSTANT(TOUCH_WALK);
    BIND_ENUM_CONSTANT(TOUCH_AIM);
}

Ref<zylann::voxel::VoxelBlockyLibraryBase> CairnMesher::touch_shapes() {
    Ref<zylann::voxel::VoxelBlockyLibrary> library;
    library.instantiate();
    library->set_bake_tangents(false);
    for (int b = 0; b < cairn::BLOCK_COUNT; ++b) {
        const Shape shape = cairn::shape_of(uint16_t(b));
        if (shape == Shape::NONE || shape == Shape::LIQUID || shape == Shape::WATER_PLANT) {
            Ref<zylann::voxel::VoxelBlockyModelEmpty> nothing;
            nothing.instantiate();
            library->add_model(nothing);
            continue;
        }
        AABB box(Vector3(), Vector3(1, 1, 1));
        const auto narrow = [&](real_t gap) { box = AABB(Vector3(gap, 0, gap), Vector3(1 - 2 * gap, 1, 1 - 2 * gap)); };
        constexpr real_t THIN = 0.0625;
        switch (shape) {
            case Shape::PLANT: case Shape::TALL_PLANT: narrow(0.15); box.size.y = 0.8; break;
            case Shape::HANGING: narrow(0.15); box.position.y = 0.2; box.size.y = 0.8; break;
            case Shape::PAD: narrow(0.05); box.size.y = 0.95; break;
            case Shape::COVER:
                box.size.y = b == cairn::SNOW_COVER || b == cairn::LILY_PAD ? 2 * THIN : THIN;
                if (cairn::hangs(uint16_t(b))) box.position.y = 1 - THIN;
                break;
            case Shape::SLAB: box.size.y = 0.5; break;
            case Shape::CACTUS: narrow(THIN); break;
            case Shape::STALK: narrow(0.3); break;
            case Shape::SPIKE: narrow(0.25); break;
            case Shape::BRANCH: narrow(0.1875); break;
            case Shape::TORCH: {
                const int side = cairn::clings_to(uint16_t(b));
                narrow(0.375);
                box.size.y = 0.625;
                if (side < 0) break;
                const int axis = side < 2 ? Vector3::AXIS_X : Vector3::AXIS_Z;
                box = AABB(Vector3(0.35, 0.1875, 0.35), Vector3(0.3, 0.625, 0.3));
                box.position[axis] = side & 1 ? 0.7 : 0;
                break;
            }
            case Shape::VINE: case Shape::POD: {
                const int side = cairn::clings_to(uint16_t(b)), axis = side < 2 ? Vector3::AXIS_X : Vector3::AXIS_Z;
                if (shape == Shape::POD) { narrow(5 * THIN); box.position.y = 4 * THIN; box.size.y = 9 * THIN; }
                box.size[axis] = shape == Shape::POD ? 6 * THIN : THIN;
                box.position[axis] = side & 1 ? 1 - box.size[axis] : 0;
                break;
            }
            default: break;
        }
        Ref<zylann::voxel::VoxelBlockyModelCube> model;
        model.instantiate();
        model->set_collision_aabbs(zylann::Span<const AABB>(&box, 1));
        model->set_collision_mask(cairn::is_solid(uint16_t(b)) ? TOUCH_WALK | TOUCH_AIM : TOUCH_AIM);
        library->add_model(model);
    }
    library->bake();
    return library;
}

void CairnMesher::set_materials(const TypedArray<Material> &value) {
    if (get_library().is_null()) set_library(touch_shapes());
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
            uv[first + i] = Vector2(c.u, c.v);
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

Ref<ArrayMesh> CairnMesher::make_block(int block) {
    ERR_FAIL_COND_V(block < 0 || block >= cairn::BLOCK_COUNT || !cairn::is_cube(uint16_t(block)), Ref<ArrayMesh>());
    std::vector<uint16_t> blocks(cairn::REGION_CELLS, cairn::AIR);
    blocks[cairn::detail::step_to(1, 1, 1)] = uint16_t(block);
    Upload upload;
    cairn::mesh_region(blocks.data(), cairn::Surroundings(), 0, [&](cairn::Material, const FaceCorner (&corners)[4]) { upload.add(corners); });
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, upload.take());
    return mesh;
}

// Runs on the terrain worker.
void CairnMesher::build(Output &output, const Input &input) {
    const Vector3i origin = input.origin_in_voxels;
    const CairnWorld *world = Object::cast_to<CairnWorld>(input.generator);
    ERR_FAIL_NULL(world);
    ERR_FAIL_COND(input.voxels.get_size() != zylann::Vector3iUtil::create(cairn::REGION_SIDE));
    std::vector<uint16_t> blocks;
    if (!cairn::copy_region(input.voxels, origin.y, world->get_world_bounds(), blocks)) return;

    cairn::Surroundings place;
    world->describe_region(origin, place);
    Upload uploads[cairn::MATERIALS];
    int faces = 0;
    cairn::mesh_region(blocks.data(), place, cairn::hash_cell(1, origin.x, origin.z), [&](cairn::Material material, const FaceCorner (&corners)[4]) {
        Upload &upload = uploads[material];
        upload.add(corners);
        ++faces;
        if (upload.is_full()) output.surfaces.push_back({ upload.take(), uint16_t(material) });
    });
    for (int i = 0; i < cairn::MATERIALS; ++i)
        if (!uploads[i].is_empty()) output.surfaces.push_back({ uploads[i].take(), uint16_t(i) });
    if (faces > cairn::MAX_FACES) ++cairn::faults; // Edits cannot cause this. It is drawn anyway: a gap would be worse.
}
