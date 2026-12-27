#pragma once
#include "fortresses.h"
#include "nether.h"
#include "overworld.h"
#include "skyline.h"
#include "the_end.h"

namespace cairn {
// Saved worlds remember which version of the generator made each piece of them. Any
// change to what it builds, which changes REFERENCE_FINGERPRINT too, needs a new number
// here. Land that was seen before then stays as it was.
constexpr int GENERATOR_VERSION = 8;

enum Dimension { OVERWORLD, NETHER, THE_END, DIMENSIONS };
constexpr Dimension dimension_of(StructureKind kind) { return kind == FORTRESS ? NETHER : OVERWORLD; }
struct Extent { int bottom, top; };
constexpr Extent extent_of(Dimension d) {
    return d == NETHER ? Extent{ NETHER_BOTTOM, NETHER_TOP } : d == THE_END ? Extent{ END_BOTTOM, END_TOP } : Extent{ WORLD_BOTTOM, WORLD_TOP };
}

// One of the three worlds of a seed. Not for use by two threads at once: every
// thread that asks for blocks keeps its own.
class World {
public:
    World(Dimension which, uint32_t world_seed, int cached_squares_across) : dimension(which), seed(world_seed),
            squares(world_seed, which == OVERWORLD ? std::max(cached_squares_across, SquareCache::LEAST) : 1), nether_squares(world_seed, which == NETHER ? std::min(cached_squares_across, 32) : 1), fortresses(world_seed) {
        if (which == NETHER) nether_squares.is_in_the_way = [this](const NetherFeature &f) {
            const Fortresses::Found found = fortresses.around(f.x - 2, f.z - 2, 5, 5);
            return std::any_of(found.begin(), found.end(), [&](const auto &plan) { return cairn::is_in_the_way(*plan, f); });
        };
    }
    World(const World &) = delete;
    const Dimension dimension;
    const uint32_t seed;

    // Where to look up land that another version of the generator made.
    void set_recall(const Recall &recall) { squares.recall = recall; }
    // Fills in a box that starts out as air. Any split of the world into boxes
    // gives the same blocks.
    void build(const BlockBox &box) {
        const auto set = [&](int i, int j, int k, uint16_t block) { box.blocks[j + box.size_y * (i + box.size_x * k)] = block; };
        switch (dimension) {
            case NETHER:
                build_nether_box(nether_squares, box.x, box.y, box.z, box.size_x, box.size_y, box.size_z, set);
                return build_fortresses(fortresses, nether_squares, box);
            case THE_END: return build_end_box(seed, box.x, box.y, box.z, box.size_x, box.size_y, box.size_z, set);
            default: return build_overworld_box(squares, box);
        }
    }
    uint16_t block(int x, int y, int z) {
        uint16_t result = AIR;
        build({ x, y, z, 1, 1, 1, &result });
        return result;
    }
    // Caves have biomes of their own, so the height matters too.
    Biome biome(int x, int y, int z) {
        if (dimension != OVERWORLD) {
            const int square_x = floor_div(x, Square::SIZE), square_z = floor_div(z, Square::SIZE);
            if (const uint8_t *notes = squares.recall ? squares.recall(square_x, square_z).notes : nullptr) return Biome(notes[(z - square_z * Square::SIZE) * Square::SIZE + x - square_x * Square::SIZE]);
            return dimension == NETHER ? nether_biome(seed, x, z) : end_biome(seed, x, z);
        }
        const Square &s = squares.around(x, z);
        return s.biome_at(x - s.x, y, z - s.z);
    }
    // Everything a file keeps about a column of 16 x 16.
    Bytes write_column(int square_x, int square_z) {
        constexpr int SIZE = Square::SIZE;
        const Extent e = extent_of(dimension);
        std::vector<uint16_t> blocks(size_t(SIZE) * SIZE * (e.top - e.bottom), AIR);
        build({ square_x * SIZE, e.bottom, square_z * SIZE, SIZE, e.top - e.bottom, SIZE, blocks.data() });
        Bytes out = pack_column(blocks.data(), e.top - e.bottom);
        if (dimension == OVERWORLD) write_notes(squares.at(square_x, square_z), out);
        else for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) out.push_back(biome(square_x * SIZE + i, 0, square_z * SIZE + k));
        return out;
    }
    // How many blocks of land lie above a place. Zero if it is open to the sky.
    int depth(int x, int y, int z) {
        if (dimension != OVERWORLD) return 0;
        const Square &s = squares.around(x, z);
        const int i = x - s.x, k = z - s.z;
        return y > s.top_at(i, k) ? 0 : std::max(0, s.surface_at(i, k) - y);
    }
    // From which height up nothing is between the sky and each column of a square, for
    // land that this version of the generator makes. Only the overworld has a sky.
    void skyline(int square_x, int square_z, Skyline &open_from) {
        if (dimension == OVERWORLD) overworld_skyline(squares, square_x, square_z, open_from);
        else std::fill_n(open_from, Square::SIZE * Square::SIZE, NO_SKY);
    }
    // Whether people have changed something in a piece of land, on it or below it.
    bool is_built_upon(int x, int z, int wide, int deep) { return dimension == OVERWORLD && !structures_near(squares, x, z, wide, deep).empty(); }
    // Who is there when a square of land is seen for the first time, besides what walks about anywhere.
    std::vector<Resident> residents(int square_x, int square_z) {
        std::vector<Resident> found;
        if (dimension != OVERWORLD) return found;
        for (const auto &plan : structures_near(squares, square_x * Square::SIZE, square_z * Square::SIZE, Square::SIZE, Square::SIZE, true))
            for (const Resident &r : plan->residents) if (floor_div(r.x, Square::SIZE) == square_x && floor_div(r.z, Square::SIZE) == square_z) found.push_back(r);
        return found;
    }
    // Whether a place lies in a fortress of the Nether.
    bool is_fortress(int x, int y, int z) { return dimension == NETHER && fortresses.contains(x, y, z) && has_fortresses(x, z); }
    // The nearest structure of a kind, and where to arrive to see it.
    Place find_structure(StructureKind kind, int x, int z) {
        Place best;
        if (dimension != dimension_of(kind)) return best;
        if (!squares.structures) squares.structures = std::make_shared<Structures>();
        if (kind == STRONGHOLD) {
            // In the order of their distance, until one of them has a portal that somebody can get to.
            std::vector<SquarePlace> all = squares.structures->strongholds(seed);
            const auto away = [&](const SquarePlace &at) { const int64_t a = at.x * Square::SIZE - x, b = at.z * Square::SIZE - z; return a * a + b * b; };
            std::sort(all.begin(), all.end(), [&](const SquarePlace &a, const SquarePlace &b) { return away(a) < away(b); });
            for (const SquarePlace &at : all) if (const auto plan = squares.structures->begin_in(STRONGHOLD, squares, at.x, at.z)) return plan->place;
            return best;
        }
        const bool in_nether = kind == FORTRESS;
        const int field = (in_nether ? Fortresses::SPACING : SPREADS[kind].spacing) * Square::SIZE, fields = 2 * WORLD_RADIUS / field + 1, here_x = floor_div(x, field), here_z = floor_div(z, field);
        double least = 1e18;
        for (int ring = 0; ring <= fields; ++ring) {
            // Nothing farther out can be nearer.
            if (best.found && least < double(ring - 1) * field * double(ring - 1) * field) break;
            for (int k = -ring; k <= ring; ++k) for (int i = -ring; i <= ring; i += (k == -ring || k == ring || ring == 0) ? 1 : 2 * ring) {
                std::shared_ptr<const Structure> plan;
                if (in_nether) plan = fortresses.in_field(here_x + i, here_z + k);
                else {
                    int sx, sz;
                    start_of(kind, seed, here_x + i, here_z + k, sx, sz);
                    plan = squares.structures->begin_in(kind, squares, sx, sz);
                }
                if (!plan || (in_nether && !has_fortresses(plan->place.x, plan->place.z))) continue;
                const double a = plan->place.x - x, b = plan->place.z - z;
                if (a * a + b * b < least) { least = a * a + b * b; best = plan->place; }
            }
        }
        return best;
    }
    // Where somebody can stand there: under the open sky, or in a room below the ground.
    Place arrive_at(StructureKind kind, int x, int z) {
        Place p = find_structure(kind, x, z);
        if (!p.found) return p;
        if (kind == MINESHAFT || kind == MONSTER_ROOM || kind == STRONGHOLD || kind == FORTRESS) return room(p.x, p.y, p.z);
        const Column c(*this, p.x, p.z);
        for (int y = c.top - 1; y > c.bottom; --y) if (is_solid(c.at(y)) || liquid_in(c.at(y)) != Liquid::NONE) return { p.x, y + 1, p.z, true };
        return p;
    }
    void describe(int x, int y, int z, Surroundings &place) {
        place.height = y;
        place.even = dimension == NETHER;
        if (dimension == OVERWORLD) describe_overworld(squares, x, y, z, place);
    }
    Place spawn() {
        return dimension == OVERWORLD ? overworld_spawn(squares) : landing(0, 0);
    }
    // Where to arrive near a place in this world.
    Place landing(int x, int z) {
        return dimension == OVERWORLD ? landing_near(squares, x, z) : dimension == NETHER ? nether_spawn(seed, x, z) : end_spawn(seed);
    }
    // The first free block above the ground, the water or the snow of one column of natural land.
    // Trees do not count, and in the Nether it is the lowest floor above the lava.
    Place ground(int x, int z) {
        const Column c(*this, x, z);
        const auto carries = [&](int y) { const uint16_t b = c.at(y); return (is_solid(b) && !is_leaves(b) && !is_log(b)) || liquid_in(b) != Liquid::NONE || b == POWDER_SNOW; };
        if (dimension == NETHER) {
            for (int y = NETHER_LAVA; y < c.top - 2; ++y) if (is_solid(c.at(y)) && !carries(y + 1) && !carries(y + 2)) return { x, y + 1, z, true };
        } else for (int y = c.top - 1; y >= c.bottom; --y) if (carries(y)) return { x, y + 1, z, true };
        return {};
    }
    // The nearest place in natural land, at this height or above, where the player fits in.
    Place room(int x, int y, int z) {
        const Column c(*this, x, z);
        while (is_solid(c.at(y)) || is_solid(c.at(y + 1))) ++y;
        return { x, y, z, true };
    }
    // Where to arrive in the nearest patch of a biome.
    Place arrive_in(Biome wanted, int x, int z) {
        if (dimension == NETHER) return find_nether_biome(seed, wanted, x, z);
        if (dimension == THE_END) return find_end_biome(seed, wanted, x, z);
        if (is_cave_biome(wanted)) return find_cave(squares, wanted, x, z);
        const Place p = find_biome(seed, wanted, x, z);
        return p.found ? landing(p.x, p.z) : Place();
    }

private:
    // Not where somebody has been before there were any.
    bool has_fortresses(int x, int z) const { return !squares.recall || squares.recall(floor_div(x, Square::SIZE), floor_div(z, Square::SIZE)).version >= SINCE_MAZES; }
    // All natural blocks above each other at one place.
    struct Column {
        Column(World &world, int x, int z) : bottom(extent_of(world.dimension).bottom), top(extent_of(world.dimension).top), blocks(size_t(top - bottom), AIR) {
            world.build({ x, bottom, z, 1, top - bottom, 1, blocks.data() });
        }
        uint16_t at(int y) const { return y >= bottom && y < top ? blocks[size_t(y - bottom)] : uint16_t(AIR); }
        const int bottom, top;
        std::vector<uint16_t> blocks;
    };
    SquareCache squares;
    NetherSquares nether_squares;
    Fortresses fortresses;
};

// A checksum over sample boxes from three seeds, both sides of zero and the far
// corners, in all three worlds, and over a piece of every biome and of every kind of
// building, so that every tree, plant and drawing counts. Tests compare it on Linux and Windows.
inline uint64_t world_fingerprint() {
    uint64_t hash = 0xCBF29CE484222325u;
    static constexpr int corner[][2] = { { 0, 0 }, { -48, -16 }, { 4096, -4099 }, { WORLD_RADIUS - 32, -WORLD_RADIUS }, { -WORLD_RADIUS, WORLD_RADIUS - 32 } };
    std::vector<uint16_t> blocks;
    const auto add = [&](World &world, int x, int z) {
        constexpr int side = 32;
        const Extent e = extent_of(world.dimension);
        const int height = std::min(e.top, 192) - e.bottom;
        blocks.assign(size_t(side) * side * height, AIR);
        world.build({ x, e.bottom, z, side, height, side, blocks.data() });
        for (const uint16_t block : blocks) hash = (hash ^ block) * 0x100000001B3u;
    };
    for (const uint32_t seed : { 1u, 20261221u, 0xFFFFFFFFu }) for (int d = 0; d < DIMENSIONS; ++d) {
        World world(Dimension(d), seed, 8);
        for (const auto &at : corner) add(world, at[0], at[1]);
    }
    for (int b = 0; b < BIOME_COUNT; ++b) {
        World world(Dimension(dimension_of(Biome(b))), 738, 8);
        const Place p = world.arrive_in(Biome(b), 0, 0);
        if (p.found) add(world, p.x - 16, p.z - 16);
    }
    for (int k = 0; k < STRUCTURE_KINDS; ++k) {
        World world(dimension_of(StructureKind(k)), 738, 8);
        const Place p = world.find_structure(StructureKind(k), 0, 0);
        if (p.found) add(world, p.x - 16, p.z - 16);
    }
    return hash;
}
constexpr uint64_t REFERENCE_FINGERPRINT = 0x6ee42679849820eau;
} // namespace cairn
