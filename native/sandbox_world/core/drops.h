#pragma once
#include "items.h"
#include "liquids.h"
#include "physics.h"
#include "touch.h"
#include <vector>

namespace cairn {
// Things that lie around: what is left of broken blocks, and what the player throws away.
// By the rules of Java Edition they fall and slide, float on water and drift with it, join
// others of their kind, burn in lava, come to an end at a cactus, and disappear after five
// minutes. What lies where nothing is loaded waits, and does not get older. Time counts in
// ticks, 20 in a second.
class Drops {
public:
    using Ground = Physics::Ground;
    struct Drop {
        Stack what;
        double x, y, z;             // The middle of its lower side.
        double speed[3]{};          // In blocks per tick.
        int age = 0, wait = 0;      // How long until somebody can pick it up.
        uint32_t number = 0;        // Tells it from the others.
        double before[3]{};         // Where it was a tick ago.
        bool grounded = false;
        int heat = 0, light_age = 0;
        uint8_t sun = 15, lamp = 0; // How light it is there.
    };
    static constexpr size_t MOST = 1024; // When there are more, the oldest disappears first.
    static constexpr int LASTS = 6000, POPS = 10, THROWN = 40;
    static constexpr double WIDE = 0.25;

    Drop &add(const Stack &what, double x, double y, double z, double speed_x, double speed_y, double speed_z, int wait) {
        if (all.size() >= MOST) all.erase(std::max_element(all.begin(), all.end(), [](const Drop &a, const Drop &b) { return a.age < b.age; }));
        Drop d;
        d.what = what;
        d.x = d.before[0] = x;
        d.y = d.before[1] = y;
        d.z = d.before[2] = z;
        d.speed[0] = speed_x;
        d.speed[1] = speed_y;
        d.speed[2] = speed_z;
        d.wait = wait;
        d.number = ++counted;
        all.push_back(d);
        return all.back();
    }
    // Pops out of the middle of a block.
    void pop(const Stack &what, int x, int y, int z, Dice &dice) {
        const auto about = [&dice](double middle, double reach) { return middle + reach * (dice.roll(2001) - 1000) / 1000.0; };
        for (Stack left = what; left.count > 0;) {
            Stack part = left;
            part.count = std::min(left.count, stack_size(left.item));
            left.count -= part.count;
            add(part, x + about(0.5, 0.25), y + about(0.375, 0.25), z + about(0.5, 0.25), about(0, 0.1), 0.2, about(0, 0.1), POPS);
        }
    }

    void tick(Ground &ground, int bottom) {
        for (size_t i = 0; i < all.size();) {
            if (live(ground, all[i], bottom)) ++i;
            else { all[i] = all.back(); all.pop_back(); }
        }
        for (size_t i = 0; i < all.size(); ++i) if (all[i].age % (moved_on(all[i]) ? 2 : 40) == 0) join(all[i]);
        all.erase(std::remove_if(all.begin(), all.end(), [](const Drop &d) { return d.what.count == 0; }), all.end());
    }
    Drop *find(uint32_t number) {
        const auto found = std::find_if(all.begin(), all.end(), [number](const Drop &d) { return d.number == number; });
        return found == all.end() ? nullptr : &*found;
    }
    // Somebody picks up so many of these.
    void take(uint32_t number, int count) {
        Drop *d = find(number);
        if (d == nullptr) return;
        d->what.count -= count;
        if (d->what.count <= 0) all.erase(all.begin() + (d - all.data()));
    }
    // Whether it was in another cell a tick ago.
    static bool moved_on(const Drop &d) {
        return std::floor(d.x) != std::floor(d.before[0]) || std::floor(d.y) != std::floor(d.before[1]) || std::floor(d.z) != std::floor(d.before[2]);
    }
    static Box box_around(const Drop &d) { return { { d.x - WIDE / 2, d.y, d.z - WIDE / 2 }, { d.x + WIDE / 2, d.y + WIDE, d.z + WIDE / 2 } }; }

    std::vector<Drop> all;

private:
    // Whether it lies on a cactus or has got into its cell, which is a little wider than the cactus.
    template <class Get>
    static bool at_cactus(const Get &get, const Drop &d) {
        const Box b = box_around(d), spines = box_of(CACTUS);
        for (int z = int(std::floor(b.from[2])); z <= int(std::floor(b.to[2])); ++z) for (int x = int(std::floor(b.from[0])); x <= int(std::floor(b.to[0])); ++x)
            for (int y = int(std::floor(b.from[1] - 0.02)); y <= int(std::floor(b.to[1])); ++y) {
                if (get(x, y, z) != CACTUS) continue;
                if (b.from[1] < y + 1 || (b.to[0] > x + spines.from[0] && b.from[0] < x + spines.to[0] && b.to[2] > z + spines.from[2] && b.from[2] < z + spines.to[2])) return true;
            }
        return false;
    }
    // False once it is gone.
    static bool live(Ground &ground, Drop &d, int bottom) {
        const int x = int(std::floor(d.x)), y = int(std::floor(d.y)), z = int(std::floor(d.z));
        const uint16_t here = ground.get(x, y, z);
        d.before[0] = d.x;
        d.before[1] = d.y;
        d.before[2] = d.z;
        if (here == Ground::UNKNOWN) return true;
        if (++d.age >= LASTS || d.y < bottom - 64) return false;
        d.wait = std::max(0, d.wait - 1);
        const auto get = [&ground](int i, int j, int k) { const uint16_t b = ground.get(i, j, k); return b == Ground::UNKNOWN ? uint16_t(BEDROCK) : b; };

        const Liquid liquid = liquid_in(here);
        double deep = liquid == Liquid::NONE ? 0 : y + height_in(get, x, y, z, liquid) - d.y;
        if (const int head = int(std::floor(d.y + WIDE)); deep > 0 && head > y && liquid_in(ground.get(x, head, z)) == liquid) deep = head + height_in(get, x, head, z, liquid) - d.y;
        const bool burns = liquid == Liquid::LAVA || here == FIRE || here == SOUL_FIRE;
        if (burns || at_cactus(get, d)) { if (++d.heat > (burns ? 10 : 5)) return false; }
        else d.heat = 0;
        if (deep > 0) {
            float way_x, way_z;
            current(get, x, y, z, way_x, way_z);
            const double push = liquid == Liquid::WATER ? 0.014 : 0.0024;
            d.speed[0] += way_x * push;
            d.speed[2] += way_z * push;
        }
        if (deep > 0.1) { // It drifts, and rises slowly.
            const double drag = liquid == Liquid::WATER ? 0.99 : 0.95;
            d.speed[0] *= drag;
            d.speed[1] += d.speed[1] < 0.06 ? 0.0005 : 0;
            d.speed[2] *= drag;
        } else d.speed[1] -= 0.04;

        if (is_cube(here)) { squeeze(ground, d, x, y, z); return true; }
        double way[3] = { d.speed[0], d.speed[1], d.speed[2] };
        slide(get, box_around(d), way);
        d.x += way[0];
        d.y += way[1];
        d.z += way[2];
        d.grounded = d.speed[1] < 0 && way[1] > d.speed[1] + 1e-9;
        for (int a = 0; a < 3; ++a) if (std::abs(way[a] - d.speed[a]) > 1e-9) d.speed[a] = 0;
        double grip = 0.98;
        if (d.grounded) {
            const uint16_t below = get(int(std::floor(d.x)), int(std::floor(d.y - 0.01)), int(std::floor(d.z)));
            grip *= below == ICE || below == PACKED_ICE ? 0.98 : below == BLUE_ICE ? 0.989 : 0.6;
        }
        d.speed[0] *= grip;
        d.speed[1] *= 0.98;
        d.speed[2] *= grip;
        return true;
    }
    // Somebody built a block where it lies. It comes out at the nearest free side, or on top.
    static void squeeze(Ground &ground, Drop &d, int x, int y, int z) {
        constexpr int WAYS[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
        int best = -1;
        double least = 2;
        for (int way = 0; way < 4; ++way) {
            if (is_cube(ground.get(x + WAYS[way][0], y, z + WAYS[way][1]))) continue;
            const double inside = WAYS[way][0] != 0 ? d.x - x : d.z - z, left = WAYS[way][0] + WAYS[way][1] < 0 ? inside : 1 - inside;
            if (left < least) { least = left; best = way; }
        }
        d.speed[0] = d.speed[1] = d.speed[2] = 0;
        if (best < 0) d.y = std::min(d.y + 0.2, y + 1.0);
        else {
            d.speed[0] = 0.2 * WAYS[best][0];
            d.speed[2] = 0.2 * WAYS[best][1];
            d.x += d.speed[0];
            d.z += d.speed[2];
        }
    }
    // The smaller of two heaps goes to the larger one.
    void join(Drop &d) {
        const int most = stack_size(d.what.item);
        if (d.what.count == 0 || d.what.count >= most) return;
        for (Drop &other : all) {
            if (&other == &d || other.what.item != d.what.item || other.what.count == 0 || other.what.count + d.what.count > most) continue;
            if (std::abs(other.x - d.x) >= WIDE + 0.5 || std::abs(other.z - d.z) >= WIDE + 0.5 || std::abs(other.y - d.y) >= WIDE) continue;
            Drop &goes = other.what.count > d.what.count ? d : other, &stays = &goes == &d ? other : d;
            stays.what.count += goes.what.count;
            stays.age = std::min(stays.age, goes.age);
            stays.wait = std::max(stays.wait, goes.wait);
            goes.what.count = 0;
            if (&goes == &d) return;
        }
    }
    uint32_t counted = 0;
};
} // namespace cairn
