#pragma once
#include "mazes.h"

namespace cairn {
// Strongholds: mazes of halls, stairs and libraries deep below the ground, with a portal to the End in one
// of the rooms. As in Java Edition there are 128 of them, in rings around the middle of the world: 3
// between 1,408 and 2,688 blocks away, then 6 and so on, as far as the world goes. Which rooms there
// are, how often, and what lies in their chests is as there. The rooms are Cairn's own.

// The sine of a part of a full turn, which has 65536 parts, in whole numbers: every machine has to put them in the same place.
constexpr int64_t sine_of(uint32_t turn) {
    const uint32_t t = turn & 0xFFFF, within = t & 0x3FFF;
    const int64_t x = int64_t(t & 0x4000 ? 0x4000 - within : within) * 4, square = x * x >> 16; // From 0 to ONE, over a quarter.
    const int64_t s = x * (102944 - (square * (42334 - (square * (5223 - (square * 307 >> 16)) >> 16)) >> 16)) >> 16;
    return t & 0x8000 ? -s : s;
}
constexpr bool likes_strongholds(Biome b) { return !is_ocean(b) && b != RIVER && b != FROZEN_RIVER && b != BEACH && b != SNOWY_BEACH && b != STONY_SHORE && b != SWAMP && b != MANGROVE_SWAMP; }
struct SquarePlace { int x, z; };
// The squares in which they begin, as far as those lie in the world.
inline std::vector<SquarePlace> stronghold_squares(uint32_t seed) {
    constexpr int COUNT = 128, DISTANCE = 32, FARTHEST = WORLD_RADIUS / Square::SIZE - 12;
    std::vector<SquarePlace> found;
    Chance chance{ hash_cell(seed ^ 0x60bu, 0, 0) };
    uint32_t turn = uint32_t(chance.roll(65536));
    for (int n = 0, ring = 0, in_ring = 0, wide = 3; n < COUNT; ++n) {
        const int off = 4 * DISTANCE + 6 * DISTANCE * ring + chance.from(-40, 40);
        const int x = int((sine_of(turn + 0x4000) * off + ONE / 2) >> 16), z = int((sine_of(turn) * off + ONE / 2) >> 16);
        if (std::max(std::abs(x), std::abs(z)) <= FARTHEST) {
            // Rather below land than below the sea, up to seven squares aside.
            SquarePlace best{ x, z };
            int least = INT32_MAX;
            for (int k = -7; k <= 7; k += 2) for (int i = -7; i <= 7; i += 2) {
                const int away = i * i + k * k;
                if (away >= least || std::max(std::abs(x + i), std::abs(z + k)) > FARTHEST) continue;
                if (likes_strongholds(biome_of(climate_at(seed, (x + i) * Square::SIZE + 8, (z + k) * Square::SIZE + 8)))) { least = away; best = { x + i, z + k }; }
            }
            found.push_back(best);
        }
        turn += 65536u / uint32_t(wide);
        if (++in_ring < wide) continue;
        ++ring;
        in_ring = 0;
        wide = std::min(wide + 2 * wide / (ring + 1), COUNT - n);
        turn += uint32_t(chance.roll(65536));
    }
    return found;
}

// ---- The rooms ------------------------------------------------------------

struct StrongholdRooms {
    Design hall[4], turn[2], steps, spiral, crossing[3], gallery, prison, treasury, library[2];
    Drawing doors[4];

    StrongholdRooms() {
        constexpr uint16_t B = STONE_BRICKS;
        // A plain hall, with ways to the sides or without.
        for (int kind = 0; kind < 4; ++kind) {
            hall[kind] = { drawn(5, 5, 7, [&](Canvas &c) {
                c.door = 2;
                draw_room(c, 0, 0, 0, 4, 4, 6, B);
                if (!(kind & 1)) c.put(1, 2, 3, TORCH_WEST);
                if (!(kind & 2)) c.put(3, 2, 3, TORCH_EAST);
            }), 1, { { 2, 1, 0, 2 } } };
            if (kind & 1) hall[kind].exits.push_back({ 0, 1, 3, 0 });
            if (kind & 2) hall[kind].exits.push_back({ 4, 1, 3, 1 });
        }
        for (int side = 0; side < 2; ++side) turn[side] = { drawn(5, 5, 5, [&](Canvas &c) {
            c.door = 2;
            draw_room(c, 0, 0, 0, 4, 4, 4, B);
        }), 1, { { side * 4, 1, 2, side } } };
        // Six blocks down, straight ahead.
        steps = { drawn(5, 11, 10, [&](Canvas &c) {
            c.door = 2;
            c.fill(0, 0, 0, 4, 10, 9, B);
            for (int z = 1; z < 9; ++z) { const int stands = z == 8 ? 7 : std::max(z - 1, 1); c.fill(1, stands, z, 3, std::min(stands + 3, 9), z, AIR); }
            draw_steps_down(c, 1, 3, 7, 7, 1, STONE_BRICK_STAIRS_WEST, B); // Doors are too low to begin right behind them.
            c.put(1, 9, 8, TORCH_WEST);
        }), 7, { { 2, 1, 0, 2 } } };
        // The same around a pillar, by half steps.
        spiral = { drawn(5, 11, 5, [&](Canvas &c) {
            constexpr int RING[8][2] = { { 2, 3 }, { 1, 3 }, { 1, 2 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 3, 2 }, { 3, 3 } };
            c.door = 2;
            draw_room(c, 0, 0, 0, 4, 10, 4, B);
            c.fill(2, 1, 2, 2, 9, 2, B);
            for (int n = 0; n <= 12; ++n) {
                const int x = RING[n % 8][0], z = RING[n % 8][1], halves = 14 - n;
                if (halves % 2) c.put(x, halves / 2, z, STONE_BRICK_SLAB);
                else c.put(x, halves / 2 - 1, z, B);
            }
        }), 7, { { 2, 1, 0, 2 } } };
        // Where ways meet: around a pillar with torches, around a basin, or below a store with a ladder.
        for (int kind = 0; kind < 3; ++kind) crossing[kind] = { drawn(11, 7, 11, [&](Canvas &c) {
            c.door = 5;
            draw_room(c, 0, 0, 0, 10, 6, 10, B);
            for (const int x : { 1, 9 }) for (const int z : { 1, 9 }) c.fill(x, 1, z, x, 5, z, CHISELED_STONE_BRICKS);
            if (kind == 0) {
                c.fill(4, 1, 4, 6, 1, 6, STONE_BRICK_SLAB);
                c.fill(5, 1, 5, 5, 5, 5, B);
                c.put(5, 2, 5, CHISELED_STONE_BRICKS);
                c.put(4, 3, 5, TORCH_EAST);
                c.put(6, 3, 5, TORCH_WEST);
                c.put(5, 3, 4, TORCH_SOUTH);
                c.put(5, 3, 6, TORCH_NORTH);
            } else if (kind == 1) {
                c.fill(3, 1, 3, 7, 1, 7, B);
                c.fill(4, 1, 4, 6, 1, 6, WATER_TOP);
                c.fill(5, 1, 5, 5, 3, 5, CHISELED_STONE_BRICKS);
                c.put(5, 4, 5, STONE_BRICK_SLAB);
                for (const int x : { 3, 7 }) for (const int z : { 3, 7 }) c.put(x, 2, z, TORCH);
            } else {
                for (const int x : { 2, 8 }) for (const int z : { 2, 8 }) c.fill(x, 1, z, x, 3, z, COBBLE);
                c.fill(1, 4, 1, 9, 4, 9, OAK_PLANKS);
                c.fill(4, 4, 4, 6, 4, 6, AIR);
                c.fill(1, 5, 1, 9, 5, 9, AIR);
                for (const int x : { 1, 9 }) for (const int z : { 1, 9 }) c.put(x, 4, z, CHISELED_STONE_BRICKS);
                for (int y = 1; y <= 4; ++y) c.put(9, y, 7, LADDER_EAST);
                c.put(2, 5, 1, STRONGHOLD_STORE_LOOT_SOUTH);
                c.put(1, 2, 3, TORCH_WEST);
                c.put(7, 5, 9, COBWEB);
                c.put(1, 5, 8, COBWEB);
            }
        }), 1, { { 5, 1, 0, 2 }, { 0, 1, 5, 0 }, { 10, 1, 5, 1 } } };
        // A high hall with a balcony, and five ways.
        gallery = { drawn(11, 9, 11, [&](Canvas &c) {
            c.door = 5;
            draw_room(c, 0, 0, 0, 10, 8, 10, B);
            c.fill(1, 1, 1, 3, 4, 6, B); // What carries the balcony is hollow.
            c.fill(1, 1, 2, 2, 3, 5, AIR);
            c.fill(3, 1, 3, 3, 2, 4, AIR);
            c.fill(1, 4, 7, 3, 4, 9, B);
            c.fill(3, 1, 7, 3, 3, 7, B);
            for (int z = 1; z < 7; ++z) c.put(3, 5, z, STONE_BRICK_WALL);
            for (int n = 0; n < 4; ++n) for (const int z : { 7, 8 }) { // Steps up to the west.
                c.put(7 - n, n + 1, z, Canvas::step(STONE_BRICK_STAIRS_WEST, 0));
                if (n > 0) c.fill(7 - n, 1, z, 7 - n, n, z, B);
            }
            c.put(9, 3, 2, TORCH_EAST);
            c.put(9, 3, 8, TORCH_EAST);
            c.put(1, 6, 8, TORCH_WEST);
        }), 1, { { 5, 1, 0, 2 }, { 10, 1, 5, 1 }, { 0, 5, 5, 0 }, { 2, 5, 0, 2 } } };
        // Cells behind bars.
        prison = { drawn(9, 5, 11, [&](Canvas &c) {
            c.door = 2;
            draw_room(c, 0, 0, 0, 8, 4, 10, B);
            c.fill(4, 1, 1, 4, 3, 9, IRON_BARS);
            c.fill(4, 1, 5, 7, 3, 5, B);
            for (const int z : { 1, 9 }) c.fill(4, 1, z, 4, 3, z, B);
            c.fill(4, 1, 3, 4, 2, 3, AIR);
            c.fill(4, 1, 7, 4, 2, 7, AIR);
            c.put(7, 1, 1, COBWEB);
            c.put(6, 3, 9, COBWEB);
            c.put(5, 1, 9, STONE_BRICK_SLAB);
            c.put(6, 1, 9, STONE_BRICK_SLAB);
            c.put(1, 2, 5, TORCH_WEST);
        }), 1, { { 2, 1, 0, 2 } } };
        treasury = { drawn(5, 5, 7, [&](Canvas &c) {
            c.door = 2;
            draw_room(c, 0, 0, 0, 4, 4, 6, B);
            c.fill(3, 1, 2, 3, 3, 4, B);
            c.fill(3, 2, 3, 3, 2, 3, STRONGHOLD_HALL_LOOT_WEST);
            c.put(3, 1, 2, Canvas::step(STONE_BRICK_STAIRS_WEST, 1));
            c.put(3, 1, 4, Canvas::step(STONE_BRICK_STAIRS_WEST, 1));
            c.put(3, 2, 2, AIR);
            c.put(3, 2, 4, AIR);
            c.fill(3, 3, 2, 3, 3, 4, AIR);
            c.put(1, 2, 3, TORCH_WEST);
        }), 1, { { 2, 1, 0, 2 } } };
        for (int kind = 0; kind < 2; ++kind) library[kind] = { drawn(13, kind == 0 ? 11 : 6, 15, [&](Canvas &c) { shelves(c, kind == 0); }), 1, {} };
        // An opening, one with a door in it, one with bars around it, and one whose iron door has rusted open.
        doors[0] = drawn(3, 3, 2, [](Canvas &) {}, AIR);
        doors[1] = drawn(3, 3, 2, [](Canvas &c) { c.fill(1, 0, 1, 1, 1, 1, AIR); c.set_door(1, 0, 0, OAK_DOOR_LEFT_WEST, 3); });
        doors[2] = drawn(3, 3, 2, [](Canvas &c) { c.fill(0, 0, 0, 2, 2, 0, IRON_BARS); c.fill(1, 0, 0, 1, 1, 0, AIR); }, AIR);
        doors[3] = drawn(3, 3, 2, [](Canvas &c) {
            c.fill(1, 0, 1, 1, 1, 1, AIR);
            c.set_door(1, 0, 0, IRON_DOOR_LEFT_WEST, 3);
            for (int y = 0; y < 2; ++y) c.put(1, y, 0, with_open(c.get(1, y, 0), true));
        });
    }

    // Shelves along the walls and across the room, dust, and with a gallery a second floor above them.
    static void shelves(Canvas &c, bool is_high) {
        c.door = 6;
        const int top = c.high - 1;
        draw_room(c, 0, 0, 0, 12, top, 14, STONE_BRICKS);
        c.fill(1, 0, 1, 11, 0, 13, OAK_PLANKS);
        const auto wall_of_books = [&](int y) {
            for (int z = 1; z <= 13; ++z) for (const int x : { 1, 11 }) c.fill(x, y, z, x, y + 2, z, z % 4 == 1 ? uint16_t(OAK_PLANKS) : uint16_t(BOOKSHELF));
        };
        wall_of_books(1);
        for (const int z : { 4, 7, 10 }) for (const int x : { 3, 8 }) c.fill(x, 1, z, x + 1, 3, z, BOOKSHELF);
        for (const int z : { 3, 11 }) { c.put(2, 3, z, COBWEB); c.put(10, 3, 14 - z, COBWEB); }
        c.put(4, 2, 8, COBWEB);
        c.put(9, 1, 5, COBWEB);
        for (const int x : { 5, 7 }) c.put(x, 2, 13, TORCH_SOUTH);
        // A desk with something in it.
        c.fill(5, 1, 1, 7, 1, 1, OAK_SLAB_HUNG);
        c.put(6, 1, 2, Canvas::step(OAK_STAIRS_WEST, 3));
        c.put(4, 1, 1, STRONGHOLD_LIBRARY_LOOT_SOUTH);
        if (!is_high) { c.put(6, 4, 7, LANTERN_HUNG); return; }
        c.fill(1, 4, 1, 11, 4, 13, OAK_PLANKS);
        c.fill(4, 4, 4, 8, 4, 10, AIR);
        c.fill(1, 5, 1, 11, 9, 13, AIR);
        wall_of_books(5);
        for (int z = 1; z <= 13; ++z) for (const int x : { 1, 11 }) if (z % 4 == 1) c.fill(x, 8, z, x, 9, z, OAK_PLANKS);
        for (int x = 3; x <= 9; ++x) for (const int z : { 3, 11 }) c.put(x, 5, z, OAK_FENCE);
        for (int z = 3; z <= 11; ++z) for (const int x : { 3, 9 }) c.put(x, 5, z, OAK_FENCE);
        c.put(8, 4, 7, OAK_PLANKS);
        for (int y = 1; y <= 4; ++y) c.put(9, y, 7, LADDER_WEST); // On the end of a shelf.
        c.put(9, 5, 7, AIR);
        c.put(6, 9, 7, OAK_FENCE);
        c.put(6, 8, 7, OAK_FENCE);
        for (const int side : { -1, 1 }) { c.put(6 + side, 8, 7, OAK_FENCE); c.put(6, 8, 7 + side, OAK_FENCE); c.put(6 + side, 7, 7, LANTERN_HUNG); c.put(6, 7, 7 + side, LANTERN_HUNG); }
        c.put(6, 5, 1, STRONGHOLD_LIBRARY_LOOT_SOUTH);
        c.put(2, 7, 3, COBWEB);
        c.put(10, 6, 12, COBWEB);
    }
};

// The room with the portal. Each piece of the frame holds an eye already with a chance of one in ten.
inline Design portal_room(Chance &chance) {
    return { drawn(13, 11, 17, [&](Canvas &c) {
        constexpr uint16_t B = STONE_BRICKS;
        c.door = 6;
        draw_room(c, 0, 1, 0, 12, 10, 16, B);
        c.fill(0, 0, 0, 12, 0, 16, B);
        // Lava on both sides of the way.
        for (const int x : { 1, 11 }) c.fill(x, 1, 2, x, 1, 13, LAVA_TOP);
        // The platform with a pit of lava below the portal.
        c.fill(3, 2, 2, 9, 3, 10, B);
        c.fill(5, 2, 5, 7, 2, 7, LAVA_TOP);
        c.fill(5, 3, 5, 7, 3, 7, AIR);
        const auto frame = [&](int x, int z) { c.put(x, 4, z, chance.one_in(10) ? END_FRAME_FILLED : END_FRAME); };
        for (int n = 5; n <= 7; ++n) { frame(n, 4); frame(n, 8); frame(4, n); frame(8, n); }
        for (const int x : { 4, 8 }) for (const int z : { 4, 8 }) c.put(x, 4, z, STONE_BRICK_SLAB);
        // Two steps lead up to it.
        c.fill(4, 2, 12, 8, 2, 12, Canvas::step(STONE_BRICK_STAIRS_WEST, 2));
        c.fill(4, 2, 11, 8, 2, 11, B);
        c.fill(4, 3, 11, 8, 3, 11, Canvas::step(STONE_BRICK_STAIRS_WEST, 2));
        c.put(6, 4, 10, SILVERFISH_CAGE);
        // Pillars with torches, and blind windows between them.
        for (const int x : { 1, 11 }) for (const int z : { 1, 14 }) c.fill(x, 1, z, x, 9, z, CHISELED_STONE_BRICKS);
        for (const int z : { 4, 7, 10 }) for (const int x : { 0, 12 }) c.fill(x, 4, z, x, 6, z, POLISHED_DEEPSLATE);
        for (const int z : { 4, 7, 10 }) for (const int x : { 0, 12 }) c.put(x, 7, z, Canvas::step(STONE_BRICK_STAIRS_WEST, x == 0 ? 0 : 1, true));
        for (const int x : { 2, 10 }) c.put(x, 4, 1, TORCH_NORTH);
        for (const int x : { 3, 9 }) c.put(x, 4, 15, TORCH_SOUTH);
        for (int x = 3; x <= 9; x += 3) c.fill(x, 9, 1, x, 9, 15, B);
    }), 2, {} };
}

class Stronghold : Maze {
public:
    Stronghold(uint32_t world_seed, Chance &luck, Structure &plan) : Maze(luck, plan, 112), seed(world_seed) {}

    bool build(int x, int z) {
        static const StrongholdRooms rooms;
        out.on_surface = false;
        home_x = x + 2;
        home_z = z + 2;
        // Everybody has to find the portal, so it is planned anew until there is one.
        for (int attempt = 0; attempt < 100 && !has_portal; ++attempt) grow(rooms, x, z);
        if (!has_portal) return false;
        settle();
        return true;
    }

private:
    const uint32_t seed;
    enum Kind { HALL, PRISON, TURN_LEFT, TURN_RIGHT, CROSSING, STEPS, SPIRAL, GALLERY, TREASURY, LIBRARY, PORTAL, KINDS };
    struct Odds { int weight, most, from_depth; };
    static constexpr Odds ODDS[KINDS] = { { 40, 0, 0 }, { 5, 5, 0 }, { 20, 0, 0 }, { 20, 0, 0 }, { 10, 6, 0 }, { 5, 5, 0 }, { 5, 5, 0 }, { 5, 4, 0 }, { 5, 4, 0 }, { 10, 2, 5 }, { 20, 1, 6 } };
    int counts[KINDS]{};
    bool has_portal = false;

    void grow(const StrongholdRooms &rooms, int x, int z) {
        out.pieces.clear();
        for (int axis = 0; axis < 3; ++axis) { out.from[axis] = 1 << 30; out.to[axis] = -(1 << 30); }
        ways.clear();
        taken.clear();
        doors.clear();
        std::fill(std::begin(counts), std::end(counts), 0);
        const Way first{ x + 2, 0, z + 2, chance.roll(4), 0 };
        put(rooms.spiral, first, Wear::OLD, AIR);
        // As long as there are kinds of which there may be only so many, it goes on.
        for (int number = 0; !ways.empty() && out.pieces.size() < 400; ++number) {
            const size_t at = number == 0 ? 0 : size_t(chance.roll(int(ways.size())));
            const Way w = ways[at];
            ways[at] = ways.back();
            ways.pop_back();
            if (w.depth <= 50) go_on(rooms, w, number == 0);
        }
    }
    void go_on(const StrongholdRooms &rooms, const Way &w, bool is_second) {
        int sum = 0;
        bool is_done = true;
        for (int k = 0; k < KINDS; ++k) {
            if (ODDS[k].most > 0 && counts[k] < ODDS[k].most) is_done = false;
            if (ODDS[k].most == 0 || counts[k] < ODDS[k].most) sum += ODDS[k].weight;
        }
        if (is_done) return;
        for (int attempt = 0; attempt < 5; ++attempt) {
            int luck = chance.roll(sum), kind = 0;
            for (; kind < KINDS; ++kind) if ((ODDS[kind].most == 0 || counts[kind] < ODDS[kind].most) && (luck -= ODDS[kind].weight) < 0) break;
            if (is_second && attempt == 0) kind = GALLERY;
            if (w.depth < ODDS[kind].from_depth) continue;
            const Design made = kind == PORTAL ? portal_room(chance) : Design();
            const Design &design = kind == PORTAL ? made : *choose(rooms, kind);
            const size_t before = out.pieces.size();
            if (!put(design, w, Wear::OLD, AIR)) continue;
            ++counts[kind];
            if (kind == PORTAL) {
                has_portal = true;
                // In front of its steps.
                const Piece &p = out.pieces[before];
                int px = 6, pz = 14;
                p.plan->turn(px, pz, p.turns);
                out.place = { p.x + px, p.y + 2, p.z + pz, true };
            }
            const int door = chance.roll(5);
            open(rooms.doors[door < 2 ? 0 : door - 1], w);
            return;
        }
    }
    const Design *choose(const StrongholdRooms &rooms, int kind) {
        switch (kind) {
            case HALL: return &rooms.hall[chance.roll(4)];
            case PRISON: return &rooms.prison;
            case TURN_LEFT: return &rooms.turn[0];
            case TURN_RIGHT: return &rooms.turn[1];
            case CROSSING: return &rooms.crossing[std::min(chance.roll(5), 2)];
            case STEPS: return &rooms.steps;
            case SPIRAL: return &rooms.spiral;
            case GALLERY: return &rooms.gallery;
            case TREASURY: return &rooms.treasury;
            default: return &rooms.library[chance.roll(2)]; // The high one or the low one.
        }
    }
    // How deep it lies: anywhere between the bottom of the world and ten blocks below the sea, and below all of the land above it.
    void settle() {
        int highest = SEA - 10;
        for (const Room &room : taken) for (const int x : { room.rect.x, room.rect.x + room.rect.wide }) for (const int z : { room.rect.z, room.rect.z + room.rect.deep }) {
            const Corner land = land_at(climate_at(seed, x, z));
            highest = std::min(highest, ((land.base - land.rough) >> 8) - 5);
        }
        const int high = out.to[1] - out.from[1], least = WORLD_BOTTOM + 6 + high;
        lift((highest > least ? least + chance.roll(highest - least) : least) - out.to[1]);
    }
};
inline bool plan_stronghold(uint32_t seed, int x, int z, Chance &chance, Structure &out) { return Stronghold(seed, chance, out).build(x, z); }
} // namespace cairn
