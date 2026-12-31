#include "../../native/sandbox_world/core/growing.h"
#include "../../native/sandbox_world/core/trading.h"
#include "../../native/sandbox_world/core/skyline.h"
#include "../../native/sandbox_world/core/trees.h"
#include "../../native/sandbox_world/core/weather.h"
#include <cassert>
#include <iostream>
#include <map>
#include <tuple>

using namespace cairn;
struct Grove : Physics::Ground {
    std::map<std::tuple<int, int, int>, uint16_t> blocks;
    Physics physics{ false };
    bool wet = false, busy = false, edge = false;
    bool rains_at(int, int, int) override { return wet; }
    uint16_t get(int x, int y, int z) override {
        if (edge && x >= 5) return UNKNOWN;
        auto found = blocks.find({ x, y, z });
        return found == blocks.end() ? (y <= 0 ? uint16_t(SOIL) : uint16_t(AIR)) : found->second;
    }
    bool set(int x, int y, int z, uint16_t b) override {
        if (busy) return false;
        blocks[{ x, y, z }] = b;
        return true;
    }
    void pass(int ticks) {
        for (int n = 0; n < ticks; ++n) { physics.tick(*this); assert(physics.work(*this, 8) <= 8); }
    }
    bool grow_tree(int x, int y, int z) override {
        Tree tree;
        if (!tree.plan(*this, x, y, z, 41)) return false;
        for (const auto &p : tree.parts) set(p.x, p.y, p.z, p.block);
        return true;
    }
};

static void leaves() {
    Grove g;
    for (int i = -6; i <= 6; ++i) g.set(i, 4, 0, OAK_LEAVES);
    g.set(-7, 4, 0, BIRCH_WOOD_X);
    g.set(0, 4, 0, AIR);
    g.set(2, 5, 0, becomes(OAK_LEAVES));
    g.physics.lost_branch(g, 0, 4, 0);
    g.edge = true;
    g.pass(400);
    assert(g.get(4, 4, 0) == OAK_LEAVES); // Unknown is never a missing log.
    g.edge = false;
    for (const auto &l : g.physics.left) g.physics.wake(g, l.cell.x, l.cell.y, l.cell.z);
    g.pass(1000);
    for (int i = 1; i <= 6; ++i) assert(g.get(i, 4, 0) == AIR && g.get(-i, 4, 0) == OAK_LEAVES);
    assert(g.get(2, 5, 0) == KEPT_OAK_LEAVES && g.physics.loose.size() == 6);
    g.set(-7, 4, 0, AIR);
    g.physics.lost_branch(g, -7, 4, 0);
    g.busy = true;
    g.pass(250);
    assert(g.get(-1, 4, 0) == OAK_LEAVES);
    g.busy = false;
    g.pass(500);
    assert(g.physics.loose.size() == 12 && g.physics.planned() == 0);
}

static void fuses() {
    Grove g;
    auto &p = g.physics;
    g.set(5, 5, 0, TNT);
    g.set(6, 4, 0, NETHER_ROCK);
    g.set(6, 5, 0, FIRE);
    g.busy = true;
    p.notice(g, 5, 5, 0);
    g.pass(2);
    assert(p.charges.empty() && g.get(5, 5, 0) == TNT);
    g.busy = false;
    g.pass(Physics::LOOK_AGAIN);
    assert(g.get(5, 5, 0) == AIR && p.charges.size() == 1);
    assert(!p.prime(g, 5, 5, 0));
    auto &c = p.charges.front();
    g.edge = true;
    assert(!Physics::advance_charge(g, c) && c.y == 5 && c.left == 80);
    g.edge = false;
    for (int i = 0; i < 30; ++i) assert(Physics::advance_charge(g, c));
    assert(c.y == 1 && c.speed == 0);
    for (size_t i = 1; i < Physics::MOST_CHARGES; ++i) p.resume_charge(int(i), 1, 0, 0, 10);
    g.set(0, 1, 0, TNT);
    assert(!p.prime(g, 0, 1, 0) && g.get(0, 1, 0) == TNT);
}

static void fire() {
    Grove g;
    g.set(0, 0, 0, NETHER_ROCK);
    g.set(0, 1, 0, FIRE);
    g.set(1, 1, 0, OAK_PLANKS);
    g.set(2, 1, 0, OAK_LEAVES);
    g.set(-1, 1, 0, CRIMSON_PLANKS);
    g.set(0, 1, -1, CHEST_WEST);
    g.set(0, 1, 1, STONE);
    g.physics.notice(g, 0, 1, 0);
    g.pass(3000);
    assert(g.get(1, 1, 0) == AIR && g.get(2, 1, 0) == AIR);
    assert(g.get(0, 1, 0) == FIRE && g.get(0, 1, 1) == STONE && g.get(-1, 1, 0) == CRIMSON_PLANKS && g.get(0, 1, -1) == CHEST_WEST);
    g.wet = true;
    g.set(5, 1, 0, FIRE);
    g.set(6, 1, 0, HAY);
    g.physics.notice(g, 5, 1, 0);
    g.pass(45);
    assert(g.get(5, 1, 0) == AIR && g.get(6, 1, 0) == HAY && g.get(0, 1, 0) == FIRE);
    Dice dice{ 1 };
    assert(Growing::grown(g, 8, 0, 0, FARMLAND, [](int, int, int) { return 13; }, dice) == MOIST_FARMLAND);
    assert(precipitation(DESERT) == DRY && precipitation(SNOWY_TAIGA) == SNOWFALL && precipitation(PLAINS) == RAIN);
}

static void trees() {
    for (uint16_t b : { OAK_SAPLING, BIRCH_SAPLING, SPRUCE_SAPLING, JUNGLE_SAPLING, ACACIA_SAPLING, DARK_OAK_SAPLING, MANGROVE_SAPLING, AZALEA }) {
        Grove g;
        g.set(-16, 1, -1, b);
        if (b == DARK_OAK_SAPLING) {
            assert(!g.grow_tree(-16, 1, -1));
            for (int x : { -17, -16 }) for (int z : { -2, -1 }) g.set(x, 1, z, b);
        }
        assert(g.grow_tree(-16, 1, -1));
        assert(g.get(-16, 1, -1) != b);
        assert(std::any_of(g.blocks.begin(), g.blocks.end(), [](const auto &v) { return is_log(v.second); }));
        assert(std::any_of(g.blocks.begin(), g.blocks.end(), [](const auto &v) { return is_leaves(v.second); }));
    }
    // Starting from any corner, even across a data chunk seam, use all four
    // saplings for a single trunk. A building in the way still vetoes it.
    for (uint16_t b : { DARK_OAK_SAPLING, JUNGLE_SAPLING, SPRUCE_SAPLING }) for (int corner = 0; corner < 4; ++corner) {
        Grove square;
        for (int x : { -1, 0 }) for (int z : { 15, 16 }) square.set(x, 1, z, b);
        const int i = -1 + (corner & 1), k = 15 + (corner >> 1);
        square.set(0, 3, 16, GLASS);
        const auto untouched = square.blocks;
        assert(!square.grow_tree(i, 1, k) && square.blocks == untouched);
        square.set(0, 3, 16, AIR);
        assert(square.grow_tree(i, 1, k));
        for (int x : { -1, 0 }) for (int z : { 15, 16 }) assert(is_log(square.get(x, 1, z)));
    }
    Grove g;
    g.set(0, 1, 0, BIRCH_SAPLING);
    g.set(0, 4, 0, STONE);
    auto before = g.blocks;
    assert(!g.grow_tree(0, 1, 0) && before == g.blocks);
    g.set(0, 4, 0, AIR);
    Growing plants;
    Dice dice{ 15 };
    plants.add(0, 1, 0, BIRCH_SAPLING, dice);
    for (int n = 0; n < 200000; ++n) plants.tick(g, [](int, int, int) { return 8; }, dice);
    assert(g.get(0, 1, 0) == BIRCH_SAPLING);
    for (int n = 0; n < 200000; ++n) plants.tick(g, [](int, int, int) { return 9; }, dice);
    assert(g.get(0, 1, 0) == BIRCH_WOOD && plants.all.empty());
}

static void transparent_roofs() {
    Skyline line;
    Roofs roofs;
    look_for_sky(-16, 2, [](int n, uint16_t *cells) {
        std::fill_n(cells, CUBE_CELLS, AIR);
        if (n == 0) {
            cells[3] = STONE;
            cells[5] = GLASS;
        } else {
            cells[2] = GLASS;
            cells[CUBE + 4] = OAK_TRAPDOOR_WEST;
            cells[2 * CUBE + 4] = OAK_TRAPDOOR_OPEN_WEST;
        }
    }, line, &roofs);
    Skylines loaded;
    loaded.put(-1, 0, line, &roofs);
    assert(*loaded.column(-16, 0) == -12 && loaded.rain_height(-16, 0) == 3);
    assert(loaded.rain_height(-15, 0) == 5 && loaded.rain_height(-14, 0) == -16);
    loaded.update_roof(-16, -11, 0, Roofs::NONE);
    assert(loaded.rain_height(-16, 0) == 3); // Another glass roof is higher.
    loaded.update_roof(-16, 2, 0, Roofs::NONE);
    assert(loaded.rain_height(-16, 0) == -12);
    loaded.put(-1 + Skylines::ACROSS, 0, line);
    assert(loaded.rain_height(-15, 0) == NO_SKY);
    assert(loaded.rain_height(-15 + CUBE * Skylines::ACROSS, 0) == -16);
}

int main() {
    transparent_roofs();
    leaves();
    fire();
    fuses();
    trees();
    for (int who = 0; who < Stock::KINDS; ++who) for (int i = 0; i < Stock::OFFERS; ++i) {
        const Offer &o = Stock::trade(who).offers[i];
        assert(is_item(o.takes) && is_item(o.gives) && o.takes != o.gives && o.amount > 0 && o.amount <= stack_size(o.gives));
        Stock stock;
        for (int n = 0; n < o.limit; ++n) assert(stock.take(who, i));
        assert(!stock.take(who, i) && !stock.take(who, 4));
        for (int n = 0; n < Stock::REFILL; ++n) stock.work();
        assert(stock.take(who, i));
    }
    std::cout << "Canopies, saplings, spreading fire, rainfall and stock passed\n";
}
