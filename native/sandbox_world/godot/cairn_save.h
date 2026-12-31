#pragma once
#include "../core/changes.h"
#include "../core/world.h"
#include "core/object/ref_counted.h"
#include "core/os/thread.h"
#include "core/variant/dictionary.h"
#include <array>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <unordered_map>

struct sqlite3;
struct sqlite3_stmt;

// A world in a file. It keeps every column of 16 x 16 blocks that was ever loaded, as
// Java Edition does, with what the player changed, and a text about the player. So a
// later version of the generator only shapes land nobody has seen yet.
//
// A thread of its own writes the file. The game hands over what changed and never waits
// for the disk. Each handover arrives as a whole or not at all, even if the power fails.
class CairnSave : public RefCounted {
    GDCLASS(CairnSave, RefCounted);

public:
    // Of the file. Every later version has to read the earlier ones. Since 2 there may be
    // running liquids, torches and cobblestone, and the text about the player knows the
    // time of day and what is falling. Since 3 there are things to craft and stacks to carry,
    // and a table for what is in chests and furnaces. Since 4 a world is for survival or not,
    // and the player has health and hunger. Earlier worlds are not for survival. Since 5 there
    // are creatures: a table for those that sleep, and those near the player in the text about
    // them, which also knows what they wear, how dangerous the world is and where their bed stands.
    // Since 6 there are portals, since 7 stairs, doors and everything else that houses are built from,
    // since 8 old places, fields and villagers, since 9 strongholds, fortresses, the way into the
    // End and back, and chests that share what is in them, and since 10 cities with their guards.
    // Format 11 keeps weather, saplings, placed foliage, breeding and trade stock,
    // and remembers unsettled cells in each dimension.
    // Format 12 adds snow depths, glass, lightning rods, TNT fuses, boats and spyglasses.
    static constexpr int FORMAT = 12;

    // One column as the file has it.
    struct Record {
        int generator = 0;   // The version that made it.
        uint32_t edited = 0; // One bit for every cube the player changed, from the bottom.
        cairn::Bytes bytes;
    };
    using Found = std::shared_ptr<const Record>;

    ~CairnSave();

    // What the list of worlds shows: name, seed, when it was made and last played, whether it
    // is for survival, the format of the file, or an "error" for the player to read.
    static Dictionary look(const String &path);
    // Both give an empty text, or say what is wrong. "game" names this build.
    String create(const String &path, const String &name, int64_t seed, const String &game, bool survival);
    String open(const String &path, const String &game);
    int64_t get_world_seed() const { return seed; }
    // Whether the player has to survive here. That is for good.
    bool is_survival() const { return survival; }
    // The text about the player from the last handover, empty in a new world.
    String get_state() const { return state; }

    // Hands over every block changed so far together with a text about the player, and texts
    // about those chests and furnaces that have changed, by their numbers from store_key().
    // An empty text means that there is none any more. The same for areas in which creatures
    // sleep, by their numbers from herd_key(). False while an earlier handover is still being
    // written: ask again.
    bool write(const String &player, const Dictionary &stores, const Dictionary &herds);
    // The texts about all chests and furnaces of a world as the file has them, by place.
    Dictionary read_stores(int dimension);
    static int64_t store_key(int dimension, Vector3i cell);
    // The same for all areas in which creatures sleep.
    Dictionary read_herds(int dimension);
    static int64_t herd_key(int dimension, Vector2i area);
    // Writes a copy of the whole file as it is now, before anything handed over later.
    void back_up(const String &path);
    // Writes what is left and closes the file. Until is_finished() this may take a while.
    void finish();
    // The same, but what cannot be written is lost.
    void give_up();
    bool is_finished() const;
    bool is_busy() const;
    // What keeps it from writing, for the player to read. It keeps trying.
    String get_error() const;
    // Something else the player should hear once, or nothing.
    String take_notice();

    // For CairnWorld.
    std::shared_ptr<cairn::Changes> changes[cairn::DIMENSIONS];
    static int64_t key(int dimension, int column_x, int column_z) { return int64_t(dimension) << 40 | int64_t(column_z + (1 << 19)) << 20 | int64_t(column_x + (1 << 19)); }
    // A column, or null if the file does not have it.
    Found find(int64_t id);
    // Remembers to write a column that the generator has just begun to build.
    void see(int64_t id);
    // A column turned out to be damaged: from now on it counts as never seen.
    void discard(int64_t id);
    // Whether the player ever changed a block between two heights in a column. Only
    // knows about columns that have been asked for.
    bool is_edited(int64_t id, uint32_t cubes) const;
    // Looks up land that another version of the generator made. Nothing to call if there is none.
    cairn::Recall recall(int dimension);

protected:
    static void _bind_methods();

private:
    // A connection to a database. Never used by two threads at once.
    class Database {
    public:
        ~Database() { close(); }
        int open(const String &path, bool may_create);
        void close();
        bool is_read_only() const;
        int run(const char *sql);
        // Prepared once, and ready to be used from the start again.
        sqlite3_stmt *get(const char *sql);
        String text(const char *sql); // The first value of the first row.
        String get_value(const char *name);
        int set_value(const char *name, const String &value);
        String refuse();
        String explain() const;

    private:
        sqlite3 *handle = nullptr;
        std::unordered_map<const char *, sqlite3_stmt *> statements;
    };
    enum State : uint8_t { ABSENT, QUEUED, STORED, UNREADABLE };
    struct Known { State state = ABSENT; uint32_t edited = 0; };
    struct Slot { int64_t id = -1; Found record; };

    String start(const String &path, const String &game);
    void unlock();
    static void run_thread(void *self) { static_cast<CairnSave *>(self)->run(); }
    void run();
    bool write_handover();
    bool write_queued();
    bool store(int64_t id, const Record &record);
    bool copy_to(const String &path);
    // Null without an error means that there is no such column. Damaged ones have no bytes.
    static Found read(Database &from, int64_t id, bool &failed);
    int begin();
    cairn::Bytes build(int64_t id);
    Slot &slot_of(int64_t id) { return slots[size_t(cairn::hash_cell(uint32_t(id >> 40), int(id & 0xFFFFF), int(id >> 20 & 0xFFFFF)) % SLOTS)]; }

    int64_t seed = 0;
    bool survival = false;
    String state, generators, build_name, lock_path;
    bool has_older = false; // Another version of the generator made some of this world.
    int format = FORMAT;    // Of the file as it is. The first thing written brings it up to date.
    Thread thread;
    Database lock_file, writer, reader;
    std::mutex reader_mutex;
    std::unique_ptr<cairn::World> worlds[cairn::DIMENSIONS]; // The writing thread's own.

    mutable std::mutex mutex; // Guards everything below. Held only for moments.
    std::condition_variable wake;
    std::unordered_map<int64_t, Known> known;
    static constexpr int SLOTS = 1024;
    std::array<Slot, SLOTS> slots;
    uint64_t arrivals = 0; // Counts what reached the file, to notice an outdated answer.
    std::deque<int64_t> queue; // Columns to be written for the first time.
    String next_state, backup;
    std::unordered_map<int64_t, cairn::Bytes> next_stores, next_herds;
    bool waiting = false; // A handover has not arrived yet.
    bool finishing = false, giving_up = false, finished = true;
    String error, notice;
};
