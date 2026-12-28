#pragma once
#include "ruins.h"

namespace cairn {
// Abandoned mines: a room dug into the ground and a net of galleries around it, on several levels.
// How often there is one, how far it reaches, how its galleries are propped up and what lies in
// them is as in Java Edition 1.19, except that there are no rails yet, and chests stand on the
// floor where carts would. In badlands the props are of dark oak.
class Mine {
public:
    static constexpr int FARTHEST = 80, DEEPEST = 8; // How far from the first room, in blocks, and how many pieces in a row.

    Mine(SquareCache &land, Chance &luck, Structure &plan) : squares(land), chance(luck), out(plan) {}

    bool dig(int x, int z) {
        const Biome b = biome_of_land(squares, x + 8, z + 8);
        const bool is_mesa = b == BADLANDS || b == WOODED_BADLANDS || b == ERODED_BADLANDS;
        planks = is_mesa ? DARK_OAK_PLANKS : OAK_PLANKS;
        fence = is_mesa ? DARK_OAK_FENCE : OAK_FENCE;
        // Below the sea, or in badlands anywhere up to the ground.
        const int top = std::min(is_mesa ? top_of(squares, x + 8, z + 8) - 6 : SEA - 13, top_of(squares, x + 8, z + 8) - 12);
        if (top < WORLD_BOTTOM + 24) return false;
        const int y = chance.from(WORLD_BOTTOM + 12, top);
        // The first room is a wide hollow with a floor of soil.
        const int wide = chance.from(7, 12), high = chance.from(4, 9), deep = chance.from(7, 12);
        const Rect r{ x + 2, z + 2, wide, deep };
        if (!is_dry(r, y, high) || !is_fresh(squares, r)) return false;
        home_x = r.x + wide / 2;
        home_z = r.z + deep / 2;
        out.on_surface = false;
        out.add({ drawn(wide, high + 1, deep, [&](Canvas &c) {
            for (int k = 0; k < deep; ++k) for (int i = 0; i < wide; ++i) for (int j = 0; j <= high; ++j) {
                // Its ceiling is a vault.
                const int a = 2 * i - wide + 1, b2 = 2 * k - deep + 1, up = std::max(0, 2 * (j - high / 2));
                if (j == 0) { if (!is_open(squares, r.x + i, y - 1, r.z + k)) c.put(i, j, k, SOIL); }
                else if (a * a * deep * deep + b2 * b2 * wide * wide + up * up * wide * wide * deep * deep / (high * high) <= wide * wide * deep * deep * 5 / 4) c.put(i, j, k, AIR);
            }
        }), r.x, y - 1, r.z });
        taken.push_back({ r, y, y + high });
        out.place = { home_x, y, home_z, true };
        for (int side = 0; side < 4; ++side) for (int n = chance.from(1, 2); n > 0; --n) {
            const int along = side < 2 ? r.z + chance.roll(deep - 2) + 1 : r.x + chance.roll(wide - 2) + 1, level = y + (high > 5 ? chance.roll(high - 4) : 0);
            const int gx = side == 0 ? r.x - 1 : side == 1 ? r.x + wide : along, gz = side == 2 ? r.z - 1 : side == 3 ? r.z + deep : along;
            ways.push_back({ gx, level, gz, side, 1 });
        }
        for (size_t n = 0; n < ways.size() && out.pieces.size() < 160; ++n) go_on(ways[n]);
        return out.pieces.size() > 6;
    }

private:
    struct Way { int x, y, z, side, depth; }; // The middle of its first cells, and where it leads.
    struct Room { Rect rect; int low, high; };
    static constexpr int DX[4] = { -1, 1, 0, 0 }, DZ[4] = { 0, 0, -1, 1 };

    SquareCache &squares;
    Chance &chance;
    Structure &out;
    Block planks = OAK_PLANKS, fence = OAK_FENCE;
    int home_x = 0, home_z = 0;
    std::vector<Way> ways;
    std::vector<Room> taken;

    // Whether there is neither water nor lava in or beside a part of the ground, and enough above it.
    bool is_dry(const Rect &r, int y, int high) {
        if (y < WORLD_BOTTOM + 8) return false;
        for (int z = r.z - 1; z <= r.z + r.deep; ++z) for (int x = r.x - 1; x <= r.x + r.wide; ++x) {
            const Square &s = squares.around(x, z);
            const int i = x - s.x, k = z - s.z, at = k * Square::SIZE + i, top = s.top_at(i, k);
            if (y + high >= top - (top < SEA ? 3 : -1000)) return false; // Under water the bed has to hold. Elsewhere it may come out of a slope.
            if (y > top + 1) return false;
            for (int n = 0; n < HOLLOWS; ++n) if (const Span &h = s.hollows[n][at]; h.is_open() && h.floor <= LAVA_LEVEL && y - 1 <= LAVA_LEVEL && y + high >= h.floor) return false;
            const Span &hall = s.hollows[HALL][at];
            if (hall.is_open() && s.pond[at] != 0 && y - 1 < hall.floor + 1 && y + high > hall.floor - POND_DEPTH - 2) return false;
        }
        return true;
    }
    bool has_room(const Rect &r, int low, int high) {
        if (std::abs(r.x + r.wide / 2 - home_x) > FARTHEST || std::abs(r.z + r.deep / 2 - home_z) > FARTHEST) return false;
        for (const Room &t : taken) if (t.rect.touches(r) && low <= t.high && t.low <= high) return false;
        return is_dry(r, low, high - low + 1) && is_fresh(squares, r);
    }
    void go_on(const Way w) { // A copy, because it adds to the list that it comes from.
        if (w.depth > DEEPEST) return;
        const int what = chance.roll(100);
        if (what >= 80) cross(w);
        else if (what >= 70) climb(w);
        else gallery(w);
    }
    // Three wide and three high, propped up every five blocks.
    void gallery(const Way &w) {
        for (int parts = chance.from(2, 4); parts > 0; --parts) {
            const int length = 5 * parts, dx = DX[w.side], dz = DZ[w.side];
            const int end_x = w.x + dx * (length - 1), end_z = w.z + dz * (length - 1);
            const Rect r{ std::min(w.x, end_x) - (dx == 0), std::min(w.z, end_z) - (dz == 0), dx == 0 ? 3 : length, dz == 0 ? 3 : length };
            if (!has_room(r, w.y, w.y + 2)) continue;
            const bool webs = chance.one_in(34); // Spiders have made a home of it.
            bool has_cage = !webs;
            out.add({ drawn(r.wide, 4, r.deep, [&](Canvas &c) {
                const auto at = [&](int along, int across, int &i, int &k) { i = dx == 0 ? 1 + across : dx > 0 ? along : length - 1 - along; k = dz == 0 ? 1 + across : dz > 0 ? along : length - 1 - along; };
                const auto put = [&](int along, int across, int up, uint16_t block) { int i, k; at(along, across, i, k); c.put(i, up + 1, k, block); };
                const auto opens = [&](int along, int across, int up) { int i, k; at(along, across, i, k); return is_open(squares, r.x + i, w.y + up, r.z + k); };
                for (int a = 0; a < length; ++a) for (int b = -1; b <= 1; ++b) {
                    for (int up = 0; up < 3; ++up) if (up < 2 || chance.roll(100) < 80) put(a, b, up, AIR);
                    if (opens(a, b, -1)) put(a, b, -1, planks); // Planks lead across caves.
                    if (webs && chance.roll(100) < 60) put(a, b, chance.roll(3), COBWEB);
                }
                for (int n = 0; n < parts; ++n) {
                    const int a = 2 + 5 * n;
                    if (!opens(a, -1, 3) && !opens(a, 1, 3)) { // It takes a ceiling to prop up.
                        const bool is_whole = !chance.one_in(4);
                        for (const int b : { -1, 1 }) for (int up = 0; up < 2; ++up) if (up == 0 || is_whole || chance.one_in(2)) put(a, b, up, fence);
                        for (int b = -1; b <= 1; ++b) if (is_whole || b != 0) put(a, b, 2, planks);
                        if (is_whole) for (const int before : { -1, 1 }) if (chance.roll(100) < 5) put(a + before, 0, 2, torch_on(before > 0 ? w.side ^ 1 : w.side));
                    }
                    for (const int beside : { -2, -1, 1, 2 }) for (const int b : { -1, 1 }) if (chance.roll(100) < (std::abs(beside) == 1 ? 10 : 5) && a + beside >= 0 && a + beside < length) put(a + beside, b, 2, COBWEB);
                    for (const int b : { 1, -1 }) if (chance.roll(100) == 0) put(a + b, b, 0, uint16_t(MINESHAFT_LOOT_WEST + facing(w.side, b)));
                    if (!has_cage) { put(a - 1 + chance.roll(3), 0, 0, SPIDER_CAGE); has_cage = true; }
                }
            }), r.x, w.y - 1, r.z });
            taken.push_back({ r, w.y, w.y + 2 });
            // It goes on ahead, or turns off, and now and then there are branches along it.
            const int next = chance.roll(4), level = w.y + chance.roll(3) - 1;
            if (next < 2) ways.push_back({ end_x + dx, level, end_z + dz, w.side, w.depth + 1 });
            const int left = w.side < 2 ? 2 : 0;
            if (next >= 2 || chance.one_in(3)) ways.push_back(beside(end_x - dx, level, end_z - dz, next == 2 ? left : left + 1, w.depth + 1));
            if (w.depth < DEEPEST) for (int a = 3; a + 3 <= length; a += 5) {
                const int turn = chance.roll(5);
                if (turn < 2) ways.push_back(beside(w.x + dx * a, w.y, w.z + dz * a, left + turn, w.depth + 1));
            }
            return;
        }
    }
    // Where a gallery leaves another one, whose walls are two blocks from its middle.
    static Way beside(int x, int y, int z, int side, int depth) { return { x + 2 * DX[side], y, z + 2 * DZ[side], side, depth }; }
    static uint16_t torch_on(int side) { return uint16_t(TORCH_WEST + side); }
    // The side of the gallery's middle, seen from a chest at one of its walls.
    static int facing(int side, int across) { return side < 2 ? (across > 0 ? 2 : 3) : (across > 0 ? 0 : 1); }

    // Where galleries meet: five blocks square with a pillar in each corner, sometimes on two floors.
    void cross(const Way &w) {
        const int dx = DX[w.side], dz = DZ[w.side], mx = w.x + 2 * dx, mz = w.z + 2 * dz;
        const bool is_high = chance.one_in(4);
        const int high = is_high ? 7 : 3;
        const Rect r{ mx - 2, mz - 2, 5, 5 };
        if (!has_room(r, w.y, w.y + high - 1)) return;
        out.add({ drawn(5, high + 1, 5, [&](Canvas &c) {
            c.fill(1, 1, 0, 3, 3, 4, AIR);
            c.fill(0, 1, 1, 4, 3, 3, AIR);
            if (is_high) {
                c.fill(1, 4, 1, 3, 4, 3, AIR);
                c.fill(1, 5, 0, 3, 7, 4, AIR);
                c.fill(0, 5, 1, 4, 7, 3, AIR);
            }
            c.corners(1, 1, 1, 3, high, 3, planks);
            for (int k = 0; k < 5; ++k) for (int i = 0; i < 5; ++i) if (c.get(i, 1, k) == AIR && is_open(squares, r.x + i, w.y - 1, r.z + k)) c.put(i, 0, k, planks);
        }), r.x, w.y - 1, r.z });
        taken.push_back({ r, w.y, w.y + high - 1 });
        for (int side = 0; side < 4; ++side) if (side != (w.side ^ 1)) {
            ways.push_back({ mx + 3 * DX[side], w.y, mz + 3 * DZ[side], side, w.depth + 1 });
            if (is_high && chance.one_in(2)) ways.push_back({ mx + 3 * DX[side], w.y + 4, mz + 3 * DZ[side], side, w.depth + 1 });
        }
    }
    // Steps down to the next level.
    void climb(const Way &w) {
        const int dx = DX[w.side], dz = DZ[w.side], length = 9, drop = 5;
        const int end_x = w.x + dx * (length - 1), end_z = w.z + dz * (length - 1);
        const Rect r{ std::min(w.x, end_x) - (dx == 0), std::min(w.z, end_z) - (dz == 0), dx == 0 ? 3 : length, dz == 0 ? 3 : length };
        if (!has_room(r, w.y - drop, w.y + 2)) return;
        out.add({ drawn(r.wide, drop + 3, r.deep, [&](Canvas &c) {
            for (int a = 0; a < length; ++a) for (int b = -1; b <= 1; ++b) {
                const int i = dx == 0 ? 1 + b : dx > 0 ? a : length - 1 - a, k = dz == 0 ? 1 + b : dz > 0 ? a : length - 1 - a, down = std::clamp(a - 1, 0, drop);
                c.fill(i, drop - down, k, i, drop - down + 2 + (a > 1 && a < length - 2), k, AIR);
            }
        }), r.x, w.y - drop, r.z });
        taken.push_back({ r, w.y - drop, w.y + 2 });
        ways.push_back({ end_x + dx, w.y - drop, end_z + dz, w.side, w.depth + 1 });
    }
};
inline bool plan_mineshaft(SquareCache &squares, int x, int z, Chance &chance, Structure &out) { return Mine(squares, chance, out).dig(x, z); }
} // namespace cairn
