#pragma once
#include "mazes.h"
#include "the_end.h"
#include <array>
#include <map>
#include <unordered_map>

namespace cairn {
// Cities on the wide islands of the End: a hall on the ground, slender towers over it, and bridges high
// above the land that lead to other towers, which stand on nothing. In one of them lies the treasure,
// and at the end of some bridge there may be a ship. As in Java Edition the land is divided into
// fields of 20 squares with one place in each, more often near its middle, and a city stands there
// if it is far enough inland. The buildings are our own.

struct CityRooms {
    static constexpr int SHAFT = 9, HALL = 15, STOREY = 5; // How wide towers and halls are, and how far it is from floor to floor.
    static constexpr int CROWN = 13;                       // The top of a tower reaches out this much around its shaft,
    static constexpr int CROWN_HIGH = 13;                  // and this is how high it is.
    static constexpr int DECK = 2;                         // So high above the lowest layer of a bridge one walks,
    static constexpr int SPAN = 8, CLIMB = 4;              // which is so long, and some go up or down so far.
    static constexpr int BOARD = 6;                        // The deck of the ship.
    static constexpr uint16_t P = PURPUR, L = PURPUR_PILLAR, B = END_STONE_BRICKS, W = END_STONE_BRICK_WALL;
    static constexpr uint16_t step(int side, bool hung = false) { return Canvas::step(PURPUR_STAIRS_WEST, side, hung); }

    Drawing entry, storeys[3], vault, hall, crowns[3], keel, hall_keel, porch, bridge, climb, descent, ship, door;

    // Every storey of a tower is the one below it, turned once to the right. The stairs go up along the
    // western wall to the north, and so those from below arrive along the southern wall from the east.
    static void floor(Canvas &c, int at, int y, bool is_first) {
        c.fill(at, y, at, at + SHAFT - 1, y, at + SHAFT - 1, P);
        c.fill(at + 2, y, at + 2, at + 6, y, at + 6, B);
        if (is_first) return;
        c.put(at + 2, y, at + 7, step(0));
        c.fill(at + 3, y, at + 7, at + 5, y, at + 7, AIR);
        c.fill(at + 3, y + 1, at + 6, at + 5, y + 1, at + 6, W);
    }
    static void stairs(Canvas &c, int at, int y) {
        for (int n = 1; n < STOREY; ++n) {
            c.put(at + 1, y + n, at + 7 - n, step(2));
            if (n > 1) c.fill(at + 1, y + 1, at + 7 - n, at + 1, y + n - 1, at + 7 - n, P);
        }
    }
    static void shaft(Canvas &c, bool is_first) {
        constexpr int last = SHAFT - 1;
        c.fill(0, 1, 0, last, STOREY - 1, last, AIR);
        c.walls(0, 1, 0, last, STOREY - 1, last, B);
        c.corners(0, 1, 0, last, STOREY - 1, last, L);
        for (const int side : { 0, last }) {
            c.fill(3, 2, side, 5, 3, side, GLASS_PANE);
            c.fill(side, 2, 3, side, 3, 5, GLASS_PANE);
        }
        floor(c, 0, 0, is_first);
        stairs(c, 0, 0);
        c.put(4, STOREY - 1, 4, END_ROD_DOWN);
    }
    // Steps upside down below a square, narrower from layer to layer, with a light at the tip.
    static void taper(Canvas &c, int wide, int top) {
        for (int n = 0; n <= wide / 2; ++n) {
            const int a = n, b = wide - 1 - n, y = top - n;
            if (a == b) { c.put(a, y, a, L); c.put(a, y - 1, a, END_ROD_DOWN); break; }
            c.fill(a, y, a, b, y, b, B);
            ledge(c, a, y, b);
        }
    }
    // Steps up to something from all sides.
    static void ring(Canvas &c, int x0, int y, int z0, int x1, int z1) {
        c.fill(x0, y, z0, x1, y, z0, step(3));
        c.fill(x0, y, z1, x1, y, z1, step(2));
        c.fill(x0, y, z0 + 1, x0, y, z1 - 1, step(1));
        c.fill(x1, y, z0 + 1, x1, y, z1 - 1, step(0));
    }
    // A ring of steps upside down that carries something wider.
    static void ledge(Canvas &c, int a, int y, int b) {
        c.fill(a, y, a, b, y, a, step(3, true));
        c.fill(a, y, b, b, y, b, step(2, true));
        c.fill(a, y, a + 1, a, y, b - 1, step(1, true));
        c.fill(b, y, a + 1, b, y, b - 1, step(0, true));
    }

    CityRooms() {
        entry = drawn(SHAFT, STOREY, SHAFT, [](Canvas &c) { shaft(c, true); });
        // One is bare, one has lights around a pillar, and in one somebody could sit down.
        for (int look = 0; look < 3; ++look) storeys[look] = drawn(SHAFT, STOREY, SHAFT, [&](Canvas &c) {
            shaft(c, false);
            if (look == 1) {
                c.fill(4, 1, 4, 4, STOREY - 1, 4, L);
                c.put(3, 3, 4, END_ROD_WEST);
                c.put(5, 3, 4, END_ROD_EAST);
                c.put(4, 3, 3, END_ROD_NORTH);
                c.put(4, 3, 5, END_ROD_SOUTH);
            } else if (look == 2) {
                c.fill(3, 1, 3, 5, 1, 5, uint16_t(WHITE_CARPET + 2)); // Magenta.
                c.put(4, 1, 4, uint16_t(PURPUR_SLAB + 1));
                c.put(3, 1, 4, step(0));
                c.put(5, 1, 4, step(1));
            }
            c.spots.push_back({ 6, 1, 5, uint8_t(Dweller::GUARD), 0 });
        });
        // Where the treasure is.
        vault = drawn(SHAFT, STOREY, SHAFT, [](Canvas &c) {
            shaft(c, false);
            c.fill(6, 1, 2, 6, 1, 4, P);
            c.put(6, 2, 2, END_CITY_LOOT_WEST);
            c.put(6, 2, 4, END_CITY_LOOT_WEST);
            c.put(6, 2, 3, ENDER_CHEST_WEST);
            c.spots.push_back({ 4, 1, 3, uint8_t(Dweller::GUARD), 1 });
            c.spots.push_back({ 6, 1, 5, uint8_t(Dweller::GUARD), 1 });
        });
        // Two storeys at once with an open middle. The tower goes on through its roof.
        hall = drawn(HALL, 2 * STOREY + 3, HALL, [](Canvas &c) {
            constexpr int last = HALL - 1, roof = 2 * STOREY, at = (HALL - SHAFT) / 2;
            c.door = HALL / 2;
            c.fill(0, 0, 0, last, 0, last, P);
            c.fill(1, 0, 1, last - 1, 0, last - 1, B);
            for (int n = 5; n <= 9; ++n) for (int k = 5; k <= 9; ++k) if (std::abs(n - 7) + std::abs(k - 7) < 4) c.put(n, 0, k, (n + k) % 2 == 0 ? P : B);
            c.fill(1, 1, 1, last - 1, roof - 1, last - 1, AIR);
            c.walls(0, 1, 0, last, roof - 1, last, B);
            for (const int n : { 0, 4, 10, last }) for (const int side : { 0, last }) { c.fill(n, 1, side, n, roof - 1, side, L); c.fill(side, 1, n, side, roof - 1, n, L); }
            for (const int side : { 0, last }) for (const auto &gap : { std::pair<int, int>{ 2, 4 }, std::pair<int, int>{ 7, 8 } }) for (const int n : { 2, 6, 7, 8, 12 }) {
                c.fill(n, gap.first, side, n, gap.second, side, GLASS_PANE);
                c.fill(side, gap.first, n, side, gap.second, n, GLASS_PANE);
            }
            // The way in.
            c.fill(6, 1, last, 8, 3, last, AIR);
            c.put(6, 4, last, step(0, true));
            c.put(8, 4, last, step(1, true));
            c.put(7, 4, last, AIR);
            // The gallery.
            c.walls(0, STOREY, 0, last, STOREY, last, P);
            c.fill(1, STOREY, 1, last - 1, STOREY, last - 1, B);
            c.fill(6, STOREY, 6, 10, STOREY, 10, AIR);
            for (int n = 5; n <= 11; ++n) for (const int side : { 5, 11 }) { c.put(n, STOREY, side, P); c.put(side, STOREY, n, P); c.put(n, STOREY + 1, side, W); c.put(side, STOREY + 1, n, W); }
            for (const int x : { 5, 11 }) for (const int z : { 5, 11 }) { c.fill(x, 1, z, x, STOREY - 1, z, L); c.put(x, STOREY + 1, z, L); c.put(x, STOREY + 2, z, END_ROD_UP); }
            stairs(c, at, 0);
            c.put(at + 1, STOREY, at + 2, step(2));
            c.fill(at + 1, STOREY, at + 3, at + 1, STOREY, at + 5, AIR);
            for (int n = 1; n < STOREY; ++n) { // The second flight, along the northern side.
                c.put(at + 1 + n, STOREY + n, at + 1, step(1));
                if (n > 1) c.fill(at + 1 + n, STOREY + 1, at + 1, at + 1 + n, STOREY + n - 1, at + 1, P);
            }
            // The roof with a terrace around the tower.
            c.fill(0, roof, 0, last, roof, last, B);
            ledge(c, 0, roof, last);
            c.fill(at, roof, at, last - at, roof, last - at, KEEP);
            c.fill(1, roof + 1, 1, last - 1, roof + 2, last - 1, AIR);
            c.fill(at, roof + 1, at, last - at, roof + 2, last - at, KEEP);
            c.walls(0, roof + 1, 0, last, roof + 1, last, W);
            c.corners(0, roof + 1, 0, last, roof + 1, last, L);
            c.corners(0, roof + 2, 0, last, roof + 2, last, END_ROD_UP);
            for (const int x : { 2, 12 }) for (const int z : { 2, 12 }) c.put(x, STOREY - 1, z, END_ROD_DOWN);
            c.spots.push_back({ 10, 1, 3, uint8_t(Dweller::GUARD), 0 });
            c.spots.push_back({ 12, STOREY + 1, 8, uint8_t(Dweller::GUARD), 0 });
        });
        // Steps up to the hall, between two lamps.
        porch = drawn(7, 5, 3, [](Canvas &c) {
            c.door = 3;
            c.fill(0, 0, 0, 6, 0, 1, B);
            c.fill(0, 1, 0, 6, 4, 2, AIR);
            c.fill(1, 0, 2, 5, 0, 2, step(2));
            c.fill(2, 0, 0, 4, 0, 1, P);
            for (const int x : { 0, 6 }) { c.fill(x, 0, 2, x, 0, 2, B); c.fill(x, 1, 1, x, 2, 1, W); c.put(x, 3, 1, END_ROD_UP); }
        });
        // What the tops have in common: a wide terrace. The lowest layer hangs around the storey below.
        const auto terrace = [](Canvas &c) {
            constexpr int last = CROWN - 1, at = (CROWN - SHAFT) / 2;
            ledge(c, 1, 0, last - 1);
            c.fill(1, 1, 1, last - 1, 1, last - 1, P);
            ledge(c, 0, 1, last);
            c.fill(0, 2, 0, last, 5, last, AIR);
            floor(c, at, 1, false);
            c.walls(0, 2, 0, last, 2, last, W);
            c.corners(0, 2, 0, last, 2, last, L);
            c.corners(0, 3, 0, last, 3, last, END_ROD_UP);
        };
        // An open room under a roof of steps.
        crowns[0] = drawn(CROWN, CROWN_HIGH, CROWN, [&](Canvas &c) {
            constexpr int last = CROWN - 1, at = (CROWN - SHAFT) / 2;
            terrace(c);
            c.corners(at, 2, at, last - at, 4, last - at, L);
            c.walls(at, 5, at, last - at, 5, last - at, P);
            for (const int n : { at + 1, last - at - 1 }) for (const int side : { at, last - at }) { c.put(n, 4, side, step(n == at + 1 ? 0 : 1, true)); c.put(side, 4, n, step(n == at + 1 ? 2 : 3, true)); }
            c.hipped(1, last - 1, 6, 1, last - 1, PURPUR_STAIRS_WEST, L);
            c.put(last / 2, 12, last / 2, END_ROD_UP);
            c.put(last / 2, 10, last / 2, END_ROD_DOWN);
            c.spots.push_back({ 9, 2, 4, uint8_t(Dweller::GUARD), 0 });
        });
        // A dome of glass between ribs, with a light in it that can be seen from afar.
        crowns[1] = drawn(CROWN, 9, CROWN, [&](Canvas &c) {
            constexpr int MIDDLE = CROWN / 2, WIDE = 5;
            terrace(c);
            const auto within = [](int i, int y, int k) { return i * i + y * y + k * k <= WIDE * WIDE + 5; };
            for (int y = 0; y <= WIDE; ++y) for (int k = -WIDE; k <= WIDE; ++k) for (int i = -WIDE; i <= WIDE; ++i) {
                if (!within(i, y, k)) continue;
                const bool is_shell = !within(i - 1, y, k) || !within(i + 1, y, k) || !within(i, y, k - 1) || !within(i, y, k + 1) || !within(i, y + 1, k);
                if (is_shell) c.put(MIDDLE + i, 2 + y, MIDDLE + k, y == 0 ? B : i == 0 || k == 0 || y == WIDE ? P : uint16_t(GLASS));
                else if (y > 0) c.put(MIDDLE + i, 2 + y, MIDDLE + k, AIR);
            }
            for (const int z : { MIDDLE - WIDE, MIDDLE + WIDE }) c.fill(MIDDLE, 2, z, MIDDLE, 3, z, AIR);
            c.fill(MIDDLE, 4, MIDDLE, MIDDLE, 6, MIDDLE, L);
            for (int y = 4; y <= 5; ++y) { c.put(MIDDLE - 1, y, MIDDLE, END_ROD_WEST); c.put(MIDDLE + 1, y, MIDDLE, END_ROD_EAST); c.put(MIDDLE, y, MIDDLE - 1, END_ROD_NORTH); c.put(MIDDLE, y, MIDDLE + 1, END_ROD_SOUTH); }
            c.put(MIDDLE, 8, MIDDLE, END_ROD_UP);
            c.spots.push_back({ 8, 2, 4, uint8_t(Dweller::GUARD), 0 });
        });
        // A garden under the open sky, with a small chorus tree.
        crowns[2] = drawn(CROWN, 10, CROWN, [&](Canvas &c) {
            constexpr int last = CROWN - 1, MIDDLE = CROWN / 2;
            terrace(c);
            for (const int x : { 1, last - 1 }) for (const int z : { 1, last - 1 }) { c.fill(x, 2, z, x, 5, z, L); c.put(x, 6, z, END_ROD_UP); }
            c.fill(MIDDLE - 2, 2, MIDDLE - 3, MIDDLE + 2, 2, MIDDLE + 1, step(0));
            ring(c, MIDDLE - 2, 2, MIDDLE - 3, MIDDLE + 2, MIDDLE + 1);
            c.fill(MIDDLE - 1, 2, MIDDLE - 2, MIDDLE + 1, 2, MIDDLE, END_STONE);
            c.fill(MIDDLE, 3, MIDDLE - 1, MIDDLE, 7, MIDDLE - 1, CHORUS_PLANT);
            c.put(MIDDLE, 8, MIDDLE - 1, CHORUS_FLOWER);
            c.fill(MIDDLE + 1, 5, MIDDLE - 1, MIDDLE + 1, 6, MIDDLE - 1, CHORUS_PLANT);
            c.put(MIDDLE + 1, 7, MIDDLE - 1, CHORUS_FLOWER);
            c.put(MIDDLE, 6, MIDDLE, CHORUS_PLANT);
            c.put(MIDDLE, 7, MIDDLE, CHORUS_FLOWER);
            c.put(MIDDLE - 1, 7, MIDDLE - 1, CHORUS_PLANT);
            c.put(MIDDLE - 1, 8, MIDDLE - 1, CHORUS_PLANT);
            c.put(MIDDLE - 1, 9, MIDDLE - 1, CHORUS_FLOWER);
            c.spots.push_back({ 2, 2, 5, uint8_t(Dweller::GUARD), 0 });
        });
        keel = drawn(SHAFT, 6, SHAFT, [](Canvas &c) { taper(c, SHAFT, 5); });
        hall_keel = drawn(HALL, 9, HALL, [](Canvas &c) { taper(c, HALL, 8); });

        // ---- From tower to tower. All of them lead to the north.
        const auto way = [](Canvas &c, int z, int stand) {
            c.fill(1, stand - 1, z, 3, stand - 1, z, B);
            for (const int x : { 0, 4 }) { c.put(x, stand - 1, z, P); c.put(x, stand, z, W); }
            c.fill(1, stand - 2, z, 3, stand - 2, z, P);
            for (int y = stand; y < stand + 3; ++y) c.fill(1, y, z, 3, y, z, AIR);
        };
        const auto lamps = [](Canvas &c, int z, int stand) { for (const int x : { 0, 4 }) { c.put(x, stand, z, L); c.put(x, stand + 1, z, END_ROD_UP); } };
        bridge = drawn(5, DECK + 3, SPAN, [&](Canvas &c) {
            c.door = 2;
            for (int z = 0; z < SPAN; ++z) way(c, z, DECK);
            for (int z = 2; z < SPAN - 2; ++z) c.fill(1, 0, z, 3, 0, z, KEEP); // Its belly is an arch.
            c.fill(1, 0, 1, 3, 0, 1, step(2, true));
            c.fill(1, 0, SPAN - 2, 3, 0, SPAN - 2, step(3, true));
            lamps(c, 4, DECK);
        });
        for (const bool is_down : { false, true }) (is_down ? descent : climb) = drawn(5, DECK + CLIMB + 3, SPAN, [&](Canvas &c) {
            c.door = 2;
            int stand = is_down ? DECK + CLIMB : DECK;
            for (int z = SPAN - 1; z >= 0; --z) {
                const bool is_step = is_down ? z == 5 || z == 4 || z == 2 || z == 1 : z == 6 || z == 5 || z == 3 || z == 2;
                if (is_step && !is_down) ++stand;
                way(c, z, stand);
                if (is_step) c.fill(1, stand - 1, z, 3, stand - 1, z, step(is_down ? 3 : 2));
                if (is_step && is_down) --stand;
            }
            lamps(c, SPAN - 1, is_down ? DECK + CLIMB : DECK);
            lamps(c, 0, is_down ? DECK : DECK + CLIMB);
        });
        // Openings in the wall of a tower and of a hall's terrace.
        door = drawn(5, 4, 1, [](Canvas &c) {
            c.door = 2;
            c.fill(0, 0, 0, 4, 3, 0, L);
            c.fill(1, 0, 0, 3, 2, 0, AIR);
            c.put(1, 3, 0, P);
            c.put(3, 3, 0, P);
            c.put(2, 3, 0, P);
        });
        ship = drawn(33, 27, 13, [](Canvas &c) { draw_ship(c); });
    }

    // It lies across the end of a bridge, two steps away, with its bow to the east. A plank leads over.
    static void draw_ship(Canvas &c) {
        constexpr int MIDDLE = 5, STERN = 1, BOW = 31, GATE = 16;
        c.door = GATE;
        const auto half_at = [](int x) { return x < 4 ? 3 + (x + 1) / 3 : x <= 21 ? 5 : std::max(0, 5 - (x - 20) / 2); };
        for (int x = STERN; x <= BOW; ++x) {
            const int half = half_at(x), lift = x > 26 ? (x - 25) / 2 : 0; // The bow rises.
            for (int y = 0; y <= BOARD; ++y) {
                const int out = half - (y == 0 ? 4 : y == 1 ? 2 : y == 2 ? 1 : 0);
                if (out < 0) continue;
                for (int k = -out; k <= out; ++k) {
                    const bool is_hull = std::abs(k) == out || y <= 1 || x == STERN || half_at(x + 1) - (y == 0 ? 4 : y == 1 ? 2 : y == 2 ? 1 : 0) < std::abs(k);
                    if (y == BOARD) { if (std::abs(k) == out || x == STERN) c.put(x, y, MIDDLE + k, P); continue; }
                    if (y == BOARD - 1) { c.put(x, y, MIDDLE + k, is_hull ? P : B); continue; }
                    c.put(x, y, MIDDLE + k, !is_hull ? uint16_t(AIR) : y == 0 ? uint16_t(PURPUR_PILLAR_X) : y == 3 ? P : B);
                }
            }
            for (int y = BOARD + 1; y <= BOARD + lift; ++y) for (const int side : { -1, 1 }) c.put(x, y, MIDDLE + side * half, P);
            for (int y = BOARD; y < BOARD + 4; ++y) for (int k = 1 - half; k < half; ++k) if (c.get(x, y, MIDDLE + k) == KEEP) c.put(x, y, MIDDLE + k, AIR);
        }
        for (int k = -1; k <= 1; ++k) c.put(BOW, BOARD + 3, MIDDLE + k, k == 0 ? L : uint16_t(KEEP));
        c.put(BOW + 1, BOARD + 3, MIDDLE, END_ROD_EAST);
        // The cabin at the stern, and steps up to its roof.
        const int roof = BOARD + 4;
        for (int x = STERN; x <= 9; ++x) for (int k = -half_at(x); k <= half_at(x); ++k) {
            const bool is_wall = std::abs(k) == half_at(x) || x == STERN || x == 9;
            for (int y = BOARD; y < roof; ++y) c.put(x, y, MIDDLE + k, !is_wall ? uint16_t(AIR) : x == 9 && (std::abs(k) == 5 || std::abs(k) == 1) ? L : B);
            c.put(x, roof, MIDDLE + k, is_wall ? P : B);
            c.put(x, roof + 1, MIDDLE + k, std::abs(k) == half_at(x) || x == STERN ? W : uint16_t(AIR));
        }
        c.fill(9, BOARD, MIDDLE, 9, BOARD + 1, MIDDLE, AIR);
        for (const int k : { -2, 0, 2 }) c.fill(STERN, BOARD + 1, MIDDLE + k, STERN, BOARD + 2, MIDDLE + k, GLASS_PANE);
        for (const int x : { 4, 5, 7 }) for (const int k : { -5, 5 }) c.put(x, BOARD + 1, MIDDLE + k, GLASS_PANE);
        c.put(2, BOARD, MIDDLE - 1, END_CITY_LOOT_EAST);
        c.put(2, BOARD, MIDDLE + 1, END_CITY_LOOT_EAST);
        c.put(5, roof - 1, MIDDLE, END_ROD_DOWN);
        for (int n = 0; n < 4; ++n) {
            c.put(13 - n, BOARD + n, MIDDLE - 4, step(0));
            if (n > 0) c.fill(13 - n, BOARD, MIDDLE - 4, 13 - n, BOARD + n - 1, MIDDLE - 4, P);
        }
        c.put(9, roof, MIDDLE - 4, step(0));
        c.fill(9, roof + 1, MIDDLE - 3, 9, roof + 1, MIDDLE + 4, W);
        c.corners(STERN + 1, roof + 2, MIDDLE - 3, STERN + 1, roof + 2, MIDDLE + 3, AIR);
        for (const int k : { -3, 3 }) { c.put(STERN, roof + 1, MIDDLE + k, L); c.put(STERN, roof + 2, MIDDLE + k, END_ROD_UP); }
        // Two masts, and sails that the wind fills.
        const auto mast = [&](int x, int top, int half, int low) {
            c.fill(x, 1, MIDDLE, x, top, MIDDLE, L);
            c.put(x, top + 1, MIDDLE, END_ROD_UP);
            for (int k = -half; k <= half; ++k) {
                c.put(x, top - 1, MIDDLE + k, uint16_t(PURPUR_PILLAR_Z));
                const int belly = std::abs(k) < half - 1 ? 2 : 1;
                for (int y = low; y < top - 1; ++y) c.put(x + (y == low || y == top - 2 ? 1 : belly), y, MIDDLE + k, (y - low) % 4 == 1 ? uint16_t(MAGENTA_WOOL) : uint16_t(WHITE_WOOL));
            }
            c.put(x, top - 1, MIDDLE, L);
        };
        mast(17, 24, 5, 13);
        mast(25, 19, 3, 11);
        // A hatch to the hold.
        c.fill(12, BOARD - 1, MIDDLE - 1, 14, BOARD - 1, MIDDLE + 1, AIR);
        c.fill(12, 2, MIDDLE + 1, 12, BOARD - 1, MIDDLE + 1, KEEP);
        for (int y = 2; y < BOARD; ++y) c.put(11, y, MIDDLE, y < BOARD - 1 ? B : B), c.put(12, y, MIDDLE, LADDER_WEST);
        c.put(20, BOARD - 2, MIDDLE, END_ROD_DOWN);
        // The gate and the plank.
        c.fill(GATE - 1, BOARD, MIDDLE + 5, GATE + 1, BOARD, MIDDLE + 5, AIR);
        c.fill(GATE - 1, BOARD - 1, MIDDLE + 6, GATE + 1, BOARD - 1, MIDDLE + 7, uint16_t(PURPUR_SLAB + 1));
        for (const int side : { -2, 2 }) { c.put(GATE + side, BOARD, MIDDLE + 5, L); c.put(GATE + side, BOARD + 1, MIDDLE + 5, END_ROD_UP); }
        c.spots.push_back({ 6, BOARD, MIDDLE + 2, uint8_t(Dweller::GUARD), 1 });
        c.spots.push_back({ 5, roof + 1, MIDDLE, uint8_t(Dweller::GUARD), 1 });
        c.spots.push_back({ 22, BOARD, MIDDLE - 2, uint8_t(Dweller::GUARD), 1 });
    }

    static const CityRooms &all() {
        static const CityRooms rooms;
        return rooms;
    }
};

// Grows from the hall on the ground: every tower has doors high up, from which bridges lead on.
class City : Maze {
public:
    City(Chance &luck, Structure &plan) : Maze(luck, plan, 100) { out.on_surface = false; }
    static constexpr int HIGHEST = END_TOP - CityRooms::CROWN_HIGH; // The floor of a top storey lies lower than this.
    static constexpr int PORCH = 3;

    // "x" and "z" are the middle of the hall, and "floor" is the height of its lowest layer, where one
    // stands in front of the porch. "turns" says to which side that is.
    bool build(int x, int z, int floor, int turns) {
        constexpr int HALF = CityRooms::HALL / 2;
        home_x = x;
        home_z = z;
        const int front = turned_side(3, turns), storeys = std::min(chance.from(5, 7), (HIGHEST - floor) / CityRooms::STOREY);
        if (storeys < 4) return false;
        const Tower tower{ x - HALF, floor, z - HALF, turns, storeys, true, false };
        const std::vector<Piece> first = compose(tower);
        can_show(first);
        raise(tower, first, 0);
        add_porch(x + DX[front] * (HALF + 1), floor, z + DZ[front] * (HALF + 1), front);
        out.place = { x + DX[front] * (HALF + PORCH + 1), floor, z + DZ[front] * (HALF + PORCH + 1), true };
        // Bridges go out one after the other, and the first ones first.
        const int towers = chance.from(4, 7);
        bool has_ship = chance.roll(2) != 0;
        for (size_t n = 0; n < ways.size() && count < towers; ++n) lead_on(ways[n], count > 0 && !has_treasure ? TREASURY : TOWER);
        used = ways.size();
        for (size_t n = 0; n < used && !has_treasure; ++n) if (!is_used(ways[n])) lead_on(ways[n], TREASURY);
        if (!has_treasure) return false;
        for (size_t n = used; n-- > 0 && has_ship;) if (!is_used(ways[n]) && lead_on(ways[n], SHIP)) has_ship = false;
        for (const Piece &p : doors) out.add(p);
        move_in();
        return true;
    }

private:
    enum Goal { TOWER, TREASURY, SHIP };
    // "x" and "z" are the corner of its lowest storey, which is a hall if "is_wide".
    struct Tower { int x, y, z, turns, storeys; bool is_wide, floats, is_rich = false; };
    int count = 0;
    size_t used = 0;
    bool has_treasure = false;
    std::vector<std::array<int, 3>> gone; // From where a bridge leads already.
    // Roughly how many faces there are to see of it in each region of 32 blocks. If there were too many, nobody could
    // build there any more (see MAX_FACES in block_mesh.h), and so towers do not crowd together.
    static constexpr int REGION_BITS = 5, MOST_FACES = 9000;
    std::map<std::array<int, 3>, int> faces;

    const CityRooms &rooms = CityRooms::all();
    static Room room_of(const Piece &p) { return { p.rect(), p.y, p.y + p.plan->high - 1 }; }
    bool is_used(const Way &w) const { return std::find(gone.begin(), gone.end(), std::array<int, 3>{ w.x, w.y, w.z }) != gone.end(); }

    // All that a tower takes up, with so much air around it.
    static std::vector<Room> rooms_of(const Tower &t, int air) {
        constexpr int S = CityRooms::STOREY, JUT = (CityRooms::CROWN - CityRooms::SHAFT) / 2;
        const int in = t.is_wide ? (CityRooms::HALL - CityRooms::SHAFT) / 2 : 0, wide = t.is_wide ? CityRooms::HALL : CityRooms::SHAFT, top = t.y + t.storeys * S;
        std::vector<Room> all{ { { t.x, t.z, wide, wide }, t.y - (t.floats ? wide / 2 + 2 : 0), t.y + (t.is_wide ? 2 * S + 2 : S) } };
        all.push_back({ { t.x + in, t.z + in, CityRooms::SHAFT, CityRooms::SHAFT }, t.y + (t.is_wide ? 2 * S : 0), top });
        all.push_back({ { t.x + in - JUT, t.z + in - JUT, CityRooms::CROWN, CityRooms::CROWN }, top - 1, top + CityRooms::CROWN_HIGH - 2 });
        for (Room &r : all) r = { { r.rect.x - air, r.rect.z - air, r.rect.wide + 2 * air, r.rect.deep + 2 * air }, r.low - air, r.high + air };
        return all;
    }
    // What a tower consists of, from what carries it up to its crown.
    std::vector<Piece> compose(const Tower &t) {
        constexpr int S = CityRooms::STOREY, JUT = (CityRooms::CROWN - CityRooms::SHAFT) / 2;
        const int in = t.is_wide ? (CityRooms::HALL - CityRooms::SHAFT) / 2 : 0, x = t.x + in, z = t.z + in;
        std::vector<Piece> all;
        if (t.floats) all.push_back({ t.is_wide ? rooms.hall_keel : rooms.keel, t.x, t.y - (t.is_wide ? rooms.hall_keel : rooms.keel)->high, t.z, 0, Wear::NONE, AIR });
        if (t.is_wide) all.push_back({ rooms.hall, t.x, t.y, t.z, t.turns, Wear::NONE, t.floats ? uint16_t(AIR) : uint16_t(END_STONE_BRICKS) });
        for (int n = t.is_wide ? 2 : 0; n < t.storeys; ++n) all.push_back({ n == 0 ? rooms.entry : t.is_rich && n == t.storeys - 1 ? rooms.vault : rooms.storeys[chance.roll(3)], x, t.y + n * S, z, (t.turns + n) & 3, Wear::NONE, AIR });
        const int luck = chance.roll(4);
        all.push_back({ rooms.crowns[luck < 2 ? 0 : luck - 1], x - JUT, t.y + t.storeys * S - 1, z - JUT, (t.turns + t.storeys) & 3, Wear::NONE, AIR });
        return all;
    }
    static int faces_of(uint16_t block) {
        const Shape shape = shape_of(block);
        return block == AIR ? 0 : shape == Shape::STAIRS ? 8 : shape == Shape::ROD ? 12 : shape == Shape::PANE ? 3 : 6;
    }
    // Counts these pieces in, if every region can take them.
    bool can_show(const std::vector<Piece> &more) {
        auto sum = faces;
        for (const Piece &p : more) {
            const int wide = p.wide(), deep = p.deep(), high = p.plan->high;
            const auto get = [&](int x, int y, int z) { const uint16_t b = p.plan->seen(x, y, z, p.turns); return b == KEEP ? uint16_t(AIR) : b; };
            for (int z = 0; z < deep; ++z) for (int x = 0; x < wide; ++x) {
                int *here = nullptr;
                for (int y = 0; y < high; ++y) {
                    if (here == nullptr || ((p.y + y) & ((1 << REGION_BITS) - 1)) == 0) here = &sum[{ (p.x + x) >> REGION_BITS, (p.y + y) >> REGION_BITS, (p.z + z) >> REGION_BITS }];
                    const uint16_t block = get(x, y, z);
                    if (!is_cube(block)) { *here += faces_of(block); continue; }
                    *here += (x == 0 || !is_cube(get(x - 1, y, z))) + (x == wide - 1 || !is_cube(get(x + 1, y, z))) + (z == 0 || !is_cube(get(x, y, z - 1))) + (z == deep - 1 || !is_cube(get(x, y, z + 1)))
                            + (y > 0 && !is_cube(get(x, y - 1, z))) + (y < high - 1 && !is_cube(get(x, y + 1, z)));
                }
            }
        }
        if (std::any_of(sum.begin(), sum.end(), [](const auto &region) { return region.second > MOST_FACES; })) return false;
        faces = std::move(sum);
        return true;
    }
    void raise(const Tower &t, const std::vector<Piece> &pieces, int depth) {
        constexpr int S = CityRooms::STOREY;
        const int in = t.is_wide ? (CityRooms::HALL - CityRooms::SHAFT) / 2 : 0, x = t.x + in, z = t.z + in, first = t.is_wide ? 2 : 0;
        for (const Room &r : rooms_of(t, 0)) taken.push_back(r);
        for (const Piece &p : pieces) out.add(p);
        ++count;
        // Neither side with stairs has a door. The lowest ones above a hall lead out on its roof.
        for (int n = first; n < t.storeys; ++n) for (const int local : { 2, 1 }) {
            const int side = turned_side(local, t.turns + n), reach = CityRooms::SHAFT / 2 + 1;
            const Way w{ x + CityRooms::SHAFT / 2 + DX[side] * reach, t.y + n * S + 1, z + CityRooms::SHAFT / 2 + DZ[side] * reach, side, depth + 1 };
            if (t.is_wide && n == first) cut_door(w);
            else if (depth < 4 && n > 0 && chance.roll(100) < 70) ways.push_back(w);
        }
        if (first == 0) cut_door({ x + CityRooms::SHAFT / 2 + DX[turned_side(3, t.turns)] * (CityRooms::SHAFT / 2 + 1), t.y + 1, z + CityRooms::SHAFT / 2 + DZ[turned_side(3, t.turns)] * (CityRooms::SHAFT / 2 + 1), turned_side(3, t.turns), 0 });
    }
    // Opens the wall behind the first cell of a way.
    void cut_door(const Way &w) { doors.push_back(placed(rooms.door, 2, 0, 0, { w.x - DX[w.side], w.y, w.z - DZ[w.side], w.side, 0 }, Wear::NONE, AIR)); }
    void add_porch(int x, int y, int z, int side) { out.add(placed(rooms.porch, 3, 0, 0, { x, y, z, turned_side(side, 2), 0 }, Wear::NONE, END_STONE_BRICKS)); }

    // Lays a bridge from a door to something new, if there is space for both.
    bool lead_on(const Way from, Goal goal) {
        for (int attempt = 0; attempt < 6; ++attempt) {
            const int spans = chance.from(1, 3), slope = chance.roll(2) == 0 ? chance.roll(spans) : -1;
            const bool falls = chance.roll(2) == 0;
            std::vector<Piece> path;
            Way w = from;
            bool fits = true;
            for (int n = 0; n < spans && fits; ++n) {
                const bool climbs = n == slope && !falls, sinks = n == slope && falls;
                const Drawing &d = climbs ? rooms.climb : sinks ? rooms.descent : rooms.bridge;
                path.push_back(placed(d, 2, CityRooms::DECK + (sinks ? CityRooms::CLIMB : 0), CityRooms::SPAN - 1, w, Wear::NONE, AIR));
                fits = !is_taken(room_of(path.back()));
                w.x += DX[w.side] * CityRooms::SPAN;
                w.z += DZ[w.side] * CityRooms::SPAN;
                w.y += climbs ? CityRooms::CLIMB : sinks ? -CityRooms::CLIMB : 0;
            }
            if (!fits || std::max(std::abs(w.x - home_x), std::abs(w.z - home_z)) > farthest - 20) continue;
            if (goal == SHIP) {
                const Piece ship = placed(rooms.ship, rooms.ship->door, CityRooms::BOARD, rooms.ship->deep - 1, w, Wear::NONE, AIR);
                if (is_taken(room_of(ship)) || ship.y + ship.plan->high > END_TOP) continue;
                std::vector<Piece> all = path;
                all.push_back(ship);
                if (!can_show(all)) continue;
                taken.push_back(room_of(ship));
                out.add(ship);
            } else {
                const int turns = turns_for(w.side), most = (HIGHEST - (w.y - 1)) / CityRooms::STOREY;
                Tower t{ 0, w.y - 1, 0, turns, 0, goal == TREASURY, true, goal == TREASURY };
                const Piece base = placed(t.is_wide ? rooms.hall : rooms.entry, t.is_wide ? CityRooms::HALL / 2 : CityRooms::SHAFT / 2, 1, (t.is_wide ? CityRooms::HALL : CityRooms::SHAFT) - 1, w, Wear::NONE, AIR);
                t.x = base.x;
                t.z = base.z;
                t.storeys = std::min(t.is_wide ? chance.from(3, 4) : chance.from(2, 4), most);
                if (t.storeys < (t.is_wide ? 3 : 2)) continue;
                const std::vector<Room> parts = rooms_of(t, 2);
                if (std::any_of(parts.begin(), parts.end(), [&](const Room &r) { return is_taken(r); })) continue;
                const std::vector<Piece> tower = compose(t);
                std::vector<Piece> all = path;
                all.insert(all.end(), tower.begin(), tower.end());
                if (!can_show(all)) continue;
                raise(t, tower, w.depth);
                has_treasure = has_treasure || t.is_rich;
            }
            for (const Piece &p : path) { taken.push_back(room_of(p)); out.add(p); }
            cut_door(from);
            gone.push_back({ from.x, from.y, from.z });
            return true;
        }
        return false;
    }
    // The guards. Where the treasure is, and on the ship, all of them are there.
    void move_in() {
        for (const Piece &p : out.pieces) for (const Spot &spot : p.plan->spots) {
            if (spot.look == 0 && chance.roll(100) >= 45) continue;
            int x = spot.x, z = spot.z;
            p.plan->turn(x, z, p.turns);
            out.residents.push_back({ Dweller(spot.who), 0, p.x + x, p.y + spot.y, p.z + z });
        }
    }
};

// Where they are, and what one of them looks like. Not for use by two threads at once.
class Cities {
public:
    static constexpr int SPACING = 20, GAP = 11, REACH = 144;
    static constexpr uint32_t SALT = 0x60du;
    using Found = std::vector<std::shared_ptr<const Structure>>;

    explicit Cities(uint32_t world_seed) : seed(world_seed) {}
    const uint32_t seed;
    // Whether nobody has seen anything of the land in a rectangle before there were any cities. One that
    // would be cut off at a border is not built.
    std::function<bool(const Rect &)> is_new;

    // The one of a field, or null.
    std::shared_ptr<const Structure> in_field(int field_x, int field_z) {
        const uint64_t key = uint64_t(uint32_t(field_x)) << 32 | uint32_t(field_z);
        if (const auto known = plans.find(key); known != plans.end()) return known->second;
        int x, z;
        corner_of(field_x, field_z, x, z);
        std::shared_ptr<Structure> plan = std::make_shared<Structure>();
        plan->kind = END_CITY;
        if (std::max(std::abs(x), std::abs(z)) > WORLD_RADIUS - REACH - Square::SIZE || !settle(x, z, { hash_cell(seed ^ SALT ^ 0x9000u, field_x, field_z) }, *plan)) plan = nullptr;
        if (plan && is_new && !is_new({ plan->from[0], plan->from[2], plan->to[0] - plan->from[0], plan->to[2] - plan->from[2] })) plan = nullptr;
        if (plans.size() > 64) plans.clear();
        plans.emplace(key, plan);
        return plan;
    }
    Found around(int x, int z, int wide, int deep) {
        constexpr int field = SPACING * Square::SIZE;
        Found found;
        for (int fz = floor_div(z - REACH - field, field); fz * field < z + deep + REACH; ++fz) for (int fx = floor_div(x - REACH - field, field); fx * field < x + wide + REACH; ++fx) {
            int at_x, at_z;
            corner_of(fx, fz, at_x, at_z);
            if (!Rect{ at_x - REACH, at_z - REACH, 2 * REACH + Square::SIZE, 2 * REACH + Square::SIZE }.touches({ x, z, wide, deep })) continue;
            if (auto plan = in_field(fx, fz); plan && plan->touches(x, z, wide, deep)) found.push_back(std::move(plan));
        }
        return found;
    }

private:
    // The square of a field in which one may begin. Two dice for each direction bring it nearer to the middle.
    void corner_of(int field_x, int field_z, int &x, int &z) const {
        constexpr int SIDES = SPACING - GAP;
        Chance chance{ hash_cell(seed ^ SALT, field_x, field_z) };
        const int along = (chance.roll(SIDES) + chance.roll(SIDES)) / 2, across = (chance.roll(SIDES) + chance.roll(SIDES)) / 2;
        x = (field_x * SPACING + along) * Square::SIZE;
        z = (field_z * SPACING + across) * Square::SIZE;
    }
    // Looks for level ground in the square and around it. There is much less land here than in Java Edition.
    bool settle(int x, int z, Chance chance, Structure &plan) const {
        constexpr int HALF = CityRooms::HALL / 2, AROUND = City::PORCH + 2, MOST_SLOPE = 5, STEP = 16, STEPS = 2;
        const int turns = chance.roll(4), front = turned_side(3, turns);
        int best = MOST_SLOPE + 1, best_x = 0, best_z = 0, floor = 0;
        for (int ring = 0; ring <= STEPS && best > MOST_SLOPE; ++ring) for (int n = -ring; n <= ring; ++n) for (int m = -ring; m <= ring; ++m) if (std::max(std::abs(n), std::abs(m)) == ring) {
            const int mx = x + 8 + m * STEP, mz = z + 8 + n * STEP;
            const int front_x = mx + (front == 1 ? 1 : front == 0 ? -1 : 0) * (HALF + City::PORCH + 1), front_z = mz + (front == 3 ? 1 : front == 2 ? -1 : 0) * (HALF + City::PORCH + 1);
            int before = 0;
            const Biome b = end_biome(seed, mx, mz);
            if (b != END_HIGHLANDS && b != END_MIDLANDS) continue;
            int low = END_TOP, high = 0;
            for (int sz = floor_div(mz - HALF - AROUND, Square::SIZE); sz * Square::SIZE <= mz + HALF + AROUND && low > 0; ++sz) for (int sx = floor_div(mx - HALF - AROUND, Square::SIZE); sx * Square::SIZE <= mx + HALF + AROUND && low > 0; ++sx) {
                const EndLand land(seed, sx * Square::SIZE, sz * Square::SIZE);
                for (int k = 0; k < Square::SIZE; ++k) for (int i = 0; i < Square::SIZE; ++i) {
                    if (std::max(std::abs(sx * Square::SIZE + i - mx), std::abs(sz * Square::SIZE + k - mz)) > HALF + AROUND) continue;
                    if (sx * Square::SIZE + i == front_x && sz * Square::SIZE + k == front_z) before = land.columns[k][i].top;
                    low = std::min(low, land.columns[k][i].top);
                    high = std::max(high, land.columns[k][i].top);
                }
            }
            if (low == 0 || high - low >= best) continue;
            best = high - low;
            best_x = mx;
            best_z = mz;
            floor = before;
        }
        return best <= MOST_SLOPE && City(chance, plan).build(best_x, best_z, floor, turns);
    }
    std::unordered_map<uint64_t, std::shared_ptr<const Structure>> plans;
};

// ---- Into the End -----------------------------------------------------------

// Nothing grows where one is built, or so near that it would reach into it.
inline bool is_in_the_way(const Cities::Found &cities, int x, int y, int z) {
    for (const auto &plan : cities) for (const Piece &p : plan->pieces) if (p.rect().contains(x, z, ChorusTree::REACH) && y < p.y + p.plan->high && y + ChorusTree::TALL > p.y) return true;
    return false;
}
inline void build_cities(const Cities::Found &cities, uint32_t seed, const BlockBox &box) {
    for (const auto &plan : cities) for (const Piece &p : plan->pieces) {
        const int x0 = std::max(box.x, p.x), x1 = std::min(box.x + box.size_x, p.x + p.wide()), z0 = std::max(box.z, p.z), z1 = std::min(box.z + box.size_z, p.z + p.deep());
        if (x0 >= x1 || z0 >= z1 || p.y >= box.y + box.size_y) continue;
        // Walls go down to the ground.
        if (p.foundation != AIR && box.y < p.y) for (int sz = floor_div(z0, Square::SIZE) * Square::SIZE; sz < z1; sz += Square::SIZE) for (int sx = floor_div(x0, Square::SIZE) * Square::SIZE; sx < x1; sx += Square::SIZE) {
            const EndLand land(seed, sx, sz);
            for (int z = std::max(z0, sz); z < std::min(z1, sz + Square::SIZE); ++z) for (int x = std::max(x0, sx); x < std::min(x1, sx + Square::SIZE); ++x) {
                if (const uint16_t lowest = p.block(x, p.y, z); lowest == KEEP || !is_solid(lowest)) continue;
                for (int y = std::max(box.y, land.columns[z - sz][x - sx].top); y < std::min(p.y, box.y + box.size_y); ++y) box.at(x, y, z) = p.foundation;
            }
        }
        for (int z = z0; z < z1; ++z) for (int x = x0; x < x1; ++x) for (int y = std::max(box.y, p.y); y < std::min(box.y + box.size_y, p.y + p.plan->high); ++y)
            if (const uint16_t block = p.block(x, y, z); block != KEEP) box.at(x, y, z) = block;
    }
}
} // namespace cairn
