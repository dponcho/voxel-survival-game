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
    std::map<std::pair<int, int>, std::array<int16_t, 256>> lines;
    int darkness = 11, difficulty = NORMAL;

    Land(uint32_t seed, Dimension dimension, Biome biome) : world(dimension, seed, 64), dice{ seed * 7 + 1 } {
        const Place p = world.arrive_in(biome, 0, 0);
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
        if (is_new) world.skyline(a, c, found->second.data());
        return found->second[size_t((x & 15) + 16 * (z & 15))];
    }
    std::array<int, 2> light(int x, int y, int z) {
        return finder.find([&](int i, int j, int k) { return get(i, j, k); }, [&](int i, int j, int k) { return j >= top(i, k); }, x, y, z);
    }
    Creatures::Stage stage() { return { *this, player, drops, chips, dice, WORLD_BOTTOM, darkness, difficulty, [this](int x, int y, int z) { return y >= top(x, z); }, [](const Creature &, const double (&)[3]) {}, attacks, bursts, noises }; }
    Herds::Country country() {
        return { Dimension(world.dimension), world.seed, [this](int x, int y, int z) { return world.biome(x, y, z); }, [this](int x, int z) { return top(x, z); }, [this](int x, int y, int z) { return light(x, y, z); }, {} };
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
                assert(before < 128 && is_solid(get(x, y - 1, z)) && Paths::is_free(get(x, y, z)) && !is_water(get(x, y, z)));
                const double away = std::hypot(c.x - player.x, std::hypot(c.y - player.y, c.z - player.z));
                if (c.type().hunts) {
                    ++hunters;
                    const std::array<int, 2> l = light(x, y, z);
                    assert(away >= Herds::KEEPS_OFF && away <= Herds::WAKES + 1 && l[1] <= (world.dimension == NETHER ? 7 : 0) && (world.dimension == NETHER || l[0] - darkness <= 7));
                } else assert(get(x, y - 1, z) == TURF);
            }
        }
    }
    size_t count(bool hunts) const { return creatures.count(hunts); }
    int hunters = 0; // So many have come so far.
    bool is_waking = false;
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
}

int main() {
    // Every biome of the overworld with turf in the sun has its animals, and nobody is chosen who does not exist.
    for (int b = 0; b < BIOME_COUNT; ++b) for (const auto *kinds : { &Herds::animals_of(Biome(b)), &Herds::hunters_of(Biome(b)) }) for (const Herds::Kind &kind : *kinds)
        assert(kind.species < SPECIES_COUNT && kind.least > 0 && kind.least <= kind.most && kind.weight > 0 && SPECIES[kind.species].hunts == (kinds == &Herds::hunters_of(Biome(b))));
    check_animals();
    check_hunters();
    check_other_worlds();
    std::cout << "Creatures come, sleep and go as they should" << std::endl;
}
