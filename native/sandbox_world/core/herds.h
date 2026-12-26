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
    static constexpr int MOST_HUNTERS = 20, MOST_IN_THE_NETHER = 8, MOST_NEW_ANIMALS = 3;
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
        static const std::vector<Kind> none, usual{ { SPIDER, 4, 4, 100 }, { ZOMBIE, 4, 4, 100 }, { SKELETON, 4, 4, 100 }, { SMOULDER, 4, 4, 100 } }, valley{ { SKELETON, 5, 5, 1 } };
        if (biome == SOUL_SAND_VALLEY) return valley;
        return dimension_of(biome) != 0 || biome == MUSHROOM_FIELDS || biome == DEEP_DARK ? none : usual;
    }

    // One tick passes: whoever is too far away goes or falls asleep, and others come.
    void tick(Stage &s, Creatures &creatures, const Country &land) {
        ++age;
        if (!s.player.is_there) return;
        leave(s, creatures);
        wake(s, creatures);
        if (!is_open) return;
        settle(s, creatures, land);
        const size_t most = s.difficulty == PEACEFUL ? 0 : land.dimension == OVERWORLD ? MOST_HUNTERS : land.dimension == NETHER ? MOST_IN_THE_NETHER : 0;
        if (coming.empty() && creatures.count(true) < most) for (int n = 0; n < TRIES && coming.empty(); ++n) look_for_places(s, land, true);
        if (coming.empty() && age % ANIMALS_EVERY == 0 && land.dimension == OVERWORLD && creatures.count(false) < MOST_NEW_ANIMALS) for (int n = 0; n < TRIES && coming.empty(); ++n) look_for_places(s, land, false);
        if (coming.empty()) return;
        const Guest guest = coming.back();
        coming.pop_back();
        if (!SPECIES[guest.species].hunts || creatures.count(true) < most) appear(s, creatures, land, guest);
    }
    // Everybody who lives now falls asleep, because the player leaves this world.
    void put_to_sleep(Creatures &creatures) {
        for (Creature &c : creatures.all) if (!c.type().hunts && c.dying == 0) sleep(c);
        creatures.all.clear();
    }

    bool is_open = true; // Otherwise nobody new comes, and there are only those who were here before.
    std::unordered_map<int64_t, Area> areas;
    std::vector<int64_t> changed; // Areas that differ from what the file has.
    void note(int64_t area) { if (std::find(changed.begin(), changed.end(), area) == changed.end()) changed.push_back(area); }

private:
    // Somebody who will come in one of the next ticks, unless it is too light there.
    struct Guest { Species species; int x, y, z; bool is_follower; };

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
            const bool hunts = c.type().hunts;
            const bool goes = hunts ? s.difficulty == PEACEFUL || away > SLEEPS * SLEEPS || (c.idle > 600 && away > WANDERS_OFF * WANDERS_OFF && s.dice.roll(800) == 0)
                                    : x * x + z * z > SLEEPS * SLEEPS && c.dying == 0;
            if (!goes) continue;
            if (!hunts) sleep(c);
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
        if (land.dimension != OVERWORLD || creatures.all.size() >= Creatures::MOST) return;
        constexpr int REACH = int(WAKES) / SQUARE, WIDE = 2 * REACH + 1;
        const int here_x = floor_div(int(std::floor(s.player.x)), SQUARE), here_z = floor_div(int(std::floor(s.player.z)), SQUARE);
        for (int n = 0; n < 16; ++n) {
            next = (next + 1) % (WIDE * WIDE);
            const int x = here_x + next % WIDE - REACH, z = here_z + next / WIDE - REACH;
            const int64_t area = key(floor_div(x, ACROSS), floor_div(z, ACROSS));
            const uint16_t bit = uint16_t(1u << ((x & (ACROSS - 1)) + ACROSS * (z & (ACROSS - 1))));
            if (const auto known = areas.find(area); known != areas.end() && (known->second.settled & bit) != 0) continue;
            const int top = land.top(x * SQUARE + 8, z * SQUARE + 8);
            if (top >= NO_SKY || s.ground.get(x * SQUARE + 8, top - 1, z * SQUARE + 8) == Physics::Ground::UNKNOWN) continue;
            areas[area].settled |= bit;
            note(area);
            populate(s, creatures, land, x, z);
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
        const double half = t.wide / 2;
        for (int k = int(std::floor(z + 0.5 - half)); k <= int(std::floor(z + 0.5 + half)); ++k) for (int i = int(std::floor(x + 0.5 - half)); i <= int(std::floor(x + 0.5 + half)); ++i)
            for (int j = y; j < y + t.high; ++j) if (const uint16_t block = s.ground.get(i, j, k); !Paths::is_free(block) || liquid_in(block) != Liquid::NONE) return false;
        return true;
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
                    const Biome biome = land.biome(x, y, z);
                    const std::vector<Kind> &kinds = hunters ? hunters_of(biome) : animals_of(biome);
                    if (kinds.empty()) return;
                    kind = &choose(kinds, s.dice);
                    count = kind->least + s.dice.roll(kind->most - kind->least + 1);
                }
                const uint16_t below = s.ground.get(x, y - 1, z);
                if (below == Physics::Ground::UNKNOWN || (hunters ? !carries(below) : below != TURF) || !has_room(s, kind->species, x, y, z)) continue;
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
        if (hunts ? !is_dark(s, land, light) : std::max(light[0] - s.darkness, light[1]) <= 8) return;
        Creature &one = creatures.add(guest.species, guest.x + 0.5, guest.y, guest.z + 0.5, s.dice);
        one.sun = uint8_t(light[0]);
        one.lamp = uint8_t(light[1]);
        if (!guest.is_follower || s.dice.roll(20) != 0) return;
        if (!hunts) one.young = Creature::GROWS_FOR;
        else if (guest.species == ZOMBIE) one.young = NEVER_GROWS;
    }
    // Nobody appears on leaves, glass or bedrock.
    static bool carries(uint16_t block) { return (is_cube(block) || (hangs_upside_down(block) && shape_of(block) != Shape::TRAPDOOR)) && !is_leaves(block) && block != BEDROCK && block != ICE && !Paths::hurts(block); }
    static bool is_dark(Stage &s, const Country &land, const std::array<int, 2> &light) {
        if (land.dimension == NETHER) return light[1] <= 7;
        return light[1] == 0 && light[0] <= s.dice.roll(32) && std::max(light[0] - s.darkness, 0) <= s.dice.roll(8);
    }

    std::vector<Guest> coming;
    uint32_t age = 0;
    int next = 0;
};
} // namespace cairn
