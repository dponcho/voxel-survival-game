#include "../../native/sandbox_world/core/block_mesh.h"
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
    // Rooms of strongholds and fortresses. The ways out of each lead through its outer walls, and are high enough.
    const auto check_design = [&](const std::string &name, const Design &d) {
        const Canvas &c = *d.drawing;
        wrong += check_drawing(name, c);
        std::vector<Exit> ways = d.exits;
        ways.push_back({ c.door, d.floor, c.deep - 1, 3 });
        for (const Exit &e : ways) {
            assert(e.side == 0 ? e.x == 0 : e.side == 1 ? e.x == c.wide - 1 : e.side == 2 ? e.z == 0 : e.z == c.deep - 1);
            const int in_x = e.x + (e.side == 0) - (e.side == 1), in_z = e.z + (e.side == 2) - (e.side == 3);
            if (!is_solid(c.get(e.x, e.y - 1, e.z)) || !is_solid(c.get(in_x, e.y - 1, in_z)) || (c.get(e.x, e.y, e.z) == AIR) == d.has_walls) { ++wrong; std::cout << name << " has no way out at " << e.x << " " << e.y << " " << e.z << std::endl; }
            for (int up = 0; up < 2; ++up) if (!Paths::is_free(c.get(in_x, e.y + up, in_z))) { ++wrong; std::cout << name << " is blocked at " << in_x << " " << e.y + up << " " << in_z << std::endl; }
        }
    };
    const StrongholdRooms old;
    for (int n = 0; n < 4; ++n) check_design("hall " + std::to_string(n), old.hall[n]);
    for (int n = 0; n < 2; ++n) { check_design("turn " + std::to_string(n), old.turn[n]); check_design("library " + std::to_string(n), old.library[n]); }
    for (int n = 0; n < 3; ++n) check_design("crossing " + std::to_string(n), old.crossing[n]);
    for (const auto &[name, room] : { std::pair{ "steps", &old.steps }, { "spiral", &old.spiral }, { "gallery", &old.gallery }, { "prison", &old.prison }, { "treasury", &old.treasury } }) check_design(name, *room);
    Chance chance{ 5 };
    check_design("portal room", portal_room(chance));
    const FortressRooms hot;
    for (const auto &[name, room] : { std::pair{ "bridge", &hot.bridge }, { "plaza", &hot.plaza }, { "tower", &hot.tower }, { "stair tower", &hot.stair_tower }, { "blaze platform", &hot.blaze_platform }, { "gatehouse", &hot.gatehouse },
            { "castle hall", &hot.hall }, { "castle crossing", &hot.hall_cross }, { "castle steps", &hot.hall_steps }, { "balcony", &hot.balcony }, { "garden", &hot.garden } }) check_design(name, *room);
    for (int n = 0; n < 4; ++n) check_design("corner " + std::to_string(n), hot.corner[n & 1][n >> 1]);
    // The rooms of End cities. Storeys and tops begin with a step that belongs to the one below, so nothing has to hold it.
    const CityRooms &city = CityRooms::all();
    for (int n = 0; n < 3; ++n) wrong += check_drawing("storey " + std::to_string(n), *city.storeys[n]) + check_drawing("crown " + std::to_string(n), *city.crowns[n]);
    for (const auto &[name, drawing] : { std::pair{ "entry", &city.entry }, { "vault", &city.vault }, { "city hall", &city.hall }, { "keel", &city.keel }, { "keel of a hall", &city.hall_keel }, { "porch", &city.porch },
            { "city bridge", &city.bridge }, { "climb", &city.climb }, { "descent", &city.descent }, { "ship of the End", &city.ship }, { "door", &city.door } }) wrong += check_drawing(name, **drawing);
    assert(wrong == 0);
}

// How many of its rooms somebody can get to on foot, from where they arrive.
static double share_within_reach(Land &land, const Structure &s, const std::set<const Canvas *> &closed = {}) {
    const Paths::Walker who{ 1, 2, 3, true };
    std::set<std::array<int, 3>> seen;
    std::vector<std::array<int, 3>> next{ { s.place.x, s.place.y, s.place.z } };
    while (!Paths::fits(land, who, next[0][0], next[0][1], next[0][2])) ++next[0][1];
    seen.insert(next[0]);
    while (!next.empty()) {
        const std::array<int, 3> at = next.back();
        next.pop_back();
        for (int side = 0; side < 4; ++side) for (int up = -3; up <= 1; ++up) {
            const std::array<int, 3> to{ at[0] + SIDE_WAYS[side][0], at[1] + up, at[2] + SIDE_WAYS[side][1] };
            if (seen.count(to) || !Paths::fits(land, who, to[0], to[1], to[2]) || !Paths::carries(land.get(to[0], to[1] - 1, to[2]))) continue;
            const uint16_t over = land.get(up > 0 ? at[0] : to[0], std::max(at[1], to[1]) + 1, up > 0 ? at[2] : to[2]);
            if (!Paths::is_free(over) && !(is_door(over) && opens_by_hand(over))) continue;
            seen.insert(to);
            next.push_back(to);
        }
    }
    int rooms = 0, reached = 0;
    for (const Piece &p : s.pieces) {
        if (p.plan->deep < 4 || closed.count(p.plan.get()) > 0 || !land.has(p.x, p.y, p.z) || !land.has(p.x + p.wide() - 1, p.y, p.z + p.deep() - 1)) continue;
        ++rooms;
        bool found = false;
        for (int z = p.z; z < p.z + p.deep() && !found; ++z) for (int x = p.x; x < p.x + p.wide() && !found; ++x) for (int y = p.y; y < p.y + p.plan->high && !found; ++y) found = seen.count({ x, y, z }) > 0;
        reached += found;
    }
    return double(reached) / rooms;
}

// The first few of each kind around the middle of a world.
static std::vector<std::shared_ptr<const Structure>> some_of(StructureKind kind, SquareCache &squares, size_t most) {
    std::vector<std::shared_ptr<const Structure>> found;
    if (!squares.structures) squares.structures = std::make_shared<Structures>();
    if (kind == STRONGHOLD) {
        for (const SquarePlace &at : squares.structures->strongholds(squares.seed)) if (auto s = found.size() < most ? squares.structures->begin_in(STRONGHOLD, squares, at.x, at.z) : nullptr) found.push_back(s);
        return found;
    }
    Fortresses fortresses(squares.seed);
    if (kind == FORTRESS) {
        for (int n = 0; found.size() < most; ++n) if (auto s = fortresses.in_field(n / 2 * (n % 2 ? 1 : -1), n % 3 - 1)) found.push_back(s);
        return found;
    }
    if (kind == END_CITY) {
        Cities cities(squares.seed);
        for (int ring = 2; found.size() < most; ++ring) for (int k = -ring; k <= ring; ++k) for (int i = -ring; i <= ring; i += (k == -ring || k == ring) ? 1 : 2 * ring) if (auto s = found.size() < most ? cities.in_field(i, k) : nullptr) found.push_back(s);
        return found;
    }
    for (int ring = 0; ring < 500 && found.size() < most; ++ring) for (int k = -ring; k <= ring; ++k) for (int i = -ring; i <= ring; i += (k == -ring || k == ring || ring == 0) ? 1 : 2 * ring) {
        int sx, sz;
        if (std::abs(i * SPREADS[kind].spacing) > 500 || std::abs(k * SPREADS[kind].spacing) > 500) continue;
        start_of(kind, squares.seed, i, k, sx, sz);
        if (auto s = found.size() < most ? squares.structures->begin_in(kind, squares, sx, sz) : nullptr) found.push_back(s);
    }
    return found;
}

// Half of the land has been seen with an earlier version of the generator. What that version knew goes on
// beyond it as if nothing had changed, and what it did not know begins only where nobody has been.
static void check_older_land() {
    for (const uint32_t seed : { 1u, 77u }) {
        World writer(OVERWORLD, seed, 32), fresh(OVERWORLD, seed, 64);
        SquareCache squares(seed);
        Bytes column;
        int version = 0, from_x = 0;
        const auto remember = [&](int square_x, int square_z) -> Memory {
            if (square_x >= from_x) return {};
            column = writer.write_column(square_x, square_z);
            return { version, find_notes(column) };
        };
        const auto sum = [](World &world, int square_x, int square_z) {
            std::vector<uint16_t> blocks(size_t(16) * (WORLD_TOP - WORLD_BOTTOM) * 16, AIR);
            world.build({ square_x * 16, WORLD_BOTTOM, square_z * 16, 16, WORLD_TOP - WORLD_BOTTOM, 16, blocks.data() });
            return blocks;
        };
        const std::shared_ptr<const Structure> village = some_of(VILLAGE, squares, 1)[0], maze = some_of(STRONGHOLD, squares, 1)[0];
        int same[2]{}, houses[2]{};
        for (const int seen : { SINCE_RUINS, SINCE_RUINS - 1 }) {
            version = seen;
            from_x = floor_div(village->place.x, 16);
            World later(OVERWORLD, seed, 64);
            later.set_recall(remember);
            const int at_z = floor_div(village->place.z, 16);
            for (int z = at_z - 3; z <= at_z + 3; ++z) for (int x = from_x; x < from_x + 4; ++x) same[seen < SINCE_RUINS] += sum(later, x, z) == sum(fresh, x, z);
            for (int z = at_z - 5; z <= at_z + 5; ++z) for (int x = from_x - 5; x <= from_x + 5; ++x) houses[seen < SINCE_RUINS] += int(later.residents(x, z).size());
        }
        // The rest of the village is there, with everybody who lives in it. Around land without any it stands on the other side alone, or not at all.
        assert(same[0] == 28 && houses[0] == int(village->residents.size()) && same[1] < 28 && houses[1] < houses[0]);
        // Eyes of ender lead to strongholds that are there.
        for (const int seen : { SINCE_MAZES, SINCE_MAZES - 1 }) {
            version = seen;
            from_x = floor_div(maze->place.x, 16) + 2;
            World later(OVERWORLD, seed, 64);
            later.set_recall(remember);
            const Place found = later.find_structure(STRONGHOLD, maze->place.x, maze->place.z);
            assert(found.found && (found.x == maze->place.x && found.z == maze->place.z) == (seen == SINCE_MAZES));
        }
        // The guards of a fortress haunt only what is there.
        World nether(NETHER, seed, 16), nether_writer(NETHER, seed, 16);
        const Place fort = nether.find_structure(FORTRESS, 0, 0);
        assert(nether.is_fortress(fort.x, fort.y, fort.z));
        for (const int seen : { SINCE_MAZES, SINCE_MAZES - 1 }) {
            World later(NETHER, seed, 16);
            later.set_recall([&](int square_x, int square_z) -> Memory {
                if (square_x < floor_div(fort.x, 16) - 1 || square_x > floor_div(fort.x, 16) + 1) return {};
                column = nether_writer.write_column(square_x, square_z);
                return { seen, find_notes(column) };
            });
            const Place found = later.find_structure(FORTRESS, 0, 0);
            assert(later.is_fortress(fort.x, fort.y, fort.z) == (seen == SINCE_MAZES) && found.found && (found.x == fort.x && found.z == fort.z) == (seen == SINCE_MAZES));
        }
        // A city that would be cut off where somebody has been before is not built at all, and one that they have not reached is.
        World end(THE_END, seed, 16), end_writer(THE_END, seed, 16);
        const auto city = end.nearest(END_CITY, 0, 0);
        assert(!end.residents(floor_div(city->residents[0].x, 16), floor_div(city->residents[0].z, 16)).empty());
        for (const int seen : { SINCE_CITIES, SINCE_CITIES - 1 }) {
            World later(THE_END, seed, 16);
            later.set_recall([&](int square_x, int square_z) -> Memory {
                if (square_x != floor_div(city->from[0], 16) || square_z != floor_div(city->to[2] - 1, 16)) return {};
                column = end_writer.write_column(square_x, square_z);
                return { seen, find_notes(column) };
            });
            const auto found = later.nearest(END_CITY, 0, 0);
            assert(found && (found->place.x == city->place.x && found->place.z == city->place.z) == (seen == SINCE_CITIES));
            assert(later.residents(floor_div(city->residents[0].x, 16), floor_div(city->residents[0].z, 16)).empty() == (seen != SINCE_CITIES));
        }
        std::cout << "Seed " << seed << ": a village with " << houses[0] << " residents goes on, and beside older land there are " << houses[1] << std::endl;
    }
}

// How many faces the region of a structure has that shows most. Beyond MAX_FACES nobody could change anything there.
static int most_faces(World &world, const Structure &s) {
    const Extent e = extent_of(world.dimension);
    int most = 0;
    for (int z = floor_div(s.from[2], REGION) * REGION; z < s.to[2]; z += REGION) for (int x = floor_div(s.from[0], REGION) * REGION; x < s.to[0]; x += REGION) for (int y = floor_div(std::max(s.from[1], e.bottom), REGION) * REGION; y < std::min(s.to[1], e.top); y += REGION) {
        std::vector<uint16_t> blocks(REGION_CELLS, AIR);
        world.build({ x - 1, y - 1, z - 1, REGION_SIDE, REGION_SIDE, REGION_SIDE, blocks.data() });
        most = std::max(most, count_faces(blocks.data()));
    }
    return most;
}
// Towers with their many steps are what shows most of all, and still leave room to build something.
static void check_crowds() {
    int most = 0, count = 0;
    for (const uint32_t seed : { 5u, 9u }) {
        World world(THE_END, seed, 32);
        Cities cities(seed);
        for (int k = -7; k < 7; ++k) for (int i = -7; i < 7; i += 2) if (const auto s = cities.in_field(i, k)) { most = std::max(most, most_faces(world, *s)); ++count; }
    }
    std::cout << "The densest region of " << count << " cities has " << most << " faces" << std::endl;
    assert(count > 30 && most < MAX_FACES * 3 / 4);
}

int main() {
    int differences = 0;
    check_turns();
    check_drawings();
    check_crowds();
    check_older_land();
    const auto began = std::chrono::steady_clock::now();
    std::map<int, int> counts;
    size_t houses = 0, people = 0, loose = 0, chests = 0, restless = 0, shaded = 0;
    for (const uint32_t seed : { 1u, 20261221u, 77u }) {
        World worlds[3]{ { OVERWORLD, seed, 64 }, { NETHER, seed, 32 }, { THE_END, seed, 32 } }, others[3]{ { OVERWORLD, seed, 32 }, { NETHER, seed, 16 }, { THE_END, seed, 16 } };
        SquareCache squares(seed);
        for (int k = 0; k < STRUCTURE_KINDS; ++k) {
            const StructureKind kind = StructureKind(k);
            World &world = worlds[dimension_of(kind)], &other = others[dimension_of(kind)];
            const Extent extent = extent_of(dimension_of(kind));
            for (const auto &s : some_of(kind, squares, kind == VILLAGE || kind == END_CITY ? 3 : 2)) {
                ++counts[k];
                const int most = kind == STRONGHOLD || kind == FORTRESS || kind == END_CITY ? 280 : 170;
                const int x = s->from[0] - 2, z = s->from[2] - 2, wide = std::min(s->to[0] + 2 - x, most), deep = std::min(s->to[2] + 2 - z, most);
                const int y = kind == FORTRESS ? 0 : std::max(s->from[1] - 6, extent.bottom), high = std::min(s->to[1] + 4, extent.top) - y;
                assert(s->to[1] <= extent.top && s->from[1] >= extent.bottom + 4 && s->place.found);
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
                if (kind == STRONGHOLD || kind == FORTRESS) {
                    // Somebody who gets in there finds nearly everything. Some rooms lie behind ladders, and in the Nether some bridges begin at others that lie too high.
                    const double share = share_within_reach(land, *s);
                    std::cout << STRUCTURE_NAMES[k] << " with seed " << seed << ": " << s->pieces.size() << " pieces, " << int(share * 100) << "% of the rooms within reach" << std::endl;
                    assert(share > 0.85);
                    int frames = 0, cages = 0;
                    for (const uint16_t block : land.blocks) { frames += is_end_frame(block); cages += block == (kind == FORTRESS ? BLAZE_CAGE : SILVERFISH_CAGE); }
                    if (kind == STRONGHOLD && land.has(s->place.x - 20, y, s->place.z - 20) && land.has(s->place.x + 20, y, s->place.z + 20)) assert(frames == 12 && cages == 1);
                }
                if (kind == END_CITY) {
                    // Stairs and bridges lead from the porch into every room of every tower, and aboard the ship if there is one.
                    const CityRooms &rooms = CityRooms::all();
                    const double share = share_within_reach(land, *s, { rooms.keel.get(), rooms.hall_keel.get() });
                    size_t towers = 0, ships = 0, vaults = 0, treasures = 0, lights = 0;
                    for (const Piece &p : s->pieces) {
                        for (const Drawing &top : rooms.crowns) towers += p.plan == top;
                        ships += p.plan == rooms.ship;
                        vaults += p.plan == rooms.vault;
                    }
                    for (const uint16_t block : land.blocks) { treasures += is_loot(block); lights += is_rod(block); }
                    std::cout << STRUCTURE_NAMES[k] << " with seed " << seed << ": " << s->pieces.size() << " pieces, " << towers << " towers, " << ships << " ships, " << s->residents.size() << " guards, " << int(share * 100) << "% of the rooms within reach" << std::endl;
                    assert(share == 1 && towers >= 2 && vaults == 1 && ships <= 1 && treasures == 2 + 2 * ships && lights > 40);
                    assert(tables == std::set<int>{ loot_of(END_CITY_LOOT_WEST) });
                    for (const Resident &r : s->residents) assert(r.who == Dweller::GUARD && !is_solid(land.get(r.x, r.y, r.z)) && is_solid(land.get(r.x, r.y - 1, r.z)));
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
