#pragma once
#include "creatures.h"

namespace cairn {
// What flies through the air until it hits something: arrows, and snowballs and eggs that
// somebody has thrown. By the rules of Java Edition arrows stay where they get stuck, and
// whoever shot them can take them back. Time counts in ticks, 20 in a second.
class Shots {
public:
    using Stage = Creatures::Stage;
    struct Shot {
        uint16_t item;           // ARROW, SNOWBALL or EGG.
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
    };
    static constexpr size_t MOST = 128; // The oldest disappears for a new one.
    static constexpr int LASTS = 1200, LEAVES_SHOOTER = 5;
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
    void take(uint32_t number) { all.erase(std::remove_if(all.begin(), all.end(), [number](const Shot &shot) { return shot.number == number; }), all.end()); }

    std::vector<Shot> all;
    // Chickens can come out of eggs. Whoever looks after the world lets them.
    std::vector<std::array<double, 3>> hatched;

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
        for (Creature &c : creatures.all) if (c.dying == 0 && (c.number != shot.shooter || shot.age > LEAVES_SHOOTER) && std::abs(c.x - shot.x) < 6 && std::abs(c.z - shot.z) < 6 && meets(c.box())) hit = &c;
        const double fast = std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
        float points = shot.item == ARROW ? std::ceil(float(fast) * shot.points) : 0;
        if (shot.critical) points += float(s.dice.roll(int(points / 2) + 2));
        if (s.player.is_there && s.player.is_prey && (!shot.by_player || shot.age > LEAVES_SHOOTER) && meets(s.player.box())) {
            const double at[3] = { shot.x, shot.y, shot.z };
            const bool blocked = s.player.shields(at);
            if (points > 0 || !blocked) s.attacks.push_back({ Harm::ARROW, points, { shot.x, shot.y, shot.z }, { fast > 0 ? way[0] / fast * SHOVE : 0, SHOVE, fast > 0 ? way[2] / fast * SHOVE : 0 }, blocked });
            if (blocked && shot.item == ARROW) return bounce(shot);
            if (points > 0) sticks(s, shot);
            return splash(s, shot, first, way);
        }
        if (hit != nullptr) {
            // A hit throws it away from whoever shot.
            const double back[3] = { shot.x - way[0] * 4, shot.y, shot.z - way[2] * 4 };
            if (!creatures.hurt(s, *hit, Harm::ARROW, points, back, shot.by_player) && shot.item == ARROW) return bounce(shot);
            sticks(s, shot);
            return splash(s, shot, first, way);
        }
        if (wall.happens()) {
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
        if (shot.critical) for (int n = 0; n < 2; ++n) s.chips.speck(Chips::SPARK, shot.x - way[0] * n / 2, shot.y - way[1] * n / 2, shot.z - way[2] * n / 2, 0, 0, 0, 0.05f, 8, 0.002f, 0.9f);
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
        const double x = shot.x + way[0] * share, y = shot.y + way[1] * share, z = shot.z + way[2] * share;
        for (int n = 0; n < 8; ++n) s.chips.crumb(shot.item, x, y, z, (s.dice.roll(201) - 100) / 1000.0, s.dice.roll(150) / 1000.0, (s.dice.roll(201) - 100) / 1000.0, Chips::Look(), s.dice);
        if (shot.item == EGG && s.dice.roll(8) == 0) for (int chicks = s.dice.roll(32) == 0 ? 4 : 1; chicks > 0; --chicks) hatched.push_back({ x, y, z });
        return false;
    }
    uint32_t counted = 0;
};
} // namespace cairn
