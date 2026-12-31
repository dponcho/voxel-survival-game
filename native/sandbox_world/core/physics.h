#pragma once
#include "blocks.h"
#include "touch.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <unordered_set>
#include <vector>

namespace cairn {
// What blocks do by themselves, by the rules of Java Edition: water and lava run and dry
// up, they turn each other into rock, sand falls, and what has lost its hold comes loose.
//
// Nothing happens to blocks that were left alone. A change makes the block itself and the
// six around it think again, a moment later, and what they do then is the next change.
// Time counts in ticks, of which there are 20 in a second.
class Physics {
public:
    // The blocks it works on.
    class Ground {
    public:
        static constexpr uint16_t UNKNOWN = 0xFFFF; // Not loaded at the moment.
        virtual ~Ground() = default;
        virtual bool grow_tree(int, int, int) { return false; }
        virtual bool rains_at(int, int, int) { return false; }
        virtual uint16_t get(int x, int y, int z) = 0;
        // False if this has to wait a moment. Where nothing may change it does nothing.
        virtual bool set(int x, int y, int z, uint16_t block) = 0;
    };
    struct Cell { int x, y, z; };
    // A block on its way down. It is no part of the ground meanwhile.
    struct Falling {
        uint16_t block;
        int x, z;
        double y, speed;  // Its lower side, and what it falls in one tick.
        double before;    // Where it was a tick ago.
        uint32_t number;  // Tells it from the others.
    };
    static constexpr size_t MOST_FALLING = 200, MOST_PLANS = 100000;
    static constexpr int FALLS_AFTER = 2, WATER_TICKS = 5, LOOK_AGAIN = 40;

    explicit Physics(bool is_nether) : lava_loss(is_nether ? 1 : 2), lava_view(is_nether ? 4 : 2), lava_ticks(is_nether ? 10 : 30) {}

    // To be called after every change that somebody else makes.
    void notice(Ground &ground, int x, int y, int z) {
        wake(ground, x, y, z);
        for (const Cell &way : AROUND) wake(ground, x + way.x, y + way.y, z + way.z);
    }
    // Makes one block think about its place.
    void wake(Ground &ground, int x, int y, int z) {
        const uint16_t block = ground.get(x, y, z);
        if (block == AIR || block == Ground::UNKNOWN) return;
        const Liquid kind = liquid_in(block);
        if (kind == Liquid::LAVA && rock_from(ground, x, y, z, block) != AIR) plan(HARDENS, x, y, z, 0);
        if (kind != Liquid::NONE) plan(kind == Liquid::WATER ? WATER_RUNS : LAVA_RUNS, x, y, z, kind == Liquid::WATER ? WATER_TICKS : lava_ticks);
        if (turned(ground, x, y, z, block) != block) plan(SETS, x, y, z, 0);
        if (block == TNT && touches_fire(ground, x, y, z)) plan(LIGHTS, x, y, z, 1);
        if (block == FIRE) {
            if (!burns_forever(ground.get(x, y - 1, z))) plan(BURNS_OUT, x, y, z, 200 + roll(300));
            if (has_fuel(ground, x, y, z) || !burns_forever(ground.get(x, y - 1, z))) plan(BURNS, x, y, z, 30 + roll(10));
        }
        if (is_leaves(block) && !is_kept(block)) plan(WITHERS, x, y, z, 30 + roll(220));
        if (is_heavy(block)) plan(FALLS, x, y, z, FALLS_AFTER);
        else if (!is_held(ground, x, y, z, block)) plan(COMES_LOOSE, x, y, z, 1);
    }
    // The same for all liquids in and around a cube of blocks where one was still running
    // when it was left. Its neighbours have to be loaded too.
    void resume(Ground &ground, int from_x, int from_y, int from_z, int size) {
        for (int z = from_z - 1; z <= from_z + size; ++z) for (int x = from_x - 1; x <= from_x + size; ++x) for (int y = from_y - 1; y <= from_y + size; ++y) {
            const uint16_t block = ground.get(x, y, z);
            const Liquid kind = liquid_in(block);
            if (block == Ground::UNKNOWN || kind == Liquid::NONE) continue;
            bool restless = !is_source(block) || enters(kind, ground.get(x, y - 1, z), true);
            for (const Cell &side : SIDES) restless = restless || enters(kind, ground.get(x + side.x, y, z + side.z), false);
            if (restless) wake(ground, x, y, z);
        }
    }

    // One tick passes, and everything on its way down gets farther.
    void tick(Ground &ground) {
        ++now;
        for (size_t i = 0; i < falling.size();) {
            if (fall(ground, falling[i])) ++i;
            else falling.erase(falling.begin() + long(i));
        }
    }
    // Does what is due, but no more than so many things. The rest happens a little later.
    int work(Ground &ground, int most) {
        int done = 0;
        for (; done < most && !plans.empty() && plans.front().when <= now; ++done) {
            const Plan p = take();
            if (!carry_out(ground, p)) plan(p.what, p.x, p.y, p.z, 1);
        }
        return done;
    }
    // Brings everything that falls or comes loose to its end at once.
    void settle(Ground &ground) {
        for (int round = 0; round < 4000; ++round) {
            std::vector<Plan> ends;
            for (const Plan &p : plans) if (p.what == FALLS || p.what == COMES_LOOSE) ends.push_back(p);
            if (ends.empty() && falling.empty()) return;
            drop_plans([](const Plan &p) { return p.what == FALLS || p.what == COMES_LOOSE; });
            for (const Plan &p : ends) if (!carry_out(ground, p)) plan(p.what, p.x, p.y, p.z, 1);
            for (size_t i = 0; i < falling.size();) {
                if (fall(ground, falling[i])) ++i;
                else falling.erase(falling.begin() + long(i));
            }
        }
        // Something is not loaded. What is left goes to where it is now.
        for (const Falling &f : falling) if (const int y = int(std::floor(f.y)); !is_loose(ground.get(f.x, y, f.z)) || !ground.set(f.x, y, f.z, f.block)) give(f.block, f.x, y, f.z);
        falling.clear();
    }

    // Blocks about to fall or to come loose, and liquids that are still running. A saved
    // world has to remember them, and what is falling already.
    std::vector<Cell> restless(bool liquids) const {
        std::vector<Cell> cells;
        for (const Plan &p : plans) if (is_about_liquids(p.what) == liquids) cells.push_back({ p.x, p.y, p.z });
        return cells;
    }
    void drop(uint16_t block, int x, double y, int z, double speed) { falling.push_back({ block, x, z, y, speed, y, ++counted }); }

    // What the blocks around it do for a block: whether it stays where it is.
    static bool is_held(Ground &ground, int x, int y, int z, uint16_t block) {
        // Whether the block over there has something firm on the face that looks this way (see bears()).
        const auto carries = [&](int dx, int dy, int dz, int face) { const uint16_t b = ground.get(x + dx, y + dy, z + dz); return b == Ground::UNKNOWN || bears(b, face); };
        if (const int side = clings_to(block); side >= 0) {
            if (carries(SIDES[side].x, 0, SIDES[side].z, 2 + (side ^ 1))) return true;
            return trails(block) && (carries(0, 1, 0, 1) || trails(ground.get(x, y + 1, z))); // Vines also hang down from a block or from each other.
        }
        if (is_door(block)) { // One half needs the other, and the lower one stands on something.
            const bool upper = is_upper_door(block);
            const uint16_t other = ground.get(x, y + (upper ? -1 : 1), z);
            return (other == Ground::UNKNOWN || other == other_door_half(block)) && (upper || carries(0, -1, 0, 0));
        }
        if (is_portal(block)) { // The film needs its frame, or more of itself, on every side.
            const bool along_x = block == PORTAL_X;
            const auto goes_on = [&](int along, int up) { const uint16_t b = ground.get(x + (along_x ? along : 0), y + up, z + (along_x ? 0 : along)); return b == Ground::UNKNOWN || b == OBSIDIAN || b == block; };
            return goes_on(-1, 0) && goes_on(1, 0) && goes_on(0, -1) && goes_on(0, 1);
        }
        if (is_bed(block)) { // One half needs the other.
            const Cell &side = SIDES[bed_way(block)];
            const int way = is_bed_head(block) ? -1 : 1;
            const uint16_t other = ground.get(x + way * side.x, y, z + way * side.z);
            return other == Ground::UNKNOWN || other == other_bed_half(block);
        }
        if (is_sapling(block)) {
            const uint16_t soil = ground.get(x, y - 1, z);
            return soil == Ground::UNKNOWN || takes_root(soil) || (seedling(block) == MANGROVE_SAPLING && soil == CLAY);
        }
        if (block == FIRE && has_fuel(ground, x, y, z)) return true;
        if (shape_of(block) == Shape::CROP) {
            const uint16_t soil = ground.get(x, y - 1, z);
            return soil == Ground::UNKNOWN || (block >= NETHER_WART_0 && block <= NETHER_WART_3 ? soil == SOUL_SAND : soil == FARMLAND || soil == MOIST_FARMLAND);
        }
        if (hangs(block)) return carries(0, 1, 0, 1) || hangs(ground.get(x, y + 1, z));
        if (!needs_ground(block)) return true;
        const uint16_t below = ground.get(x, y - 1, z);
        if (carries(0, -1, 0, 0) || (below == block && stacks(block)) || (is_water(below) && floats(block))) return true;
        if (shape_of(block) != Shape::BRANCH) return false;
        // A branch can also hold on to one beside it that has something below.
        return std::any_of(std::begin(SIDES), std::end(SIDES), [&](const Cell &side) { return shape_of(ground.get(x + side.x, y, z + side.z)) == Shape::BRANCH && carries(side.x, -1, side.z, 0); });
    }
    // A removed log can leave unsupported tips even when the nearest leaves
    // still reach another tree. Reconsider just the six steps it could support.
    void lost_branch(Ground &ground, int x, int y, int z) {
        through_leaves(ground, x, y, z, [&](int i, int j, int k, uint16_t b) {
            if ((is_leaves(b) && !is_kept(b)) || b == Ground::UNKNOWN) plan(WITHERS, i, j, k, 30 + roll(220));
            return false;
        });
    }
    // Primed charges leave the terrain, so they can fall without overwriting
    // the ground or water. Their fuse, unlike loose sand, survives settling.
    struct Charge { int x, z; double y, before, speed; int left; uint32_t number; };
    static constexpr size_t MOST_CHARGES = 128;
    static constexpr int FUSE_TICKS = 80;
    std::vector<Charge> charges;
    void resume_charge(int x, double y, int z, double speed, int ticks) {
        if (charges.size() < MOST_CHARGES) charges.push_back({ x, z, y, y, speed, ticks, ++counted });
    }
    bool prime(Ground &ground, int x, int y, int z, int ticks = FUSE_TICKS) {
        if (charges.size() >= MOST_CHARGES || ground.get(x, y, z) != TNT) return false;
        if (!change(ground, x, y, z, AIR) || ground.get(x, y, z) != AIR) return false;
        resume_charge(x, y, z, 0, ticks);
        return true;
    }
    static bool advance_charge(Ground &ground, Charge &c) {
        c.before = c.y;
        int cell = int(std::floor(c.y));
        if (ground.get(c.x, cell, c.z) == Ground::UNKNOWN) return false;
        double next = c.y - std::min(3.0, c.speed + 0.04);
        c.speed = (c.y - next) * 0.98;
        while (next < cell) {
            const uint16_t below = ground.get(c.x, cell - 1, c.z);
            if (below == Ground::UNKNOWN) { c.speed = 0; return false; }
            if (is_solid(below)) { next = cell; c.speed = 0; break; }
            --cell;
        }
        c.y = next;
        return true;
    }
    std::vector<Falling> falling;
    // What came loose, and where. Whoever looks after the world makes something of it.
    struct Loose { uint16_t block; Cell cell; };
    std::vector<Loose> loose;
    std::vector<Cell> fizzes; // Where lava has met water, for whoever wants to hear it.
    // Places that something was planned for, but that are not loaded any more. Whoever loads
    // them again has to see to it.
    struct Left { Cell cell; bool is_liquid; };
    std::vector<Left> left;
    size_t planned() const { return plans.size(); }

private:
    enum What : uint8_t { HARDENS, WATER_RUNS, LAVA_RUNS, FALLS, COMES_LOOSE, SETS, BURNS_OUT, BURNS, WITHERS, LIGHTS };
    static constexpr bool is_about_liquids(What what) { return what < FALLS; }
    struct Plan {
        uint64_t when, order;
        int x, y, z;
        What what;
        // For a heap with the earliest on top.
        bool operator<(const Plan &other) const { return when != other.when ? when > other.when : order > other.order; }
    };
    static constexpr Cell SIDES[4] = { { -1, 0, 0 }, { 1, 0, 0 }, { 0, 0, -1 }, { 0, 0, 1 } }; // As in clings_to().
    static constexpr Cell AROUND[6] = { { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 } };

    int roll(int sides) { return int((dice = dice * 1103515245u + 12345u) >> 16) % sides; }

    // A 6-step search through faces visits at most 377 cells, including the centre.
    template <class Visit>
    static bool through_leaves(Ground &ground, int x, int y, int z, Visit visit) {
        bool seen[13][13][13]{};
        Cell queue[377];
        seen[6][6][6] = true;
        queue[0] = { x, y, z };
        int first = 0, end = 1;
        for (int step = 1; step <= 6 && first < end; ++step) {
            const int limit = end;
            while (first < limit) {
                const Cell c = queue[first++];
                for (const Cell &side : AROUND) {
                    const int i = c.x + side.x, j = c.y + side.y, k = c.z + side.z;
                    bool &known_cell = seen[i - x + 6][j - y + 6][k - z + 6];
                    if (known_cell) continue;
                    known_cell = true;
                    const uint16_t b = ground.get(i, j, k);
                    if (visit(i, j, k, b)) return true;
                    if (is_leaves(b)) queue[end++] = { i, j, k };
                }
            }
        }
        return false;
    }
    bool wither(Ground &ground, const Plan &p) {
        bool missing = false;
        if (through_leaves(ground, p.x, p.y, p.z, [&](int, int, int, uint16_t b) {
            if (b == Ground::UNKNOWN) missing = true;
            return supports_leaves(b);
        })) return true;
        if (missing) { plan(WITHERS, p.x, p.y, p.z, LOOK_AGAIN); return true; }
        const uint16_t b = ground.get(p.x, p.y, p.z);
        if (!change(ground, p.x, p.y, p.z, AIR)) return false;
        if (ground.get(p.x, p.y, p.z) == AIR) give(b, p.x, p.y, p.z);
        return true;
    }

    // Fuel is deliberately opt-in. A chest and its contents can never part
    // company, and Nether wood cannot catch fire.
    static bool touches_fire(Ground &ground, int x, int y, int z) {
        for (const Cell &side : AROUND) {
            const uint16_t b = ground.get(x + side.x, y + side.y, z + side.z);
            if (b == FIRE || b == SOUL_FIRE || is_lava(b)) return true;
        }
        return false;
    }
    static int flammability(uint16_t b) {
        if (b == TNT) return 100;
        if (is_leaves(b) || is_sapling(b) || trails(b) || b == GRASS || b == TALL_GRASS || b == FERN ||
                b == LARGE_FERN || b == DEAD_BUSH || b == HAY || b == BAMBOO || b == BAMBOO_TOP) return 60;
        if (is_wool(b) || is_carpet(b) || b == BOOKSHELF || b == BEE_NEST) return 35;
        if ((b >= OAK_PLANKS && b <= MANGROVE_PLANKS) || (b >= OAK_STAIRS_WEST && b < CRIMSON_STAIRS_WEST)) return 21;
        if (b == MANGROVE_ROOTS || (supports_leaves(b) && first_form(b) != CRIMSON_STEM && first_form(b) != WARPED_STEM &&
                b != CRIMSON_BARK && b != WARPED_BARK)) return 12;
        return 0;
    }
    static bool has_fuel(Ground &ground, int x, int y, int z) {
        for (const Cell &side : AROUND) if (flammability(ground.get(x + side.x, y + side.y, z + side.z))) return true;
        return false;
    }
    bool burn(Ground &ground, const Plan &p) {
        const uint16_t below = ground.get(p.x, p.y - 1, p.z);
        const bool eternal = burns_forever(below);
        if (below == Ground::UNKNOWN) { plan(BURNS, p.x, p.y, p.z, LOOK_AGAIN); return true; }
        if (!eternal && ground.rains_at(p.x, p.y, p.z)) return change(ground, p.x, p.y, p.z, AIR);
        // One successful spread per turn. A fire can climb through an air
        // gap next to a branch, but never burn through a wall.
        const int start = roll(6);
        bool nearby = false;
        for (int n = 0; n < 6; ++n) {
            const Cell &side = AROUND[(start + n) % 6];
            const int x = p.x + side.x, y = p.y + side.y, z = p.z + side.z;
            const uint16_t b = ground.get(x, y, z);
            const int fuel = flammability(b);
            nearby |= fuel != 0 || b == Ground::UNKNOWN;
            if (b == AIR && side.y >= 0 && has_fuel(ground, x, y, z)) {
                nearby = true;
                if (roll(100) >= (side.y > 0 ? 40 : 12)) continue;
            } else if (!fuel || roll(100) >= fuel) continue;
            // Rain reaches a fuel block on its upper surface.
            if (ground.rains_at(x, y + int(fuel != 0), z)) continue;
            if (b == TNT) { plan(LIGHTS, x, y, z, 1); break; }
            if (!change(ground, x, y, z, FIRE)) return false;
            break;
        }
        if (nearby || !eternal) plan(BURNS, p.x, p.y, p.z, 30 + roll(10));
        return true;
    }

    // Each block plans a thing only once at a time.
    static uint64_t key(What what, int x, int y, int z) { return uint64_t(uint32_t(x) & 0xFFFFF) << 40 | uint64_t(uint32_t(z) & 0xFFFFF) << 20 | uint64_t(uint32_t(y) & 0xFFFF) << 4 | what; }
    void plan(What what, int x, int y, int z, int after) {
        if (plans.size() >= MOST_PLANS || !known.insert(key(what, x, y, z)).second) return;
        plans.push_back({ now + uint64_t(after), ++order, x, y, z, what });
        std::push_heap(plans.begin(), plans.end());
    }
    Plan take() {
        std::pop_heap(plans.begin(), plans.end());
        const Plan p = plans.back();
        plans.pop_back();
        known.erase(key(p.what, p.x, p.y, p.z));
        return p;
    }
    template <class Which>
    void drop_plans(Which which) {
        for (const Plan &p : plans) if (which(p)) known.erase(key(p.what, p.x, p.y, p.z));
        plans.erase(std::remove_if(plans.begin(), plans.end(), which), plans.end());
        std::make_heap(plans.begin(), plans.end());
    }

    bool change(Ground &ground, int x, int y, int z, uint16_t block) {
        if (!ground.set(x, y, z, block)) return false;
        if (ground.get(x, y, z) == block) notice(ground, x, y, z);
        return true;
    }
    // False if it has to be tried again.
    bool carry_out(Ground &ground, const Plan &p) {
        const uint16_t block = ground.get(p.x, p.y, p.z);
        if (block == Ground::UNKNOWN) {
            left.push_back({ { p.x, p.y, p.z }, is_about_liquids(p.what) });
            return true;
        }
        switch (p.what) {
            case HARDENS: {
                const uint16_t rock = is_lava(block) ? rock_from(ground, p.x, p.y, p.z, block) : uint16_t(AIR);
                if (rock == AIR) return true;
                if (!change(ground, p.x, p.y, p.z, rock)) return false;
                fizzes.push_back({ p.x, p.y, p.z });
                return true;
            }
            case WATER_RUNS: return liquid_in(block) != Liquid::WATER || run(ground, p, block, Liquid::WATER);
            case LAVA_RUNS: return liquid_in(block) != Liquid::LAVA || run(ground, p, block, Liquid::LAVA);
            case FALLS:
                if (!is_heavy(block) || !is_loose(ground.get(p.x, p.y - 1, p.z))) return true;
                if (falling.size() >= MOST_FALLING || !change(ground, p.x, p.y, p.z, AIR)) return false;
                drop(block, p.x, p.y, p.z, 0);
                return true;
            case COMES_LOOSE:
                if (is_held(ground, p.x, p.y, p.z, block)) return true;
                if (!change(ground, p.x, p.y, p.z, shape_of(block) == Shape::WATER_PLANT ? still_water(ground, p.x, p.y, p.z) : uint16_t(AIR))) return false;
                give(block, p.x, p.y, p.z);
                return true;
            case SETS: { const uint16_t now_is = turned(ground, p.x, p.y, p.z, block); return now_is == block || change(ground, p.x, p.y, p.z, now_is); }
            case LIGHTS:
                if (block != TNT || !touches_fire(ground, p.x, p.y, p.z)) return true;
                if (!prime(ground, p.x, p.y, p.z)) plan(LIGHTS, p.x, p.y, p.z, LOOK_AGAIN);
                return true;
            case WITHERS: return !is_leaves(block) || is_kept(block) || wither(ground, p);
            case BURNS: return block != FIRE || burn(ground, p);
            case BURNS_OUT: return block != FIRE || burns_forever(ground.get(p.x, p.y - 1, p.z)) || change(ground, p.x, p.y, p.z, AIR);
        }
        return true;
    }
    // What a block turns into where it is: powder in water becomes hard, and under something solid no
    // soil stays tilled and no path trodden.
    static uint16_t turned(Ground &ground, int x, int y, int z, uint16_t block) {
        if (is_powder(block)) return is_wet(ground, x, y, z) ? set_powder(block) : block;
        if (shape_of(block) != Shape::TILLED) return block;
        const uint16_t above = ground.get(x, y + 1, z);
        return above != Ground::UNKNOWN && is_solid(above) ? uint16_t(SOIL) : block;
    }
    // Water below does not count, only beside it and above.
    static bool is_wet(Ground &ground, int x, int y, int z) {
        const auto is_water_at = [&](int i, int j, int k) { const uint16_t b = ground.get(i, j, k); return b != Ground::UNKNOWN && is_water(b); };
        return is_water_at(x, y + 1, z) || std::any_of(std::begin(SIDES), std::end(SIDES), [&](const Cell &side) { return is_water_at(x + side.x, y, z + side.z); });
    }
    // Films leave nothing, but one hears them shatter.
    void give(uint16_t block, int x, int y, int z) { if (item_of(block) != AIR || shape_of(block) == Shape::CROP || block == SWEET_BERRIES || block == GLOW_BERRIES || is_portal(block)) loose.push_back({ block, { x, y, z } }); }

    // ---- Falling ----------------------------------------------------------

    // False once it has come to rest.
    bool fall(Ground &ground, Falling &f) {
        f.before = f.y;
        const double y = f.y - (f.speed += 0.04);
        f.speed *= 0.98;
        int cell = int(std::floor(f.y));
        while (y < cell) {
            const uint16_t below = ground.get(f.x, cell - 1, f.z);
            if (below == Ground::UNKNOWN || is_solid(below) || below == POWDER_SNOW) {
                f.y = cell;
                if (below == Ground::UNKNOWN) { f.speed = 0; return true; }
                const uint16_t here = ground.get(f.x, cell, f.z);
                // What lands on something lower than its cell breaks.
                if (is_loose(here) && (is_cube(below) || !is_solid(below) || box_of(below).to[1] >= 1)) return !change(ground, f.x, cell, f.z, is_powder(f.block) && is_water(here) ? set_powder(f.block) : f.block);
                give(f.block, f.x, cell, f.z); // There is no room, so it breaks.
                return false;
            }
            --cell;
        }
        f.y = y;
        return y > -200; // Out of the world for good.
    }

    // ---- Liquids ----------------------------------------------------------

    int loss(Liquid kind) const { return kind == Liquid::WATER ? 1 : lava_loss; }
    static uint16_t still_water(Ground &ground, int x, int y, int z) { return is_water(ground.get(x, y + 1, z)) ? WATER : WATER_TOP; }
    // Whether a liquid can be where this block is now, and does not have to go around it.
    static bool holds(uint16_t block) {
        const Shape s = shape_of(block);
        return block != Ground::UNKNOWN && !is_solid(block) && s != Shape::WATER_PLANT && s != Shape::PORTAL && s != Shape::POOL && s != Shape::FENCE_GATE && block != SUGAR_CANE;
    }
    // Whether it takes the place of this block. Water does not push water away.
    static bool enters(Liquid kind, uint16_t block, bool from_above) {
        if (!holds(block)) return false;
        const Liquid other = liquid_in(block);
        if (other == Liquid::NONE) return true;
        return kind == Liquid::LAVA ? other == Liquid::WATER && from_above : other == Liquid::LAVA && amount_in(block) >= 4;
    }
    // What lava turns into next to water, or air if it stays what it is.
    static uint16_t rock_from(Ground &ground, int x, int y, int z, uint16_t lava) {
        const bool on_soul_soil = ground.get(x, y - 1, z) == SOUL_SOIL;
        for (int way = 0; way < 5; ++way) {
            const uint16_t beside = way < 4 ? ground.get(x + SIDES[way].x, y, z + SIDES[way].z) : ground.get(x, y + 1, z);
            if (beside == Ground::UNKNOWN) continue;
            if (is_water(beside)) return is_source(lava) ? OBSIDIAN : COBBLE;
            if (on_soul_soil && beside == BLUE_ICE) return BASALT;
        }
        return AIR;
    }
    // What the blocks around a place make of the liquid in it.
    uint16_t level_at(Ground &ground, int x, int y, int z, Liquid kind) const {
        int most = 0, sources = 0;
        for (const Cell &side : SIDES) {
            const uint16_t beside = ground.get(x + side.x, y, z + side.z);
            if (beside == Ground::UNKNOWN || liquid_in(beside) != kind) continue;
            sources += is_source(beside);
            most = std::max(most, amount_in(beside));
        }
        if (kind == Liquid::WATER && sources >= 2) {
            const uint16_t below = ground.get(x, y - 1, z);
            if (below != Ground::UNKNOWN && (is_solid(below) || (is_water(below) && is_source(below)))) return still_water(ground, x, y, z);
        }
        const uint16_t above = ground.get(x, y + 1, z);
        if (above != Ground::UNKNOWN && liquid_in(above) == kind) return flowing(kind, 8);
        return most > loss(kind) ? flowing(kind, most - loss(kind)) : uint16_t(AIR);
    }

    bool run(Ground &ground, const Plan &p, uint16_t block, Liquid kind) {
        if (kind == Liquid::LAVA && rock_from(ground, p.x, p.y, p.z, block) != AIR) return true; // It is about to harden.
        if (!is_source(block)) {
            const uint16_t level = level_at(ground, p.x, p.y, p.z, kind);
            if (level != block) {
                // Lava takes its time to rise.
                const bool rises = kind == Liquid::LAVA && level != AIR && !is_falling(level) && !is_falling(block) && amount_in(level) > amount_in(block);
                if (rises && (dice = dice * 1103515245u + 12345u, (dice >> 16 & 3) != 0)) plan(p.what, p.x, p.y, p.z, 4 * lava_ticks);
                if (!change(ground, p.x, p.y, p.z, level)) return false;
                if (level == AIR) return true;
                block = level;
            }
        }
        const uint16_t below = ground.get(p.x, p.y - 1, p.z);
        if (enters(kind, below, true)) {
            if (!pour(ground, p.x, p.y - 1, p.z, kind, below)) return false;
            int sources = 0;
            for (const Cell &side : SIDES) {
                const uint16_t beside = ground.get(p.x + side.x, p.y, p.z + side.z);
                sources += beside != Ground::UNKNOWN && liquid_in(beside) == kind && is_source(beside);
            }
            if (sources < 3) return true;
        } else if (!is_source(block) && below != Ground::UNKNOWN && (liquid_in(below) == kind || holds(below))) return true;
        return spread(ground, p, block, kind);
    }
    // Runs to the sides, and only to where the nearest way down is, if there is one close by.
    bool spread(Ground &ground, const Plan &p, uint16_t block, Liquid kind) {
        if ((is_falling(block) ? 7 : amount_in(block) - loss(kind)) <= 0) return true;
        const int view = kind == Liquid::WATER ? 4 : lava_view;
        Nearby near_by(ground, p.x, p.y, p.z, kind);
        int best = Nearby::NOWHERE, distance[4];
        for (int way = 0; way < 4; ++way) {
            distance[way] = near_by.way_down(SIDES[way].x, SIDES[way].z, view);
            best = std::min(best, distance[way]);
        }
        for (int way = 0; way < 4; ++way) if (distance[way] == best && distance[way] != Nearby::CLOSED) {
            const int x = p.x + SIDES[way].x, z = p.z + SIDES[way].z;
            const uint16_t beside = ground.get(x, p.y, z);
            if (enters(kind, beside, false) && !pour(ground, x, p.y, z, kind, beside)) return false;
        }
        if (near_by.is_unsure) plan(p.what, p.x, p.y, p.z, LOOK_AGAIN); // The land goes on where nothing is loaded.
        return true;
    }
    bool pour(Ground &ground, int x, int y, int z, Liquid kind, uint16_t there) {
        if (kind == Liquid::LAVA && is_water(there)) {
            if (!change(ground, x, y, z, STONE)) return false;
            fizzes.push_back({ x, y, z });
            return true;
        }
        const uint16_t level = level_at(ground, x, y, z, kind);
        if (level == AIR) return true;
        if (!change(ground, x, y, z, level)) return false;
        if (kind == Liquid::WATER) give(there, x, y, z); // Lava burns what is in its way.
        return true;
    }

    // The blocks around a liquid that looks for a way down.
    class Nearby {
    public:
        static constexpr int NOWHERE = 1000, CLOSED = 2000;
        Nearby(Ground &g, int at_x, int at_y, int at_z, Liquid what) : ground(g), x(at_x), y(at_y), z(at_z), kind(what) {}
        // How many steps it is to the nearest edge from the block beside, up to a limit.
        int way_down(int i, int k, int limit) {
            if (look(i, k) == SHUT) return CLOSED;
            if (look(i, k) == EDGE) return 0;
            bool visited[SIDE * SIDE]{};
            visited[at(0, 0)] = visited[at(i, k)] = true;
            Cell queue[SIDE * SIDE];
            int head = 0, tail = 0;
            queue[tail++] = { i, 0, k };
            while (head < tail) {
                const Cell c = queue[head++]; // Its height counts the steps.
                if (c.y == limit) break;
                for (const Cell &side : SIDES) {
                    const int a = c.x + side.x, b = c.z + side.z;
                    if (visited[at(a, b)]) continue;
                    visited[at(a, b)] = true;
                    if (look(a, b) == EDGE) return c.y + 1;
                    if (look(a, b) == FLAT) queue[tail++] = { a, c.y + 1, b };
                }
            }
            return NOWHERE;
        }
        bool is_unsure = false;

    private:
        enum Look : uint8_t { UNSEEN, SHUT, FLAT, EDGE };
        static constexpr int REACH = 6, SIDE = 2 * REACH + 1;
        static int at(int i, int k) { return (k + REACH) * SIDE + i + REACH; }
        Look look(int i, int k) {
            Look &seen = looks[at(i, k)];
            if (seen != UNSEEN) return seen;
            const uint16_t b = ground.get(x + i, y, z + k);
            if (b == Ground::UNKNOWN) is_unsure = true;
            if (!holds(b) || (liquid_in(b) == kind && is_source(b))) return seen = SHUT;
            const uint16_t below = ground.get(x + i, y - 1, z + k);
            return seen = below != Ground::UNKNOWN && (liquid_in(below) == kind || holds(below)) ? EDGE : FLAT;
        }
        Ground &ground;
        const int x, y, z;
        const Liquid kind;
        Look looks[SIDE * SIDE]{};
    };

    const int lava_loss, lava_view, lava_ticks;
    uint64_t now = 0, order = 0;
    uint32_t counted = 0, dice = 1;
    std::vector<Plan> plans; // A heap.
    std::unordered_set<uint64_t> known;
};
} // namespace cairn
