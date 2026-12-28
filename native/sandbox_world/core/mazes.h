#pragma once
#include "ruins.h"

namespace cairn {
// Buildings that grow from room to room, as strongholds and the fortresses of the Nether do. Every
// kind of room is drawn once, with its way in on the south side and all its walls closed, and is
// then put down wherever a way leads on, turned as it has to be. Which kind comes next is luck,
// with the odds of Java Edition 1.19.

// An opening in the outer wall of a drawing: the middle of it at the height where one stands, and the side it leads to.
struct Exit { int x, y, z, side; };
struct Design {
    Drawing drawing;
    int floor = 1; // The height at which one stands behind the way in.
    std::vector<Exit> exits;
    bool has_walls = true; // Bridges have none across their ends.
};

class Maze {
protected:
    // The first cell beyond a wall, and where it leads. "inside" is for the castles of fortresses, and "open" says that there is no wall.
    struct Way { int x, y, z, side, depth; bool inside = false, open = false; };
    struct Room { Rect rect; int low, high; };
    static constexpr int DX[4] = { -1, 1, 0, 0 }, DZ[4] = { 0, 0, -1, 1 };

    Maze(Chance &luck, Structure &plan, int most) : chance(luck), out(plan), farthest(most) {}
    Chance &chance;
    Structure &out;
    const int farthest; // From the middle of the first room, in blocks.
    int home_x = 0, home_z = 0;
    std::vector<Way> ways;
    std::vector<Room> taken;
    std::vector<Piece> doors; // They are cut into the walls at the end.

    // Drawings lead to the north. So often they have to be turned to lead to another side.
    static constexpr int turns_for(int side) { return side == 2 ? 0 : side == 1 ? 1 : side == 3 ? 2 : 3; }
    static Piece placed(const Drawing &drawing, int x, int y, int z, const Way &w, Wear wear, uint16_t foundation) {
        Piece p{ drawing, 0, w.y - y, 0, turns_for(w.side), wear, foundation };
        drawing->turn(x, z, p.turns);
        p.x = w.x - x;
        p.z = w.z - z;
        return p;
    }
    bool is_taken(const Room &room) const {
        return std::any_of(taken.begin(), taken.end(), [&](const Room &t) { return t.rect.touches(room.rect) && room.low <= t.high && t.low <= room.high; });
    }
    // Puts a room down where a way leads, if there is space for it, and notes where it goes on from there.
    bool put(const Design &d, const Way &w, Wear wear, uint16_t foundation, bool inside = false) {
        const Piece p = placed(d.drawing, d.drawing->door, d.floor, d.drawing->deep - 1, w, wear, foundation);
        const Room room{ p.rect(), p.y, p.y + d.drawing->high - 1 };
        if (std::abs(room.rect.x + room.rect.wide / 2 - home_x) > farthest || std::abs(room.rect.z + room.rect.deep / 2 - home_z) > farthest || is_taken(room)) return false;
        taken.push_back(room);
        out.add(p);
        for (const Exit &e : d.exits) {
            int x = e.x, z = e.z;
            d.drawing->turn(x, z, p.turns);
            const int side = turned_side(e.side, p.turns);
            ways.push_back({ p.x + x + DX[side], p.y + e.y, p.z + z + DZ[side], side, w.depth + 1, inside, !d.has_walls });
        }
        return true;
    }
    // Cuts a door through the wall behind a way and the one before it. The drawing is two cells deep, the far wall first.
    void open(const Drawing &door, const Way &w) { doors.push_back(placed(door, 1, 0, 0, w, Wear::OLD, AIR)); }
    // Moves everything up or down.
    void lift(int by) {
        for (const Piece &p : doors) out.add(p);
        for (Piece &p : out.pieces) p.y += by;
        out.from[1] += by;
        out.to[1] += by;
        out.place.y += by;
    }
};

// Walls, a floor and a ceiling around a free room.
inline void draw_room(Canvas &c, int x0, int y0, int z0, int x1, int y1, int z1, uint16_t wall) {
    c.fill(x0, y0, z0, x1, y1, z1, wall);
    c.fill(x0 + 1, y0 + 1, z0 + 1, x1 - 1, y1 - 1, z1 - 1, AIR);
}
// Steps that lead down to the north, from a height at which one stands to another. "z" is the first of them.
inline void draw_steps_down(Canvas &c, int x0, int x1, int z, int from, int to, uint16_t stairs, uint16_t below) {
    for (int n = 0; from - n > to; ++n) for (int x = x0; x <= x1; ++x) {
        c.put(x, from - n - 1, z - n, Canvas::step(stairs, 3));
        for (int y = from - n - 2; y >= 0 && c.get(x, y, z - n) != below; --y) c.put(x, y, z - n, below);
    }
}
} // namespace cairn
