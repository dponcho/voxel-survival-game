#pragma once
#include "creatures.h"

namespace cairn {
// What flies through the air until it hits something: arrows, the fire of blazes, and snowballs, eggs and
// ender pearls that somebody has thrown. By the rules of Java Edition arrows stay where they get stuck, and
// whoever shot them can take them back. Eyes of ender fly through everything, towards the nearest stronghold,
// and come to their end after four seconds. Sparks of city guards follow the player from axis to axis, around
// corners, and let go of the ground whom they hit. Time counts in ticks, 20 in a second.

// Nobody can hold a spark, so it has no number among the things.
constexpr uint16_t SPARK = 0xFFF0;

class Shots {
public:
    using Stage = Creatures::Stage;
    struct Shot {
        uint16_t item;           // ARROW, FIRE_CHARGE, SNOWBALL, EGG, ENDER_PEARL, EYE_OF_ENDER or SPARK.
        double x, y, z;
        double speed[3];         // In blocks per tick.
        float points;            // What it costs for every block per tick.
        bool critical;           // It hits harder, by chance.
        bool by_player;
        uint32_t shooter;        // The creature that shot it, or 0.
        uint32_t number;
        bool stuck = false;
        uint16_t in = AIR;       // The block that it is stuck in, and where that is.
        int cell[3]{};
        int age = 0;             // Since it began to fly, or since it got stuck.
        float yaw = 0, pitch = 0; // Which way it points.
        uint8_t sun = 15, lamp = 0; // How light it is there,
        bool is_lit = false;        // once somebody has looked.
        double before[3]{};
        double drive[3]{};       // Fire gets faster by this in every tick, and a spark takes on this speed.
        int axis = -1, goes = 0; // The axis along which a spark flies, or -1, and for how many more ticks.
        double aim[3]{};         // Where an eye of ender is heading for,
        bool lasts = false;      // and whether it is still whole when it comes down.
    };
    static constexpr size_t MOST = 128; // The oldest disappears for a new one.
    static constexpr int LASTS = 1200, LEAVES_SHOOTER = 5, EYE_LASTS = 80;
    static constexpr float THROWN = 1.5f; // The speed of what is thrown by hand.

    Shot &add(uint16_t item, const double (&from)[3], const double (&speed)[3], float points, bool critical, bool by_player, uint32_t shooter) {
        if (all.size() >= MOST) all.erase(std::max_element(all.begin(), all.end(), [](const Shot &a, const Shot &b) { return a.age < b.age; }));
        Shot shot{ item, from[0], from[1], from[2], { speed[0], speed[1], speed[2] }, points, critical, by_player, shooter, ++counted };
        for (int a = 0; a < 3; ++a) shot.before[a] = from[a];
        point(shot);
        all.push_back(shot);
        return all.back();
    }
    // The same towards somewhere, not quite straight. "scatter" is how badly it is aimed.
    Shot &shoot(uint16_t item, const double (&from)[3], const double (&way)[3], double speed, double scatter, float points, bool critical, bool by_player, uint32_t shooter, Dice &dice) {
        const double length = std::max(std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]), 1e-6);
        double go[3];
        // The sum of a few dice is spread like the errors in Java Edition.
        for (int a = 0; a < 3; ++a) go[a] = (way[a] / length + (dice.roll(1001) + dice.roll(1001) - 1000) / 1000.0 * 0.0172275 * scatter) * speed;
        return add(item, from, go, points, critical, by_player, shooter);
    }

    // Fire that a blaze throws. It starts slowly.
    Shot &spit(const double (&from)[3], const double (&way)[3], uint32_t shooter) {
        const double length = std::max(std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]), 1e-6);
        Shot &shot = add(FIRE_CHARGE, from, { 0, 0, 0 }, 0, false, false, shooter);
        for (int a = 0; a < 3; ++a) shot.drive[a] = way[a] / length * 0.1;
        return shot;
    }
    // What a creature shoots: fire if it is a blaze, a spark if it is a city guard, and otherwise an arrow.
    void shoot_by(const Creature &c, const double (&way)[3], int difficulty, Dice &dice) {
        if (c.species == CITY_GUARD) { add(SPARK, { std::floor(c.x) + 0.5, std::floor(c.y) + 0.5, std::floor(c.z) + 0.5 }, { 0, 0, 0 }, 0, false, false, c.number).axis = 1; return; }
        if (c.species == BLAZE) { spit({ c.x, c.y + c.high() / 2 + 0.5, c.z }, way, c.number); return; }
        shoot(ARROW, { c.x, c.y + c.eyes() - 0.1, c.z }, way, 1.6, 14 - 4 * difficulty, ARROW_POINTS + 0.11f * float(difficulty), false, false, c.number, dice);
    }
    // An eye that somebody lets go. From far away it only shows the way.
    Shot &send(const double (&from)[3], const double (&to)[3], Dice &dice) {
        Shot &shot = add(EYE_OF_ENDER, from, { 0, 0, 0 }, 0, false, true, 0);
        const double x = to[0] - from[0], z = to[2] - from[2], far_off = std::sqrt(x * x + z * z);
        const bool is_far = far_off > 12;
        shot.aim[0] = is_far ? from[0] + x / far_off * 12 : to[0];
        shot.aim[1] = is_far ? from[1] + 8 : to[1];
        shot.aim[2] = is_far ? from[2] + z / far_off * 12 : to[2];
        shot.lasts = dice.roll(5) > 0;
        return shot;
    }

    void tick(Stage &s, Creatures &creatures) {
        for (size_t i = 0; i < all.size();) {
            if (live(s, creatures, all[i])) ++i;
            else { all[i] = all.back(); all.pop_back(); }
        }
    }
    // Arrows that the player can take from a box, and the end of one that they have taken.
    template <class Give>
    void find(const Box &box, Give &&give) const {
        for (const Shot &shot : all) if (shot.stuck && shot.by_player && shot.item == ARROW && shot.age > 7 && overlap(box, { { shot.x - 0.25, shot.y - 0.25, shot.z - 0.25 }, { shot.x + 0.25, shot.y + 0.25, shot.z + 0.25 } })) give(shot);
    }
    // Whoever hits a spark puts it out. "way" leads from their eyes as far as they reach, or to what they would hit
    // otherwise. Returns whether there was one.
    bool put_out(Stage &s, const double (&from)[3], const double (&way)[3]) {
        size_t best = all.size();
        double first = 1;
        int side = 0;
        for (size_t n = 0; n < all.size(); ++n) {
            const Shot &shot = all[n];
            if (shot.item != SPARK) continue;
            const double share = enters({ { shot.x - 0.35, shot.y - 0.35, shot.z - 0.35 }, { shot.x + 0.35, shot.y + 0.35, shot.z + 0.35 } }, from, way, side);
            if (share <= first) { first = share; best = n; }
        }
        if (best == all.size()) return false;
        fade(s, all[best].x, all[best].y, all[best].z, true);
        all.erase(all.begin() + long(best));
        return true;
    }
    void take(uint32_t number) { all.erase(std::remove_if(all.begin(), all.end(), [number](const Shot &shot) { return shot.number == number; }), all.end()); }

    std::vector<Shot> all;
    // Chickens can come out of eggs, and whoever has thrown a pearl is where it has landed. Whoever looks
    // after the world sees to that.
    std::vector<std::array<double, 3>> hatched, landed;

private:
    static void point(Shot &shot) {
        const double flat = std::sqrt(shot.speed[0] * shot.speed[0] + shot.speed[2] * shot.speed[2]);
        shot.yaw = towards(shot.speed[0], shot.speed[2]);
        shot.pitch = float(std::atan2(shot.speed[1], flat));
    }
    // False once it is gone.
    bool live(Stage &s, Creatures &creatures, Shot &shot) {
        const auto get = [&s](int i, int j, int k) { return s.ground.get(i, j, k); };
        shot.before[0] = shot.x;
        shot.before[1] = shot.y;
        shot.before[2] = shot.z;
        const uint16_t here = get(int(std::floor(shot.x)), int(std::floor(shot.y)), int(std::floor(shot.z)));
        if (here == Physics::Ground::UNKNOWN) return true;
        if (++shot.age > LASTS || shot.y < s.bottom - VOID_BEGINS) return false;
        if (shot.item == EYE_OF_ENDER) return seek(s, shot);
        const bool is_spark = shot.item == SPARK;
        if (is_spark) {
            if (s.difficulty == PEACEFUL) return false;
            if (shot.goes <= 0) turn(s, shot);
            if (s.player.is_there && s.player.is_prey) for (int a = 0; a < 3; ++a) {
                shot.drive[a] = std::clamp(shot.drive[a] * 1.025, -1.0, 1.0);
                shot.speed[a] += (shot.drive[a] - shot.speed[a]) * 0.2;
            } else shot.speed[1] -= 0.04; // Nobody is left whom it could follow.
        }
        if (shot.stuck) {
            if (get(shot.cell[0], shot.cell[1], shot.cell[2]) == shot.in) return true;
            // What it was stuck in is gone, so it falls.
            shot.stuck = false;
            shot.critical = false;
            for (double &speed : shot.speed) speed *= 0.2 * s.dice.roll(100) / 100.0;
        }
        const double from[3] = { shot.x, shot.y, shot.z }, way[3] = { shot.speed[0], shot.speed[1], shot.speed[2] };
        Meeting wall = first_solid(get, from, way);
        if (wall.happens() && wall.block == Physics::Ground::UNKNOWN) return true;
        double first = std::min(wall.share, 1.0);
        Creature *hit = nullptr;
        int side = 0;
        const auto meets = [&](Box box) {
            for (int a = 0; a < 3; ++a) { box.from[a] -= 0.3; box.to[a] += 0.3; }
            const double share = enters(box, from, way, side);
            if (share > first) return false;
            first = share;
            return true;
        };
        for (Creature &c : creatures.all) if (c.dying == 0 && (c.number != shot.shooter || (shot.age > LEAVES_SHOOTER && !is_spark)) && std::abs(c.x - shot.x) < 6 && std::abs(c.z - shot.z) < 6 && meets(c.box())) hit = &c;
        const double fast = std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
        const bool burns = shot.item == FIRE_CHARGE;
        float points = shot.item == ARROW ? std::ceil(float(fast) * shot.points) : burns ? 5.0f : is_spark ? 4.0f : 0.0f;
        if (shot.critical) points += float(s.dice.roll(int(points / 2) + 2));
        if (s.player.is_there && s.player.is_prey && (!shot.by_player || shot.age > LEAVES_SHOOTER) && meets(s.player.box())) {
            const double at[3] = { shot.x, shot.y, shot.z };
            const bool blocked = s.player.shields(at);
            if (points > 0 || !blocked) s.attacks.push_back({ burns ? Harm::FIREBALL : is_spark ? Harm::SPARK : Harm::ARROW, points, { shot.x, shot.y, shot.z }, { fast > 0 ? way[0] / fast * SHOVE : 0, SHOVE, fast > 0 ? way[2] / fast * SHOVE : 0 }, blocked, 0, 0, burns && !blocked ? 100 : 0, is_spark && !blocked ? Life::LONGEST_LIFT : 0 });
            if (blocked && shot.item == ARROW) return bounce(shot);
            if (points > 0) sticks(s, shot);
            return splash(s, shot, first, way);
        }
        if (hit != nullptr) {
            // A hit throws it away from whoever shot.
            const double back[3] = { shot.x - way[0] * 4, shot.y, shot.z - way[2] * 4 };
            if (shot.item == SNOWBALL && hit->species == BLAZE) points = 3;
            if (burns && !is_fireproof(hit->species)) hit->burns = std::max(hit->burns, 100);
            if (!creatures.hurt(s, *hit, burns ? Harm::FIREBALL : is_spark ? Harm::SPARK : Harm::ARROW, points, back, shot.by_player) && shot.item == ARROW) return bounce(shot);
            sticks(s, shot);
            return splash(s, shot, first, way);
        }
        if (wall.happens()) {
            // Fire sets the free cell before a wall on fire.
            if (burns) { const int out = wall.side & 1 ? -1 : 1, axis = wall.side / 2; s.ignite(wall.cell[0] + (axis == 0 ? out : 0), wall.cell[1] + (axis == 1 ? out : 0), wall.cell[2] + (axis == 2 ? out : 0)); }
            if (shot.item != ARROW) return splash(s, shot, wall.share, way);
            const double back = std::max(wall.share - 0.05 / std::max(fast, 0.05), 0.0);
            shot.x += way[0] * back;
            shot.y += way[1] * back;
            shot.z += way[2] * back;
            shot.stuck = true;
            shot.is_lit = false;
            shot.critical = false;
            shot.age = 0;
            shot.in = wall.block;
            for (int a = 0; a < 3; ++a) { shot.cell[a] = wall.cell[a]; shot.speed[a] = way[a] * back; }
            sticks(s, shot);
            return true;
        }
        shot.x += way[0];
        shot.y += way[1];
        shot.z += way[2];
        if (is_spark) {
            s.chips.mote(shot.x - way[0], shot.y - way[1], shot.z - way[2], s.dice);
            const int now[3] = { int(std::floor(shot.x)), int(std::floor(shot.y)), int(std::floor(shot.z)) }, goal[3] = { int(std::floor(s.player.x)), int(std::floor(s.player.y)), int(std::floor(s.player.z)) };
            // It turns where something is in its way, and where it is as far along its axis as the player.
            if (--shot.goes > 0 && shot.axis >= 0) {
                int next[3] = { now[0], now[1], now[2] };
                next[shot.axis] += shot.drive[shot.axis] > 0 ? 1 : -1;
                if (now[shot.axis] == goal[shot.axis] || !is_free(get(next[0], next[1], next[2]))) turn(s, shot);
            }
            return true;
        }
        if (shot.critical) for (int n = 0; n < 2; ++n) s.chips.speck(Chips::SPARK, shot.x - way[0] * n / 2, shot.y - way[1] * n / 2, shot.z - way[2] * n / 2, 0, 0, 0, 0.05f, 8, 0.002f, 0.9f);
        if (burns) {
            const double drag = is_water(here) ? 0.8 : 0.95;
            for (int a = 0; a < 3; ++a) shot.speed[a] = (shot.speed[a] + shot.drive[a]) * drag;
            if (shot.age % 2 == 0) s.chips.smoke(shot.x, shot.y, shot.z, 0.1, 0.1, 1, 15, 15, s.dice);
            point(shot);
            return true;
        }
        const double drag = is_water(here) ? (shot.item == ARROW ? 0.6 : 0.8) : 0.99;
        for (double &speed : shot.speed) speed *= drag;
        shot.speed[1] -= shot.item == ARROW ? 0.05 : 0.03;
        point(shot);
        return true;
    }
    static void sticks(Stage &s, const Shot &shot) { if (shot.item == ARROW) s.noises.note(Noise::STICKS, shot.in, shot.x, shot.y, shot.z); }
    static bool bounce(Shot &shot) {
        for (double &speed : shot.speed) speed *= -0.1;
        shot.critical = false;
        return true;
    }
    // It is used up. Snowballs and eggs fall to pieces, and out of one egg in eight comes a chick.
    bool splash(Stage &s, const Shot &shot, double share, const double (&way)[3]) {
        if (shot.item == ARROW) return false;
        if (shot.item == ENDER_PEARL && shot.by_player) landed.push_back({ shot.x, shot.y, shot.z }); // Not where the wall is.
        const double x = shot.x + way[0] * share, y = shot.y + way[1] * share, z = shot.z + way[2] * share;
        if (shot.item == FIRE_CHARGE) { for (int n = 0; n < 6; ++n) s.chips.flicker(x, y, z, s.dice); return false; }
        if (shot.item == SPARK) { fade(s, x, y, z, false); return false; }
        if (shot.item == ENDER_PEARL) for (int n = 0; n < 24; ++n) s.chips.mote(x, y, z, s.dice);
        else for (int n = 0; n < 8; ++n) s.chips.crumb(shot.item, x, y, z, (s.dice.roll(201) - 100) / 1000.0, s.dice.roll(150) / 1000.0, (s.dice.roll(201) - 100) / 1000.0, Chips::Look(), s.dice);
        if (shot.item == EGG && s.dice.roll(8) == 0) for (int chicks = s.dice.roll(32) == 0 ? 4 : 1; chicks > 0; --chicks) hatched.push_back({ x, y, z });
        return false;
    }
    static bool is_free(uint16_t block) { return block != Physics::Ground::UNKNOWN && !is_solid(block) && liquid_in(block) == Liquid::NONE; }
    static void fade(Stage &s, double x, double y, double z, bool by_hand) {
        for (int n = 0; n < 12; ++n) s.chips.mote(x, y, z, s.dice);
        s.noises.note(Noise::FADES, SPARK, x, y, z, by_hand ? 1.0f : 0.0f);
    }
    // Where a spark flies next: along another axis that brings it nearer to the middle of the player, if there is
    // nothing in the way. Two blocks from them it goes straight on.
    static void turn(Stage &s, Shot &shot) {
        const double goal[3] = { std::floor(s.player.x) + 0.5, s.player.y + s.player.high / 2, std::floor(s.player.z) + 0.5 }, at[3] = { shot.x, shot.y, shot.z };
        double way[3] = { goal[0] - at[0], goal[1] - at[1], goal[2] - at[2] };
        const int before = shot.axis;
        shot.axis = -1;
        if (way[0] * way[0] + way[1] * way[1] + way[2] * way[2] >= 4) {
            const int here[3] = { int(std::floor(at[0])), int(std::floor(at[1])), int(std::floor(at[2])) };
            const auto leads_on = [&](int axis, int side) {
                int next[3] = { here[0], here[1], here[2] };
                next[axis] += side;
                return is_free(s.ground.get(next[0], next[1], next[2]));
            };
            int good[3], count = 0;
            for (int a = 0; a < 3; ++a) if (a != before && int(std::floor(goal[a])) != here[a] && leads_on(a, goal[a] > at[a] ? 1 : -1)) good[count++] = a;
            int axis, side;
            if (count > 0) {
                axis = good[s.dice.roll(count)];
                side = goal[axis] > at[axis] ? 1 : -1;
            } else {
                axis = s.dice.roll(3);
                side = s.dice.roll(2) * 2 - 1;
                for (int n = 0; n < 5 && !leads_on(axis, side); ++n) { axis = s.dice.roll(3); side = s.dice.roll(2) * 2 - 1; }
            }
            shot.axis = axis;
            for (int a = 0; a < 3; ++a) way[a] = a == axis ? side : 0;
        }
        const double length = std::max(std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]), 1e-6);
        for (int a = 0; a < 3; ++a) shot.drive[a] = way[a] / length * 0.15;
        shot.goes = 10 + 10 * s.dice.roll(5);
    }
    // An eye of ender goes on its way. It rises, slowly at first, until it is above where it is heading for.
    static bool seek(Stage &s, Shot &shot) {
        shot.x += shot.speed[0];
        shot.y += shot.speed[1];
        shot.z += shot.speed[2];
        const double x = shot.aim[0] - shot.x, z = shot.aim[2] - shot.z, left = std::sqrt(x * x + z * z);
        double flat = std::sqrt(shot.speed[0] * shot.speed[0] + shot.speed[2] * shot.speed[2]), up = shot.speed[1];
        flat += (left - flat) * 0.0025;
        if (left < 1) { flat *= 0.8; up *= 0.8; }
        shot.speed[0] = left > 1e-6 ? x / left * flat : 0;
        shot.speed[1] = up + ((shot.y < shot.aim[1] ? 1 : -1) - up) * 0.015;
        shot.speed[2] = left > 1e-6 ? z / left * flat : 0;
        s.chips.mote(shot.x, shot.y, shot.z, s.dice);
        if (shot.age <= EYE_LASTS) return true;
        s.noises.note(Noise::SHATTERS, shot.item, shot.x, shot.y, shot.z);
        if (shot.lasts) s.drops.add({ EYE_OF_ENDER, 1, 0 }, shot.x, shot.y, shot.z, 0, 0.1, 0, Drops::POPS);
        else for (int n = 0; n < 16; ++n) s.chips.mote(shot.x, shot.y, shot.z, s.dice);
        return false;
    }
    uint32_t counted = 0;
};
} // namespace cairn
