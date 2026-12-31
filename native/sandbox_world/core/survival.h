#pragma once
#include "combat.h"
#include "liquids.h"
#include "touch.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace cairn {
// What keeps the player alive and what hurts them, by the rules of Java Edition 1.19 as
// the Minecraft wiki describes them. Everything counts in ticks, of which there are 20 in a
// second. Health and hunger have 20 points each, two for every heart and every loaf.

// ---- What the body touches ------------------------------------------------

constexpr double BODY_WIDE = 0.6, BODY_HIGH = 1.8;

// Several of these can be true at once.
enum Feeling : int {
    IN_WATER = 1 << 0,        // Any part of the body, however shallow the water is.
    UNDER_WATER = 1 << 1,     // The eyes are, so there is nothing to breathe.
    IN_LAVA = 1 << 2,
    IN_FIRE = 1 << 3,
    IN_SOUL_FIRE = 1 << 4,
    ON_MAGMA = 1 << 5,
    AT_CACTUS = 1 << 6,       // Beside one or on top of it.
    IN_BUSH = 1 << 7,         // Among the thorns of sweet berries.
    IN_POWDER = 1 << 8,       // Any part of the body is in powder snow,
    SINKS_IN_POWDER = 1 << 9, // or the feet are, which slows it down.
    CLIMBS = 1 << 10,         // The feet are where there are vines to hold on to.
    SMOTHERED = 1 << 11,      // The eyes are inside of a block.
    IN_THE_VOID = 1 << 12,    // Far below the world.
    IN_PORTAL = 1 << 13,      // Any part of the body is in the film of a portal.
    IN_WEB = 1 << 14,         // Or in a cobweb, which holds it.
    IN_POOL = 1 << 15,        // Or in the film that leads into the End or out of it,
    IN_GATEWAY = 1 << 16,     // or to the islands far out there.
};
constexpr int VOID_BEGINS = 64; // So many blocks below the lowest one.

constexpr bool is_climbed(uint16_t block) {
    return trails(block) || shape_of(block) == Shape::LADDER || block == CAVE_VINES || block == GLOW_BERRIES || block == WEEPING_VINES || block == TWISTING_VINES;
}
constexpr bool is_berry_bush(uint16_t block) { return block == SWEET_BERRIES || block == BERRY_BUSH; }
// Who has their eyes in one of these cannot breathe. Leaves let air through.
constexpr bool smothers(uint16_t block) { return is_cube(block) && !is_leaves(block); }

// Everything that a body feels whose feet are at a place. "eyes" says how high above them
// the eyes are. "firmly" means that it stands on the ground without sneaking: only then
// magma burns its feet. "get(x, y, z)" gives the blocks. What is not loaded has to be air.
template <class Get>
int feel(const Get &get, double x, double y, double z, double eyes, bool firmly, double wide = BODY_WIDE, double high = BODY_HIGH) {
    constexpr double HAIR = 0.001;
    const double HALF = wide / 2, HEAD = wide * 0.8 / 2;
    const auto cell = [](double at) { return int(std::floor(at)); };
    int found = 0;
    const int low_y = cell(y + HAIR), high_y = cell(y + high - HAIR);
    for (int k = cell(z - HALF + HAIR); k <= cell(z + HALF - HAIR); ++k) for (int i = cell(x - HALF + HAIR); i <= cell(x + HALF - HAIR); ++i) {
        for (int j = low_y; j <= high_y; ++j) {
            const uint16_t block = get(i, j, k);
            if (block == AIR) continue;
            if (const Liquid liquid = liquid_in(block); liquid != Liquid::NONE) {
                if (j + double(height_in(get, i, j, k, liquid)) >= y) found |= liquid == Liquid::WATER ? IN_WATER : IN_LAVA;
            } else if (block == FIRE) found |= IN_FIRE;
            else if (block == SOUL_FIRE) found |= IN_SOUL_FIRE;
            else if (block == CACTUS) found |= AT_CACTUS;
            else if (is_berry_bush(block)) found |= IN_BUSH;
            else if (block == POWDER_SNOW) found |= IN_POWDER;
            else if (is_portal(block)) found |= IN_PORTAL;
            else if (block == COBWEB) found |= IN_WEB;
            else if (is_pool(block) && y < j + box_of(block).to[1]) found |= block == END_PORTAL ? IN_POOL : IN_GATEWAY;
        }
        // In Java Edition a cactus is a little lower than its cell, so that whoever stands on
        // it touches it. Here it fills the cell upwards.
        const double below = y - 0.01;
        if (get(i, cell(below), k) == CACTUS && cell(below) < low_y) {
            const Box box = box_of(CACTUS);
            if (x + HALF > i + box.from[0] && x - HALF < i + box.to[0] && z + HALF > k + box.from[2] && z - HALF < k + box.to[2]) found |= AT_CACTUS;
        }
    }
    const uint16_t at_feet = get(cell(x), cell(y + HAIR), cell(z));
    if (at_feet == POWDER_SNOW) found |= SINKS_IN_POWDER;
    if (is_climbed(at_feet)) found |= CLIMBS;
    // A trapdoor that stands open over a ladder leads on up.
    if (shape_of(at_feet) == Shape::TRAPDOOR && is_open(at_feet) && shape_of(get(cell(x), cell(y + HAIR) - 1, cell(z))) == Shape::LADDER && clings_to(get(cell(x), cell(y + HAIR) - 1, cell(z))) == side_of(at_feet)) found |= CLIMBS;
    if (firmly && get(cell(x), cell(y - 0.2), cell(z)) == MAGMA) found |= ON_MAGMA;
    // The eyes count as being in the water a little before it closes over them.
    const double breath = y + eyes - 1 / 9.0;
    if (const int j = cell(breath); is_water(get(cell(x), j, cell(z))) && j + double(height_in(get, cell(x), j, cell(z), Liquid::WATER)) > breath) found |= UNDER_WATER;
    for (const double k : { z - HEAD, z + HEAD }) for (const double i : { x - HEAD, x + HEAD }) if (smothers(get(cell(i), cell(y + eyes), cell(k)))) found |= SMOTHERED;
    return found;
}

// ---- Food -----------------------------------------------------------------

// What some of it does to whoever eats it.
enum class Upset : uint8_t { NONE, SICK, POISONED };
struct Food {
    uint16_t item;
    int hunger;
    float saturation;
    int ticks;       // How long it takes to eat.
    bool always;     // Also for somebody who is not hungry at all.
    uint16_t leaves; // What is left in the hand.
    Upset upset = Upset::NONE;
    int chance = 0;  // Of that, in percent.
};
inline constexpr Food FOODS[] = {
    { APPLE, 4, 2.4f, 32, false, AIR },
    { MELON_SLICE, 2, 1.2f, 32, false, AIR },
    { BERRIES, 2, 0.4f, 32, false, AIR },
    { GLOWING_BERRIES, 2, 0.4f, 32, false, AIR },
    { DRIED_KELP, 1, 0.6f, 16, false, AIR },
    { MUSHROOM_STEW, 6, 7.2f, 32, false, BOWL },
    { CHORUS_FRUIT, 4, 2.4f, 32, true, AIR },
    { RAW_BEEF, 3, 1.8f, 32, false, AIR },
    { STEAK, 8, 12.8f, 32, false, AIR },
    { RAW_PORK, 3, 1.8f, 32, false, AIR },
    { COOKED_PORK, 8, 12.8f, 32, false, AIR },
    { RAW_MUTTON, 2, 1.2f, 32, false, AIR },
    { COOKED_MUTTON, 6, 9.6f, 32, false, AIR },
    { RAW_CHICKEN, 2, 1.2f, 32, false, AIR, Upset::SICK, 30 },
    { COOKED_CHICKEN, 6, 7.2f, 32, false, AIR },
    { ROTTEN_FLESH, 4, 0.8f, 32, false, AIR, Upset::SICK, 80 },
    { SPIDER_EYE, 2, 3.2f, 32, false, AIR, Upset::POISONED, 100 },
    { MILK_BUCKET, 0, 0, 32, true, BUCKET }, // It takes away what upsets the stomach.
    { BREAD, 5, 6, 32, false, AIR },
    { CARROT, 3, 3.6f, 32, false, AIR },
    { POTATO, 1, 0.6f, 32, false, AIR },
    { BAKED_POTATO, 5, 6, 32, false, AIR },
    { POISONOUS_POTATO, 2, 1.2f, 32, false, AIR, Upset::POISONED, 60 },
    { BEETROOT, 1, 1.2f, 32, false, AIR },
    { BEETROOT_SOUP, 6, 7.2f, 32, false, BOWL },
    { COOKIE, 2, 0.4f, 32, false, AIR },
    { PUMPKIN_PIE, 8, 4.8f, 32, false, AIR },
    { GOLDEN_APPLE, 4, 9.6f, 32, true, AIR }, // It heals, and lends two hearts for a while.
    { GOLDEN_CARROT, 6, 14.4f, 32, false, AIR },
};
// Null if nobody can eat it.
constexpr const Food *food_in(uint16_t item) {
    for (const Food &f : FOODS) if (f.item == item) return &f;
    return nullptr;
}

// ---- Health and hunger ----------------------------------------------------

// What can hurt. The numbers are saved with a dead player: add new ones at the end.
enum class Harm : uint8_t { UNHURT, FALL, SPIKE, DROWNING, LAVA, BURNING, FLAMES, MAGMA, CACTUS, THORNS, SMOTHERING, STARVING, FREEZING, THE_VOID,
    ZOMBIE, SPIDER, ARROW, BURST, BLAST, POISON, BLOW, WITHERING, WALKER, BLAZE, FIREBALL, CHARRED, SILVERFISH, SPARK, THUNDERBOLT, DETONATION };
// Whether armour helps against it.
constexpr bool armour_helps(Harm by) {
    switch (by) {
        case Harm::LAVA: case Harm::FLAMES: case Harm::MAGMA: case Harm::CACTUS: case Harm::THORNS:
        case Harm::ZOMBIE: case Harm::SPIDER: case Harm::ARROW: case Harm::BURST: case Harm::BLAST: case Harm::BLOW: return true;
        default: return by >= Harm::WALKER;
    }
}
// Whether a creature did it. Those hit harder or softer, as the player chooses.
constexpr bool is_attack(Harm by) { return (by >= Harm::ZOMBIE && by <= Harm::BLAST) || (by >= Harm::WALKER && by <= Harm::SPARK); }
constexpr bool is_fiery(Harm by) { return by == Harm::LAVA || by == Harm::BURNING || by == Harm::FLAMES || by == Harm::MAGMA || by == Harm::FIREBALL; }

class Life {
public:
    static constexpr int FULL = 20;              // Of health and of hunger.
    static constexpr float SATED_AT_FIRST = 5;   // The hidden reserve that goes before hunger.
    static constexpr int BREATH = 300;           // The air in fifteen seconds.
    static constexpr int GASPS = 20;             // With no air left it hurts this often.
    static constexpr int CATCHES_FIRE = 20;      // After so long in flames one goes on burning,
    static constexpr int FIRE_LASTS = 160, LAVA_LASTS = 300; // for this long after them, or after lava.
    static constexpr int FROZEN = 140;           // After so long in powder snow the cold begins to hurt.
    static constexpr int PAUSE = 10;             // After a hit only a harder one counts for so long.
    static constexpr int SPARED = 60;            // Nothing hurts somebody who has just come back.
    static constexpr int RUNS_FROM = 7;          // With less hunger points nobody can sprint.
    static constexpr int HEALS_FROM = 18;
    static constexpr int UPSET_LASTS = 600, POISON_LASTS = 100, POISON_BEATS = 25; // For so long, and hurting this often.
    static constexpr int WITHER_BEATS = 40, LONGEST_WITHER = 200, LONGEST_LIFT = 200;
    static constexpr int LONGEST_POISON = 300, MENDS_FOR = 100, MEND_BEATS = 25, LENT = 4, LENT_FOR = 2400;
    static constexpr float SPRINT_A_METRE = 0.1f, SWIM_A_METRE = 0.01f, JUMP = 0.05f, SPRINT_JUMP = 0.2f, MINE = 0.005f, HIT = 0.1f, HEAL = 6, SICK = 0.005f; // What it costs.
    static constexpr float MOST_EFFORT = 40, EFFORT_A_POINT = 4;

    float health = FULL;
    int hunger = FULL;
    float saturation = SATED_AT_FIRST;
    float effort = 0;           // Adds up until it costs a point of the reserve or of hunger.
    int air = BREATH;
    int burns = -CATCHES_FIRE;  // For so many more ticks. Below zero, so long until it begins.
    int frost = 0;
    int waited = 0;             // Since health last came back, or hunger last hurt.
    int pause = 0;              // Counts down from twice PAUSE after a hit.
    float last_hit = 0;
    int spared = 0;
    int age = 0;                // Freezing hurts at every fortieth tick.
    Harm harm = Harm::UNHURT;  // What hurt last,
    int hits = 0;               // and how often anything has, to notice the next time.
    int sick = 0;               // For so many more ticks, which makes hungry,
    int poisoned = 0;           // and for so many more, which hurts.
    int withered = 0;           // The same, but this can be the end of somebody.
    int lifted = 0;             // For so many more ticks they float upwards, whether they want to or not.
    int mends = 0;              // A golden apple heals for so many more ticks,
    float lent = 0;             // and lends points that get lost before any others,
    int lent_for = 0;           // for so long.
    // What others decide: how dangerous this world is, and what the player wears.
    int difficulty = NORMAL;
    float armour = 0, toughness = 0;
    bool warm = false;          // Something of leather keeps the cold off.
    int worn = 0;               // What hits have worn out every piece of armour since somebody took notice.

    bool is_dead() const { return health <= 0; }
    bool is_burning() const { return burns > 0; }
    bool can_sprint() const { return hunger >= RUNS_FROM; }

    // Returns whether it did hurt.
    bool hurt(Harm by, float points) {
        if (is_attack(by)) points = at_difficulty(points, difficulty);
        if (is_dead() || points <= 0 || (spared > 0 && by != Harm::THE_VOID)) return false;
        float more = points;
        if (pause > PAUSE) {
            if (points <= last_hit) return false;
            more = points - last_hit;
        } else pause = 2 * PAUSE;
        last_hit = points;
        if (armour_helps(by)) {
            // Only what armour would help against is tiring.
            exert(HIT);
            worn += armour_wear(more);
            more = through_armour(more, armour, toughness);
        }
        const float borrowed = std::min(lent, more);
        lent -= borrowed;
        health = std::max(0.0f, health - (more - borrowed));
        harm = by;
        ++hits;
        return true;
    }
    void exert(float how_much) { effort = std::min(effort + how_much, MOST_EFFORT); }

    // How many points it costs to land after falling so many blocks. The first three are
    // free. On the tip of a stalagmite it costs about twice as much, and even a jump does.
    static int cost_of_fall(double fallen, uint16_t onto) {
        constexpr double HAIR = 0.01; // Three blocks and a rounding error are three blocks.
        return std::max(0, int(std::ceil((onto == STALAGMITE_TIP ? 2 * fallen - 2 : fallen - 3) - HAIR)));
    }
    bool land(double fallen, uint16_t onto) { return hurt(onto == STALAGMITE_TIP ? Harm::SPIKE : Harm::FALL, float(cost_of_fall(fallen, onto))); }

    bool wants(uint16_t item) const {
        const Food *food = food_in(item);
        return food != nullptr && !is_dead() && (food->always || hunger < FULL);
    }
    // "luck" is a number from 0 to 99 that decides whether it agrees with them.
    void eat(uint16_t item, int luck = 99) {
        const Food *food = food_in(item);
        if (food == nullptr) return;
        hunger = std::min(hunger + food->hunger, FULL);
        saturation = std::min(saturation + food->saturation, float(hunger));
        if (item == MILK_BUCKET) sick = poisoned = withered = lifted = mends = lent_for = 0;
        if (item == GOLDEN_APPLE) { mends = MENDS_FOR; lent = std::max(lent, float(LENT)); lent_for = LENT_FOR; }
        if (luck >= food->chance) return;
        if (food->upset == Upset::SICK) sick = UPSET_LASTS;
        if (food->upset == Upset::POISONED) poisoned = POISON_LASTS;
    }

    // One tick passes. "felt" is what feel() says, and "moves" whether the body moves
    // sideways, because thorns only scratch who does.
    void tick(int felt, bool moves) {
        if (is_dead()) return;
        ++age;
        pause = std::max(pause - 1, 0);
        spared = std::max(spared - 1, 0);
        const auto feels = [felt](int what) { return (felt & what) != 0; };
        if (feels(SMOTHERED)) hurt(Harm::SMOTHERING, 1);
        if (feels(UNDER_WATER)) {
            if (--air <= -GASPS) {
                air = 0;
                hurt(Harm::DROWNING, 2);
            }
        } else air = std::min(std::max(air, 0) + 7 + age % 2, BREATH); // A bubble, which is a tenth of it all, comes back in four ticks.

        if (feels(IN_WATER | IN_POWDER)) burns = -CATCHES_FIRE;
        if (burns > 0) {
            if (burns % 20 == 0 && !feels(IN_LAVA)) hurt(Harm::BURNING, 1);
            --burns;
            frost = 0;
        }
        if (feels(IN_LAVA)) {
            burns = std::max(burns, LAVA_LASTS);
            hurt(Harm::LAVA, 4);
        }
        if (feels(IN_THE_VOID)) hurt(Harm::THE_VOID, 4);
        if (feels(IN_FIRE | IN_SOUL_FIRE)) {
            if (++burns == 0) burns = FIRE_LASTS;
            hurt(Harm::FLAMES, feels(IN_SOUL_FIRE) ? 2.0f : 1.0f);
        } else if (burns <= 0) burns = -CATCHES_FIRE;
        if (feels(AT_CACTUS)) hurt(Harm::CACTUS, 1);
        if (feels(ON_MAGMA)) hurt(Harm::MAGMA, 1);
        if (feels(IN_BUSH) && moves) hurt(Harm::THORNS, 1);
        frost = feels(IN_POWDER) && !warm ? std::min(frost + 1, FROZEN) : std::max(frost - 2, 0);
        if (frost == FROZEN && age % 40 == 0) hurt(Harm::FREEZING, 1);
        if (poisoned > 0 && poisoned-- % POISON_BEATS == 0 && health > 1) hurt(Harm::POISON, 1);
        if (withered > 0 && withered-- % WITHER_BEATS == 0) hurt(Harm::WITHERING, 1);
        lifted = std::max(lifted - 1, 0);
        if (sick > 0) { --sick; exert(SICK); }
        if (mends > 0 && --mends % MEND_BEATS == 0) heal(1);
        lent_for = std::max(lent_for - 1, 0);
        if (lent_for == 0) lent = 0;
        if (difficulty == PEACEFUL && !is_dead()) {
            if (age % 20 == 0) heal(1);
            if (age % 10 == 0) hunger = std::min(hunger + 1, FULL);
        }
        digest();
    }

    // Everything is as on the first day, and for a moment nothing can hurt.
    void renew() {
        const int counted = hits, chosen = difficulty;
        *this = Life();
        hits = counted;
        difficulty = chosen;
        spared = SPARED;
    }

private:
    void heal(float points) { health = std::min(health + points, float(FULL)); }
    void digest() {
        if (is_dead()) return;
        if (effort > EFFORT_A_POINT) {
            effort -= EFFORT_A_POINT;
            if (saturation > 0) saturation = std::max(saturation - 1, 0.0f);
            else if (difficulty != PEACEFUL) hunger = std::max(hunger - 1, 0);
        }
        const bool hurts = health < FULL;
        if (hurts && hunger >= FULL && saturation > 0) {
            // Somebody who has just eaten well heals quickly.
            if (++waited < 10) return;
            const float spent = std::min(saturation, HEAL);
            heal(spent / HEAL);
            exert(spent);
        } else if (hurts && hunger >= HEALS_FROM) {
            if (++waited < 80) return;
            heal(1);
            exert(HEAL);
        } else if (hunger <= 0) {
            if (++waited < 80) return;
            // Only on Hard can that be the end.
            if (health > (difficulty == HARD ? 0 : difficulty == NORMAL ? 1 : 10)) hurt(Harm::STARVING, 1);
        }
        waited = 0;
    }
};
} // namespace cairn
