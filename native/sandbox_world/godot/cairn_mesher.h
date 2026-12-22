#pragma once
#include "modules/voxel/meshers/blocky/voxel_mesher_blocky.h"
#include "scene/resources/material.h"

// Builds the faces of one render region from the block list in core/blocks.h, in
// bounded uploads. The stock mesher is still its base, because the engine looks up
// there which blocks can be stood on and aimed at.
class CairnMesher : public zylann::voxel::VoxelMesherBlocky {
    GDCLASS(CairnMesher, zylann::voxel::VoxelMesherBlocky);

public:
    // Collision masks: what stops the player, and what the crosshair meets.
    enum Touch { TOUCH_WALK = 1, TOUCH_AIM = 2 };

    // For solid blocks, for pictures with gaps and for water, in this order. Also
    // prepares the shapes that stop the player and the crosshair.
    void set_materials(const TypedArray<Material> &value);
    TypedArray<Material> get_materials() const;

    void build(Output &output, const Input &input) override;
    Ref<Material> get_material_by_index(unsigned int index) const override;
    unsigned int get_material_index_count() const override;

protected:
    static void _bind_methods();

private:
    static Ref<zylann::voxel::VoxelBlockyLibraryBase> touch_shapes();

    Ref<Material> materials[3];
};
VARIANT_ENUM_CAST(CairnMesher::Touch);
