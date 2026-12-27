#pragma once
#include "mazes.h"
#include "nether.h"
#include <unordered_map>

namespace cairn {
// Fortresses of the Nether: bridges on high pillars that lead from tower to tower, and behind a gatehouse
// a castle of narrow halls. Blazes and charred skeletons haunt them. As in Java Edition the land is
// divided into fields of 27 squares with one place in each, where a fortress stands with a chance of
// two in five. What stands in the other places there does not exist here yet. The buildings are our own.

struct FortressRooms {
    Design bridge, plaza, tower, stair_tower, blaze_platform, gatehouse, hall, corner[2][2], hall_cross, hall_steps, balcony, garden;
    Drawing stub[3], parapet, opening;
    static constexpr int DECK = 5; // So high above the lowest layer of a bridge one walks.

    // The way across, with a wall on both sides, and the arch below it.
    static void deck(Canvas &c, int z0, int z1) {
        c.fill(0, DECK - 1, z0, 4, DECK - 1, z1, NETHER_BRICKS);
        c.fill(0, DECK, z0, 4, DECK + 4, z1, AIR);
        for (const int x : { 0, 4 }) for (int z = z0; z <= z1; ++z) {
            c.put(x, DECK, z, NETHER_BRICKS);
            if (z % 3 == 0) c.put(x, DECK + 1, z, NETHER_BRICK_FENCE);
        }
    }
    // Four legs that go down as far as they have to, and arches between them.
    static void legs(Canvas &c, int wide, int deep) {
        for (const int x : { 0, wide - 2 }) for (const int z : { 0, deep - 2 }) c.fill(x, 0, z, x + 1, DECK - 2, z + 1, NETHER_BRICKS);
        for (int x = 0; x < wide; ++x) for (int z = 0; z < deep; ++z) {
            const int off_x = std::min(x, wide - 1 - x), off_z = std::min(z, deep - 1 - z);
            if ((off_x < 2 || off_z < 2) && std::max(off_x, off_z) < 4) c.put(x, DECK - 2, z, NETHER_BRICKS);
            if ((off_x < 2 || off_z < 2) && std::max(off_x, off_z) < 3) c.put(x, DECK - 3, z, NETHER_BRICKS);
        }
        c.fill(0, DECK - 1, 0, wide - 1, DECK - 1, deep - 1, NETHER_BRICKS);
    }
    // A room on top of it with windows, and battlements around its roof.
    static void storey(Canvas &c, int wide, int deep, int high) {
        const int roof = DECK + high;
        draw_room(c, 0, DECK - 1, 0, wide - 1, roof, deep - 1, NETHER_BRICKS);
        for (int y = DECK + 1; y <= DECK + 2; ++y) {
            for (int x = 2; x < wide - 2; ++x) if (std::abs(x - wide / 2) > 1 && x % 2 == 0) { c.put(x, y, 0, NETHER_BRICK_FENCE); c.put(x, y, deep - 1, NETHER_BRICK_FENCE); }
            for (int z = 2; z < deep - 2; ++z) if (std::abs(z - deep / 2) > 1 && z % 2 == 0) { c.put(0, y, z, NETHER_BRICK_FENCE); c.put(wide - 1, y, z, NETHER_BRICK_FENCE); }
        }
        for (int x = 0; x < wide; ++x) for (const int z : { 0, deep - 1 }) if (x % 2 == 0) c.put(x, roof + 1, z, RED_NETHER_BRICKS);
        for (int z = 0; z < deep; ++z) for (const int x : { 0, wide - 1 }) if (z % 2 == 0) c.put(x, roof + 1, z, RED_NETHER_BRICKS);
    }
    // A narrow hall of the castle with slits for windows.
    static void passage(Canvas &c, int high) {
        draw_room(c, 0, 0, 0, c.wide - 1, high, c.deep - 1, NETHER_BRICKS);
        for (int z = 2; z < c.deep - 2; z += 2) for (const int x : { 0, c.wide - 1 }) c.fill(x, 2, z, x, 3, z, NETHER_BRICK_FENCE);
    }

    FortressRooms() {
        constexpr uint16_t N = NETHER_BRICKS;
        bridge = { drawn(5, DECK + 5, 19, [](Canvas &c) {
            c.door = 2;
            c.fill(0, 0, 0, 4, 1, 1, N);
            c.fill(0, 0, 17, 4, 1, 18, N);
            for (const int from : { 0, 15 }) c.fill(0, 2, from, 4, 2, from + 3, N);
            c.fill(0, 3, 0, 4, 3, 5, N);
            c.fill(0, 3, 13, 4, 3, 18, N);
            deck(c, 0, 18);
        }), DECK, { { 2, DECK, 0, 2 } }, false };
        // Where bridges meet: a wide place around a fire.
        plaza = { drawn(13, DECK + 6, 13, [](Canvas &c) {
            c.door = 6;
            legs(c, 13, 13);
            c.fill(0, DECK, 0, 12, DECK + 5, 12, AIR);
            for (int n = 0; n < 13; ++n) for (const int edge : { 0, 12 }) {
                if (std::abs(n - 6) < 2) continue;
                c.put(n, DECK, edge, N);
                c.put(edge, DECK, n, N);
                if (n % 2 == 0) { c.put(n, DECK + 1, edge, NETHER_BRICK_FENCE); c.put(edge, DECK + 1, n, NETHER_BRICK_FENCE); }
            }
            for (const int x : { 0, 12 }) for (const int z : { 0, 12 }) c.fill(x, DECK, z, x, DECK + 2, z, RED_NETHER_BRICKS);
            c.fill(5, DECK, 5, 7, DECK, 7, NETHER_BRICK_SLAB);
            c.put(6, DECK, 6, NETHER_ROCK);
            c.put(6, DECK + 1, 6, FIRE);
        }), DECK, { { 6, DECK, 0, 2 }, { 0, DECK, 6, 0 }, { 12, DECK, 6, 1 } }, false };
        tower = { drawn(9, DECK + 8, 9, [](Canvas &c) {
            c.door = 4;
            legs(c, 9, 9);
            storey(c, 9, 9, 6);
            for (const int x : { 1, 7 }) for (const int z : { 1, 7 }) c.fill(x, DECK, z, x, DECK + 5, z, RED_NETHER_BRICKS);
        }), DECK, { { 4, DECK, 0, 2 }, { 0, DECK, 4, 0 }, { 8, DECK, 4, 1 } } };
        // Six blocks up and out to the right.
        stair_tower = { drawn(9, DECK + 14, 9, [](Canvas &c) {
            c.door = 4;
            legs(c, 9, 9);
            storey(c, 9, 9, 12);
            for (int n = 0; n < 3; ++n) for (int z = 1; z <= 2; ++z) { // Along the far wall, and then along the left one.
                c.put(5 - n, DECK + n, z, Canvas::step(NETHER_BRICK_STAIRS_WEST, 0));
                if (n > 0) c.fill(5 - n, DECK, z, 5 - n, DECK + n - 1, z, N);
            }
            c.fill(1, DECK, 1, 2, DECK + 2, 2, N);
            for (int n = 0; n < 3; ++n) for (int x = 1; x <= 2; ++x) {
                c.put(x, DECK + 3 + n, 3 + n, Canvas::step(NETHER_BRICK_STAIRS_WEST, 3));
                c.fill(x, DECK, 3 + n, x, DECK + 2 + n, 3 + n, N);
            }
            c.fill(1, DECK + 5, 6, 7, DECK + 5, 7, N); // A landing over the way in.
            c.fill(6, DECK + 5, 3, 7, DECK + 5, 5, N);
            c.fill(1, DECK, 6, 2, DECK + 4, 7, N);
            for (int x = 3; x <= 5; ++x) c.put(x, DECK + 6, 6, NETHER_BRICK_FENCE);
            for (int z = 3; z <= 5; ++z) c.put(6, DECK + 6, z, NETHER_BRICK_FENCE);
            c.put(5, DECK + 6, 6, NETHER_BRICK_FENCE);
        }), DECK, { { 8, DECK + 6, 4, 1 } } };
        // Blazes come out of a cage at the top of some steps.
        blaze_platform = { drawn(9, DECK + 8, 11, [](Canvas &c) {
            c.door = 4;
            legs(c, 9, 11);
            c.fill(0, DECK, 0, 8, DECK + 7, 10, AIR);
            c.fill(0, DECK, 0, 8, DECK + 2, 5, N);
            c.fill(1, DECK - 1, 6, 7, DECK - 1, 10, N);
            for (int n = 0; n < 3; ++n) for (int x = 3; x <= 5; ++x) {
                c.put(x, DECK + n, 8 - n, Canvas::step(NETHER_BRICK_STAIRS_WEST, 2));
                if (n > 0) c.fill(x, DECK, 8 - n, x, DECK + n - 1, 8 - n, N);
            }
            for (int x = 0; x <= 8; ++x) for (const int z : { 0, 5 }) if (z == 0 || std::abs(x - 4) > 1) c.put(x, DECK + 3, z, NETHER_BRICK_FENCE);
            for (int z = 0; z <= 5; ++z) for (const int x : { 0, 8 }) c.put(x, DECK + 3, z, NETHER_BRICK_FENCE);
            for (int z = 6; z <= 10; ++z) for (const int x : { 0, 8 }) c.put(x, DECK, z, N);
            for (const int x : { 0, 8 }) for (const int z : { 0, 5 }) c.fill(x, DECK + 3, z, x, DECK + 5, z, RED_NETHER_BRICKS);
            c.put(4, DECK + 3, 2, RED_NETHER_BRICKS);
            c.put(4, DECK + 4, 2, BLAZE_CAGE);
        }), DECK, {}, false };
        // The way into the castle: a high hall around a well of lava.
        gatehouse = { drawn(13, DECK + 11, 13, [](Canvas &c) {
            c.door = 6;
            legs(c, 13, 13);
            c.fill(3, 0, 3, 9, DECK - 2, 9, N); // It carries the well.
            storey(c, 13, 13, 9);
            for (const int x : { 1, 11 }) for (const int z : { 1, 11 }) c.fill(x, DECK, z, x, DECK + 8, z, RED_NETHER_BRICKS);
            c.fill(4, DECK, 4, 8, DECK, 8, N);
            c.fill(5, DECK, 5, 7, DECK, 7, LAVA_TOP);
            for (const int x : { 4, 8 }) for (const int z : { 4, 8 }) c.fill(x, DECK + 1, z, x, DECK + 3, z, NETHER_BRICK_FENCE);
            c.fill(4, DECK + 4, 4, 8, DECK + 4, 8, NETHER_BRICK_SLAB);
            c.fill(5, DECK + 4, 5, 7, DECK + 4, 7, AIR);
        }), DECK, { { 6, DECK, 0, 2 } } };

        hall = { drawn(5, 7, 5, [](Canvas &c) { c.door = 2; passage(c, 5); crown(c); }), 1, { { 2, 1, 0, 2 } } };
        for (int side = 0; side < 2; ++side) for (int full = 0; full < 2; ++full) corner[side][full] = { drawn(5, 7, 5, [&](Canvas &c) {
            c.door = 2;
            draw_room(c, 0, 0, 0, 4, 5, 4, NETHER_BRICKS);
            const int far_x = side == 0 ? 4 : 0;
            for (int z = 1; z <= 3; z += 2) c.fill(far_x, 2, z, far_x, 3, z, NETHER_BRICK_FENCE);
            crown(c);
            if (full) c.put(side == 0 ? 3 : 1, 1, 1, FORTRESS_LOOT_SOUTH);
        }), 1, { { side * 4, 1, 2, side } } };
        hall_cross = { drawn(7, 7, 7, [](Canvas &c) { c.door = 3; draw_room(c, 0, 0, 0, 6, 5, 6, NETHER_BRICKS); for (const int x : { 1, 5 }) for (const int z : { 1, 5 }) c.fill(x, 1, z, x, 4, z, NETHER_BRICK_FENCE); crown(c); }),
            1, { { 3, 1, 0, 2 }, { 0, 1, 3, 0 }, { 6, 1, 3, 1 } } };
        // Seven blocks down.
        hall_steps = { drawn(5, 14, 11, [](Canvas &c) {
            c.door = 2;
            c.fill(0, 0, 0, 4, 12, 10, N);
            for (int z = 1; z < 10; ++z) { const int stands = z == 9 ? 8 : std::max(z - 1, 1); c.fill(1, stands, z, 3, std::min(stands + 3, 11), z, AIR); }
            draw_steps_down(c, 1, 3, 8, 8, 1, NETHER_BRICK_STAIRS_WEST, N);
            for (int z = 0; z < 11; z += 2) for (const int x : { 0, 4 }) c.put(x, 13, z, RED_NETHER_BRICKS);
        }), 8, { { 2, 1, 0, 2 } } };
        // A wide hall that is open to one side, high above the lava.
        balcony = { drawn(9, 7, 9, [](Canvas &c) {
            c.door = 4;
            c.fill(0, 0, 0, 8, 0, 8, N);
            c.fill(0, 1, 0, 8, 5, 8, AIR);
            c.fill(0, 5, 4, 8, 5, 8, N);
            c.walls(0, 1, 4, 8, 4, 8, N);
            c.fill(3, 1, 4, 5, 3, 4, AIR);
            c.fill(1, 1, 5, 7, 4, 7, AIR);
            for (int x = 0; x <= 8; ++x) c.put(x, 1, 0, x % 4 == 0 ? uint16_t(RED_NETHER_BRICKS) : uint16_t(NETHER_BRICK_FENCE));
            for (int z = 1; z < 4; ++z) for (const int x : { 0, 8 }) c.put(x, 1, z, NETHER_BRICK_FENCE);
        }), 1, { { 0, 1, 6, 0 }, { 8, 1, 6, 1 } } };
        // Wart grows in beds of soul sand beside some steps.
        garden = { drawn(13, 14, 13, [](Canvas &c) {
            c.door = 6;
            draw_room(c, 0, 0, 0, 12, 12, 12, NETHER_BRICKS);
            for (int x = 0; x < 13; x += 2) for (const int z : { 0, 12 }) { c.put(x, 13, z, RED_NETHER_BRICKS); c.put(z, 13, x, RED_NETHER_BRICKS); }
            for (int n = 2; n <= 10; n += 2) for (const int edge : { 0, 12 }) if (n != 6) { c.fill(n, 7, edge, n, 9, edge, NETHER_BRICK_FENCE); c.fill(edge, 7, n, edge, 9, n, NETHER_BRICK_FENCE); }
            // Steps up to a terrace at the far end.
            c.fill(1, 1, 1, 11, 4, 3, NETHER_BRICKS);
            for (int n = 0; n < 4; ++n) for (int x = 5; x <= 7; ++x) {
                c.put(x, 1 + n, 7 - n, Canvas::step(NETHER_BRICK_STAIRS_WEST, 2));
                if (n > 0) c.fill(x, 1, 7 - n, x, n, 7 - n, NETHER_BRICKS);
            }
            for (const int from : { 1, 9 }) {
                c.fill(from - (from == 9), 1, 4, from + 2 + (from == 1), 1, 10, NETHER_BRICKS);
                c.fill(from, 1, 4, from + 2, 1, 9, SOUL_SAND);
                for (int x = from; x <= from + 2; ++x) for (int z = 4; z <= 9; ++z) c.put(x, 2, z, uint16_t(NETHER_WART_0 + (x * 7 + z * 5) % 4));
            }
            c.fill(1, 5, 3, 4, 5, 3, NETHER_BRICK_FENCE);
            c.fill(8, 5, 3, 11, 5, 3, NETHER_BRICK_FENCE);
        }), 1, { { 6, 5, 0, 2 } } };
        // Where a bridge was never finished, or has fallen.
        for (int n = 0; n < 3; ++n) stub[n] = drawn(5, DECK + 5, 7, [&](Canvas &c) {
            c.door = 2;
            for (int x = 0; x < 5; ++x) {
                const int length = 2 + int(hash_cell(0x73747562u, x, n) % 5);
                for (int z = 6; z > 6 - length; --z) {
                    c.put(x, DECK - 1, z, N);
                    if (6 - z < length - 2) c.put(x, DECK - 2, z, N);
                    if ((x == 0 || x == 4) && 6 - z < length - 1) c.put(x, DECK, z, N);
                }
            }
        });
        parapet = drawn(3, 2, 1, [](Canvas &c) { c.fill(0, 0, 0, 2, 0, 0, N); c.put(1, 1, 0, NETHER_BRICK_FENCE); });
        opening = drawn(3, 3, 2, [](Canvas &) {}, AIR);
    }
    static void crown(Canvas &c) { for (int n = 0; n < c.wide; n += 2) for (const int z : { 0, c.deep - 1 }) c.put(n, c.high - 1, z, RED_NETHER_BRICKS); }
};

class Fortress : Maze {
public:
    Fortress(Chance &luck, Structure &plan) : Maze(luck, plan, 112) {}

    bool build(int x, int z) {
        static const FortressRooms rooms;
        out.on_surface = false;
        home_x = x + 2;
        home_z = z + 2;
        const Way first{ x + 2, 64, z + 2, chance.roll(4), 0 };
        put(rooms.plaza, first, Wear::NONE, NETHER_BRICKS);
        out.place = { first.x, first.y, first.z, true };
        ways.push_back({ first.x - DX[first.side], first.y, first.z - DZ[first.side], first.side ^ 1, 1, false, true }); // It has no way in, but a fourth way out.
        while (!ways.empty() && out.pieces.size() < 300) {
            const size_t at = size_t(chance.roll(int(ways.size())));
            const Way w = ways[at];
            ways[at] = ways.back();
            ways.pop_back();
            go_on(rooms, w);
        }
        // Java Edition puts its lowest stone between 48 and 70.
        const int high = out.to[1] - out.from[1], free = 70 - 48 + 1 - high;
        lift(48 + (free > 1 ? chance.roll(free) : 0) - out.from[1]);
        return true;
    }

private:
    enum Kind { BRIDGE, PLAZA, TOWER, STAIR_TOWER, BLAZE_PLATFORM, GATEHOUSE, HALL_, CROSS, TURN_RIGHT, TURN_LEFT, STEPS, BALCONY, GARDEN, KINDS };
    struct Odds { int weight, most; bool in_row; };
    static constexpr Odds ODDS[KINDS] = { { 30, 0, true }, { 10, 4, false }, { 10, 4, false }, { 10, 3, false }, { 5, 2, false }, { 5, 1, false },
        { 25, 0, true }, { 15, 5, false }, { 5, 10, false }, { 5, 10, false }, { 10, 3, true }, { 7, 2, false }, { 5, 2, false } };
    int counts[KINDS]{}, last = -1;

    void go_on(const FortressRooms &rooms, const Way &w) {
        const int from = w.inside ? HALL_ : BRIDGE, to = w.inside ? KINDS : HALL_;
        int sum = 0;
        for (int k = from; k < to; ++k) if (ODDS[k].most == 0 || counts[k] < ODDS[k].most) sum += ODDS[k].weight;
        for (int attempt = 0; attempt < 5 && w.depth <= 30; ++attempt) {
            int luck = chance.roll(sum), kind = from;
            for (; kind < to; ++kind) if ((ODDS[kind].most == 0 || counts[kind] < ODDS[kind].most) && (luck -= ODDS[kind].weight) < 0) break;
            if (kind == last && !ODDS[kind].in_row) continue;
            if (!put(*choose(rooms, kind), w, Wear::NONE, NETHER_BRICKS, w.inside || kind == GATEHOUSE)) continue;
            ++counts[kind];
            last = kind;
            open(rooms.opening, w);
            return;
        }
        // Nothing fits any more. Walls stay closed, and bridges end in the air.
        if (!w.open) return;
        const Piece end = placed(rooms.stub[chance.roll(3)], 2, FortressRooms::DECK, 6, w, Wear::NONE, AIR);
        const Room room{ end.rect(), end.y, end.y + end.plan->high - 1 };
        if (!is_taken(room)) { taken.push_back(room); out.add(end); }
        else doors.push_back(placed(rooms.parapet, 1, 0, 0, { w.x - DX[w.side], w.y, w.z - DZ[w.side], w.side, 0 }, Wear::NONE, AIR));
    }
    const Design *choose(const FortressRooms &rooms, int kind) {
        switch (kind) {
            case BRIDGE: return &rooms.bridge;
            case PLAZA: return &rooms.plaza;
            case TOWER: return &rooms.tower;
            case STAIR_TOWER: return &rooms.stair_tower;
            case BLAZE_PLATFORM: return &rooms.blaze_platform;
            case GATEHOUSE: return &rooms.gatehouse;
            case HALL_: return &rooms.hall;
            case CROSS: return &rooms.hall_cross;
            case TURN_RIGHT: case TURN_LEFT: return &rooms.corner[kind == TURN_RIGHT][chance.roll(3) == 0];
            case STEPS: return &rooms.hall_steps;
            case BALCONY: return &rooms.balcony;
            default: return &rooms.garden;
        }
    }
};

// Where they are, and what one of them looks like. Not for use by two threads at once.
class Fortresses {
public:
    static constexpr int SPACING = 27, GAP = 4, REACH = 144;
    static constexpr uint32_t SALT = 0x60cu;
    using Found = std::vector<std::shared_ptr<const Structure>>;

    explicit Fortresses(uint32_t world_seed) : seed(world_seed) {}
    const uint32_t seed;

    // The one of a field, or null.
    std::shared_ptr<const Structure> in_field(int field_x, int field_z) {
        const uint64_t key = uint64_t(uint32_t(field_x)) << 32 | uint32_t(field_z);
        if (const auto known = plans.find(key); known != plans.end()) return known->second;
        const uint32_t roll = hash_cell(seed ^ SALT, field_x, field_z);
        const int x = (field_x * SPACING + int(roll & 0xFFFF) % (SPACING - GAP)) * Square::SIZE, z = (field_z * SPACING + int(roll >> 16) % (SPACING - GAP)) * Square::SIZE;
        Chance chance{ hash_cell(seed ^ SALT ^ 0x9000u, field_x, field_z) };
        std::shared_ptr<Structure> plan;
        if (std::max(std::abs(x), std::abs(z)) <= NETHER_RADIUS - 200 && chance.roll(5) < 2) {
            plan = std::make_shared<Structure>();
            plan->kind = FORTRESS;
            if (!Fortress(chance, *plan).build(x, z)) plan = nullptr;
        }
        if (plans.size() > 64) plans.clear();
        plans.emplace(key, plan);
        return plan;
    }
    Found around(int x, int z, int wide, int deep) {
        constexpr int field = SPACING * Square::SIZE;
        Found found;
        for (int fz = floor_div(z - REACH - field, field); fz * field < z + deep + REACH; ++fz) for (int fx = floor_div(x - REACH - field, field); fx * field < x + wide + REACH; ++fx) {
            const uint32_t roll = hash_cell(seed ^ SALT, fx, fz);
            const int at_x = (fx * SPACING + int(roll & 0xFFFF) % (SPACING - GAP)) * Square::SIZE, at_z = (fz * SPACING + int(roll >> 16) % (SPACING - GAP)) * Square::SIZE;
            if (!Rect{ at_x - REACH, at_z - REACH, 2 * REACH, 2 * REACH }.touches({ x, z, wide, deep })) continue;
            if (auto plan = in_field(fx, fz); plan && plan->touches(x, z, wide, deep)) found.push_back(std::move(plan));
        }
        return found;
    }
    // Whether a place lies within one of its rooms, or on a bridge.
    bool contains(int x, int y, int z) {
        for (const auto &plan : around(x, z, 1, 1)) for (const Piece &p : plan->pieces) if (p.rect().contains(x, z) && y >= p.y && y < p.y + p.plan->high) return true;
        return false;
    }

private:
    std::unordered_map<uint64_t, std::shared_ptr<const Structure>> plans;
};

// ---- Into the Nether --------------------------------------------------------

// What stands there in natural land goes where a fortress takes away what it stands on, or hangs from.
inline bool is_in_the_way(const Structure &plan, const NetherFeature &f) {
    return std::any_of(plan.pieces.begin(), plan.pieces.end(), [&](const Piece &p) { return p.rect().contains(f.x, f.z, 2) && f.y < p.y + p.plan->high && f.y + f.height + 2 > p.y; });
}
constexpr int LONGEST = 16; // No plant of the Nether is higher than this.
// Every cell is worked out from the plans and the natural land alone, so that the same comes out however the world is cut into boxes.
inline void build_fortresses(Fortresses &fortresses, NetherSquares &squares, const BlockBox &box) {
    const Fortresses::Found found = fortresses.around(box.x - 1, box.z - 1, box.size_x + 2, box.size_z + 2);
    const auto each_column = [&](const Piece &p, int margin, auto use) {
        for (int z = std::max(box.z, p.z - margin); z < std::min(box.z + box.size_z, p.z + p.deep() + margin); ++z)
            for (int x = std::max(box.x, p.x - margin); x < std::min(box.x + box.size_x, p.x + p.wide() + margin); ++x) use(x, z);
    };
    for (const auto &plan : found) {
        for (const Piece &p : plan->pieces) each_column(p, 1, [&](int x, int z) {
            const int low = p.y, high = p.y + p.plan->high;
            const bool is_within = p.rect().contains(x, z);
            const NetherSquare &s = squares.around(x, z);
            const NetherBits &rock = s.rock[(z - s.z) * NetherSquare::SIZE + x - s.x];
            for (int y = box.y; y < std::min(box.y + box.size_y, high + LONGEST); ++y) {
                uint16_t &cell = box.at(x, y, z);
                if (cell == LAVA_TOP && y > NETHER_LAVA && y >= low - 1 && y <= high) cell = MAGMA; // A pool would run out.
                if (!is_within) continue;
                // Vines hang from the rock or from a fungus. Below a bridge there are none, so that no piece of one is left in the air.
                if (hangs(cell) && y < high) cell = AIR;
                if (y < low || !(needs_ground(cell) || cell == FIRE || cell == SOUL_FIRE)) continue;
                int ground = y;
                while (ground > 0 && !rock.at(ground)) --ground;
                if (ground < high) cell = AIR;
            }
        });
        // The legs of the bridges go down through the lava to firm ground.
        for (const Piece &p : plan->pieces) if (p.foundation != AIR && box.y < p.y) each_column(p, 0, [&](int x, int z) {
            if (const uint16_t lowest = p.block(x, p.y, z); lowest == KEEP || !is_cube(lowest)) return;
            const NetherSquare &s = squares.around(x, z);
            const NetherBits &rock = s.rock[(z - s.z) * NetherSquare::SIZE + x - s.x];
            for (int y = p.y - 1; y >= box.y && y > 0 && !rock.at(y); --y) if (y < box.y + box.size_y) box.at(x, y, z) = p.foundation;
        });
        for (const Piece &p : plan->pieces) each_column(p, 0, [&](int x, int z) {
            for (int y = std::max(box.y, p.y); y < std::min(box.y + box.size_y, p.y + p.plan->high); ++y) if (const uint16_t block = p.block(x, y, z); block != KEEP) box.at(x, y, z) = block;
        });
    }
}
} // namespace cairn
