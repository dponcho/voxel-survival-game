#include "../../native/sandbox_world/core/world.h"
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <set>
#include <tuple>
#include <vector>

using namespace cairn;

// A box of finished blocks, kept for repeated lookups.
struct Sample {
    BlockBox box;
    std::vector<uint16_t> blocks;
    Sample(World &world, int x, int y, int z, int size_x, int size_y, int size_z) : box{ x, y, z, size_x, size_y, size_z, nullptr }, blocks(size_t(size_x) * size_y * size_z, AIR) {
        box.blocks = blocks.data();
        world.build(box);
    }
    uint16_t at(int x, int y, int z) const { return box.at(x, y, z); }
};

// The sky is known to reach down to the topmost block in each column that takes light away,
// without any blocks being made. Believing that it ends a little higher does little harm,
// because light gets the rest of the way from there. The other way round, places under a
// roof would lie in the sun.
static void check_skyline(uint32_t seed) {
    World world(OVERWORLD, seed, 32);
    constexpr int height = WORLD_TOP - WORLD_BOTTOM;
    int columns = 0, too_high = 0;
    for (int b = 0; b < BIOME_COUNT; ++b) {
        if (dimension_of(Biome(b)) != OVERWORLD) continue;
        const Place p = world.arrive_in(Biome(b), 0, 0);
        if (!p.found) continue;
        for (int dz = -1; dz <= 1; ++dz) for (int dx = -1; dx <= 1; ++dx) {
            const int x = floor_div(p.x, CUBE) + dx, z = floor_div(p.z, CUBE) + dz;
            Skyline open_from, by_blocks;
            world.skyline(x, z, open_from);
            const Sample s(world, x * CUBE, WORLD_BOTTOM, z * CUBE, CUBE, height, CUBE);
            look_for_sky(WORLD_BOTTOM, height / CUBE, [&](int number, uint16_t *blocks) {
                for (int column = 0; column < CUBE * CUBE; ++column) std::copy_n(&s.blocks[size_t(column * height + number * CUBE)], CUBE, blocks + column * CUBE);
            }, by_blocks);
            for (int column = 0; column < CUBE * CUBE; ++column) {
                assert(open_from[column] >= by_blocks[column]);
                too_high += open_from[column] > by_blocks[column];
                ++columns;
            }
        }
    }
    assert(columns > 80000 && too_high * 1000 < columns);
}

// The same blocks come out however the world is cut into boxes.
static void check_splits(Dimension d, uint32_t seed, int x, int z) {
    World world(d, seed, 16), other(d, seed, 4);
    const Extent e = extent_of(d);
    const int low = d == OVERWORLD ? 24 : e.bottom - 1, height = d == OVERWORLD ? 120 : 130;
    constexpr int side = 40;
    const Sample whole(world, x, low, z, side, height, side);
    std::vector<uint16_t> pieces(whole.blocks.size(), 0xFFFF);
    for (int k = side - 8; k >= 0; k -= 8) for (int i = side - 5; i >= 0; i -= 5) for (int j = height - 10; j >= 0; j -= 10) {
        const Sample piece(other, x + i, low + j, z + k, 5, 10, 8);
        for (int c = 0; c < 8; ++c) for (int a = 0; a < 5; ++a) for (int b = 0; b < 10; ++b)
            pieces[size_t(j + b + height * (i + a + side * (k + c)))] = piece.at(x + i + a, low + j + b, z + k + c);
    }
    assert(pieces == whole.blocks);
    for (int n = 0; n < 60; ++n) {
        const uint32_t h = hash_cell(seed ^ 0xBEEFu, n, x);
        const int i = x + int(h % side), k = z + int((h >> 8) % side), j = low + int((h >> 16) % height);
        assert(other.block(i, j, k) == whole.at(i, j, k));
    }
}

// Water and lava have a bed and banks, plants have ground or something to hang from, and the world has a floor.
static void check_sense(uint32_t seed, int x, int z) {
    World world(OVERWORLD, seed, 16);
    constexpr int side = 48;
    const Sample s(world, x, WORLD_BOTTOM, z, side, WORLD_TOP - WORLD_BOTTOM, side);
    for (int k = z; k < z + side; ++k) for (int i = x; i < x + side; ++i) {
        assert(s.at(i, WORLD_BOTTOM, k) == BEDROCK && s.at(i, WORLD_TOP - 1, k) == AIR);
        for (int y = WORLD_BOTTOM + 1; y < WORLD_TOP - 1; ++y) {
            const uint16_t b = s.at(i, y, k), below = s.at(i, y - 1, k), above = s.at(i, y + 1, k);
            assert(b < BLOCK_COUNT);
            if (is_water(b) || is_lava(b)) {
                const auto is_same = [&](uint16_t other) { return is_water(b) ? is_water(other) : is_lava(other); };
                const auto holds = [&](uint16_t other) { return is_cube(other) || shape_of(other) == Shape::LATTICE || is_same(other); };
                assert(y < SEA && holds(below) && (b == WATER_TOP || b == LAVA_TOP ? !is_same(above) : holds(above)));
                for (const auto &d : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                    if (i + d.first >= x && i + d.first < x + side && k + d.second >= z && k + d.second < z + side) assert(holds(s.at(i + d.first, y, k + d.second)));
            }
            if (needs_ground(b)) assert(is_solid(below) || (below == b && stacks(b)) || (floats(b) && is_water(below)));
            if (hangs(b)) assert(is_solid(above) || hangs(above));
            if (const int cling = clings_to(b); cling >= 0 && !trails(b)) {
                const int a = i + (cling == 1) - (cling == 0), c = k + (cling == 3) - (cling == 2);
                if (a >= x && a < x + side && c >= z && c < z + side) assert(is_cube(s.at(a, y, c)));
            }
        }
    }
}

// No region of natural land comes near the limit that refuses edits.
static int most_faces(World &world, int x, int z) {
    int most = 0;
    const Extent e = extent_of(world.dimension);
    for (int y = e.bottom; y < std::min(e.top, 256); y += REGION) most = std::max(most, count_faces(Sample(world, x - 1, y - 1, z - 1, REGION_SIDE, REGION_SIDE, REGION_SIDE).blocks.data()));
    assert(most < MAX_FACES * 3 / 4);
    return most;
}

// Every biome exists, and one can arrive in it.
static void check_biomes(uint32_t seed) {
    World world(OVERWORLD, seed, 16);
    std::set<int> seen;
    int land = 0, total = 0;
    for (int z = -WORLD_RADIUS; z < WORLD_RADIUS; z += 40) for (int x = -WORLD_RADIUS; x < WORLD_RADIUS; x += 40) {
        const Climate c = climate_at(seed, x, z);
        const Biome b = biome_of(c);
        assert(dimension_of(b) == OVERWORLD && !is_cave_biome(b));
        seen.insert(b);
        ++total;
        land += c.continents > part(-0.19);
    }
    const double share = double(land) / total;
    assert(share > 0.55 && share < 0.88);
    int most = 0;
    double farthest = 0;
    for (int b = 0; b < BIOME_COUNT; ++b) if (dimension_of(Biome(b)) == OVERWORLD && !is_cave_biome(Biome(b))) {
        const Place p = find_biome(seed, Biome(b), 0, 0);
        if (!p.found) { assert(b == MUSHROOM_FIELDS || b == WINDSWEPT_SAVANNA || !seen.count(b)); continue; } // Rare ones may lack a wide patch.
        const Place to = world.landing(p.x, p.z);
        assert(to.found && std::abs(to.x - p.x) <= 24 && std::abs(to.z - p.z) <= 24);
        const Sample s(world, to.x, to.y - 1, to.z, 1, 3, 1);
        assert(!is_solid(s.at(to.x, to.y, to.z)) && !is_solid(s.at(to.x, to.y + 1, to.z)) && s.at(to.x, to.y - 1, to.z) != AIR && s.at(to.x, to.y - 1, to.z) != POWDER_SNOW);
        farthest = std::max(farthest, std::hypot(double(to.x), double(to.z)));
        if (seed == 738) most = std::max(most, most_faces(world, floor_div(p.x, REGION) * REGION, floor_div(p.z, REGION) * REGION));
        if (seed == 738) check_sense(seed, p.x - 24, p.z - 24);
    }
    const Place start = world.spawn();
    assert(start.found && std::hypot(double(start.x), double(start.z)) < 1200 && is_mild(world.biome(start.x, start.y, start.z)));
    assert(is_solid(world.block(start.x, start.y - 1, start.z)) && !is_solid(world.block(start.x, start.y, start.z)));
    std::cout << "Seed " << seed << ": " << seen.size() << " biomes, " << std::setprecision(3) << 100 * share << "% land, all within " << farthest / 1000 << " km of the centre"
              << (most ? ", at most " + std::to_string(most) + " faces in a region" : "") << "\n";
}

// Every biome of caves has halls to arrive in, dressed as they should be.
static void check_cave_biomes(uint32_t seed) {
    World world(OVERWORLD, seed, 16);
    struct Look { Biome biome; std::vector<Block> blocks; };
    for (const Look &look : { Look{ LUSH_CAVES, { MOSS, MOSS_COVER, CAVE_VINES, GLOW_BERRIES, AZALEA, GRASS } },
                 Look{ DRIPSTONE_CAVES, { DRIPSTONE, STALAGMITE_TIP, STALACTITE_TIP } }, Look{ DEEP_DARK, { SCULK, SCULK_VEIN, SCULK_SENSOR, DEEPSLATE } } }) {
        std::set<uint16_t> seen;
        for (const auto &from : { std::pair<int, int>{ 0, 0 }, { 3000, -3000 }, { -3000, 2000 } }) {
            const Place p = world.arrive_in(look.biome, from.first, from.second);
            assert(p.found && world.biome(p.x, p.y, p.z) == look.biome && world.depth(p.x, p.y, p.z) > CAVE_BIOME_DEPTH);
            assert(!is_cave_biome(world.biome(p.x, 200, p.z)) && world.depth(p.x, 200, p.z) == 0);
            const Sample s(world, p.x - 32, p.y - 16, p.z - 32, 64, 48, 64);
            assert(is_solid(s.at(p.x, p.y - 1, p.z)) && !is_solid(s.at(p.x, p.y, p.z)) && !is_solid(s.at(p.x, p.y + 1, p.z)));
            seen.insert(s.blocks.begin(), s.blocks.end());
            check_sense(seed, p.x - 24, p.z - 24);
            most_faces(world, floor_div(p.x, REGION) * REGION, floor_div(p.z, REGION) * REGION);
        }
        for (const Block b : look.blocks) assert(seen.count(b));
    }
}

// Small things that belong to one biome do grow there.
static void check_details(uint32_t seed) {
    World world(OVERWORLD, seed, 32);
    struct Detail { Biome biome; std::vector<Block> blocks; };
    for (const Detail &detail : { Detail{ FLOWER_FOREST, { CORNFLOWER, LILY_OF_THE_VALLEY } }, Detail{ TAIGA, { SWEET_BERRIES } }, Detail{ WARM_OCEAN, { SEA_PICKLES } },
                 Detail{ DEEP_FROZEN_OCEAN, { BLUE_ICE, PACKED_ICE } }, Detail{ MEADOW, { BEE_NEST } }, Detail{ MANGROVE_SWAMP, { PROPAGULE } }, Detail{ JUNGLE, { COCOA_WEST, COCOA_SOUTH } },
                 Detail{ GROVE, { POWDER_SNOW } }, Detail{ SNOWY_SLOPES, { POWDER_SNOW } } }) {
        std::set<uint16_t> seen;
        for (const auto &from : { std::pair<int, int>{ 0, 0 }, { 3000, -3000 }, { -3000, 2000 } }) {
            const Place p = world.arrive_in(detail.biome, from.first, from.second);
            assert(p.found);
            const Sample s(world, p.x - 96, SEA - 24, p.z - 96, 192, 100, 192);
            seen.insert(s.blocks.begin(), s.blocks.end());
        }
        for (const Block b : detail.blocks) assert(seen.count(b));
    }
}

// Geodes are closed all around, or open through a gap in one side only. No cave is
// filled by one, and nothing around them hangs in the air.
static void check_geodes(uint32_t seed) {
    World world(OVERWORLD, seed, 64);
    SquareCache squares(seed);
    constexpr int side = 720;
    const std::vector<Geode> found = geodes_near(squares, { -side / 2, WORLD_BOTTOM, -side / 2, side, 120, side, nullptr });
    int cracked = 0;
    for (const Geode &g : found) {
        constexpr int R = Geode::REACH + 1, across = 2 * R + 1;
        const Sample s(world, g.x - R, g.y - R, g.z - R, across, across, across);
        std::set<uint16_t> inside;
        int hollow = 0, gap = 0;
        for (int z = -R; z <= R; ++z) for (int x = -R; x <= R; ++x) for (int y = -R; y <= R; ++y) {
            const uint16_t b = g.block(g.x + x, g.y + y, g.z + z);
            if (b == BLOCK_COUNT) continue;
            assert(std::max({ std::abs(x), std::abs(y), std::abs(z) }) <= Geode::REACH && s.at(g.x + x, g.y + y, g.z + z) == b);
            inside.insert(b);
            if (is_cube(b)) continue;
            ++hollow;
            for (const auto &d : { std::tuple<int, int, int>{ 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } })
                gap += g.block(g.x + x + std::get<0>(d), g.y + y + std::get<1>(d), g.z + z + std::get<2>(d)) == BLOCK_COUNT;
        }
        assert(hollow > 60 && inside.count(SMOOTH_BASALT) && inside.count(CALCITE) && inside.count(AMETHYST) && inside.count(CRYSTALS) && inside.count(HANGING_CRYSTALS));
        assert(g.cracked ? gap > 0 && gap < 40 : gap == 0);
        cracked += g.cracked;
        check_sense(seed, g.x - 24, g.z - 24);
    }
    const double apart = double(side) * side / found.size();
    assert(apart > 5000 && apart < 16000 && cracked * 2 > int(found.size()));
    std::cout << "Seed " << seed << ": a geode in every " << int(apart) << " columns, " << cracked << " of " << found.size() << " cracked\n";
}

// Every ore lies in rock at its own heights: the deep ones only in deepslate, and
// emeralds only in mountains.
static void check_ores(uint32_t seed) {
    World world(OVERWORLD, seed, 16);
    std::vector<int> count(BLOCK_COUNT);
    constexpr int side = 16, places = 60;
    for (int n = 0; n < places; ++n) {
        const uint32_t h = hash_cell(77, n, 3);
        const int x = int(h % 12000) - 6000, z = int((h >> 14) % 12000) - 6000;
        const Sample s(world, x, WORLD_BOTTOM, z, side, WORLD_TOP - WORLD_BOTTOM, side);
        for (int k = z; k < z + side; ++k) for (int i = x; i < x + side; ++i) for (int y = WORLD_BOTTOM; y < WORLD_TOP; ++y) {
            const uint16_t b = s.at(i, y, k);
            ++count[b];
            for (const Ore &ore : ORES) {
                if (b != ore.block && b != ore.block + 1) continue;
                assert(y > ore.lowest - ORE_CUBE && y < ore.highest + ORE_CUBE && (b == ore.block ? y >= 0 : y < DEEPSLATE_TOP));
                if (ore.block == EMERALD_ORE) assert(is_mountainous(world.biome(i, 200, k)) || is_mountainous(world.biome(floor_div(i, ORE_CUBE) * ORE_CUBE, 200, floor_div(k, ORE_CUBE) * ORE_CUBE)));
            }
        }
    }
    const auto per_chunk = [&](Block ore) { return double(count[ore] + count[ore + 1]) / places; };
    assert(per_chunk(COAL_ORE) > 30 && per_chunk(IRON_ORE) > 25 && per_chunk(DIAMOND_ORE) > 1.5 && per_chunk(DIAMOND_ORE) < 9);
    assert(count[DEEP_GOLD_ORE] > count[GOLD_ORE] && count[COAL_ORE] > 20 * count[DEEP_COAL_ORE] && count[TUFF] > 0 && count[GRANITE] > 0);
    for (const Block b : { LICHEN, LICHEN_ABOVE, LICHEN_WEST, LICHEN_EAST, LICHEN_NORTH, LICHEN_SOUTH }) assert(count[b] > 0);
}

// How much of all halls below a piece of land one can get to without digging.
static double reachable_halls(uint32_t seed, int x, int z) {
    World world(OVERWORLD, seed, 32);
    SquareCache squares(seed, 32);
    constexpr int side = 384, high = 200;
    const Sample s(world, x, WORLD_BOTTOM, z, side, high, side);
    std::vector<uint8_t> seen(s.blocks.size());
    std::vector<size_t> next;
    const auto visit = [&](int i, int j, int k) {
        if (i < 0 || j < 0 || k < 0 || i >= side || j >= high || k >= side) return;
        const size_t at = j + size_t(high) * (i + size_t(side) * k);
        if (seen[at] || is_solid(s.blocks[at])) return;
        seen[at] = 1;
        next.push_back(at);
    };
    for (int k = 0; k < side; ++k) for (int i = 0; i < side; ++i) visit(i, high - 1, k);
    while (!next.empty()) {
        const size_t at = next.back();
        next.pop_back();
        const int j = int(at % high), i = int(at / high % side), k = int(at / high / side);
        visit(i + 1, j, k); visit(i - 1, j, k); visit(i, j + 1, k); visit(i, j - 1, k); visit(i, j, k + 1); visit(i, j, k - 1);
    }
    int halls = 0, reached = 0;
    for (int k = 0; k < side; ++k) for (int i = 0; i < side; ++i) {
        const Square &square = squares.around(x + i, z + k);
        const Span hall = square.hollows[HALL][(z + k - square.z) * Square::SIZE + x + i - square.x];
        if (!hall.is_open()) continue;
        ++halls;
        reached += seen[(hall.floor + hall.top) / 2 - WORLD_BOTTOM + size_t(high) * (i + size_t(side) * k)];
    }
    return halls > 0 ? double(reached) / halls : 0;
}

// Bamboo and mangroves stand close together, and one still gets through between them,
// on foot or swimming, without cutting anything.
static void check_thickets(uint32_t seed) {
    World world(OVERWORLD, seed, 16);
    for (const Biome b : { BAMBOO_JUNGLE, MANGROVE_SWAMP }) {
        const Place start = world.arrive_in(b, 0, 0);
        assert(start.found && world.biome(start.x, start.y, start.z) == b);
        constexpr int half = 40, side = 2 * half + 1, low = 40, height = 100;
        const Sample s(world, start.x - half, low, start.z - half, side, height, side);
        int columns = 0, special = 0, wet = 0;
        for (int k = 0; k < side; ++k) for (int i = 0; i < side; ++i) {
            const int x = start.x - half + i, z = start.z - half + k;
            if (world.biome(x, SEA, z) != b) continue;
            ++columns;
            bool found = false;
            for (int y = low; y < low + height; ++y) {
                const uint16_t block = s.at(x, y, z);
                found = found || (b == BAMBOO_JUNGLE ? block == BAMBOO : block == MANGROVE_ROOTS);
                wet += block == WATER_TOP;
                if (block == BAMBOO || block == BAMBOO_TOP) assert(is_solid(s.at(x, y - 1, z)));
            }
            special += found;
        }
        assert(columns > 600 && special * 20 > columns && special * 3 < columns && (b == BAMBOO_JUNGLE || (wet * 5 > columns && wet * 5 < 4 * columns)));
        const auto is_free = [&](int x, int y, int z) { return !is_solid(s.at(x, y, z)) && !is_solid(s.at(x, y + 1, z)); };
        std::vector<Place> way{ start };
        std::set<std::tuple<int, int, int>> seen{ { start.x, start.y, start.z } };
        int farthest = 0;
        for (size_t n = 0; n < way.size() && farthest < half - 1; ++n) {
            const Place p = way[n];
            farthest = std::max({ farthest, std::abs(p.x - start.x), std::abs(p.z - start.z) });
            for (const auto &d : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                const int x = p.x + d.first, z = p.z + d.second;
                int y = p.y + (is_free(x, p.y, z) ? 0 : 1);
                if (!is_free(x, y, z) || (y > p.y && is_solid(s.at(p.x, p.y + 2, p.z)))) continue;
                while (y > low + 1 && !is_solid(s.at(x, y - 1, z)) && !is_water(s.at(x, y, z))) --y;
                if (y > low + 1 && p.y - y < 4 && seen.insert({ x, y, z }).second) way.push_back({ x, y, z, true });
            }
        }
        assert(farthest == half - 1);
    }
}

// Caves and ravines can be entered from the surface, all over the world.
static void check_openings(uint32_t seed) {
    SquareCache squares(seed);
    int far_from_one = 0, places = 0;
    for (int z = -2000; z < 2000; z += 250) for (int x = -2000; x < 2000; x += 250) {
        bool land = false, open = false;
        for (int k = 0; k < 160; k += 16) for (int i = 0; i < 160; i += 16) {
            const Square &s = squares.around(x + i, z + k);
            land = land || s.lowest >= SEA;
            for (const bool mouth : s.mouth) open = open || mouth;
        }
        places += land;
        far_from_one += land && !open;
    }
    assert(places > 100 && far_from_one * 6 < places);
}

int main() {
    // Independent reference points for rounding below zero.
    assert(floor_div(-1, 16) == -1 && floor_div(-16, 16) == -1 && floor_div(-17, 16) == -2 && floor_div(15, 16) == 0);
    for (const uint32_t seed : { 738u, 1u, 20261221u }) {
        check_biomes(seed);
        check_thickets(seed);
        check_openings(seed);
        check_cave_biomes(seed);
        check_details(seed);
        check_geodes(seed);
        check_ores(seed);
        check_skyline(seed);
    }
    // Places that were wrong once: a pond half of water and half of lava, and lichen above an open cave mouth.
    check_sense(1302657532u, -4158, -5951);
    check_sense(386977619u, -5059, 2856);
    check_sense(443094727u, -102, 5650);
    assert(reachable_halls(738, -400, -200) > 0.7 && reachable_halls(5, -400, -200) > 0.7);
    for (const uint32_t seed : { 738u, 0xFFFFFFFFu }) for (const int d : { OVERWORLD, NETHER, THE_END }) {
        check_splits(Dimension(d), seed, -70, -20);
        check_splits(Dimension(d), seed, WORLD_RADIUS - 40, -WORLD_RADIUS);
    }
    check_splits(OVERWORLD, 738, -880, -640); // Snow on trees.
    check_splits(OVERWORLD, 738, -190, 270);  // Jungle.
    check_splits(OVERWORLD, 738, -250, 510);  // Bamboo.
    check_splits(OVERWORLD, 738, 130, 450);   // Mangroves.
    for (const Dimension d : { NETHER, THE_END }) {
        World world(d, 738, 1);
        const Place p = world.spawn();
        assert(p.found && is_solid(world.block(p.x, p.y - 1, p.z)) && !is_solid(world.block(p.x, p.y, p.z)) && !is_solid(world.block(p.x, p.y + 1, p.z)));
        int most = 0;
        for (int z = -64; z < 64; z += 32) for (int x = -64; x < 64; x += 32) most = std::max(most, most_faces(world, x, z));
        std::cout << (d == NETHER ? "Nether" : "End") << ": at most " << most << " faces in a region\n";
    }
    if (world_fingerprint() != REFERENCE_FINGERPRINT) {
        std::cout << "Generated worlds changed: 0x" << std::hex << world_fingerprint() << "\n";
        return 1;
    }
    std::cout << "Generated worlds are complete, sensible and unchanged\n";
}
