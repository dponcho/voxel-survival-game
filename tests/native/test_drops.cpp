#include "../../native/sandbox_world/core/chips.h"
#include "../../native/sandbox_world/core/drops.h"
#include <cassert>
#include <iostream>
#include <tuple>

using namespace cairn;

// A small world of stone below and air above. What lies around it is not loaded.
struct Room : Physics::Ground {
    static constexpr int SIDE = 32, HEIGHT = 40;
    std::vector<uint16_t> blocks = std::vector<uint16_t>(SIDE * SIDE * HEIGHT, AIR);
    Drops drops;
    Dice dice{ 5 };
    bool gone = false;

    Room() { fill(0, 0, 0, SIDE, 10, SIDE, STONE); }
    static bool inside(int x, int y, int z) { return x >= 0 && z >= 0 && y >= 0 && x < SIDE && z < SIDE && y < HEIGHT; }
    uint16_t &at(int x, int y, int z) { assert(inside(x, y, z)); return blocks[size_t(y + HEIGHT * (x + SIDE * z))]; }
    uint16_t get(int x, int y, int z) override { return gone ? UNKNOWN : inside(x, y, z) ? at(x, y, z) : y < 0 || y >= HEIGHT ? uint16_t(AIR) : UNKNOWN; }
    bool set(int x, int y, int z, uint16_t block) override { at(x, y, z) = block; return true; }
    void fill(int x, int y, int z, int sx, int sy, int sz, uint16_t block) {
        for (int k = z; k < z + sz; ++k) for (int i = x; i < x + sx; ++i) for (int j = y; j < y + sy; ++j) at(i, j, k) = block;
    }
    void pass(int ticks) { for (int t = 0; t < ticks; ++t) drops.tick(*this, 0); }
    Drops::Drop &put(double x, double y, double z, const Stack &what = { STICK, 1, 0 }) { return drops.add(what, x, y, z, 0, 0, 0, 0); }
    // Whether it lies partly inside something solid.
    bool is_stuck(const Drops::Drop &d) {
        const Box b = Drops::box_around(d);
        for (int z = int(std::floor(b.from[2])); z <= int(std::floor(b.to[2])); ++z) for (int x = int(std::floor(b.from[0])); x <= int(std::floor(b.to[0])); ++x) for (int y = int(std::floor(b.from[1])); y <= int(std::floor(b.to[1])); ++y) {
            if (!is_solid(get(x, y, z))) continue;
            const Box s = box_of(get(x, y, z));
            const int cell[3] = { x, y, z };
            bool touches = true;
            for (int a = 0; a < 3; ++a) touches = touches && b.from[a] < cell[a] + s.to[a] - 1e-4 && b.to[a] > cell[a] + s.from[a] + 1e-4;
            if (touches) return true;
        }
        return false;
    }
};

static bool is_about(double a, double b) { return std::abs(a - b) < 1e-3; }

static void check_landing() {
    // On a whole block, on half of one, on a chest, and on the ground beside a wall.
    Room room;
    room.at(12, 10, 10) = SCULK_SENSOR;
    room.at(14, 10, 10) = CHEST_WEST;
    room.at(16, 10, 10) = TORCH;
    for (const auto &[x, height] : std::initializer_list<std::pair<double, double>>{ { 10.5, 10 }, { 12.5, 10.5 }, { 14.5, 10.875 }, { 16.5, 10 } }) {
        room.drops.all.clear();
        room.put(x, 14, 10.5);
        room.pass(60);
        assert(room.drops.all.size() == 1 && is_about(room.drops.all[0].y, height) && room.drops.all[0].grounded && is_about(room.drops.all[0].x, x));
    }
    // What pops out of a block stays close, and does not end up inside of anything.
    for (int n = 0; n < 300; ++n) {
        Room hole;
        hole.fill(15, 5, 15, 1, 5, 1, AIR);
        hole.drops.pop({ COBBLE, 1, 0 }, 15, 6, 15, hole.dice);
        assert(hole.drops.all.size() == 1);
        hole.dice.roll(n + 1);
        for (int t = 0; t < 60; ++t) { hole.pass(1); assert(!hole.is_stuck(hole.drops.all[0])); }
        assert(is_about(hole.drops.all[0].y, 5) && std::floor(hole.drops.all[0].x) == 15 && std::floor(hole.drops.all[0].z) == 15);
    }
    // More than a stack comes in several.
    room.drops.all.clear();
    room.drops.pop({ STONE, 150, 0 }, 10, 12, 10, room.dice);
    assert(room.drops.all.size() == 3);
}

// Whatever flies around in a cave stays outside of its walls.
static void check_walls() {
    Room room;
    Dice dice{ 99 };
    for (int n = 0; n < 2500; ++n) room.at(1 + dice.roll(30), 10 + dice.roll(20), 1 + dice.roll(30)) = dice.roll(4) ? STONE : dice.roll(2) ? CHORUS_FLOWER : SCULK_SENSOR;
    int flown = 0;
    for (int n = 0; n < 3000; ++n) {
        const auto somewhere = [&](double from, double to) { return from + (to - from) * dice.roll(100000) / 100000.0; };
        Drops::Drop &d = room.drops.add({ uint16_t(STICK + n % 2), 1, 0 }, somewhere(2, 30), somewhere(11, 30), somewhere(2, 30), somewhere(-1, 1), somewhere(-1, 1), somewhere(-1, 1), 0);
        if (room.is_stuck(d)) { room.drops.all.pop_back(); continue; }
        ++flown;
        for (int t = 0; t < 40; ++t) {
            room.pass(1);
            assert(room.drops.all.size() == 1);
            if (room.is_stuck(room.drops.all[0])) { std::cerr << "Drop " << n << " got into a wall after " << t << " ticks" << std::endl; assert(false); }
        }
        room.drops.all.clear();
    }
    assert(flown > 1000);
}

static void check_liquids() {
    // It rises to the surface of a pond and stays there, drifts with a stream, and burns in lava.
    Room room;
    room.fill(5, 5, 5, 8, 5, 8, WATER);
    room.fill(5, 9, 5, 8, 1, 8, WATER_TOP);
    room.put(9, 5.2, 9);
    room.pass(400);
    assert(room.drops.all[0].y > 9.4 && room.drops.all[0].y < 9.95 && !room.drops.all[0].grounded);
    room.drops.all.clear();
    for (int step = 0; step < 8; ++step) room.at(15 + step, 10, 20) = step == 0 ? uint16_t(WATER_TOP) : flowing(Liquid::WATER, 8 - step);
    room.put(15.5, 10.2, 20.5);
    room.pass(200);
    assert(room.drops.all[0].x > 20);
    room.drops.all.clear();
    room.at(25, 9, 25) = LAVA_TOP;
    room.put(25.5, 10.5, 25.5);
    room.pass(60);
    assert(room.drops.all.empty());
}

// A cactus destroys what falls onto it and what gets pushed against it, but nothing beside it.
static void check_cactus() {
    for (const auto &[x, speed, stays] : std::initializer_list<std::tuple<double, double, bool>>{ { 10.5, 0.0, false }, { 11.4, 0.0, true }, { 11.4, -0.2, false }, { 9.9, 0.0, false } }) {
        Room room;
        room.at(10, 10, 10) = CACTUS;
        room.drops.add({ STICK, 1, 0 }, x, x == 10.5 ? 13 : 10, 10.5, speed, 0, 0, 0);
        room.pass(60);
        assert(room.drops.all.size() == size_t(stays));
    }
}

static void check_heaps() {
    Room room;
    room.put(10.5, 10, 10.5, { COAL, 20, 0 });
    room.put(10.9, 10, 10.5, { COAL, 30, 0 });
    room.put(10.7, 10, 10.6, { STICK, 5, 0 });
    room.put(10.6, 10, 10.6, { WOODEN_AXE, 1, 3 });
    room.put(10.6, 10, 10.7, { WOODEN_AXE, 1, 9 });
    room.pass(80);
    assert(room.drops.all.size() == 4);
    int coal = 0;
    for (const auto &d : room.drops.all) if (d.what.item == COAL) { coal += d.what.count; assert(is_about(d.x, 10.9)); }
    assert(coal == 50);
    room.put(10.9, 10, 10.5, { COAL, 30, 0 });
    room.pass(80);
    assert(room.drops.all.size() == 5); // They would be more than a stack.
    // Somebody takes some of it.
    const uint32_t number = room.drops.all[0].number;
    const int had = room.drops.all[0].what.count;
    room.drops.take(number, had);
    assert(room.drops.all.size() == 4 && room.drops.find(number) == nullptr);
}

static void check_time() {
    Room room;
    room.put(10.5, 10, 10.5);
    room.drops.all[0].wait = 10;
    room.pass(9);
    assert(room.drops.all[0].wait == 1);
    room.pass(Drops::LASTS - 11);
    assert(room.drops.all.size() == 1);
    room.gone = true;
    room.pass(100);
    assert(room.drops.all.size() == 1);
    room.gone = false;
    room.pass(2);
    assert(room.drops.all.empty());
    // There is a limit. The oldest makes room.
    for (size_t n = 0; n < Drops::MOST + 5; ++n) { room.put(1.5 + int(n % 28), 10, 1.5 + int(n / 28), { WOODEN_AXE, 1, int(n) }); if (n % 100 == 0) room.pass(1); }
    assert(room.drops.all.size() == Drops::MOST && std::none_of(room.drops.all.begin(), room.drops.all.end(), [](const Drops::Drop &d) { return d.what.wear < 5; }));
}

static void check_building() {
    // A block placed on it pushes it out at the open side, or up if there is none.
    Room room;
    room.put(10.5, 10, 10.5);
    room.pass(5);
    room.at(10, 10, 10) = STONE;
    for (const auto &[x, z] : { std::pair{ 9, 10 }, { 11, 10 }, { 10, 9 } }) room.at(x, 10, z) = STONE;
    room.pass(40);
    assert(std::floor(room.drops.all[0].z) == 11 && !room.is_stuck(room.drops.all[0]));
    room.drops.all.clear();
    room.at(10, 10, 11) = STONE;
    room.at(10, 10, 10) = AIR;
    room.put(10.5, 10, 10.5);
    room.pass(5);
    room.at(10, 10, 10) = STONE;
    room.pass(60);
    assert(room.drops.all[0].y >= 11 && !room.is_stuck(room.drops.all[0]));
}

static void check_chips() {
    Room room;
    Chips chips;
    chips.burst(TURF, 10, 10, 10, {}, room.dice);
    assert(chips.all.size() == 64);
    for (const Chips::Chip &c : chips.all) assert(std::string(tiles().names[c.picture]) == "soil" && c.x > 10 && c.x < 11 && c.y > 10 && c.y < 11);
    for (int t = 0; t < 41; ++t) {
        chips.tick(room);
        for (const Chips::Chip &c : chips.all) assert(c.y > 10);
    }
    assert(chips.all.empty());
    for (int n = 0; n < 10; ++n) chips.burst(STONE, 10, 10, 10, {}, room.dice);
    assert(chips.all.size() == Chips::MOST);
    chips.all.clear();
    for (int face = 0; face < 6; ++face) {
        chips.chip(STONE, 10, 20, 10, face, {}, room.dice);
        const Chips::Chip &c = chips.all.back();
        const int *out = detail::FACES[face].out;
        assert(is_about((c.x - 10.5) * out[0] + (c.y - 20.5) * out[1] + (c.z - 10.5) * out[2], 0.6));
    }
}

// What is eaten falls to pieces of its own picture, which come after those of all blocks.
static void check_crumbs() {
    Room room;
    Chips chips;
    chips.crumb(APPLE, 10.5, 12, 10.5, 0, 0.1, 0.05, {}, room.dice);
    assert(chips.all.size() == 1 && chips.all[0].picture == tiles().count + APPLE - FIRST_THING && chips.all[0].left + 4 <= 16);
    chips.tick(room);
    assert(is_about(chips.all[0].y, 12.06) && is_about(chips.all[0].z, 10.55));
}

int main() {
    // Halves of a chest find each other, and nothing takes up room outside of its cell.
    for (int front = 0; front < 4; ++front) {
        const int left = other_half(uint16_t(CHEST_LEFT_WEST + front)), right = other_half(uint16_t(CHEST_RIGHT_WEST + front));
        assert(left == side_to_the_right(front) && left == (right ^ 1) && left / 2 != front / 2 && other_half(uint16_t(CHEST_WEST + front)) == -1);
    }
    for (int b = 0; b < BLOCK_COUNT; ++b) for (int a = 0; a < 3; ++a) assert(box_of(uint16_t(b)).from[a] >= 0 && box_of(uint16_t(b)).to[a] <= 1 && box_of(uint16_t(b)).from[a] < box_of(uint16_t(b)).to[a]);
    check_landing();
    check_walls();
    check_liquids();
    check_cactus();
    check_heaps();
    check_time();
    check_building();
    check_chips();
    check_crumbs();
    std::cout << "Dropped things and chips move as they should" << std::endl;
}
