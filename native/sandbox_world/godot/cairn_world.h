#pragma once
#include "../core/changes.h"
#include "../core/blast.h"
#include "../core/chips.h"
#include "../core/drops.h"
#include "../core/figures.h"
#include "../core/growing.h"
#include "../core/herds.h"
#include "../core/light.h"
#include "../core/physics.h"
#include "../core/portals.h"
#include "../core/shots.h"
#include "../core/world.h"
#include "cairn_save.h"
#include "modules/voxel/generators/voxel_generator.h"
#include "scene/resources/mesh.h"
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
    bool feed_tree(Object *terrain, Vector3i position);
    bool light_tnt(Object *terrain, Vector3i position);
    bool settle_snow(Object *terrain, int x, int z);
    Variant lightning(Object *terrain, int x, int z);
    void set_raining(bool value) { raining = value; }
    int rain_height(int x, int z) const;
    int precipitation_at(Vector3i cell) const;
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

    // ---- Creatures (see core/creatures.h, godot/cairn_creatures.cpp) ----

    // What they can notice of the player: some of these.
    enum PlayerState { IS_THERE = 1, IS_PREY = 2, SNEAKS = 4, BLOCKS = 8 };
    // "view" is how far up they look, and which way.
    void set_hands(int hand, int other, int64_t trading) {
        player.hand = uint16_t(hand);
        player.other = uint16_t(other);
        player.trading = uint32_t(trading);
    }
    bool take_offer(int64_t number, int index);
    void set_player(Vector3 position, double eyes_m, Vector2 view, int state);
    // How dark the sky is, from 0 by day to 11 at night, how dangerous the world is, as in
    // cairn::Difficulty, and whether anybody new comes at all.
    void set_darkness(int value) { darkness = value; }
    int get_darkness() const { return darkness; }
    void set_difficulty(int value) { difficulty = CLAMP(value, 0, 3); }
    int get_difficulty() const { return difficulty; }
    void set_populated(bool value) { populated = value; }
    bool is_populated() const { return populated; }
    void set_minds(bool value) { creatures.has_minds = value; }
    bool has_minds() const { return creatures.has_minds; }
    // What there is: name, size and whether it hunts, in the order of its number.
    static Array list_creatures();
    // For the shader: where the unfolded picture of each part begins, its width and 64 times its
    // height, and its depth.
    static PackedFloat32Array list_parts();
    // A new one, by its number in that list. Returns the number that tells it from the others.
    int64_t add_creature(int species, Vector3 position, bool young);
    int64_t count_creatures(int species) const; // -1 for all of them.
    // How many of a kind and a colour there are, also of those that sleep. For checks, as is
    // the way to have nobody and nothing around at all.
    int64_t count_all(int species, int colour) const;
    void clear_creatures();
    // The first one on a line, and how far along it is, from 0 to 1. Empty if there is none.
    PackedFloat64Array find_creature(Vector3 from, Vector3 way) const;
    Dictionary get_creature(int64_t number) const;
    // Where a villager spends the night.
    void give_home(int64_t number, Vector3i cell);
    Array list_homes() const; // Of all who have one, awake or asleep.
    // The player strikes one. "how" is some of HOW_, and the result some of cairn::Creatures::Outcome.
    enum How { HOW_FALLS = 1, HOW_SPRINTS = 2, HOW_STANDS = 4 };
    int strike(Object *terrain, int64_t number, int item, double recovered, int how, double yaw);
    // The same for a spark on that way, which goes out. Returns whether there was one.
    bool put_out_spark(Object *terrain, Vector3 from, Vector3 way);
    PackedVector3Array list_sparks() const;
    // -1 refuses more food, 0 does nothing, 1 wears a tool, 2 consumes dye,
    // 3 feeds an adult, 4 feeds its young. Larger values replace the item.
    int use_on(Object *terrain, int64_t number, int item);
    // The player shoots an arrow or throws something from the eyes.
    void shoot(int item, Vector3 from, Vector3 way, Vector3 own_speed, double speed, bool critical);
    // The numbers of arrows that can be taken in a box, and the end of one of them.
    PackedInt64Array find_arrows(AABB box) const;
    void take_arrow(int64_t number) { shots.take(uint32_t(number)); }
    // What has hit the player since the last question: for each the kind of harm, the points,
    // where it came from, how it throws them in blocks per tick, whether a shield was in the way, and
    // for how many ticks it poisons them, lets them wither and sets them on fire.
    Array take_attacks();
    // Where pearls have come down since then that the player has thrown.
    PackedVector3Array take_landings();
    // An eye of ender leaves the player's hands on its way to a place.
    void send_eye(Vector3 from, Vector3 to);
    // Chests and furnaces that have been torn apart since then: the place and the block of each.
    Array take_ruins();
    // Something bursts at a place.
    void blast(Object *terrain, Vector3 position, double power);
    // What could be heard since the last question, apart from the player's own doings: for each
    // one of NOISE_, the number of the species or block, the block it steps on, whether it is
    // young, where it was, and how strong (see core/noises.h).
    Array take_noises();
    // What murmurs around the player all the time: for water that runs, open lava and fire, one
    // after the other, how loud it is from 0 to 1, and the middle of where it comes from.
    PackedFloat32Array get_murmurs(Vector3i origin) const;

    // An arc before the eyes of somebody who sweeps.
    void sweep(Vector3 position) { chips.arc(position.x, position.y, position.z); }
    // Whether somebody is in a box, and whether a hunter is.
    bool is_crowded(AABB box, bool hunters_only) const;
    // One row of numbers for each box of each creature in sight, for a MultiMesh.
    PackedFloat32Array show_creatures(Vector3i origin, Vector3 eye, Vector3 ahead);
    // For the file: who is awake now, what flies or is stuck somewhere, and who sleeps in which
    // area. Only areas that have changed are described, until somebody has kept them.
    Array describe_creatures() const;
    void resume_creatures(const Array &rows);
    Array describe_shots() const;
    void resume_shots(const Array &rows);
    Dictionary describe_herds() const;
    void keep_herds() { herds.changed.clear(); }
    void resume_herds(const Dictionary &areas);
    // The player leaves for another world: animals fall asleep, and hunters go.
    void leave_creatures();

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
    // Portals (see core/portals.h). Fills the frame of obsidian around a free block with its
    // film, and returns the portal, or an empty array if there is no such frame. A portal is
    // written as the X, Y and Z of its lowest block, 1 if it runs along X, its width and height.
    Array light_portal(Object *terrain, Vector3i position);
    // Whether it is still there. Its place has to be loaded.
    bool has_portal(Object *terrain, const Array &portal);
    // Builds one as near to a place as possible. The land around it has to be loaded.
    Array raise_portal(Object *terrain, Vector3i near_position, bool along_x);
    // Puts an eye into the frame at a place. Returns 0 if there is no empty one, 1 if it is in, and 2 if
    // the portal into the End has opened with it.
    int fill_frame(Object *terrain, Vector3i position);
    // Everybody who comes into the End through a portal arrives in this cell, on a platform that is
    // made for them.
    Vector3i get_arrival() const;
    void raise_arrival(Object *terrain);
    // Sets up the way back out of it in the middle of the main island, unless there is one.
    // Returns the cell of its film, or null as long as the land there is not loaded.
    Variant raise_way_back(Object *terrain);
    // Where the gates on the main island belong, on the ground, and then where each of them comes out far away.
    // Null where there is no place for one. Setting one up works like that for the way back.
    Array list_gates();
    Variant raise_gate(Object *terrain, Vector3i near_position);

    // ---- The player's body and hands (see godot/cairn_touch.cpp) ----

    // How far a body whose feet are here gets on its way before something stops it. Whoever stands
    // on the ground, or comes down to it on this way, steps up onto slabs and stairs.
    Variant move_boat(Object *terrain, Vector3 keel, Vector3 step, bool ridden);
    Vector3 move_body(Object *terrain, Vector3 feet, Vector3 step, bool on_ground);
    // The first block on a line: its cell, the side that the line meets as the way out of it,
    // the point there, how far along the line that is from 0 to 1, and the block. Empty if there is none.
    Array look(Object *terrain, Vector3 from, Vector3 way, bool solid_only);
    // The edges of a block in its place, as pairs of corners from the lowest corner of its cell, and its faces.
    PackedVector3Array outline(Object *terrain, Vector3i position);
    Ref<ArrayMesh> make_shape(Object *terrain, Vector3i position);
    // The form that a block of a house takes there (see core/building.h). "side" leads out of the
    // block that the player aimed at, "point" is where, and "facing" is the side of the cell that looks at them.
    int form_placed(Object *terrain, Vector3i position, int block, Vector3i side, Vector3 point, int facing);
    static bool takes_in(int there, int slab, Vector3i side, double height);
    // Whether a block would meet the player's body there (1), somebody else (2), or nobody (0).
    int who_is_in_the_way(Object *terrain, Vector3i position, int block, AABB body);
    // The nearest place beside a point in the open where the player's whole body has room, or null.
    Variant make_room(Object *terrain, Vector3 feet);
    // Opens or shuts a door, a trapdoor or a gate. False if hands cannot do that.
    bool open_by_hand(Object *terrain, Vector3i position, int facing);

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
    // The nearest village, temple and so on, by its number in list_structures().
    Variant find_structure(int kind, Vector3i near_position) const;
    Variant find_sight(int kind, Vector3i near_position) const; // The middle of it, or null for one below the ground.
    static PackedStringArray list_structures();
    static int get_structure_dimension(int kind); // In which world there are such places.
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
    void relight(Land &land, Vector3i position, bool changes_light);
    void wake_arrivals(Land &land);
    // Bushes without berries in a cube that has been loaded begin to wait for new ones.
    void notice_bushes(Land &land);
    Vector2i light_at(Land &land, Vector3i position);
    cairn::Chips::Look look_at(Land &land, Vector3i position, uint16_t block);
    // What has lost its hold turns into heaps, and one of those that lie somewhere else than
    // before finds out how light it is there. That takes too long to do it for all at once.
    bool tend_drops(Land &land);
    // One tick of all creatures and of what flies, and the light on one of them.
    static void bind_creatures();
    static void bind_touch();
    cairn::Creatures::Stage stage_for(Land &land);
    void live(Land &land);
    void tear_open(Land &land, const cairn::Burst &at);
    // The silverfish that has been in a block, and all of those that others have woken.
    void let_out(Vector3i cell);
    void break_out(Land &land);
    int ground_at(int x, int z) const; // As cairn::level_around() asks for it.
    // Changes a block for the game, whatever is there. What is in a chest is for the game to spill.
    void replace(Land &land, int x, int y, int z, uint16_t block);
    // Sets something up near a column, unless it is there already. "film" is the block in its middle.
    using Put = std::function<void(int x, int y, int z, uint16_t block)>;
    Variant set_up(Object *terrain, Vector2i middle, const cairn::Spots &spots, uint16_t film, const std::function<void(Land &, Vector3i, const Put &)> &raise);
    void tend_creatures(Land &land);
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
    bool raining = false;
    bool grow_tree(Land &land, Vector3i root);

    cairn::Creatures creatures;
    cairn::Shots shots;
    cairn::Herds herds;
    cairn::Figures figures;
    cairn::Player player;
    cairn::LightFinder finder;
    cairn::Place start;
    bool has_start = false, populated = false;
    int darkness = 0, difficulty = cairn::NORMAL;
    std::vector<cairn::Attack> attacks;
    std::vector<cairn::Burst> bursts;
    cairn::Noises noises;
    cairn::Murmurs murmurs;
    struct Ruin { Vector3i cell; uint16_t block; };
    std::vector<Ruin> ruins;
};
VARIANT_ENUM_CAST(CairnWorld::EditResult);
VARIANT_ENUM_CAST(CairnWorld::Dimension);
VARIANT_ENUM_CAST(CairnWorld::PlayerState);
VARIANT_ENUM_CAST(CairnWorld::How);
