#pragma once
#include "creatures.h"
#include "shots.h"

namespace cairn {
// What creatures look like. Every one is put together from boxes, 16 pixels to a block, and all
// boxes of all creatures are drawn in one go: each brings its place and the number of its part,
// and the shader finds the picture for it. The looks are our own.

// Name in code, which is also its name in tools/art/draw_creatures.py, then width, height and
// depth in pixels. The numbers only have to be the same in the picture and in the game.
#define CAIRN_PARTS(X) \
    X(COW_BODY, 11, 11, 18) X(COW_HUMP, 8, 3, 7) X(COW_LEG, 4, 10, 4) X(COW_HEAD, 8, 8, 7) X(COW_MUZZLE, 6, 4, 3) X(COW_FRINGE, 9, 5, 2) \
    X(COW_HORN, 5, 2, 2) X(COW_TIP, 2, 4, 2) X(COW_EAR, 4, 2, 1) X(COW_TAIL, 1, 8, 1) X(COW_TUFT, 3, 4, 2) \
    X(PIG_BODY, 10, 9, 15) X(PIG_LEG, 3, 5, 3) X(PIG_HEAD, 8, 7, 7) X(PIG_SNOUT, 4, 3, 2) X(PIG_EAR, 3, 4, 1) X(PIG_TAIL, 1, 3, 1) X(PIG_CURL, 2, 1, 1) \
    X(SHEEP_BODY, 8, 8, 14) X(SHEEP_WOOL, 12, 11, 17) X(SHEEP_LEG, 3, 9, 3) X(SHEEP_HEAD, 5, 6, 7) X(SHEEP_CAP, 6, 3, 4) X(SHEEP_EAR, 4, 2, 1) X(SHEEP_TAIL, 3, 5, 2) \
    X(HEN_BODY, 6, 6, 8) X(HEN_NECK, 4, 6, 3) X(HEN_BEAK, 2, 1, 2) X(HEN_COMB, 1, 2, 3) X(HEN_WATTLE, 2, 2, 1) X(HEN_WING, 1, 4, 6) X(HEN_TAIL, 4, 5, 2) X(HEN_LEG, 1, 4, 1) X(HEN_FOOT, 2, 1, 3) \
    X(ZOMBIE_HEAD, 7, 7, 7) X(ZOMBIE_JAW, 5, 2, 5) X(ZOMBIE_HAIR, 8, 4, 8) X(ZOMBIE_BODY, 8, 11, 5) X(ZOMBIE_RAGS, 9, 6, 6) X(ZOMBIE_ARM, 3, 12, 3) X(ZOMBIE_LEG, 4, 12, 4) \
    X(SKELETON_SKULL, 7, 6, 7) X(SKELETON_JAW, 5, 2, 5) X(SKELETON_SPINE, 2, 9, 2) X(SKELETON_RIBS, 8, 7, 5) X(SKELETON_HIPS, 7, 2, 3) X(SKELETON_ARM, 2, 12, 2) X(SKELETON_LEG, 2, 12, 2) \
    X(QUIVER, 3, 8, 3) X(QUIVER_ARROWS, 3, 3, 3) X(BOW_GRIP, 1, 6, 1) X(BOW_LIMB, 1, 6, 1) X(BOW_STRING, 1, 7, 1) \
    X(SPIDER_CHEST, 8, 6, 9) X(SPIDER_BELLY, 11, 9, 13) X(SPIDER_HEAD, 7, 5, 4) X(SPIDER_FANG, 2, 3, 2) X(SPIDER_THIGH, 9, 2, 2) X(SPIDER_SHIN, 10, 2, 2) \
    X(STONE_FOOT, 4, 3, 4) X(STONE_ONE, 11, 6, 10) X(STONE_TWO, 8, 5, 8) X(STONE_THREE, 10, 4, 7) X(STONE_FACE, 7, 5, 7) X(STONE_CROWN, 4, 2, 4) X(EMBERS, 5, 20, 5) \
    X(ARROW_SHAFT, 1, 1, 10) X(ARROW_HEAD, 2, 2, 2) X(ARROW_FLETCH_FLAT, 3, 0, 4) X(ARROW_FLETCH_TALL, 0, 3, 4) \
    X(FLAME_1, 16, 16, 0) X(FLAME_2, 16, 16, 0) X(FLAME_3, 16, 16, 0) X(FLAME_4, 16, 16, 0) \
    X(VILLAGER_HEAD, 7, 7, 7) X(VILLAGER_HAIR, 8, 6, 8) X(VILLAGER_BUN, 4, 3, 3) X(VILLAGER_BEARD, 6, 5, 2) X(VILLAGER_HOOD, 9, 9, 9) X(VILLAGER_BRIM, 13, 1, 13) X(VILLAGER_CROWN, 7, 3, 7) \
    X(VILLAGER_BODY, 8, 9, 5) X(VILLAGER_SKIRT, 9, 9, 6) X(VILLAGER_BELT, 9, 2, 6) X(VILLAGER_APRON, 6, 12, 1) X(VILLAGER_SLEEVE, 3, 7, 3) X(VILLAGER_HAND, 3, 4, 3) X(VILLAGER_BOOT, 3, 8, 4) \
    X(WALKER_THIGH, 2, 11, 2) X(WALKER_SHIN, 2, 12, 2) X(WALKER_BODY, 6, 14, 4) X(WALKER_MANTLE, 10, 8, 7) X(WALKER_ARM, 2, 12, 2) X(WALKER_CLAW, 2, 11, 2) X(WALKER_HEAD, 6, 7, 6) \
    X(WALKER_MASK, 5, 7, 1) X(WALKER_EYES, 5, 1, 0) X(WALKER_SHARD, 1, 5, 1) \
    X(BLAZE_CORE, 6, 9, 6) X(BLAZE_MASK, 6, 6, 2) X(BLAZE_CROWN, 8, 6, 8) X(BLAZE_PLATE, 5, 8, 1) X(BLAZE_TAIL, 5, 10, 5) \
    X(BLADE, 1, 11, 3) X(BLADE_GUARD, 2, 1, 5) X(BLADE_GRIP, 1, 4, 1) \
    X(FISH_HEAD, 4, 3, 3) X(FISH_BACK, 5, 4, 4) X(FISH_WAIST, 4, 3, 4) X(FISH_END, 2, 2, 3) X(FISH_BRISTLE, 1, 0, 6) X(FISH_FEELER, 1, 0, 4) \
    X(GUARD_FOOT, 12, 2, 12) X(GUARD_WALL, 12, 8, 2) X(GUARD_FLAP, 12, 9, 1) X(GUARD_STEM, 2, 6, 2) X(GUARD_CORE, 6, 6, 6) X(SPARK_CORE, 3, 3, 3) X(SPARK_RAY, 9, 1, 1)

enum Part : uint8_t {
#define X(id, wide, high, deep) id,
    CAIRN_PARTS(X)
#undef X
    PART_COUNT
};
struct PartType { int wide, high, deep; };
inline constexpr PartType PARTS[PART_COUNT] = {
#define X(id, wide, high, deep) { wide, high, deep },
    CAIRN_PARTS(X)
#undef X
};
// Where the unfolded picture of each part begins in art/creatures.png: they lie side by side in
// their order, and a new row begins when one is full. draw_creatures.py does the same.
struct PartLayout {
    static constexpr int ACROSS = 256;
    int left[PART_COUNT]{}, top[PART_COUNT]{}, height = 0;
    constexpr PartLayout() {
        int x = 0, y = 0, high = 0;
        for (int n = 0; n < PART_COUNT; ++n) {
            const PartType &p = PARTS[n];
            const int wide = 2 * (p.wide + p.deep) + 1;
            if (x + wide > ACROSS) { x = 0; y += high; high = 0; }
            left[n] = x;
            top[n] = y;
            x += wide;
            high = high > p.high + p.deep + 1 ? high : p.high + p.deep + 1;
        }
        height = y + high;
    }
};
inline constexpr PartLayout LAYOUT;

class Figures {
public:
    static constexpr int NUMBERS = 20; // For each box: three rows of its place, a colour and four numbers for the shader.
    static constexpr double SEEN = 72;

    // Everything that can be seen from a place, by somebody who looks that way. Places count from
    // "origin". "part" is the share of the current tick that has passed.
    struct View { double origin[3], eye[3], ahead[3], part; };

    void show(const Creature &c, const View &view) {
        const double far_off = c.wide() < 0.5 ? SEEN * 0.6 : SEEN, away[3] = { c.x - view.eye[0], c.y + c.high() / 2 - view.eye[1], c.z - view.eye[2] };
        const double along = away[0] * view.ahead[0] + away[1] * view.ahead[1] + away[2] * view.ahead[2], distance = away[0] * away[0] + away[1] * away[1] + away[2] * away[2];
        // The camera sees less than 60 degrees to every side.
        if (distance > far_off * far_off || along < std::sqrt(distance) * 0.5 - 3) return;
        const Creature::Pose &b = c.before;
        const double t = view.part;
        const auto between = [t](double from, double to) { return from + (to - from) * t; };
        const auto angle = [t](float from, float to) { return from + turned(to - from) * float(t); };
        body = angle(b.body, c.body);
        head = turned(angle(b.head, c.head) - body);
        nod = float(between(b.nod, c.nod));
        stride = float(between(b.stride, c.stride)) * 0.6662f;
        swing = float(between(b.swing, c.swing));
        age = double(c.number % 97) * 13 + ticks + t;
        size = c.size() / 16;
        young = c.young > 0;
        red = c.hurts > 0 || c.dying > 0 ? 1 : 0;
        white = 0;
        sun = float(c.sun * 4);
        lamp = c.species == BLAZE ? 60.0f : float(c.lamp * 4); // It lights itself up.
        tint[0] = tint[1] = tint[2] = 1;
        Frame f;
        f.at[0] = between(b.x, c.x) - view.origin[0];
        f.at[1] = between(b.y, c.y) - view.origin[1];
        f.at[2] = between(b.z, c.z) - view.origin[2];
        f = f.about_y(body);
        // Whoever dies falls over.
        if (c.dying > 0) f = f.about_z(1.5707963 * std::min(1.0, std::sqrt(std::max(c.dying - 1 + t, 0.0) / 20 * 1.6)));
        for (double &m : f.way) m *= size;
        switch (c.species) {
            case COW: cow(f, c); break;
            case PIG: pig(f); break;
            case SHEEP: sheep(f, c, t); break;
            case CHICKEN: hen(f, c); break;
            case ZOMBIE: zombie(f, c, t); break;
            case SKELETON: skeleton(f, c, t); break;
            case SPIDER: spider(f); break;
            case SMOULDER: smoulder(f, c, t); break;
            case VILLAGER: villager(f, c); break;
            case CAVE_SPIDER: dye(0xa8c878); spider(f); break; // The green of its poison.
            case ENDER_WALKER: walker(f, c, t); break;
            case BLAZE: blaze(f, c, t); break;
            case CHARRED_SKELETON: skeleton(f.grown(1.2), c, t, true); break;
            case SILVERFISH: silverfish(f, c); break;
            case CITY_GUARD: guard(f); break;
            default: break;
        }
        if (c.burns > 0) {
            // Flames around it, in two crossed pictures and one in front.
            red = 0;
            white = 2;
            tint[0] = tint[1] = tint[2] = 1;
            const Part flame = Part(FLAME_1 + int(age / 2) % 4);
            const double wide = c.wide() / c.size() * 1.3, high = c.high() / c.size() * 1.1;
            for (const double turn : { 0.8, 2.37, 0.0, 1.5707963 }) box(f.about_y(turn), flame, 0, high * 8, 0, wide, high);
        }
    }
    void show(const Shots::Shot &shot, const View &view) {
        if (shot.item != ARROW && shot.item != SPARK) return;
        const auto between = [&view](double from, double to) { return from + (to - from) * view.part; };
        red = white = 0;
        sun = float(shot.sun * 4);
        lamp = shot.item == FIRE_CHARGE ? 60.0f : float(shot.lamp * 4);
        tint[0] = tint[1] = tint[2] = 1;
        Frame f;
        f.at[0] = between(shot.before[0], shot.x) - view.origin[0];
        f.at[1] = between(shot.before[1], shot.y) - view.origin[1];
        f.at[2] = between(shot.before[2], shot.z) - view.origin[2];
        if (shot.item == SPARK) { // It tumbles, and its rays grow and shrink.
            const double t = shot.age + view.part, wide = 1 + 0.25 * std::sin(t * 0.9);
            for (double &m : f.way) m /= 16;
            f = f.about_y(t * 0.31).about_x(t * 0.23);
            white = 2;
            box(f, SPARK_CORE, 0, 0, 0, 1.2, 1.2, 1.2);
            box(f, SPARK_RAY, 0, 0, 0, wide);
            box(f.about_y(HALF_TURN / 2), SPARK_RAY, 0, 0, 0, 1 + 0.25 * std::sin(t * 0.9 + 2));
            box(f.about_z(HALF_TURN / 2), SPARK_RAY, 0, 0, 0, 1 + 0.25 * std::sin(t * 0.9 + 4));
            white = 0;
            return;
        }
        f = f.about_y(shot.yaw).about_x(shot.pitch);
        for (double &m : f.way) m *= 0.9 / 16;
        box(f, ARROW_SHAFT, 0, 0, 4);
        box(f, ARROW_HEAD, 0, 0, -1.5);
        const Frame turned_f = f.about_z(0.785);
        box(turned_f, ARROW_FLETCH_FLAT, 0, 0, 7.5);
        box(turned_f, ARROW_FLETCH_TALL, 0, 0, 7.5);
    }
    // Every part once, a little ahead, so that the first creature in sight does not make the game stutter.
    void show_one(const double (&at)[3]) {
        red = white = 0;
        sun = 60;
        lamp = 0;
        Frame f;
        for (int a = 0; a < 3; ++a) f.at[a] = at[a];
        for (double &m : f.way) m /= 16;
        box(f, COW_BODY, 0, 0, 0);
    }

    std::vector<float> rows;
    double ticks = 0; // Goes on for as long as the world lives.

private:
    // A place, and three axes in its columns, row by row.
    struct Frame {
        double way[9]{ 1, 0, 0, 0, 1, 0, 0, 0, 1 }, at[3]{};
        Frame moved(double x, double y, double z) const {
            Frame f = *this;
            for (int row = 0; row < 3; ++row) f.at[row] += way[3 * row] * x + way[3 * row + 1] * y + way[3 * row + 2] * z;
            return f;
        }
        // Turns the axes "a" and "b" into each other.
        Frame turned_by(double angle, int a, int b) const {
            Frame f = *this;
            const double sine = std::sin(angle), cosine = std::cos(angle);
            for (int row = 0; row < 3; ++row) {
                f.way[3 * row + a] = way[3 * row + a] * cosine + way[3 * row + b] * sine;
                f.way[3 * row + b] = way[3 * row + b] * cosine - way[3 * row + a] * sine;
            }
            return f;
        }
        Frame about_x(double angle) const { return turned_by(angle, 1, 2); } // Up at the front with a positive angle.
        Frame about_y(double angle) const { return turned_by(angle, 2, 0); } // To the left.
        Frame about_z(double angle) const { return turned_by(angle, 0, 1); }
        Frame grown(double by) const {
            Frame f = *this;
            for (double &m : f.way) m *= by;
            return f;
        }
    };

    // One part with its middle there, in pixels. It can be made wider and higher.
    void box(const Frame &f, Part part, double x, double y, double z, double wide = 1, double high = 1, double deep = 1) {
        const PartType &p = PARTS[part];
        const Frame m = f.moved(x, y, z);
        const double scale[3] = { std::max(p.wide * wide, 0.02), std::max(p.high * high, 0.02), std::max(p.deep * deep, 0.02) };
        for (int row = 0; row < 3; ++row) {
            for (int a = 0; a < 3; ++a) rows.push_back(float(m.way[3 * row + a] * scale[a]));
            rows.push_back(float(m.at[row]));
        }
        for (const float colour : { tint[0], tint[1], tint[2], red, float(part), sun, lamp, white }) rows.push_back(colour);
    }
    void dye(uint32_t colour) { for (int a = 0; a < 3; ++a) tint[a] = float(colour >> (16 - 8 * a) & 255) / 255; }
    void plain() { tint[0] = tint[1] = tint[2] = 1; }
    double leg(double phase) const { return std::cos(stride + phase) * 1.2 * swing; }
    static constexpr double HALF_TURN = 3.14159265;
    // Young ones have a large head on a small body.
    Frame head_at(const Frame &f, double x, double y, double z) const { return f.moved(x, y, z).about_y(head).about_x(nod).grown(young ? 1.45 : 1); }
    void legs(const Frame &f, Part part, double wide, double front, double back) {
        const double high = PARTS[part].high;
        for (const int side : { -1, 1 }) for (const bool ahead : { true, false }) box(f.moved(side * wide, high, ahead ? front : back).about_x(leg((side > 0) == ahead ? 0 : HALF_TURN)), part, 0, -high / 2, 0);
    }

    // ---- Animals --------------------------------------------------------------

    void cow(const Frame &f, const Creature &c) {
        static constexpr uint32_t COATS[4] = { 0xffffff, 0xffffff, 0x8d7a72, 0xffe9c4 };
        dye(COATS[c.colour & 3]);
        legs(f, COW_LEG, 3.4, -5.5, 7);
        box(f, COW_BODY, 0, 14.5, 1);
        box(f, COW_HUMP, 0, 20.4, -4);
        const Frame h = head_at(f, 0, 19, -8);
        box(h, COW_HEAD, 0, 0, -3.5);
        box(h, COW_FRINGE, 0, 2.4, -6.4);
        for (const int side : { -1, 1 }) box(h.moved(side * 4, 0.5, -2).about_z(side * -0.25), COW_EAR, side * 2, 0, 0);
        const Frame t = f.moved(0, 19, 10).about_x(-0.12 - 0.1 * std::sin(age * 0.08)).about_z(0.15 * std::sin(age * 0.11));
        box(t, COW_TAIL, 0, -4, 0.5);
        box(t, COW_TUFT, 0, -9, 0.5);
        plain();
        box(h, COW_MUZZLE, 0, -2, -8);
        for (const int side : { -1, 1 }) {
            const Frame horn = h.moved(side * 3.6, 3.4, -3).about_z(side * 0.12);
            box(horn, COW_HORN, side * 2.5, 0, 0);
            box(horn.moved(side * 4.6, 0.4, 0).about_z(side * -0.35), COW_TIP, 0, 2, 0);
        }
    }
    void pig(const Frame &f) {
        legs(f, PIG_LEG, 3.2, -5, 5);
        box(f, PIG_BODY, 0, 9.5, 0);
        const Frame h = head_at(f, 0, 10, -7);
        box(h, PIG_HEAD, 0, 0, -3.5);
        box(h, PIG_SNOUT, 0, -1.2, -8);
        for (const int side : { -1, 1 }) box(h.moved(side * 2.7, 3.4, -5.6).about_x(-0.45 + 0.06 * std::sin(age * 0.2 + side)).about_z(side * 0.12), PIG_EAR, 0, -1.9, -0.5);
        const Frame t = f.moved(0, 12.5, 7.5).about_x(-0.5).about_z(0.3 * std::sin(age * 0.35));
        box(t, PIG_TAIL, 0, 1, 0.5);
        box(t, PIG_CURL, 0.6, 2.6, 0.5);
    }
    void sheep(const Frame &f, const Creature &c, double t) {
        const auto wool = [&] { dye(WOOL[c.colour & 15]); };
        legs(f, SHEEP_LEG, 2.6, -5, 5.5);
        // While it eats its head goes down to the ground and chews.
        const double eats = c.eats > 0 ? std::min(1.0, std::min(40 - (c.eats - t), c.eats - t) / 4) : 0;
        const Frame h = head_at(f, 0, 16 - 7 * std::max(eats, 0.0), -7.5).about_x(eats > 0 ? -0.6 * eats + 0.2 * std::sin(age * 0.9) * eats : 0);
        box(h, SHEEP_HEAD, 0, 0, -3);
        for (const int side : { -1, 1 }) box(h.moved(side * 2.5, 1.6, -1.4).about_z(side * -0.3), SHEEP_EAR, side * 2, 0, 0);
        if (c.shorn) { box(f, SHEEP_BODY, 0, 13, 0); return; }
        wool();
        box(f, SHEEP_WOOL, 0, 13.4, 0.5);
        box(f.moved(0, 15, 9).about_x(-0.15), SHEEP_TAIL, 0, -1.5, 0.6);
        box(h, SHEEP_CAP, 0, 3, -1);
        plain();
    }
    void hen(const Frame &f, const Creature &c) {
        for (const int side : { -1, 1 }) {
            const Frame l = f.moved(side * 1.5, 4, 0.5).about_x(leg(side > 0 ? 0 : HALF_TURN));
            box(l, HEN_LEG, 0, -2, 0);
            box(l, HEN_FOOT, 0, -3.6, -0.8);
        }
        box(f.moved(0, 6.8, 0).about_x(0.1), HEN_BODY, 0, 0, 0.5);
        box(f.moved(0, 8.4, 4).about_x(0.55), HEN_TAIL, 0, 2, 0.6);
        // It flaps when there is no ground under it.
        const double flaps = c.grounded || (c.felt & IN_WATER) ? 0.05 : 0.9 + 0.7 * std::sin(age * 1.8);
        for (const int side : { -1, 1 }) box(f.moved(side * 3, 9.2, 0.5).about_z(side * flaps), HEN_WING, side * 0.5, -2, 0);
        const Frame h = head_at(f, 0, 8.2, -3).moved(0, 0, -0.5 * std::sin(stride * 2) * swing);
        box(h, HEN_NECK, 0, 3, -0.5);
        box(h, HEN_BEAK, 0, 4, -3);
        box(h, HEN_COMB, 0, 6.8, -0.8);
        box(h, HEN_WATTLE, 0, 2.4, -2.4);
    }

    // ---- People -----------------------------------------------------------------

    // Their tunic is dyed with what grows around, and their bed decides what else is different about them.
    void villager(const Frame &f, const Creature &c) {
        static constexpr uint32_t TUNICS[16] = { 0xf0e8d8, 0xd08a4a, 0x9a5f86, 0x7fa9c4, 0xdcb552, 0x8fa651, 0xcf8f94, 0x6d7276, 0xa9a598, 0x4f8f8c, 0x755a92, 0x4f6597, 0x8b6545, 0x66804a, 0xa64b3f, 0x4a4750 };
        static constexpr uint32_t SKINS[5] = { 0xf6d3b8, 0xe3b48f, 0xc48d66, 0x9a6844, 0x6f4a33 }, HAIRS[5] = { 0x4a3326, 0x26211f, 0x8a4f2a, 0xc9a35c, 0xb9b4ac };
        const uint32_t kind = hash_cell(0x666f6c6bu, c.home[0], c.home[1], c.home[2]);
        const uint32_t cloth = TUNICS[c.colour & 15], skin = SKINS[kind % 5], hair = HAIRS[kind % 5 > 2 ? kind / 5 % 2 : kind / 5 % 5];
        const int wears = int(kind / 25 % 3); // A straw hat, a hood, or their hair.
        for (const int side : { -1, 1 }) box(f.moved(side * 1.9, 9, 0).about_x(0.75 * leg(side > 0 ? 0 : HALF_TURN)), VILLAGER_BOOT, 0, -5, -0.4);
        const Frame b = f.moved(0, 13, 0).about_z(0.03 * swing * std::sin(stride));
        dye(cloth);
        box(b.about_x(0.06 * swing * std::sin(stride * 2)), VILLAGER_SKIRT, 0, -4, 0);
        box(b, VILLAGER_BODY, 0, 4.6, 0);
        Frame arms[2];
        for (const int side : { -1, 1 }) {
            Frame &arm = arms[side > 0];
            arm = b.moved(side * 5.2, 8.4, 0).about_z(side * 0.07).about_x(0.06 * std::sin(age * 0.06 + side) + 0.7 * leg(side > 0 ? HALF_TURN : 0));
            box(arm, VILLAGER_SLEEVE, 0, -3, 0);
        }
        dye(skin);
        for (const Frame &arm : arms) box(arm, VILLAGER_HAND, 0, -8, 0, 0.94, 1, 0.94);
        const Frame h = head_at(b, 0, 9, 0);
        box(h, VILLAGER_HEAD, 0, 3.6, 0);
        dye(hair);
        if (wears != 1) box(h, VILLAGER_HAIR, 0, 4.7, 0.2);
        if (wears == 2 && kind / 75 % 2) box(h, VILLAGER_BUN, 0, 5.6, 5.2);
        else if (kind / 75 % 2) box(h, VILLAGER_BEARD, 0, -0.4, -3.2);
        dye(cloth);
        if (wears == 1) box(h, VILLAGER_HOOD, 0, 3.7, 0.4);
        plain();
        if (wears == 0) {
            box(h.moved(0, 6.6, 0).about_x(0.05), VILLAGER_BRIM, 0, 0, 0);
            box(h.moved(0, 6.6, 0).about_x(0.05), VILLAGER_CROWN, 0, 1.9, 0);
        }
        box(b, VILLAGER_BELT, 0, 0.6, 0, 1.02, 1, 1.02);
        if (kind / 150 % 2) box(b.about_x(0.06 * swing * std::sin(stride * 2)), VILLAGER_APRON, 0, -1, -3.2);
    }

    // ---- Monsters ---------------------------------------------------------------

    void zombie(const Frame &f, const Creature &c, double t) {
        for (const int side : { -1, 1 }) box(f.moved(side * 2.1, 12, 0).about_x(leg(side > 0 ? 0 : HALF_TURN)), ZOMBIE_LEG, 0, -6, 0);
        const Frame b = f.moved(0, 12, 0).about_x(-0.09).about_z(0.03 * std::sin(age * 0.07));
        box(b, ZOMBIE_BODY, 0, 5.5, 0);
        box(b, ZOMBIE_RAGS, 0, -1.4, 0);
        const Frame h = head_at(b, 0, 11, -0.4).about_z(0.06 * std::sin(age * 0.05));
        box(h, ZOMBIE_HEAD, 0, 3.7, 0);
        box(h, ZOMBIE_HAIR, 0, 5.8, 0);
        box(h.moved(0, 0.7, 1).about_x(-0.16 - 0.08 * std::sin(age * 0.13)), ZOMBIE_JAW, 0, -0.6, -2);
        // Its arms hang down until it has noticed somebody, and strike from above.
        const double blow = c.strikes > 0 ? std::sin((Creature::STRIKES_FOR - c.strikes + t) / Creature::STRIKES_FOR * HALF_TURN) : 0;
        for (const int side : { -1, 1 }) {
            const double lifted = c.angry ? 1.35 + 0.08 * std::sin(age * 0.09 + side) + 0.7 * blow : 0.2 + 0.7 * leg(side > 0 ? HALF_TURN : 0);
            box(b.moved(side * 5.3, 10, 0).about_y(c.angry ? side * 0.08 : 0).about_x(lifted), ZOMBIE_ARM, 0, -5, 0);
        }
    }
    // One that has been through fire is black, taller, and has a sword instead of a bow.
    void skeleton(const Frame &f, const Creature &c, double t, bool charred = false) {
        if (charred) dye(0x4c4644);
        for (const int side : { -1, 1 }) box(f.moved(side * 2.2, 12, 0).about_x(leg(side > 0 ? 0 : HALF_TURN)), SKELETON_LEG, 0, -6, 0);
        box(f, SKELETON_HIPS, 0, 13, 0);
        box(f, SKELETON_SPINE, 0, 18, 0.4);
        box(f, SKELETON_RIBS, 0, 18.7, -0.3);
        const Frame q = f.moved(1.2, 19, 3.6).about_z(0.35);
        if (!charred) box(q, QUIVER, 0, -1, 0);
        if (!charred) box(q, QUIVER_ARROWS, 0, 4.2, 0);
        const Frame h = head_at(f, 0, 23, 0);
        box(h, SKELETON_SKULL, 0, 4, 0);
        box(h, SKELETON_JAW, 0, 0.6, -0.7);
        if (charred) {
            const double blow = c.strikes > 0 ? std::sin((Creature::STRIKES_FOR - c.strikes + t) / Creature::STRIKES_FOR * HALF_TURN) : 0;
            box(f.moved(-5, 21.5, 0).about_x(0.1 + 0.6 * leg(0)), SKELETON_ARM, 0, -5.5, 0);
            // It lifts its sword as soon as it has noticed somebody.
            const Frame arm = f.moved(5, 21.5, 0).about_x(c.angry ? 1.1 + 0.05 * std::sin(age * 0.09) + 0.9 * blow : 0.1 + 0.6 * leg(HALF_TURN));
            box(arm, SKELETON_ARM, 0, -5.5, 0);
            plain();
            const Frame hilt = arm.moved(0, -11, 0).about_x(1.2);
            box(hilt, BLADE_GRIP, 0, 0, 0);
            box(hilt, BLADE_GUARD, 0, 2.4, 0);
            box(hilt, BLADE, 0, 8.4, 0);
            return;
        }
        // The left hand holds the bow, and the right one draws it.
        const double aims = c.angry ? 1 : 0, draws = c.draws > 0 ? std::min((c.draws + t) / DRAWN, 1.0) : 0;
        const Frame left = f.moved(-5, 21.5, 0).about_y(aims * (head * 0.5 - 0.1)).about_x(aims > 0 ? 1.5 + nod : 0.1 + 0.6 * leg(0));
        const Frame right = f.moved(5, 21.5, 0).about_y(aims * (head * 0.5 + 0.75 - 0.35 * draws)).about_x(aims > 0 ? 1.45 + nod : 0.1 + 0.6 * leg(HALF_TURN));
        box(left, SKELETON_ARM, 0, -5.5, 0);
        box(right, SKELETON_ARM, 0, -5.5, 0);
        // The bow stands across the arm, with its string towards the archer.
        const Frame bow = left.moved(0, -11.4, 0).about_x(1.5707963);
        const double bent = 0.32 + 0.3 * draws, tip_y = 3 + 6 * std::cos(bent), tip_z = -6 * std::sin(bent), drawn_back = 7.5 * draws, length = std::sqrt(tip_y * tip_y + drawn_back * drawn_back);
        box(bow, BOW_GRIP, 0, 0, 0);
        for (const int end : { -1, 1 }) {
            box(bow.moved(0, end * 3, 0).about_x(-end * bent), BOW_LIMB, 0, end * 3, 0);
            box(bow.moved(0, end * tip_y / 2, tip_z - drawn_back / 2).about_x(end * std::atan2(drawn_back, tip_y)), BOW_STRING, 0, 0, 0, 0.3, length / PARTS[BOW_STRING].high, 0.3);
        }
        if (draws > 0) {
            box(bow, ARROW_SHAFT, 0, 0, tip_z - drawn_back + 5);
            box(bow, ARROW_HEAD, 0, 0, tip_z - drawn_back + 10.5, 0.8, 0.8);
        }
    }
    void spider(const Frame &f) {
        const double breath = 0.15 * std::sin(age * 0.1);
        box(f, SPIDER_CHEST, 0, 8, -2);
        box(f.moved(0, 8.4, 2).about_x(-0.14), SPIDER_BELLY, 0, 1.2 + breath, 6.5);
        const Frame h = f.moved(0, 8, -6).about_y(head * 0.6).about_x(nod * 0.6);
        box(h, SPIDER_HEAD, 0, 0, -2);
        for (const int side : { -1, 1 }) box(h.moved(side * 1.6, -1.8, -3.6).about_x(0.2 + 0.1 * std::sin(age * 0.3 + side)), SPIDER_FANG, 0, -1.4, 0);
        for (const int side : { -1, 1 }) for (int n = 0; n < 4; ++n) {
            const double phase = n * 1.5707963 + (side > 0 ? 0 : HALF_TURN), sweep = std::cos(stride * 1.5 + phase) * 0.45 * swing, lift = std::abs(std::sin(stride * 1.5 + phase)) * 0.35 * swing;
            const double along[4] = { 0.85, 0.3, -0.25, -0.8 };
            // From the body up to the knee, and from there down to the ground.
            const Frame thigh = f.moved(side * 3.6, 7.5, -4.2 + 1.9 * n).about_y(side * along[n] + sweep).about_z(side * (0.42 + lift));
            box(thigh, SPIDER_THIGH, side * 4.5, 0, 0);
            box(thigh.moved(side * 8.6, 0, 0).about_z(side * (-1.52 - lift * 0.6)), SPIDER_SHIN, side * 5, 0, 0, 1.16);
        }
    }
    // Very tall and thin, with a pale mask, and with shards of something that circle around its head. Once somebody has
    // looked into its eyes its mask splits open, and the shards spin.
    void walker(const Frame &f, const Creature &c, double t) {
        const double rage = c.angry ? 1 : std::min(c.stared / 5.0, 1.0) * 0.4, shiver = rage * 0.25 * std::sin(age * 2.9);
        for (const int side : { -1, 1 }) {
            const double step = 0.85 * leg(side > 0 ? 0 : HALF_TURN), bend = std::max(0.0, 0.7 * std::sin(stride + (side > 0 ? 0 : HALF_TURN))) * swing;
            const Frame thigh = f.moved(side * 1.8, 23, 0).about_x(step);
            box(thigh, WALKER_THIGH, 0, -5.5, 0);
            box(thigh.moved(0, -11, 0).about_x(-bend), WALKER_SHIN, 0, -6 + 0.5 * bend, 0);
        }
        const Frame b = f.moved(shiver, 23, 0).about_x(-0.05 - 0.1 * rage).about_z(0.02 * std::sin(age * 0.05));
        box(b, WALKER_BODY, 0, 6.5, 0);
        box(b.about_x(0.04 * std::sin(age * 0.06)), WALKER_MANTLE, 0, 10.4, 0.3);
        const double blow = c.strikes > 0 ? std::sin((Creature::STRIKES_FOR - c.strikes + t) / Creature::STRIKES_FOR * HALF_TURN) : 0;
        for (const int side : { -1, 1 }) {
            const Frame arm = b.moved(side * 5.2, 13, 0).about_z(side * (0.06 + 0.1 * rage)).about_x(0.05 * std::sin(age * 0.05 + side) + 0.6 * leg(side > 0 ? HALF_TURN : 0) + (c.angry ? 0.35 : 0) + 1.3 * blow);
            box(arm, WALKER_ARM, 0, -5.5, 0);
            box(arm.moved(0, -11, 0).about_x(0.18 + 0.3 * rage), WALKER_CLAW, 0, -5.5, 0);
        }
        const Frame h = head_at(b, 0, 14, 0);
        box(h, WALKER_HEAD, 0, 4, 0);
        // The mask is in two halves only when it is torn open: its lower part hangs down.
        const Frame m = h.moved(0, 4 + 0.6 * rage, -3.4);
        box(m, WALKER_MASK, 0, 0, 0);
        white = 2;
        box(m, WALKER_EYES, 0, 0.6, -0.55, 1, 1 + 0.6 * rage);
        for (int n = 0; n < 6; ++n) {
            const double around = age * (0.035 + 0.2 * rage) + n * HALF_TURN / 3;
            box(h.moved(6.4 * std::sin(around), 5 + 1.2 * std::sin(age * 0.07 + n * 1.9), 6.4 * std::cos(around)).about_y(around).about_z(0.3), WALKER_SHARD, 0, 0, 0);
        }
        white = 0;
    }
    // A fire that has found a mask, and wears pieces of the fortress around it. While it throws, they fly apart.
    void blaze(const Frame &f, const Creature &c, double t) {
        const double heat = c.volley > 0 ? 1 : c.angry ? 0.35 : 0, floats = 1.2 * std::sin(age * 0.09);
        const Frame b = f.moved(0, 15 + floats, 0).about_z(0.05 * std::sin(age * 0.07));
        white = 2; // It shines by itself.
        box(b, BLAZE_CORE, 0, 0, 0, 1 + 0.06 * std::sin(age * 0.6), 1, 1 + 0.06 * std::sin(age * 0.6));
        box(b.about_y(0.6 + age * 0.05), BLAZE_CROWN, 0, 6.6 + 0.4 * std::sin(age * 0.5), 0, 0.8 + 0.25 * heat, 1 + 0.35 * heat, 0.8 + 0.25 * heat);
        box(b.moved(0.4 * std::sin(age * 0.23), -4, 0.6).about_x(-0.2 - 0.5 * swing).about_y(age * 0.07), BLAZE_TAIL, 0, -5, 0, 1, 1 + 0.12 * std::sin(age * 0.41));
        box(b.moved(-0.5 * std::sin(age * 0.19), -11.5, 1.4).about_y(-age * 0.09), BLAZE_TAIL, 0, 0, 0, 0.55, 0.6, 0.55);
        white = 0;
        box(b.about_y(head).about_x(nod), BLAZE_MASK, 0, 1.4, -3.9);
        for (int n = 0; n < 5; ++n) {
            const double around = age * (0.05 + 0.12 * heat) + n * HALF_TURN * 0.4, off = 6.6 + 2.2 * heat;
            box(b.moved(off * std::sin(around), -1.5 + 2 * std::sin(age * 0.1 + n * 2.4), off * std::cos(around)).about_y(around).about_x(0.15 + 0.25 * heat), BLAZE_PLATE, 0, 0, 0);
        }
        (void)t;
    }
    // It wriggles from its head to its bristles.
    void silverfish(const Frame &f, const Creature &c) {
        const double quick = 0.25 + 0.9 * swing;
        const auto bend = [&](double phase) { return (0.1 + 0.35 * swing) * std::sin(age * quick - phase); };
        const Frame back = f.moved(0, 2.2, 0).about_y(bend(1.1) * 0.5);
        box(back, FISH_BACK, 0, 0, 0);
        const Frame h = back.moved(0, -0.2, -2).about_y(bend(0) + 0.5 * head);
        box(h, FISH_HEAD, 0, 0, -1.2);
        for (const int side : { -1, 1 }) box(h.moved(side * 1.4, 0.8, -2.6).about_y(side * -0.45 + 0.2 * std::sin(age * 0.3 + side)).about_x(0.25), FISH_FEELER, 0, 0, -2);
        const Frame waist = back.moved(0, -0.3, 1.8).about_y(-bend(2.2));
        box(waist, FISH_WAIST, 0, 0, 1.8);
        const Frame end = waist.moved(0, -0.3, 3.4).about_y(-bend(3.3));
        box(end, FISH_END, 0, 0, 1.4);
        for (int n = -1; n <= 1; ++n) box(end.moved(n * 0.6, 0, 2.6).about_y(n * 0.4), FISH_BRISTLE, 0, 0, 2.8);
        (void)c;
    }
    // A bud of stone that never moves. Its petals fold out, and the light within rises and looks at somebody.
    void guard(const Frame &f) {
        const double open = swing;
        const Frame g = f.about_y(-body);
        box(g, GUARD_FOOT, 0, 1, 0);
        for (int n = 0; n < 4; ++n) {
            const Frame wall = g.about_y(n * HALF_TURN / 2).moved(0, 2, -6).about_x(-0.62 * open);
            box(wall, GUARD_WALL, 0, 4, 0);
            box(wall.moved(0, 7.8, -0.4).about_x(0.86 - 1.25 * open), GUARD_FLAP, 0, 4.5, 0);
        }
        if (open < 0.02) return;
        const float shine = white;
        white = 2;
        const double up = 5.5 + 5 * open + 0.5 * open * std::sin(age * 0.12), wide = 0.75 + 0.25 * open;
        box(g, GUARD_STEM, 0, 2 + (up - 2) / 2, 0, 1, (up - 2) / 6);
        box(f.moved(0, up, 0).about_y(head).about_x(nod), GUARD_CORE, 0, 0, 0, wide, wide, wide);
        white = shine;
    }
    // A cairn that walks. Its stones rock from side to side, and drift apart before it bursts.
    void smoulder(const Frame &f, const Creature &c, double t) {
        const double heat = std::clamp((c.fuse + (c.swells ? t : c.fuse > 0 ? -t : 0)) / Creature::FUSE, 0.0, 1.0), shakes = heat * 0.5;
        const auto rocks = [&](double phase) { return 0.12 * swing * std::sin(stride * 1.2 + phase) + 0.02 * std::sin(age * 0.06 + phase); };
        const auto jolt = [&](double phase) { return shakes * std::sin(age * 2.6 + phase * 2.1); };
        white = float(heat > 0 && int(heat * heat * 14) % 2 == 1 ? 0.6 : 0);
        for (const int side : { -1, 1 }) box(f.moved(side * 2.8, 0, 2.2 * std::sin(stride + (side > 0 ? 0 : HALF_TURN)) * swing), STONE_FOOT, 0, 1.5 + std::max(0.0, 1.5 * std::cos(stride + (side > 0 ? 0 : HALF_TURN))) * swing, 0);
        const double apart = 1.6 * heat, wide = 1 + 0.18 * heat;
        const Frame one = f.moved(jolt(0), 6, jolt(1)).about_z(rocks(0));
        box(one, STONE_ONE, 0, 0, 0, wide, 1, wide);
        const Frame two = one.moved(jolt(2) + 0.4, 6 + apart, jolt(3)).about_y(0.3).about_z(rocks(1.4));
        box(two, STONE_TWO, 0, 0, 0, wide, 1, wide);
        const Frame three = two.moved(-0.5 + jolt(4), 5.1 + apart, 0.3).about_y(-0.55).about_z(rocks(2.6));
        box(three, STONE_THREE, 0, 0, 0, wide, 1, wide);
        const Frame face = f.moved(jolt(5), 22.2 + 3 * apart, jolt(6)).about_y(head * 0.8).about_x(nod * 0.5).about_z(rocks(3.8));
        box(face, STONE_FACE, 0, 0, 0, wide, 1, wide);
        box(face.moved(0.4, 3.8 + apart, 0.3).about_y(0.4), STONE_CROWN, 0, 0, 0, wide, 1, wide);
        const float flash = white;
        white = 2; // Embers shine by themselves.
        dye(heat > 0.5 ? 0xffffff : 0xffd8b8);
        box(f, EMBERS, 0, 13.5 + 1.5 * apart, 0, 0.9 + 0.7 * heat, 0.9 + 0.22 * heat, 0.9 + 0.7 * heat);
        plain();
        white = flash;
    }

    static constexpr uint32_t WOOL[16] = { 0xf4f1ea, 0xe8822a, 0xb84cb0, 0x5fb0dc, 0xf0c636, 0x7cc02c, 0xeb9db2, 0x565c60, 0xa5a59d, 0x1f8f98, 0x7a3cab, 0x3b47a6, 0x7b5030, 0x5a7a22, 0xa8302a, 0x2a2a30 };
    double body = 0, head = 0, nod = 0, stride = 0, swing = 0, age = 0, size = 1;
    bool young = false;
    float red = 0, white = 0, sun = 60, lamp = 0, tint[3]{ 1, 1, 1 };
};
} // namespace cairn
