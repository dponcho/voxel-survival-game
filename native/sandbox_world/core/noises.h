#pragma once
#include "blocks.h"
#include "items.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cairn {
// What can be heard of the world, apart from the player's own doings. The rules note it down
// when it happens, and the game takes the notes and plays something for them. How loud and how
// high that is gets decided there (see game/scripts/ears.gd).
enum class Noise : uint8_t {
    SAYS,    // A creature moans, moos or rattles.
    HURTS,
    DIES,
    STEPS,   // It sets a foot down on a block.
    SHOOTS,
    HISSES,  // A smoulder is about to burst.
    LAYS,    // An egg.
    FALLS,   // A creature lands so hard that it hurts. "strength" is how many points.
    SPLASHES, // It gets into water, from 0 for gently to 1.
    GOES_OUT, // The flames on it.
    BREAKS,  // A block has lost its hold or was eaten.
    STICKS,  // An arrow has hit something.
    BURSTS,  // An explosion with this power.
    FIZZES,  // Lava has met water.
    POPS,    // A bubble in lava.
    SWINGS,  // Somebody opens a door, or shuts it: "strength" is 1 or 0.
    SCREAMS, // An ender walker has noticed that somebody stares at it.
    VANISHES, // It is somewhere else from now on. This is where it was, and then where it is.
    SHATTERS, // An eye of ender has come to its end.
    OPENS,   // A city guard looks out of its shell,
    SHUTS,   // and is back in it.
    FADES,   // A spark has hit something, or somebody has put it out: "strength" is 1 then.
    COUNT
};
struct Noises {
    struct Note {
        Noise what;
        uint16_t kind;  // The number of the species or of the block that makes the noise,
        uint16_t onto;  // and the block that it steps on.
        bool young;
        double x, y, z;
        float strength;
    };
    static constexpr size_t MOST = 64; // Nobody could tell more of them apart.
    std::vector<Note> all;
    Dice dice{ 5 }; // Its own, so that noises never change what happens.

    void note(Noise what, uint16_t kind, double x, double y, double z, float strength = 1, bool young = false, uint16_t onto = AIR) {
        if (all.size() < MOST) all.push_back({ what, kind, onto, young, x, y, z, strength });
    }
};

// What murmurs around somebody all the time: water that runs, open lava and fire. Looks at a
// few slices of the land around them in every tick, and is around once in a quarter of a second.
class Murmurs {
public:
    enum Kind { WATER_RUNS, LAVA_BOILS, FIRE_BURNS, PORTAL_HUMS, KINDS };
    static constexpr int WIDE = 12, HIGH = 8, SLICES = 5; // It reaches so many blocks to the sides, up and down.
    struct Murmur { float loud = 0; double x = 0, y = 0, z = 0; }; // From 0 to 1, and the middle of where it comes from.

    // "get" gives the block at a place, and AIR where nothing is loaded. Somebody has their ears here.
    template <class Get>
    void listen(const Get &get, double x, double y, double z, Noises &noises) {
        if (slice > WIDE) begin(x, y, z);
        for (int n = 0; n < SLICES && slice <= WIDE; ++n, ++slice) for (int k = -WIDE; k <= WIDE; ++k) for (int j = -HIGH; j <= HIGH; ++j) {
            const int at[3] = { middle[0] + slice, middle[1] + j, middle[2] + k };
            const uint16_t block = get(at[0], at[1], at[2]);
            Kind kind = KINDS;
            if (block == FIRE || block == SOUL_FIRE) kind = FIRE_BURNS;
            else if (is_portal(block) || is_pool(block)) kind = PORTAL_HUMS;
            else if (liquid_in(block) == Liquid::WATER && !is_source(block)) kind = WATER_RUNS;
            else if (liquid_in(block) == Liquid::LAVA && get(at[0], at[1] + 1, at[2]) == AIR) kind = LAVA_BOILS;
            if (kind == KINDS) continue;
            if (is_portal(block) && films.size() < 32) films.push_back({ { at[0], at[1], at[2] } });
            const double a = at[0] + 0.5 - x, b = at[1] + 0.5 - y, c = at[2] + 0.5 - z, close = 1 - std::sqrt(a * a + b * b + c * c) / (WIDE + 1);
            if (close <= 0) continue;
            const double weight = close * close;
            Sum &sum = sums[kind];
            sum.weight += weight;
            sum.x += a * weight;
            sum.y += b * weight;
            sum.z += c * weight;
            // In Java Edition about one bubble bursts on every block of lava in half a minute.
            if (kind == LAVA_BOILS && noises.dice.roll(1000) < 8 * close) noises.note(Noise::POPS, block, at[0] + 0.5, at[1] + 1, at[2] + 0.5);
        }
        if (slice <= WIDE) return;
        constexpr double SOON[KINDS] = { 0.5, 0.15, 0.6, 0.3 }; // How soon many of them are as loud as it gets.
        for (int kind = 0; kind < KINDS; ++kind) {
            const Sum &sum = sums[kind];
            Murmur &m = heard[kind];
            m.loud = float(1 - std::exp(-sum.weight * SOON[kind]));
            if (sum.weight > 0) { m.x = x + sum.x / sum.weight; m.y = y + sum.y / sum.weight; m.z = z + sum.z / sum.weight; }
        }
    }
    void forget() { *this = Murmurs(); }
    Murmur heard[KINDS];
    std::vector<std::array<int, 3>> films; // Of portals that have just been looked at. Whoever draws sparks there empties it.

private:
    struct Sum { double weight = 0, x = 0, y = 0, z = 0; } sums[KINDS];
    int middle[3]{}, slice = WIDE + 1;
    void begin(double x, double y, double z) {
        slice = -WIDE;
        middle[0] = int(std::floor(x));
        middle[1] = int(std::floor(y));
        middle[2] = int(std::floor(z));
        for (Sum &sum : sums) sum = Sum();
    }
};
} // namespace cairn
