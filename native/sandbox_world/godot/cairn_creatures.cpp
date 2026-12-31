// The part of CairnWorld that has to do with creatures and with what flies through the air. The
// rules are in core/creatures.h, core/shots.h, core/herds.h and core/blast.h.
#include "cairn_land.h"
#include "cairn_world.h"
#include "engine_hooks.h"
#include "core/io/json.h"
#include "core/object/class_db.h"
#include <algorithm>

using cairn::Creature;
using cairn::Creatures;
using cairn::Herds;

void CairnWorld::bind_creatures() {
    ClassDB::bind_method(D_METHOD("set_hands", "hand", "other", "trading"), &CairnWorld::set_hands);
    ClassDB::bind_method(D_METHOD("take_offer", "number", "index"), &CairnWorld::take_offer);
    ClassDB::bind_method(D_METHOD("set_player", "position", "eyes_m", "view", "state"), &CairnWorld::set_player);
    ClassDB::bind_method(D_METHOD("set_darkness", "value"), &CairnWorld::set_darkness);
    ClassDB::bind_method(D_METHOD("get_darkness"), &CairnWorld::get_darkness);
    ClassDB::bind_method(D_METHOD("set_difficulty", "value"), &CairnWorld::set_difficulty);
    ClassDB::bind_method(D_METHOD("get_difficulty"), &CairnWorld::get_difficulty);
    ClassDB::bind_method(D_METHOD("set_populated", "value"), &CairnWorld::set_populated);
    ClassDB::bind_method(D_METHOD("is_populated"), &CairnWorld::is_populated);
    ClassDB::bind_method(D_METHOD("set_minds", "value"), &CairnWorld::set_minds);
    ClassDB::bind_method(D_METHOD("has_minds"), &CairnWorld::has_minds);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_creatures"), &CairnWorld::list_creatures);
    ClassDB::bind_static_method("CairnWorld", D_METHOD("list_parts"), &CairnWorld::list_parts);
    ClassDB::bind_method(D_METHOD("add_creature", "species", "position", "young"), &CairnWorld::add_creature, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("count_creatures", "species"), &CairnWorld::count_creatures, DEFVAL(-1));
    ClassDB::bind_method(D_METHOD("count_all", "species", "colour"), &CairnWorld::count_all);
    ClassDB::bind_method(D_METHOD("clear_creatures"), &CairnWorld::clear_creatures);
    ClassDB::bind_method(D_METHOD("find_creature", "from", "way"), &CairnWorld::find_creature);
    ClassDB::bind_method(D_METHOD("get_creature", "number"), &CairnWorld::get_creature);
    ClassDB::bind_method(D_METHOD("give_home", "number", "cell"), &CairnWorld::give_home);
    ClassDB::bind_method(D_METHOD("list_homes"), &CairnWorld::list_homes);
    ClassDB::bind_method(D_METHOD("strike", "terrain", "number", "item", "recovered", "how", "yaw"), &CairnWorld::strike);
    ClassDB::bind_method(D_METHOD("put_out_spark", "terrain", "from", "way"), &CairnWorld::put_out_spark);
    ClassDB::bind_method(D_METHOD("list_sparks"), &CairnWorld::list_sparks);
    ClassDB::bind_method(D_METHOD("use_on", "terrain", "number", "item"), &CairnWorld::use_on);
    ClassDB::bind_method(D_METHOD("shoot", "item", "from", "way", "own_speed", "speed", "critical"), &CairnWorld::shoot);
    ClassDB::bind_method(D_METHOD("find_arrows", "box"), &CairnWorld::find_arrows);
    ClassDB::bind_method(D_METHOD("take_arrow", "number"), &CairnWorld::take_arrow);
    ClassDB::bind_method(D_METHOD("take_attacks"), &CairnWorld::take_attacks);
    ClassDB::bind_method(D_METHOD("take_landings"), &CairnWorld::take_landings);
    ClassDB::bind_method(D_METHOD("send_eye", "from", "to"), &CairnWorld::send_eye);
    ClassDB::bind_method(D_METHOD("take_ruins"), &CairnWorld::take_ruins);
    ClassDB::bind_method(D_METHOD("blast", "terrain", "position", "power"), &CairnWorld::blast);
    ClassDB::bind_method(D_METHOD("take_noises"), &CairnWorld::take_noises);
    ClassDB::bind_method(D_METHOD("get_murmurs", "origin"), &CairnWorld::get_murmurs);
    ClassDB::bind_method(D_METHOD("sweep", "position"), &CairnWorld::sweep);
    ClassDB::bind_method(D_METHOD("is_crowded", "box", "hunters_only"), &CairnWorld::is_crowded, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("show_creatures", "origin", "eye", "ahead"), &CairnWorld::show_creatures);
    ClassDB::bind_method(D_METHOD("describe_creatures"), &CairnWorld::describe_creatures);
    ClassDB::bind_method(D_METHOD("resume_creatures", "rows"), &CairnWorld::resume_creatures);
    ClassDB::bind_method(D_METHOD("describe_shots"), &CairnWorld::describe_shots);
    ClassDB::bind_method(D_METHOD("resume_shots", "rows"), &CairnWorld::resume_shots);
    ClassDB::bind_method(D_METHOD("describe_herds"), &CairnWorld::describe_herds);
    ClassDB::bind_method(D_METHOD("keep_herds"), &CairnWorld::keep_herds);
    ClassDB::bind_method(D_METHOD("resume_herds", "areas"), &CairnWorld::resume_herds);
    ClassDB::bind_method(D_METHOD("leave_creatures"), &CairnWorld::leave_creatures);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "darkness"), "set_darkness", "get_darkness");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "difficulty"), "set_difficulty", "get_difficulty");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "populated"), "set_populated", "is_populated");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "minds"), "set_minds", "has_minds");
    BIND_ENUM_CONSTANT(IS_THERE);
    BIND_ENUM_CONSTANT(IS_PREY);
    BIND_ENUM_CONSTANT(SNEAKS);
    BIND_ENUM_CONSTANT(BLOCKS);
    BIND_ENUM_CONSTANT(HOW_FALLS);
    BIND_ENUM_CONSTANT(HOW_SPRINTS);
    BIND_ENUM_CONSTANT(HOW_STANDS);
    // What comes of a blow.
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "BLOW_HURT", Creatures::HURT);
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "BLOW_KILLED", Creatures::KILLED);
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "BLOW_STRONG", Creatures::WAS_STRONG);
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "BLOW_CRITICAL", Creatures::WAS_CRITICAL);
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "BLOW_SWEPT", Creatures::HAS_SWEPT);
    ClassDB::bind_integer_constant("CairnWorld", StringName(), "BLOW_SHOVED", Creatures::HAS_SHOVED);
    // What there is to hear.
    using cairn::Noise;
    static constexpr const char *NAMES[] = { "NOISE_SAYS", "NOISE_HURTS", "NOISE_DIES", "NOISE_STEPS", "NOISE_SHOOTS", "NOISE_HISSES", "NOISE_LAYS", "NOISE_FALLS", "NOISE_SPLASHES", "NOISE_GOES_OUT",
        "NOISE_BREAKS", "NOISE_STICKS", "NOISE_BURSTS", "NOISE_FIZZES", "NOISE_POPS", "NOISE_SWINGS", "NOISE_SCREAMS", "NOISE_VANISHES", "NOISE_SHATTERS", "NOISE_OPENS", "NOISE_SHUTS", "NOISE_FADES" };
    static_assert(std::size(NAMES) == size_t(Noise::COUNT));
    for (size_t n = 0; n < std::size(NAMES); ++n) ClassDB::bind_integer_constant("CairnWorld", StringName(), NAMES[n], int64_t(n));
}

Array CairnWorld::list_creatures() {
    Array result;
    for (const cairn::SpeciesType &t : cairn::SPECIES) {
        Dictionary d;
        d["name"] = t.name;
        d["hunts"] = t.hunts;
        d["health"] = t.health;
        d["wide"] = t.wide;
        d["high"] = t.high;
        result.push_back(d);
    }
    return result;
}
PackedFloat32Array CairnWorld::list_parts() {
    PackedFloat32Array result;
    for (int n = 0; n < cairn::PART_COUNT; ++n) for (const int number : { cairn::LAYOUT.left[n], cairn::LAYOUT.top[n], cairn::PARTS[n].wide + 64 * cairn::PARTS[n].high, cairn::PARTS[n].deep }) result.push_back(float(number));
    return result;
}

// ---- Their life -----------------------------------------------------------

void CairnWorld::set_player(Vector3 position, double eyes_m, Vector2 view, int state) {
    player.x = position.x;
    player.y = position.y;
    player.z = position.z;
    player.eyes = eyes_m;
    player.high = eyes_m < 1.4 ? 1.5 : cairn::BODY_HIGH;
    player.yaw = float(view.y);
    player.pitch = float(view.x);
    player.is_there = (state & IS_THERE) != 0;
    player.is_prey = (state & IS_PREY) != 0;
    player.sneaks = (state & SNEAKS) != 0;
    player.blocks = (state & BLOCKS) != 0;
}

cairn::Creatures::Stage CairnWorld::stage_for(Land &land) {
    const auto sees_sky = [this](int x, int y, int z) {
        std::lock_guard<std::mutex> lock(sky_mutex);
        const int16_t *open_from = skylines == nullptr ? nullptr : skylines->column(x, z);
        return open_from != nullptr && y >= *open_from;
    };
    const auto shoot_at = [this](const Creature &c, const double(&way)[3]) { shots.shoot_by(c, way, difficulty, dice); };
    const auto trample = [this, &land](int x, int y, int z) { if (land.set(x, y, z, cairn::SOIL)) physics->notice(land, x, y, z); };
    const auto ignite = [this, &land](int x, int y, int z) {
        const uint16_t below = land.get(x, y - 1, z), fire = below == cairn::SOUL_SAND || below == cairn::SOUL_SOIL ? cairn::SOUL_FIRE : cairn::FIRE;
        if (land.get(x, y, z) == cairn::AIR && cairn::Physics::is_held(land, x, y, z, fire) && land.set(x, y, z, fire)) physics->notice(land, x, y, z);
    };
    return { land, player, drops, chips, dice, land.bounds.position.y, darkness, difficulty, sees_sky, shoot_at, trample, ignite, attacks, bursts, noises };
}

void CairnWorld::live(Land &land) {
    Creatures::Stage stage = stage_for(land);
    if (!has_start && populated) {
        has_start = true;
        if (dimension == OVERWORLD) start = main_world->spawn();
    }
    const auto top = [this](int x, int z) {
        std::lock_guard<std::mutex> lock(sky_mutex);
        const int16_t *open_from = skylines == nullptr ? nullptr : skylines->column(x, z);
        return open_from == nullptr ? int(cairn::NO_SKY) : int(*open_from);
    };
    const auto light = [this, &land](int x, int y, int z) { const Vector2i l = light_at(land, Vector3i(x, y, z)); return std::array<int, 2>{ l.x, l.y }; };
    herds.is_open = populated;
    herds.tick(stage, creatures, { cairn::Dimension(dimension), world_seed, [this](int x, int y, int z) { return main_world->biome(x, y, z); }, top, light, start,
            [this](int square_x, int square_z) { return main_world->residents(square_x, square_z); }, [this](int x, int y, int z) { return main_world->is_fortress(x, y, z); } });
    figures.ticks += 1;
    creatures.tick(stage);
    shots.tick(stage, creatures);
    for (const std::array<double, 3> &at : shots.hatched) creatures.add(cairn::CHICKEN, at[0], at[1], at[2], dice).young = Creature::GROWS_FOR;
    shots.hatched.clear();
    // At most one TNT blast per tick, even for a large chain. Finish walking
    // the fuses before tear_open() is allowed to start another one.
    bool fired = false;
    for (size_t i = 0; i < physics->charges.size();) {
        auto &c = physics->charges[i];
        if (!cairn::Physics::advance_charge(land, c)) { ++i; continue; }
        if (c.left == cairn::Physics::FUSE_TICKS) noises.note(cairn::Noise::HISSES, cairn::AIR, c.x + 0.5, c.y, c.z + 0.5);
        if (c.left % 4 == 0) chips.smoke(c.x + 0.5, c.y + 1, c.z + 0.5, 0.2, 0.3, 12, 12, 1, dice);
        if (c.left > 1 || fired) { if (c.left > 1) --c.left; ++i; continue; }
        bursts.push_back({ c.x + 0.5, c.y + 0.0625, c.z + 0.5, 4, cairn::Harm::DETONATION });
        physics->charges.erase(physics->charges.begin() + i);
        fired = true;
    }
    break_out(land);
    const std::vector<cairn::Burst> now = std::move(bursts);
    bursts.clear();
    for (const cairn::Burst &b : now) tear_open(land, b);
    for (const cairn::Physics::Cell &c : physics->fizzes) noises.note(cairn::Noise::FIZZES, cairn::LAVA, c.x + 0.5, c.y + 0.5, c.z + 0.5);
    physics->fizzes.clear();
    if (!player.is_there) return;
    const auto get = [&land](int x, int y, int z) { const uint16_t b = land.get(x, y, z); return b == Land::UNKNOWN ? uint16_t(cairn::AIR) : b; };
    murmurs.listen(get, player.x, player.y + player.eyes, player.z, noises);
    for (const std::array<int, 3> &film : murmurs.films) if (dice.roll(8) == 0) chips.drift(film[0] + 0.5, film[1] + 0.5, film[2] + 0.5, dice);
    murmurs.films.clear();
}

// Everybody near is hurt first, and then the blocks go. What is in chests and furnaces is for
// the game to spill (see take_ruins).
void CairnWorld::tear_open(Land &land, const cairn::Burst &at) {
    noises.note(cairn::Noise::BURSTS, cairn::AIR, at.x, at.y, at.z, at.power);
    Creatures::Stage stage = stage_for(land);
    cairn::Blast::strike(stage, creatures, at);
    const std::vector<cairn::Blast::Cell> cells = cairn::Blast::find(land, at, dice);
    Land patient(*this, land.terrain, true);
    const Vector2i light = light_at(land, Vector3i(int(Math::floor(at.x)), int(Math::floor(at.y + 0.5)), int(Math::floor(at.z))));
    for (const cairn::Blast::Cell &c : cells) {
        if (c.block == cairn::TNT) {
            physics->prime(patient, c.x, c.y, c.z, 10 + dice.roll(21));
            continue;
        }
        if (!patient.set(c.x, c.y, c.z, cairn::AIR)) continue;
        if (cairn::is_furnace(c.block) || cairn::is_chest(c.block) || cairn::is_loot(c.block)) ruins.push_back({ Vector3i(c.x, c.y, c.z), c.block });
        if (cairn::is_infested(c.block)) let_out(Vector3i(c.x, c.y, c.z));
        // Of all that would be left, only so much is.
        cairn::harvest(c.block, cairn::BLOCKS[c.block].grade == cairn::Grade::ANY ? uint16_t(cairn::AIR) : uint16_t(cairn::DIAMOND_PICKAXE), dice, [&](uint16_t item, int count) {
            int left = 0;
            for (int n = 0; n < count; ++n) left += (at.by == cairn::Harm::DETONATION || dice.roll(1000) < int(1000 / at.power)) ? 1 : 0;
            if (left > 0) drops.pop({ item, left, 0 }, c.x, c.y, c.z, dice);
        });
    }
    for (const cairn::Blast::Cell &c : cells) physics->notice(patient, c.x, c.y, c.z);
    for (cairn::Drops::Drop &d : drops.all) if (d.light_age < LIGHT_LASTS && Vector3(d.x - at.x, d.y - at.y, d.z - at.z).length() < 8) d.light_age = LIGHT_LASTS;
    chips.blast(at.x, at.y + 0.5, at.z, at.power, uint8_t(MAX(light.x, 4)), uint8_t(MAX(light.y, 8)), dice);
}
void CairnWorld::blast(Object *object, Vector3 position, double power) {
    zylann::voxel::VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL(terrain);
    Land land(*this, *terrain);
    tear_open(land, { position.x, position.y, position.z, float(power), cairn::Harm::BLAST });
}

void CairnWorld::let_out(Vector3i cell) {
    if (difficulty == cairn::PEACEFUL || creatures.all.size() >= Creatures::MOST) return;
    const Creature &c = creatures.add(cairn::SILVERFISH, cell.x + 0.5, cell.y, cell.z + 0.5, dice);
    chips.smoke(c.x, c.y + 0.2, c.z, 0.5, 0.4, 8, 8, 6, dice);
}
void CairnWorld::break_out(Land &land) {
    const std::vector<std::array<int, 3>> cells = std::move(creatures.woken);
    creatures.woken.clear();
    for (const auto &[x, y, z] : cells) {
        const Vector3i at(x, y, z);
        const uint16_t block = land.get(x, y, z);
        if (block >= cairn::BLOCK_COUNT || !cairn::is_infested(block) || !land.set(x, y, z, cairn::AIR)) continue;
        physics->notice(land, x, y, z);
        chips.burst(block, x, y, z, look_at(land, at, block), dice);
        noises.note(cairn::Noise::BREAKS, block, x + 0.5, y + 0.5, z + 0.5);
        let_out(at);
    }
}

// How light it is around one of them. Under the open sky by day nobody has to look for that.
void CairnWorld::tend_creatures(Land &land) {
    constexpr int LASTS = 60;
    for (cairn::Shots::Shot &shot : shots.all) if (!shot.is_lit) {
        const Vector2i light = light_at(land, Vector3i(int(Math::floor(shot.x)), int(Math::floor(shot.y)), int(Math::floor(shot.z))));
        shot.sun = uint8_t(light.x);
        shot.lamp = uint8_t(light.y);
        shot.is_lit = true;
        return;
    }
    Creature *oldest = nullptr;
    for (Creature &c : creatures.all) {
        c.light_age += std::floor(c.x) != std::floor(c.before.x) || std::floor(c.y) != std::floor(c.before.y) || std::floor(c.z) != std::floor(c.before.z) ? 6 : 1;
        if (oldest == nullptr || c.light_age > oldest->light_age) oldest = &c;
    }
    if (oldest == nullptr || oldest->light_age < LASTS) return;
    oldest->light_age = 0;
    const Vector3i at(int(Math::floor(oldest->x)), int(Math::floor(oldest->y + MIN(oldest->eyes(), 1.0))), int(Math::floor(oldest->z)));
    if (darkness < 4) {
        std::lock_guard<std::mutex> lock(sky_mutex);
        const int16_t *open_from = skylines == nullptr ? nullptr : skylines->column(at.x, at.z);
        if (open_from != nullptr && at.y >= *open_from) { oldest->sun = 15; oldest->lamp = 0; return; }
    }
    const Vector2i light = light_at(land, at);
    oldest->sun = uint8_t(light.x);
    oldest->lamp = uint8_t(light.y);
}

// ---- The player among them ------------------------------------------------

int64_t CairnWorld::add_creature(int species, Vector3 position, bool young) {
    ERR_FAIL_INDEX_V(species, int(cairn::SPECIES_COUNT), 0);
    Creature &c = creatures.add(cairn::Species(species), position.x, position.y, position.z, dice);
    if (young) c.young = c.type().hunts ? Herds::NEVER_GROWS : Creature::GROWS_FOR;
    return c.number;
}
int64_t CairnWorld::count_creatures(int species) const {
    return std::count_if(creatures.all.begin(), creatures.all.end(), [species](const Creature &c) { return species < 0 || c.species == species; });
}
int64_t CairnWorld::count_all(int species, int colour) const {
    const auto is_one = [&](const Creature &c) { return c.species == species && c.colour == colour && c.dying == 0; };
    int64_t count = std::count_if(creatures.all.begin(), creatures.all.end(), is_one);
    for (const auto &[id, area] : herds.areas) count += std::count_if(area.asleep.begin(), area.asleep.end(), is_one);
    return count;
}
void CairnWorld::clear_creatures() {
    creatures.all.clear();
    shots.all.clear();
    attacks.clear();
    for (auto &[id, area] : herds.areas) if (!area.asleep.empty()) { area.asleep.clear(); herds.note(id); }
}
PackedFloat64Array CairnWorld::find_creature(Vector3 from, Vector3 way) const {
    const double at[3] = { from.x, from.y, from.z }, along[3] = { way.x, way.y, way.z };
    double least = 1;
    uint32_t number = 0;
    int side = 0;
    for (const Creature &c : creatures.all) {
        if (c.dying > 0) continue;
        const double share = cairn::enters(c.box(), at, along, side);
        if (share <= least) { least = share; number = c.number; }
    }
    if (number == 0) return PackedFloat64Array();
    return PackedFloat64Array({ double(number), least });
}
Dictionary CairnWorld::get_creature(int64_t number) const {
    Dictionary d;
    const Creature *c = const_cast<Creatures &>(creatures).find(uint32_t(number));
    if (c == nullptr) return d;
    d["species"] = int(c->species);
    d["position"] = Vector3(c->x, c->y, c->z);
    d["speed"] = Vector3(c->speed[0], c->speed[1], c->speed[2]);
    d["health"] = c->health;
    d["high"] = c->high();
    d["colour"] = c->colour;
    d["shorn"] = c->shorn;
    d["young"] = c->young > 0;
    d["court"] = c->court;
    d["cooldown"] = c->cooldown;
    if (c->species == cairn::VILLAGER && !c->dying && !c->young && !c->scared && !c->burns) {
        const auto &trade = cairn::Stock::trade(c->colour);
        d["trade"] = trade.name;
        Array offers;
        for (int i = 0; i < cairn::Stock::OFFERS; ++i) {
            const auto &o = trade.offers[i];
            offers.push_back(varray(o.takes, o.cost, o.gives, o.amount, o.limit - c->stock.sold[i]));
        }
        d["offers"] = offers;
    }
    d["angry"] = c->angry;
    d["burns"] = c->burns;
    d["dying"] = c->dying;
    d["fuse"] = c->fuse;
    d["light"] = Vector2i(c->sun, c->lamp);
    if (c->has_home) d["home"] = Vector3i(c->home[0], c->home[1], c->home[2]);
    return d;
}
void CairnWorld::give_home(int64_t number, Vector3i cell) {
    Creature *c = creatures.find(uint32_t(number));
    if (c == nullptr) return;
    c->has_home = true;
    for (int a = 0; a < 3; ++a) c->home[a] = cell[a];
}
Array CairnWorld::list_homes() const {
    Array found;
    const auto note = [&](const Creature &c) { if (c.has_home && c.dying == 0) found.push_back(Vector3i(c.home[0], c.home[1], c.home[2])); };
    for (const Creature &c : creatures.all) note(c);
    for (const auto &[id, area] : herds.areas) for (const Creature &c : area.asleep) note(c);
    found.sort();
    return found;
}
int CairnWorld::strike(Object *object, int64_t number, int item, double recovered, int how, double yaw) {
    zylann::voxel::VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, 0);
    Land land(*this, *terrain);
    Creatures::Stage stage = stage_for(land);
    return creatures.strike(stage, uint32_t(number), { uint16_t(item), float(recovered), (how & HOW_FALLS) != 0, (how & HOW_SPRINTS) != 0, (how & HOW_STANDS) != 0 }, float(yaw));
}
bool CairnWorld::put_out_spark(Object *object, Vector3 from, Vector3 way) {
    zylann::voxel::VoxelTerrain *terrain = to_terrain(object, this);
    ERR_FAIL_NULL_V(terrain, false);
    Land land(*this, *terrain);
    Creatures::Stage stage = stage_for(land);
    return shots.put_out(stage, { from.x, from.y, from.z }, { way.x, way.y, way.z });
}
PackedVector3Array CairnWorld::list_sparks() const {
    PackedVector3Array found;
    for (const cairn::Shots::Shot &shot : shots.all) if (shot.item == cairn::SPARK) found.push_back(Vector3(shot.x, shot.y, shot.z));
    return found;
}
bool CairnWorld::take_offer(int64_t number, int index) {
    Creature *c = creatures.find(uint32_t(number));
    if (!c || c->species != cairn::VILLAGER || c->dying || c->young || c->scared || c->burns || !player.is_there) return false;
    const double dx = c->x - player.x, dy = c->y - player.y, dz = c->z - player.z;
    return dx * dx + dy * dy + dz * dz <= 25 && c->stock.take(c->colour, index);
}
int CairnWorld::use_on(Object *object, int64_t number, int item) {
    zylann::voxel::VoxelTerrain *terrain = to_terrain(object, this);
    Creature *c = creatures.find(uint32_t(number));
    if (terrain == nullptr || c == nullptr || c->dying > 0) return 0;
    if (const int fed = Creatures::feed(*c, uint16_t(item)); fed != 0) {
        if (fed > 0) chips.hearts(c->x, c->y + c->high(), c->z, fed == 3 ? 5 : 2, dice);
        return fed;
    }
    if (c->species == cairn::COW && item == cairn::BUCKET && c->young == 0) return cairn::MILK_BUCKET;
    if (c->species == cairn::SMOULDER && cairn::tool_of(uint16_t(item)) == cairn::Tool::LIGHTER) { c->lit = true; return 1; }
    if (c->species != cairn::SHEEP || c->shorn) return 0;
    if (cairn::tool_of(uint16_t(item)) == cairn::Tool::SHEARS && c->young == 0) {
        c->shorn = true;
        const auto about = [this](double middle, double reach) { return middle + reach * (dice.roll(2001) - 1000) / 1000.0; };
        for (int n = 1 + dice.roll(3); n > 0; --n) drops.add({ uint16_t(cairn::WHITE_WOOL + c->colour), 1, 0 }, c->x, c->y + 1, c->z, about(0, 0.1), about(0.05, 0.05), about(0, 0.1), cairn::Drops::POPS).light_age = LIGHT_LASTS;
        return 1;
    }
    const int colour = item - cairn::WHITE_DYE;
    if (colour < 0 || colour >= cairn::COLOURS || colour == c->colour) return 0;
    c->colour = uint8_t(colour);
    return 2;
}
void CairnWorld::shoot(int item, Vector3 from, Vector3 way, Vector3 own_speed, double speed, bool critical) {
    ERR_FAIL_COND(!cairn::is_item(uint16_t(item)));
    const double at[3] = { from.x, from.y, from.z }, along[3] = { way.x, way.y, way.z };
    cairn::Shots::Shot &shot = shots.shoot(uint16_t(item), at, along, speed, 1, item == cairn::ARROW ? cairn::ARROW_POINTS : 0, critical, true, 0, dice);
    for (int a = 0; a < 3; ++a) shot.speed[a] += own_speed[a];
}
PackedInt64Array CairnWorld::find_arrows(AABB box) const {
    PackedInt64Array found;
    const Vector3 end = box.get_end();
    shots.find({ { box.position.x, box.position.y, box.position.z }, { end.x, end.y, end.z } }, [&](const cairn::Shots::Shot &shot) { found.push_back(shot.number); });
    return found;
}
Array CairnWorld::take_attacks() {
    Array result;
    for (const cairn::Attack &a : attacks) result.push_back(varray(int(a.by), a.points, Vector3(a.from[0], a.from[1], a.from[2]), Vector3(a.push[0], a.push[1], a.push[2]), a.blocked, a.poison, a.withers, a.burns, a.lifts));
    attacks.clear();
    return result;
}
PackedVector3Array CairnWorld::take_landings() {
    PackedVector3Array result;
    for (const std::array<double, 3> &at : shots.landed) result.push_back(Vector3(at[0], at[1], at[2]));
    shots.landed.clear();
    return result;
}
void CairnWorld::send_eye(Vector3 from, Vector3 to) { shots.send({ from.x, from.y, from.z }, { to.x, to.y, to.z }, dice); }
Array CairnWorld::take_ruins() {
    Array result;
    for (const Ruin &r : ruins) result.push_back(varray(r.cell, r.block));
    ruins.clear();
    return result;
}
Array CairnWorld::take_noises() {
    Array result;
    for (const cairn::Noises::Note &n : noises.all) result.push_back(varray(int(n.what), n.kind, n.onto, n.young, Vector3(n.x, n.y, n.z), n.strength));
    noises.all.clear();
    return result;
}
PackedFloat32Array CairnWorld::get_murmurs(Vector3i origin) const {
    PackedFloat32Array result;
    for (const cairn::Murmurs::Murmur &m : murmurs.heard) for (const double number : { double(m.loud), m.x - origin.x, m.y - origin.y, m.z - origin.z }) result.push_back(float(number));
    return result;
}
bool CairnWorld::is_crowded(AABB box, bool hunters_only) const {
    const Vector3 end = box.get_end();
    const cairn::Box around{ { box.position.x, box.position.y, box.position.z }, { end.x, end.y, end.z } };
    return std::any_of(creatures.all.begin(), creatures.all.end(), [&](const Creature &c) { return c.dying == 0 && (!hunters_only || c.type().hunts) && cairn::overlap(around, c.box()); });
}

PackedFloat32Array CairnWorld::show_creatures(Vector3i origin, Vector3 eye, Vector3 ahead) {
    figures.rows.clear();
    const cairn::Figures::View view{ { double(origin.x), double(origin.y), double(origin.z) }, { eye.x, eye.y, eye.z }, { ahead.x, ahead.y, ahead.z }, CLAMP(clock, 0.0, 1.0) };
    for (const Creature &c : creatures.all) figures.show(c, view);
    for (const cairn::Shots::Shot &shot : shots.all) if (Vector3(shot.x, shot.y, shot.z).distance_squared_to(eye) < DROPS_SHOW_M * DROPS_SHOW_M * 4) figures.show(shot, view);
    PackedFloat32Array result;
    result.resize(int64_t(figures.rows.size()));
    std::copy(figures.rows.begin(), figures.rows.end(), result.ptrw());
    return result;
}

// ---- For the file ---------------------------------------------------------

namespace {
int64_t parts_of(double value, int parts) { return int64_t(Math::round(value * parts)); }
// Places are written in thousandths and the rest in hundredths, which keeps the text short.
Array pack(const Creature &c) {
    Array row{ int(c.species), parts_of(c.x, 1000), parts_of(c.y, 1000), parts_of(c.z, 1000), parts_of(cairn::turned(c.body), 100), parts_of(c.health, 100), c.young, c.colour, c.shorn ? 1 : 0, c.burns, c.egg_in, c.air };
    if (c.has_home) for (const int at : c.home) row.push_back(at);
    // Format 11. A nested tail cannot be mistaken for the old three home coordinates.
    if (c.court || c.cooldown || c.stock.left) {
        Array state{ c.court, c.cooldown, c.stock.left };
        for (int n : c.stock.sold) state.push_back(n);
        row.push_back(state);
    }
    return row;
}
// False if it makes no sense.
bool unpack(const Array &row, Creature &c) {
    if (row.size() < 12 || int(row[0]) < 0 || int(row[0]) >= cairn::SPECIES_COUNT) return false;
    c.species = cairn::Species(int(row[0]));
    c.x = double(row[1]) / 1000;
    c.y = double(row[2]) / 1000;
    c.z = double(row[3]) / 1000;
    c.yaw = c.body = c.head = float(double(row[4]) / 100);
    c.health = CLAMP(float(double(row[5]) / 100), 0.5f, cairn::SPECIES[c.species].health);
    c.young = MAX(int(row[6]), 0);
    c.colour = uint8_t(CLAMP(int(row[7]), 0, cairn::COLOURS - 1));
    c.shorn = int(row[8]) != 0;
    c.burns = MAX(int(row[9]), 0);
    c.egg_in = MAX(int(row[10]), 1);
    c.air = CLAMP(int(row[11]), 0, cairn::Life::BREATH);
    const bool extra = row.size() > 12 && row[row.size() - 1].get_type() == Variant::ARRAY;
    c.has_home = row.size() - int(extra) >= 15;
    if (extra) {
        const Array state = row[row.size() - 1];
        if (state.size() != 3 + cairn::Stock::OFFERS) return false;
        c.cooldown = CLAMP(int(state[1]), 0, Creature::RESTS_FOR);
        if (c.species <= cairn::CHICKEN && !c.cooldown && !c.young) c.court = CLAMP(int(state[0]), 0, Creature::COURTS_FOR);
        c.stock.left = CLAMP(int(state[2]), 0, cairn::Stock::REFILL);
        if (c.stock.left) for (int i = 0; i < cairn::Stock::OFFERS; ++i)
            c.stock.sold[i] = CLAMP(int(state[i + 3]), 0, cairn::Stock::trade(c.colour).offers[i].limit);
    }
    if (c.has_home) for (int a = 0; a < 3; ++a) c.home[a] = int(row[12 + a]);
    return true;
}
} // namespace

Array CairnWorld::describe_creatures() const {
    Array rows;
    for (const Creature &c : creatures.all) if (c.dying == 0) rows.push_back(pack(c));
    return rows;
}
void CairnWorld::resume_creatures(const Array &rows) {
    for (const Variant &row : rows) {
        Creature c;
        ERR_CONTINUE(!unpack(row, c));
        if (creatures.all.size() < Creatures::MOST) creatures.join(std::move(c));
    }
}
// Whatever the player would miss: arrows, pearls and eyes. What is only in the air for a moment and
// belongs to nobody any more does not matter.
Array CairnWorld::describe_shots() const {
    Array rows;
    for (const cairn::Shots::Shot &shot : shots.all) {
        if (shot.item != cairn::ARROW && shot.item != cairn::ENDER_PEARL && shot.item != cairn::EYE_OF_ENDER) continue;
        Array row{ shot.item, parts_of(shot.x, 1000), parts_of(shot.y, 1000), parts_of(shot.z, 1000), parts_of(shot.speed[0], 1000), parts_of(shot.speed[1], 1000), parts_of(shot.speed[2], 1000),
            shot.by_player ? 1 : 0, shot.stuck ? 1 : 0, shot.in, shot.cell[0], shot.cell[1], shot.cell[2], shot.age, parts_of(shot.yaw, 100), parts_of(shot.pitch, 100) };
        if (shot.item == cairn::EYE_OF_ENDER) { for (const double aim : shot.aim) row.push_back(parts_of(aim, 1000)); row.push_back(shot.lasts ? 1 : 0); }
        rows.push_back(row);
    }
    return rows;
}
void CairnWorld::resume_shots(const Array &rows) {
    for (const Variant &each : rows) {
        const Array row = each;
        const uint16_t item = row.is_empty() ? uint16_t(0) : uint16_t(int(row[0]));
        const bool is_eye = item == cairn::EYE_OF_ENDER;
        ERR_CONTINUE(row.size() != (is_eye ? 20 : 16) || !(is_eye || item == cairn::ARROW || item == cairn::ENDER_PEARL));
        const double at[3] = { double(row[1]) / 1000, double(row[2]) / 1000, double(row[3]) / 1000 }, speed[3] = { double(row[4]) / 1000, double(row[5]) / 1000, double(row[6]) / 1000 };
        cairn::Shots::Shot &shot = shots.add(item, at, speed, item == cairn::ARROW ? cairn::ARROW_POINTS : 0, false, int(row[7]) != 0, 0);
        shot.stuck = int(row[8]) != 0;
        shot.in = uint16_t(int(row[9]));
        for (int a = 0; a < 3; ++a) shot.cell[a] = int(row[10 + a]);
        shot.age = int(row[13]);
        shot.yaw = float(double(row[14]) / 100);
        shot.pitch = float(double(row[15]) / 100);
        if (!is_eye) continue;
        for (int a = 0; a < 3; ++a) shot.aim[a] = double(row[16 + a]) / 1000;
        shot.lasts = int(row[19]) != 0;
    }
}
Dictionary CairnWorld::describe_herds() const {
    Dictionary result;
    for (const int64_t id : herds.changed) {
        const auto found = herds.areas.find(id);
        if (found == herds.areas.end()) continue;
        Array rows;
        for (const Creature &c : found->second.asleep) rows.push_back(pack(c));
        Dictionary area;
        area["settled"] = found->second.settled;
        area["asleep"] = rows;
        result[Vector2i(int(int32_t(id & 0xFFFFFFFF)), int(id >> 32))] = JSON::stringify(area);
    }
    return result;
}
void CairnWorld::resume_herds(const Dictionary &areas) {
    for (const Variant &key : areas.keys()) {
        const Vector2i at = key;
        const Dictionary about = JSON::parse_string(areas[key]);
        Herds::Area &area = herds.areas[Herds::key(at.x, at.y)];
        area.settled = uint16_t(int(about.get("settled", 0)));
        for (const Variant &row : Array(about.get("asleep", Array()))) {
            Creature c;
            ERR_CONTINUE(!unpack(row, c));
            area.asleep.push_back(std::move(c));
        }
    }
}
void CairnWorld::leave_creatures() {
    herds.put_to_sleep(creatures);
    player.is_there = false;
    attacks.clear();
    // A pearl does not bring anybody back from another world.
    shots.all.erase(std::remove_if(shots.all.begin(), shots.all.end(), [](const cairn::Shots::Shot &shot) { return shot.item == cairn::ENDER_PEARL; }), shots.all.end());
    shots.landed.clear();
    noises.all.clear();
    murmurs.forget();
}
