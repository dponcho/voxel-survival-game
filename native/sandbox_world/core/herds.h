#pragma once
#include "biomes.h"
#include "creatures.h"
#include "world.h"
#include <unordered_map>

namespace cairn {
// Which creatures there are, by the rules of Java Edition 1.19: new land comes with herds of
// animals, monsters come where it is dark, and both only near the player. In Java Edition they
// come within 128 blocks. Here it is less, and they are as many fewer, so that it is just as
// likely to meet one.
class Herds {
public:
    using Stage = Creatures::Stage;
    static constexpr double WAKES = 72, SLEEPS = 88;       // How near an animal has to be to live, in blocks, and how far to fall asleep.
    static constexpr double KEEPS_OFF = 24, WANDERS_OFF = 32; // Nobody appears nearer than this, or disappears.
    static constexpr int MOST_HUNTERS = 20, MOST_IN_THE_NETHER = 8, MOST_IN_A_FORTRESS = 14, MOST_IN_THE_END = 14, MOST_NEW_ANIMALS = 3;
    static constexpr int AREA = 64, SQUARE = 16, ACROSS = AREA / SQUARE;
    static constexpr int TRIES = 80; // Places to look at in every tick. How light it is there takes longer, so that is for one of them.
    static constexpr int ANIMALS_EVERY = 400;

    // What it needs to know about the world. "top" gives the first cell of a column that is open
    // to the sky, or a height above every world, and "light" the sunlight by day and the lamplight.
    struct Country {
        Dimension dimension;
        uint32_t seed;
        std::function<Biome(int, int, int)> biome;
        std::function<int(int, int)> top;
        std::function<std::array<int, 2>(int, int, int)> light;
        Place start; // Where the player first set foot. No hunter appears near it.
        std::function<std::vector<Resident>(int, int)> residents; // Of a square of 16 x 16.
        std::function<bool(int, int, int)> is_fortress; // Whether a place lies in a fortress of the Nether.
    };
    // An area of 64 x 64 blocks: which of its 16 squares have had their first herds, and who
    // sleeps there because the player is far away.
    struct Area { uint16_t settled = 0; std::vector<Creature> asleep; };
    struct Kind { Species species; int least, most, weight; };
    static constexpr int NEVER_GROWS = 1 << 30; // The young ones among the dead.

    static int64_t key(int area_x, int area_z) { return int64_t(uint64_t(uint32_t(area_z)) << 32 | uint32_t(area_x)); }

    // Those that live by day on the turf of a biome.
    static const std::vector<Kind> &animals_of(Biome biome) {
        static const std::vector<Kind> none, usual{ { SHEEP, 4, 4, 12 }, { PIG, 4, 4, 10 }, { CHICKEN, 4, 4, 10 }, { COW, 4, 4, 8 } },
                jungle{ { SHEEP, 4, 4, 12 }, { PIG, 4, 4, 10 }, { CHICKEN, 4, 4, 20 }, { COW, 4, 4, 8 } }, meadow{ { SHEEP, 2, 4, 2 } };
        switch (biome) {
            case PLAINS: case SUNFLOWER_PLAINS: case FOREST: case FLOWER_FOREST: case BIRCH_FOREST: case OLD_BIRCH_FOREST: case DARK_FOREST: case TAIGA: case SNOWY_TAIGA:
            case OLD_PINE_TAIGA: case OLD_SPRUCE_TAIGA: case SAVANNA: case SAVANNA_PLATEAU: case WINDSWEPT_SAVANNA: case WINDSWEPT_HILLS: case WINDSWEPT_GRAVELLY_HILLS:
            case WINDSWEPT_FOREST: case SWAMP: return usual;
            case JUNGLE: case SPARSE_JUNGLE: case BAMBOO_JUNGLE: return jungle;
            case MEADOW: return meadow;
            default: return none;
        }
    }
    // Those that come in the dark.
    static const std::vector<Kind> &hunters_of(Biome biome) {
        static const std::vector<Kind> none, usual{ { SPIDER, 4, 4, 100 }, { ZOMBIE, 4, 4, 100 }, { SKELETON, 4, 4, 100 }, { SMOULDER, 4, 4, 100 }, { ENDER_WALKER, 1, 4, 10 } }, valley{ { SKELETON, 5, 5, 1 } },
                walkers{ { ENDER_WALKER, 4, 4, 1 } };
        if (biome == SOUL_SAND_VALLEY) return valley;
        if (biome == WARPED_FOREST || dimension_of(biome) == THE_END) return walkers;
        return dimension_of(biome) != OVERWORLD || biome == MUSHROOM_FIELDS || biome == DEEP_DARK ? none : usual;
    }
    // Those that haunt the fortresses of the Nether, instead of the ones around them.
    static const std::vector<Kind> &guards() {
        static const std::vector<Kind> all{ { BLAZE, 2, 3, 10 }, { CHARRED_SKELETON, 5, 5, 8 }, { SKELETON, 5, 5, 2 } };
        return all;
    }

    // One tick passes: whoever is too far away goes or falls asleep, and others come.
    void tick(Stage &s, Creatures &creatures, const Country &land) {
        ++age;
        if (!s.player.is_there) return;
        leave(s, creatures);
        wake(s, creatures);
        if (!is_open) return;
        settle(s, creatures, land);
        for (size_t at = cages.size(); at-- > 0;) if (!stir(s, creatures, land, cages[at])) { cages[at] = cages.back(); cages.pop_back(); }
        const bool in_fortress = land.dimension == NETHER && land.is_fortress && land.is_fortress(int(std::floor(s.player.x)), int(std::floor(s.player.y)), int(std::floor(s.player.z)));
        const size_t most = s.difficulty == PEACEFUL ? 0 : land.dimension == OVERWORLD ? MOST_HUNTERS : land.dimension == THE_END ? MOST_IN_THE_END : in_fortress ? MOST_IN_A_FORTRESS : MOST_IN_THE_NETHER;
        if (coming.empty() && creatures.count(true) < most) for (int n = 0; n < TRIES && coming.empty(); ++n) look_for_places(s, land, true);
        if (coming.empty() && age % ANIMALS_EVERY == 0 && land.dimension == OVERWORLD && creatures.count(false) < MOST_NEW_ANIMALS) for (int n = 0; n < TRIES && coming.empty(); ++n) look_for_places(s, land, false);
        if (coming.empty()) return;
        const Guest guest = coming.back();
        coming.pop_back();
        if (!SPECIES[guest.species].hunts || creatures.count(true) < most) appear(s, creatures, land, guest);
    }
    // Everybody who lives now falls asleep, because the player leaves this world.
    void put_to_sleep(Creatures &creatures) {
        for (Creature &c : creatures.all) if (stays(c.species) && c.dying == 0) sleep(c);
        creatures.all.clear();
    }

    bool is_open = true; // Otherwise nobody new comes, and there are only those who were here before.
    std::unordered_map<int64_t, Area> areas;
    std::vector<int64_t> changed; // Areas that differ from what the file has.

    // ---- Cages that monsters come out of ----

    struct Cage { int x, y, z, wait; };
    static constexpr int CAGE_WAKES = 16, CAGE_MOST = 6, CAGES = 64;
    std::vector<Cage> cages; // Those in loaded land.
    static Species kept_in(uint16_t cage) {
        switch (cage) { case ZOMBIE_CAGE: return ZOMBIE; case SKELETON_CAGE: return SKELETON; case SPIDER_CAGE: return SPIDER; case CAVE_SPIDER_CAGE: return CAVE_SPIDER;
            case SILVERFISH_CAGE: return SILVERFISH; case BLAZE_CAGE: return BLAZE; default: return SPECIES_COUNT; }
    }
    void note_cage(int x, int y, int z) {
        if (cages.size() < CAGES && std::none_of(cages.begin(), cages.end(), [&](const Cage &c) { return c.x == x && c.y == y && c.z == z; })) cages.push_back({ x, y, z, 20 });
    }
    void note(int64_t area) { if (std::find(changed.begin(), changed.end(), area) == changed.end()) changed.push_back(area); }

private:
    // Somebody who will come in one of the next ticks, unless it is too light there.
    struct Guest { Species species; int x, y, z; bool is_follower; };

    // One tick for a cage, by the rules of Java Edition: with the player within 16 blocks, up to four come at
    // once and then none for 10 to 40 seconds. It has to be dark, and six of a kind are enough. Returns
    // false once there is no cage any more.
    bool stir(Stage &s, Creatures &creatures, const Country &land, Cage &cage) {
        const uint16_t block = s.ground.get(cage.x, cage.y, cage.z);
        const Species species = is_cage(block) ? kept_in(block) : SPECIES_COUNT;
        if (species == SPECIES_COUNT) return false;
        const double a = cage.x + 0.5 - s.player.x, b = cage.y + 0.5 - s.player.y, c = cage.z + 0.5 - s.player.z;
        if (s.difficulty == PEACEFUL || a * a + b * b + c * c > CAGE_WAKES * CAGE_WAKES) return true;
        // Small flames show that it is awake.
        if (s.dice.roll(4) == 0) s.chips.flicker(cage.x + s.dice.roll(1000) / 1000.0, cage.y + s.dice.roll(1000) / 1000.0, cage.z + s.dice.roll(1000) / 1000.0, s.dice);
        if (--cage.wait > 0) return true;
        const Box around{ { cage.x - 4.0, cage.y - 4.0, cage.z - 4.0 }, { cage.x + 5.0, cage.y + 5.0, cage.z + 5.0 } };
        const auto there = std::count_if(creatures.all.begin(), creatures.all.end(), [&](const Creature &one) { return one.species == species && one.dying == 0 && overlap(around, one.box()); });
        bool has_come = false;
        for (int n = 0; n < 4 && there < CAGE_MOST; ++n) {
            const double px = cage.x + 0.5 + (s.dice.roll(1000) - s.dice.roll(1000)) / 1000.0 * 4, pz = cage.z + 0.5 + (s.dice.roll(1000) - s.dice.roll(1000)) / 1000.0 * 4;
            const int x = int(std::floor(px)), y = cage.y + s.dice.roll(3) - 1, z = int(std::floor(pz));
            if (creatures.all.size() >= Creatures::MOST || s.ground.get(x, y, z) == Physics::Ground::UNKNOWN || !has_room(s, species, x, y, z) || !suits(s, land, species, land.light(x, y, z))) continue;
            Creature &one = creatures.add(species, x + 0.5, y, z + 0.5, s.dice);
            s.chips.smoke(one.x, one.y + one.high() / 2, one.z, one.wide(), one.high(), 8, 8, 4, s.dice);
            has_come = true;
        }
        cage.wait = has_come || there >= CAGE_MOST ? 200 + s.dice.roll(600) : 5;
        return true;
    }
    // Who is still there when the player comes back, however long that takes. Others go and make room for new ones.
    static bool stays(Species species) { return !SPECIES[species].hunts || is_rooted(species); }
    // Whoever lives in a village, the animals in its pens, and the guards of a city.
    void move_in(Stage &s, Creatures &creatures, const Country &land, const Resident &r) {
        constexpr Species KINDS[6] = { VILLAGER, COW, PIG, SHEEP, CHICKEN, CITY_GUARD };
        const Species species = KINDS[int(r.who)];
        if (creatures.all.size() >= Creatures::MOST) return;
        const auto live = [&](int x, int y, int z) {
            Creature &one = creatures.add(species, x + 0.5, y, z + 0.5, s.dice);
            if (species != VILLAGER) return;
            one.colour = uint8_t(hash_cell(0x76696cu, r.x, r.y, r.z) % COLOURS);
            one.has_home = true;
            one.home[0] = r.x;
            one.home[1] = r.y;
            one.home[2] = r.z;
        };
        // By day the people are out in front of their houses already.
        if (species == VILLAGER && s.darkness < Creatures::EVENING) for (int attempt = 0; attempt < 24; ++attempt) {
            const int x = r.x + s.dice.roll(21) - 10, z = r.z + s.dice.roll(21) - 10, y = land.top(x, z);
            if (y > r.y + 2 || y < r.y - 6 || !has_room(s, species, x, y, z) || !is_solid_ground(s.ground.get(x, y - 1, z)) || is_water(s.ground.get(x, y, z))) continue;
            live(x, y, z);
            return;
        }
        // Beside the bed, or wherever there is room.
        for (int ring = 0; ring < 3; ++ring) for (int k = -ring; k <= ring; ++k) for (int i = -ring; i <= ring; ++i) {
            if (std::max(std::abs(i), std::abs(k)) != ring || s.ground.get(r.x + i, r.y, r.z + k) == Physics::Ground::UNKNOWN) continue;
            if (!has_room(s, species, r.x + i, r.y, r.z + k) || !is_solid_ground(s.ground.get(r.x + i, r.y - 1, r.z + k))) continue;
            live(r.x + i, r.y, r.z + k);
            return;
        }
    }

    void sleep(Creature &c) {
        const int64_t area = key(floor_div(int(std::floor(c.x)), AREA), floor_div(int(std::floor(c.z)), AREA));
        c.way.clear();
        areas[area].asleep.push_back(std::move(c));
        note(area);
    }
    void leave(Stage &s, Creatures &creatures) {
        std::vector<Creature> &all = creatures.all;
        for (size_t at = all.size(); at-- > 0;) {
            Creature &c = all[at];
            const double x = c.x - s.player.x, y = c.y - s.player.y, z = c.z - s.player.z, away = x * x + y * y + z * z;
            const bool keeps = stays(c.species);
            const bool goes = !keeps ? s.difficulty == PEACEFUL || away > SLEEPS * SLEEPS || (c.idle > 600 && away > WANDERS_OFF * WANDERS_OFF && s.dice.roll(800) == 0)
                                    : x * x + z * z > SLEEPS * SLEEPS && c.dying == 0;
            if (!goes) continue;
            if (keeps) sleep(c);
            all[at] = std::move(all.back());
            all.pop_back();
        }
    }
    // Looks at one of the areas around the player in every tick.
    void wake(Stage &s, Creatures &creatures) {
        constexpr int REACH = 2, WIDE = 2 * REACH + 1;
        const int n = int(age % (WIDE * WIDE)), x = floor_div(int(std::floor(s.player.x)), AREA) + n % WIDE - REACH, z = floor_div(int(std::floor(s.player.z)), AREA) + n / WIDE - REACH;
        const auto found = areas.find(key(x, z));
        if (found == areas.end()) return;
        std::vector<Creature> &asleep = found->second.asleep;
        for (size_t at = asleep.size(); at-- > 0 && creatures.all.size() < Creatures::MOST;) {
            const double a = asleep[at].x - s.player.x, b = asleep[at].z - s.player.z;
            if (a * a + b * b > WAKES * WAKES || s.ground.get(int(std::floor(asleep[at].x)), int(std::floor(asleep[at].y)), int(std::floor(asleep[at].z))) == Physics::Ground::UNKNOWN) continue;
            creatures.join(std::move(asleep[at]));
            asleep[at] = std::move(asleep.back());
            asleep.pop_back();
            note(found->first);
        }
    }
    // One square after the other gets its first herds as soon as it is loaded.
    void settle(Stage &s, Creatures &creatures, const Country &land) {
        if (land.dimension == NETHER || creatures.all.size() >= Creatures::MOST) return;
        constexpr int REACH = int(WAKES) / SQUARE, WIDE = 2 * REACH + 1;
        const int here_x = floor_div(int(std::floor(s.player.x)), SQUARE), here_z = floor_div(int(std::floor(s.player.z)), SQUARE);
        for (int n = 0; n < 16; ++n) {
            next = (next + 1) % (WIDE * WIDE);
            const int x = here_x + next % WIDE - REACH, z = here_z + next / WIDE - REACH;
            const int64_t area = key(floor_div(x, ACROSS), floor_div(z, ACROSS));
            const uint16_t bit = uint16_t(1u << ((x & (ACROSS - 1)) + ACROSS * (z & (ACROSS - 1))));
            if (const auto known = areas.find(area); known != areas.end() && (known->second.settled & bit) != 0) continue;
            const auto is_there = [&](int px, int py, int pz) { return s.ground.get(px, py, pz) != Physics::Ground::UNKNOWN; };
            const int top = land.top(x * SQUARE + 8, z * SQUARE + 8);
            if (land.dimension == OVERWORLD ? top >= NO_SKY || !is_there(x * SQUARE + 8, top - 1, z * SQUARE + 8) : !is_there(x * SQUARE + 8, s.bottom, z * SQUARE + 8)) continue;
            std::vector<Resident> residents;
            if (land.residents) residents = land.residents(x, z);
            // The towers of a city are high, and not all of one may be there yet.
            if (land.dimension != OVERWORLD && !std::all_of(residents.begin(), residents.end(), [&](const Resident &r) { return is_there(r.x, r.y, r.z); })) continue;
            areas[area].settled |= bit;
            note(area);
            if (land.dimension == OVERWORLD) populate(s, creatures, land, x, z);
            for (const Resident &r : residents) move_in(s, creatures, land, r);
            return;
        }
    }
    void populate(Stage &s, Creatures &creatures, const Country &land, int square_x, int square_z) {
        Dice dice{ hash_cell(land.seed ^ 0x68657264u, square_x, square_z) };
        const int middle_x = square_x * SQUARE + 8, middle_z = square_z * SQUARE + 8;
        const Biome biome = land.biome(middle_x, land.top(middle_x, middle_z), middle_z);
        const std::vector<Kind> &kinds = animals_of(biome);
        while (!kinds.empty() && dice.roll(1000) < 100) {
            const Kind &kind = choose(kinds, dice);
            const int count = kind.least + dice.roll(kind.most - kind.least + 1), first_x = dice.roll(SQUARE), first_z = dice.roll(SQUARE);
            int x = first_x, z = first_z;
            const int coat = dice.roll(4);
            for (int member = 0; member < count; ++member) for (int attempt = 0; attempt < 4; ++attempt) {
                const int i = square_x * SQUARE + x, k = square_z * SQUARE + z;
                do {
                    x = first_x + dice.roll(5) - dice.roll(5);
                    z = first_z + dice.roll(5) - dice.roll(5);
                } while (x < 0 || z < 0 || x >= SQUARE || z >= SQUARE);
                int y = land.top(i, k);
                // Leaves do not count.
                while (y > s.bottom && !is_solid_ground(s.ground.get(i, y - 1, k))) --y;
                if (s.ground.get(i, y - 1, k) != TURF || !has_room(s, kind.species, i, y, k)) continue;
                Creature &c = creatures.add(kind.species, i + 0.5, y, k + 0.5, dice);
                if (kind.species != SHEEP) c.colour = uint8_t(coat);
                if (member > 0 && dice.roll(20) == 0) c.young = Creature::GROWS_FOR;
                break;
            }
        }
    }
    static bool is_solid_ground(uint16_t block) { return block == Physics::Ground::UNKNOWN || (is_solid(block) && !is_leaves(block)); }
    static const Kind &choose(const std::vector<Kind> &kinds, Dice &dice) {
        int sum = 0;
        for (const Kind &kind : kinds) sum += kind.weight;
        int luck = dice.roll(sum);
        for (const Kind &kind : kinds) if ((luck -= kind.weight) < 0) return kind;
        return kinds[0];
    }
    // Whether one of them fits in with its feet in the middle of this cell.
    static bool has_room(Stage &s, Species species, int x, int y, int z) {
        const SpeciesType &t = SPECIES[species];
        const double half = t.wide / 2 - 1e-6; // Whoever is as wide as a cell fits into one.
        for (int k = int(std::floor(z + 0.5 - half)); k <= int(std::floor(z + 0.5 + half)); ++k) for (int i = int(std::floor(x + 0.5 - half)); i <= int(std::floor(x + 0.5 + half)); ++i)
            for (int j = y; j < y + t.high; ++j) if (const uint16_t block = s.ground.get(i, j, k); !Paths::is_free(block) || liquid_in(block) != Liquid::NONE) return false;
        return true;
    }
    static const std::vector<Kind> &those_of(const Country &land, int x, int y, int z, bool hunters) {
        if (hunters && land.dimension == NETHER && land.is_fortress && land.is_fortress(x, y, z)) return guards();
        const Biome biome = land.biome(x, y, z);
        return hunters ? hunters_of(biome) : animals_of(biome);
    }
    // Looks at one place around the player, and if it will do, at a few more beside it for others
    // of the same kind.
    void look_for_places(Stage &s, const Country &land, bool hunters) {
        constexpr int REACH = int(WAKES);
        const int start_x = int(std::floor(s.player.x)) + s.dice.roll(2 * REACH + 1) - REACH, start_z = int(std::floor(s.player.z)) + s.dice.roll(2 * REACH + 1) - REACH;
        const int top = land.top(start_x, start_z);
        if (land.dimension == OVERWORLD && top >= NO_SKY) return;
        const int highest = top >= NO_SKY ? extent_of(land.dimension).top : top, y = s.bottom + 1 + s.dice.roll(std::max(highest - s.bottom, 1));
        const uint16_t there = s.ground.get(start_x, y, start_z);
        if (there == Physics::Ground::UNKNOWN || is_cube(there)) return;
        // Under the open sky it is dark enough only at night.
        if (hunters && y >= top && BRIGHTEST - s.darkness > 7) return;
        for (int pack = 0; pack < 3; ++pack) {
            int x = start_x, z = start_z;
            const Kind *kind = nullptr;
            for (int n = 0, count = 1 + s.dice.roll(4); n < count; ++n) {
                x += s.dice.roll(6) - s.dice.roll(6);
                z += s.dice.roll(6) - s.dice.roll(6);
                const double a = x + 0.5 - s.player.x, b = y - s.player.y, c = z + 0.5 - s.player.z, away = a * a + b * b + c * c;
                if (away < KEEPS_OFF * KEEPS_OFF || away > WAKES * WAKES) continue;
                const double d = x - land.start.x, e = y - land.start.y, f = z - land.start.z;
                if (hunters && land.start.found && d * d + e * e + f * f < KEEPS_OFF * KEEPS_OFF) continue;
                if (kind == nullptr) {
                    const std::vector<Kind> &kinds = those_of(land, x, y, z, hunters);
                    if (kinds.empty()) return;
                    kind = &choose(kinds, s.dice);
                    count = kind->least + s.dice.roll(kind->most - kind->least + 1);
                }
                const uint16_t below = s.ground.get(x, y - 1, z);
                if (below == Physics::Ground::UNKNOWN || (hunters ? !carries(below) : below != TURF) || !has_room(s, kind->species, x, y, z)) continue;
                // All of them have to be where their kind belongs.
                const Species species = kind->species;
                const std::vector<Kind> &here = those_of(land, x, y, z, hunters);
                if (std::none_of(here.begin(), here.end(), [&](const Kind &one) { return one.species == species; })) continue;
                coming.push_back({ kind->species, x, y, z, n > 0 });
                if (coming.size() >= 4) return;
            }
        }
    }
    // Somebody comes, if the light there is right for them.
    void appear(Stage &s, Creatures &creatures, const Country &land, const Guest &guest) {
        if (s.ground.get(guest.x, guest.y, guest.z) == Physics::Ground::UNKNOWN || creatures.all.size() >= Creatures::MOST) return;
        const bool hunts = SPECIES[guest.species].hunts;
        const std::array<int, 2> light = land.light(guest.x, guest.y, guest.z);
        if (hunts ? !suits(s, land, guest.species, light) : std::max(light[0] - s.darkness, light[1]) <= 8) return;
        Creature &one = creatures.add(guest.species, guest.x + 0.5, guest.y, guest.z + 0.5, s.dice);
        one.sun = uint8_t(light[0]);
        one.lamp = uint8_t(light[1]);
        if (!guest.is_follower || s.dice.roll(20) != 0) return;
        if (!hunts) one.young = Creature::GROWS_FOR;
        else if (guest.species == ZOMBIE) one.young = NEVER_GROWS;
    }
    // Nobody appears on leaves, glass or bedrock.
    static bool carries(uint16_t block) { return (is_cube(block) || (hangs_upside_down(block) && shape_of(block) != Shape::TRAPDOOR)) && !is_leaves(block) && block != BEDROCK && block != ICE && !Paths::hurts(block); }
    // Blazes do not mind their own light.
    static bool suits(Stage &s, const Country &land, Species species, const std::array<int, 2> &light) { return species == BLAZE ? std::max(light[0] - s.darkness, light[1]) <= 11 : is_dark(s, land, light); }
    static bool is_dark(Stage &s, const Country &land, const std::array<int, 2> &light) {
        if (land.dimension == NETHER) return light[1] <= 7;
        return light[1] == 0 && light[0] <= s.dice.roll(32) && std::max(light[0] - s.darkness, 0) <= s.dice.roll(8);
    }

    std::vector<Guest> coming;
    uint32_t age = 0;
    int next = 0;
};
} // namespace cairn
