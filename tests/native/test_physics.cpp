#include "../../native/sandbox_world/core/liquids.h"
#include "../../native/sandbox_world/core/physics.h"
#include <cassert>
#include <iostream>
#include <map>
#include <string>

using namespace cairn;

// A small world of stone below and air above. What lies around it is not loaded.
struct Room : Physics::Ground {
    static constexpr int SIDE = 64, HEIGHT = 48;
    std::vector<uint16_t> blocks = std::vector<uint16_t>(SIDE * SIDE * HEIGHT, AIR);
    Physics physics;
    bool busy = false, gone = false;
    int changes = 0;

    explicit Room(bool nether = false) : physics(nether) { fill(0, 0, 0, SIDE, 10, SIDE, STONE); }
    static bool inside(int x, int y, int z) { return x >= 0 && z >= 0 && y >= 0 && x < SIDE && z < SIDE && y < HEIGHT; }
    uint16_t &at(int x, int y, int z) { assert(inside(x, y, z)); return blocks[size_t(y + HEIGHT * (x + SIDE * z))]; }
    uint16_t get(int x, int y, int z) override { return gone ? UNKNOWN : inside(x, y, z) ? at(x, y, z) : y < 0 ? uint16_t(AIR) : UNKNOWN; }
    bool set(int x, int y, int z, uint16_t block) override {
        assert(inside(x, y, z));
        if (busy) return false;
        if (y == 0) return true; // The lowest layer never changes.
        at(x, y, z) = block;
        ++changes;
        return true;
    }
    void fill(int x, int y, int z, int sx, int sy, int sz, uint16_t block) {
        for (int k = z; k < z + sz; ++k) for (int i = x; i < x + sx; ++i) for (int j = y; j < y + sy; ++j) at(i, j, k) = block;
    }
    void put(int x, int y, int z, uint16_t block) { at(x, y, z) = block; physics.notice(*this, x, y, z); }
    void pass(int ticks) {
        for (int t = 0; t < ticks; ++t) { physics.tick(*this); physics.work(*this, 100000); }
    }
    int count(uint16_t block) const { return int(std::count(blocks.begin(), blocks.end(), block)); }
    int wet(Liquid kind) const { return int(std::count_if(blocks.begin(), blocks.end(), [&](uint16_t b) { return liquid_in(b) == kind; })); }
};

// On level ground water makes a diamond seven blocks around its source, one lower with
// every block, and is gone some time after the source.
static void check_spreading() {
    Room room;
    room.put(32, 10, 32, WATER_TOP);
    room.pass(4);
    assert(room.wet(Liquid::WATER) == 1);
    room.pass(1);
    assert(room.wet(Liquid::WATER) == 5 && room.at(33, 10, 32) == WATER_7);
    room.pass(200);
    for (int k = -9; k <= 9; ++k) for (int i = -9; i <= 9; ++i) {
        const int far_off = std::abs(i) + std::abs(k), amount = std::max(0, 8 - far_off);
        assert(amount_in(room.at(32 + i, 10, 32 + k)) == amount);
    }
    const int before = room.changes;
    room.pass(200);
    assert(room.changes == before && room.physics.planned() == 0); // Nothing goes on once it has come to rest.
    room.put(32, 10, 32, AIR);
    room.pass(200);
    assert(room.wet(Liquid::WATER) == 0 && room.physics.planned() == 0);

    // Lava goes three blocks, or seven in the Nether, and is slower.
    for (const bool nether : { false, true }) {
        Room hot(nether);
        hot.put(32, 10, 32, LAVA_TOP);
        hot.pass(nether ? 9 : 29);
        assert(hot.wet(Liquid::LAVA) == 1);
        hot.pass(5000);
        const int reach = nether ? 7 : 3, each = nether ? 1 : 2;
        for (int k = -9; k <= 9; ++k) for (int i = -9; i <= 9; ++i) {
            const int far_off = std::abs(i) + std::abs(k);
            assert(amount_in(hot.at(32 + i, 10, 32 + k)) == (far_off > reach ? 0 : 8 - each * far_off));
        }
        hot.put(32, 10, 32, AIR);
        hot.pass(5000);
        assert(hot.wet(Liquid::LAVA) == 0);
    }
}

// Water takes the shortest way to an edge if there is one within five blocks, and
// spreads again where it lands.
static void check_ways_down() {
    Room room;
    room.at(36, 9, 32) = AIR;
    room.put(32, 10, 32, WATER_TOP);
    room.pass(300);
    for (int i = 1; i <= 4; ++i) assert(amount_in(room.at(32 + i, 10, 32)) == 8 - i);
    assert(room.at(31, 10, 32) == AIR && room.at(32, 10, 33) == AIR && room.at(33, 10, 33) == AIR);
    assert(room.at(36, 9, 32) == WATER_FALL && room.at(37, 10, 32) == AIR);

    // Six blocks away it is out of sight.
    Room wide;
    wide.at(38, 9, 32) = AIR;
    wide.put(32, 10, 32, WATER_TOP);
    wide.pass(5);
    assert(wide.at(31, 10, 32) == WATER_7 && wide.at(33, 10, 32) == WATER_7);

    // From a tower it falls in one column and spreads below.
    Room tower;
    tower.fill(32, 10, 32, 1, 20, 1, STONE);
    tower.put(32, 30, 32, WATER_TOP);
    tower.pass(400);
    for (int y = 10; y < 30; ++y) assert(tower.at(33, y, 32) == WATER_FALL && tower.at(31, y, 32) == WATER_FALL);
    assert(tower.at(33, 30, 32) == WATER_7 && tower.at(34, 30, 32) == AIR && tower.at(34, 20, 32) == AIR);
    assert(tower.at(40, 10, 32) == WATER_1 && tower.at(41, 10, 32) == AIR);
}

// Between two sources there is a new one, which makes a well that never runs dry. Lava does not do that.
static void check_wells() {
    for (const bool lava : { false, true }) {
        Room room;
        room.fill(30, 9, 30, 3, 1, 1, AIR);
        room.at(30, 9, 30) = room.at(32, 9, 30) = lava ? LAVA_TOP : WATER_TOP;
        room.put(31, 9, 30, AIR);
        room.pass(400);
        assert(room.at(31, 9, 30) == (lava ? LAVA_6 : WATER_TOP));
        if (lava) continue;
        room.put(30, 9, 30, AIR); // Taken out of one end, it does not come back,
        room.pass(400);
        assert(room.at(30, 9, 30) == WATER_7);
        room.put(31, 9, 30, AIR); // and between one source and the rest neither.
        room.pass(400);
        assert(room.at(31, 9, 30) == WATER_7 && room.at(30, 9, 30) == WATER_6);
    }
    // A hole in the middle of a pool closes again.
    Room pool;
    pool.fill(28, 9, 28, 8, 1, 8, WATER_TOP);
    pool.put(31, 9, 31, AIR);
    pool.pass(100);
    assert(pool.at(31, 9, 31) == WATER_TOP && pool.count(WATER_TOP) == 64);
}

static void check_rock() {
    // Water beside a source of lava, and beside lava that runs.
    Room room;
    room.at(30, 10, 30) = LAVA_TOP;
    room.put(31, 10, 30, WATER_TOP);
    room.pass(1);
    assert(room.at(30, 10, 30) == OBSIDIAN);
    assert(room.physics.fizzes.size() == 1 && room.physics.fizzes[0].x == 30);
    Room meeting;
    meeting.fill(30, 10, 31, 12, 1, 1, STONE); // A channel with a source at either end.
    meeting.fill(30, 10, 29, 12, 1, 1, STONE);
    meeting.put(30, 10, 30, LAVA_TOP);
    meeting.pass(300);
    assert(meeting.at(33, 10, 30) == LAVA_2);
    meeting.put(38, 10, 30, WATER_TOP);
    meeting.pass(300);
    assert(meeting.at(33, 10, 30) == COBBLE && meeting.at(32, 10, 30) == LAVA_4 && meeting.at(34, 10, 30) == WATER_4);
    // Lava that falls onto water makes stone.
    Room below;
    below.fill(28, 9, 28, 5, 1, 5, WATER_TOP);
    below.put(30, 14, 30, LAVA_TOP);
    below.pass(1000);
    assert(below.count(STONE) > 64 * 64 * 10 - 25 && below.at(30, 9, 30) == STONE);
    // Basalt grows between soul soil and blue ice.
    Room basalt;
    basalt.at(30, 9, 30) = SOUL_SOIL;
    basalt.at(31, 10, 30) = BLUE_ICE;
    basalt.put(30, 10, 30, LAVA_TOP);
    basalt.pass(1);
    assert(basalt.at(30, 10, 30) == BASALT);
}

// Water washes away what does not stand firm, lava burns it, and nothing solid gives way.
static void check_washing() {
    for (const bool lava : { false, true }) {
        Room room;
        const std::vector<uint16_t> soft{ GRASS, POPPY, TORCH, MOSS_COVER, FIRE, LILY_PAD }, firm{ SUGAR_CANE, CACTUS, STONE, MANGROVE_ROOTS, BAMBOO };
        room.fill(29, 10, 29, 16, 2, 3, STONE);
        for (size_t i = 0; i < soft.size(); ++i) {
            room.fill(30, 10, 30, 1, 1, 1, AIR);
            room.at(31, 10, 30) = soft[i];
            room.physics.loose.clear();
            room.put(30, 10, 30, lava ? LAVA_TOP : WATER_TOP);
            room.pass(40);
            assert(liquid_in(room.at(31, 10, 30)) == (lava ? Liquid::LAVA : Liquid::WATER));
            assert(room.physics.loose.size() == size_t(!lava && soft[i] != FIRE));
        }
        for (const uint16_t block : firm) {
            room.at(31, 10, 30) = block;
            room.put(30, 10, 30, lava ? LAVA_TOP : WATER_TOP);
            room.pass(40);
            assert(room.at(31, 10, 30) == block);
        }
    }
}

static void check_falling() {
    // A block lands on the first solid one, whatever loose thing lies there.
    Room room;
    room.at(30, 10, 30) = GRASS;
    room.put(30, 30, 30, SAND);
    room.pass(1);
    assert(room.physics.falling.empty());
    room.pass(1);
    assert(room.at(30, 30, 30) == AIR && room.physics.falling.size() == 1);
    int ticks = 0;
    for (; !room.physics.falling.empty(); ++ticks) room.pass(1);
    assert(room.at(30, 10, 30) == SAND && room.count(SAND) == 1 && ticks > 30 && ticks < 36); // Java Edition needs 33.

    // A whole pillar comes down in order. It sinks through water, and a torch breaks what lands on it.
    Room pillar;
    pillar.fill(30, 5, 30, 1, 5, 1, WATER);
    pillar.at(30, 9, 30) = WATER_TOP;
    pillar.at(30, 10, 30) = STONE;
    for (int y = 11; y < 21; ++y) pillar.at(30, y, 30) = y % 2 ? SAND : GRAVEL;
    pillar.put(30, 10, 30, AIR);
    pillar.pass(200);
    for (int y = 5; y < 15; ++y) assert(pillar.at(30, y, 30) == (y % 2 ? SAND : GRAVEL));
    assert(pillar.count(SAND) == 5 && pillar.count(GRAVEL) == 5);
    pillar.at(40, 10, 40) = TORCH;
    pillar.put(40, 12, 40, SAND);
    pillar.pass(60);
    assert(pillar.at(40, 10, 40) == TORCH && pillar.physics.loose.size() == 1 && pillar.physics.loose[0].block == SAND && pillar.physics.loose[0].cell.y == 10);

    // More than may fall at once: the rest waits for its turn, and none is lost.
    Room many;
    many.fill(10, 12, 10, 20, 3, 20, SAND);
    many.fill(10, 11, 10, 20, 1, 20, STONE);
    for (int z = 10; z < 30; ++z) for (int x = 10; x < 30; ++x) many.put(x, 11, z, AIR);
    size_t most = 0;
    for (int t = 0; t < 400; ++t) {
        many.pass(1);
        most = std::max(most, many.physics.falling.size());
        assert(many.count(SAND) + int(many.physics.falling.size()) == 1200);
    }
    assert(most == Physics::MOST_FALLING && many.count(SAND) == 1200 && many.at(10, 10, 10) == SAND && many.at(29, 12, 29) == SAND && many.at(15, 13, 15) == AIR);

    // Leaving in the middle of it finishes everything at once.
    Room leaving;
    leaving.fill(30, 20, 30, 1, 8, 1, SAND);
    leaving.physics.notice(leaving, 30, 20, 30);
    leaving.pass(5);
    assert(!leaving.physics.falling.empty() && !leaving.physics.restless(false).empty() && leaving.physics.restless(true).empty());
    leaving.physics.settle(leaving);
    assert(leaving.physics.falling.empty() && leaving.physics.restless(false).empty());
    for (int y = 10; y < 18; ++y) assert(leaving.at(30, y, 30) == SAND);
}

// Powder falls like sand and sets where water touches it, beside it or above, but not below.
static void check_powder() {
    Room room;
    room.at(30, 9, 30) = room.at(40, 9, 40) = room.at(50, 9, 50) = STONE;
    room.put(30, 12, 30, RED_POWDER);
    room.pass(40);
    assert(room.at(30, 10, 30) == RED_POWDER);
    room.at(31, 9, 30) = STONE;
    room.put(31, 10, 30, WATER_TOP);
    room.pass(3);
    assert(room.at(30, 10, 30) == RED_CONCRETE);
    // Into the water.
    room.fill(39, 10, 39, 3, 3, 3, GLASS);
    room.fill(40, 10, 40, 1, 3, 1, WATER);
    room.put(40, 20, 40, LIME_POWDER);
    room.pass(80);
    assert(room.at(40, 10, 40) == LIME_CONCRETE && room.count(LIME_POWDER) == 0);
    // Beside running water, and on top of still water with something in between.
    room.put(50, 10, 50, BLUE_POWDER);
    room.at(50, 11, 50) = BLUE_POWDER;
    room.put(51, 11, 50, WATER_3);
    room.pass(2);
    assert(room.at(50, 11, 50) == BLUE_CONCRETE && room.at(50, 10, 50) == BLUE_POWDER);
}

// Half a bed does not stay, whichever half it is, and only one of them is worth the bed.
static void check_beds() {
    for (int way = 0; way < 4; ++way) for (const bool head : { false, true }) {
        Room room;
        const int x = way == 0 ? -1 : way == 1 ? 1 : 0, z = way == 2 ? -1 : way == 3 ? 1 : 0;
        room.at(30, 10, 30) = uint16_t(PINK_BED_FOOT_WEST + way);
        room.at(30 + x, 10, 30 + z) = uint16_t(PINK_BED_HEAD_WEST + way);
        room.physics.notice(room, 30, 10, 30);
        room.pass(10);
        assert(room.at(30, 10, 30) != AIR && room.at(30 + x, 10, 30 + z) != AIR && room.physics.loose.empty());
        room.put(head ? 30 + x : 30, 10, head ? 30 + z : 30, AIR);
        room.pass(10);
        assert(room.at(30, 10, 30) == AIR && room.at(30 + x, 10, 30 + z) == AIR && room.physics.loose.size() == 1 && is_bed_head(room.physics.loose[0].block) != head);
    }
}

// What lost its hold comes loose, one after the other, and the player gets what it is worth.
static void check_holds() {
    Room room;
    room.at(30, 9, 30) = SAND;
    room.fill(30, 10, 30, 1, 3, 1, SUGAR_CANE);
    room.at(31, 12, 40) = STONE;
    room.fill(30, 8 + 2, 40, 1, 3, 1, VINE_EAST);
    room.at(35, 10, 35) = TORCH;
    room.at(35, 10, 45) = STONE;
    room.at(36, 10, 45) = TORCH_WEST;
    room.at(40, 20, 40) = STONE;
    room.fill(40, 17, 40, 1, 3, 1, WEEPING_VINES);
    room.physics.notice(room, 30, 11, 30);
    room.physics.notice(room, 40, 19, 40);
    room.physics.notice(room, 30, 11, 40);
    room.pass(20);
    assert(room.count(SUGAR_CANE) == 3 && room.count(WEEPING_VINES) == 3 && room.count(VINE_EAST) == 3);
    room.put(30, 10, 30, AIR);
    room.put(40, 20, 40, AIR);
    room.put(35, 9, 35, AIR);
    room.put(35, 10, 45, AIR);
    room.pass(20);
    assert(room.count(SUGAR_CANE) == 0 && room.count(WEEPING_VINES) == 0 && room.count(TORCH) + room.count(TORCH_WEST) == 0);
    std::map<uint16_t, int> bag;
    for (const Physics::Loose &l : room.physics.loose) ++bag[item_of(l.block)];
    assert(bag[SUGAR_CANE] == 2 && bag[WEEPING_VINES] == 3 && bag[TORCH] == 2 && bag.size() == 3);
    // A water plant leaves its water behind.
    Room pond;
    pond.fill(28, 5, 28, 5, 5, 5, WATER);
    pond.fill(30, 5, 30, 1, 3, 1, KELP);
    pond.put(30, 4, 30, AIR);
    pond.pass(30);
    assert(pond.count(KELP) == 0 && pond.at(30, 6, 30) == WATER);
}

// Where the world is not loaded nothing is lost, and what ran goes on once it is back.
static void check_edges() {
    Room room;
    room.put(0, 10, 32, WATER_TOP); // At the edge of what is loaded.
    room.pass(500);
    assert(room.wet(Liquid::WATER) > 40 && room.physics.planned() > 0);
    room.busy = true; // Somebody else holds the ground.
    room.put(40, 20, 40, SAND);
    room.pass(50);
    assert(room.at(40, 20, 40) == SAND && room.physics.falling.empty());
    room.busy = false;
    room.pass(50);
    assert(room.at(40, 10, 40) == SAND);

    // Water and sand that leave the world at its bottom do not keep anything busy.
    Room void_below;
    void_below.fill(30, 0, 30, 5, 10, 5, AIR);
    void_below.put(32, 20, 32, SAND);
    void_below.put(33, 9, 33, WATER_TOP);
    void_below.pass(400);
    assert(void_below.at(33, 1, 33) == WATER_FALL && void_below.at(33, 0, 33) == AIR && void_below.physics.planned() == 0 && void_below.physics.falling.empty());

    // Water stopped in the middle, as in a saved world, goes on after it was loaded.
    Room running;
    running.put(32, 10, 32, WATER_TOP);
    running.pass(12);
    Room loaded;
    loaded.blocks = running.blocks;
    for (int z = 0; z < 64; z += 16) for (int x = 0; x < 64; x += 16) for (int y = 0; y < 48; y += 16) loaded.physics.resume(loaded, x, y, z, 16);
    // The same if the land went away for a while. Where something was about to happen is told.
    Room away;
    away.put(32, 10, 32, WATER_TOP);
    away.pass(12);
    away.at(50, 20, 50) = SAND;
    away.physics.wake(away, 50, 20, 50);
    away.gone = true;
    away.pass(100);
    assert(away.physics.planned() == 0 && away.blocks[size_t(10 + Room::HEIGHT * (32 + Room::SIDE * 32))] == WATER_TOP);
    away.gone = false;
    int liquids = 0, others = 0;
    const std::vector<Physics::Left> left = std::move(away.physics.left);
    for (const Physics::Left &l : left) ++(l.is_liquid ? liquids : others);
    assert(liquids > 0 && others == 1);
    for (const Physics::Left &l : left) if (l.is_liquid) away.physics.resume(away, l.cell.x >> 4 << 4, l.cell.y >> 4 << 4, l.cell.z >> 4 << 4, 16);
    away.at(50, 20, 50) = AIR;
    running.pass(300);
    loaded.pass(300);
    away.pass(300);
    assert(loaded.blocks == running.blocks && loaded.physics.planned() == 0 && away.blocks == running.blocks);
    // Water at rest does not notice what happens a few steps away, such as a nearer way down.
    Room resting;
    resting.at(35, 9, 32) = AIR;
    resting.put(32, 10, 32, WATER_TOP);
    resting.pass(200);
    assert(resting.at(34, 10, 32) == WATER_6 && resting.at(31, 10, 32) == AIR);
    resting.put(30, 9, 32, AIR);
    resting.pass(200);
    assert(resting.at(31, 10, 32) == AIR);
    // And a finished lake has nothing to do.
    Room lake;
    lake.fill(20, 5, 20, 20, 5, 20, WATER);
    lake.fill(20, 9, 20, 20, 1, 20, WATER_TOP);
    lake.physics.resume(lake, 16, 0, 16, 32);
    assert(lake.physics.planned() == 0);
}

// The surface slopes towards where the liquid runs.
static void check_surface() {
    Room room;
    room.put(32, 10, 32, WATER_TOP);
    room.pass(200);
    const auto get = [&](int x, int y, int z) { return room.get(x, y, z); };
    float x, z;
    current(get, 33, 10, 32, x, z);
    assert(x > 0.99f && z == 0);
    current(get, 32, 10, 32, x, z);
    assert(x == 0 && z == 0);
    current(get, 31, 10, 31, x, z);
    assert(x < -0.7f && z < -0.7f);
    assert(height_at_corner(get, 32, 10, 32, Liquid::WATER) > height_at_corner(get, 34, 10, 32, Liquid::WATER));
    assert(height_at_corner(get, 34, 10, 32, Liquid::WATER) > height_at_corner(get, 38, 10, 32, Liquid::WATER));
    Room lake;
    lake.fill(20, 9, 20, 20, 1, 20, WATER_TOP);
    const auto still = [&](int i, int j, int k) { return lake.get(i, j, k); };
    assert(std::abs(height_at_corner(still, 25, 9, 25, Liquid::WATER) - SURFACE) < 1e-6f && std::abs(height_at_corner(still, 20, 9, 20, Liquid::WATER) - SURFACE) < 1e-6f);
}

int main() {
    check_spreading();
    check_ways_down();
    check_wells();
    check_rock();
    check_washing();
    check_falling();
    check_holds();
    check_powder();
    check_beds();
    check_edges();
    check_surface();
    std::cout << "Blocks fall, run, harden and come loose as they should" << std::endl;
}
