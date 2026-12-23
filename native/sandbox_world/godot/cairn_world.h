#pragma once
#include "../core/changes.h"
#include "../core/world.h"
#include "cairn_save.h"
#include "modules/voxel/generators/voxel_generator.h"
#include <atomic>
#include <memory>
#include <mutex>

// One of the three seeded worlds, plus every block the player has changed in it. With a
// save it comes from that file as far as the file has it, and changes go back there.
class CairnWorld : public zylann::voxel::VoxelGenerator {
    GDCLASS(CairnWorld, zylann::voxel::VoxelGenerator);

public:
    enum Dimension { OVERWORLD = cairn::OVERWORLD, NETHER = cairn::NETHER, THE_END = cairn::THE_END };
    enum EditResult { EDIT_DONE, EDIT_BUSY, EDIT_NOT_LOADED, EDIT_CHANGED, EDIT_TOO_DETAILED, EDIT_FULL, EDIT_OUTSIDE };

    CairnWorld() { rebuild(); }
    void set_world_seed(int64_t value);
    int64_t get_world_seed() const { return world_seed; }
    void set_dimension(Dimension value);
    Dimension get_dimension() const { return dimension; }
    void set_save(const Ref<CairnSave> &value);
    Ref<CairnSave> get_save() const { return save; }

    // The blocks and biomes the game knows, in the order of their numbers.
    static Array list_blocks();
    static PackedStringArray list_tiles();
    static Array list_biomes();

    // Changes one loaded block, or leaves everything as it was and says why.
    // "before" is what the caller saw there. EDIT_BUSY means try again shortly.
    int try_edit(Object *terrain, Vector3i position, int before, int after);
    // How many changed blocks are not in a file yet.
    int64_t count_changes() const;
    // Whether the player has changed anything in or right around a render region.
    bool is_region_edited(Vector3i region, int region_size) const;
    // Whether a render region lies so deep that nobody can see into it from above.
    bool is_region_buried(Vector3i region) const;

    // The first free block above the ground, at the start of this world, near a
    // place, and in the nearest patch of a biome. Null if there is none.
    Variant find_spawn() const;
    Variant find_landing(Vector3i near_position) const;
    Variant find_biome(int biome, Vector3i near_position) const;
    int get_biome(Vector3i position) const;
    // How much natural land lies above a place. Zero under the open sky.
    int get_depth(Vector3i position) const;
    AABB get_world_bounds() const;
    // True when this machine builds exactly the worlds this version should.
    static bool matches_reference();

    // Tells the mesher about the columns of a render region. Runs on the terrain worker.
    void describe_region(Vector3i origin, cairn::Surroundings &place) const;
    Result generate_block(VoxelQueryData input) override;
    int get_used_channels_mask() const override;

protected:
    static void _bind_methods();

private:
    void rebuild();
    // Reads a cube of blocks from the file. False if the generator has to build it.
    bool read_saved(Vector3i origin, Vector3i size, uint16_t *blocks) const;

    uint32_t world_seed = 1;
    Dimension dimension = OVERWORLD;
    // The terrain worker and the main thread each work with their own copy of the
    // generator, so that neither ever waits for the other.
    std::unique_ptr<cairn::World> worker_world, main_world;
    mutable std::mutex worker_mutex;

    // The lowest ground in each column of render regions the worker has looked at.
    static constexpr int DEPTHS_ACROSS = 64;
    struct Depth { std::atomic<uint64_t> value{ 0 }; };
    std::unique_ptr<Depth[]> depths;

    Ref<CairnSave> save;
    std::shared_ptr<cairn::Changes> changes = std::make_shared<cairn::Changes>();
};
VARIANT_ENUM_CAST(CairnWorld::EditResult);
VARIANT_ENUM_CAST(CairnWorld::Dimension);
