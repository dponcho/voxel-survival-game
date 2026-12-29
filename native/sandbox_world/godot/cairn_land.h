#pragma once
#include "cairn_world.h"
#include "region_blocks.h"
#include "core/os/os.h"
#include "modules/voxel/storage/voxel_data.h"
#include "modules/voxel/terrain/fixed_lod/voxel_terrain.h"

// The loaded blocks of a terrain, for the physics. It is made anew for every use, so that
// it may remember where the blocks around a place are kept.
class CairnWorld::Land final : public cairn::Physics::Ground {
public:
    Land(CairnWorld &of, zylann::voxel::VoxelTerrain &its_terrain, bool can_wait = false) :
            world(of), terrain(its_terrain), data(its_terrain.get_storage()), bounds(its_terrain.get_bounds()), waits(can_wait) {}

    uint16_t get(int x, int y, int z) override {
        const Vector3i at(x, y, z);
        // Above and below the world there is nothing, and around it a wall.
        if (!bounds.contains(at)) return y < bounds.position.y || y >= bounds.position.y + bounds.size.y ? cairn::AIR : cairn::BEDROCK;
        const Vector3i cube(x >> 4, y >> 4, z >> 4);
        Entry &e = entries[(cube.x & 3) | (cube.y & 3) << 2 | (cube.z & 3) << 4];
        if (!e.known || e.cube != cube) e = { cube, true, data.try_get_block_voxels(cube) };
        return e.voxels == nullptr ? UNKNOWN : uint16_t(e.voxels->get_voxel(x & 15, y & 15, z & 15, cairn::BLOCK_CHANNEL));
    }
    bool grow_tree(int x, int y, int z) override { return world.grow_tree(*this, Vector3i(x, y, z)); }
    bool rains_at(int x, int y, int z) override {
        return world.raining && y >= world.rain_height(x, z) && world.precipitation_at(Vector3i(x, y, z)) == 1;
    }
    bool set(int x, int y, int z, uint16_t block) override {
        const Vector3i at(x, y, z);
        if (!bounds.padded(-1).contains(at)) return true; // The outermost layers stay as they are.
        EditResult result = world.write(*this, at, block, false);
        while (waits && result == EDIT_BUSY) { OS::get_singleton()->delay_usec(50); result = world.write(*this, at, block, false); }
        return result == EDIT_DONE;
    }
    // Whether a cube and everything around it is loaded.
    bool has(Vector3i cube, int around) const { return data.has_all_blocks_in_area(zylann::Box3i(cube, Vector3i(1, 1, 1)).padded(around), 0); }

    CairnWorld &world;
    zylann::voxel::VoxelTerrain &terrain;
    zylann::voxel::VoxelData &data;
    const zylann::Box3i bounds;

private:
    struct Entry { Vector3i cube; bool known = false; std::shared_ptr<zylann::voxel::VoxelBuffer> voxels; };
    const bool waits;
    Entry entries[64];
};
