#pragma once
#include "../core/survival.h"
#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"
#include "core/variant/type_info.h"

// The player's health, hunger, breath and whatever else survival is about, for the game's
// scripts. The rules are in core/survival.h. Time counts in ticks, 20 in a second.
class CairnLife : public RefCounted {
    GDCLASS(CairnLife, RefCounted);

public:
    // What the body touches, as CairnWorld.feel() reports it. Several can be true at once.
    enum Feeling {
        IN_WATER = cairn::IN_WATER,
        UNDER_WATER = cairn::UNDER_WATER,
        IN_LAVA = cairn::IN_LAVA,
        IN_FIRE = cairn::IN_FIRE,
        IN_SOUL_FIRE = cairn::IN_SOUL_FIRE,
        ON_MAGMA = cairn::ON_MAGMA,
        AT_CACTUS = cairn::AT_CACTUS,
        IN_BUSH = cairn::IN_BUSH,
        IN_POWDER = cairn::IN_POWDER,
        SINKS_IN_POWDER = cairn::SINKS_IN_POWDER,
        CLIMBS = cairn::CLIMBS,
        SMOTHERED = cairn::SMOTHERED,
        IN_THE_VOID = cairn::IN_THE_VOID,
        IN_PORTAL = cairn::IN_PORTAL,
        IN_WEB = cairn::IN_WEB,
        IN_POOL = cairn::IN_POOL,
        IN_GATEWAY = cairn::IN_GATEWAY,
    };
    // What hurt last.
    enum Harm { UNHURT, FALL, SPIKE, DROWNING, LAVA, BURNING, FLAMES, MAGMA, CACTUS, THORNS, SMOTHERING, STARVING, FREEZING, THE_VOID,
        ZOMBIE, SPIDER, ARROW, BURST, BLAST, POISON, BLOW, WITHERING, WALKER, BLAZE, FIREBALL, CHARRED, SILVERFISH, SPARK, THUNDERBOLT, DETONATION };
    static constexpr int FULL = cairn::Life::FULL, BREATH = cairn::Life::BREATH, FROZEN = cairn::Life::FROZEN;

    // One tick passes for somebody who feels this, and who moves sideways or not.
    void tick(int felt, bool moves) { life.tick(felt, moves); }
    // The player lands on a block after falling so far. Returns whether it hurt.
    bool land(double fallen, int onto) { return life.land(fallen, uint16_t(onto)); }
    // Something hits the player and costs so many points, before armour and difficulty. Returns whether it hurt.
    bool hurt(int by, double points);
    // What the player wears: the points of all pieces together, how tough they are, and whether
    // one of them is of leather. take_wear() says how much hits have worn out each of them since.
    void wear(double armour, double toughness, bool warm);
    int take_wear();
    // How dangerous the world is, as in cairn::Difficulty.
    void set_difficulty(int value) { life.difficulty = CLAMP(value, 0, 3); }
    int get_difficulty() const { return life.difficulty; }
    // Effort makes hungry: so many metres of sprinting on the ground and of swimming, a jump
    // from standing or while sprinting, and a block that has been mined.
    void sprint(double metres) { life.exert(float(metres) * cairn::Life::SPRINT_A_METRE); }
    void swim(double metres) { life.exert(float(metres) * cairn::Life::SWIM_A_METRE); }
    void jump(bool sprinting) { life.exert(sprinting ? cairn::Life::SPRINT_JUMP : cairn::Life::JUMP); }
    void mine() { life.exert(cairn::Life::MINE); }
    // Whether the player can eat one of these right now, and what it does. "luck" from 0 to 99
    // decides whether it agrees with them.
    bool wants(int item) const { return life.wants(uint16_t(item)); }
    void eat(int item, int luck) { life.eat(uint16_t(item), luck); }
    // Something poisons the player for so many ticks, or for longer if they are poisoned already.
    void poison(int ticks) { if (!life.is_dead()) life.poisoned = MAX(life.poisoned, MIN(ticks, cairn::Life::LONGEST_POISON)); }
    // The same for withering, and for flames.
    void wither(int ticks) { if (!life.is_dead()) life.withered = MAX(life.withered, MIN(ticks, cairn::Life::LONGEST_WITHER)); }
    // They float upwards for so long.
    void lift(int ticks) { if (!life.is_dead()) life.lifted = MAX(life.lifted, MIN(ticks, cairn::Life::LONGEST_LIFT)); }
    void catch_fire(int ticks) { if (!life.is_dead()) life.burns = MAX(life.burns, MIN(ticks, cairn::Life::LAVA_LASTS)); }
    // A blow is tiring as well.
    void strike() { life.exert(cairn::Life::HIT); }
    // As on the first day, and safe for a moment.
    void renew() { life.renew(); }
    // Puts out the flames, for somebody whom nothing hurts any more.
    void put_out() { life.burns = -cairn::Life::CATCHES_FIRE; }

    double get_health() const { return life.health; }
    int get_hunger() const { return life.hunger; }
    double get_saturation() const { return life.saturation; }
    int get_air() const { return life.air; }
    int get_frost() const { return life.frost; }
    bool is_burning() const { return life.is_burning(); }
    bool is_sick() const { return life.sick > 0; }
    bool is_poisoned() const { return life.poisoned > 0; }
    bool is_withered() const { return life.withered > 0; }
    bool is_lifted() const { return life.lifted > 0; }
    // What a golden apple has lent them, in points.
    double get_lent() const { return life.lent; }
    double get_armour() const { return life.armour; }
    bool is_dead() const { return life.is_dead(); }
    bool can_sprint() const { return life.can_sprint(); }
    int get_harm() const { return int(life.harm); }
    // How often anything has hurt so far.
    int get_hits() const { return life.hits; }

    // For the file, and for tests.
    Dictionary describe() const;
    void restore(const Dictionary &saved);

protected:
    static void _bind_methods();

private:
    cairn::Life life;
};
VARIANT_ENUM_CAST(CairnLife::Feeling);
VARIANT_ENUM_CAST(CairnLife::Harm);
