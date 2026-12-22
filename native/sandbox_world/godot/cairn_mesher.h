#pragma once
#include "modules/voxel/meshers/blocky/voxel_mesher_blocky.h"

// The stock cube mesher, with each surface split into bounded uploads and no
// faces built on the underside of the world.
class CairnMesher : public zylann::voxel::VoxelMesherBlocky {
    GDCLASS(CairnMesher, zylann::voxel::VoxelMesherBlocky);

public:
    void build(Output &output, const Input &input) override;

protected:
    static void _bind_methods() {}

private:
    void build_surfaces(Output &output, const Input &input);
};
