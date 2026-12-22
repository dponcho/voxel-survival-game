#pragma once
#include "../core/edit_store.h"
#include "../core/world_gen.h"
#include "modules/voxel/generators/voxel_generator.h"
#include <mutex>

namespace zylann::voxel { class VoxelData; }

// The seeded world plus every block the player has changed in it.
class CairnWorld : public zylann::voxel::VoxelGenerator {
    GDCLASS(CairnWorld, zylann::voxel::VoxelGenerator);

public:
    enum EditResult { EDIT_DONE, EDIT_BUSY, EDIT_NOT_LOADED, EDIT_CHANGED, EDIT_TOO_DETAILED, EDIT_FULL, EDIT_OUTSIDE };

    void set_world_seed(int64_t value);
    int64_t get_world_seed() const { return world_seed; }

    // Changes one loaded block, or leaves everything as it was and says why.
    // "before" is what the caller saw there. EDIT_BUSY means try again shortly.
    int try_edit(Object *terrain, Vector3i position, int before, int after);
    int64_t get_edit_count() const;
    // Whether the player has changed anything in or right around a render region.
    bool is_region_edited(Vector3i region, int region_size) const;

    Vector3i find_spawn() const;
    AABB get_world_bounds() const;
    // True when this machine builds exactly the world this version should.
    bool matches_reference() const;

    Result generate_block(VoxelQueryData input) override;
    int get_used_channels_mask() const override;

protected:
    static void _bind_methods();

private:
    uint32_t world_seed = 1;
    cairn::EditStore edits;
    mutable std::mutex edits_mutex;
};
VARIANT_ENUM_CAST(CairnWorld::EditResult);
