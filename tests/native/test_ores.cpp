#include "../../native/sandbox_world/core/world.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace cairn;

// How many blocks a vein of each size has in solid rock. Worked out apart from this code, with
// the rules of Java Edition in floating point numbers and a million veins of the small sizes.
struct Typical { int size; double blocks; };
static constexpr Typical TYPICAL[] = { { 3, 0.460 }, { 4, 2.000 }, { 7, 4.96 }, { 8, 5.69 }, { 9, 6.77 }, { 10, 8.40 }, { 12, 11.61 }, { 14, 15.25 }, { 17, 22.15 }, { 20, 32.87 }, { 33, 112.3 }, { 64, 682.3 } };
static double typical(int size) {
    for (const Typical &t : TYPICAL) if (t.size == size) return t.blocks;
    assert(false);
    return 0;
}

static void check_shapes() {
    std::vector<VeinColumn> columns;
    for (const Typical &t : TYPICAL) {
        const Swell swell(t.size);
        const int veins = t.size > 20 ? 6000 : 120000;
        long blocks = 0;
        for (int n = 0; n < veins; ++n) {
            columns.clear();
            shape_vein(t.size, swell, mix_bits(uint32_t(n)), columns);
            for (const VeinColumn &c : columns) {
                assert(c.cells != 0 && std::abs(c.x) < VEIN_REACH && std::abs(c.z) < VEIN_REACH);
                blocks += __builtin_popcount(c.cells);
            }
        }
        const double average = double(blocks) / veins;
        if (std::abs(average / t.blocks - 1) > 0.015) std::cout << "A vein of size " << t.size << " has " << average << " blocks in place of " << t.blocks << std::endl;
        assert(std::abs(average / t.blocks - 1) <= 0.015);
    }
    for (int n = 0; n < 1000; ++n) {
        columns.clear();
        shape_crumbs(3, mix_bits(uint32_t(n)), columns);
        assert(columns.size() <= 3);
        for (const VeinColumn &c : columns) assert(__builtin_popcount(c.cells) == 1 && std::abs(c.x) <= 2 && std::abs(c.z) <= 2);
    }
}

// Each lode alone in a world of solid rock has as many blocks as its numbers say, spread over its
// heights as they say, and no split of the world changes where they are.
static void check_lodes() {
    constexpr int SQUARES = 8, SIDE = 16 * SQUARES, BOTTOM = -64, HEIGHT = 384;
    static const auto of_each = [](const auto &lodes) {
        int number = 0;
        for (const Lode &lode : lodes) {
            const Lode alone[1] = { lode };
            VeinCache whole(738u + uint32_t(number), alone, 16), parts(738u + uint32_t(number), alone, 4);
            std::vector<uint8_t> found(size_t(SIDE) * SIDE * HEIGHT), again(found.size());
            const auto lay = [&](VeinCache &cache, std::vector<uint8_t> &to, int size) {
                for (int z = 0; z < SIDE; z += size) for (int x = 0; x < SIDE; x += size) for (int y = BOTTOM; y < BOTTOM + HEIGHT; y += 2 * size) {
                    std::vector<uint16_t> cells(size_t(size) * size * HEIGHT, STONE);
                    cache.lay(x, y, z, size, 2 * size, size, [&](int i, int k) { return &cells[size_t((k - z) * size + i - x) * HEIGHT] - BOTTOM; }, [](const Lode &, int, int, int) { return true; }, [](int, int, int) { return true; },
                            [&](uint16_t &cell, const Lode &, auto is_shy) {
                                const size_t at = size_t(&cell - cells.data()), column = at / HEIGHT;
                                assert(int(at % HEIGHT) + BOTTOM >= y && int(at % HEIGHT) + BOTTOM < y + 2 * size);
                                to[(size_t(z + int(column) / size) * SIDE + size_t(x + int(column) % size)) * HEIGHT + at % HEIGHT] = is_shy() ? 2 : 1;
                            });
                }
            };
            lay(whole, found, 16);
            lay(parts, again, 8);
            assert(found == again);
            double blocks = 0, hidden = 0, height = 0;
            int lowest = 1000, highest = -1000;
            for (size_t n = 0; n < found.size(); ++n) {
                if (found[n] == 0) continue;
                const int y = int(n % HEIGHT) + BOTTOM;
                ++blocks;
                hidden += found[n] == 2;
                height += y;
                lowest = std::min(lowest, y);
                highest = std::max(highest, y);
            }
            assert(blocks > 0 && lowest >= lode.lowest - VEIN_BELOW && highest <= lode.highest + VEIN_ABOVE);
            // Next to the open air as many are missing as they are shy.
            assert(lode.shy == 0 ? hidden == 0 : lode.shy == 100 ? hidden == blocks : std::abs(hidden / blocks - lode.shy / 100.0) < 0.1);
            if (lode.shape == Lode::VEIN && lode.tries / lode.one_in > 0) {
                // The share of the veins that lies in this world of rock, and their middle height there.
                double inside = 0, middle = 0, all = 0;
                const int range = lode.highest - lode.lowest;
                for (int y = lode.lowest; y <= lode.highest; ++y) {
                    const double share = lode.spread == Lode::EVEN ? 1 : 1 + std::min(y - lode.lowest, lode.highest - y) / 1.0;
                    all += share;
                    if (y < BOTTOM || y >= BOTTOM + HEIGHT) continue;
                    inside += share;
                    middle += share * (y - 1);
                }
                const double expected = SQUARES * SQUARES * lode.tries * typical(lode.size) * inside / all;
                // Where many meet they hide each other.
                assert(blocks < expected * 1.15 && blocks > expected * 0.8);
                assert(std::abs(height / blocks - middle / inside) < std::max(6.0, range * 0.06));
            }
            ++number;
        }
    };
    of_each(OVERWORLD_LODES);
    of_each(NETHER_LODES);
}

// What is where in real land: how much of each ore, at which heights and in which rock.
struct Count { long all = 0, height[384]{}; };
static void check_land() {
    std::vector<Count> land(BLOCK_COUNT);
    constexpr int SIDE = 16, PLACES = 50;
    long badlands_gold = 0, badlands = 0, emeralds = 0, mountains = 0;
    for (const uint32_t seed : { 738u, 1u, 20261221u }) {
        World world(OVERWORLD, seed, 16);
        std::vector<uint16_t> blocks(size_t(SIDE) * SIDE * (WORLD_TOP - WORLD_BOTTOM));
        const auto sample = [&](int x, int z, const auto &visit) {
            std::fill(blocks.begin(), blocks.end(), uint16_t(AIR));
            world.build({ x, WORLD_BOTTOM, z, SIDE, WORLD_TOP - WORLD_BOTTOM, SIDE, blocks.data() });
            for (size_t n = 0; n < blocks.size(); ++n) visit(blocks[n], int(n % size_t(WORLD_TOP - WORLD_BOTTOM)) + WORLD_BOTTOM);
        };
        for (int n = 0; n < PLACES; ++n) {
            const uint32_t h = hash_cell(77, n, 3);
            sample(16 * (int(h % 800) - 400), 16 * (int((h >> 14) % 800) - 400), [&](uint16_t b, int y) { ++land[b].all; ++land[b].height[y - WORLD_BOTTOM]; });
        }
        for (const Biome biome : { BADLANDS, JAGGED_PEAKS }) {
            const Place p = world.arrive_in(biome, 0, 0);
            assert(p.found);
            for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) {
                sample(floor_div(p.x, 16) * 16 + 16 * i, floor_div(p.z, 16) * 16 + 16 * k, [&](uint16_t b, int y) {
                    if (biome == BADLANDS && y >= 34) badlands_gold += b == GOLD_ORE;
                    if (biome == JAGGED_PEAKS) emeralds += b == EMERALD_ORE || b == DEEP_EMERALD_ORE;
                });
                ++(biome == BADLANDS ? badlands : mountains);
            }
        }
    }
    const auto between = [&](Block b, int from, int to) { long sum = 0; for (int y = from; y <= to; ++y) sum += land[b].height[y - WORLD_BOTTOM]; return sum; };
    const auto both = [&](Block b, int from, int to) { return between(b, from, to) + between(Block(b + 1), from, to); };
    const auto a_square = [&](Block b) { return double(land[b].all + land[b + 1].all) / (3 * PLACES); };
    for (const Block b : { COAL_ORE, COPPER_ORE, IRON_ORE, GOLD_ORE, REDSTONE_ORE, LAPIS_ORE, DIAMOND_ORE }) std::cout << BLOCKS[b].name << " " << a_square(b) << (b == DIAMOND_ORE ? " blocks for every 16 x 16 columns\n" : ", ");
    // Granite and its like reach a little below zero, and tuff a little above. The rock decides which form an ore takes.
    for (const Block b : { COAL_ORE, COPPER_ORE, IRON_ORE, GOLD_ORE, REDSTONE_ORE, LAPIS_ORE, DIAMOND_ORE })
        assert(between(b, WORLD_BOTTOM, -10) == 0 && between(Block(b + 1), 12, WORLD_TOP - 1) == 0);
    assert(both(COAL_ORE, WORLD_BOTTOM, -5) == 0 && both(COAL_ORE, 100, 319) > 0);
    // Iron is common around 16 and rarer above 60 until the mountains begin.
    assert(both(IRON_ORE, 8, 24) > 2 * both(IRON_ORE, 60, 76) && both(IRON_ORE, 100, 319) > 0);
    // Diamonds and redstone grow more common all the way down.
    for (const Block b : { DIAMOND_ORE, REDSTONE_ORE }) assert(both(b, 18, 319) == 0 && 2 * both(b, -64, -33) > 3 * both(b, -32, 17));
    assert(both(LAPIS_ORE, 66, 319) == 0 && both(COPPER_ORE, 40, 56) > 2 * both(COPPER_ORE, -16, 0));
    assert(double(badlands_gold) / double(badlands) > 20 && double(emeralds) / double(mountains) > 5);
}

// Great veins are rare, but there are some, of both kinds, and no split of the world changes them.
static void check_great_veins() {
    int copper = 0, iron = 0, places = 0;
    for (int z = -25; z < 25; ++z) for (int x = -25; x < 25; ++x) {
        int of_copper = 0, of_iron = 0, raw = 0, filler = 0;
        std::vector<uint16_t> whole(64 * 64 * 112, AIR), parts(whole.size(), AIR);
        const auto count = [&](int wx, int y, int wz, uint16_t b) {
            whole[size_t(((wz - z * 64) * 64 + wx - x * 64) * 112 + y + 61)] = b;
            assert(y >= GreatVeins::BOTTOM && y <= GreatVeins::TOP);
            assert(b == GRANITE || b == COPPER_ORE || b == RAW_COPPER_BLOCK ? y >= GreatVeins::COPPER_FROM : y <= GreatVeins::IRON_TO && (b == TUFF || b == DEEP_IRON_ORE || b == RAW_IRON_BLOCK));
            of_copper += b == COPPER_ORE;
            of_iron += b == DEEP_IRON_ORE;
            raw += b == RAW_COPPER_BLOCK || b == RAW_IRON_BLOCK;
            filler += b == GRANITE || b == TUFF;
        };
        GreatVeins::lay(738, x * 64, -61, z * 64, 64, 112, 64, count);
        copper += of_copper > 100;
        iron += of_iron > 100;
        if (of_copper + of_iron <= 100) continue;
        assert(filler > 2 * (of_copper + of_iron) && raw * 10 < of_copper + of_iron);
        if (++places > 20) continue;
        for (int k = 0; k < 64; k += 13) for (int i = 0; i < 64; i += 9) for (int y = -61; y < 51; y += 17)
            GreatVeins::lay(738, x * 64 + i, y, z * 64 + k, std::min(9, 64 - i), std::min(17, 51 - y), std::min(13, 64 - k), [&](int wx, int wy, int wz, uint16_t b) { parts[size_t(((wz - z * 64) * 64 + wx - x * 64) * 112 + wy + 61)] = b; });
        assert(whole == parts);
    }
    std::cout << "Of 2,500 pieces of 64 x 64 columns " << copper << " have a great vein of copper and " << iron << " one of iron\n";
    assert(copper > 60 && copper < 700 && iron > 60 && iron < 700);
}

int main() {
    check_shapes();
    check_lodes();
    check_great_veins();
    check_land();
    std::cout << "Ores are as many, as large and as deep as they should be\n";
}
