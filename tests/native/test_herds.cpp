#include "../../native/sandbox_world/core/herds.h"
#include <cassert>
#include <iostream>
#include <map>
#include <memory>
#include <set>

using namespace cairn;

// A piece of a real world, with somebody in it. Blocks can be changed, and nobody moves unless asked to.
struct Land : Physics::Ground {
    World world;
    Creatures creatures;
    Herds herds;
    Drops drops;
    Chips chips;
    Dice dice;
    Player player;
    std::vector<Attack> attacks;
    std::vector<Burst> bursts;
    Noises noises;
    LightFinder finder;
    std::map<std::tuple<int, int, int>, std::vector<uint16_t>> cubes;
    struct Line { Skyline open_from; };
    std::map<std::pair<int, int>, Line> lines;
    int darkness = 11, difficulty = NORMAL;

    Land(uint32_t seed, Dimension dimension, Biome biome) : world(dimension, seed, 64), dice{ seed * 7 + 1 } {
        const Place p = world.arrive_in(biome, 0, 0);
        assert(p.found);
        stand(p.x + 0.5, p.y, p.z + 0.5);
        player.is_there = true;
    }
    Land(uint32_t seed, StructureKind kind) : world(dimension_of(kind), seed, 64), dice{ seed * 7 + 1 } {
        const Place p = world.arrive_at(kind, 0, 0);
        assert(p.found);
        stand(p.x + 0.5, p.y, p.z + 0.5);
        player.is_there = true;
    }
    void stand(double x, double y, double z) { player.x = x; player.y = y; player.z = z; }
    std::vector<uint16_t> &cube(int a, int b, int c) {
        auto &found = cubes[{ a, b, c }];
        if (found.empty()) {
            found.assign(4096, AIR);
            world.build({ a * 16, b * 16, c * 16, 16, 16, 16, found.data() });
        }
        return found;
    }
    // Only what is as near as in the game is loaded.
    uint16_t get(int x, int y, int z) override {
        if (std::abs(x - player.x) > 100 || std::abs(z - player.z) > 100) return UNKNOWN;
        if (y < WORLD_BOTTOM || y >= WORLD_TOP) return AIR;
        const int a = floor_div(x, 16), b = floor_div(y, 16), c = floor_div(z, 16);
        return cube(a, b, c)[size_t(y - b * 16 + 16 * (x - a * 16 + 16 * (z - c * 16)))];
    }
    bool set(int x, int y, int z, uint16_t block) override {
        const int a = floor_div(x, 16), b = floor_div(y, 16), c = floor_div(z, 16);
        cube(a, b, c)[size_t(y - b * 16 + 16 * (x - a * 16 + 16 * (z - c * 16)))] = block;
        return true;
    }
    int top(int x, int z) {
        if (world.dimension != OVERWORLD) return NO_SKY;
        const int a = floor_div(x, 16), c = floor_div(z, 16);
        const auto [found, is_new] = lines.try_emplace({ a, c });
        if (is_new) world.skyline(a, c, found->second.open_from);
        return found->second.open_from[size_t((x & 15) + 16 * (z & 15))];
    }
    std::array<int, 2> light(int x, int y, int z) {
        return finder.find([&](int i, int j, int k) { return get(i, j, k); }, [&](int i, int j, int k) { return j >= top(i, k); }, x, y, z);
    }
    Creatures::Stage stage() { return { *this, player, drops, chips, dice, WORLD_BOTTOM, darkness, difficulty, [this](int x, int y, int z) { return y >= top(x, z); }, [](const Creature &, const double (&)[3]) {}, [](int, int, int) {}, [](int, int, int) {}, attacks, bursts, noises }; }
    Herds::Country country() {
        return { Dimension(world.dimension), world.seed, [this](int x, int y, int z) { return world.biome(x, y, z); }, [this](int x, int z) { return top(x, z); }, [this](int x, int y, int z) { return light(x, y, z); }, {}, [this](int x, int z) { return world.residents(x, z); }, [this](int x, int y, int z) { return world.is_fortress(x, y, z); } };
    }
    // Lets time pass. Whoever is new has to be in a good place.
    void pass(int ticks) {
        Creatures::Stage s = stage();
        const Herds::Country land = country();
        std::set<uint32_t> known;
        for (const Creature &c : creatures.all) known.insert(c.number);
        for (int t = 0; t < ticks; ++t) {
            const size_t before = creatures.all.size();
            herds.tick(s, creatures, land);
            for (size_t i = 0; i < creatures.all.size(); ++i) {
                Creature &c = creatures.all[i];
                ++c.idle;
                if (!known.insert(c.number).second || is_waking) continue;
                const int x = int(std::floor(c.x)), y = int(std::floor(c.y)), z = int(std::floor(c.z));
                assert(before < 128 && (is_solid(get(x, y - 1, z)) || may_be_near) && Paths::is_free(get(x, y, z)) && !is_water(get(x, y, z)));
                const double away = std::hypot(c.x - player.x, std::hypot(c.y - player.y, c.z - player.z));
                if (c.type().hunts) {
                    ++hunters;
                    const std::array<int, 2> l = light(x, y, z);
                    assert((away >= Herds::KEEPS_OFF || may_be_near) && away <= Herds::WAKES + 1 && l[1] <= (c.species == BLAZE ? 11 : world.dimension == NETHER ? 7 : 0) && (world.dimension == NETHER || l[0] - darkness <= 7));
                } else assert(c.has_home || get(x, y - 1, z) == TURF || lives_here(x, z));
            }
        }
    }
    // Whether it is one of the animals of a village.
    bool lives_here(int x, int z) {
        for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) for (const Resident &r : world.residents(floor_div(x, 16) + i, floor_div(z, 16) + k))
            if (std::abs(r.x - x) <= 2 && std::abs(r.z - z) <= 2) return true;
        return false;
    }
    // Everybody does what they want to.
    void live(int ticks) {
        const Herds::Country land = country();
        for (int t = 0; t < ticks; ++t) {
            Creatures::Stage s = stage();
            herds.tick(s, creatures, land);
            creatures.tick(s);
            noises.all.clear();
        }
    }
    size_t count(bool hunts) const { return creatures.count(hunts); }
    int hunters = 0; // So many have come so far.
    bool is_waking = false, may_be_near = false; // Those out of a cage may come near by and in the air.
};

static void check_animals() {
    Land land(738, OVERWORLD, PLAINS);
    land.darkness = 0;
    land.pass(600);
    // Every tenth square of the plains has a herd of about four.
    const size_t first = land.count(false);
    assert(first >= 8 && first < 110);
    assert(land.count(true) <= size_t(Herds::MOST_HUNTERS));
    // The land has its herds now. Whoever kills them all gets hardly any new ones.
    std::vector<Creature> &all = land.creatures.all;
    std::vector<Creature> herd = all;
    herd.erase(std::remove_if(herd.begin(), herd.end(), [](const Creature &c) { return c.type().hunts; }), herd.end());
    all.clear();
    land.difficulty = PEACEFUL;
    land.pass(1000);
    assert(land.count(false) <= size_t(Herds::MOST_NEW_ANIMALS) + 4 && land.count(true) == 0);

    // Far away they fall asleep, and they are all there again when the player comes back.
    all = herd;
    land.herds.changed.clear();
    const Player here = land.player;
    land.stand(here.x + 400, here.y, here.z);
    land.is_waking = true;
    land.pass(60);
    size_t asleep = 0;
    for (const auto &[id, area] : land.herds.areas) asleep += area.asleep.size();
    assert(asleep == herd.size() && !land.herds.changed.empty());
    land.herds.changed.clear();
    land.stand(here.x, here.y, here.z);
    land.pass(60);
    // Those near enough are awake, and the others sleep on, each of them once.
    size_t back = 0;
    for (const Creature &c : herd) {
        const auto is_it = [&](const Creature &other) { return other.species == c.species && other.x == c.x && other.z == c.z && other.colour == c.colour && other.young == c.young; };
        const long awake = std::count_if(all.begin(), all.end(), is_it);
        long sleeping = 0;
        for (const auto &[id, area] : land.herds.areas) sleeping += std::count_if(area.asleep.begin(), area.asleep.end(), is_it);
        const bool is_near = std::hypot(c.x - here.x, c.z - here.z) <= Herds::WAKES;
        assert(awake == (is_near ? 1 : 0) && sleeping == (is_near ? 0 : 1));
        back += size_t(awake);
    }
    std::cout << herd.size() << " animals on the plains, " << back << " of them met again" << std::endl;
    assert(back > 0 && !land.herds.changed.empty());
    // Where nobody new comes, the old ones still wake up.
    land.herds.is_open = false;
    land.herds.put_to_sleep(land.creatures);
    land.pass(60);
    assert(land.count(false) == back);
    // Somebody who goes through a gate leaves nobody behind who lives on.
    land.herds.put_to_sleep(land.creatures);
    assert(land.creatures.all.empty());
}

static void check_hunters() {
    Land land(99, OVERWORLD, PLAINS);
    // At night they come, all four kinds, but never too many.
    land.pass(1500);
    std::map<int, int> kinds;
    for (const Creature &c : land.creatures.all) if (c.type().hunts) ++kinds[c.species];
    std::cout << land.count(true) << " monsters at night, of " << kinds.size() << " kinds" << std::endl;
    assert(land.count(true) >= 12 && land.count(true) <= size_t(Herds::MOST_HUNTERS) && kinds.size() >= 3);
    // In the open they go again after a while, and others come. By day only those in the dark stay the same.
    const int before = land.hunters;
    land.pass(4000);
    assert(land.hunters > before && land.count(true) <= size_t(Herds::MOST_HUNTERS));
    // A peaceful world has none.
    land.difficulty = PEACEFUL;
    land.pass(2);
    assert(land.count(true) == 0);
    land.pass(300);
    assert(land.count(true) == 0);

    // In a cave with torches nobody appears. Without them somebody does, by day too.
    for (const bool is_lit : { true, false }) {
        Land cave(5, OVERWORLD, PLAINS);
        cave.darkness = 0;
        const int x = int(std::floor(cave.player.x)), z = int(std::floor(cave.player.z)), floor = -20;
        cave.stand(x + 0.5, floor, z + 0.5);
        // Solid rock, and a wide hall in it.
        for (auto &[at, cells] : cave.cubes) (void)at, (void)cells;
        for (int i = -80; i <= 80; ++i) for (int k = -80; k <= 80; ++k) for (int y = WORLD_BOTTOM; y < 40; ++y) {
            const bool hall = std::abs(i) <= 40 && std::abs(k) <= 40 && y >= floor && y < floor + 3;
            cave.set(x + i, y, z + k, hall ? (is_lit && y == floor && i % 8 == 0 && k % 8 == 0 ? TORCH : AIR) : STONE);
        }
        cave.pass(1200);
        size_t inside = 0;
        for (const Creature &c : cave.creatures.all) inside += c.type().hunts && c.y < 30;
        assert(is_lit ? inside == 0 : inside >= 8);
    }
}

static void check_other_worlds() {
    Land valley(12, NETHER, SOUL_SAND_VALLEY);
    valley.pass(3000);
    std::cout << valley.count(true) << " skeletons in the soul sand valley" << std::endl;
    assert(valley.count(true) > 0 && valley.count(true) <= size_t(Herds::MOST_IN_THE_NETHER) && valley.count(false) == 0);
    for (const Creature &c : valley.creatures.all) assert(c.species == SKELETON);

    // The islands of the End belong to one kind alone.
    Land isles(12, THE_END, THE_END_BIOME);
    isles.pass(6000);
    std::cout << isles.count(true) << " walkers in the End" << std::endl;
    assert(isles.count(true) >= 8 && isles.count(true) <= size_t(Herds::MOST_IN_THE_END) + 3 && isles.count(false) == 0);
    for (const Creature &c : isles.creatures.all) assert(c.species == ENDER_WALKER);
}

// A fortress has guards of its own, and those of the land around it stay outside.
static void check_fortresses() {
    std::map<int, int> kinds;
    int inside = 0;
    for (const uint32_t seed : { 1u, 738u, 99u }) {
        Land land(seed, FORTRESS);
        land.pass(6000);
        assert(land.count(true) >= 4 && land.count(true) <= size_t(Herds::MOST_IN_A_FORTRESS) + 5 && land.count(false) == 0);
        for (const Creature &c : land.creatures.all) {
            const int x = int(std::floor(c.x)), y = int(std::floor(c.y)), z = int(std::floor(c.z));
            const std::vector<Herds::Kind> &may = land.world.is_fortress(x, y, z) ? Herds::guards() : Herds::hunters_of(land.world.biome(x, y, z));
            assert(std::any_of(may.begin(), may.end(), [&](const Herds::Kind &kind) { return kind.species == c.species; }));
            inside += land.world.is_fortress(x, y, z) ? 1 : 0;
            ++kinds[c.species];
        }
    }
    std::cout << inside << " guards in three fortresses: " << kinds[BLAZE] << " blazes, " << kinds[CHARRED_SKELETON] << " charred skeletons, " << kinds[SKELETON] << " skeletons" << std::endl;
    assert(inside >= 12 && kinds[BLAZE] > 0 && kinds[CHARRED_SKELETON] > 0);
}

// The guards of a city are there from the start, all of them once. They wait while the player is away, and nobody else stays away because of them.
static void check_cities() {
    Land land(738, END_CITY);
    const Player here = land.player;
    std::set<std::tuple<int, int, int>> expected;
    constexpr int REACH = int(Herds::WAKES) / 16; // Nobody has come to the towers that are farther away yet.
    for (int k = -REACH; k <= REACH; ++k) for (int i = -REACH; i <= REACH; ++i) for (const Resident &r : land.world.residents(floor_div(int(here.x), 16) + i, floor_div(int(here.z), 16) + k)) {
        assert(r.who == Dweller::GUARD);
        expected.insert({ r.x, r.y, r.z });
    }
    const auto guards = [&] {
        std::set<std::tuple<int, int, int>> found;
        size_t count = 0;
        const auto note = [&](const Creature &c) { if (c.species == CITY_GUARD && std::abs(c.x - here.x) < 150) { ++count; found.insert({ int(std::floor(c.x)), int(std::floor(c.y)), int(std::floor(c.z)) }); } };
        for (const Creature &c : land.creatures.all) note(c);
        for (const auto &[id, area] : land.herds.areas) for (const Creature &c : area.asleep) note(c);
        assert(count == found.size());
        return found;
    };
    land.is_waking = true; // They may be right beside the player.
    land.pass(300);
    assert(!expected.empty() && guards() == expected);
    const long awake = std::count_if(land.creatures.all.begin(), land.creatures.all.end(), [](const Creature &c) { return c.species == CITY_GUARD; });
    land.stand(here.x + 600, here.y, here.z);
    land.pass(60);
    assert(std::none_of(land.creatures.all.begin(), land.creatures.all.end(), [](const Creature &c) { return c.species == CITY_GUARD; }) && guards() == expected);
    // On Peaceful they stay as well, and everybody else goes.
    land.difficulty = PEACEFUL;
    land.stand(here.x, here.y, here.z);
    land.pass(200);
    assert(guards() == expected && std::count_if(land.creatures.all.begin(), land.creatures.all.end(), [](const Creature &c) { return c.species == CITY_GUARD; }) == awake && land.count(true) == 0);
    land.difficulty = NORMAL;
    land.pass(6000);
    assert(guards() == expected && land.count(true) >= 4);
    land.herds.put_to_sleep(land.creatures);
    assert(land.creatures.all.empty() && guards() == expected);
    std::cout << expected.size() << " guards in a city, " << awake << " of them awake" << std::endl;
}

// Monsters come out of a cage while somebody is near and it is dark around it, by day too, and never more than a few.
static void check_cages() {
    struct Case { uint16_t cage; int away; bool is_lit, wakes; };
    for (const auto &[cage, away, is_lit, wakes] : { Case{ CAVE_SPIDER_CAGE, 5, false, true }, { CAVE_SPIDER_CAGE, 25, false, false }, { CAVE_SPIDER_CAGE, 5, true, false }, { SILVERFISH_CAGE, 5, false, true }, { BLAZE_CAGE, 5, false, true } }) {
        Land cave(5, OVERWORLD, PLAINS);
        cave.darkness = 0;
        const int x = int(std::floor(cave.player.x)), z = int(std::floor(cave.player.z)), floor = -20;
        cave.stand(x + away + 0.5, floor, z + 0.5);
        for (int i = -40; i <= 40; ++i) for (int k = -40; k <= 40; ++k) for (int y = floor - 8; y < floor + 12; ++y) {
            const bool hall = std::abs(i) <= 30 && std::abs(k) <= 30 && y >= floor && y < floor + 3;
            cave.set(x + i, y, z + k, hall ? (is_lit && y == floor && (i + 60) % 6 == 3 && (k + 60) % 6 == 3 ? TORCH : AIR) : STONE);
        }
        cave.set(x, floor, z, cage);
        cave.herds.note_cage(x, floor, z);
        cave.herds.note_cage(x, floor, z);
        assert(cave.herds.cages.size() == 1);
        const Species species = Herds::kept_in(cage);
        const auto there = [&] { return std::count_if(cave.creatures.all.begin(), cave.creatures.all.end(), [&](const Creature &c) { return c.species == species; }); };
        cave.may_be_near = true;
        cave.pass(3000);
        assert(wakes ? there() >= 2 && there() <= Herds::CAGE_MOST + 3 : there() == 0);
        // Whoever breaks it has peace.
        cave.set(x, floor, z, AIR);
        cave.pass(1);
        assert(cave.herds.cages.empty());
    }
}

// By day the people of a village are out in the street, and at night they lie in their houses and the doors are shut.
static void check_villages() {
    int homes = 0, at_home = 0, open = 0, doors = 0;
    for (const uint32_t seed : { 1u, 738u, 99u }) {
        Land land(seed, OVERWORLD, PLAINS);
        const Place there = land.world.arrive_at(VILLAGE, 0, 0);
        assert(there.found);
        land.stand(there.x + 0.5, there.y, there.z + 0.5);
        land.difficulty = PEACEFUL;
        land.darkness = 0;
        land.live(400);
        std::vector<Creature *> people;
        const auto gather = [&] { people.clear(); for (Creature &c : land.creatures.all) if (c.species == VILLAGER) people.push_back(&c); };
        gather();
        const int outside = int(std::count_if(people.begin(), people.end(), [&](const Creature *c) { return c->y >= land.top(int(std::floor(c->x)), int(std::floor(c->z))) - 0.5; }));
        std::cout << people.size() << " villagers, " << outside << " of them outside; " << land.creatures.all.size() << " creatures" << std::flush;
        assert(people.size() >= 4 && people.size() <= 40 && outside * 2 >= int(people.size()));
        land.darkness = 11;
        land.live(4000);
        gather();
        int now = 0;
        for (const Creature *c : people) now += std::hypot(c->home[0] + 0.5 - c->x, c->home[2] + 0.5 - c->z) < 3.2 && std::abs(c->home[1] - c->y) < 2 ? 1 : 0;
        homes += int(people.size());
        at_home += now;
        for (const auto &[at, cells] : land.cubes) for (size_t i = 0; i < 4096; ++i) if (cells[i] < BLOCK_COUNT && shape_of(cells[i]) == Shape::DOOR && !is_upper_door(cells[i])) { ++doors; open += is_open(cells[i]) ? 1 : 0; }
        std::cout << ", " << now << " at home at night" << std::endl;
    }
    std::cout << at_home << " of " << homes << " are at home at night, and " << open << " of " << doors << " doors stand open" << std::endl;
    assert(at_home * 10 >= homes * 7 && open * 10 <= doors);
}

int main() {
    // Every biome of the overworld with turf in the sun has its animals, and nobody is chosen who does not exist.
    for (int b = 0; b < BIOME_COUNT; ++b) for (const auto *kinds : { &Herds::animals_of(Biome(b)), &Herds::hunters_of(Biome(b)) }) for (const Herds::Kind &kind : *kinds)
        assert(kind.species < SPECIES_COUNT && kind.least > 0 && kind.least <= kind.most && kind.weight > 0 && SPECIES[kind.species].hunts == (kinds == &Herds::hunters_of(Biome(b))));
    check_animals();
    check_hunters();
    check_other_worlds();
    check_fortresses();
    check_cities();
    check_villages();
    check_cages();
    std::cout << "Creatures come, sleep and go as they should" << std::endl;
}
