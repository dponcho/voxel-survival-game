#pragma once
#include "chips.h"
#include "drops.h"
#include "growing.h"
#include "noises.h"
#include "paths.h"
#include "rays.h"
#include "recipes.h"
#include "survival.h"
#include "trading.h"
#include <array>
#include <functional>

namespace cairn {
// Everything that lives in the world besides the player. How creatures move, what they do, what
// hurts them and what they leave follows Java Edition 1.19, as far as there is a creature with
// the same part there. What they look like is our own (see figures.h). Time counts in ticks, 20
// in a second. Creatures where nothing is loaded wait.

// The numbers are saved: add new ones at the end.
enum Species : uint8_t { COW, PIG, SHEEP, CHICKEN, ZOMBIE, SKELETON, SPIDER, SMOULDER, VILLAGER, CAVE_SPIDER, ENDER_WALKER, BLAZE, CHARRED_SKELETON, SILVERFISH, CITY_GUARD, SPECIES_COUNT };
constexpr bool is_spider(Species s) { return s == SPIDER || s == CAVE_SPIDER; }
constexpr bool is_fireproof(Species s) { return s == BLAZE || s == CHARRED_SKELETON; }
constexpr bool fears_water(Species s) { return s == BLAZE || s == ENDER_WALKER; } // It hurts them.
constexpr bool is_rooted(Species s) { return s == CITY_GUARD; } // It sits where it is, and stays for good.
struct SpeciesType {
    const char *name;
    bool hunts;                    // It is after the player.
    float health, armour, points;  // The last is what its own blows cost.
    double wide, high, eyes;
    double speed;                  // How hard it pushes itself forward, as Java Edition counts it.
    double flees;                  // So many times faster when it has been hurt.
    double sees;                   // How far, in blocks.
};
inline constexpr SpeciesType SPECIES[SPECIES_COUNT] = {
    { "Cow", false, 10, 0, 0, 0.9, 1.4, 1.3, 0.2, 2, 0 },
    { "Pig", false, 10, 0, 0, 0.9, 0.9, 0.765, 0.25, 1.25, 0 },
    { "Sheep", false, 8, 0, 0, 0.9, 1.3, 1.235, 0.23, 1.25, 0 },
    { "Chicken", false, 4, 0, 0, 0.4, 0.7, 0.644, 0.25, 1.4, 0 },
    { "Zombie", true, 20, 2, 3, 0.6, 1.95, 1.74, 0.23, 1, 35 },
    { "Skeleton", true, 20, 0, 2, 0.6, 1.99, 1.74, 0.25, 1, 16 },
    { "Spider", true, 16, 0, 2, 1.4, 0.9, 0.65, 0.3, 1, 16 },
    { "Smoulder", true, 20, 0, 0, 0.6, 1.7, 1.445, 0.25, 1, 16 },
    { "Villager", false, 20, 0, 0, 0.6, 1.95, 1.62, 0.25, 1.5, 0 },
    { "Cave spider", true, 12, 0, 2, 0.7, 0.5, 0.45, 0.3, 1, 16 },
    { "Ender walker", true, 40, 0, 7, 0.6, 2.9, 2.55, 0.3, 1, 64 },
    { "Blaze", true, 20, 0, 6, 0.6, 1.8, 1.53, 0.23, 1, 48 },
    { "Charred skeleton", true, 20, 0, 8, 0.7, 2.4, 2.1, 0.25, 1, 16 },
    { "Silverfish", true, 8, 0, 1, 0.4, 0.3, 0.13, 0.25, 1, 16 },
    { "City guard", true, 30, 0, 4, 1, 1, 0.5, 0, 1, 16 },
};
constexpr double GRAVITY = 0.08; // Blocks per tick and tick.
constexpr float TURN = 6.2831853f;

struct Creature {
    static constexpr int DIES_FOR = 20, GROWS_FOR = 24000, FUSE = 30, HURTS_FOR = 10, STRIKES_FOR = 6;

    Species species = COW;
    uint32_t number = 0;         // Tells it from the others. Nobody has 0.
    double x = 0, y = 0, z = 0;  // The middle between its feet.
    double speed[3]{};           // In blocks per tick.
    float yaw = 0;               // Where it is heading: 0 is north, and it grows to the left.
    float health = 0;
    static constexpr int COURTS_FOR = 600, RESTS_FOR = 6000;
    int court = 0, cooldown = 0, close_ticks = 0;
    uint32_t partner = 0; // A transient pathfinding target, never a saved identity.
    Stock stock;
    int young = 0;               // So many ticks until it is grown.
    uint8_t colour = 0;          // Of its wool, as in CAIRN_COLOURS, or which of a few coats it has.
    bool shorn = false;
    int burns = 0, air = Life::BREATH;
    int egg_in = 0;
    double fallen = 0;

    // What happens to it right now.
    bool grounded = false, blocked = false; // Something stands in its way.
    int felt = 0;                // Some of Feeling.
    int pause = 0;               // As in Life.
    float last_hit = 0;
    int hurts = 0;               // For so many ticks it shows.
    int hit_by_player = 0;       // For so long they get what it leaves.
    int dying = 0;               // Since when, or 0.
    uint8_t sun = 15, lamp = 0;  // How light it is there.
    int light_age = 1 << 20;

    // What it has in mind.
    std::vector<Paths::Cell> way;
    size_t next = 0;             // The cell on its way that it is heading for.
    float pace = 1;
    int tries = 0;               // Ticks on this way,
    double tried_from[3]{};      // and where it was some of them ago.
    int idle = 0;                // Since the player was near.
    int scared = 0;
    int gazes = 0;               // It looks somewhere for so long.
    bool at_player = false;
    float gaze = 0;
    int rests = 0;               // Until it can jump again.
    int eats = 0;                // Grass.
    bool has_home = false;       // A villager's bed, and the door that they have just opened.
    int home[3]{}, door[3]{};
    bool at_door = false;
    bool angry = false;          // It is after the player.
    int unseen = 0;              // For so long it has not seen them.
    double headed_for[3]{};      // Where they were when it looked for a way.
    int next_way = 0, next_blow = 0, strikes = 0;
    int draws = 0, next_shot = 0, seen = 0, circles = -1; // A skeleton with its bow.
    bool to_the_left = false, backwards = false;
    int fuse = 0;                // Of a smoulder.
    bool swells = false;
    bool lit = false;            // Somebody has held flint and steel to it. Now nothing stops it.
    int stared = 0, strays = 0;  // For how long somebody has looked into the eyes of an ender walker, and since when it is too far away from them.
    int volley = 0;              // How many balls of fire a blaze has thrown in a row, and one more. It glows meanwhile.
    double hovers = 0.5;         // So far below the player's eyes it lets its own sink.
    int wakes = 0;               // Until a silverfish that somebody has hit calls the others out of the walls.
    float opens = 0;             // How far a city guard has opened its shell, from 0 to 1,
    int peeks = 0;               // and for how long it still looks out a little.

    // What can be heard of it.
    int quiet = 0;               // Ticks since it could have said something. Below 0 it stays silent.
    float walked = 0;            // The part of a step that it has gone.
    bool is_wet = true;          // It is in water, or nobody has looked yet.

    // For the picture, now and a tick ago.
    struct Pose { double x, y, z; float body, head, nod, stride, swing; };
    float body = 0, head = 0, nod = 0; // Which way they point, and how far up it looks.
    float stride = 0, swing = 0;       // How far its legs have got, and how much they move.
    Pose before{};

    const SpeciesType &type() const { return SPECIES[species]; }
    double size() const { return young > 0 ? 0.5 : 1; }
    double wide() const { return type().wide * size(); }
    double high() const { return type().high * size(); }
    double eyes() const { return type().eyes * size(); }
    Box box() const { const double half = wide() / 2; return { { x - half, y, z - half }, { x + half, y + high(), z + half } }; }
    Pose pose() const { return { x, y, z, body, head, nod, stride, swing }; }
};

// Most sheep are white. The colours of the others are as rare as in Java Edition.
inline uint8_t natural_colour(Dice &dice) {
    constexpr int BLACK = 15, DARK_GREY = 7, PALE_GREY = 8, BROWN = 12, PINK = 6;
    const int luck = dice.roll(1000);
    return uint8_t(luck < 50 ? BLACK : luck < 100 ? DARK_GREY : luck < 150 ? PALE_GREY : luck < 180 ? BROWN : luck < 182 ? PINK : 0);
}

// What a creature leaves when it dies.
template <class Give>
void loot(const Creature &c, Dice &dice, Give &&give) {
    if (c.young > 0) return;
    const auto some = [&](uint16_t item, int least, int most) { if (const int count = least + dice.roll(most - least + 1); count > 0) give(Stack{ item, count, 0 }); };
    const auto meat = [&](uint16_t raw, int least, int most) { some(c.burns > 0 ? smelts_into(raw) : raw, least, most); };
    switch (c.species) {
        case COW: some(LEATHER, 0, 2); meat(RAW_BEEF, 1, 3); break;
        case PIG: meat(RAW_PORK, 1, 3); break;
        case SHEEP: if (!c.shorn) some(uint16_t(WHITE_WOOL + c.colour), 1, 1); meat(RAW_MUTTON, 1, 2); break;
        case CHICKEN: some(FEATHER, 0, 2); meat(RAW_CHICKEN, 1, 1); break;
        case ZOMBIE:
            some(ROTTEN_FLESH, 0, 2);
            if (c.hit_by_player > 0 && dice.roll(120) == 0) some(IRON_INGOT, 1, 1);
            break;
        case SKELETON:
            some(ARROW, 0, 2);
            some(A_BONE, 0, 2);
            if (c.hit_by_player > 0 && dice.roll(200) < 17) give(Stack{ A_BOW, 1, 1 + dice.roll(BOW_USES - 1) });
            break;
        case SPIDER: case CAVE_SPIDER:
            some(STRING, 0, 2);
            if (c.hit_by_player > 0) some(SPIDER_EYE, -1, 1);
            break;
        case SMOULDER: some(GUNPOWDER, 0, 2); break;
        case ENDER_WALKER: some(ENDER_PEARL, 0, 1); break;
        case BLAZE: if (c.hit_by_player > 0) some(BLAZE_ROD, 0, 1); break;
        case CHARRED_SKELETON:
            some(COAL, -1, 1);
            some(A_BONE, 0, 2);
            break;
        case CITY_GUARD: some(GUARD_SHELL, 0, 1); break;
        default: break;
    }
}

// The player, as far as creatures notice.
struct Player {
    double x = 0, y = 0, z = 0;
    double eyes = 1.62, high = BODY_HIGH;
    bool is_there = false;  // Alive, and in this world.
    bool is_prey = false;   // Creatures can hurt them.
    bool sneaks = false;
    bool blocks = false;    // They hold up a shield
    float yaw = 0;          // and look that way,
    float pitch = 0;        // and so far up.
    uint16_t hand = AIR, other = AIR;
    uint32_t trading = 0;
    // Whether the shield is in the way of something that comes from there.
    bool shields(const double (&from)[3]) const { return blocks && (x - from[0]) * -std::sin(yaw) + (z - from[2]) * -std::cos(yaw) < 0; }
    Box box() const { return { { x - BODY_WIDE / 2, y, z - BODY_WIDE / 2 }, { x + BODY_WIDE / 2, y + high, z + BODY_WIDE / 2 } }; }
};
// Something hits the player. What comes of it depends on what they do and wear.
struct Attack {
    Harm by;
    float points;
    double from[3];         // Where it comes from.
    double push[3];         // How it throws them, in blocks per tick.
    bool blocked = false;   // Their shield was in the way.
    int poison = 0;         // For how many ticks it poisons them,
    int withers = 0;        // or lets them wither,
    int burns = 0;          // or sets them on fire,
    int lifts = 0;          // or lets them float.
};
// Something bursts and tears a hole into the land.
struct Burst { double x, y, z; float power; Harm by; };

inline bool overlap(const Box &a, const Box &b) {
    for (int axis = 0; axis < 3; ++axis) if (a.to[axis] <= b.from[axis] || a.from[axis] >= b.to[axis]) return false;
    return true;
}
inline float towards(double x, double z) { return float(std::atan2(-x, -z)); } // The yaw that leads there.
inline float turned(float by) { return std::remainder(by, TURN); }
// From one angle to another, but no farther than this.
inline float turn_to(float from, float to, float most) { return from + std::clamp(turned(to - from), -most, most); }

class Creatures {
public:
    static constexpr size_t MOST = 256;
    static constexpr int EVENING = 4; // So much darker than at noon it is when villagers go home.
    static constexpr int LOOKS_AT_ONCE = 300, LOOKS_FOR_PLAYER = 300, LOOKS_FOR_WALK = 120; // Cells that a search for a way may look at.
    using Ground = Physics::Ground;

    // Where they live, and what they can bring about there.
    struct Stage {
        Ground &ground;
        Player &player;
        Drops &drops;
        Chips &chips;
        Dice &dice;
        int bottom;          // The height of the lowest block.
        int darkness = 0;    // From 0 by day to 11 at night. So much weaker is sunlight.
        int difficulty = NORMAL;
        std::function<bool(int, int, int)> sees_sky;
        std::function<void(const Creature &, const double (&way)[3])> shoot;
        std::function<void(int, int, int)> trample; // Tilled soil becomes plain soil under their feet.
        std::function<void(int, int, int)> ignite;  // A free cell catches fire, if anything there holds it.
        std::vector<Attack> &attacks;
        std::vector<Burst> &bursts;
        Noises &noises;
        int looks = LOOKS_AT_ONCE; // For ways, which are left in this tick. A last search may take more.
    };

    bool has_minds = true; // Without them everybody stays where they are. Only for checks.

    Creature &add(Species species, double x, double y, double z, Dice &dice) {
        Creature c;
        c.species = species;
        c.number = ++counted;
        c.x = x;
        c.y = y;
        c.z = z;
        c.health = SPECIES[species].health;
        c.yaw = c.body = c.head = float(dice.roll(3600)) / 3600 * TURN;
        c.egg_in = 6000 + dice.roll(6000);
        c.next_way = dice.roll(10);
        c.colour = species == SHEEP ? natural_colour(dice) : uint8_t(dice.roll(4));
        return welcome(std::move(c));
    }
    // Somebody comes back who has been here before.
    Creature &join(Creature &&c) {
        c.number = ++counted;
        c.idle = 0;
        c.light_age = 1 << 20;
        return welcome(std::move(c));
    }
    Creature *find(uint32_t number) {
        const auto found = std::find_if(all.begin(), all.end(), [number](const Creature &c) { return c.number == number; });
        return found == all.end() ? nullptr : &*found;
    }
    // Those who are part of a place do not count.
    size_t count(bool hunters) const { return size_t(std::count_if(all.begin(), all.end(), [hunters](const Creature &c) { return c.type().hunts == hunters && c.dying == 0 && !is_rooted(c.species); })); }

    static bool likes(Species who, uint16_t food) {
        switch (who) {
            case COW: case SHEEP: return food == WHEAT;
            case PIG: return food == CARROT || food == POTATO || food == BEETROOT;
            case CHICKEN: return food == WHEAT_SEEDS || food == BEETROOT_SEEDS;
            default: return false;
        }
    }
    // 3 and 4 consume a single piece of food. A refusal still takes the click
    // so a player holding a carrot does not start eating it.
    static int feed(Creature &c, uint16_t food) {
        if (c.dying || !likes(c.species, food)) return 0;
        if (c.young > 0) { c.young -= (c.young + 9) / 10; return 4; }
        if (c.court || c.cooldown) return -1;
        c.court = Creature::COURTS_FOR;
        c.eats = c.next_way = 0;
        c.way.clear();
        return 3;
    }

    void tick(Stage &s) {
        s.looks = LOOKS_AT_ONCE;
        // The one that has waited longest looks for its way first.
        first = all.empty() ? 0 : (first + 1) % all.size();
        gone.assign(all.size(), 0);
        for (size_t n = 0; n < all.size(); ++n) { const size_t at = (first + n) % all.size(); gone[at] = live(s, all[at]) ? 0 : 1; }
        for (size_t at = all.size(); at-- > 0;) if (gone[at]) { all[at] = std::move(all.back()); all.pop_back(); }
        // Only append after the live loop: a vector reallocation would
        // invalidate both parents' references.
        for (const Birth &birth : births) {
            Creature &child = add(birth.kind, birth.x, birth.y, birth.z, s.dice);
            child.young = Creature::GROWS_FOR;
            child.colour = birth.colour;
            s.chips.hearts(child.x, child.y + child.high(), child.z, 5, s.dice);
        }
        births.clear();
        crowd(s);
    }

    // ---- What hurts them ----------------------------------------------------

    // Somebody at "from" did it, or nobody. Returns whether it hurt.
    bool hurt(Stage &s, Creature &c, Harm by, float points, const double *from = nullptr, bool by_player = false) {
        if (c.dying > 0 || (is_fiery(by) && is_fireproof(c.species))) return false;
        // Nothing that flies ever hits an ender walker.
        if (c.species == ENDER_WALKER && by == Harm::ARROW) {
            for (int n = 0; n < 64; ++n) if (stray(s, c)) return false;
            return false;
        }
        const bool is_shut_in = c.species == CITY_GUARD && c.opens < 0.01f;
        if (is_shut_in && by == Harm::ARROW) return false;
        float more = points;
        const bool anew = c.pause <= Life::PAUSE;
        if (anew) {
            c.pause = 2 * Life::PAUSE;
            c.hurts = Creature::HURTS_FOR;
        } else {
            if (points <= c.last_hit) return false;
            more = points - c.last_hit;
        }
        c.court = c.close_ticks = 0;
        c.last_hit = points;
        if (armour_helps(by)) more = through_armour(more, is_shut_in ? 20 : c.type().armour, 0);
        c.health -= more;
        if (by_player) c.hit_by_player = 100;
        if (from != nullptr) {
            c.scared = 100;
            if (by_player && c.type().hunts && s.player.is_prey) { c.angry = true; c.unseen = -240; }
            if (anew) shove(c, SHOVE, c.x - from[0], c.z - from[2]);
        }
        if (c.health <= 0) die(s, c);
        else if (anew) speak(s, c, Noise::HURTS);
        if (c.dying == 0 && c.species == ENDER_WALKER && from == nullptr && s.dice.roll(10) != 0) stray(s, c);
        if (c.species == SILVERFISH && from != nullptr && c.wakes == 0) c.wakes = 20;
        // Whoever hits one guard has all of those around it against them.
        if (c.species == CITY_GUARD && by_player && s.player.is_prey) for (Creature &other : all) {
            if (other.species != CITY_GUARD || other.angry || other.dying > 0 || std::abs(other.x - c.x) > 16 || std::abs(other.z - c.z) > 16 || std::abs(other.y - c.y) > 10) continue;
            other.angry = true;
            other.unseen = 0;
            other.next_shot = 20;
        }
        if (c.dying == 0 && c.species == CITY_GUARD && c.health < c.type().health / 2 && s.dice.roll(4) == 0) for (int n = 0; n < 5 && !stray(s, c, 8); ++n) {}
        return true;
    }
    static void shove(Creature &c, double strength, double x, double z) {
        if (is_rooted(c.species)) return;
        const double length = std::sqrt(x * x + z * z);
        if (length < 1e-4) return;
        c.speed[0] = c.speed[0] / 2 + x / length * strength;
        c.speed[2] = c.speed[2] / 2 + z / length * strength;
        if (c.grounded) c.speed[1] = std::min(0.4, c.speed[1] / 2 + strength);
    }

    // What came of a blow of the player.
    enum Outcome : int { MISSED = 0, HURT = 1, KILLED = 2, WAS_STRONG = 4, WAS_CRITICAL = 8, HAS_SWEPT = 16, HAS_SHOVED = 32 };
    // The player strikes one of them. "yaw" is where they look.
    int strike(Stage &s, uint32_t number, const Swing &swing, float yaw) {
        Creature *c = find(number);
        if (c == nullptr || c->dying > 0) return MISSED;
        const Blow blow = blow_of(swing);
        const double from[3] = { s.player.x, s.player.y, s.player.z }, ahead[2] = { -std::sin(yaw), -std::cos(yaw) };
        const float before = c->health;
        if (!hurt(s, *c, Harm::BLOW, blow.points, from, true)) return MISSED;
        int outcome = HURT | (blow.strong ? WAS_STRONG : 0) | (blow.critical ? WAS_CRITICAL : 0) | (blow.shoves ? HAS_SHOVED : 0);
        if (blow.shoves) shove(*c, SPRINT_SHOVE, ahead[0], ahead[1]);
        if (blow.critical) sparks(s, *c, 14);
        if (const int hearts = int((before - std::max(c->health, 0.0f)) / 2); hearts > 0) s.chips.hearts(c->x, c->y + c->high() * 0.6, c->z, std::min(hearts, 10), s.dice);
        if (c->dying > 0) outcome |= KILLED;
        if (blow.sweeps) {
            outcome |= HAS_SWEPT;
            Box around = c->box();
            for (int a = 0; a < 3; ++a) { around.from[a] -= a == 1 ? 0.25 : 1; around.to[a] += a == 1 ? 0.25 : 1; }
            for (Creature &other : all) {
                if (&other == c || other.dying > 0 || !overlap(around, other.box())) continue;
                const double x = other.x - from[0], y = other.y - from[1], z = other.z - from[2];
                if (x * x + y * y + z * z >= BLOW_REACH * BLOW_REACH) continue;
                shove(other, SHOVE, ahead[0], ahead[1]);
                hurt(s, other, Harm::BLOW, 1, from, true);
            }
        }
        return outcome;
    }

    std::vector<Creature> all;
    std::vector<std::array<int, 3>> woken; // Blocks that silverfish come out of now. Whoever looks after the world opens them.

private:
    Creature &welcome(Creature &&c) {
        c.before = c.pose();
        c.quiet = -int(c.number * 37 % 160); // A herd does not begin to speak all at once.
        all.push_back(std::move(c));
        return all.back();
    }

    // What it does with its legs in this tick: where they push it, and how hard.
    struct Steps { double ahead = 0, aside = 0, speed = 0; bool jumps = false; };
    static double speed_of(const Creature &c) { return c.type().speed * (c.young > 0 && c.type().hunts ? 1.5 : 1) + (c.species == ENDER_WALKER && c.angry ? 0.15 : 0); }

    static uint16_t block_at(Stage &s, double x, double y, double z) { return s.ground.get(int(std::floor(x)), int(std::floor(y)), int(std::floor(z))); }
    static Paths::Cell cell_of(const Creature &c) {
        const double shift = c.wide() > 1 ? c.wide() / 2 : 0; // The corner of what a wide one takes up.
        // Whoever stands on half a block is in the cell above it.
        return { int(std::floor(c.x - shift + (shift > 0 ? 0.2 : 0))), int(std::floor(c.y + (c.grounded ? 0.5 : 0.1))), int(std::floor(c.z - shift + (shift > 0 ? 0.2 : 0))) };
    }
    static Paths::Walker walker_of(const Creature &c) { return { c.wide() > 1 ? 2 : 1, int(std::ceil(c.high())), 3, c.species == VILLAGER }; }
    static double light_on(const Stage &s, const Creature &c) { return std::max(int(c.sun) - s.darkness, int(c.lamp)); }
    static double away(const Creature &c, const Player &p) {
        const double x = p.x - c.x, y = p.y - c.y, z = p.z - c.z;
        return x * x + y * y + z * z;
    }

    // False once it is gone.
    bool live(Stage &s, Creature &c) {
        c.before = c.pose();
        if (block_at(s, c.x, c.y + 0.01, c.z) == Ground::UNKNOWN) return true;
        if (c.y < s.bottom - VOID_BEGINS) return false;
        c.pause = std::max(c.pause - 1, 0);
        c.hurts = std::max(c.hurts - 1, 0);
        c.hit_by_player = std::max(c.hit_by_player - 1, 0);
        c.scared = std::max(c.scared - 1, 0);
        c.strikes = std::max(c.strikes - 1, 0);
        Steps steps;
        if (c.dying > 0) {
            if (++c.dying > Creature::DIES_FOR) {
                s.chips.smoke(c.x, c.y + c.high() / 2, c.z, c.wide(), c.high(), 12, c.sun, c.lamp, s.dice);
                return false;
            }
            if (!is_rooted(c.species)) travel(s, c, steps);
            return true;
        }
        const auto get = [&s](int i, int j, int k) { const uint16_t b = s.ground.get(i, j, k); return b == Ground::UNKNOWN ? uint16_t(AIR) : b; };
        c.felt = feel(get, c.x, c.y, c.z, c.eyes(), c.grounded, c.wide(), c.high());
        const bool was_wet = c.is_wet;
        c.is_wet = (c.felt & IN_WATER) != 0;
        if (c.is_wet && !was_wet) hear(s, c, Noise::SPLASHES, float(std::min(1.0, std::sqrt((c.speed[0] * c.speed[0] + c.speed[2] * c.speed[2]) * 0.2 + c.speed[1] * c.speed[1]) * 0.2)));
        suffer(s, c);
        if (c.dying > 0) return true;
        if (has_minds && c.species != SMOULDER && (c.species != CITY_GUARD || c.opens > 0) && s.noises.dice.roll(1000) < c.quiet++) speak(s, c, Noise::SAYS); // Smoulders come in silence.
        const double from_player = s.player.is_there ? away(c, s.player) : 1e9;
        if (++c.idle > 0 && from_player < 32 * 32) c.idle = 0;
        c.rests = std::max(c.rests - 1, 0);
        if (c.young > 0) --c.young;
        if (c.cooldown > 0) --c.cooldown;
        if (c.court > 0 && --c.court % 40 == 0 && c.court > 0) s.chips.hearts(c.x, c.y + c.high(), c.z, 2, s.dice);
        if (c.species == VILLAGER && s.darkness < EVENING) c.stock.work();
        if (has_minds && c.type().hunts) {
            if (!hunt(s, c, steps, from_player)) return false;
        } else if (has_minds && c.species == VILLAGER) dwell(s, c);
        else if (has_minds) graze(s, c);
        if (is_rooted(c.species)) {
            sit(s, c);
            look(s, c, from_player);
            return true;
        }
        walk(s, c, steps);
        if ((c.felt & (IN_WATER | IN_LAVA)) && c.species != ZOMBIE && c.species != SKELETON && s.dice.roll(10) < 8) steps.jumps = true; // It keeps its head up.
        travel(s, c, steps);
        look(s, c, from_player);
        return true;
    }

    // What the place where it is does to it.
    void suffer(Stage &s, Creature &c) {
        const auto feels = [&c](int what) { return (c.felt & what) != 0; };
        const bool is_undead = c.species == ZOMBIE || c.species == SKELETON || c.species == CHARRED_SKELETON;
        if (feels(SMOTHERED)) hurt(s, c, Harm::SMOTHERING, 1);
        if (feels(UNDER_WATER) && !is_undead) {
            if (--c.air <= -Life::GASPS) { c.air = 0; hurt(s, c, Harm::DROWNING, 2); }
        } else c.air = std::min(std::max(c.air, 0) + 4, Life::BREATH);
        const bool in_rain = (is_undead || c.burns > 0 || fears_water(c.species)) &&
                s.ground.rains_at(int(std::floor(c.x)), int(std::floor(c.y + c.eyes())), int(std::floor(c.z)));
        if (is_undead && !in_rain && s.darkness < 4 && c.burns == 0 && !feels(IN_WATER | IN_POWDER)) {
            const double level = light_on(s, c) / 15, bright = level / (4 - 3 * level);
            if (bright > 0.5 && s.dice.roll(30000) < (bright - 0.4) * 2000 && s.sees_sky(int(std::floor(c.x)), int(std::floor(c.y + c.eyes())), int(std::floor(c.z)))) c.burns = Life::FIRE_LASTS;
        }
        if ((feels(IN_WATER) || in_rain) && fears_water(c.species)) hurt(s, c, Harm::DROWNING, 1);
        if (feels(IN_LAVA)) { c.burns = Life::LAVA_LASTS; hurt(s, c, Harm::LAVA, 4); }
        if (feels(IN_FIRE | IN_SOUL_FIRE)) { c.burns = std::max(c.burns, Life::FIRE_LASTS); hurt(s, c, Harm::FLAMES, feels(IN_SOUL_FIRE) ? 2.0f : 1.0f); }
        if (is_fireproof(c.species)) c.burns = 0;
        if (in_rain || feels(IN_WATER | IN_POWDER)) {
            if (c.burns > 0) hear(s, c, Noise::GOES_OUT);
            c.burns = 0;
        }
        if (c.burns > 0) {
            if (c.burns % 20 == 0 && !feels(IN_LAVA)) hurt(s, c, Harm::BURNING, 1);
            --c.burns;
        }
        if (feels(AT_CACTUS)) hurt(s, c, Harm::CACTUS, 1);
        if (feels(ON_MAGMA)) hurt(s, c, Harm::MAGMA, 1);
        if (feels(IN_BUSH) && std::abs(c.x - c.before.x) + std::abs(c.speed[0]) + std::abs(c.speed[2]) > 0.003) hurt(s, c, Harm::THORNS, 1);
        if (feels(ON_MAGMA | AT_CACTUS | IN_FIRE | IN_SOUL_FIRE | IN_LAVA) && !c.type().hunts) c.scared = std::max(c.scared, 20);
    }
    void die(Stage &s, Creature &c) {
        c.health = 0;
        c.dying = 1;
        c.way.clear();
        c.fuse = c.draws = c.volley = c.peeks = 0;
        c.swells = false;
        speak(s, c, Noise::DIES);
        const auto about = [&s](double middle, double reach) { return middle + reach * (s.dice.roll(2001) - 1000) / 1000.0; };
        loot(c, s.dice, [&](const Stack &what) { s.drops.add(what, c.x, c.y + 0.25, c.z, about(0, 0.1), 0.2, about(0, 0.1), Drops::POPS); });
    }
    static void hear(Stage &s, const Creature &c, Noise what, float strength = 1, uint16_t onto = AIR) { s.noises.note(what, c.species, c.x, c.y + c.high() / 2, c.z, strength, c.young > 0, onto); }
    // With its voice. Then it stays silent for a while.
    static void speak(Stage &s, Creature &c, Noise what) {
        c.quiet = c.type().hunts ? -80 : -120;
        hear(s, c, what);
    }
    static void sparks(Stage &s, const Creature &c, int count) { s.chips.sparks(c.x, c.y + c.high() * 0.6, c.z, c.wide(), c.high(), count, s.dice); }

    // ---- What they have in mind -----------------------------------------------

    // Looks for a way there. False if there is none, or if too many others do the same.
    bool go(Stage &s, Creature &c, const Paths::Cell &to, int within, float pace, int looks) {
        if (s.looks <= 0) return false;
        int looked = 0;
        const bool arrives = paths.find(s.ground, walker_of(c), cell_of(c), to, within, looks, c.way, looked);
        s.looks -= looked;
        c.next = 0;
        c.pace = pace;
        c.tries = 0;
        for (int a = 0; a < 3; ++a) c.tried_from[a] = a == 0 ? c.x : a == 1 ? c.y : c.z;
        return arrives || !c.way.empty();
    }
    // Some place around it that it likes. Animals prefer turf, and hunters the dark.
    bool wander(Stage &s, Creature &c, int wide, int high, float pace, bool to_shade = false) {
        if (s.looks <= 0) return false;
        const Paths::Cell here = cell_of(c);
        const Paths::Walker who = walker_of(c);
        Paths::Cell best = here;
        double most = -1e9;
        for (int attempt = 0; attempt < 10; ++attempt) {
            Paths::Cell to{ here.x + s.dice.roll(2 * wide + 1) - wide, here.y + s.dice.roll(2 * high + 1) - high, here.z + s.dice.roll(2 * wide + 1) - wide };
            for (int up = 0; up < high && !Paths::fits(s.ground, who, to.x, to.y, to.z); ++up) ++to.y;
            for (int down = 0; down < 2 * high && Paths::fits(s.ground, who, to.x, to.y - 1, to.z); ++down) --to.y;
            if (!Paths::fits(s.ground, who, to.x, to.y, to.z) || !Paths::rests(s.ground, who, to.x, to.y, to.z)) continue;
            const uint16_t below = s.ground.get(to.x, to.y - 1, to.z);
            const bool sunny = s.sees_sky(to.x, to.y + who.high, to.z);
            if (to_shade && sunny) continue;
            double worth = c.type().hunts ? (sunny ? s.darkness - 11 : 0) : below == TURF ? 10 : sunny ? 0 : -5;
            if (is_water(s.ground.get(to.x, to.y, to.z))) worth -= 20;
            if (worth > most) { most = worth; best = to; }
        }
        return most > -1e8 && go(s, c, best, 0, pace, LOOKS_FOR_WALK);
    }

    struct Birth { Species kind; double x, y, z; uint8_t colour; };
    std::vector<Birth> births;

    bool court_or_follow(Stage &s, Creature &c) {
        if (c.next_way > 0) --c.next_way;
        Creature *mate = nullptr;
        double best = 8 * 8;
        if (c.court > 0) for (Creature &other : all) {
            if (&other == &c || other.species != c.species || !other.court || other.dying || other.young || other.burns || other.scared) continue;
            const double dx = other.x - c.x, dy = other.y - c.y, dz = other.z - c.z;
            const double d = dx * dx + dy * dy + dz * dz;
            if (d < best && block_at(s, other.x, other.y + 0.01, other.z) != Ground::UNKNOWN) { mate = &other; best = d; }
        }
        if (mate == nullptr || mate->number != c.partner) c.close_ticks = 0;
        c.partner = mate ? mate->number : 0;
        if (mate) {
            if (best > 2.25 * 2.25) {
                c.close_ticks = 0;
                if (c.next_way == 0 && s.looks > 0) { go(s, c, cell_of(*mate), 1, 1, LOOKS_FOR_WALK); c.next_way = 10; }
            } else {
                c.way.clear();
                const double from[3] = { c.x, c.y + c.eyes(), c.z };
                const double way[3] = { mate->x - c.x, mate->y + mate->eyes() - from[1], mate->z - c.z };
                if (first_solid([&s](int x, int y, int z) { return s.ground.get(x, y, z); }, from, way).happens()) c.close_ticks = 0;
                else if (++c.close_ticks >= 60 && all.size() + births.size() < MOST) {
                    births.push_back({ c.species, c.x, c.y, c.z, s.dice.roll(2) ? c.colour : mate->colour });
                    mate->court = c.court = mate->close_ticks = c.close_ticks = 0;
                    mate->cooldown = c.cooldown = Creature::RESTS_FOR;
                }
            }
            return true;
        }
        const Player &p = s.player;
        if (!p.is_there || (!likes(c.species, p.hand) && !likes(c.species, p.other)) || away(c, p) > 100 || !sees(s, c, p)) return false;
        c.at_player = true;
        c.gazes = 5;
        if (away(c, p) < 2.5 * 2.5) c.way.clear();
        else if (c.next_way == 0 && s.looks > 0) {
            go(s, c, { int(std::floor(p.x)), int(std::floor(p.y)), int(std::floor(p.z)) }, 1, 1.2f, LOOKS_FOR_WALK);
            c.next_way = 10;
        }
        return true;
    }

    void graze(Stage &s, Creature &c) {
        const bool goes = !c.way.empty();
        if (c.species == CHICKEN && c.young == 0 && --c.egg_in <= 0) {
            c.egg_in = 6000 + s.dice.roll(6000);
            s.drops.add({ EGG, 1, 0 }, c.x, c.y + 0.25, c.z, 0, 0.2, 0, Drops::POPS);
            hear(s, c, Noise::LAYS);
        }
        if (c.scared > 0 || c.burns > 0) {
            c.eats = 0;
            if (!goes) wander(s, c, 5, 4, float(c.type().flees));
            return;
        }
        if (court_or_follow(s, c)) { c.eats = 0; return; }
        if (c.eats > 0) {
            if (--c.eats == 4) eat(s, c);
            return;
        }
        if (c.species == SHEEP && !goes && c.grounded && s.dice.roll(c.young > 0 ? 50 : 1000) == 0 && feeds(s, c)) { c.eats = 40; return; }
        if (c.young > 0 && !goes && s.dice.roll(10) == 0) {
            // It stays near somebody grown of its kind.
            const Creature *parent = nullptr;
            double least = 16 * 16;
            for (const Creature &other : all) {
                if (other.species != c.species || other.young > 0 || other.dying > 0) continue;
                const double x = other.x - c.x, z = other.z - c.z, there = x * x + z * z;
                if (there < least) { least = there; parent = &other; }
            }
            if (parent != nullptr && least > 9 && go(s, c, cell_of(*parent), 2, 1.1f, LOOKS_FOR_WALK)) return;
        }
        if (!goes && c.idle < 100 && s.dice.roll(120) == 0) wander(s, c, 10, 7, 1);
    }
    // Villagers stroll about by day, go home in the evening and stay there until morning. They run from
    // monsters, and shut the doors behind them.
    void dwell(Stage &s, Creature &c) {
        constexpr int STAYS_NEAR = 26;
        shut_door(s, c);
        const bool goes = !c.way.empty();
        if (c.scared > 0 || c.burns > 0) { if (!goes) wander(s, c, 6, 4, float(c.type().flees)); return; }
        if (s.player.trading == c.number && s.player.is_there && away(c, s.player) < 25) {
            c.way.clear(); c.at_player = true; c.gazes = 5;
            return;
        }
        if (s.dice.roll(10) == 0) for (const Creature &other : all) {
            if (!other.type().hunts || other.dying > 0) continue;
            const double x = other.x - c.x, y = other.y - c.y, z = other.z - c.z, apart = x * x + y * y + z * z;
            if (apart > 64) continue;
            // Away from it, or home if that is nearer.
            const double length = std::max(std::sqrt(x * x + z * z), 0.1);
            const Paths::Cell to{ int(std::floor(c.x - x / length * 9)), int(std::floor(c.y + 0.5)), int(std::floor(c.z - z / length * 9)) };
            c.scared = 60;
            go(s, c, to, 3, float(c.type().flees), LOOKS_FOR_WALK);
            return;
        }
        if (goes) return;
        const double x = c.home[0] + 0.5 - c.x, z = c.home[2] + 0.5 - c.z, from_home = x * x + z * z;
        const bool late = s.darkness >= EVENING;
        if (c.has_home && late) {
            if (from_home > 2.6 * 2.6 || std::abs(c.home[1] - c.y) > 1.5) {
                if (s.dice.roll(30) == 0 && !go(s, c, { c.home[0], c.home[1], c.home[2] }, 2, 1, LOOKS_FOR_PLAYER)) wander(s, c, 6, 4, 1);
            } else c.gazes = std::max(c.gazes, 2);
            return;
        }
        if (c.idle >= 100 || s.dice.roll(100) != 0) return;
        if (c.has_home && from_home > STAYS_NEAR * STAYS_NEAR) { go(s, c, { c.home[0], c.home[1], c.home[2] }, 6, 1, LOOKS_FOR_PLAYER); return; }
        wander(s, c, 10, 5, 1);
    }
    static bool is_shut(uint16_t block) { return shape_of(block) == Shape::DOOR && opens_by_hand(block) && !is_open(block); }
    // Both halves of a door open or shut.
    static bool swing_door(Stage &s, int x, int y, int z, bool open) {
        const uint16_t block = s.ground.get(x, y, z);
        if (block == Ground::UNKNOWN || shape_of(block) != Shape::DOOR || is_open(block) == open) return false;
        const int other = is_upper_door(block) ? y - 1 : y + 1;
        const uint16_t half = s.ground.get(x, other, z);
        if (half != other_door_half(block) || !s.ground.set(x, y, z, with_open(block, open))) return false;
        s.ground.set(x, other, z, with_open(half, open));
        s.noises.note(Noise::SWINGS, block, x + 0.5, y + 0.5, z + 0.5, open ? 1.0f : 0.0f);
        return true;
    }
    void shut_door(Stage &s, Creature &c) {
        if (!c.at_door) return;
        const double x = c.door[0] + 0.5 - c.x, z = c.door[2] + 0.5 - c.z;
        if (x * x + z * z < 1.3 * 1.3 && !c.way.empty()) return;
        const Box there{ { double(c.door[0]), double(c.door[1]), double(c.door[2]) }, { c.door[0] + 1.0, c.door[1] + 2.0, c.door[2] + 1.0 } };
        if (x * x + z * z < 36 && ((s.player.is_there && overlap(there, s.player.box())) || std::any_of(all.begin(), all.end(), [&](const Creature &other) { return overlap(there, other.box()); }))) return;
        swing_door(s, c.door[0], c.door[1], c.door[2], false);
        c.at_door = false;
    }
    // Whether there is something for a sheep to eat, and what becomes of it.
    static bool feeds(Stage &s, const Creature &c) { return block_at(s, c.x, c.y + 0.1, c.z) == GRASS || block_at(s, c.x, c.y - 0.5, c.z) == TURF; }
    static void eat(Stage &s, Creature &c) {
        if (!feeds(s, c)) return;
        const int x = int(std::floor(c.x)), z = int(std::floor(c.z));
        const bool grass = block_at(s, c.x, c.y + 0.1, c.z) == GRASS;
        const int y = int(std::floor(grass ? c.y + 0.1 : c.y - 0.5));
        if (!s.ground.set(x, y, z, grass ? uint16_t(AIR) : uint16_t(SOIL))) { ++c.eats; return; } // It takes another bite in the next tick.
        s.noises.note(Noise::BREAKS, grass ? uint16_t(GRASS) : uint16_t(TURF), x + 0.5, y + 0.5, z + 0.5);
        c.shorn = false;
        if (c.young > 0) c.young = std::max(c.young - 1200, 1);
    }

    static bool sees(Stage &s, const Creature &c, const Player &p) {
        const double from[3] = { c.x, c.y + c.eyes(), c.z }, way[3] = { p.x - c.x, p.y + p.eyes - from[1], p.z - c.z };
        return !first_solid([&s](int i, int j, int k) { return s.ground.get(i, j, k); }, from, way).happens();
    }
    void calm(Creature &c) {
        c.angry = false;
        c.unseen = c.draws = c.volley = c.stared = 0;
        c.circles = -1;
        c.way.clear();
    }
    // False once it is gone.
    bool hunt(Stage &s, Creature &c, Steps &steps, double from_player) {
        const Player &p = s.player;
        const double sees_for = c.type().sees * (p.sneaks ? 0.8 : 1);
        const bool may = p.is_there && p.is_prey && s.difficulty != PEACEFUL;
        const bool in_reach = may && from_player < (c.angry ? c.type().sees : sees_for) * (c.angry ? c.type().sees : sees_for);
        if (c.species == ENDER_WALKER) { walk_by(s, c, steps, in_reach, from_player); return true; }
        if (c.species == CITY_GUARD) { watch(s, c, may, from_player); return true; }
        const bool visible = in_reach && (c.angry || s.dice.roll(10) == 0) && sees(s, c, p);
        // Spiders leave everybody alone as long as it is bright.
        if (!c.angry && visible && (!is_spider(c.species) || light_on(s, c) < 12)) { c.angry = true; c.unseen = 0; c.next_way = 0; c.next_blow = 0; }
        else if (c.angry) {
            c.unseen = visible ? std::min(c.unseen, 0) : c.unseen + 1;
            if (!may || (!in_reach && c.unseen >= 0) || c.unseen > 60 || (is_spider(c.species) && c.scared == 0 && light_on(s, c) >= 12 && s.dice.roll(100) == 0)) calm(c);
        }
        if (c.species == SMOULDER) {
            c.swells = c.lit || (c.angry && visible && from_player < (c.swells ? 49 : 9));
            if (c.swells && c.fuse == 0) hear(s, c, Noise::HISSES);
            c.fuse = std::max(c.fuse + (c.swells ? 1 : -1), 0);
            if (c.fuse >= Creature::FUSE) {
                s.bursts.push_back({ c.x, c.y, c.z, 3, Harm::BURST });
                return false;
            }
            if (c.swells) { c.way.clear(); return true; }
        }
        if (!c.angry) {
            if (c.way.empty() && c.species == SKELETON && c.burns > 0 && s.darkness < 4) { wander(s, c, 10, 3, 1, true); return true; }
            if (c.way.empty() && c.idle < 100 && s.dice.roll(120) == 0) wander(s, c, 10, 7, is_spider(c.species) ? 0.8f : 1);
            return true;
        }
        if (c.species == SKELETON) aim(s, c, steps, visible, from_player);
        else if (c.species == BLAZE) hover(s, c, steps, visible, from_player);
        else chase(s, c, steps, visible, from_player);
        if (c.wakes > 0 && --c.wakes == 0) call_friends(s, c);
        return true;
    }

    // ---- Ender walkers ----

    // Whether the player looks right into its eyes. The farther away, the better they have to aim.
    static bool is_stared_at(Stage &s, const Creature &c) {
        const Player &p = s.player;
        const double x = c.x - p.x, y = c.y + c.eyes() - p.y - p.eyes, z = c.z - p.z, length = std::max(std::sqrt(x * x + y * y + z * z), 0.1);
        const double flat = std::cos(p.pitch), along = (-std::sin(p.yaw) * flat * x + std::sin(p.pitch) * y - std::cos(p.yaw) * flat * z) / length;
        return along > 1 - 0.025 / length && sees(s, c, p);
    }
    // In a moment it is somewhere else: on the first ground below a place, if it fits in there and stands dry.
    static bool vanish_to(Stage &s, Creature &c, double x, double y, double z) {
        const int i = int(std::floor(x)), k = int(std::floor(z));
        int j = int(std::floor(y));
        const auto holds = [&](int up) { const uint16_t b = s.ground.get(i, up, k); return b == Ground::UNKNOWN || is_solid(b) || liquid_in(b) != Liquid::NONE; };
        while (j > s.bottom && !holds(j - 1)) --j;
        const uint16_t below = s.ground.get(i, j - 1, k);
        if (j <= s.bottom || below == Ground::UNKNOWN || !is_solid(below) || Paths::hurts(below) || !Paths::fits(s.ground, walker_of(c), i, j, k) || is_water(s.ground.get(i, j, k))) return false;
        hear(s, c, Noise::VANISHES);
        for (int n = 0; n < 40; ++n) {
            const double share = s.dice.roll(1000) / 1000.0;
            s.chips.mote(c.x + (i + 0.5 - c.x) * share, c.y + (j - c.y) * share + c.high() * s.dice.roll(1000) / 1000.0, c.z + (k + 0.5 - c.z) * share, s.dice);
        }
        c.x = i + 0.5;
        c.y = j;
        c.z = k + 0.5;
        c.speed[0] = c.speed[1] = c.speed[2] = c.fallen = 0;
        c.before = c.pose();
        c.way.clear();
        c.light_age = 1 << 20;
        hear(s, c, Noise::VANISHES);
        return true;
    }
    // Anywhere within so many blocks.
    static bool stray(Stage &s, Creature &c, int reach = 32) {
        const auto off = [&] { return (s.dice.roll(2000 * reach) - 1000 * reach) / 1000.0; };
        const double x = c.x + off(), y = c.y + off(), z = c.z + off();
        return vanish_to(s, c, x, y, z);
    }
    // It minds its own business until somebody looks into its eyes. Then it is after them, wherever they go, and
    // stands still only as long as they keep looking.
    void walk_by(Stage &s, Creature &c, Steps &steps, bool in_reach, double from_player) {
        const Player &p = s.player;
        const bool stares = in_reach && is_stared_at(s, c);
        // It does not stay where the sun shines on it.
        if (s.darkness < 4 && c.sun > 11 && s.dice.roll(30000) < (light_on(s, c) / 15 - 0.4) * 2000 && s.sees_sky(int(std::floor(c.x)), int(std::floor(c.y + c.eyes())), int(std::floor(c.z)))) { calm(c); stray(s, c); return; }
        if (!c.angry) {
            c.stared = stares ? c.stared + 1 : 0;
            if (c.stared > 5) {
                c.angry = true;
                c.strays = c.next_way = c.next_blow = 0;
                hear(s, c, Noise::SCREAMS);
            } else if (stares) { c.way.clear(); c.at_player = true; c.gazes = 2; }
            else if (c.way.empty() && c.idle < 100 && s.dice.roll(120) == 0) wander(s, c, 10, 7, 1);
            return;
        }
        if (!in_reach) { calm(c); return; }
        if (stares) {
            c.strays = 0;
            if (from_player < 16) stray(s, c);
            else if (from_player < 256) { c.way.clear(); return; }
        } else if (from_player > 256 && ++c.strays > 30) {
            // Right to them, or almost.
            const double x = c.x - p.x, y = c.y + c.high() / 2 - p.y - p.eyes, z = c.z - p.z, length = std::max(std::sqrt(x * x + y * y + z * z), 0.1);
            const auto off = [&s](int most) { return (s.dice.roll(1000 * most) - 500 * most) / 1000.0; };
            if (vanish_to(s, c, c.x + off(8) - x / length * 16, c.y + off(16) - y / length * 16, c.z + off(8) - z / length * 16)) { c.strays = 0; return; }
        }
        chase(s, c, steps, sees(s, c, p), from_player);
    }

    // ---- Blazes ----

    // It rises above whoever it is after, throws three balls of fire at them and then has to wait for five seconds. Those who
    // come too near get burnt.
    void hover(Stage &s, Creature &c, Steps &steps, bool visible, double from_player) {
        const Player &p = s.player;
        const auto off = [&s](double most) { return most * (s.dice.roll(1000) - s.dice.roll(1000)) / 1000.0; }; // Seldom far.
        if (--c.next_way <= 0) { c.next_way = 100; c.hovers = 0.5 + off(6.891); }
        if (p.y + p.eyes > c.y + c.eyes() + c.hovers) c.speed[1] += (0.3 - c.speed[1]) * 0.3;
        c.seen = visible ? 0 : c.seen + 1;
        c.next_shot = std::max(c.next_shot - 1, 0);
        const double x = p.x - c.x, y = p.y + p.high / 2 - c.y - c.high() / 2, z = p.z - c.z;
        const bool is_close = from_player < 4;
        if ((is_close && visible) || (!visible && c.seen < 5)) {
            c.yaw = turn_to(c.yaw, towards(x, z), 1.5707963f);
            steps.ahead = steps.speed = speed_of(c);
        }
        if (is_close) {
            c.next_blow = c.next_shot;
            strike_player(s, c, visible, from_player);
            c.next_shot = c.next_blow;
            return;
        }
        if (!visible || c.next_shot > 0) return;
        c.volley = c.volley == 4 ? 0 : c.volley + 1;
        c.next_shot = c.volley == 0 ? 100 : c.volley == 1 ? 60 : 6;
        if (c.volley > 1) {
            const double scatter = 2.297 * std::sqrt(std::sqrt(from_player)) * 0.5;
            s.shoot(c, { x + off(scatter), y, z + off(scatter) });
            hear(s, c, Noise::SHOOTS);
        }
    }

    // ---- City guards ----

    // One opens its shell when somebody comes within 16 blocks, about as high as it is itself, and sends out a spark
    // every few seconds. Otherwise it looks out a little now and then.
    void watch(Stage &s, Creature &c, bool may, double from_player) {
        const Player &p = s.player;
        const double x = p.x - c.x, z = p.z - c.z;
        const bool is_near = may && std::abs(x) < c.type().sees && std::abs(z) < c.type().sees && p.y < c.y + c.high() + 4 && p.y + p.high > c.y - 4;
        if (!c.angry) {
            if (is_near && s.dice.roll(10) == 0 && sees(s, c, p)) { c.angry = true; c.unseen = 0; c.next_shot = 20; }
        } else {
            c.unseen = sees(s, c, p) ? std::min(c.unseen, 0) : c.unseen + 1;
            if (!may || from_player > 256 || c.unseen > 60) calm(c);
        }
        if (c.angry && --c.next_shot <= 0) {
            c.next_shot = 20 + 10 * s.dice.roll(10);
            s.shoot(c, { x, p.y + p.high / 2 - c.y - c.high() / 2, z });
            hear(s, c, Noise::SHOOTS);
        }
        if (c.angry) c.peeks = 0;
        else if (c.peeks > 0) --c.peeks;
        else if (c.opens <= 0 && s.dice.roll(40) == 0) c.peeks = 20 * (1 + s.dice.roll(3));
    }
    // It never moves, except when nothing holds it any more.
    static void sit(Stage &s, Creature &c) {
        const float was = c.opens, to = c.dying > 0 ? 0.0f : c.angry ? 1.0f : c.peeks > 0 ? 0.3f : 0.0f;
        c.opens = to > was ? std::min(was + 0.05f, to) : std::max(was - 0.05f, to);
        if (was <= 0 && c.opens > 0) hear(s, c, Noise::OPENS);
        if (was > 0 && c.opens <= 0) hear(s, c, Noise::SHUTS);
        c.swing = c.opens;
        c.stride += 0.05f + 0.2f * c.opens;
        c.speed[0] = c.speed[2] = c.fallen = 0;
        c.grounded = true;
        const uint16_t below = block_at(s, c.x, c.y - 0.2, c.z);
        if (below == Ground::UNKNOWN || is_solid(below)) return;
        for (int n = 0; n < 5; ++n) if (stray(s, c, 8)) return;
        // There is no other place, so it falls down.
        c.y -= 0.4;
        c.y = std::max(c.y, std::floor(c.y) + (is_solid(block_at(s, c.x, c.y, c.z)) ? 1 : 0));
    }

    // ---- Silverfish ----

    // The others come out of the walls around it, one after the other until one of two is enough.
    void call_friends(Stage &s, const Creature &c) {
        const int x = int(std::floor(c.x)), y = int(std::floor(c.y)), z = int(std::floor(c.z));
        for (int up = 0; up <= 5; ++up) for (const int j : { y + up, y - up }) for (int k = z - 10; k <= z + 10; ++k) for (int i = x - 10; i <= x + 10; ++i) {
            const uint16_t block = s.ground.get(i, j, k);
            if (block == Ground::UNKNOWN || !is_infested(block)) continue;
            woken.push_back({ i, j, k });
            if (s.dice.roll(2) == 0) return;
        }
    }
    // Runs after the player and hits them.
    void chase(Stage &s, Creature &c, Steps &steps, bool visible, double from_player) {
        const Player &p = s.player;
        follow_player(s, c, visible, from_player);
        if (is_spider(c.species) && c.way.empty() && from_player > 1) {
            // Where there is no way on it goes straight ahead, up a wall if there is one.
            c.yaw = turn_to(c.yaw, towards(p.x - c.x, p.z - c.z), 1.5707963f);
            steps.ahead = steps.speed = speed_of(c);
        }
        if (is_spider(c.species) && c.grounded && from_player > 4 && from_player < 16 && s.dice.roll(5) == 0) {
            const double x = p.x - c.x, z = p.z - c.z, length = std::max(std::sqrt(x * x + z * z), 1e-3);
            c.speed[0] = x / length * 0.4 + c.speed[0] * 0.2;
            c.speed[1] = 0.4;
            c.speed[2] = z / length * 0.4 + c.speed[2] * 0.2;
        }
        if (c.next_blow > 0) --c.next_blow;
        strike_player(s, c, visible, from_player);
    }
    // If it can reach them, and has had its rest.
    void strike_player(Stage &s, Creature &c, bool visible, double from_player) {
        const Player &p = s.player;
        const double reach = is_spider(c.species) ? 4 + BODY_WIDE : c.species == BLAZE ? 4 : 4 * c.wide() * c.wide() + BODY_WIDE;
        if (c.type().points <= 0 || !visible || from_player > reach || c.next_blow > 0) return;
        c.next_blow = 20;
        c.strikes = Creature::STRIKES_FOR;
        const double from[3] = { c.x, c.y, c.z }, x = p.x - c.x, z = p.z - c.z, length = std::max(std::sqrt(x * x + z * z), 1e-3);
        const bool blocked = p.shields(from);
        // The small ones from the mines have poison, on Normal for seven seconds and on Hard for fifteen.
        const int poison = c.species != CAVE_SPIDER || blocked ? 0 : s.difficulty == HARD ? 300 : s.difficulty == NORMAL ? 140 : 0;
        const Harm by = is_spider(c.species) ? Harm::SPIDER : c.species == ENDER_WALKER ? Harm::WALKER : c.species == BLAZE ? Harm::BLAZE : c.species == CHARRED_SKELETON ? Harm::CHARRED : c.species == SILVERFISH ? Harm::SILVERFISH : Harm::ZOMBIE;
        s.attacks.push_back({ by, c.type().points, { c.x, c.y, c.z }, { x / length * SHOVE, SHOVE, z / length * SHOVE }, blocked, poison, c.species == CHARRED_SKELETON && !blocked ? 200 : 0 });
        if (blocked) shove(c, SPRINT_SHOVE, -x, -z);
    }
    void follow_player(Stage &s, Creature &c, bool visible, double from_player) {
        const Player &p = s.player;
        if (c.next_way > 0) --c.next_way;
        const double x = p.x - c.headed_for[0], y = p.y - c.headed_for[1], z = p.z - c.headed_for[2];
        if (c.next_way > 0 || !visible || s.looks <= 0 || (!c.way.empty() && x * x + y * y + z * z < 1 && s.dice.roll(20) != 0)) return;
        c.headed_for[0] = p.x;
        c.headed_for[1] = p.y;
        c.headed_for[2] = p.z;
        c.next_way = 4 + s.dice.roll(7) + (from_player > 1024 ? 10 : from_player > 256 ? 5 : 0);
        // Whoever jumps comes down again.
        Paths::Cell to{ int(std::floor(p.x)), int(std::floor(p.y + 0.5)), int(std::floor(p.z)) };
        for (int down = 0; down < 4 && Paths::is_free(s.ground.get(to.x, to.y - 1, to.z)); ++down) --to.y;
        if (!go(s, c, to, 0, 1, LOOKS_FOR_PLAYER)) c.next_way += 15;
        // The last bit leads right to them.
        if (from_player < 4 && c.way.empty()) c.way.push_back(to);
    }
    // Keeps its distance, circles around the player and shoots at them.
    void aim(Stage &s, Creature &c, Steps &steps, bool visible, double from_player) {
        constexpr double REACH = 15 * 15;
        if (visible != (c.seen > 0)) c.seen = 0;
        c.seen += visible ? 1 : -1;
        if (from_player <= REACH && c.seen >= 20) {
            c.way.clear();
            ++c.circles;
        } else {
            follow_player(s, c, visible, from_player);
            c.circles = -1;
        }
        if (c.circles >= 20) {
            if (s.dice.roll(10) < 3) c.to_the_left = !c.to_the_left;
            if (s.dice.roll(10) < 3) c.backwards = !c.backwards;
            c.circles = 0;
        }
        if (c.circles >= 0) {
            if (from_player > REACH * 0.75) c.backwards = false;
            else if (from_player < REACH * 0.25) c.backwards = true;
            c.yaw = turn_to(c.yaw, towards(s.player.x - c.x, s.player.z - c.z), 0.52f);
            steps.ahead = c.backwards ? -0.5 : 0.5;
            steps.aside = c.to_the_left ? -0.5 : 0.5;
            steps.speed = 0.25 * speed_of(c);
            // It does not walk backwards over an edge or into anything.
            const double sine = std::sin(c.yaw), cosine = std::cos(c.yaw), x = -sine * steps.ahead + cosine * steps.aside, z = -cosine * steps.ahead - sine * steps.aside;
            const Paths::Cell there{ int(std::floor(c.x + x)), int(std::floor(c.y + 0.1)), int(std::floor(c.z + z)) };
            if (!Paths::fits(s.ground, walker_of(c), there.x, there.y, there.z) || !Paths::rests(s.ground, walker_of(c), there.x, there.y, there.z)) { steps.ahead = 1; steps.aside = 0; }
        }
        if (c.draws > 0) {
            if (!visible && c.seen < -60) c.draws = 0;
            else if (visible && ++c.draws > DRAWN) {
                c.draws = 0;
                c.next_shot = s.difficulty == HARD ? 20 : 40;
                // Aimed a little too high, because arrows fall.
                const double from_y = c.y + c.eyes() - 0.1, x = s.player.x - c.x, y = s.player.y + s.player.high / 3 - from_y, z = s.player.z - c.z;
                s.shoot(c, { x, y + std::sqrt(x * x + z * z) * 0.2, z });
                hear(s, c, Noise::SHOOTS);
            }
        } else if (--c.next_shot <= 0 && c.seen >= -60) c.draws = 1;
    }

    // Along its way, from cell to cell.
    static void walk(Stage &s, Creature &c, Steps &steps) {
        const double wide = c.wide(), close = wide > 0.75 ? wide / 2 : 0.75 - wide / 2, middle = wide > 1 ? 1 : 0.5;
        while (c.next < c.way.size()) {
            const Paths::Cell &to = c.way[c.next];
            if (std::abs(to.x + middle - c.x) < close && std::abs(to.z + middle - c.z) < close && std::abs(to.y - c.y) < 1) ++c.next;
            else break;
        }
        if (c.next >= c.way.size()) { c.way.clear(); return; }
        const Paths::Cell &to = c.way[c.next];
        if (c.species == VILLAGER) for (const Paths::Cell &cell : { to, cell_of(c) }) if (is_shut(s.ground.get(cell.x, cell.y, cell.z)) && swing_door(s, cell.x, cell.y, cell.z, true)) {
            c.at_door = true;
            c.door[0] = cell.x;
            c.door[1] = cell.y;
            c.door[2] = cell.z;
        }
        // Low things need no jump.
        const uint16_t ground = s.ground.get(to.x, to.y - 1, to.z);
        const double low = ground != Ground::UNKNOWN && Paths::carries(ground) ? 1 - std::min(box_of(ground).to[1], 1.0) : 0;
        const double x = to.x + middle - c.x, y = to.y - low - c.y, z = to.z + middle - c.z;
        c.yaw = turn_to(c.yaw, towards(x, z), 1.5707963f);
        steps.ahead = steps.speed = speed_of(c) * c.pace;
        if (y > 0.6 && x * x + z * z < std::max(1.0, wide)) steps.jumps = true;
        if (++c.tries % 100 != 0) return;
        // Whoever does not get on gives up.
        const double a = c.x - c.tried_from[0], b = c.y - c.tried_from[1], d = c.z - c.tried_from[2];
        if (a * a + b * b + d * d < 2.25) { c.way.clear(); steps = Steps(); return; }
        c.tried_from[0] = c.x;
        c.tried_from[1] = c.y;
        c.tried_from[2] = c.z;
    }

    // ---- Moving -----------------------------------------------------------------

    static double grip_of(uint16_t below) { return below == ICE || below == PACKED_ICE ? 0.98 : below == BLUE_ICE ? 0.989 : 0.6; }
    static void push(Creature &c, double ahead, double aside, double strength) {
        const double length = std::sqrt(ahead * ahead + aside * aside);
        if (length < 1e-4) return;
        const double share = strength / std::max(length, 1.0), sine = std::sin(c.yaw), cosine = std::cos(c.yaw);
        c.speed[0] += (-sine * ahead + cosine * aside) * share;
        c.speed[2] += (-cosine * ahead - sine * aside) * share;
    }
    void travel(Stage &s, Creature &c, const Steps &steps) {
        const auto get = [&s](int i, int j, int k) { const uint16_t b = s.ground.get(i, j, k); return b == Ground::UNKNOWN ? uint16_t(BEDROCK) : b; };
        const bool wet = (c.felt & IN_WATER) != 0, molten = (c.felt & IN_LAVA) != 0 && !wet, climbs = is_spider(c.species) && c.blocked;
        const double was = c.y;
        if (wet || molten) {
            // How far it stands in there, and where that runs.
            const int x = int(std::floor(c.x)), y = int(std::floor(c.y + 0.01)), z = int(std::floor(c.z));
            const Liquid kind = wet ? Liquid::WATER : Liquid::LAVA;
            double deep = std::max(0.0, y + double(height_in(get, x, y, z, kind)) - c.y);
            if (liquid_in(get(x, y + 1, z)) == kind) deep = y + 1 + double(height_in(get, x, y + 1, z, kind)) - c.y;
            float way_x, way_z;
            current(get, x, y, z, way_x, way_z);
            c.speed[0] += way_x * (wet ? 0.014 : 0.0024);
            c.speed[2] += way_z * (wet ? 0.014 : 0.0024);
            c.fallen = wet ? 0 : c.fallen * 0.5;
            const double over = c.eyes() < 0.4 ? 0 : 0.4;
            if (steps.jumps) {
                if (!c.grounded || deep > over) c.speed[1] += 0.04;
                else jump(c);
            }
            push(c, steps.ahead * 0.98, steps.aside * 0.98, 0.02);
            move(s, c, get);
            const double drag = wet ? 0.8 : 0.5;
            c.speed[0] *= drag;
            c.speed[1] = (c.blocked && climbs ? 0.2 : c.speed[1]) * (wet ? 0.8 : 0.5) - (wet ? GRAVITY / 16 : GRAVITY / 4);
            c.speed[2] *= drag;
            // At a bank it climbs out.
            if (c.blocked) {
                Box ahead = c.box();
                const double way[3] = { c.speed[0], c.speed[1] + 0.6 - c.y + was, c.speed[2] };
                for (int a = 0; a < 3; ++a) { ahead.from[a] += way[a]; ahead.to[a] += way[a]; }
                if (is_clear(get, ahead)) c.speed[1] = 0.3;
            }
        } else {
            if (steps.jumps) { if (c.grounded && c.rests == 0) jump(c); }
            const double grip = c.grounded ? grip_of(get(int(std::floor(c.x)), int(std::floor(c.y - 0.5)), int(std::floor(c.z)))) : 1;
            push(c, steps.ahead * 0.98, steps.aside * 0.98, c.grounded ? steps.speed * 0.216 / (grip * grip * grip) : 0.02);
            if (climbs) for (int a = 0; a < 3; ++a) c.speed[a] = a == 1 ? std::max(c.speed[a], -0.15) : std::clamp(c.speed[a], -0.15, 0.15);
            const double hold = grip * 0.91;
            // Spiders do not mind their webs.
            const bool caught = (c.felt & IN_WEB) != 0 && !is_spider(c.species), stuck = caught || (c.felt & (IN_BUSH | SINKS_IN_POWDER)) != 0;
            if (stuck) { c.speed[0] *= caught ? 0.25 : 0.8; c.speed[1] *= caught ? 0.05 : 0.75; c.speed[2] *= caught ? 0.25 : 0.8; }
            move(s, c, get);
            if (stuck) for (int a = 0; a < 3; ++a) c.speed[a] = 0;
            if (is_spider(c.species) && c.blocked) c.speed[1] = 0.2;
            c.speed[0] *= hold;
            c.speed[1] = (c.speed[1] - GRAVITY) * 0.98;
            c.speed[2] *= hold;
            if ((c.species == CHICKEN || c.species == BLAZE) && !c.grounded && c.speed[1] < 0) c.speed[1] *= 0.6;
        }
        const double x = c.x - c.before.x, z = c.z - c.before.z;
        const double went = std::sqrt(x * x + z * z);
        c.swing += (float(std::min(went * 4, 1.0)) - c.swing) * 0.4f;
        c.stride += c.swing;
        // Three steps on five blocks. Whoever is in the air has to come down first.
        c.walked += float(went) * 0.6f;
        if (c.walked <= 1 || c.dying > 0) return;
        const uint16_t onto = block_at(s, c.x, c.y - 0.2, c.z);
        if (onto == AIR || onto == Ground::UNKNOWN) return;
        c.walked -= std::floor(c.walked);
        if (!wet && !molten) hear(s, c, Noise::STEPS, 1, onto);
    }
    static void jump(Creature &c) {
        c.speed[1] = 0.42;
        c.rests = 10;
    }
    template <class Get>
    static bool is_clear(const Get &get, const Box &body) {
        for (int z = int(std::floor(body.from[2])); z <= int(std::floor(body.to[2])); ++z) for (int x = int(std::floor(body.from[0])); x <= int(std::floor(body.to[0])); ++x)
            for (int y = int(std::floor(body.from[1])); y <= int(std::floor(body.to[1])); ++y) if (const uint16_t b = get(x, y, z); is_solid(b) || liquid_in(b) != Liquid::NONE) return false;
        return true;
    }
    template <class Get>
    void move(Stage &s, Creature &c, const Get &get) {
        double way[3] = { c.speed[0], c.speed[1], c.speed[2] };
        slide_and_step(get, c.box(), way, c.grounded);
        const auto stops = [&](int a) { return std::abs(way[a] - c.speed[a]) > 1e-9; };
        c.x += way[0];
        c.y += way[1];
        c.z += way[2];
        c.blocked = stops(0) || stops(2);
        c.grounded = c.speed[1] < 0 && way[1] > c.speed[1] + 1e-9;
        if (stops(0)) c.speed[0] = 0;
        if (stops(2)) c.speed[2] = 0;
        if (std::abs(way[1] - c.speed[1]) > 1e-9) c.speed[1] = 0;
        if (way[1] < 0) c.fallen -= way[1];
        if (!c.grounded) return;
        const uint16_t onto = block_at(s, c.x, c.y - 0.2, c.z);
        if (c.wide() * c.wide() * c.high() > 0.512 && Growing::tramples(onto, c.fallen, s.dice)) s.trample(int(std::floor(c.x)), int(std::floor(c.y - 0.2)), int(std::floor(c.z)));
        if (c.fallen > 3 && c.species != CHICKEN && c.species != BLAZE) {
            const float points = float(Life::cost_of_fall(c.fallen, onto));
            if (hurt(s, c, onto == STALAGMITE_TIP ? Harm::SPIKE : Harm::FALL, points) && points > 0) hear(s, c, Noise::FALLS, points, onto);
        }
        c.fallen = 0;
    }

    // Whoever stands in the same place pushes the other away.
    void crowd(Stage &s) {
        const auto shares = [](double &x, double &z) {
            const double most = std::max(std::abs(x), std::abs(z));
            if (most < 0.01) return false;
            const double root = std::sqrt(most), weight = std::min(1 / root, 1.0) * 0.05 / root;
            x *= weight;
            z *= weight;
            return true;
        };
        for (size_t i = 0; i < all.size(); ++i) {
            Creature &a = all[i];
            if (a.dying > 0) continue;
            const Box box = a.box();
            for (size_t j = i + 1; j < all.size(); ++j) {
                Creature &b = all[j];
                if (std::abs(a.x - b.x) > 1.5 || std::abs(a.z - b.z) > 1.5 || b.dying > 0 || !overlap(box, b.box())) continue;
                double x = b.x - a.x, z = b.z - a.z;
                if (!shares(x, z)) continue;
                if (!is_rooted(a.species)) { a.speed[0] -= 2 * x; a.speed[2] -= 2 * z; }
                if (!is_rooted(b.species)) { b.speed[0] += 2 * x; b.speed[2] += 2 * z; }
            }
            if (!s.player.is_there || !overlap(box, s.player.box())) continue;
            double x = s.player.x - a.x, z = s.player.z - a.z;
            if (!shares(x, z)) continue;
            a.speed[0] -= 2 * x;
            a.speed[2] -= 2 * z;
            if (s.player.is_prey) s.attacks.push_back({ Harm::UNHURT, 0, { a.x, a.y, a.z }, { 2 * x, 0, 2 * z }, false });
        }
    }

    // Where it looks, and which way its body follows.
    void look(Stage &s, Creature &c, double from_player) {
        const Player &p = s.player;
        if (c.angry) { c.at_player = true; c.gazes = 1; }
        else if (c.gazes > 0) { if (--c.gazes == 0) c.at_player = false; }
        else if (c.eats == 0 && c.idle < 100) {
            const double notices = c.type().hunts ? 64 : 36;
            if (from_player < notices && s.dice.roll(50) == 0) { c.at_player = true; c.gazes = 40 + s.dice.roll(40); }
            else if (c.way.empty() && s.dice.roll(50) == 0) { c.at_player = false; c.gaze = c.body + float(s.dice.roll(200) - 100) / 100 * 1.4f; c.gazes = 20 + s.dice.roll(20); }
        }
        float to = c.body, up = 0;
        if (c.gazes > 0 && c.at_player && p.is_there) {
            const double x = p.x - c.x, y = p.y + p.eyes - c.y - c.eyes(), z = p.z - c.z;
            to = towards(x, z);
            up = float(std::atan2(y, std::sqrt(x * x + z * z)));
        } else if (c.gazes > 0 && !c.at_player) to = c.gaze;
        const float quick = c.angry ? 0.52f : 0.175f;
        c.head = turn_to(c.head, to, quick);
        c.nod = std::clamp(c.nod + std::clamp(up - c.nod, -quick, quick), -1.0f, 1.0f);
        const double x = c.x - c.before.x, z = c.z - c.before.z;
        if (x * x + z * z > 2.5e-5 || !c.way.empty() || c.circles >= 0) c.body += turned(c.yaw - c.body) * 0.3f;
        else {
            // The body follows a head that has turned far.
            const float off = turned(c.head - c.body);
            if (std::abs(off) > 0.87f) c.body += off > 0 ? 0.12f : -0.12f;
            c.yaw = c.body;
        }
        c.head = c.body + std::clamp(turned(c.head - c.body), -1.31f, 1.31f);
    }

    Paths paths;
    std::vector<char> gone;
    size_t first = 0;
    uint32_t counted = 0;
};
} // namespace cairn
