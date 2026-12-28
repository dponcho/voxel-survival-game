#include "../../native/sandbox_world/core/survival.h"
#include <cassert>
#include <iostream>
#include <map>
#include <tuple>
#include <vector>

using namespace cairn;

static bool is_about(double a, double b, double hair = 1e-3) { return std::abs(a - b) < hair; }

// Some blocks in empty space.
struct Room {
    std::map<std::tuple<int, int, int>, uint16_t> blocks;
    uint16_t operator()(int x, int y, int z) const { const auto at = blocks.find({ x, y, z }); return at == blocks.end() ? uint16_t(AIR) : at->second; }
    uint16_t &at(int x, int y, int z) { return blocks[{ x, y, z }]; }
    int felt(double x, double y, double z, bool firmly = true, double eyes = 1.62) const { return feel(*this, x, y, z, eyes, firmly); }
};

static void check_feelings() {
    for (int b = 1; b < BLOCK_COUNT; ++b) {
        // Beside something the player feels nothing, and most of what they stand in is harmless too.
        Room room;
        room.at(1, 0, 0) = room.at(1, 1, 0) = uint16_t(b);
        assert(room.felt(0.699, 0, 0.5) == 0);
    }
    Room room;
    room.at(0, -1, 0) = MAGMA;
    assert(room.felt(0.5, 0.001, 0.5) == ON_MAGMA && room.felt(0.5, 0.001, 0.5, false) == 0 && room.felt(1.2, 0.001, 0.5) == 0 && room.felt(0.5, 0.3, 0.5) == 0);
    // A cactus at its sides, where the body gets into its cell, and on top.
    room.at(0, -1, 0) = CACTUS;
    assert(room.felt(0.5, 0.001, 0.5) == AT_CACTUS && room.felt(1.23, 0.001, 0.5) == AT_CACTUS && room.felt(1.26, 0.001, 0.5) == 0 && room.felt(0.5, 0.05, 0.5) == 0);
    assert(room.felt(1.2385, -1, 0.5) == AT_CACTUS && room.felt(1.31, -1, 0.5) == 0 && room.felt(1.2385, -3.5, 0.5) == 0);
    room.at(0, -1, 0) = CHORUS_FLOWER; // It has the same shape.
    assert(room.felt(0.5, 0.001, 0.5) == 0);
    // Thorns, flames and vines.
    for (const auto &[block, what] : std::initializer_list<std::pair<uint16_t, int>>{ { SWEET_BERRIES, IN_BUSH }, { BERRY_BUSH, IN_BUSH }, { FIRE, IN_FIRE }, { SOUL_FIRE, IN_SOUL_FIRE },
                 { VINE_NORTH, CLIMBS }, { GLOW_BERRIES, CLIMBS }, { TWISTING_VINES, CLIMBS }, { LICHEN_WEST, 0 }, { GRASS, 0 }, { TORCH, 0 }, { POWDER_SNOW, IN_POWDER | SINKS_IN_POWDER } }) {
        room.at(0, -1, 0) = block;
        assert(room.felt(0.5, -1, 0.5) == what);
        // Vines have to be where the feet are. The rest is felt with any part of the body.
        assert(room.felt(1.1, -1, 0.5) == (what & ~(CLIMBS | SINKS_IN_POWDER)) && room.felt(0.5, -2, 0.5) == (what & ~(CLIMBS | SINKS_IN_POWDER)));
    }

    // Water from the ankles up. The eyes are in it a little before it closes over them.
    Room pool;
    pool.at(0, 0, 0) = WATER_1;
    assert(pool.felt(0.5, 0, 0.5) == IN_WATER && pool.felt(0.5, 0.2, 0.5) == 0);
    pool.at(0, 0, 0) = WATER;
    pool.at(0, 1, 0) = WATER_TOP; // Up to 1.889.
    assert(pool.felt(0.5, 0, 0.5) == (IN_WATER | UNDER_WATER) && pool.felt(0.5, 0.37, 0.5) == (IN_WATER | UNDER_WATER) && pool.felt(0.5, 0.39, 0.5) == IN_WATER);
    pool.at(0, 1, 0) = KELP;
    assert(pool.felt(0.5, 0, 0.5) == (IN_WATER | UNDER_WATER));
    pool.at(0, 0, 0) = LAVA_TOP;
    pool.at(0, 1, 0) = AIR;
    assert(pool.felt(0.5, 0.5, 0.5) == IN_LAVA && pool.felt(0.5, 0.9, 0.5) == 0);

    // Buried: what lets no air through smothers, but leaves and glass do not.
    for (const auto &[block, smothers_one] : std::initializer_list<std::pair<uint16_t, bool>>{ { SAND, true }, { STONE, true }, { ICE, true }, { OAK_LEAVES, false }, { GLASS, false }, { CHEST_WEST, false }, { POWDER_SNOW, false } }) {
        Room grave;
        grave.at(0, 1, 0) = block;
        assert(((grave.felt(0.5, 0, 0.5) & SMOTHERED) != 0) == smothers_one && (grave.felt(1.25, 0, 0.5) & SMOTHERED) == 0);
        assert(((grave.felt(1.2, 0, 0.5) & SMOTHERED) != 0) == smothers_one && (grave.felt(0.5, 0.5, 0.5) & SMOTHERED) == 0);
    }
}

// Lets time pass for somebody who feels the same all the while. Gives the ticks in which it hurt.
static std::vector<int> suffer(Life &life, int felt, int ticks, bool moves = false) {
    std::vector<int> when;
    for (int t = 1; t <= ticks; ++t) {
        const int before = life.hits;
        life.tick(felt, moves);
        if (life.hits != before) when.push_back(t);
    }
    return when;
}
// Somebody who does not heal meanwhile.
static Life hungry() {
    Life life;
    life.hunger = 10;
    life.saturation = 0;
    return life;
}

static void check_harm() {
    // Whatever strikes in every tick gets through once in half a second.
    for (const auto &[felt, points, by] : std::initializer_list<std::tuple<int, int, Harm>>{ { IN_LAVA, 4, Harm::LAVA }, { AT_CACTUS, 1, Harm::CACTUS }, { ON_MAGMA, 1, Harm::MAGMA }, { IN_BUSH, 1, Harm::THORNS },
                 { SMOTHERED, 1, Harm::SMOTHERING }, { IN_THE_VOID, 4, Harm::THE_VOID }, { IN_FIRE, 1, Harm::FLAMES }, { IN_SOUL_FIRE, 2, Harm::FLAMES } }) {
        Life life = hungry();
        assert(suffer(life, felt, 20, true) == (std::vector<int>{ 1, 11 }) && is_about(life.health, 20 - 2 * points) && life.harm == by);
        suffer(life, felt, 1, true);
        assert(is_about(life.health, 20 - 3 * points));
    }
    // Thorns scratch only who moves.
    Life still = hungry();
    assert(suffer(still, IN_BUSH, 100).empty());

    // During the pause a stronger hit counts by the difference, and does not begin a new pause.
    Life life = hungry();
    assert(life.hurt(Harm::CACTUS, 1) && !life.hurt(Harm::CACTUS, 1) && life.hurt(Harm::LAVA, 4) && is_about(life.health, 16) && !life.hurt(Harm::FALL, 4));
    suffer(life, 0, 9);
    assert(!life.hurt(Harm::FALL, 3));
    suffer(life, 0, 1);
    assert(life.hurt(Harm::FALL, 3) && is_about(life.health, 13));

    // Whoever is dead stays dead, and whoever comes back is safe for three seconds, but not in the void.
    assert(life.hurt(Harm::FALL, 100) && life.is_dead() && !life.hurt(Harm::LAVA, 4));
    suffer(life, 0, 500);
    assert(life.is_dead());
    const int hits = life.hits;
    life.renew();
    assert(!life.is_dead() && life.hits == hits && life.hunger == 20 && life.air == Life::BREATH && suffer(life, AT_CACTUS, 60) == (std::vector<int>{ 60 }));
    life.renew();
    assert(suffer(life, IN_THE_VOID, 1).size() == 1);
}

static void check_falls() {
    const auto cost = [](double fallen, uint16_t onto = STONE) { return Life::cost_of_fall(fallen, onto); };
    assert(cost(0) == 0 && cost(3) == 0 && cost(3.004) == 0 && cost(4) == 1 && cost(3.5) == 1 && cost(4.27) == 2 && cost(23) == 20 && cost(22.9) == 20 && cost(22) == 19);
    assert(cost(1, STALAGMITE_TIP) == 0 && cost(1.27, STALAGMITE_TIP) == 1 && cost(3, STALAGMITE_TIP) == 4 && cost(11, STALAGMITE_TIP) == 20 && cost(4, STALAGMITE) == 1);
    Life life = hungry();
    assert(!life.land(3, STONE) && life.land(5, STONE) && is_about(life.health, 18) && life.harm == Harm::FALL);
    life.renew();
    life.spared = 0;
    assert(life.land(2, STALAGMITE_TIP) && life.harm == Harm::SPIKE && is_about(life.health, 18));
}

static void check_breath() {
    Life life = hungry();
    // Sixteen seconds until it hurts for the first time, and then two points in every second.
    assert(suffer(life, IN_WATER | UNDER_WATER, 380) == (std::vector<int>{ 320, 340, 360, 380 }) && is_about(life.health, 12) && life.harm == Harm::DROWNING);
    // All ten bubbles are back after two seconds.
    suffer(life, IN_WATER, 39);
    assert(life.air < Life::BREATH);
    suffer(life, 0, 1);
    assert(life.air == Life::BREATH);
    suffer(life, UNDER_WATER, 150);
    assert(life.air == 150);
}

static void check_fire() {
    // Less than a second in the flames does not set anybody on fire. After that they burn for eight more.
    Life life = hungry();
    suffer(life, IN_FIRE, 19);
    assert(!life.is_burning() && suffer(life, 0, 100).empty());
    suffer(life, IN_FIRE, 40);
    assert(life.is_burning() && life.burns == Life::FIRE_LASTS);
    life.health = 20;
    const std::vector<int> after = suffer(life, 0, 400);
    assert(after.size() >= 7 && after.size() <= 8 && after.back() < 160 && after[3] - after[2] == 20 && !life.is_burning() && life.harm == Harm::BURNING);
    // Lava sets on fire at once, for fifteen seconds. Water ends it, and so does powder snow.
    Life other = hungry();
    suffer(other, IN_LAVA, 1);
    assert(is_about(other.health, 16) && other.burns == Life::LAVA_LASTS);
    assert(suffer(other, 0, 400).size() == 14 && is_about(other.health, 2)); // The first second still belongs to the pause after the lava itself.
    for (const int wet : { int(IN_WATER), int(IN_POWDER) }) {
        Life lucky = hungry();
        suffer(lucky, IN_LAVA, 1);
        suffer(lucky, wet, 1);
        assert(!lucky.is_burning() && suffer(lucky, 0, 100).empty());
    }
}

static void check_cold() {
    Life life = hungry();
    assert(suffer(life, IN_POWDER | SINKS_IN_POWDER, 139).empty() && life.frost == 139);
    const std::vector<int> when = suffer(life, IN_POWDER, 201);
    assert(when.size() == 5 && when[1] - when[0] == 40 && when[4] - when[3] == 40 && life.harm == Harm::FREEZING && is_about(life.health, 15));
    // It takes half as long to get warm again.
    suffer(life, 0, 69);
    assert(life.frost == 2);
    suffer(life, 0, 1);
    assert(life.frost == 0);
}

static void check_hunger() {
    // What effort costs: the reserve first, and then hunger.
    Life life;
    life.exert(4);
    life.tick(0, false);
    assert(life.saturation == 5 && life.effort == 4); // Only more than four points count.
    life.exert(0.5f);
    life.tick(0, false);
    assert(life.saturation == 4 && is_about(life.effort, 0.5) && life.hunger == 20);
    for (int n = 0; n < 5; ++n) { life.exert(4); life.tick(0, false); }
    assert(life.saturation == 0 && life.hunger == 19);
    // Seventy metres of sprinting are a point and three quarters.
    Life runner = hungry();
    for (int metre = 0; metre < 70; ++metre) { runner.exert(Life::SPRINT_A_METRE); runner.tick(0, false); }
    assert(runner.hunger == 9 && is_about(runner.effort, 3, 0.01));
    life.exert(1000);
    assert(life.effort == Life::MOST_EFFORT);
    assert(life.can_sprint());
    life.hunger = 7;
    assert(life.can_sprint());
    life.hunger = 6;
    assert(!life.can_sprint());

    // With a full stomach and something in reserve a point comes back every half second for
    // a point and a half of it, with 18 points every four seconds, and with less none at all.
    Life healing;
    healing.health = 10;
    healing.saturation = 20;
    suffer(healing, 0, 9);
    assert(is_about(healing.health, 10));
    suffer(healing, 0, 1);
    assert(is_about(healing.health, 11));
    suffer(healing, 0, 100);
    assert(healing.health > 20 - 1e-3 && healing.saturation < 7 && healing.saturation > 4 && healing.hunger == 20);
    Life slowly = hungry();
    slowly.hunger = 18;
    slowly.health = 10;
    suffer(slowly, 0, 79);
    assert(is_about(slowly.health, 10));
    suffer(slowly, 0, 1);
    assert(is_about(slowly.health, 11));
    suffer(slowly, 0, 1000);
    assert(slowly.hunger == 17 && slowly.health < 13);

    // Without any hunger points it hurts every four seconds, down to half a heart.
    Life starving = hungry();
    starving.hunger = 0;
    const std::vector<int> when = suffer(starving, 0, 80 * 40);
    assert(when.size() == 19 && when[0] == 80 && when[1] == 160 && is_about(starving.health, 1) && starving.harm == Harm::STARVING);
}

static void check_food() {
    std::map<uint16_t, bool> known;
    for (const Food &f : FOODS) {
        assert(is_item(f.item) && !known[f.item] && (f.item == MILK_BUCKET || (f.hunger > 0 && f.saturation > 0)) && (f.leaves == AIR || is_item(f.leaves)));
        known[f.item] = true;
    }
    Life life = hungry();
    assert(life.wants(APPLE) && !life.wants(STICK) && !life.wants(AIR) && !life.wants(STONE));
    life.eat(APPLE);
    assert(life.hunger == 14 && is_about(life.saturation, 2.4));
    life.eat(MUSHROOM_STEW);
    assert(life.hunger == 20 && is_about(life.saturation, 9.6));
    assert(!life.wants(APPLE) && life.wants(CHORUS_FRUIT));
    // The reserve is never larger than hunger.
    Life thin = hungry();
    thin.hunger = 0;
    thin.saturation = 0;
    thin.eat(MUSHROOM_STEW);
    assert(thin.hunger == 6 && is_about(thin.saturation, 6));
    thin.health = 0;
    assert(!thin.wants(CHORUS_FRUIT));

    // Bad meat makes hungry four times out of five, and a spider's eye hurts four times in
    // five seconds, but nobody dies of it. Milk helps against both.
    Life ill;
    ill.hunger = 10;
    ill.eat(ROTTEN_FLESH, 80);
    assert(ill.sick == 0 && ill.hunger == 14);
    ill.eat(ROTTEN_FLESH, 79);
    ill.saturation = 0;
    ill.effort = 0;
    suffer(ill, 0, 600);
    assert(ill.sick == 0 && ill.hunger == 18 && is_about(ill.effort, 3, 0.02));
    ill = hungry();
    ill.eat(SPIDER_EYE, 0);
    assert(suffer(ill, 0, 200).size() == 4 && is_about(ill.health, 16) && ill.harm == Harm::POISON);
    ill.health = 1.5f;
    ill.eat(SPIDER_EYE, 0);
    suffer(ill, 0, 200);
    assert(is_about(ill.health, 0.5) && !ill.is_dead());
    ill.eat(SPIDER_EYE, 0);
    ill.eat(ROTTEN_FLESH, 0);
    assert(ill.sick > 0 && ill.poisoned > 0 && ill.wants(MILK_BUCKET));
    ill.eat(MILK_BUCKET, 0);
    assert(ill.sick == 0 && ill.poisoned == 0);
}

// Whoever a charred skeleton has hit withers for ten seconds. That costs half a heart every two seconds, no
// armour helps against it, and unlike poison it can be the end of somebody.
static void check_withering() {
    Life life = hungry();
    life.armour = 20;
    life.withered = Life::LONGEST_WITHER;
    for (int t = 0; t < 400; ++t) life.tick(0, false);
    assert(life.withered == 0 && is_about(life.health, 15) && life.harm == Harm::WITHERING && life.worn == 0);
    Life weak = hungry();
    weak.health = 2;
    weak.withered = Life::LONGEST_WITHER;
    for (int t = 0; t < 200 && !weak.is_dead(); ++t) weak.tick(0, false);
    assert(weak.is_dead() && weak.harm == Harm::WITHERING);
    Life well = hungry();
    well.withered = Life::LONGEST_WITHER;
    well.eat(MILK_BUCKET, 0);
    assert(well.withered == 0);
    // The ground lets go of somebody for ten seconds, unless they drink milk.
    well.lifted = Life::LONGEST_LIFT;
    for (int t = 0; t < 199; ++t) well.tick(0, false);
    assert(well.lifted == 1);
    well.tick(0, false);
    assert(well.lifted == 0);
    well.lifted = 100;
    well.eat(MILK_BUCKET, 0);
    assert(well.lifted == 0);
    // What the newcomers do is an attack, and grows with the danger of the world.
    for (const Harm by : { Harm::WALKER, Harm::BLAZE, Harm::FIREBALL, Harm::CHARRED, Harm::SILVERFISH, Harm::SPARK }) assert(is_attack(by) && armour_helps(by));
    assert(is_fiery(Harm::FIREBALL) && !is_fiery(Harm::WITHERING) && !is_attack(Harm::WITHERING));
}

// Blows of creatures, armour, and how dangerous a world is.
static void check_blows() {
    const auto cost = [](int difficulty, Harm by, float points) {
        Life life = hungry();
        life.difficulty = difficulty;
        life.hurt(by, points);
        return 20 - life.health;
    };
    assert(is_about(cost(EASY, Harm::ZOMBIE, 3), 2.5) && is_about(cost(NORMAL, Harm::ZOMBIE, 3), 3) && is_about(cost(HARD, Harm::ZOMBIE, 3), 4.5) && cost(PEACEFUL, Harm::ZOMBIE, 3) == 0 && is_about(cost(EASY, Harm::SPIDER, 1), 1));
    assert(is_about(cost(HARD, Harm::CACTUS, 1), 1) && is_about(cost(EASY, Harm::FALL, 5), 5));
    // A whole suit of iron, 15 points, keeps off a little less than 60 %, and one of diamond
    // nearly 80 %. The harder the blow, the less it helps.
    Life life = hungry();
    life.armour = 15;
    assert(life.hurt(Harm::ZOMBIE, 5) && is_about(20 - life.health, 5 * (1 - 12.5 / 25)) && life.worn == 1);
    Life diamond = hungry();
    diamond.armour = 20;
    diamond.toughness = 8;
    assert(diamond.hurt(Harm::BLOW, 10) && is_about(20 - diamond.health, 10 * (1 - (20 - 10 / 4.0) / 25)) && diamond.worn == 2);
    // It is no use against falls, hunger or water, and does not wear out from them.
    Life falls = hungry();
    falls.armour = 20;
    assert(falls.land(8, STONE) && is_about(falls.health, 15) && falls.worn == 0 && falls.hurt(Harm::DROWNING, 9) && falls.worn == 0);
    // Leather keeps the cold off.
    Life warm = hungry();
    warm.warm = true;
    assert(suffer(warm, IN_POWDER | SINKS_IN_POWDER, 500).empty() && warm.frost == 0);
    // Nobody starves to death below Hard. In a peaceful world nobody even gets hungry.
    for (const auto &[difficulty, left] : std::initializer_list<std::pair<int, double>>{ { EASY, 10 }, { NORMAL, 1 }, { HARD, 0 } }) {
        Life starving = hungry();
        starving.difficulty = difficulty;
        starving.hunger = 0;
        suffer(starving, 0, 80 * 60);
        assert(is_about(starving.health, left));
    }
    Life calm = hungry();
    calm.difficulty = PEACEFUL;
    calm.health = 3;
    suffer(calm, 0, 400);
    assert(is_about(calm.health, 20) && calm.hunger == 20);
    calm.renew();
    assert(calm.difficulty == PEACEFUL);
}

int main() {
    check_feelings();
    check_harm();
    check_falls();
    check_breath();
    check_fire();
    check_cold();
    check_hunger();
    check_food();
    check_withering();
    check_blows();
    std::cout << "Everything hurts, feeds and heals as much as it should" << std::endl;
}
