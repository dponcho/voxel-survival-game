#include "cairn_life.h"
#include "core/object/class_db.h"

static_assert(int(CairnLife::THE_VOID) == int(cairn::Harm::THE_VOID) && int(CairnLife::STARVING) == int(cairn::Harm::STARVING) && int(CairnLife::BLOW) == int(cairn::Harm::BLOW) && int(CairnLife::SPARK) == int(cairn::Harm::SPARK));

void CairnLife::_bind_methods() {
    ClassDB::bind_method(D_METHOD("tick", "felt", "moves"), &CairnLife::tick);
    ClassDB::bind_method(D_METHOD("land", "fallen", "onto"), &CairnLife::land);
    ClassDB::bind_method(D_METHOD("hurt", "by", "points"), &CairnLife::hurt);
    ClassDB::bind_method(D_METHOD("wear", "armour", "toughness", "warm"), &CairnLife::wear);
    ClassDB::bind_method(D_METHOD("take_wear"), &CairnLife::take_wear);
    ClassDB::bind_method(D_METHOD("set_difficulty", "value"), &CairnLife::set_difficulty);
    ClassDB::bind_method(D_METHOD("get_difficulty"), &CairnLife::get_difficulty);
    ClassDB::bind_method(D_METHOD("sprint", "metres"), &CairnLife::sprint);
    ClassDB::bind_method(D_METHOD("swim", "metres"), &CairnLife::swim);
    ClassDB::bind_method(D_METHOD("jump", "sprinting"), &CairnLife::jump);
    ClassDB::bind_method(D_METHOD("mine"), &CairnLife::mine);
    ClassDB::bind_method(D_METHOD("wants", "item"), &CairnLife::wants);
    ClassDB::bind_method(D_METHOD("eat", "item", "luck"), &CairnLife::eat, DEFVAL(99));
    ClassDB::bind_method(D_METHOD("strike"), &CairnLife::strike);
    ClassDB::bind_method(D_METHOD("renew"), &CairnLife::renew);
    ClassDB::bind_method(D_METHOD("put_out"), &CairnLife::put_out);
    ClassDB::bind_method(D_METHOD("get_health"), &CairnLife::get_health);
    ClassDB::bind_method(D_METHOD("get_hunger"), &CairnLife::get_hunger);
    ClassDB::bind_method(D_METHOD("get_saturation"), &CairnLife::get_saturation);
    ClassDB::bind_method(D_METHOD("get_air"), &CairnLife::get_air);
    ClassDB::bind_method(D_METHOD("get_frost"), &CairnLife::get_frost);
    ClassDB::bind_method(D_METHOD("is_burning"), &CairnLife::is_burning);
    ClassDB::bind_method(D_METHOD("is_sick"), &CairnLife::is_sick);
    ClassDB::bind_method(D_METHOD("is_poisoned"), &CairnLife::is_poisoned);
    ClassDB::bind_method(D_METHOD("get_armour"), &CairnLife::get_armour);
    ClassDB::bind_method(D_METHOD("get_lent"), &CairnLife::get_lent);
    ClassDB::bind_method(D_METHOD("poison", "ticks"), &CairnLife::poison);
    ClassDB::bind_method(D_METHOD("wither", "ticks"), &CairnLife::wither);
    ClassDB::bind_method(D_METHOD("catch_fire", "ticks"), &CairnLife::catch_fire);
    ClassDB::bind_method(D_METHOD("lift", "ticks"), &CairnLife::lift);
    ClassDB::bind_method(D_METHOD("is_lifted"), &CairnLife::is_lifted);
    ClassDB::bind_method(D_METHOD("is_withered"), &CairnLife::is_withered);
    ClassDB::bind_method(D_METHOD("is_dead"), &CairnLife::is_dead);
    ClassDB::bind_method(D_METHOD("can_sprint"), &CairnLife::can_sprint);
    ClassDB::bind_method(D_METHOD("get_harm"), &CairnLife::get_harm);
    ClassDB::bind_method(D_METHOD("get_hits"), &CairnLife::get_hits);
    ClassDB::bind_method(D_METHOD("describe"), &CairnLife::describe);
    ClassDB::bind_method(D_METHOD("restore", "saved"), &CairnLife::restore);
    BIND_CONSTANT(FULL);
    BIND_CONSTANT(BREATH);
    BIND_CONSTANT(FROZEN);
    BIND_ENUM_CONSTANT(IN_WATER);
    BIND_ENUM_CONSTANT(UNDER_WATER);
    BIND_ENUM_CONSTANT(IN_LAVA);
    BIND_ENUM_CONSTANT(IN_FIRE);
    BIND_ENUM_CONSTANT(IN_SOUL_FIRE);
    BIND_ENUM_CONSTANT(ON_MAGMA);
    BIND_ENUM_CONSTANT(AT_CACTUS);
    BIND_ENUM_CONSTANT(IN_BUSH);
    BIND_ENUM_CONSTANT(IN_POWDER);
    BIND_ENUM_CONSTANT(SINKS_IN_POWDER);
    BIND_ENUM_CONSTANT(CLIMBS);
    BIND_ENUM_CONSTANT(SMOTHERED);
    BIND_ENUM_CONSTANT(IN_THE_VOID);
    BIND_ENUM_CONSTANT(IN_PORTAL);
    BIND_ENUM_CONSTANT(IN_WEB);
    BIND_ENUM_CONSTANT(IN_POOL);
    BIND_ENUM_CONSTANT(IN_GATEWAY);
    BIND_ENUM_CONSTANT(UNHURT);
    BIND_ENUM_CONSTANT(FALL);
    BIND_ENUM_CONSTANT(SPIKE);
    BIND_ENUM_CONSTANT(DROWNING);
    BIND_ENUM_CONSTANT(LAVA);
    BIND_ENUM_CONSTANT(BURNING);
    BIND_ENUM_CONSTANT(FLAMES);
    BIND_ENUM_CONSTANT(MAGMA);
    BIND_ENUM_CONSTANT(CACTUS);
    BIND_ENUM_CONSTANT(THORNS);
    BIND_ENUM_CONSTANT(SMOTHERING);
    BIND_ENUM_CONSTANT(STARVING);
    BIND_ENUM_CONSTANT(FREEZING);
    BIND_ENUM_CONSTANT(THE_VOID);
    BIND_ENUM_CONSTANT(ZOMBIE);
    BIND_ENUM_CONSTANT(SPIDER);
    BIND_ENUM_CONSTANT(ARROW);
    BIND_ENUM_CONSTANT(BURST);
    BIND_ENUM_CONSTANT(BLAST);
    BIND_ENUM_CONSTANT(POISON);
    BIND_ENUM_CONSTANT(BLOW);
    BIND_ENUM_CONSTANT(WITHERING);
    BIND_ENUM_CONSTANT(WALKER);
    BIND_ENUM_CONSTANT(BLAZE);
    BIND_ENUM_CONSTANT(FIREBALL);
    BIND_ENUM_CONSTANT(CHARRED);
    BIND_ENUM_CONSTANT(SILVERFISH);
    BIND_ENUM_CONSTANT(SPARK);
    BIND_ENUM_CONSTANT(THUNDERBOLT);
    BIND_ENUM_CONSTANT(DETONATION);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "difficulty"), "set_difficulty", "get_difficulty");
}

bool CairnLife::hurt(int by, double points) {
    ERR_FAIL_COND_V(by <= UNHURT || by > DETONATION, false);
    return life.hurt(cairn::Harm(by), float(points));
}
void CairnLife::wear(double armour, double toughness, bool warm) {
    life.armour = float(armour);
    life.toughness = float(toughness);
    life.warm = warm;
}
int CairnLife::take_wear() {
    const int worn = life.worn;
    life.worn = 0;
    return worn;
}

Dictionary CairnLife::describe() const {
    Dictionary d;
    d["health"] = life.health;
    d["hunger"] = life.hunger;
    d["saturation"] = life.saturation;
    d["effort"] = life.effort;
    d["air"] = life.air;
    d["burns"] = life.burns;
    d["frost"] = life.frost;
    d["waited"] = life.waited;
    d["spared"] = life.spared;
    d["harm"] = int(life.harm);
    d["sick"] = life.sick;
    d["poisoned"] = life.poisoned;
    d["withered"] = life.withered;
    d["lifted"] = life.lifted;
    d["mends"] = life.mends;
    d["lent"] = life.lent;
    d["lent_for"] = life.lent_for;
    return d;
}
// What is not there stays as it is. Values that make no sense are brought into range.
void CairnLife::restore(const Dictionary &saved) {
    using cairn::Life;
    const auto read = [&saved](const char *name, double now, double least, double most) {
        const double value = saved.get(name, now);
        return Math::is_finite(value) ? CLAMP(value, least, most) : now;
    };
    life.health = float(read("health", life.health, 0, FULL));
    life.hunger = int(read("hunger", life.hunger, 0, FULL));
    life.saturation = float(read("saturation", life.saturation, 0, life.hunger));
    life.effort = float(read("effort", life.effort, 0, Life::MOST_EFFORT));
    life.air = int(read("air", life.air, -Life::GASPS, BREATH));
    life.burns = int(read("burns", life.burns, -Life::CATCHES_FIRE, Life::LAVA_LASTS));
    life.frost = int(read("frost", life.frost, 0, FROZEN));
    life.waited = int(read("waited", life.waited, 0, 80));
    life.spared = int(read("spared", life.spared, 0, Life::SPARED));
    life.harm = cairn::Harm(int(read("harm", int(life.harm), 0, int(cairn::Harm::DETONATION))));
    life.sick = int(read("sick", life.sick, 0, Life::UPSET_LASTS));
    life.poisoned = int(read("poisoned", life.poisoned, 0, Life::LONGEST_POISON));
    life.withered = int(read("withered", life.withered, 0, Life::LONGEST_WITHER));
    life.lifted = int(read("lifted", life.lifted, 0, Life::LONGEST_LIFT));
    life.mends = int(read("mends", life.mends, 0, Life::MENDS_FOR));
    life.lent = float(read("lent", life.lent, 0, Life::LENT));
    life.lent_for = int(read("lent_for", life.lent_for, 0, Life::LENT_FOR));
}
