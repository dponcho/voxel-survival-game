#pragma once
#include "block_mesh.h"
#include "items.h"
#include "physics.h"
#include "touch.h"
#include <vector>

namespace cairn {
// The little pieces that fly off a block while it is mined, and when it breaks. They are
// only for the eye, fall and come to rest as in Java Edition, and last two seconds at most.
class Chips {
public:
    struct Chip {
        double x, y, z, speed[3], before[3];
        int age, lasts;
        float size;          // From the middle to an edge.
        int picture;         // The number of the picture it is a piece of,
        int left, top;       // and which piece: 4 x 4 pixels from here on.
        uint8_t r, g, b;
        uint8_t sun, lamp;
    };
    struct Look { uint8_t r = 255, g = 255, b = 255, sun = 15, lamp = 0; };
    static constexpr size_t MOST = 256; // The oldest make room for new ones.

    // The picture a block falls to pieces of.
    static int picture_of(uint16_t block) {
        const TileTable &tile = tiles();
        switch (block) {
            case TURF: case SNOWY_TURF: case PODZOL: case MYCELIUM: case CRIMSON_TURF: case WARPED_TURF: return tile.bottom[block];
            default: return BLOCKS[block].side[0] ? tile.side[block] : tile.top[block];
        }
    }
    // The block breaks: 64 pieces of it go in all directions.
    void burst(uint16_t block, int x, int y, int z, const Look &look, Dice &dice) {
        const Box box = box_of(block);
        for (int k = 0; k < 4; ++k) for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) {
            const double at[3] = { (i + 0.5) / 4, (j + 0.5) / 4, (k + 0.5) / 4 };
            double place[3];
            for (int a = 0; a < 3; ++a) place[a] = box.from[a] + at[a] * (box.to[a] - box.from[a]);
            fly(block, x + place[0], y + place[1], z + place[2], at[0] - 0.5, at[1] - 0.5, at[2] - 0.5, 1, 1, look, dice);
        }
    }
    // One piece comes off a side of the block: 0 is the top, then the bottom, east, west,
    // south and north, as for the faces of a block.
    void chip(uint16_t block, int x, int y, int z, int face, const Look &look, Dice &dice) {
        const Box box = box_of(block);
        const int *out = detail::FACES[face].out;
        double place[3];
        for (int a = 0; a < 3; ++a) {
            const double from = box.from[a] + 0.1, to = box.to[a] - 0.1;
            place[a] = out[a] > 0 ? box.to[a] + 0.1 : out[a] < 0 ? box.from[a] - 0.1 : from + (to - from) * dice.roll(1000) / 1000.0;
        }
        fly(block, x + place[0], y + place[1], z + place[2], 0, 0, 0, 0.2, 0.6f, look, dice);
    }
    // Crumbs of something that is being eaten fly from the mouth, in blocks per tick.
    void crumb(uint16_t item, double x, double y, double z, double speed_x, double speed_y, double speed_z, const Look &look, Dice &dice) {
        fly(AIR, x, y, z, 0, 1, 0, 0, 1, look, dice);
        Chip &c = all.back();
        c.speed[0] = speed_x;
        c.speed[1] = speed_y;
        c.speed[2] = speed_z;
        c.picture = tiles().count + item - FIRST_THING;
        c.left = 3 + dice.roll(7); // From the middle of the picture, where there is something.
        c.top = 3 + dice.roll(7);
    }
    void tick(Physics::Ground &ground) {
        const auto get = [&ground](int i, int j, int k) { return ground.get(i, j, k); };
        for (Chip &c : all) {
            c.before[0] = c.x;
            c.before[1] = c.y;
            c.before[2] = c.z;
            if (++c.age > c.lasts) continue;
            c.speed[1] -= 0.04;
            double way[3] = { c.speed[0], c.speed[1], c.speed[2] };
            constexpr double HALF = 0.05;
            slide(get, { { c.x - HALF, c.y - HALF, c.z - HALF }, { c.x + HALF, c.y + HALF, c.z + HALF } }, way);
            const bool lands = way[1] > c.speed[1] + 1e-9;
            c.x += way[0];
            c.y += way[1];
            c.z += way[2];
            for (int a = 0; a < 3; ++a) c.speed[a] = std::abs(way[a] - c.speed[a]) > 1e-9 ? 0 : c.speed[a] * 0.98 * (lands && a != 1 ? 0.7 : 1);
        }
        all.erase(std::remove_if(all.begin(), all.end(), [](const Chip &c) { return c.age > c.lasts; }), all.end());
    }
    std::vector<Chip> all;

private:
    void fly(uint16_t block, double x, double y, double z, double way_x, double way_y, double way_z, double strength, float size, const Look &look, Dice &dice) {
        const auto chance = [&dice] { return dice.roll(10000) / 10000.0; };
        double way[3] = { way_x, way_y, way_z }, length = 0;
        for (double &w : way) { w += (2 * chance() - 1) * 0.4; length += w * w; }
        const double speed = (chance() + chance() + 1) * 0.06 / std::max(std::sqrt(length), 1e-3);
        if (all.size() >= MOST) all.erase(all.begin());
        Chip c{};
        c.x = c.before[0] = x;
        c.y = c.before[1] = y;
        c.z = c.before[2] = z;
        c.speed[0] = way[0] * speed * strength;
        c.speed[1] = way[1] * speed * strength + 0.1;
        c.speed[2] = way[2] * speed * strength;
        c.lasts = int(4 / (0.9 * chance() + 0.1));
        c.size = float(0.05 * (chance() + 1)) * size;
        c.picture = picture_of(block);
        c.left = dice.roll(13);
        c.top = dice.roll(13);
        c.r = look.r;
        c.g = look.g;
        c.b = look.b;
        c.sun = look.sun;
        c.lamp = look.lamp;
        all.push_back(c);
    }
};
} // namespace cairn
