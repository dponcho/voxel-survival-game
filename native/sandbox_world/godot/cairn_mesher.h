#pragma once
#include "../core/block_mesh.h"
#include "modules/voxel/meshers/blocky/voxel_mesher_blocky.h"
#include "scene/resources/material.h"

// Builds the faces of one render region from the block list in core/blocks.h, in
// bounded uploads. The stock mesher is still its base, but only the way from the terrain's
// blocks to a mesh is taken from there. What stops the player or the crosshair is worked out
// in cairn_touch.cpp.
class CairnMesher : public zylann::voxel::VoxelMesherBlocky {
    GDCLASS(CairnMesher, zylann::voxel::VoxelMesherBlocky);

public:
    CairnMesher();
    // For solid blocks, pictures with gaps, water, lava and portals, in this order.
    void set_materials(const TypedArray<Material> &value);
    TypedArray<Material> get_materials() const;
    // One block by itself in even light, for example while it falls. Its lowest corner is at
    // zero. "cell" is where it stands: some plants stand a little off the middle.
    static Ref<ArrayMesh> make_block(int block, Vector2i light, Vector3i cell);
    // The same for one with others around it that change its shape: 3 x 3 x 3 blocks, Y running fastest, then Z, then X.
    static Ref<ArrayMesh> make_block_among(const uint16_t (&around)[27], Vector3i cell);
    // Something to carry, one block wide around its middle, for "thing.gdshader". Many blocks
    // look like themselves. Everything else is cut out of its picture, as thick as a pixel.
    static Ref<ArrayMesh> make_item(int item, const Ref<Image> &picture);
    // The same for a picture that belongs to no item. "tint" is a number of cairn::Tint.
    static Ref<ArrayMesh> make_flat(int number, const Ref<Image> &picture, int tint);
    // The number of the picture an item is cut out of, or -1 if it looks like a block.
    static int get_item_picture(int item);

    void build(Output &output, const Input &input) override;
    Ref<Material> get_material_by_index(unsigned int index) const override;
    unsigned int get_material_index_count() const override;

protected:
    static void _bind_methods();

private:
    static Ref<zylann::voxel::VoxelBlockyLibraryBase> empty_library();
    static Ref<ArrayMesh> make_mesh(int block, Vector2i light, Vector3i cell, const cairn::Surroundings &place, Vector3 offset, int beside = 0, float size = 1);

    Ref<Material> materials[cairn::MATERIALS];
};
