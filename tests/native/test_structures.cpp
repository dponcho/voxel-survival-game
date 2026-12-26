#include "../../native/sandbox_world/core/herds.h"
#include "../../native/sandbox_world/core/world.h"
#include <array>
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <string>

using namespace cairn;

// A piece of the generated world with room for changes, for the rules of physics.
struct Land : Physics::Ground {
    int x, y, z, wide, high, deep;
    std::vector<uint16_t> blocks;
    Land(World &world, int x0, int y0, int z0, int w, int h, int d) : x(x0), y(y0), z(z0), wide(w), high(h), deep(d), blocks(size_t(w) * h * d, AIR) { world.build({ x, y, z, wide, high, deep, blocks.data() }); }
    bool has(int i, int j, int k) const { return i >= x && j >= y && k >= z && i < x + wide && j < y + high && k < z + deep; }
    uint16_t get(int i, int j, int k) override { return has(i, j, k) ? blocks[size_t(j - y) + size_t(high) * (size_t(i - x) + size_t(wide) * size_t(k - z))] : uint16_t(UNKNOWN); }
    bool set(int i, int j, int k, uint16_t block) override { if (has(i, j, k)) blocks[size_t(j - y) + size_t(high) * (size_t(i - x) + size_t(wide) * size_t(k - z))] = block; return true; }
};

// All forms of a block turn into each other, and a drawing turns as its blocks do.
static void check_turns() {
    for (int b = 0; b < BLOCK_COUNT; ++b) {
        const uint16_t block = uint16_t(b);
        assert(turned(turned(turned(turned(block, 1), 1), 1), 1) == block && turned(block, 2) == turned(turned(block, 1), 1) && turned(block, 3) == turned(turned(block, 2), 1));
        assert(item_of(turned(block, 1)) == item_of(block) && loot_of(turned(block, 1)) == loot_of(block));
    }
    for (int side = 0; side < 4; ++side) assert(turned_side(3, turns_to(side)) == side);
    Canvas c(3, 2, 5);
    int n = 0;
    for (uint16_t &cell : c.cells) cell = uint16_t(OAK_STAIRS_WEST + n++ % 8);
    for (int turns = 0; turns < 4; ++turns) for (int x = 0; x < 3; ++x) for (int y = 0; y < 2; ++y) for (int z = 0; z < 5; ++z) {
        int i = x, k = z;
        c.turn(i, k, turns);
        assert(c.seen(i, y, k, turns) == turned(c.get(x, y, z), turns));
    }
}

// Every drawing holds together by itself: torches hang on walls, doors have both halves, and beds too.
struct Paper : Physics::Ground {
    const Canvas &c;
    explicit Paper(const Canvas &canvas) : c(canvas) {}
    uint16_t get(int x, int y, int z) override { const uint16_t b = c.get(x, y, z); return b == KEEP ? uint16_t(UNKNOWN) : b; }
    bool set(int, int, int, uint16_t) override { return false; }
};
static size_t check_drawing(const std::string &name, const Canvas &c) {
    Paper paper(c);
    size_t wrong = 0;
    for (int z = 0; z < c.deep; ++z) for (int x = 0; x < c.wide; ++x) for (int y = 0; y < c.high; ++y) {
        const uint16_t block = c.get(x, y, z);
        if (block == KEEP || block == AIR || (Physics::is_held(paper, x, y, z, block) && (shape_of(block) != Shape::DOOR || is_door(c.get(x, is_upper_door(block) ? y - 1 : y + 1, z))))) continue;
        ++wrong;
        std::cout << name << ": " << BLOCKS[block].name << " does not hold at " << x << " " << y << " " << z << std::endl;
    }
    // Whoever lives there has a way out: from the door to where they are.
    assert(c.door >= 0 && c.door < c.wide);
    return wrong;
}
static void check_drawings() {
    size_t wrong = 0;
    for (int village = 0; village < VILLAGE_KINDS; ++village) {
        for (int kind = 0; kind < HOUSE_KINDS; ++kind) for (uint32_t look = 0; look < 18; ++look) wrong += check_drawing("house " + std::to_string(village) + std::to_string(kind) + ":" + std::to_string(look), *house_drawing(VillageKind(village), HouseKind(kind), look));
        wrong += check_drawing("middle " + std::to_string(village), *middle_drawing(VillageKind(village), uint32_t(village) * 7919u)) + check_drawing("lamp " + std::to_string(village), *lamp_drawing(VillageKind(village)));
        if (wrong > 0) break;
    }
    wrong += check_drawing("desert temple", *desert_temple_drawing()) + check_drawing("jungle temple", *jungle_temple_drawing()) + check_drawing("well", *well_drawing()) + check_drawing("hut", *swamp_hut_drawing()) +
            check_drawing("igloo", *igloo_drawing(false)) + check_drawing("igloo with a cellar", *igloo_drawing(true));
    assert(wrong == 0);
}

// The first few of each kind around the middle of a world.
static std::vector<std::shared_ptr<const Structure>> some_of(StructureKind kind, SquareCache &squares, size_t most) {
    std::vector<std::shared_ptr<const Structure>> found;
    if (!squares.structures) squares.structures = std::make_shared<Structures>();
    for (int ring = 0; ring < 500 && found.size() < most; ++ring) for (int k = -ring; k <= ring; ++k) for (int i = -ring; i <= ring; i += (k == -ring || k == ring || ring == 0) ? 1 : 2 * ring) {
        int sx, sz;
        if (std::abs(i * SPREADS[kind].spacing) > 500 || std::abs(k * SPREADS[kind].spacing) > 500) continue;
        start_of(kind, squares.seed, i, k, sx, sz);
        if (auto s = found.size() < most ? squares.structures->begin_in(kind, squares, sx, sz) : nullptr) found.push_back(s);
    }
    return found;
}

int main() {
    int differences = 0;
    check_turns();
    check_drawings();
    const auto began = std::chrono::steady_clock::now();
    std::map<int, int> counts;
    size_t houses = 0, people = 0, loose = 0, chests = 0, restless = 0, shaded = 0;
    for (const uint32_t seed : { 1u, 20261221u, 77u }) {
        World world(OVERWORLD, seed, 64), other(OVERWORLD, seed, 32);
        SquareCache squares(seed);
        for (int k = 0; k < STRUCTURE_KINDS; ++k) {
            const StructureKind kind = StructureKind(k);
            for (const auto &s : some_of(kind, squares, kind == VILLAGE ? 3 : 2)) {
                ++counts[k];
                const int x = s->from[0] - 2, z = s->from[2] - 2, wide = std::min(s->to[0] + 2 - x, 170), deep = std::min(s->to[2] + 2 - z, 170);
                const int y = std::max(s->from[1] - 6, WORLD_BOTTOM), high = std::min(s->to[1] + 4, WORLD_TOP) - y;
                assert(s->to[1] <= WORLD_TOP && s->from[1] >= WORLD_BOTTOM + 4 && s->place.found);
                Land land(world, x, y, z, wide, high, deep);
                // Whoever builds it piece by piece gets the same, whatever they begin with.
                std::vector<uint16_t> part;
                for (int bz = floor_div(z + deep - 1, 16) * 16; bz > z - 16; bz -= 16) for (int bx = floor_div(x, 16) * 16; bx < x + wide; bx += 16) for (int by = floor_div(y, 16) * 16; by < y + high; by += 16) {
                    part.assign(4096, AIR);
                    other.build({ bx, by, bz, 16, 16, 16, part.data() });
                    for (int c = 0; c < 16; ++c) for (int a = 0; a < 16; ++a) for (int b = 0; b < 16; ++b) if (land.has(bx + a, by + b, bz + c) && land.get(bx + a, by + b, bz + c) != part[size_t(b + 16 * (a + 16 * c))]) {
                        std::cout << STRUCTURE_NAMES[k] << " with seed " << seed << " differs at " << bx + a << " " << by + b << " " << bz + c << ": " << BLOCKS[land.get(bx + a, by + b, bz + c)].name << " and " << BLOCKS[part[size_t(b + 16 * (a + 16 * c))]].name << std::endl;
                        assert(++differences < 12);
                    }
                }
                // Everything in it holds: doors have two halves, torches a wall, and beds their other end.
                std::set<int> tables;
                for (const Piece &p : s->pieces) for (int c = p.z; c < p.z + p.deep(); ++c) for (int a = p.x; a < p.x + p.wide(); ++a) for (int b = p.y; b < p.y + p.plan->high; ++b) {
                    if (!land.has(a - 1, b - 1, c - 1) || !land.has(a + 1, b + 1, c + 1)) continue;
                    const uint16_t block = land.get(a, b, c);
                    if (!Physics::is_held(land, a, b, c, block) && item_of(block) != LICHEN) { ++loose; std::cout << STRUCTURE_NAMES[k] << ": " << BLOCKS[block].name << " " << block << " at " << a << " " << b << " " << c << " on " << BLOCKS[land.get(a, b - 1, c)].name << " seed " << seed << std::endl; }
                    if (is_loot(block)) { ++chests; tables.insert(loot_of(block)); }
                }
                // Neither water nor lava would run in when somebody comes near, and nothing around it has lost its hold.
                for (int c = z + 1; c < z + deep - 1; ++c) for (int a = x + 1; a < x + wide - 1; ++a) for (int b = y + 1; b < y + high - 1; ++b) {
                    const uint16_t block = land.get(a, b, c);
                    const Liquid liquid = liquid_in(block);
                    bool is_calm = Physics::is_held(land, a, b, c, block);
                    if (liquid != Liquid::NONE) for (const auto &d : { std::array<int, 3>{ -1, 0, 0 }, { 1, 0, 0 }, { 0, 0, -1 }, { 0, 0, 1 }, { 0, -1, 0 } }) if (land.get(a + d[0], b + d[1], c + d[2]) == AIR) is_calm = false;
                    if (is_calm) continue;
                    if (++restless < 12) std::cout << STRUCTURE_NAMES[k] << " seed " << seed << ": " << BLOCKS[block].name << " " << block << " at " << a << " " << b << " " << c << " on " << BLOCKS[land.get(a, b - 1, c)].name << std::endl;
                }
                if (kind == DESERT_TEMPLE) assert(tables == std::set<int>{ loot_of(DESERT_TEMPLE_LOOT_WEST) });
                if (kind == VILLAGE) {
                    for (const Piece &p : s->pieces) houses += p.plan->wide > 1;
                    people += s->residents.size();
                    // Everybody has room where they are, and somewhere to stand.
                    for (const Resident &r : s->residents) assert(land.get(r.x, r.y, r.z) == Physics::Ground::UNKNOWN || is_bed(land.get(r.x, r.y, r.z)) || !is_solid(land.get(r.x, r.y, r.z)));
                }
                // The light finds its way down between the houses.
                if (s->on_surface) {
                    const int sx = floor_div(s->place.x, 16), sz = floor_div(s->place.z, 16);
                    Skyline quick, slow;
                    world.skyline(sx, sz, quick);
                    look_for_sky(WORLD_BOTTOM, (WORLD_TOP - WORLD_BOTTOM) / CUBE, [&](int number, uint16_t *cube) {
                        std::fill_n(cube, CUBE_CELLS, uint16_t(AIR));
                        other.build({ sx * 16, WORLD_BOTTOM + number * CUBE, sz * 16, 16, 16, 16, cube });
                    }, slow);
                    // The sky may only end too high, and hardly ever does.
                    for (int at = 0; at < 256; ++at) {
                        assert(quick[at] >= slow[at]);
                        if (quick[at] > slow[at]) { ++shaded; if (std::getenv("SHOW")) std::cout << STRUCTURE_NAMES[k] << " seed " << seed << " sky " << quick[at] << " but " << slow[at] << " at " << sx * 16 + at % 16 << " " << sz * 16 + at / 16 << std::endl; }
                    }
                }
            }
        }
    }
    for (int k = 0; k < STRUCTURE_KINDS; ++k) std::cout << STRUCTURE_NAMES[k] << " " << counts[k] << (k + 1 < STRUCTURE_KINDS ? ", " : "\n");
    std::cout << houses << " houses and gardens with " << people << " residents, " << chests << " chests, " << loose << " blocks without hold, " << restless << " that would come loose or run, "
              << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count() << " ms" << std::endl;
    assert(loose == 0 && differences == 0 && restless == 0 && shaded < 20);
}
