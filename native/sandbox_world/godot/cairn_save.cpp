#include "cairn_save.h"
#include "core/io/compression.h"
#include "core/io/dir_access.h"
#include "core/object/class_db.h"
#include "core/os/os.h"
#include "modules/voxel/thirdparty/sqlite/sqlite3.h"
#include <chrono>
#include <map>

using cairn::Bytes;

namespace {
constexpr int CAIRN_FILE = 0x4341524E; // "CARN", which tells our files from other databases.
constexpr int BATCH = 32; // Columns written for the first time in one go.
constexpr const char *FORBIDDEN = "Cairn is not allowed to write to this file.";
constexpr const char *REPAIRED = "A damaged piece of this world was built anew.";
constexpr const char *STORES = "CREATE TABLE stores (id INTEGER PRIMARY KEY, data BLOB NOT NULL)"; // Since format 3.
constexpr const char *HERDS = "CREATE TABLE creatures (id INTEGER PRIMARY KEY, data BLOB NOT NULL)"; // Since format 5.
constexpr const char *SURVIVAL = "survival", *CREATIVE = "creative"; // What a world is for, since format 4.

// Puts a statement back to its start when done, which also ends its look at the file.
class Query {
public:
    explicit Query(sqlite3_stmt *prepared) : statement(prepared) {}
    ~Query() {
        if (statement == nullptr) return; // It could not be prepared. Then every step fails.
        sqlite3_reset(statement);
        sqlite3_clear_bindings(statement);
    }
    int step() { return sqlite3_step(statement); }
    void bind(int at, int64_t value) { sqlite3_bind_int64(statement, at, value); }
    void bind(int at, const String &value) { sqlite3_bind_text(statement, at, value.utf8().get_data(), -1, SQLITE_TRANSIENT); }
    void bind(int at, const Bytes &value) { sqlite3_bind_blob(statement, at, value.data(), int(value.size()), SQLITE_STATIC); }
    int64_t number(int column) { return sqlite3_column_int64(statement, column); }
    String text(int column) { return String::utf8(reinterpret_cast<const char *>(sqlite3_column_text(statement, column))); }
    sqlite3_stmt *const statement;
};

uint32_t checksum(const Bytes &bytes) {
    uint32_t hash = 0x811C9DC5u;
    for (const uint8_t b : bytes) hash = (hash ^ b) * 0x01000193u;
    return hash;
}
// Its length and checksum, then the bytes compressed.
Bytes squeeze(const Bytes &bytes) {
    Bytes out;
    cairn::put_number(out, uint32_t(bytes.size()), 4);
    cairn::put_number(out, checksum(bytes), 4);
    out.resize(8 + size_t(Compression::get_max_compressed_buffer_size(int64_t(bytes.size()), Compression::MODE_ZSTD)));
    const int64_t size = Compression::compress(out.data() + 8, bytes.data(), int64_t(bytes.size()), Compression::MODE_ZSTD);
    out.resize(8 + size_t(MAX(size, 0)));
    return out;
}
// Empty if it is damaged.
Bytes unsqueeze(const uint8_t *in, int size) {
    if (in == nullptr || size < 8) return {};
    const uint32_t length = cairn::get_number(in, 4);
    if (length == 0 || length > 1u << 22) return {};
    Bytes out(length);
    if (Compression::decompress(out.data(), length, in + 8, size - 8, Compression::MODE_ZSTD) != int64_t(length) || checksum(out) != cairn::get_number(in + 4, 4)) return {};
    return out;
}
String now() { return String::num_int64(int64_t(OS::get_singleton()->get_unix_time())); }
} // namespace

// ---- The database ---------------------------------------------------------

int CairnSave::Database::open(const String &path, bool may_create) {
    const int code = sqlite3_open_v2(path.utf8().get_data(), &handle, SQLITE_OPEN_READWRITE | (may_create ? SQLITE_OPEN_CREATE : 0) | SQLITE_OPEN_NOMUTEX, nullptr);
    if (handle != nullptr) sqlite3_busy_timeout(handle, 2000);
    return code;
}
void CairnSave::Database::close() {
    for (const auto &[sql, statement] : statements) sqlite3_finalize(statement);
    statements.clear();
    sqlite3_close(handle);
    handle = nullptr;
}
bool CairnSave::Database::is_read_only() const { return sqlite3_db_readonly(handle, "main") == 1; }
int CairnSave::Database::run(const char *sql) { return sqlite3_exec(handle, sql, nullptr, nullptr, nullptr); }
sqlite3_stmt *CairnSave::Database::get(const char *sql) {
    sqlite3_stmt *&statement = statements[sql];
    if (statement == nullptr) sqlite3_prepare_v3(handle, sql, -1, SQLITE_PREPARE_PERSISTENT, &statement, nullptr);
    return statement;
}
String CairnSave::Database::text(const char *sql) {
    Query query(get(sql));
    return query.step() == SQLITE_ROW ? query.text(0) : String();
}
String CairnSave::Database::get_value(const char *name) {
    Query query(get("SELECT value FROM world WHERE name = ?"));
    query.bind(1, String(name));
    return query.step() == SQLITE_ROW ? query.text(0) : String();
}
// Says why this version of the game cannot use the file, or nothing.
String CairnSave::Database::refuse() {
    const int file = int(text("PRAGMA application_id").to_int()), format = int(text("PRAGMA user_version").to_int());
    if (file == 0 && format == 0) return explain();
    if (file != CAIRN_FILE) return "This is not a world of Cairn.";
    bool newer = format > FORMAT;
    for (const String &version : get_value("generators").split(",", false)) newer = newer || version.to_int() > cairn::GENERATOR_VERSION;
    return newer ? "This world was played in a newer version of Cairn." : "";
}
int CairnSave::Database::set_value(const char *name, const String &value) {
    Query query(get("INSERT OR REPLACE INTO world VALUES (?, ?)"));
    query.bind(1, String(name));
    query.bind(2, value);
    return query.step() == SQLITE_DONE ? SQLITE_OK : sqlite3_errcode(handle);
}
// What the last call ran into. If it did not run into anything, the contents are wrong.
String CairnSave::Database::explain() const {
    switch (handle == nullptr ? SQLITE_CANTOPEN : sqlite3_errcode(handle)) {
        case SQLITE_FULL: return "The disk is full.";
        case SQLITE_READONLY: case SQLITE_CANTOPEN: case SQLITE_PERM: case SQLITE_AUTH: return FORBIDDEN;
        case SQLITE_BUSY: case SQLITE_LOCKED: return "Another program is using this file.";
        case SQLITE_CORRUPT: case SQLITE_NOTADB: case SQLITE_OK: case SQLITE_ROW: case SQLITE_DONE: return "The file of this world is damaged. You can go back to a backup.";
        default: return String("The disk reports an error (") + sqlite3_errmsg(handle) + ").";
    }
}

// ---- Opening and closing --------------------------------------------------

void CairnSave::_bind_methods() {
    ClassDB::bind_static_method("CairnSave", D_METHOD("look", "path"), &CairnSave::look);
    ClassDB::bind_method(D_METHOD("create", "path", "name", "seed", "game", "survival"), &CairnSave::create);
    ClassDB::bind_method(D_METHOD("open", "path", "game"), &CairnSave::open);
    ClassDB::bind_method(D_METHOD("get_world_seed"), &CairnSave::get_world_seed);
    ClassDB::bind_method(D_METHOD("is_survival"), &CairnSave::is_survival);
    ClassDB::bind_method(D_METHOD("get_state"), &CairnSave::get_state);
    ClassDB::bind_method(D_METHOD("write", "player", "stores", "herds"), &CairnSave::write, DEFVAL(Dictionary()), DEFVAL(Dictionary()));
    ClassDB::bind_method(D_METHOD("read_stores", "dimension"), &CairnSave::read_stores);
    ClassDB::bind_static_method("CairnSave", D_METHOD("store_key", "dimension", "cell"), &CairnSave::store_key);
    ClassDB::bind_method(D_METHOD("read_herds", "dimension"), &CairnSave::read_herds);
    ClassDB::bind_static_method("CairnSave", D_METHOD("herd_key", "dimension", "area"), &CairnSave::herd_key);
    ClassDB::bind_method(D_METHOD("back_up", "path"), &CairnSave::back_up);
    ClassDB::bind_method(D_METHOD("finish"), &CairnSave::finish);
    ClassDB::bind_method(D_METHOD("give_up"), &CairnSave::give_up);
    ClassDB::bind_method(D_METHOD("is_finished"), &CairnSave::is_finished);
    ClassDB::bind_method(D_METHOD("is_busy"), &CairnSave::is_busy);
    ClassDB::bind_method(D_METHOD("get_error"), &CairnSave::get_error);
    ClassDB::bind_method(D_METHOD("take_notice"), &CairnSave::take_notice);
    BIND_CONSTANT(FORMAT);
}

CairnSave::~CairnSave() {
    if (!thread.is_started()) return;
    finish();
    {
        // Nobody is left to be told if the disk is full.
        std::unique_lock<std::mutex> lock(mutex);
        wake.wait(lock, [&] { return finished || !error.is_empty(); });
    }
    give_up();
    thread.wait_to_finish();
}

Dictionary CairnSave::look(const String &path) {
    Dictionary result;
    Database file;
    String error;
    if (file.open(path, false) != SQLITE_OK) error = file.explain();
    else {
        error = file.refuse();
        for (const char *name : { "name", "seed", "created", "played", "game" }) result[name] = file.get_value(name);
        result["survival"] = file.get_value("mode") == SURVIVAL;
        result["format"] = file.text("PRAGMA user_version").to_int();
    }
    result["error"] = error;
    return result;
}

String CairnSave::create(const String &path, const String &name, int64_t world_seed, const String &game, bool for_survival) {
    if (writer.open(path, true) != SQLITE_OK) return writer.explain();
    const String version = String::num_int64(cairn::GENERATOR_VERSION);
    // A column takes about 2 KB, and several have to share a page. They lie in the order
    // of their first visit, which fills the pages, and are found by their id.
    const bool done = writer.run("PRAGMA page_size = 16384") == SQLITE_OK && writer.run("BEGIN IMMEDIATE") == SQLITE_OK && writer.run("CREATE TABLE world (name TEXT PRIMARY KEY, value TEXT NOT NULL) WITHOUT ROWID") == SQLITE_OK &&
            writer.run("CREATE TABLE columns (id INTEGER NOT NULL UNIQUE, generator INTEGER NOT NULL, edited INTEGER NOT NULL, data BLOB NOT NULL)") == SQLITE_OK &&
            writer.run(STORES) == SQLITE_OK && writer.run(HERDS) == SQLITE_OK && writer.set_value("name", name) == SQLITE_OK && writer.set_value("seed", String::num_int64(world_seed)) == SQLITE_OK && writer.set_value("created", now()) == SQLITE_OK &&
            writer.set_value("played", now()) == SQLITE_OK && writer.set_value("generators", version) == SQLITE_OK && writer.set_value("game", game) == SQLITE_OK &&
            writer.set_value("state", "") == SQLITE_OK && writer.set_value("mode", for_survival ? SURVIVAL : CREATIVE) == SQLITE_OK &&
            writer.run(("PRAGMA application_id = " + itos(CAIRN_FILE)).utf8().get_data()) == SQLITE_OK && writer.run(("PRAGMA user_version = " + itos(FORMAT)).utf8().get_data()) == SQLITE_OK &&
            writer.run("COMMIT") == SQLITE_OK;
    const String error = done ? String() : writer.explain();
    writer.close();
    return done ? open(path, game) : error;
}

String CairnSave::open(const String &path, const String &game) {
    ERR_FAIL_COND_V(thread.is_started(), "This world is already open.");
    const String error = start(path, game);
    if (error.is_empty()) return error;
    reader.close();
    writer.close();
    unlock();
    return error;
}
void CairnSave::unlock() {
    lock_file.close();
    if (!lock_path.is_empty()) DirAccess::remove_absolute(lock_path);
    lock_path = "";
}
String CairnSave::start(const String &path, const String &game) {
    // The system lets go of this lock when the game ends, however it ends.
    if (lock_file.open(path + ".lock", true) != SQLITE_OK) return lock_file.explain();
    if (lock_file.run("BEGIN EXCLUSIVE") != SQLITE_OK) return "This world is already open in another window.";
    lock_path = path + ".lock";
    if (writer.open(path, false) != SQLITE_OK) return writer.explain();
    if (writer.is_read_only()) return FORBIDDEN;
    if (const String refused = writer.refuse(); !refused.is_empty()) return refused;
    // Every handover is on the disk before it counts as written. It goes to a journal
    // first, and from there to its place whenever 4 MB have come together.
    if (writer.run("PRAGMA journal_mode = WAL") != SQLITE_OK || writer.run("PRAGMA synchronous = FULL") != SQLITE_OK || writer.run("PRAGMA wal_autocheckpoint = 256") != SQLITE_OK) return writer.explain();
    if (reader.open(path, false) != SQLITE_OK || reader.run("PRAGMA query_only = 1") != SQLITE_OK) return reader.explain();
    format = int(writer.text("PRAGMA user_version").to_int());
    seed = writer.get_value("seed").to_int();
    survival = writer.get_value("mode") == SURVIVAL;
    state = writer.get_value("state");
    generators = writer.get_value("generators");
    build_name = game;
    const String version = String::num_int64(cairn::GENERATOR_VERSION);
    const PackedStringArray versions = generators.split(",", false);
    has_older = versions.size() > (versions.has(version) ? 1 : 0);
    if (!versions.has(version)) generators += "," + version;
    for (int d = 0; d < cairn::DIMENSIONS; ++d) {
        changes[d] = std::make_shared<cairn::Changes>();
        worlds[d] = std::make_unique<cairn::World>(cairn::Dimension(d), uint32_t(seed), 8);
        worlds[d]->set_recall(recall(d));
    }
    finished = false;
    thread.start(run_thread, this);
    return "";
}

void CairnSave::finish() {
    std::lock_guard<std::mutex> lock(mutex);
    finishing = true;
    wake.notify_all();
}
void CairnSave::give_up() {
    std::lock_guard<std::mutex> lock(mutex);
    finishing = giving_up = true;
    wake.notify_all();
}
bool CairnSave::is_finished() const {
    std::lock_guard<std::mutex> lock(mutex);
    return finished;
}
bool CairnSave::is_busy() const {
    std::lock_guard<std::mutex> lock(mutex);
    return waiting || !queue.empty() || !backup.is_empty();
}
String CairnSave::get_error() const {
    std::lock_guard<std::mutex> lock(mutex);
    return error;
}
String CairnSave::take_notice() {
    std::lock_guard<std::mutex> lock(mutex);
    const String result = notice;
    notice = "";
    return result;
}

// ---- What the game asks for -----------------------------------------------

bool CairnSave::write(const String &player, const Dictionary &stores, const Dictionary &herds) {
    std::lock_guard<std::mutex> lock(mutex);
    if (finished || waiting) return false;
    const auto take = [](const Dictionary &from, std::unordered_map<int64_t, Bytes> &to) {
        to.clear();
        for (const Variant &id : from.keys()) {
            const CharString text = String(from[id]).utf8();
            to[int64_t(id)] = Bytes(text.get_data(), text.get_data() + text.length());
        }
    };
    take(stores, next_stores);
    take(herds, next_herds);
    for (const auto &c : changes) {
        std::lock_guard<std::mutex> held(c->mutex);
        c->writing.swap(c->fresh);
    }
    next_state = player;
    waiting = true;
    wake.notify_all();
    return true;
}
void CairnSave::back_up(const String &path) {
    std::lock_guard<std::mutex> lock(mutex);
    backup = path;
    wake.notify_all();
}

int64_t CairnSave::store_key(int dimension, Vector3i cell) {
    constexpr int half = 1 << 19;
    return int64_t(dimension) << 60 | int64_t(cell.y + half) << 40 | int64_t(cell.z + half) << 20 | int64_t(cell.x + half);
}
Dictionary CairnSave::read_stores(int dimension) {
    constexpr int half = 1 << 19, mask = (1 << 20) - 1;
    Dictionary result;
    std::lock_guard<std::mutex> reading(reader_mutex);
    // Files of earlier versions do not have the table before they are written to.
    if (reader.text("SELECT name FROM sqlite_master WHERE name = 'stores'").is_empty()) return result;
    Query query(reader.get("SELECT id, data FROM stores WHERE id >> 60 = ?"));
    query.bind(1, int64_t(dimension));
    int code;
    while ((code = query.step()) == SQLITE_ROW) {
        const int64_t id = query.number(0);
        const Bytes text = unsqueeze(static_cast<const uint8_t *>(sqlite3_column_blob(query.statement, 1)), sqlite3_column_bytes(query.statement, 1));
        if (!text.empty()) result[Vector3i(int(id & mask) - half, int(id >> 40 & mask) - half, int(id >> 20 & mask) - half)] = String::utf8(reinterpret_cast<const char *>(text.data()), int(text.size()));
        else {
            std::lock_guard<std::mutex> lock(mutex);
            notice = "What was in a chest or furnace of this world is damaged and lost.";
        }
    }
    if (code != SQLITE_DONE) {
        std::lock_guard<std::mutex> lock(mutex);
        notice = reader.explain();
    }
    return result;
}

int64_t CairnSave::herd_key(int dimension, Vector2i area) {
    constexpr int half = 1 << 19;
    return int64_t(dimension) << 60 | int64_t(area.y + half) << 20 | int64_t(area.x + half);
}
Dictionary CairnSave::read_herds(int dimension) {
    constexpr int half = 1 << 19, mask = (1 << 20) - 1;
    Dictionary result;
    std::lock_guard<std::mutex> reading(reader_mutex);
    if (reader.text("SELECT name FROM sqlite_master WHERE name = 'creatures'").is_empty()) return result;
    Query query(reader.get("SELECT id, data FROM creatures WHERE id >> 60 = ?"));
    query.bind(1, int64_t(dimension));
    int code;
    while ((code = query.step()) == SQLITE_ROW) {
        const int64_t id = query.number(0);
        // If one of them is damaged, others live there from now on.
        const Bytes text = unsqueeze(static_cast<const uint8_t *>(sqlite3_column_blob(query.statement, 1)), sqlite3_column_bytes(query.statement, 1));
        if (!text.empty()) result[Vector2i(int(id & mask) - half, int(id >> 20 & mask) - half)] = String::utf8(reinterpret_cast<const char *>(text.data()), int(text.size()));
    }
    if (code != SQLITE_DONE) {
        std::lock_guard<std::mutex> lock(mutex);
        notice = reader.explain();
    }
    return result;
}

void CairnSave::see(int64_t id) {
    std::lock_guard<std::mutex> lock(mutex);
    Known &column = known[id];
    if (finished || column.state != ABSENT) return;
    column.state = QUEUED;
    queue.push_back(id);
    wake.notify_all();
}
void CairnSave::discard(int64_t id) {
    std::lock_guard<std::mutex> lock(mutex);
    known[id] = Known();
    if (Slot &slot = slot_of(id); slot.id == id) slot = Slot();
    notice = REPAIRED;
}
bool CairnSave::is_edited(int64_t id, uint32_t cubes) const {
    std::lock_guard<std::mutex> lock(mutex);
    const auto found = known.find(id);
    return found != known.end() && (found->second.edited & cubes) != 0;
}

CairnSave::Found CairnSave::read(Database &from, int64_t id, bool &failed) {
    Query query(from.get("SELECT generator, edited, data FROM columns WHERE id = ?"));
    query.bind(1, id);
    const int code = query.step();
    failed = code != SQLITE_ROW && code != SQLITE_DONE;
    if (code != SQLITE_ROW) return nullptr;
    auto record = std::make_shared<Record>();
    record->generator = int(query.number(0));
    record->edited = uint32_t(query.number(1));
    record->bytes = unsqueeze(static_cast<const uint8_t *>(sqlite3_column_blob(query.statement, 2)), sqlite3_column_bytes(query.statement, 2));
    return record;
}
CairnSave::Found CairnSave::find(int64_t id) {
    while (true) {
        uint64_t before;
        {
            std::lock_guard<std::mutex> lock(mutex);
            const auto column = known.find(id);
            if (finished || (column != known.end() && column->second.state != STORED)) return nullptr;
            if (const Slot &slot = slot_of(id); slot.id == id) return slot.record;
            before = arrivals;
        }
        Found record;
        bool failed = false;
        String problem;
        {
            std::lock_guard<std::mutex> lock(reader_mutex);
            record = read(reader, id, failed);
            if (failed) problem = reader.explain();
        }
        std::lock_guard<std::mutex> lock(mutex);
        if (arrivals != before) continue; // This column may have been written just now.
        if (failed) {
            known[id].state = UNREADABLE; // Better not to write there at all.
            notice = problem;
        } else if (record == nullptr) known[id].state = ABSENT;
        else if (record->bytes.empty()) {
            known[id] = Known();
            notice = REPAIRED;
            record = nullptr;
        } else {
            known[id] = { STORED, record->edited };
            slot_of(id) = { id, record };
        }
        return record;
    }
}
cairn::Recall CairnSave::recall(int dimension) {
    if (!has_older) return {};
    auto held = std::make_shared<Found>();
    return [this, dimension, held](int square_x, int square_z) -> cairn::Memory {
        *held = find(key(dimension, square_x, square_z));
        if (*held == nullptr || (*held)->generator == cairn::GENERATOR_VERSION) return {};
        const Bytes &bytes = (*held)->bytes;
        const uint8_t *notes = cairn::find_notes(bytes);
        const size_t size = dimension == cairn::OVERWORLD ? cairn::SQUARE_NOTES : cairn::BIOME_NOTES;
        if (notes == nullptr || size_t(bytes.data() + bytes.size() - notes) != size) return {};
        return { (*held)->generator, notes };
    };
}

// ---- The thread that writes -----------------------------------------------

Bytes CairnSave::build(int64_t id) {
    constexpr int half = 1 << 19, mask = (1 << 20) - 1;
    return worlds[id >> 40]->write_column(int(id & mask) - half, int(id >> 20 & mask) - half);
}
bool CairnSave::store(int64_t id, const Record &record) {
    const Bytes data = squeeze(record.bytes);
    Query query(writer.get("INSERT INTO columns VALUES (?, ?, ?, ?) ON CONFLICT (id) DO UPDATE SET generator = excluded.generator, edited = excluded.edited, data = excluded.data"));
    query.bind(1, id);
    query.bind(2, int64_t(record.generator));
    query.bind(3, int64_t(record.edited));
    query.bind(4, data);
    return query.step() == SQLITE_DONE;
}

// What is written from here to the next "COMMIT" arrives as a whole or not at all.
int CairnSave::begin() {
    int code = writer.run("BEGIN IMMEDIATE");
    if (code == SQLITE_OK && format < 3) code = writer.run(STORES);
    if (code == SQLITE_OK && format < 5) code = writer.run(HERDS);
    return code != SQLITE_OK || format == FORMAT ? code : writer.run(("PRAGMA user_version = " + itos(FORMAT)).utf8().get_data());
}

// Everything that was handed over goes into the file together.
bool CairnSave::write_handover() {
    std::map<int64_t, std::vector<cairn::BlockChange>> columns;
    for (int d = 0; d < cairn::DIMENSIONS; ++d) changes[d]->writing.for_all([&](int x, int y, int z, uint16_t block) {
        const int column_x = cairn::floor_div(x, cairn::CUBE), column_z = cairn::floor_div(z, cairn::CUBE);
        columns[key(d, column_x, column_z)].push_back({ x - column_x * cairn::CUBE, y - cairn::extent_of(cairn::Dimension(d)).bottom, z - column_z * cairn::CUBE, block });
    });
    if (begin() != SQLITE_OK) return false;
    std::vector<std::pair<int64_t, Found>> written;
    for (const auto &[id, blocks] : columns) {
        bool failed = false;
        const Found before = read(writer, id, failed);
        if (failed) return false;
        auto after = std::make_shared<Record>();
        after->generator = cairn::GENERATOR_VERSION;
        if (before != nullptr) {
            after->generator = before->generator;
            after->edited = before->edited;
            after->bytes = cairn::change_column(before->bytes, blocks);
        }
        if (after->bytes.empty()) {
            // The file does not have this column yet, or what it has is damaged.
            after->generator = cairn::GENERATOR_VERSION;
            after->bytes = cairn::change_column(build(id), blocks);
        }
        for (const cairn::BlockChange &c : blocks) after->edited |= 1u << (c.y / cairn::CUBE);
        if (!store(id, *after)) return false;
        written.push_back({ id, after });
    }
    String player;
    std::unordered_map<int64_t, Bytes> stores, herds;
    {
        std::lock_guard<std::mutex> lock(mutex);
        player = next_state;
        stores = next_stores;
        herds = next_herds;
    }
    const auto write_texts = [this](const std::unordered_map<int64_t, Bytes> &texts, const char *remove, const char *replace) {
        for (const auto &[id, text] : texts) {
            const Bytes data = text.empty() ? Bytes() : squeeze(text);
            Query query(writer.get(text.empty() ? remove : replace));
            query.bind(1, id);
            if (!text.empty()) query.bind(2, data);
            if (query.step() != SQLITE_DONE) return false;
        }
        return true;
    };
    if (!write_texts(stores, "DELETE FROM stores WHERE id = ?", "INSERT OR REPLACE INTO stores VALUES (?, ?)")) return false;
    if (!write_texts(herds, "DELETE FROM creatures WHERE id = ?", "INSERT OR REPLACE INTO creatures VALUES (?, ?)")) return false;
    if (writer.set_value("state", player) != SQLITE_OK || writer.set_value("played", now()) != SQLITE_OK || writer.set_value("game", build_name) != SQLITE_OK ||
            writer.set_value("generators", generators) != SQLITE_OK || writer.run("COMMIT") != SQLITE_OK) return false;
    format = FORMAT;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (const auto &[id, record] : written) {
            known[id] = { STORED, record->edited };
            slot_of(id) = { id, record };
        }
        ++arrivals;
    }
    // Only now, when everybody finds them in the file, may the changes go.
    for (const auto &c : changes) {
        std::lock_guard<std::mutex> lock(c->mutex);
        c->writing.clear();
    }
    std::lock_guard<std::mutex> lock(mutex);
    state = player;
    waiting = false;
    return true;
}
// Some of the columns the player has seen for the first time.
bool CairnSave::write_queued() {
    std::vector<int64_t> batch;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (auto id = queue.begin(); id != queue.end() && batch.size() < BATCH; ++id) if (known[*id].state == QUEUED) batch.push_back(*id);
    }
    if (begin() != SQLITE_OK) return false;
    for (const int64_t id : batch) {
        Record record;
        record.generator = cairn::GENERATOR_VERSION;
        record.bytes = build(id);
        if (!store(id, record)) return false;
    }
    if (writer.set_value("generators", generators) != SQLITE_OK || writer.run("COMMIT") != SQLITE_OK) return false;
    format = FORMAT;
    std::lock_guard<std::mutex> lock(mutex);
    for (const int64_t id : batch) known[id].state = STORED;
    while (!queue.empty() && known[queue.front()].state != QUEUED) queue.pop_front();
    ++arrivals;
    return true;
}

bool CairnSave::copy_to(const String &path) {
    // An unfinished copy never bears the name of a finished one.
    const String part = path + ".part";
    DirAccess::remove_absolute(part);
    {
        Query query(writer.get("VACUUM INTO ?"));
        query.bind(1, part);
        if (query.step() == SQLITE_DONE) return DirAccess::rename_absolute(part, path) == OK;
    }
    DirAccess::remove_absolute(part);
    return false;
}

void CairnSave::run() {
    std::unique_lock<std::mutex> lock(mutex);
    while (true) {
        wake.wait(lock, [&] { return finishing || waiting || !queue.empty() || !backup.is_empty(); });
        if (giving_up || (!waiting && queue.empty() && backup.is_empty())) break;
        const String copy = backup;
        const bool handover = waiting;
        lock.unlock();
        const auto begun = std::chrono::steady_clock::now();
        const bool done = !copy.is_empty() ? copy_to(copy) : handover ? write_handover() : write_queued();
        const String problem = done ? String() : writer.explain();
        if (!done) writer.run("ROLLBACK");
        const auto took = std::chrono::steady_clock::now() - begun;
        lock.lock();
        if (copy.is_empty()) {
            // On a full disk a few changed blocks may still fit when new land does not.
            if (!done || !handover || queue.empty()) error = problem;
        } else {
            // One attempt has to do. The game goes on without a backup.
            backup = "";
            if (!done) notice = "No backup could be made. " + problem;
        }
        // Try again a little later. And leave the processor to the game half of the time.
        if (!done) wake.wait_for(lock, std::chrono::seconds(1), [&] { return giving_up; });
        else if (!finishing) wake.wait_for(lock, took, [&] { return waiting || finishing; });
    }
    lock.unlock();
    // Without other files beside it, the world can be copied by hand.
    {
        std::lock_guard<std::mutex> reading(reader_mutex);
        reader.close();
    }
    writer.run("PRAGMA journal_mode = DELETE");
    writer.close();
    unlock();
    lock.lock();
    finished = true;
    wake.notify_all();
}
