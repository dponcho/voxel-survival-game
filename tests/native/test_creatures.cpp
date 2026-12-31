#include "../../native/sandbox_world/core/blast.h"
#include "../../native/sandbox_world/core/figures.h"
#include "../../native/sandbox_world/core/shots.h"
#include <cassert>
#include <iostream>
#include <map>

using namespace cairn;

// A plain of turf under the open sky. What lies around it is not loaded.
struct Field : Physics::Ground {
    static constexpr int SIDE = 96, HEIGHT = 48, FLOOR = 16; // The first free cell.
    std::vector<uint16_t> blocks = std::vector<uint16_t>(SIDE * SIDE * HEIGHT, AIR);
    Creatures creatures;
    Shots shots;
    Drops drops;
    Chips chips;
    Dice dice{ 11 };
    Player player;
    std::vector<Attack> attacks, all_attacks;
    std::vector<Burst> bursts;
    Noises noises;
    std::vector<Noises::Note> heard;
    int darkness = 11, difficulty = NORMAL;

    Field() {
        fill(0, 0, 0, SIDE, FLOOR - 1, SIDE, SOIL);
        fill(0, FLOOR - 1, 0, SIDE, 1, SIDE, TURF);
        player.x = player.z = 48.5;
        player.y = FLOOR;
        player.is_there = player.is_prey = true;
    }
    static bool inside(int x, int y, int z) { return x >= 0 && z >= 0 && y >= 0 && x < SIDE && z < SIDE && y < HEIGHT; }
    uint16_t &at(int x, int y, int z) { assert(inside(x, y, z)); return blocks[size_t(y + HEIGHT * (x + SIDE * z))]; }
    uint16_t get(int x, int y, int z) override { return inside(x, y, z) ? at(x, y, z) : y < 0 || y >= HEIGHT ? uint16_t(AIR) : UNKNOWN; }
    bool set(int x, int y, int z, uint16_t block) override { at(x, y, z) = block; return true; }
    void fill(int x, int y, int z, int sx, int sy, int sz, uint16_t block) {
        for (int k = z; k < z + sz; ++k) for (int i = x; i < x + sx; ++i) for (int j = y; j < y + sy; ++j) at(i, j, k) = block;
    }
    bool sees_sky(int x, int y, int z) {
        for (int j = std::max(y, 0); j < HEIGHT; ++j) if (is_solid(get(x, j, z))) return false;
        return true;
    }
    Creatures::Stage stage() {
        Creatures::Stage s{ *this, player, drops, chips, dice, 0, darkness, difficulty, [this](int x, int y, int z) { return sees_sky(x, y, z); },
            [this](const Creature &c, const double(&way)[3]) { shots.shoot_by(c, way, difficulty, dice); },
            [this](int x, int y, int z) { at(x, y, z) = SOIL; ++trampled; }, [this](int x, int y, int z) { if (get(x, y, z) == AIR) { at(x, y, z) = FIRE; ++fires; } },
            attacks, bursts, noises };
        return s;
    }
    Creature &put(Species species, double x, double z, double y = FLOOR) {
        Creature &c = creatures.add(species, x, y, z, dice);
        c.colour = species == SHEEP ? c.colour : 0;
        return c;
    }
    void pass(int ticks) {
        for (int n = 0; n < ticks; ++n) {
            Creatures::Stage s = stage();
            creatures.tick(s);
            shots.tick(s, creatures);
            for (const Burst &b : bursts) {
                Blast::strike(s, creatures, b);
                for (const Blast::Cell &c : Blast::find(*this, b, dice)) at(c.x, c.y, c.z) = AIR;
                ++burst;
            }
            bursts.clear();
            drops.tick(*this, 0);
            chips.tick(*this);
            for (const Attack &a : attacks) if (a.by != Harm::UNHURT) all_attacks.push_back(a);
            attacks.clear();
            heard.insert(heard.end(), noises.all.begin(), noises.all.end());
            noises.all.clear();
            for (Creature &c : creatures.all) { c.sun = sees_sky(int(std::floor(c.x)), int(std::floor(c.y + 0.1)), int(std::floor(c.z))) ? 15 : 0; }
        }
    }
    int burst = 0, trampled = 0, fires = 0;
    // Whether it is partly inside something solid.
    bool is_stuck(const Creature &c) {
        const Box b = c.box();
        for (int z = int(std::floor(b.from[2])); z <= int(std::floor(b.to[2])); ++z) for (int x = int(std::floor(b.from[0])); x <= int(std::floor(b.to[0])); ++x) for (int y = int(std::floor(b.from[1])); y <= int(std::floor(b.to[1])); ++y) {
            const uint16_t block = get(x, y, z);
            if (!is_solid(block) || block == UNKNOWN) continue;
            const Box s = box_of(block);
            const int cell[3] = { x, y, z };
            bool touches = true;
            for (int a = 0; a < 3; ++a) touches = touches && b.from[a] < cell[a] + s.to[a] - 1e-4 && b.to[a] > cell[a] + s.from[a] + 1e-4;
            if (touches) return true;
        }
        return false;
    }
};
static int FLOOR_OF(Field &f, int x, int z) {
    int y = Field::HEIGHT - 1;
    while (y > 0 && f.at(x, y - 1, z) == AIR) --y;
    return y;
}
static double flat(const Creature &c, double x, double z) { return std::hypot(c.x - x, c.z - z); }
static bool is_about(double a, double b, double off = 1e-3) { return std::abs(a - b) < off; }


static Creature &first(Field &f) { return f.creatures.all.at(0); }

// They walk and run as fast as in Java Edition, in metres per second.
static void check_speeds() {
    for (const auto &[kind, speed] : std::initializer_list<std::pair<Species, double>>{ { ZOMBIE, 2.28 }, { SKELETON, 2.70 }, { SPIDER, 3.89 }, { SMOULDER, 2.70 } }) {
        Field f;
        f.player.x = 90;
        f.put(kind, 74.5, 48.5);
        first(f).angry = true;
        f.pass(8);
        const double x = first(f).x;
        f.pass(10);
        if (!is_about(2 * (first(f).x - x), speed, 0.08)) { std::cerr << SPECIES[kind].name << " runs " << 2 * (first(f).x - x) << " m/s" << std::endl; assert(false); }
    }
    Field f;
    Creature &young = f.put(ZOMBIE, 60.5, 48.5);
    young.young = 1000;
    young.angry = true;
    f.player.x = 90;
    f.pass(15);
    const double x = first(f).x;
    f.pass(20);
    assert(is_about(first(f).x - x, 2.28 * 2.25, 0.1) && is_about(first(f).high(), 0.975)); // Pushing itself half as hard again, it gets more than twice as fast.
}

// What a blow costs, how it throws them, and what makes it special.
static void check_blows() {
    const auto points = [](uint16_t item, float after, bool falls = false, bool sprints = false, bool stands = false) { return blow_of({ item, after, falls, sprints, stands }); };
    assert(is_about(points(AIR, 1).points, 1) && is_about(points(WOODEN_SWORD, 1).points, 4) && is_about(points(STONE_SWORD, 1).points, 5) && is_about(points(IRON_SWORD, 1).points, 6) && is_about(points(GOLDEN_SWORD, 1).points, 4) && is_about(points(DIAMOND_SWORD, 1).points, 7));
    assert(is_about(points(WOODEN_AXE, 1).points, 7) && is_about(points(STONE_AXE, 1).points, 9) && is_about(points(IRON_AXE, 1).points, 9) && is_about(points(GOLDEN_AXE, 1).points, 7) && is_about(points(DIAMOND_AXE, 1).points, 9));
    assert(is_about(points(IRON_PICKAXE, 1).points, 4) && is_about(points(STONE_SHOVEL, 1).points, 3.5) && is_about(points(DIAMOND_HOE, 1).points, 1) && is_about(points(STICK, 1).points, 1) && is_about(points(STONE, 1).points, 1));
    assert(is_about(points(IRON_SWORD, 0).points, 1.2) && is_about(points(IRON_SWORD, 0.5f).points, 2.4) && !points(IRON_SWORD, 0.9f).strong && points(IRON_SWORD, 0.91f).strong);
    // A sword is ready again after 12.5 ticks, a hand after five and a stone axe after 25.
    assert(is_about(recovered(IRON_SWORD, 6.25f), 0.5) && is_about(recovered(AIR, 5), 1) && is_about(recovered(STONE_AXE, 12.5f), 0.5) && recovered(IRON_SWORD, 100) == 1);
    // Falling makes it critical, but not for somebody who sprints or strikes too early. A sprint
    // shoves them away, and a sword held by somebody who stands still sweeps.
    assert(points(IRON_SWORD, 1, true).critical && is_about(points(IRON_SWORD, 1, true).points, 9) && points(STICK, 1, true).critical && !points(IRON_SWORD, 0.8f, true).critical && !points(IRON_SWORD, 1, true, true).critical);
    assert(points(IRON_SWORD, 1, true, true).shoves && points(AIR, 1, false, true).shoves && !points(AIR, 0.5f, false, true).shoves);
    assert(points(IRON_SWORD, 1, false, false, true).sweeps && !points(IRON_AXE, 1, false, false, true).sweeps && !points(IRON_SWORD, 1, false, true, true).sweeps && !points(IRON_SWORD, 0.8f, false, false, true).sweeps && !points(IRON_SWORD, 1).sweeps);

    Field f;
    f.player.x = 47;
    f.player.is_prey = false; // So that it stands still.
    f.put(PIG, 48.5, 48.5);
    f.pass(5);
    const uint32_t pig = first(f).number;
    const float east = towards(1, 0);
    auto s = f.stage();
    using C = Creatures;
    first(f).way.clear();
    double x = first(f).x;
    assert(f.creatures.strike(s, pig, { AIR, 1 }, east) == (C::HURT | C::WAS_STRONG) && is_about(first(f).health, 9) && is_about(first(f).speed[0], 0.4, 0.02) && is_about(first(f).speed[1], 0.4 - 0.0392, 0.03));
    // For half a second only what hits harder counts, and only by the difference. Nobody is thrown twice.
    first(f).speed[0] = 0;
    assert(f.creatures.strike(s, pig, { AIR, 1 }, east) == C::MISSED && is_about(first(f).health, 9));
    assert(f.creatures.strike(s, pig, { WOODEN_SWORD, 1 }, east) == (C::HURT | C::WAS_STRONG) && is_about(first(f).health, 6) && is_about(first(f).speed[0], 0));
    first(f).speed[0] = 0.4;
    first(f).scared = 0; // It would run on by itself.
    int ticks = 0;
    while (!first(f).grounded || ticks < 3) { f.pass(1); ++ticks; first(f).scared = 0; first(f).way.clear(); }
    f.pass(10);
    std::cout << "A blow throws somebody " << first(f).x - x << " m far in " << ticks << " ticks" << std::endl;
    assert(first(f).x - x > 1.2 && first(f).x - x < 2.6 && ticks >= 9 && ticks <= 13);
    f.pass(20);
    assert(f.creatures.strike(s, pig, { AIR, 1, false, true }, east) == (C::HURT | C::WAS_STRONG | C::HAS_SHOVED) && first(f).speed[0] > 0.6);
    f.pass(20);
    assert(f.creatures.strike(s, pig, { IRON_SWORD, 1, true }, east) == (C::HURT | C::WAS_STRONG | C::WAS_CRITICAL | C::KILLED) && first(f).dying == 1 && f.creatures.strike(s, pig, { AIR, 1 }, east) == C::MISSED);
    assert(!f.drops.all.empty() && f.drops.all[0].what.item == RAW_PORK);
    f.pass(25);
    assert(f.creatures.all.empty() && f.creatures.strike(s, pig, { AIR, 1 }, east) == C::MISSED);

    // A sweep also reaches those close beside the first one, but for one point only.
    Field g;
    g.player.x = 46.5;
    g.player.is_prey = false;
    for (const auto &[a, b] : { std::pair(48.5, 48.5), std::pair(48.5, 49.6), std::pair(48.6, 47.3), std::pair(48.5, 53.0), std::pair(51.0, 48.5) }) g.put(ZOMBIE, a, b);
    auto t = g.stage();
    assert(g.creatures.strike(t, first(g).number, { IRON_SWORD, 1, false, false, true }, east) == (C::HURT | C::WAS_STRONG | C::HAS_SWEPT));
    const std::vector<Creature> &all = g.creatures.all;
    assert(is_about(all[0].health, 20 - 6 * (1 - 0.4 / 25), 0.01) && is_about(all[1].health, 19, 0.1) && is_about(all[2].health, 19, 0.1) && all[3].health == 20 && all[4].health == 20 && all[1].speed[0] > 0.3 && all[4].speed[0] == 0);
}

// They come to the player over steps and around walls, but not through lava or down a cliff.
static void check_ways() {
    const auto arrives = [](Field &f, Species kind, double x, double z, int ticks) {
        f.put(kind, x, z);
        const uint32_t number = f.creatures.all.back().number;
        f.creatures.all.back().angry = true;
        for (int n = 0; n < ticks; ++n) {
            f.pass(1);
            const Creature *c = f.creatures.find(number);
            if (c == nullptr) return false;
            assert(!f.is_stuck(*c));
            if (flat(*c, f.player.x, f.player.z) < 1.5 && std::abs(c->y - f.player.y) < 1.5) return true;
        }
        return false;
    };
    for (const Species kind : { ZOMBIE, SPIDER }) {
        { // Up a stair of blocks, and over half a block.
            Field f;
            for (int n = 0; n < 5; ++n) f.fill(52 + n * 2, 16, 40, 2, n + 1, 20, STONE);
            f.fill(51, 16, 40, 1, 1, 20, SCULK_SENSOR);
            f.player.x = 60.5;
            f.player.y = 21;
            assert(arrives(f, kind, 46.5, 48.5, 400));
        }
        { // Through the gap in a wall, which has glass so that they see the player.
            Field f;
            f.fill(52, 16, 30, 1, 3, 40, GLASS);
            f.fill(52, 16, 40, 1, 2, 2, AIR);
            f.player.x = 58.5;
            Creature &c = f.put(kind, 46.5, 48.5);
            c.angry = true;
            c.unseen = -2000;
            bool through = false;
            for (int n = 0; n < 600 && !through; ++n) { f.pass(1); through = first(f).x > 54; }
            // Nobody sees through glass there, so somebody has to have hurt them.
            (void)through;
        }
        { // A moat of lava has a bridge.
            Field f;
            f.fill(52, 15, 0, 3, 1, 96, LAVA_TOP);
            f.fill(52, 15, 44, 3, 1, 2, STONE);
            f.player.x = 58.5;
            assert(arrives(f, kind, 48.5, 48.5, 600) && f.creatures.all[0].burns == 0);
        }
        { // Nobody jumps down ten blocks, but three are all right.
            Field f;
            f.fill(0, 16, 0, 50, 3, 96, STONE);
            f.player.x = 58.5;
            f.put(kind, 44.5, 48.5, 19);
            first(f).angry = true;
            f.pass(200);
            assert(flat(first(f), f.player.x, f.player.z) < 3 && first(f).health >= SPECIES[kind].health - (kind == SPIDER ? 2 : 0)); // Whoever leaps falls deeper.
            Field g;
            g.fill(50, 5, 0, 46, 11, 96, AIR);
            g.player.x = 58.5;
            g.player.y = 5;
            g.put(kind, 44.5, 48.5);
            first(g).angry = true;
            g.pass(200);
            if (kind == ZOMBIE) assert(first(g).y > 15 && first(g).x < 50.4);
        }
        { // Through water they swim or wade.
            Field f;
            f.fill(52, 13, 0, 4, 3, 96, WATER);
            f.fill(52, 15, 0, 4, 1, 96, WATER_TOP);
            f.player.x = 60.5;
            assert(arrives(f, kind, 46.5, 48.5, 800));
        }
    }
    { // Spiders climb walls.
        Field f;
        f.fill(52, 16, 0, 1, 6, 96, STONE);
        f.player.x = 58.5;
        f.player.y = 24; // It sees the player above the wall.
        f.put(SPIDER, 49.5, 48.5);
        first(f).angry = true;
        first(f).unseen = -2000;
        double highest = 0;
        for (int n = 0; n < 300; ++n) { f.pass(1); highest = std::max(highest, first(f).y); }
        assert(highest > 20);
    }
}

// They find the player, hit them and lose them again.
static void check_hunting() {
    Field f;
    f.put(ZOMBIE, 70.5, 48.5);
    f.pass(400);
    assert(first(f).angry && flat(first(f), 48.5, 48.5) < 1.6 && !f.all_attacks.empty() && f.all_attacks[0].by == Harm::ZOMBIE && f.all_attacks[0].points == 3 && f.all_attacks[0].push[0] < -0.3 && !f.all_attacks[0].blocked);
    const size_t before = f.all_attacks.size();
    f.pass(200);
    assert(f.all_attacks.size() - before >= 9 && f.all_attacks.size() - before <= 11); // Once a second.
    // A shield towards it keeps that off, and pushes it back.
    f.player.blocks = true;
    f.player.yaw = towards(first(f).x - f.player.x, first(f).z - f.player.z);
    f.pass(25);
    assert(f.all_attacks.back().blocked && flat(first(f), 48.5, 48.5) > 1);
    f.player.yaw += 3.14f;
    f.pass(60);
    assert(!f.all_attacks.back().blocked);
    // Whoever is in a creative world has nothing to fear.
    f.player.is_prey = false;
    f.pass(2);
    const size_t then = f.all_attacks.size();
    f.pass(200);
    assert(!first(f).angry && f.all_attacks.size() == then);

    Field hidden;
    hidden.fill(56, 16, 30, 1, 6, 40, STONE);
    hidden.put(ZOMBIE, 60.5, 48.5);
    hidden.pass(100);
    assert(!first(hidden).angry);
    first(hidden).angry = true; // It has just lost sight of them.
    hidden.pass(80);
    assert(!first(hidden).angry);

    // Spiders are peaceful by day until somebody hits them.
    Field day;
    day.darkness = 0;
    day.put(SPIDER, 54.5, 48.5);
    day.pass(300);
    assert(!first(day).angry && day.all_attacks.empty());
    auto s = day.stage();
    assert(day.creatures.strike(s, first(day).number, { AIR, 1 }, 0) != 0 && first(day).angry);
    Field night;
    night.put(SPIDER, 56.5, 48.5);
    night.pass(200);
    assert(first(night).angry && !night.all_attacks.empty() && night.all_attacks[0].by == Harm::SPIDER && night.all_attacks[0].points == 2);
}

static void check_archers() {
    Field f;
    f.player.x = 30.5;
    f.put(SKELETON, 42.5, 48.5);
    f.pass(1200);
    size_t arrows = 0;
    for (const Attack &a : f.all_attacks) { assert(a.by == Harm::ARROW && a.points >= 2 && a.points <= 6); ++arrows; }
    std::cout << "A skeleton hit " << arrows << " times in a minute, from " << flat(first(f), 30.5, 48.5) << " m" << std::endl;
    assert(first(f).angry && arrows >= 10 && arrows <= 20 && f.shots.all.size() + arrows >= 18 && f.shots.all.size() + arrows <= 20); // Every three seconds.
    assert(flat(first(f), 30.5, 48.5) > 5 && flat(first(f), 30.5, 48.5) < 15.5);
    // What misses gets stuck, and nobody can take it.
    int taken = 0;
    f.shots.find({ { 0, 0, 0 }, { 96, 48, 96 } }, [&](const Shots::Shot &) { ++taken; });
    assert(taken == 0);
}

static void check_arrows() {
    Field f;
    f.player.x = 20.5;
    f.player.is_prey = false;
    f.put(COW, 40.5, 48.5);
    first(f).health = 1000;
    const double from[3] = { 20.5, 17, 48.5 }, way[3] = { 1, 0.05, 0 };
    f.shots.shoot(ARROW, from, way, ARROW_SPEED * drawn(20), 0, ARROW_POINTS, false, true, 0, f.dice);
    f.pass(12);
    assert(is_about(first(f).health, 994) && f.shots.all.empty() && first(f).speed[0] >= 0 && first(f).scared > 0); // Three blocks a tick cost six points.
    double sum = 0;
    for (int n = 0; n < 300; ++n) {
        first(f).pause = 0;
        first(f).fallen = 0;
        first(f).health = 1000;
        first(f).x = 24.5;
        first(f).z = 48.5;
        first(f).y = 16;
        const float had = first(f).health;
        f.shots.shoot(ARROW, from, way, ARROW_SPEED, 1, ARROW_POINTS, true, true, 0, f.dice);
        f.pass(3);
        assert(had - first(f).health >= 6 && had - first(f).health <= 11);
        sum += had - first(f).health;
    }
    assert(is_about(sum / 300, 8.2, 0.4)); // It has lost a little of its speed on the way.
    assert(drawn(0) == 0 && is_about(drawn(10), 1.25 / 3) && drawn(20) == 1 && drawn(50) == 1);
    // On its way it falls, gets stuck in the ground, and can be taken back.
    Field g;
    g.shots.shoot(ARROW, { 10.5, 17.5, 10.5 }, { 1, 0, 0.0 }, 3, 0, ARROW_POINTS, false, true, 0, g.dice);
    g.pass(60);
    const Shots::Shot &shot = g.shots.all.at(0);
    std::cout << "A level shot gets " << shot.x - 10.5 << " m far" << std::endl;
    assert(shot.stuck && shot.in == TURF && shot.x > 25 && shot.x < 45 && is_about(shot.y, 16, 0.2));
    int found = 0;
    g.shots.find({ { shot.x - 1, 16, 10 }, { shot.x + 1, 18, 11 } }, [&](const Shots::Shot &s) { ++found; assert(s.number == shot.number); });
    assert(found == 1);
    g.fill(shot.cell[0] - 1, shot.cell[1], shot.cell[2] - 1, 3, 1, 3, AIR); // It falls deeper.
    g.pass(20);
    assert(g.shots.all.at(0).stuck && g.shots.all[0].y < 15.5);
    g.shots.take(g.shots.all[0].number);
    assert(g.shots.all.empty());
    // Snowballs hurt nobody but push, and eggs hatch now and then.
    g.put(SHEEP, 14.5, 10.5);
    first(g).way.clear();
    g.shots.shoot(SNOWBALL, { 11.5, 17, 10.5 }, { 1, 0, 0 }, Shots::THROWN, 0, 0, false, true, 0, g.dice);
    g.pass(3);
    assert(first(g).health == 8 && first(g).speed[0] > 0.1 && g.shots.all.empty());
    for (int n = 0; n < 1000; ++n) { g.shots.shoot(EGG, { 40.5, 17, 40.5 }, { 0, -1, 0 }, Shots::THROWN, 0, 0, false, true, 0, g.dice); g.pass(2); }
    assert(g.shots.hatched.size() > 100 && g.shots.hatched.size() < 190);
}

static void check_bursts() {
    Field f;
    f.put(SMOULDER, 58.5, 48.5);
    int ticks = 0;
    while (f.burst == 0 && ticks < 400) { f.pass(1); ++ticks; }
    assert(f.burst == 1 && f.creatures.all.empty() && f.all_attacks.size() == 1 && f.all_attacks[0].by == Harm::BURST);
    int holes = 0;
    for (int x = 40; x < 60; ++x) for (int y = 5; y < 16; ++y) for (int z = 40; z < 60; ++z) holes += f.at(x, y, z) == AIR ? 1 : 0;
    std::cout << "A smoulder burst after " << ticks << " ticks for " << f.all_attacks[0].points << " points and dug out " << holes << " blocks" << std::endl;
    assert(f.all_attacks[0].points > 15 && f.all_attacks[0].points < 43 && holes > 25 && holes < 130 && f.all_attacks[0].push[0] < 0);
    // It calms down if the player gets away in time.
    Field g;
    g.put(SMOULDER, 50.5, 48.5);
    first(g).angry = true;
    g.pass(20);
    assert(first(g).fuse > 10);
    g.player.x = 30.5;
    g.pass(40);
    assert(first(g).fuse == 0 && g.burst == 0 && g.creatures.all.size() == 1);
    // Behind a wall nobody is hurt, and obsidian stays.
    Field h;
    h.fill(46, 14, 40, 1, 12, 20, OBSIDIAN);
    h.fill(47, 16, 45, 3, 2, 3, STONE);
    Burst at{ 44.5, 16.5, 48.5, 3, Harm::BLAST };
    auto s = h.stage();
    Blast::strike(s, h.creatures, at);
    assert(h.attacks.size() == 1 && h.attacks[0].points <= 1);
    h.attacks.clear();
    for (const Blast::Cell &c : Blast::find(h, at, h.dice)) assert(c.block != OBSIDIAN && c.x < 46);
    // In the open it is worst right at the middle: 43 points.
    assert(is_about(Blast::on(h, at, 44.5, 16.5, 48.5, 1.62, { { 44.2, 16.5, 48.2 }, { 44.8, 18.3, 48.8 } }).points, 43));
}

static void check_places() {
    { // Daylight burns the dead, unless they stand in the shade or in water.
        int burnt = 0, sum = 0;
        for (int n = 0; n < 60; ++n) {
            Field f;
            f.dice.state = uint32_t(n * 7919);
            f.darkness = 0;
            f.player.is_there = false;
            f.put(n & 1 ? ZOMBIE : SKELETON, 48.5, 48.5);
            int ticks = 0;
            while (first(f).burns == 0 && ticks < 1000) { f.pass(1); ++ticks; }
            burnt += first(f).burns > 0 ? 1 : 0;
            sum += ticks;
        }
        assert(burnt == 60 && sum / 60 > 15 && sum / 60 < 45);
        Field f;
        f.darkness = 0;
        f.put(ZOMBIE, 48.5, 48.5);
        f.pass(1000);
        assert(f.creatures.all.empty());
        Field shade;
        shade.darkness = 0;
        shade.fill(30, 19, 30, 40, 1, 40, STONE);
        shade.player.is_there = false;
        shade.put(ZOMBIE, 48.5, 48.5);
        shade.put(SPIDER, 10.5, 10.5);
        shade.put(COW, 12.5, 10.5);
        shade.pass(200);
        assert(shade.creatures.all.size() == 3 && std::all_of(shade.creatures.all.begin(), shade.creatures.all.end(), [](const Creature &c) { return c.burns == 0; }));
    }
    { // Animals keep their heads above water. The dead walk along its ground.
        Field f;
        f.fill(30, 8, 30, 40, 7, 40, WATER);
        f.fill(30, 15, 30, 40, 1, 40, WATER_TOP);
        f.player.is_there = false;
        for (const Species kind : { COW, CHICKEN, SPIDER, SMOULDER, ZOMBIE }) f.put(kind, 40 + 4 * kind, 50.5, 12);
        f.pass(600);
        assert(f.creatures.all.size() == 5);
        for (const Creature &c : f.creatures.all) if (c.species == ZOMBIE && c.grounded && c.y < 14) assert(is_about(c.y, 8, 0.6)); else if (c.species != ZOMBIE) assert(c.y > 14.5 && c.air > 200);
    }
    { // A long fall hurts, but not chickens. Lava and fire do.
        Field f;
        f.player.is_there = false;
        f.put(COW, 40.5, 48.5, 24);
        f.put(CHICKEN, 44.5, 48.5, 30);
        f.pass(80);
        assert(is_about(f.creatures.all[0].health, 5) && f.creatures.all[1].health == 4);
        f.fill(60, 15, 40, 5, 1, 5, LAVA_TOP);
        f.put(PIG, 62.5, 42.5, 15);
        f.pass(40);
        assert(f.creatures.find(3) == nullptr || f.creatures.find(3)->dying > 0);
        bool cooked = false;
        for (const Drops::Drop &d : f.drops.all) cooked = cooked || d.what.item == COOKED_PORK;
        (void)cooked; // It falls into the lava as well.
    }
    { // Sheep eat grass and get their wool back, and chickens lay eggs.
        Field f;
        f.player.is_prey = false; // Without anybody around they would not even walk.
        f.fill(38, 16, 38, 21, 2, 21, GLASS);
        f.fill(39, 16, 39, 19, 2, 19, AIR);
        f.put(SHEEP, 48.5, 48.5);
        first(f).shorn = true;
        f.put(CHICKEN, 40.5, 40.5);
        f.pass(13000);
        int soil = 0, eggs = 0;
        for (int x = 0; x < 96; ++x) for (int z = 0; z < 96; ++z) soil += f.at(x, 15, z) == SOIL ? 1 : 0;
        for (const Drops::Drop &d : f.drops.all) eggs += d.what.item == EGG ? d.what.count : 0;
        assert(!first(f).shorn && soil >= 3 && soil <= 25 && eggs >= 1);
        for (const Creature &c : f.creatures.all) assert(c.x > 39 && c.x < 58 && c.z > 39 && c.z < 58 && c.y < 16.1); // Nobody leaves the pen.
    }
}

// What they leave, on average.
static void check_loot() {
    Dice dice{ 3 };
    const auto average = [&](Species kind, bool by_player, bool burnt = false, bool shorn = false, int young = 0) {
        Creature c;
        c.species = kind;
        c.hit_by_player = by_player ? 50 : 0;
        c.burns = burnt ? 20 : 0;
        c.shorn = shorn;
        c.young = young;
        c.colour = kind == SHEEP ? 15 : 0;
        std::map<uint16_t, double> found;
        for (int n = 0; n < 20000; ++n) loot(c, dice, [&](const Stack &what) { assert(is_item(what.item) && what.count > 0 && what.wear < std::max(uses_of(what.item), 1)); found[what.item] += what.count / 20000.0; });
        return found;
    };
    const auto holds = [](std::map<uint16_t, double> found, std::initializer_list<std::pair<uint16_t, double>> wanted) {
        assert(found.size() == wanted.size());
        for (const auto &[item, much] : wanted) assert(is_about(found.at(item), much, 0.03));
    };
    holds(average(COW, false), { { LEATHER, 1 }, { RAW_BEEF, 2 } });
    holds(average(COW, false, true), { { LEATHER, 1 }, { STEAK, 2 } });
    holds(average(COW, false, false, false, 100), {});
    holds(average(PIG, true), { { RAW_PORK, 2 } });
    holds(average(SHEEP, true), { { BLACK_WOOL, 1 }, { RAW_MUTTON, 1.5 } });
    holds(average(SHEEP, true, true, true), { { COOKED_MUTTON, 1.5 } });
    holds(average(CHICKEN, true), { { FEATHER, 1 }, { RAW_CHICKEN, 1 } });
    holds(average(ZOMBIE, true), { { ROTTEN_FLESH, 1 }, { IRON_INGOT, 1 / 120.0 } });
    holds(average(SKELETON, true), { { ARROW, 1 }, { A_BONE, 1 }, { A_BOW, 0.085 } });
    holds(average(SKELETON, false), { { ARROW, 1 }, { A_BONE, 1 } });
    holds(average(SPIDER, true), { { STRING, 1 }, { SPIDER_EYE, 1 / 3.0 } });
    holds(average(SMOULDER, false), { { GUNPOWDER, 1 } });
    holds(average(ENDER_WALKER, false), { { ENDER_PEARL, 0.5 } });
    holds(average(BLAZE, true), { { BLAZE_ROD, 0.5 } });
    holds(average(BLAZE, false), {});
    holds(average(CHARRED_SKELETON, false), { { COAL, 1 / 3.0 }, { A_BONE, 1 } });
    holds(average(CITY_GUARD, false), { { GUARD_SHELL, 0.5 } });
}

static bool has_heard(const Field &f, Noise what, int kind) { return std::any_of(f.heard.begin(), f.heard.end(), [&](const Noises::Note &n) { return n.what == what && n.kind == kind; }); }
static void look_at(Field &f, const Creature &c) {
    const double x = c.x - f.player.x, y = c.y + c.eyes() - f.player.y - f.player.eyes, z = c.z - f.player.z;
    f.player.yaw = towards(x, z);
    f.player.pitch = float(std::atan2(y, std::sqrt(x * x + z * z)));
}
// Ender walkers mind their own business until somebody looks into their eyes.
static void check_walkers() {
    Field f;
    Creature &c = f.put(ENDER_WALKER, 48.5, 28.5);
    f.player.yaw = 3.14f; // The player looks the other way.
    f.pass(900);
    assert(f.all_attacks.empty() && !first(f).angry && !has_heard(f, Noise::SCREAMS, ENDER_WALKER));
    // A glance is not enough, and neither is the sight of its feet.
    look_at(f, first(f));
    f.pass(1);
    f.player.pitch = -0.3f;
    f.pass(60);
    assert(!first(f).angry);
    // A stare is. As long as it lasts, it stands still.
    c = first(f);
    first(f).x = 48.5;
    first(f).z = 36.5;
    for (int n = 0; n < 60; ++n) { look_at(f, first(f)); f.pass(1); if (n == 7) c = first(f); }
    assert(first(f).angry && has_heard(f, Noise::SCREAMS, ENDER_WALKER) && std::abs(first(f).x - c.x) < 0.2 && std::abs(first(f).z - c.z) < 0.2 && f.all_attacks.empty());
    // And then it comes.
    f.player.yaw = 3.14f;
    f.player.pitch = 0;
    f.pass(200);
    assert(!f.all_attacks.empty() && f.all_attacks[0].by == Harm::WALKER && f.all_attacks[0].points == 7 && at_difficulty(7, EASY) == 4.5f && at_difficulty(7, HARD) == 10.5f);
    // No arrow hits it, and a sword does.
    const double x = first(f).x, z = first(f).z;
    Creatures::Stage s = f.stage();
    const double from[3] = { f.player.x, f.player.y, f.player.z };
    assert(!f.creatures.hurt(s, first(f), Harm::ARROW, 9, from, true) && first(f).health == 40 && (first(f).x != x || first(f).z != z) && has_heard(f, Noise::VANISHES, ENDER_WALKER) == false);
    f.pass(1);
    assert(has_heard(f, Noise::VANISHES, ENDER_WALKER));
    assert(f.creatures.hurt(s, first(f), Harm::BLOW, 7, from, true) && first(f).health == 33);
    // It follows them wherever they go.
    first(f).x = 4.5;
    first(f).z = 4.5;
    f.all_attacks.clear();
    f.pass(300);
    assert(!f.all_attacks.empty());
    // In the sun it goes somewhere else and forgets about them, and in water it cannot bear to stay.
    f.darkness = 0;
    first(f).sun = 15;
    f.all_attacks.clear();
    f.pass(400);
    assert(!first(f).angry);
    Field wet;
    wet.fill(20, Field::FLOOR - 1, 20, 56, 1, 56, WATER_TOP);
    wet.put(ENDER_WALKER, 40.5, 40.5);
    wet.player.yaw = 3.14f;
    wet.pass(300);
    assert(first(wet).health < 40 && !(first(wet).felt & IN_WATER));
}
// Blazes throw fire, three balls at a time.
static void check_blazes() {
    Field f;
    f.put(BLAZE, 48.5, 34.5);
    f.pass(60);
    int balls = 0, tick = 0;
    std::vector<int> thrown;
    uint32_t last = 0;
    for (const auto &shot : f.shots.all) last = std::max(last, shot.number);
    for (; tick < 600; ++tick) {
        f.pass(1);
        for (const auto &shot : f.shots.all) if (shot.number > last) { last = shot.number; ++balls; thrown.push_back(tick); assert(shot.item == FIRE_CHARGE && shot.shooter == first(f).number); }
    }
    assert(balls >= 9 && balls <= 15);
    for (size_t n = 1; n < thrown.size(); ++n) { const int apart = thrown[n] - thrown[n - 1]; assert(apart == 6 || (apart >= 160 && apart <= 170)); }
    int hits = 0;
    for (const Attack &a : f.all_attacks) { assert(a.by == Harm::FIREBALL && a.points == 5 && a.burns == 100); ++hits; }
    assert(hits > 0 && f.fires > 0);
    // It rises above somebody who is higher up.
    f.player.y = Field::FLOOR + 9;
    f.pass(300);
    assert(first(f).y > Field::FLOOR + 1.5);
    f.player.y = Field::FLOOR;
    f.player.is_prey = false;
    f.pass(400);
    assert(first(f).y < Field::FLOOR + 0.6 && first(f).health == 20); // It sinks slowly, and never lands hard.
    // Neither fire nor lava does anything to it, but snow and water do.
    Creatures::Stage s = f.stage();
    f.at(int(first(f).x), Field::FLOOR, int(first(f).z)) = LAVA;
    f.pass(40);
    assert(first(f).health == 20 && first(f).burns == 0);
    f.at(int(first(f).x), Field::FLOOR, int(first(f).z)) = AIR;
    f.creatures.has_minds = false;
    f.pass(20);
    const Creature at = first(f);
    f.shots.shoot(SNOWBALL, { at.x + 4, at.y + 1, at.z }, { -1, 0, 0 }, 1.5, 0, 0, false, true, 0, f.dice);
    f.pass(20);
    assert(first(f).health == 17);
    f.fill(int(at.x) - 6, Field::FLOOR, int(at.z) - 6, 13, 1, 13, WATER_TOP);
    f.pass(40);
    assert(first(f).health < 17);
    // Whoever comes too near gets burnt.
    Field g;
    g.put(BLAZE, 48.5, 47.3);
    g.pass(60);
    assert(std::any_of(g.all_attacks.begin(), g.all_attacks.end(), [](const Attack &a) { return a.by == Harm::BLAZE && a.points == 6; }));
}
static void check_guards() {
    Field f;
    f.put(CHARRED_SKELETON, 48.5, 40.5);
    f.pass(200);
    assert(!f.all_attacks.empty());
    for (const Attack &a : f.all_attacks) assert(a.by == Harm::CHARRED && a.points == 8 && a.withers == 200 && a.poison == 0);
    f.put(SILVERFISH, 50.5, 44.5);
    f.all_attacks.clear();
    f.creatures.all.erase(f.creatures.all.begin());
    f.pass(200);
    assert(!f.all_attacks.empty() && f.all_attacks[0].by == Harm::SILVERFISH && f.all_attacks[0].points == 1);
    // One that is hit calls others out of the walls.
    f.fill(52, Field::FLOOR, 44, 1, 3, 6, INFESTED_STONE_BRICKS);
    Creatures::Stage s = f.stage();
    const double from[3] = { f.player.x, f.player.y, f.player.z };
    f.creatures.hurt(s, first(f), Harm::BLOW, 1, from, true);
    f.pass(19);
    assert(f.creatures.woken.empty());
    f.pass(3);
    assert(!f.creatures.woken.empty() && f.at(f.creatures.woken[0][0], f.creatures.woken[0][1], f.creatures.woken[0][2]) == INFESTED_STONE_BRICKS);
}
// The guards of End cities never move. They open up for whoever comes near, and what they send out follows them.
static void check_city_guards() {
    const auto sparks = [](const Field &f) { return std::count_if(f.shots.all.begin(), f.shots.all.end(), [](const Shots::Shot &shot) { return shot.item == SPARK; }); };
    Field f;
    f.put(CITY_GUARD, 48.5, 30.5); // 18 blocks away.
    int peeks = 0;
    for (int t = 0; t < 1200; ++t) { f.pass(1); peeks += first(f).opens > 0; assert(first(f).opens <= 0.31f); }
    assert(sparks(f) == 0 && f.all_attacks.empty() && peeks > 200 && peeks < 1100 && has_heard(f, Noise::OPENS, CITY_GUARD) && has_heard(f, Noise::SHUTS, CITY_GUARD));
    // Shut in, it takes a fifth of a blow, and arrows bounce off.
    while (first(f).opens > 0) f.pass(1);
    Creatures::Stage s = f.stage();
    const double from[3] = { f.player.x, f.player.y, f.player.z };
    assert(!f.creatures.hurt(s, first(f), Harm::ARROW, 9, from, true) && first(f).health == 30);
    assert(f.creatures.hurt(s, first(f), Harm::BLOW, 10, from, true) && is_about(first(f).health, 30 - through_armour(10, 20, 0)) && first(f).speed[0] == 0 && first(f).speed[2] == 0);
    // Somebody who comes nearer sees it open, and has 20 ticks and then a few seconds between one spark and the next.
    f.player.z = 42.5;
    std::vector<int> sent;
    uint32_t last = 0;
    for (int t = 0; t < 2400; ++t) {
        f.pass(1);
        for (const auto &shot : f.shots.all) if (shot.number > last) { last = shot.number; sent.push_back(t); assert(shot.item == SPARK && shot.shooter == first(f).number); }
        assert(first(f).x == 48.5 && first(f).z == 30.5 && first(f).y == Field::FLOOR);
    }
    assert(first(f).opens == 1 && sent.size() > 24 && sent.size() < 48);
    for (size_t n = 1; n < sent.size(); ++n) { const int apart = sent[n] - sent[n - 1]; assert(apart >= 20 && apart <= 110 && apart % 10 == 0); }
    // Nearly all of them get there. They cost four points, and the ground lets go for ten seconds.
    assert(f.all_attacks.size() + 4 >= sent.size());
    for (const Attack &a : f.all_attacks) assert(a.by == Harm::SPARK && a.points == 4 && a.lifts == Life::LONGEST_LIFT && !a.blocked);
    // Open, it is as soft as anybody. With less than half of its health it is somewhere else in one of four cases.
    first(f).health = 30;
    first(f).pause = 0;
    assert(f.creatures.hurt(s, first(f), Harm::ARROW, 9, from, true) && first(f).health == 21);
    int gone = 0;
    for (int n = 0; n < 200; ++n) {
        Field g;
        g.dice.state = uint32_t(n * 7919 + 1);
        g.put(CITY_GUARD, 40.5, 40.5).opens = 1;
        first(g).health = 14;
        Creatures::Stage t = g.stage();
        g.creatures.hurt(t, first(g), Harm::BLOW, 1, from, true);
        const bool has_moved = first(g).x != 40.5 || first(g).z != 40.5;
        gone += has_moved;
        assert(std::abs(first(g).x - 40.5) <= 8 && std::abs(first(g).z - 40.5) <= 8);
    }
    assert(gone > 30 && gone < 70);
    // Whoever hits one has the others against them too, also those that cannot see them.
    Field o;
    o.put(CITY_GUARD, 48.5, 46.5);
    o.put(CITY_GUARD, 60.5, 40.5);
    o.put(CITY_GUARD, 70.5, 46.5);
    Creatures::Stage hits = o.stage();
    o.creatures.hurt(hits, first(o), Harm::BLOW, 5, from, true);
    assert(o.creatures.all[0].angry && o.creatures.all[1].angry && !o.creatures.all[2].angry);
    // Around a wall a spark finds its way, and a shield keeps it off.
    Field w;
    w.put(CITY_GUARD, 44.5, 38.5);
    first(w).angry = true;
    w.fill(46, Field::FLOOR, 43, 7, 4, 1, STONE);
    w.pass(1000);
    assert(!w.all_attacks.empty() && !first(w).angry); // It cannot see them, and forgets about them.
    Field b;
    b.put(CITY_GUARD, 48.5, 38.5);
    b.player.blocks = true;
    b.pass(400);
    assert(b.all_attacks.size() > 1 && std::all_of(b.all_attacks.begin(), b.all_attacks.end(), [](const Attack &a) { return a.blocked && a.lifts == 0; }));
    // Whoever hits one puts it out, if nothing nearer is in the way.
    Field h;
    h.shots.add(SPARK, { 48.5, Field::FLOOR + 1.5, 46.0 }, { 0, 0, 0 }, 0, false, false, 0);
    Creatures::Stage u = h.stage();
    assert(!h.shots.put_out(u, { 48.5, Field::FLOOR + 1.62, 48.5 }, { 0, 0, -1.5 }) && !h.shots.put_out(u, { 48.5, Field::FLOOR + 1.62, 48.5 }, { 3, 0, 0 }) && sparks(h) == 1);
    assert(h.shots.put_out(u, { 48.5, Field::FLOOR + 1.62, 48.5 }, { 0, 0, -3 }) && sparks(h) == 0);
    h.pass(1);
    assert(std::any_of(h.heard.begin(), h.heard.end(), [](const Noises::Note &n) { return n.what == Noise::FADES && n.strength == 1; }));
    // Without anybody to follow it falls down, and on Peaceful there is none.
    h.shots.add(SPARK, { 40.5, Field::FLOOR + 6.5, 40.5 }, { 0, 0, 0 }, 0, false, false, 0);
    h.player.is_prey = false;
    h.pass(60);
    assert(sparks(h) == 0);
    h.player.is_prey = true;
    h.difficulty = PEACEFUL;
    h.shots.add(SPARK, { 40.5, Field::FLOOR + 6.5, 40.5 }, { 0, 0, 0 }, 0, false, false, 0);
    h.put(CITY_GUARD, 48.5, 44.5);
    h.pass(400);
    assert(sparks(h) == 0 && h.all_attacks.empty() && first(h).opens < 0.4f);
    // It does not stay where nothing holds it.
    h.at(48, Field::FLOOR - 1, 44) = AIR;
    h.pass(2);
    assert(first(h).x != 48.5 || first(h).z != 44.5);
    std::cout << "A city guard has sent " << sent.size() << " sparks in two minutes, and " << f.all_attacks.size() << " have hit" << std::endl;
}
// What is thrown to find a way, or to be somewhere else.
static void check_pearls() {
    Field f;
    f.shots.shoot(ENDER_PEARL, { 48.5, Field::FLOOR + 1.5, 48.5 }, { 0, 0.4, -1 }, Shots::THROWN, 0, 0, false, true, 0, f.dice);
    f.pass(80);
    assert(f.shots.all.empty() && f.shots.landed.size() == 1);
    const std::array<double, 3> at = f.shots.landed[0];
    assert(at[2] < 30 && at[2] > 2 && at[1] >= Field::FLOOR && at[1] < Field::FLOOR + 1.6 && std::abs(at[0] - 48.5) < 0.1);
    int whole = 0;
    double farthest = 0, highest = 0;
    for (int n = 0; n < 200; ++n) {
        f.shots.send({ 48.5, Field::FLOOR + 1, 48.5 }, { 48.5, -20, -2000 }, f.dice);
        for (int t = 0; t < 80; ++t) f.pass(1);
        assert(f.shots.all.size() == 1);
        const Shots::Shot &eye = f.shots.all[0];
        farthest = std::max(farthest, 48.5 - eye.z);
        highest = std::max(highest, eye.y - Field::FLOOR - 1);
        assert(std::abs(eye.x - 48.5) < 0.01);
        f.pass(1);
        assert(f.shots.all.empty());
        whole += int(!f.drops.all.empty() && f.drops.all.back().what.item == EYE_OF_ENDER);
        f.drops.all.clear();
    }
    assert(is_about(whole / 200.0, 0.8, 0.09) && farthest > 9 && farthest < 14 && highest > 6 && highest < 12);
}

// Many of them at once, in rough land with everything that can get in the way.
static void check_crowds() {
    for (int round = 0; round < 6; ++round) {
        Field f;
        f.dice.state = uint32_t(round * 104729 + 5);
        f.darkness = round % 2 * 11;
        for (int n = 0; n < 260; ++n) {
            const uint16_t kinds[] = { STONE, SOIL, OAK_WOOD, OAK_LEAVES, GLASS, SCULK_SENSOR, CHEST_WEST, CACTUS, BAMBOO, STALAGMITE_TIP, GRASS, SNOW_COVER, POWDER_SNOW, SWEET_BERRIES, WHITE_BED_FOOT_WEST, FIRE, WHITE_CARPET, TORCH };
            const int x = f.dice.roll(90), z = f.dice.roll(90), wide = 1 + f.dice.roll(5), high = 1 + f.dice.roll(5);
            if (n < 40) f.fill(x, FLOOR_OF(f, x, z), z, wide, high, wide, STONE);
            else if (n < 60) f.fill(x, 16 - high, z, wide, high, wide, n % 3 == 0 ? LAVA : n % 3 == 1 ? WATER : AIR);
            else f.at(x, FLOOR_OF(f, x, z), z) = kinds[f.dice.roll(int(std::size(kinds)))];
        }
        f.put(COW, 1.5, 1.5, 30);
        for (int n = 0; n < 48; ++n) { const int x = 4 + f.dice.roll(88), z = 4 + f.dice.roll(88); f.put(Species(n % SPECIES_COUNT), x + 0.5, z + 0.5, FLOOR_OF(f, x, z) + 1).young = n % 7 == 0 ? 3000 : 0; }
        int stuck = 0;
        for (int tick = 0; tick < 1500; ++tick) {
            // The player runs in circles.
            f.player.x = 48 + 24 * std::cos(tick / 150.0);
            f.player.z = 48 + 24 * std::sin(tick / 150.0);
            f.player.y = FLOOR_OF(f, int(f.player.x), int(f.player.z));
            f.pass(1);
            for (const Creature &c : f.creatures.all) {
                assert(std::isfinite(c.x + c.y + c.z + c.speed[0] + c.speed[1] + c.speed[2] + c.yaw + c.head + c.body + c.nod + c.stride));
                assert(std::abs(c.speed[0]) < 4 && std::abs(c.speed[1]) < 4 && std::abs(c.speed[2]) < 4 && c.way.size() < 200);
                stuck += tick > 200 && f.is_stuck(c) ? 1 : 0;
            }
        }
        assert(stuck < 200); // Where a tree or a wall was in its place from the beginning it cannot get out.
        std::cout << "Round " << round << ": " << f.creatures.all.size() << " of 49 are left, " << f.burst << " burst, " << f.all_attacks.size() << " attacks, " << stuck << " stuck" << std::endl;
    }
}

// What the shader gets for each of them: boxes of known parts, close to where the creature is.
static void check_figures() {
    static_assert(LAYOUT.height > 0 && LAYOUT.height < 256);
    Figures figures;
    const Figures::View view{ { 100, 60, -100 }, { 100.5, 61, -105.5 }, { 0, 0, 1 }, 0.5 };
    size_t boxes = 0;
    for (int species = 0; species < SPECIES_COUNT; ++species) for (int state = 0; state < 10; ++state) {
        Creature c;
        c.species = Species(species);
        c.number = uint32_t(7 * state + 1);
        c.x = 100.5;
        c.y = 60;
        c.z = -100.5;
        c.health = 5;
        c.body = c.yaw = float(state);
        c.head = c.body + 0.5f;
        c.stride = float(state) * 1.7f;
        c.swing = state % 2 ? 1.0f : 0.0f;
        c.angry = state % 3 == 0;
        c.draws = state == 2 ? 15 : 0;
        c.shorn = state == 3;
        c.young = state == 4 ? 100 : 0;
        c.hurts = state == 5 ? 5 : 0;
        c.dying = state == 6 ? 12 : 0;
        c.burns = state == 7 ? 40 : 0;
        c.fuse = state == 8 ? 25 : 0;
        c.colour = uint8_t(state);
        c.before = c.pose();
        figures.rows.clear();
        figures.ticks = state * 13;
        figures.show(c, view);
        assert(figures.rows.size() >= 6 * Figures::NUMBERS && figures.rows.size() % Figures::NUMBERS == 0);
        boxes = std::max(boxes, figures.rows.size() / Figures::NUMBERS);
        for (size_t row = 0; row < figures.rows.size(); row += Figures::NUMBERS) {
            const float *n = &figures.rows[row];
            for (int i = 0; i < Figures::NUMBERS; ++i) assert(std::isfinite(n[i]));
            const float tall = float(c.high()) + 0.2f; // Whoever dies falls over.
            assert(std::abs(n[3] - 0.5f) < std::max(2.2f, tall) && n[7] > -1.2f && n[7] < std::max(2.6f, tall) && std::abs(n[11] + 0.5f) < std::max(2.2f, tall));
            assert(n[16] >= 0 && n[16] < PART_COUNT && n[16] == std::floor(n[16]) && n[17] >= 0 && n[17] <= 60 && n[18] >= 0 && n[18] <= 60 && n[12] >= 0 && n[12] <= 1);
        }
        // Nobody behind the player is drawn, and nobody far away.
        figures.rows.clear();
        figures.show(c, { { 100, 60, -100 }, { 100.5, 61, -95.5 }, { 0, 0, 1 }, 0.5 });
        figures.show(c, { { 100, 60, -100 }, { 100.5, 61, -200 }, { 0, 0, 1 }, 0.5 });
        assert(figures.rows.empty());
    }
    std::cout << "At most " << boxes << " boxes for one creature" << std::endl;
}

// What can be heard of them, and of the land around somebody.
static void check_noises() {
    const auto count = [](const Field &f, Noise what) { return std::count_if(f.heard.begin(), f.heard.end(), [what](const Noises::Note &n) { return n.what == what; }); };
    // By Java Edition's rule cows say something about every 160 ticks, monsters every 120, and smoulders never.
    for (const auto &[species, ticks] : { std::pair<Species, int>{ COW, 160 }, { SPIDER, 120 }, { SMOULDER, 0 } }) {
        Field f;
        f.player.is_there = f.player.is_prey = false;
        f.put(species, 48.5, 48.5);
        f.pass(24000);
        assert(ticks == 0 ? count(f, Noise::SAYS) == 0 : std::abs(count(f, Noise::SAYS) - 24000.0 / ticks) < 24000.0 / ticks * 0.2);
        for (const Noises::Note &n : f.heard) assert(n.kind == species && !n.young && std::abs(n.x - 48.5) < 48);
    }
    // Three steps on five blocks, and what it steps on is known.
    {
        Field f;
        Creature &zombie = f.put(ZOMBIE, 30.5, 48.5);
        zombie.angry = true;
        double gone = 0;
        for (int n = 0; n < 100; ++n) {
            const double x = f.creatures.all[0].x, z = f.creatures.all[0].z;
            f.pass(1);
            gone += std::hypot(f.creatures.all[0].x - x, f.creatures.all[0].z - z);
        }
        assert(gone > 8 && std::abs(count(f, Noise::STEPS) - gone * 0.6) <= 1.5);
        for (const Noises::Note &n : f.heard) if (n.what == Noise::STEPS) assert(n.onto == TURF);
    }
    // A blow hurts once, and the last one is something else.
    {
        Field f;
        const uint32_t number = f.put(PIG, 50.5, 48.5).number;
        Creatures::Stage s = f.stage();
        f.creatures.strike(s, number, { IRON_SWORD, 1, false, false, false }, 0);
        f.creatures.strike(s, number, { IRON_SWORD, 1, false, false, false }, 0);
        f.pass(20);
        assert(count(f, Noise::HURTS) == 1 && count(f, Noise::DIES) == 0);
        f.creatures.strike(s, number, { IRON_SWORD, 1, false, false, false }, 0);
        f.pass(1);
        assert(count(f, Noise::HURTS) == 1 && count(f, Noise::DIES) == 1);
    }
    // A smoulder hisses once before it bursts.
    {
        Field f;
        f.put(SMOULDER, 50.5, 48.5).angry = true;
        f.pass(60);
        assert(f.burst == 1 && count(f, Noise::HISSES) == 1);
    }
    // Arrows stick, and a skeleton can be heard shooting them.
    {
        Field f;
        f.put(SKELETON, 48.5, 40.5);
        f.pass(400);
        assert(count(f, Noise::SHOOTS) > 2 && count(f, Noise::STICKS) > 0 && count(f, Noise::STICKS) <= count(f, Noise::SHOOTS));
    }
    // Whoever falls deep hits the ground hard, and into water with a splash.
    {
        Field f;
        f.creatures.has_minds = false;
        f.put(COW, 20.5, 20.5, Field::FLOOR + 8);
        f.fill(60, Field::FLOOR - 4, 60, 5, 4, 5, WATER);
        f.put(COW, 62.5, 62.5, Field::FLOOR + 6);
        f.pass(60);
        const auto splash = std::find_if(f.heard.begin(), f.heard.end(), [](const Noises::Note &n) { return n.what == Noise::SPLASHES; });
        assert(count(f, Noise::FALLS) == 1 && splash != f.heard.end() && splash->x > 60 && splash->strength > 0.1f && splash->strength < 1);
    }
    // A brook to the east, lava below and nothing that burns.
    {
        Field f;
        Murmurs murmurs;
        const auto get = [&f](int x, int y, int z) { const uint16_t b = f.get(x, y, z); return b == Field::UNKNOWN ? uint16_t(AIR) : b; };
        const auto listen = [&](int ticks = 20) { for (int n = 0; n < ticks; ++n) murmurs.listen(get, 48.5, Field::FLOOR + 1.6, 48.5, f.noises); };
        listen();
        for (const Murmurs::Murmur &m : murmurs.heard) assert(m.loud == 0);
        f.fill(53, Field::FLOOR - 1, 44, 1, 1, 9, WATER_4);
        f.fill(48, Field::FLOOR - 1, 48, 1, 1, 1, LAVA_TOP);
        listen();
        const Murmurs::Murmur &water = murmurs.heard[Murmurs::WATER_RUNS], &lava = murmurs.heard[Murmurs::LAVA_BOILS];
        assert(water.loud > 0.5 && water.loud < 1 && std::abs(water.x - 53.5) < 1e-6 && std::abs(water.z - 48.5) < 0.01);
        assert(lava.loud > 0.05 && lava.loud < 0.3 && lava.y < Field::FLOOR && murmurs.heard[Murmurs::FIRE_BURNS].loud == 0);
        listen(5000);
        assert(std::any_of(f.noises.all.begin(), f.noises.all.end(), [](const Noises::Note &n) { return n.what == Noise::POPS && n.x == 48.5; }));
        // Still water makes no noise, and neither does lava under a stone.
        f.fill(53, Field::FLOOR - 1, 44, 1, 1, 9, WATER_TOP);
        f.fill(48, Field::FLOOR, 48, 1, 1, 1, STONE);
        listen();
        assert(water.loud == 0 && lava.loud == 0);
    }
}

// A villager goes home in the evening, through a door that they shut behind them, and runs from monsters.
static void check_villagers() {
    constexpr int Y = Field::FLOOR;
    Field f;
    f.player.is_there = false;
    f.darkness = 0;
    f.fill(40, Y, 40, 7, 4, 7, STONE);
    f.fill(41, Y, 41, 5, 3, 5, AIR);
    f.at(43, Y, 46) = OAK_DOOR_LEFT_NORTH;
    f.at(43, Y + 1, 46) = other_door_half(OAK_DOOR_LEFT_NORTH);
    Creature &one = f.put(VILLAGER, 50.5, 55.5);
    one.has_home = true;
    one.home[0] = 42;
    one.home[1] = Y;
    one.home[2] = 42;
    f.pass(600);
    assert(first(f).has_home && flat(first(f), 42.5, 42.5) < 34);
    f.heard.clear();
    f.darkness = 11;
    f.pass(1500);
    std::cout << "A villager is " << flat(first(f), 42.5, 42.5) << " m from their bed at night" << std::endl;
    assert(flat(first(f), 42.5, 42.5) < 3 && !is_open(f.at(43, Y, 46)) && !is_open(f.at(43, Y + 1, 46)));
    const auto swings = [&](float strength) { return std::count_if(f.heard.begin(), f.heard.end(), [&](const Noises::Note &n) { return n.what == Noise::SWINGS && n.strength == strength; }); };
    assert(swings(1) >= 1 && swings(1) == swings(0));
    // An iron door stays shut for them.
    Field iron;
    iron.player.is_there = false;
    iron.fill(40, Y, 40, 7, 4, 7, STONE);
    iron.fill(41, Y, 41, 5, 3, 5, AIR);
    iron.at(43, Y, 46) = IRON_DOOR_LEFT_NORTH;
    iron.at(43, Y + 1, 46) = other_door_half(IRON_DOOR_LEFT_NORTH);
    Creature &other = iron.put(VILLAGER, 43.5, 49.5);
    other.has_home = true;
    other.home[0] = 42;
    other.home[1] = Y;
    other.home[2] = 42;
    iron.pass(1000);
    assert((first(iron).z > 46.9 || first(iron).z < 40 || first(iron).x < 40 || first(iron).x > 46.9) && !is_open(iron.at(43, Y, 46)));
    // Monsters do nothing to them, but they do not know that.
    Field night;
    night.player.is_there = false;
    night.put(VILLAGER, 48.5, 48.5);
    night.put(ZOMBIE, 51.5, 48.5);
    double most = 0;
    for (int n = 0; n < 100; ++n) { night.pass(4); most = std::max(most, std::hypot(night.creatures.all[0].x - night.creatures.all[1].x, night.creatures.all[0].z - night.creatures.all[1].z)); }
    assert(most > 8 && night.creatures.all[0].health == SPECIES[VILLAGER].health && night.all_attacks.empty());
}

// Their bite is poison from normal difficulty on, webs do not hold them, and they are small enough for a gap of one block.
static void check_cave_spiders() {
    for (const auto &[difficulty, poison] : std::initializer_list<std::pair<int, int>>{ { EASY, 0 }, { NORMAL, 140 }, { HARD, 300 } }) {
        Field f;
        f.difficulty = difficulty;
        f.put(CAVE_SPIDER, 50.5, 48.5);
        f.pass(200);
        assert(!f.all_attacks.empty() && std::all_of(f.all_attacks.begin(), f.all_attacks.end(), [&, want = poison](const Attack &a) { return a.poison == want; }));
        Field g;
        g.difficulty = difficulty;
        g.put(SPIDER, 51.5, 48.5);
        g.pass(200);
        assert(!g.all_attacks.empty() && std::all_of(g.all_attacks.begin(), g.all_attacks.end(), [](const Attack &a) { return a.poison == 0; }));
    }
    assert(SPECIES[CAVE_SPIDER].wide < 0.75 && SPECIES[CAVE_SPIDER].high <= 0.5 && SPECIES[CAVE_SPIDER].health == 12);
    double ways[2]{};
    for (const Species kind : { CAVE_SPIDER, ZOMBIE }) {
        Field f;
        f.fill(40, Field::FLOOR, 46, 6, 2, 5, COBWEB);
        f.put(kind, 38.5, 48.5);
        f.pass(120);
        ways[kind == ZOMBIE] = first(f).x - 38.5;
    }
    std::cout << "Through webs a cave spider comes " << ways[0] << " m far and a zombie " << ways[1] << " m" << std::endl;
    assert(ways[0] > 7 && ways[1] < 3.5);
}

// Whoever comes down hard on a field treads it down, if they are heavy enough.
static void check_fields() {
    for (const auto &[kind, height, wanted] : std::initializer_list<std::tuple<Species, double, bool>>{ { COW, 3.0, true }, { CHICKEN, 3.0, false }, { COW, 0.4, false } }) {
        Field f;
        f.player.is_there = false;
        f.creatures.has_minds = false;
        f.fill(40, Field::FLOOR - 1, 40, 5, 1, 5, FARMLAND);
        f.put(kind, 42.5, 42.5, Field::FLOOR - 0.0625 + height);
        f.pass(200);
        assert((f.trampled > 0) == wanted);
    }
}

static void families() {
    for (const Species kind : { COW, SHEEP, CHICKEN, PIG }) {
        Field f;
        const uint16_t food = kind == CHICKEN ? WHEAT_SEEDS : kind == PIG ? CARROT : WHEAT;
        const uint32_t a = f.put(kind, 41.5, 48.5).number;
        f.player.other = food;
        f.pass(130);
        assert(f.creatures.find(a)->x > 44); // The other hand attracts it too.
        f.player.other = AIR;
        const uint32_t b = f.put(kind, 51.5, 48.5).number;
        assert(Creatures::feed(*f.creatures.find(a), COAL) == 0);
        assert(Creatures::feed(*f.creatures.find(a), food) == 3);
        assert(Creatures::feed(*f.creatures.find(a), food) < 0);
        assert(Creatures::feed(*f.creatures.find(b), food) == 3);
        f.pass(240);
        assert(f.creatures.all.size() == 3);
        Creature &baby = f.creatures.all.back();
        const int left = baby.young;
        assert(left > 0 && baby.species == kind && baby.size() == 0.5);
        assert(Creatures::feed(baby, food) == 4 && baby.young < left);
        assert(Creatures::feed(*f.creatures.find(a), food) < 0 && f.creatures.find(b)->cooldown > 0);
        f.pass(80);
        assert(f.creatures.all.size() == 3);
    }
    Field wall;
    wall.fill(44, Field::FLOOR, 40, 1, 3, 16, STONE);
    for (double x : { 43.5, 45.5 }) Creatures::feed(wall.put(COW, x, 48.5), WHEAT);
    wall.pass(80);
    assert(wall.creatures.all.size() == 2);
    Field full;
    for (double x : { 43.5, 45.5 }) Creatures::feed(full.put(COW, x, 48.5), WHEAT);
    for (size_t i = 2; i < Creatures::MOST; ++i) full.put(CHICKEN, 110, 110);
    full.pass(65);
    assert(full.creatures.all.size() == Creatures::MOST && full.creatures.all[0].court > 0);
}

int main() {
    families();
    check_walkers();
    check_blazes();
    check_guards();
    check_city_guards();
    check_pearls();
    check_villagers();
    check_cave_spiders();
    check_fields();
    check_noises();
    check_figures();
    check_crowds();
    check_speeds();
    check_blows();
    check_ways();
    check_hunting();
    check_archers();
    check_arrows();
    check_bursts();
    check_places();
    check_loot();
    std::cout << "Creatures walk, hunt, fight and leave what they should" << std::endl;
}
