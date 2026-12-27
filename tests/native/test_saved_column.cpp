#include "../../native/sandbox_world/core/items.h"
#include "../../native/sandbox_world/core/world.h"
#include <cassert>
#include <iostream>
#include <map>
#include <random>
#include <tuple>

using namespace cairn;

static std::vector<uint16_t> random_cube(std::mt19937 &random, int kinds) {
    std::vector<uint16_t> blocks(CUBE_CELLS);
    for (int n = 0; n < CUBE_CELLS; ++n) blocks[n] = uint16_t((n < kinds ? n : int(random() % uint32_t(kinds))) * 13 % 60000);
    std::shuffle(blocks.begin(), blocks.end(), random);
    return blocks;
}
// What goes into a cube comes out again, and damage is noticed.
static void check_cubes() {
    std::mt19937 random(11);
    for (const int kinds : { 1, 2, 3, 4, 5, 16, 17, 255, 256, 257, 4096 }) {
        const std::vector<uint16_t> blocks = random_cube(random, kinds);
        Bytes packed;
        pack_cube(blocks.data(), packed);
        assert(packed.size() == size_t(2 + 2 * kinds + CUBE_CELLS / 8 * bits_for(kinds)));
        std::vector<uint16_t> found(CUBE_CELLS, 7);
        const uint8_t *end = packed.data() + packed.size();
        assert(unpack_cube(packed.data(), end, found.data()) == end && found == blocks && unpack_cube(packed.data(), end, nullptr) == end);
        for (const size_t cut : { size_t(0), size_t(1), packed.size() / 2, packed.size() - 1 }) assert(unpack_cube(packed.data(), packed.data() + cut, found.data()) == nullptr);
    }
    Bytes packed;
    pack_cube(random_cube(random, 3).data(), packed);
    packed.back() = 0xFF; // Its cells now name a fourth kind.
    std::vector<uint16_t> found(CUBE_CELLS);
    assert(unpack_cube(packed.data(), packed.data() + packed.size(), found.data()) == nullptr);
    packed[0] = packed[1] = 0;
    assert(unpack_cube(packed.data(), packed.data() + packed.size(), nullptr) == nullptr);
}

// Worlds saved by an earlier version have to stay readable. If this fails, the format
// or the number of a block has changed: do not touch the constants, undo the change.
static void check_format() {
    const auto checksum = [](const Bytes &bytes) {
        uint64_t hash = 0xCBF29CE484222325u;
        for (const uint8_t b : bytes) hash = (hash ^ b) * 0x100000001B3u;
        return hash;
    };
    Bytes packed;
    std::vector<uint16_t> blocks(CUBE_CELLS);
    for (const int kinds : { 1, 2, 3, 9, 40, 300 }) {
        for (int n = 0; n < CUBE_CELLS; ++n) blocks[n] = uint16_t(hash_cell(5, n, kinds) % uint32_t(kinds));
        pack_cube(blocks.data(), packed);
    }
    std::vector<uint16_t> column(size_t(CUBE) * CUBE * 48);
    for (size_t n = 0; n < column.size(); ++n) column[n] = uint16_t(hash_cell(6, int(n), 0) % (n % 48 < 16 ? 1u : 5u));
    const Bytes whole = change_column(pack_column(column.data(), 48), { { 3, 20, 5, 77 }, { 0, 47, 15, 12 } });
    assert(whole[0] == 3 && find_notes(whole) == whole.data() + whole.size());
    packed.insert(packed.end(), whole.begin(), whole.end());
    static constexpr const char *CODES[] = {
#define X(id, ...) #id,
        CAIRN_BLOCKS(X)
#undef X
    };
    static constexpr const char *THING_CODES[] = {
#define X(id, ...) #id,
        CAIRN_THINGS(X)
#undef X
    };
    static constexpr const char *PLACES[] = {
#define X(id, name, grass, leaves, water) #id,
        CAIRN_BIOMES(X)
#undef X
    };
    const auto spell = [](const char *const *codes, int from, int to, Bytes &names) {
        for (int n = from; n < to; ++n) for (const char *c = codes[n]; ; ++c) { names.push_back(uint8_t(*c)); if (*c == 0) break; }
    };
    // The blocks and places of save format 1, the blocks that came with format 2, the blocks and things of formats 3, 4, 5 and 6, and the blocks of format 7.
    Bytes names, added, crafted, eaten, bred, passed, built;
    spell(CODES, 0, 191, names);
    spell(PLACES, 0, 62, names);
    spell(CODES, 191, 213, added);
    spell(CODES, 213, 280, crafted);
    spell(THING_CODES, 0, 51, crafted);
    spell(CODES, 280, 282, eaten);
    spell(THING_CODES, 51, 60, eaten);
    spell(CODES, 282, PORTAL_X, bred);
    spell(THING_CODES, 60, FLINT_AND_STEEL - FIRST_THING, bred);
    spell(CODES, PORTAL_X, PORTAL_Z + 1, passed);
    spell(THING_CODES, FLINT_AND_STEEL - FIRST_THING, FLINT_AND_STEEL - FIRST_THING + 1, passed);
    spell(CODES, PORTAL_Z + 1, CRACKED_BLACKSTONE_BRICKS + 1, built);
    std::cout << PORTAL_X << " blocks and " << FLINT_AND_STEEL - FIRST_THING << " things before format 6, bred 0x" << std::hex << checksum(bred) << ", passed 0x" << checksum(passed) << ", built 0x" << checksum(built) << std::dec << std::endl;
    std::cout << std::hex << "Format 0x" << checksum(packed) << ", names 0x" << checksum(names) << ", added 0x" << checksum(added) << ", crafted 0x" << checksum(crafted) << ", eaten 0x" << checksum(eaten) << std::dec << std::endl;
    assert(checksum(packed) == 0x691045b2cba2c5e4u && checksum(names) == 0xff7444ce4ec78d16u && checksum(added) == 0x6daa4dca8838c974u && checksum(crafted) == 0x859826d511d02da6u && checksum(eaten) == 0xe012d1b7713beebdu);
    assert(checksum(bred) == 0x9ede42338ef7e8e7u && checksum(passed) == 0x60f0608bdbd40b26u && checksum(built) == 0xfdf1b40c1e8ff66fu);
}

// Whole columns of all three worlds, as they are and with changes.
static void check_columns() {
    std::mt19937 random(3);
    for (int d = 0; d < DIMENSIONS; ++d) {
        World world(Dimension(d), 738, 16);
        const Extent e = extent_of(Dimension(d));
        const int height = e.top - e.bottom, cubes = height / CUBE;
        size_t bytes = 0;
        for (int n = 0; n < 24; ++n) {
            const int cx = int(random() % 400) - 200, cz = int(random() % 400) - 200;
            const Bytes column = world.write_column(cx, cz);
            bytes += column.size();
            std::vector<uint16_t> expected(CUBE_CELLS), found(CUBE_CELLS);
            std::map<std::tuple<int, int, int>, uint16_t> changed;
            std::vector<BlockChange> changes;
            for (int i = 0; i < 300; ++i) {
                const BlockChange c{ int(random() % 16), int(random() % 3 * 40 + random() % 8), int(random() % 16), uint16_t(random() % BLOCK_COUNT) };
                changes.push_back(c);
                changed[{ c.x, c.y, c.z }] = c.block;
            }
            const Bytes after = change_column(column, changes);
            for (int c = 0; c < cubes; ++c) {
                std::fill(expected.begin(), expected.end(), uint16_t(AIR));
                world.build({ cx * CUBE, e.bottom + c * CUBE, cz * CUBE, CUBE, CUBE, CUBE, expected.data() });
                assert(read_cube(column, c, found.data()) && found == expected);
                for (const auto &[at, block] : changed) if (const auto [x, y, z] = at; y / CUBE == c) expected[y % CUBE + CUBE * (x + CUBE * z)] = block;
                assert(read_cube(after, c, found.data()) && found == expected);
            }
            const uint8_t *notes = find_notes(column), *kept = find_notes(after);
            assert(notes != nullptr && column[0] == cubes && !read_cube(column, cubes, found.data()) && size_t(column.data() + column.size() - notes) == (d == OVERWORLD ? SQUARE_NOTES : BIOME_NOTES));
            assert(std::equal(notes, column.data() + column.size(), kept, after.data() + after.size()));
            Bytes damaged(column.begin(), column.begin() + 5);
            assert(find_notes(damaged) == nullptr && change_column(damaged, changes).empty() && change_column({}, changes).empty());
        }
        std::cout << "World " << d << ": " << bytes / 24 << " bytes for a column before they are compressed\n";
    }
}

// Another version of the generator tells the same about a place from its notes alone:
// here one with another seed.
static void check_notes() {
    for (int d = 0; d < DIMENSIONS; ++d) {
        World world(Dimension(d), 738, 16), writer(Dimension(d), 738, 16), later(Dimension(d), 5, 16);
        Bytes column;
        later.set_recall([&](int square_x, int square_z) -> Memory {
            column = writer.write_column(square_x, square_z);
            return { SAME_LAND_SINCE - 1, find_notes(column) };
        });
        std::mt19937 random(8);
        for (int n = 0; n < 12; ++n) {
            const int x = (int(random() % 200) - 100) * REGION, y = (int(random() % 6) - 2) * REGION, z = (int(random() % 200) - 100) * REGION;
            Surroundings expected, found;
            world.describe(x, y, z, expected);
            later.describe(x, y, z, found);
            assert(std::memcmp(expected.colours, found.colours, sizeof found.colours) == 0 && expected.height == found.height && expected.lowest == found.lowest);
            for (int i = 0; i < 40; ++i) {
                const int a = x + int(random() % 64) - 16, b = int(random() % 200) - 60, c = z + int(random() % 64) - 16;
                assert(world.biome(a, b, c) == later.biome(a, b, c) && world.depth(a, b, c) == later.depth(a, b, c));
            }
        }
    }
}

int main() {
    check_cubes();
    check_format();
    check_columns();
    check_notes();
    std::cout << "Columns come out of a file as they went in, also for later versions\n";
}
