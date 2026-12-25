#pragma once
#include "../core/changes.h"
#include "../core/chips.h"
#include "../core/drops.h"
#include "../core/growing.h"
#include "../core/light.h"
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
    // The blocks on their way down: for each its own number, the block and where it is now.
    Array get_falling() const;
    // The same for the file, with the cells of blocks that are about to fall.
    Dictionary describe_motion() const;
    void resume_motion(const Dictionary &motion);
    // What lies around (see core/drops.h). Something new, for example thrown by the player,
    // that nobody can pick up for so many ticks:
    void drop(int item, int count, int wear, Vector3 position, Vector3 speed, int wait_ticks);
    // What a block leaves when the player breaks it with something in the hand.
    void harvest(Vector3i position, int block, int held);
    // What can be picked up in a box, or everything there: the number of each heap, its item,
    // how many, and its wear.
    Array find_drops(AABB box, bool also_new) const;
    // Somebody takes some of a heap. It flies to where show_drops() is told.
    void take_drop(int64_t number, int count);
    int64_t count_drops() const { return int64_t(drops.all.size()); }
    // The same for the file.
    Array describe_drops() const;
    void resume_drops(const Array &heaps);
    // Where to draw them around a place, by item, in the form of a MultiMesh's buffer with
    // colours and the light as custom data. "to" is where things fly that were just picked up.
    Dictionary show_drops(Vector3i origin, Vector3 eye, Vector3 to) const;

    // Pieces fly when a block breaks, and one of them from the face that is being mined. Some
    // crumbs come from the mouth of somebody who is eating and sees from here.
    void burst(Object *terrain, Vector3i position, int block);
    void chip(Object *terrain, Vector3i position, int block, Vector3i face);
    void crumble(Object *terrain, int item, const Transform3D &eyes);
    PackedFloat32Array show_chips(Vector3i origin) const;

    // The cubes of 16 blocks in which liquids are still running, or were when they were last
    // loaded: three numbers for each. They go on when the player comes back. Everywhere else
    // liquids stay as they are, whatever has changed near them.
    PackedInt32Array get_running() const;
    void set_running(const PackedInt32Array &cubes);
    // For worlds that do not know this: all liquids near changes think about their place.
    void wake_everything() { wakes_everything = true; }
    // How many things are still going on. Lakes and land at rest count nothing.
    int64_t count_motion() const;
    // Whether a block would stay where it was put.
    bool has_support(Object *terrain, Vector3i position, int block);
    // How light it is in a loaded cell: sunlight at noon first, then lamplight, from 0 to 15.
    Vector2i get_light(Object *terrain, Vector3i position);
    // Everything that a body feels whose feet are here, as CairnLife.Feeling. "eyes_m" says how
    // high the eyes are above them, and "firmly" that it stands on the ground and does not sneak.
    int feel(Object *terrain, Vector3 position, double eyes_m, bool firmly);
    // Which way the liquid at a place runs. Zero where it stands still.
    Vector3 get_current(Object *terrain, Vector3i position);
    // How steeply one has to look up in each of so many directions, from west through north,
    // to pass above the buried regions that lie this far away.
    PackedFloat32Array get_ground(Vector3 eye, float away_m, int directions) const;
    // Whether a render region lies so deep that nobody can see into it from above.
    bool is_region_buried(Vector3i region) const;

    // The first free block above the ground, at the start of this world, near a
    // place, and in the nearest patch of a biome. Null if there is none.
    Variant find_spawn() const;
    Variant find_landing(Vector3i near_position) const;
    // The first free block above natural ground at exactly this X and Z, and the nearest one
    // from this height upwards where the player fits into natural land.
    Variant find_ground(Vector3i position) const;
    Variant find_room(Vector3i position) const;
    Variant find_biome(int biome, Vector3i near_position) const;
    int get_biome(Vector3i position) const;
    // How much natural land lies above a place. Zero under the open sky.
    int get_depth(Vector3i position) const;
    AABB get_world_bounds() const;
    // True when this machine builds exactly the worlds this version should.
    static bool matches_reference();

    // Tells the mesher about the columns of a render region. Runs on the terrain worker.
    void describe_region(Vector3i origin, cairn::Surroundings &place) const;
    // From which cell up the sky is open over each column of the mesher's cube of blocks.
    void find_open_sky(Vector3i origin, int *open_from) const;
    Result generate_block(VoxelQueryData input) override;
    int get_used_channels_mask() const override;

protected:
    static void _bind_methods();

private:
    class Land;
    static zylann::voxel::VoxelTerrain *to_terrain(Object *object, const CairnWorld *world);
    void rebuild();
    int get_burial_height(int region_x, int region_z) const;
    // Puts a block into the loaded world and the list of changes, and has it drawn.
    EditResult write(Land &land, Vector3i position, uint16_t block, bool by_player);
    // Works out how far the sky reaches down in a square that is about to be loaded.
    void look_up(int square_x, int square_z, cairn::World &generator, std::mutex *generator_mutex);
    // After a change that makes some place lighter or darker.
    void relight(Land &land, Vector3i position, uint16_t block);
    void wake_arrivals(Land &land);
    // Bushes without berries in a cube that has been loaded begin to wait for new ones.
    void notice_bushes(Land &land);
    Vector2i light_at(Land &land, Vector3i position);
    cairn::Chips::Look look_at(Land &land, Vector3i position, uint16_t block);
    // What has lost its hold turns into heaps, and one of those that lie somewhere else than
    // before finds out how light it is there. That takes too long to do it for all at once.
    void tend_drops(Land &land);
    void note_running(Vector3i cube);
    void note_left();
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

    std::unique_ptr<cairn::Skylines> skylines; // Of the overworld. The other two have no sky.
    mutable std::mutex sky_mutex;

    Ref<CairnSave> save;
    std::shared_ptr<cairn::Changes> changes = std::make_shared<cairn::Changes>();

    static constexpr double TICKS_A_SECOND = 20, MOST_TICKS = 3; // A slow computer gets a slow world, not a pile of work.
    static constexpr int THINGS_AT_ONCE = 128, ARRIVALS_AT_ONCE = 4, LOOKS_AT_ONCE = 32, MOST_RUNNING = 4096;
    std::unique_ptr<cairn::Physics> physics;
    double clock = 0; // The part of a tick that has passed.
    cairn::Drops drops;
    cairn::Chips chips;
    cairn::Dice dice{ 1 };
    // On its way to somebody who picked it up.
    struct Flight { cairn::Drops::Drop from; int ticks; };
    std::vector<Flight> flights;
    static constexpr int FLIGHT_TICKS = 3, LIGHT_LASTS = 240; // The second in frames, for what lies still.
    static constexpr double DROPS_SHOW_M = 32;
    struct Arrival { Vector3i place; uint64_t usec; };
    // Cubes in which a liquid has to run on once they are loaded.
    std::vector<Vector3i> running;
    size_t next_running = 0;
    // Cubes with changes in them that were loaded just now. Only filled if everything has to wake up.
    bool wakes_everything = false;
    std::mutex arrivals_mutex;
    std::vector<Arrival> arrivals;
    // Blocks that were about to fall when the world was saved. They wait until they are loaded.
    std::vector<Arrival> restless;
    // Cubes with bushes in them that were loaded just now. Guarded by arrivals_mutex too.
    std::vector<Arrival> thickets;
    cairn::Growing growing;
};
VARIANT_ENUM_CAST(CairnWorld::EditResult);
VARIANT_ENUM_CAST(CairnWorld::Dimension);
