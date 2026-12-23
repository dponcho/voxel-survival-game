#pragma once
#include "../core/changes.h"
#include "../core/physics.h"
#include "../core/world.h"
#include "cairn_save.h"
#include "modules/voxel/generators/voxel_generator.h"
#include <atomic>
#include <memory>
#include <mutex>

namespace zylann::voxel { class VoxelTerrain; }

// One of the three seeded worlds, plus every block that has changed in it. With a save it
// comes from that file as far as the file has it, and changes go back there.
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
    // Whether anything has changed in or right around a render region.
    bool is_region_edited(Vector3i region, int region_size) const;

    // Lets liquids run, sand fall and loose things drop for so long (see core/physics.h).
    void pass_time(Object *terrain, double seconds);
    // Brings everything that is falling to its end at once.
    void settle(Object *terrain);
    // What came loose since the last call, as the numbers of what the player gets.
    PackedInt32Array take_loose();
    // The blocks on their way down: for each its own number, the block and where it is now.
    Array get_falling() const;
    // The same for the file, with the cells of blocks that are about to fall.
    Dictionary describe_motion() const;
    void resume_motion(const Dictionary &motion);
    // How many things are still going on. Lakes and land at rest count nothing.
    int64_t count_motion() const;
    // Whether a block would stay where it was put.
    bool has_support(Object *terrain, Vector3i position, int block);
    // Which way the liquid at a place runs. Zero where it stands still.
    Vector3 get_current(Object *terrain, Vector3i position);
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
    class Land;
    static zylann::voxel::VoxelTerrain *to_terrain(Object *object, const CairnWorld *world);
    void rebuild();
    // Puts a block into the loaded world and the list of changes, and has it drawn.
    EditResult write(zylann::voxel::VoxelTerrain &terrain, Vector3i position, uint16_t block, bool by_player);
    void wake_arrivals(Land &land);
    // Reads a cube of blocks from the file. False if the generator has to build it.
    bool read_saved(Vector3i origin, Vector3i size, uint16_t *blocks) const;
    bool is_cube_edited(Vector3i origin) const;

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

    static constexpr double TICKS_A_SECOND = 20, MOST_TICKS = 3; // A slow computer gets a slow world, not a pile of work.
    static constexpr int THINGS_AT_ONCE = 128, ARRIVALS_AT_ONCE = 4;
    std::unique_ptr<cairn::Physics> physics;
    double clock = 0; // The part of a tick that has passed.
    struct Arrival { Vector3i place; uint64_t usec; };
    // Cubes with changes in them that were loaded just now. Liquids in them may have to run on.
    std::mutex arrivals_mutex;
    std::vector<Arrival> arrivals;
    // Blocks that were about to fall when the world was saved. They wait until they are loaded.
    std::vector<Arrival> restless;
};
VARIANT_ENUM_CAST(CairnWorld::EditResult);
VARIANT_ENUM_CAST(CairnWorld::Dimension);
