#pragma once
#include "block_mesh.h"
#include "items.h"
#include "physics.h"
#include "touch.h"
#include <vector>

namespace cairn {
// The little pieces that fly off a block while it is mined, and when it breaks. They are
// only for the eye, fall and come to rest as in Java Edition, and last two seconds at most.
// Sparks, smoke and the like are of the same kind, but nothing stops them in the air.
class Chips {
public:
    // What there is besides pieces of a block, each with four pictures one after the other in
    // art/specks.png: the first four share one picture of 16 x 16 pixels, a row for each, then
    // comes smoke with one, and the others have four of their own.
    enum Speck : uint8_t { PIECE, SPARK, HEART, EMBER, MOTE, SMOKE, ARC, FIREBALL };
    static constexpr int SPECK_PICTURES = 10, FRAMES = 4;
    struct Chip {
        double x, y, z, speed[3], before[3];
        int age, lasts;
        float size;          // From the middle to an edge.
        int picture;         // The number of the picture it is a piece of,
        int left, top;       // and which piece: 4 x 4 pixels from here on.
        uint8_t r, g, b;
        uint8_t sun, lamp;
        Speck speck;
        float falls, drags;  // For a speck: how fast it gets faster downwards, and what it keeps of its speed.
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
    // ---- Specks -------------------------------------------------------------

    void speck(Speck kind, double x, double y, double z, double speed_x, double speed_y, double speed_z, float size, int lasts, float falls, float drags, uint8_t sun = 15, uint8_t lamp = 15) {
        if (all.size() >= MOST) all.erase(all.begin());
        all.push_back({ x, y, z, { speed_x, speed_y, speed_z }, { x, y, z }, 0, lasts, size, 0, 0, 0, 255, 255, 255, sun, lamp, kind, falls, drags });
    }
    // The picture that a chip shows now, its corner there, and 0 for 4 x 4 pixels of it, 1 for 8 x 8 and 2 for all of it.
    struct Shown { int picture, left, top, zoom; };
    static Shown shown(const Chip &c) {
        if (c.speck == PIECE) return { c.picture, c.left, c.top, 0 };
        const int first = tiles().count + THING_COUNT, frame = std::min(c.age * FRAMES / std::max(c.lasts, 1), FRAMES - 1);
        if (c.speck <= MOTE) return { first, 4 * frame, 4 * (c.speck - SPARK), 0 };
        if (c.speck == SMOKE) return { first + 1, 8 * (frame & 1), 8 * (frame >> 1), 1 };
        return { first + (c.speck == ARC ? 2 : 6) + frame, 0, 0, 2 };
    }
    // A critical hit. Everything here says where the middle of it is.
    void sparks(double x, double y, double z, double wide, double high, int count, Dice &dice) {
        const auto about = [&dice](double reach) { return reach * (dice.roll(2001) - 1000) / 1000.0; };
        for (int n = 0; n < count; ++n) {
            const double a = about(1), b = about(1), c = about(1);
            speck(SPARK, x + a * wide / 2, y + b * high / 4, z + c * wide / 2, a * 0.35, b * 0.3 + 0.12, c * 0.35, 0.09f, 7 + dice.roll(6), 0.02f, 0.8f);
        }
    }
    // What a hard blow costs, a heart for each two points.
    void hearts(double x, double y, double z, int count, Dice &dice) {
        const auto about = [&dice](double reach) { return reach * (dice.roll(2001) - 1000) / 1000.0; };
        for (int n = 0; n < count; ++n) speck(HEART, x + about(0.2), y, z + about(0.2), about(0.12), 0.12 + about(0.05), about(0.12), 0.08f, 12 + dice.roll(8), 0.02f, 0.85f);
    }
    void smoke(double x, double y, double z, double wide, double high, int count, uint8_t sun, uint8_t lamp, Dice &dice) {
        const auto about = [&dice](double reach) { return reach * (dice.roll(2001) - 1000) / 1000.0; };
        for (int n = 0; n < count; ++n) speck(SMOKE, x + about(wide / 2), y + about(high / 2), z + about(wide / 2), about(0.03), 0.02 + about(0.02), about(0.03), 0.2f, 12 + dice.roll(10), -0.002f, 0.95f, sun, lamp);
    }
    // One that drifts out of the film of a portal.
    void drift(double x, double y, double z, Dice &dice) {
        const auto about = [&dice](double reach) { return reach * (dice.roll(2001) - 1000) / 1000.0; };
        speck(EMBER, x + about(0.6), y + about(0.5), z + about(0.6), about(0.02), 0.015 + about(0.015), about(0.02), 0.06f, 24 + dice.roll(24), -0.0005f, 0.98f);
    }
    // One around everything that comes from the End.
    void mote(double x, double y, double z, Dice &dice) {
        const auto about = [&dice](double reach) { return reach * (dice.roll(2001) - 1000) / 1000.0; };
        speck(MOTE, x + about(0.15), y + about(0.15), z + about(0.15), about(0.03), about(0.03), about(0.03), 0.06f, 16 + dice.roll(20), 0.0008f, 0.94f);
    }
    // A small flame in the cage that a monster is about to come out of.
    void flicker(double x, double y, double z, Dice &dice) { speck(EMBER, x, y, z, 0, 0.012, 0, 0.05f, 10 + dice.roll(10), -0.0005f, 0.96f); }
    // An arc in front of somebody who strikes several at once.
    void arc(double x, double y, double z) { speck(ARC, x, y, z, 0, 0, 0, 0.9f, 5, 0, 0); }
    // Something bursts.
    void blast(double x, double y, double z, double power, uint8_t sun, uint8_t lamp, Dice &dice) {
        const auto about = [&dice](double reach) { return reach * (dice.roll(2001) - 1000) / 1000.0; };
        const double reach = power * 0.6;
        for (int n = 0; n < 18; ++n) speck(FIREBALL, x + about(reach), y + about(reach), z + about(reach), about(0.05), about(0.05), about(0.05), float(0.7 + 0.2 * about(1)), 7 + dice.roll(8), 0, 0.9f);
        for (int n = 0; n < 24; ++n) { const double a = about(1), b = about(1), c = about(1); speck(EMBER, x + a, y + b, z + c, a * 0.4, b * 0.4 + 0.2, c * 0.4, 0.07f, 14 + dice.roll(14), 0.03f, 0.93f); }
        smoke(x, y, z, 2 * reach, 2 * reach, 16, sun, lamp, dice);
    }

    void tick(Physics::Ground &ground) {
        const auto get = [&ground](int i, int j, int k) { return ground.get(i, j, k); };
        for (Chip &c : all) {
            c.before[0] = c.x;
            c.before[1] = c.y;
            c.before[2] = c.z;
            if (++c.age > c.lasts) continue;
            if (c.speck != PIECE) {
                c.x += c.speed[0];
                c.y += c.speed[1];
                c.z += c.speed[2];
                c.speed[1] -= c.falls;
                for (double &speed : c.speed) speed *= c.drags;
                continue;
            }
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
