#include "../../native/sandbox_world/core/nether.h"
#include "../../native/sandbox_world/core/the_end.h"
#include <cassert>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

using namespace cairn;

constexpr int HEIGHT = 128, EDGE = 8192;
static_assert(NETHER_BOTTOM == 0 && NETHER_TOP == HEIGHT && END_BOTTOM == 0 && END_TOP == HEIGHT);

struct Nether {
    template <class Set>
    static void build(uint32_t seed, int x, int y, int z, int sx, int sy, int sz, Set set) { build_nether_box(seed, x, y, z, sx, sy, sz, set); }
};
struct TheEnd {
    template <class Set>
    static void build(uint32_t seed, int x, int y, int z, int sx, int sy, int sz, Set set) { build_end_box(seed, x, y, z, sx, sy, sz, set); }
};

// A box of blocks. The generators may set every one of them once at most, never to
// air, and nothing outside the height of their world.
struct Blocks {
    int x0, y0, z0, sx, sy, sz;
    std::vector<uint16_t> cells;
    Blocks(int x, int y, int z, int size_x, int size_y, int size_z) :
            x0(x), y0(y), z0(z), sx(size_x), sy(size_y), sz(size_z), cells(size_t(size_x) * size_t(size_y) * size_t(size_z), AIR) {}
    size_t cell(int i, int j, int k) const { return (size_t(k) * size_t(sx) + size_t(i)) * size_t(sy) + size_t(j); }
    uint16_t at(int x, int y, int z) const { return cells[cell(x - x0, y - y0, z - z0)]; } // In world coordinates.
    // Builds a part of the box, given relative to its corner.
    template <class World>
    void build(uint32_t seed, int i0, int j0, int k0, int size_x, int size_y, int size_z) {
        World::build(seed, x0 + i0, y0 + j0, z0 + k0, size_x, size_y, size_z, [&](int i, int j, int k, uint16_t block) {
            assert(i >= 0 && j >= 0 && k >= 0 && i < size_x && j < size_y && k < size_z);
            assert(y0 + j0 + j >= 0 && y0 + j0 + j < HEIGHT && block != AIR && block < BLOCK_COUNT);
            uint16_t &here = cells[cell(i0 + i, j0 + j, k0 + k)];
            assert(here == AIR);
            here = block;
        });
    }
    template <class World>
    static Blocks whole(uint32_t seed, int x, int y, int z, int size_x, int size_y, int size_z) {
        Blocks b(x, y, z, size_x, size_y, size_z);
        b.build<World>(seed, 0, 0, 0, size_x, size_y, size_z);
        return b;
    }
};

// The same blocks come out whole, in uneven pieces and one at a time, also below
// the floor and above the roof of the world.
template <class World>
static void check_pieces(uint32_t seed, int x, int z) {
    constexpr int side = 40, low = -5, height = HEIGHT + 12;
    const Blocks whole = Blocks::whole<World>(seed, x, low, z, side, height, side);
    Blocks pieces(x, low, z, side, height, side);
    // From the far corner back, in pieces of changing sizes.
    static constexpr int widths[] = { 13, 1, 16, 7, 3 }, heights[] = { 9, 31, 1, 16, 50, 33 };
    for (int k1 = side, c = 0; k1 > 0; ++c) {
        const int size_z = std::min(widths[c % 5], k1);
        for (int i1 = side, a = c; i1 > 0; ++a) {
            const int size_x = std::min(widths[(a + 2) % 5], i1);
            for (int j1 = height, b = a; j1 > 0; ++b) {
                const int size_y = std::min(heights[b % 6], j1);
                pieces.build<World>(seed, i1 - size_x, j1 - size_y, k1 - size_z, size_x, size_y, size_z);
                j1 -= size_y;
            }
            i1 -= size_x;
        }
        k1 -= size_z;
    }
    assert(whole.cells == pieces.cells);
    for (int n = 0; n < 250; ++n) {
        const uint32_t roll = hash_cell(seed ^ 0xBEEFu, n, x);
        const int i = int(roll % side), k = int((roll >> 8) % side), j = int((roll >> 16) % height);
        assert(Blocks::whole<World>(seed, x + i, low + j, z + k, 1, 1, 1).cells[0] == whole.at(x + i, low + j, z + k));
    }
}

// Groups the blocks for which inside(block) holds into pieces that touch side to
// side. Calls visit(cells) with the numbers of the cells of each.
template <class Inside, class Visit>
static void for_pieces(const Blocks &b, Inside inside, Visit visit) {
    std::vector<char> seen(b.cells.size());
    std::vector<size_t> piece;
    for (size_t first = 0; first < b.cells.size(); ++first) {
        if (seen[first] || !inside(b.cells[first])) continue;
        seen[first] = 1;
        piece.assign(1, first);
        for (size_t n = 0; n < piece.size(); ++n) {
            const size_t here = piece[n], along_x = size_t(b.sy), along_z = along_x * size_t(b.sx);
            const int j = int(here % along_x), i = int(here / along_x) % b.sx, k = int(here / along_z);
            const auto go = [&](bool there, size_t next) {
                if (!there || seen[next] || !inside(b.cells[next])) return;
                seen[next] = 1;
                piece.push_back(next);
            };
            go(j > 0, here - 1); go(j < b.sy - 1, here + 1);
            go(i > 0, here - along_x); go(i < b.sx - 1, here + along_x);
            go(k > 0, here - along_z); go(k < b.sz - 1, here + along_z);
        }
        visit(piece);
    }
}

struct NetherShare { long open = 0, all = 0, columns = 0, high = 0, sea = 0, glowstone = 0; };
static void check_nether(uint32_t seed, int x, int z, NetherShare &share) {
    constexpr int side = 144;
    const Blocks b = Blocks::whole<Nether>(seed, x, 0, z, side, HEIGHT, side);
    for (int k = z; k < z + side; ++k) for (int i = x; i < x + side; ++i) {
        assert(b.at(i, 0, k) == BEDROCK && b.at(i, HEIGHT - 1, k) == BEDROCK);
        int run = 0, highest = 0;
        for (int y = 0; y < HEIGHT; ++y) {
            const uint16_t block = b.at(i, y, k);
            assert(block == AIR || is_cube(block) || is_lava(block));
            // Lava fills every hollow below its surface and is nowhere else, so it has
            // nowhere to flow. Its top layer is another block where nothing lies on it.
            assert(is_lava(block) || block != AIR || y >= NETHER_LAVA);
            assert(!is_lava(block) || y < NETHER_LAVA);
            assert((block == LAVA_TOP) == (is_lava(block) && y == NETHER_LAVA - 1 && !is_solid(b.at(i, y + 1, k))));
            assert(block != BEDROCK || y < 4 || y >= HEIGHT - 4);
            assert(block != GRAVEL || (y >= 29 && y <= 36));
            assert(block != MAGMA || (y >= 26 && y <= 38));
            assert(block != GLOWSTONE || y > NETHER_LAVA);
            if (y >= 32 && y < 110) { ++share.all; share.open += block == AIR; }
            run = block == AIR ? run + 1 : 0;
            highest = std::max(highest, run);
        }
        ++share.columns;
        share.high += highest >= 40;
        share.sea += is_lava(b.at(i, NETHER_LAVA - 1, k));
    }
    // No liquid lies next to or above open air.
    for (int k = z + 1; k < z + side - 1; ++k) for (int i = x + 1; i < x + side - 1; ++i) for (int y = 1; y < HEIGHT; ++y) {
        if (!is_lava(b.at(i, y, k))) continue;
        for (const uint16_t beside : { b.at(i - 1, y, k), b.at(i + 1, y, k), b.at(i, y, k - 1), b.at(i, y, k + 1), b.at(i, y - 1, k) })
            assert(is_lava(beside) || is_solid(beside));
    }
    // Nearly all of the open space is one cavern.
    size_t largest = 0, air = 0;
    for_pieces(b, [](uint16_t block) { return block == AIR; }, [&](const std::vector<size_t> &piece) {
        largest = std::max(largest, piece.size());
        air += piece.size();
    });
    assert(largest * 10 > air * 9);
    // Clusters of glowstone hang from something and have a sensible size.
    for_pieces(b, [](uint16_t block) { return block == GLOWSTONE; }, [&](const std::vector<size_t> &piece) {
        bool hangs = false, cut = false;
        for (const size_t cell : piece) {
            const int i = int(cell / HEIGHT) % side, k = int(cell / HEIGHT) / side;
            hangs = hangs || (b.cells[cell + 1] != GLOWSTONE && is_cube(b.cells[cell + 1]));
            cut = cut || i == 0 || k == 0 || i == side - 1 || k == side - 1;
        }
        assert((hangs && piece.size() >= 5 && piece.size() <= 90) || cut); // Two clusters may touch.
        ++share.glowstone;
    });
}

// Whether a player fits on the block at x, y, z and does not get hurt by it.
static bool can_stand(const Blocks &b, int x, int y, int z) {
    if (x <= b.x0 || z <= b.z0 || x >= b.x0 + b.sx - 1 || z >= b.z0 + b.sz - 1 || y < 1 || y >= HEIGHT - 2) return false;
    const uint16_t ground = b.at(x, y - 1, z);
    return is_solid(ground) && ground != MAGMA && b.at(x, y, z) == AIR && b.at(x, y + 1, z) == AIR;
}
// Walks from here with steps of one block, without digging or building.
struct Walk { size_t places = 0; int west = 0, east = 0, north = 0, south = 0; }; // How far it leads.
static Walk walk_from(const Blocks &b, int x, int y, int z) {
    struct Step { int x, y, z; };
    std::vector<Step> found{ { x, y, z } };
    std::vector<char> seen(b.cells.size());
    seen[b.cell(x - b.x0, y - b.y0, z - b.z0)] = 1;
    Walk walk;
    for (size_t n = 0; n < found.size(); ++n) {
        const Step from = found[n];
        walk.west = std::max(walk.west, x - from.x);
        walk.east = std::max(walk.east, from.x - x);
        walk.north = std::max(walk.north, z - from.z);
        walk.south = std::max(walk.south, from.z - z);
        static constexpr int ways[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (const auto &way : ways) for (int up = -1; up <= 1; ++up) {
            const Step to{ from.x + way[0], from.y + up, from.z + way[1] };
            if (!can_stand(b, to.x, to.y, to.z)) continue;
            const Step &lower = up > 0 ? from : to;
            if (up != 0 && b.at(lower.x, lower.y + 2, lower.z) != AIR) continue;
            char &there = seen[b.cell(to.x - b.x0, to.y - b.y0, to.z - b.z0)];
            if (there) continue;
            there = 1;
            found.push_back(to);
        }
    }
    walk.places = found.size();
    return walk;
}
static void check_nether_spawn(uint32_t seed, int near_x, int near_z) {
    const Place s = nether_spawn(seed, near_x, near_z), again = nether_spawn(seed, near_x, near_z);
    assert(s.found && s.x == again.x && s.y == again.y && s.z == again.z);
    assert(std::abs(s.x - near_x) < 100 && std::abs(s.z - near_z) < 100);
    assert(s.x > -EDGE && s.z > -EDGE && s.x < EDGE - 1 && s.z < EDGE - 1);
    assert(s.y > NETHER_LAVA && s.y < HEIGHT - 8);
    const Blocks b = Blocks::whole<Nether>(seed, s.x - 24, 0, s.z - 24, 49, HEIGHT, 49);
    for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) {
        const uint16_t ground = b.at(s.x + i, s.y - 1, s.z + k);
        assert(is_solid(ground) && ground != MAGMA && ground != BEDROCK);
        for (int up = 0; up < 3; ++up) assert(b.at(s.x + i, s.y + up, s.z + k) == AIR);
    }
    assert(walk_from(b, s.x, s.y, s.z).places >= 60);
}
// The Nether can be explored on foot: ledges, shores and paths lead out of sight.
static void check_nether_walk(uint32_t seed) {
    constexpr int half = 136;
    const Place s = nether_spawn(seed, 0, 0);
    const Walk walk = walk_from(Blocks::whole<Nether>(seed, s.x - half, 0, s.z - half, 2 * half, HEIGHT, 2 * half), s.x, s.y, s.z);
    assert((walk.west > 120) + (walk.east > 120) + (walk.north > 120) + (walk.south > 120) >= 3);
}

struct EndShare { int islands = 0, specks = 0, nearest = 1 << 30, farthest = 0, lowest = HEIGHT, highest = 0; };
static void check_main_island(uint32_t seed, EndShare &share) {
    constexpr int side = 280, half = side / 2;
    const Blocks b = Blocks::whole<TheEnd>(seed, -half, 0, -half, side, HEIGHT, side);
    // One piece, pillars included, and nothing else around it.
    int pieces = 0;
    for_pieces(b, [](uint16_t block) { return block != AIR; }, [&](const std::vector<size_t> &) { ++pieces; });
    assert(pieces == 1);
    // The same without the pillars: they stand on the island and do not hold it together.
    pieces = 0;
    for_pieces(b, [](uint16_t block) { return block == END_STONE; }, [&](const std::vector<size_t> &) { ++pieces; });
    assert(pieces == 1);
    int pillars = 0;
    for (int k = -half; k < half; ++k) for (int i = -half; i < half; ++i) {
        const int away = i * i + k * k;
        int top = 0;
        for (int y = 0; y < HEIGHT; ++y) {
            const uint16_t block = b.at(i, y, k);
            assert(block == AIR || block == END_STONE || block == OBSIDIAN);
            if (block == OBSIDIAN) {
                // Pillars are solid from the ground up and stand about 40 blocks from the middle.
                assert(b.at(i, y - 1, k) != AIR && away > 28 * 28 && away < 54 * 54);
            }
            if (block == END_STONE) { top = y; share.lowest = std::min(share.lowest, y); }
        }
        if (top == 0) { share.nearest = std::min(share.nearest, away); continue; }
        share.farthest = std::max(share.farthest, away);
        share.highest = std::max(share.highest, top);
        assert(top >= 48 && top <= 72);
    }
    for_pieces(b, [](uint16_t block) { return block == OBSIDIAN; }, [&](const std::vector<size_t> &piece) {
        int top = 0;
        for (const size_t cell : piece) top = std::max(top, int(cell % HEIGHT));
        assert(top >= 75 && top <= 103 && piece.size() >= 100);
        ++pillars;
    });
    assert(pillars >= 8 && pillars <= END_PILLARS); // Two of them may touch.
}
static void check_end_spawn(uint32_t seed) {
    const Place s = end_spawn(seed), again = end_spawn(seed);
    assert(s.found && s.x == again.x && s.y == again.y && s.z == again.z);
    const int away = s.x * s.x + s.z * s.z;
    assert(away >= 60 * 60 && away <= 80 * 80);
    const Blocks b = Blocks::whole<TheEnd>(seed, s.x - 24, 0, s.z - 24, 49, HEIGHT, 49);
    for (int k = -10; k <= 10; ++k) for (int i = -10; i <= 10; ++i) {
        // Firm ground on all sides, no pillar near, and nothing overhead.
        int top = HEIGHT - 1;
        while (top > 0 && b.at(s.x + i, top, s.z + k) == AIR) --top;
        assert(top > 40 && b.at(s.x + i, top, s.z + k) == END_STONE);
        if (std::abs(i) <= 2 && std::abs(k) <= 2) assert(top == s.y - 1);
    }
    assert(walk_from(b, s.x, s.y, s.z).places >= 1000);
}
// Nothing between the main island and the ring of smaller ones. Those are islands,
// not a cloud of specks.
static void check_outer_end(uint32_t seed, EndShare &share) {
    for (const auto &at : { std::pair<int, int>{ 200, 0 }, { -420, 300 }, { 0, -600 }, { -200, -200 } })
        for (const uint16_t block : Blocks::whole<TheEnd>(seed, at.first, 0, at.second, 64, HEIGHT, 64).cells) assert(block == AIR);
    constexpr int side = 512, low = 36, height = 52;
    const Blocks b = Blocks::whole<TheEnd>(seed, 1400, low, -side / 2, side, height, side);
    for_pieces(b, [](uint16_t block) { return block != AIR; }, [&](const std::vector<size_t> &piece) {
        ++share.islands;
        share.specks += piece.size() < 50;
    });
}

// The four biomes far out can all be found, and one arrives in the middle of them.
static void check_end_biomes(uint32_t seed) {
    assert(end_biome(seed, 0, 0) == THE_END_BIOME && end_biome(seed, -400, 400) == THE_END_BIOME);
    for (const Biome wanted : { SMALL_END_ISLANDS, END_BARRENS, END_MIDLANDS, END_HIGHLANDS }) {
        const Place p = find_end_biome(seed, wanted, 60, -20), again = find_end_biome(seed, wanted, 60, -20);
        assert(p.found && p.x == again.x && p.y == again.y && p.z == again.z);
        assert(end_biome(seed, p.x, p.z) == wanted && std::max(std::abs(p.x), std::abs(p.z)) < 2000);
        const Blocks b = Blocks::whole<TheEnd>(seed, p.x - 1, 0, p.z - 1, 3, HEIGHT, 3);
        for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) for (int y = p.y - 1; y < HEIGHT; ++y)
            assert(b.at(p.x + i, y, p.z + k) == (y < p.y ? uint16_t(END_STONE) : uint16_t(AIR)));
    }
}
struct ChorusShare { long trees = 0, columns = 0; int highest = 0; };
// Chorus grows on the highlands only, in trees that hold together by the same rules by
// which the game lets them fall, with a flower at every end.
static void check_chorus(uint32_t seed, ChorusShare &share) {
    constexpr int side = 160, edge = 8;
    const Place p = find_end_biome(seed, END_HIGHLANDS, 0, 0);
    const Blocks b = Blocks::whole<TheEnd>(seed, p.x - side / 2, 0, p.z - side / 2, side, HEIGHT, side);
    static constexpr int ways[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int k = b.z0; k < b.z0 + side; ++k) for (int i = b.x0; i < b.x0 + side; ++i) {
        const EndColumn column = end_outer_column(seed, i, k);
        assert(column.top == 0 || b.at(i, column.top - 1, k) == END_STONE);
        assert(b.at(i, column.top, k) != END_STONE);
    }
    for (int k = b.z0 + edge; k < b.z0 + side - edge; ++k) for (int i = b.x0 + edge; i < b.x0 + side - edge; ++i) {
        share.columns += end_biome(seed, i, k) == END_HIGHLANDS;
        for (int y = 1; y < HEIGHT - 1; ++y) {
            const uint16_t block = b.at(i, y, k), below = b.at(i, y - 1, k), above = b.at(i, y + 1, k);
            assert(block == AIR || block == END_STONE || block == CHORUS_PLANT || block == CHORUS_FLOWER);
            if (block == CHORUS_FLOWER) assert(below == CHORUS_PLANT && above == AIR);
            if (block != CHORUS_PLANT) continue;
            bool held = below == END_STONE || below == CHORUS_PLANT;
            int arms = 0;
            for (const auto &way : ways) {
                const uint16_t beside = b.at(i + way[0], y, k + way[1]);
                assert(beside != CHORUS_FLOWER);
                arms += beside == CHORUS_PLANT;
                held = held || (beside == CHORUS_PLANT && is_solid(b.at(i + way[0], y - 1, k + way[1])));
            }
            assert(held && (arms > 0 || above == CHORUS_PLANT || above == CHORUS_FLOWER || above == END_STONE));
        }
    }
    for_pieces(b, [](uint16_t block) { return block == CHORUS_PLANT || block == CHORUS_FLOWER; }, [&](const std::vector<size_t> &piece) {
        int foot = HEIGHT, top = 0, west = side, east = 0, north = side, south = 0;
        bool stands = false, cut = false;
        for (const size_t cell : piece) {
            const int y = int(cell % HEIGHT), i = int(cell / HEIGHT) % side, k = int(cell / HEIGHT) / side;
            stands = stands || b.cells[cell - 1] == END_STONE;
            cut = cut || i == 0 || k == 0 || i == side - 1 || k == side - 1;
            foot = std::min(foot, y); top = std::max(top, y);
            west = std::min(west, i); east = std::max(east, i); north = std::min(north, k); south = std::max(south, k);
        }
        assert(cut || (stands && std::max(east - west, south - north) <= 2 * ChorusTree::REACH && top - foot < ChorusTree::TALL));
        share.trees += !cut;
        share.highest = std::max(share.highest, top - foot + 1);
    });
}

// The densest render region of 32 blocks across stays far below the 16,384 faces
// from which on the game refuses changes.
static void check_detail(const Blocks &b) {
    for (int k = 1; k + 33 <= b.sz; k += 32) for (int i = 1; i + 33 <= b.sx; i += 32) for (int j = 0; j < HEIGHT; j += 32) {
        int faces = 0;
        for (int z = k; z < k + 32; ++z) for (int x = i; x < i + 32; ++x) for (int y = std::max(j, 1); y < std::min(j + 32, HEIGHT - 1); ++y) {
            const size_t here = b.cell(x, y, z), along_x = size_t(b.sy), along_z = along_x * size_t(b.sx);
            const uint16_t block = b.cells[here];
            if (block == AIR) continue;
            for (const size_t beside : { here - 1, here + 1, here - along_x, here + along_x, here - along_z, here + along_z })
                faces += b.cells[beside] == AIR || (is_cube(block) && !is_cube(b.cells[beside]));
        }
        assert(faces < 8192);
    }
}

// A checksum over sample boxes from three seeds, both sides of zero and the far corners.
template <class World>
static uint64_t fingerprint(const std::vector<std::pair<int, int>> &corners, int side) {
    uint64_t hash = 0xCBF29CE484222325u;
    for (const uint32_t seed : { 1u, 20261221u, 0xFFFFFFFFu }) for (const auto &at : corners)
        for (const uint16_t block : Blocks::whole<World>(seed, at.first, 0, at.second, side, HEIGHT, side).cells) hash = (hash ^ block) * 0x100000001B3u;
    return hash;
}
constexpr uint64_t NETHER_FINGERPRINT = 0xbedc63552970de9u, END_FINGERPRINT = 0x706f6328bb4a5ed7u;

int main() {
    static constexpr uint32_t seeds[] = { 1u, 738u, 20261221u, 0xFFFFFFFFu };
    assert(nether_biome(1, 0, 0) == NETHER_WASTES);
    NetherShare nether;
    EndShare end;
    ChorusShare chorus;
    for (const uint32_t seed : seeds) {
        // Around the origin, across chunk borders, far out and at the corners of the world.
        for (const auto &at : { std::pair<int, int>{ -20, -20 }, { 27, -61 }, { 4090, -4099 }, { EDGE - 40, -EDGE }, { -EDGE, EDGE - 40 } }) {
            check_pieces<Nether>(seed, at.first, at.second);
            check_pieces<TheEnd>(seed, at.first, at.second);
        }
        check_pieces<TheEnd>(seed, 73, -30); // The coast of the main island.
        const Place highlands = find_end_biome(seed, END_HIGHLANDS, 0, 0);
        check_pieces<TheEnd>(seed, highlands.x - 13, highlands.z - 20);
        check_nether(seed, -72, -72, nether);
        check_nether(seed, 3000, -EDGE, nether);
        check_nether_walk(seed);
        check_detail(Blocks::whole<Nether>(seed, -65, 0, 299, 130, HEIGHT, 130));
        check_detail(Blocks::whole<TheEnd>(seed, -65, 0, -65, 130, HEIGHT, 130));
        check_detail(Blocks::whole<TheEnd>(seed, highlands.x - 65, 0, highlands.z - 65, 130, HEIGHT, 130));
        check_main_island(seed, end);
        check_outer_end(seed, end);
        check_end_biomes(seed);
        check_chorus(seed, chorus);
    }
    for (int n = 0; n < 20; ++n) {
        const uint32_t seed = hash_cell(2026u, n, 0);
        const int x = int(hash_cell(seed, 1, 0) % (2 * EDGE)) - EDGE, z = int(hash_cell(seed, 2, 0) % (2 * EDGE)) - EDGE;
        if (n % 2 == 0) check_nether_spawn(seed, 0, 0);
        else check_nether_spawn(seed, n % 5 == 0 ? -EDGE : x, n % 3 == 0 ? EDGE - 1 : z);
        check_end_spawn(seed);
    }
    const uint64_t in_nether = fingerprint<Nether>({ { 0, 0 }, { -48, -16 }, { 4096, -4099 }, { EDGE - 32, -EDGE }, { -EDGE, EDGE - 32 } }, 32);
    const uint64_t in_end = fingerprint<TheEnd>({ { -64, -64 }, { 40, 24 }, { 900, -900 }, { EDGE - 96, -EDGE }, { -EDGE, EDGE - 96 } }, 96);
    const auto percent = [](long part, long whole) { return 100 * double(part) / double(whole); };
    const double open = percent(nether.open, nether.all), high = percent(nether.high, nether.columns), sea = percent(nether.sea, nether.columns);
    std::cout << std::setprecision(3) << "Nether: " << open << "% open between y 32 and 110, " << high << "% of it under caverns 40 blocks high or more, "
              << sea << "% lava sea, a cluster of glowstone in every " << nether.columns / nether.glowstone << " columns, checksum 0x"
              << std::hex << in_nether << std::dec << "\n";
    assert(open > 25 && open < 60 && high > 20 && sea > 10 && sea < 60);
    const int nearest = int(end_root(end.nearest)), farthest = int(end_root(end.farthest));
    std::cout << "End: the main island's coast is " << nearest << " to " << farthest << " blocks from the middle, its stone from y " << end.lowest
              << " to " << end.highest << "; " << end.islands << " islands farther out, " << end.specks << " of them specks, a chorus tree for every "
              << chorus.columns / chorus.trees << " columns of highlands, at most " << chorus.highest << " blocks high, checksum 0x"
              << std::hex << in_end << std::dec << "\n";
    assert(nearest >= 75 && farthest <= 125 && end.lowest >= 5 && end.highest <= 72 && end.islands > 40 && end.specks * 4 < end.islands);
    assert(chorus.trees * 400 > chorus.columns && chorus.trees * 60 < chorus.columns && chorus.highest >= 12);
    if (in_nether != NETHER_FINGERPRINT || in_end != END_FINGERPRINT) {
        std::cout << "Generated worlds changed\n";
        return 1;
    }
    std::cout << "Both worlds are bounded, connected and unchanged\n";
}
