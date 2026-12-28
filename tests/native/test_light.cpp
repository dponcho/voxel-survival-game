#include "../../native/sandbox_world/core/light.h"
#include <cassert>
#include <iostream>
#include <random>

using namespace cairn;
constexpr int SIDE = Light::SIDE;

struct Box {
    std::vector<uint16_t> blocks = std::vector<uint16_t>(Light::CELLS, AIR);
    std::vector<int> open_from = std::vector<int>(SIDE * SIDE, 0);
    Light light;
    uint16_t &at(int x, int y, int z) { return blocks[size_t(Light::at(x, y, z))]; }
    void work_out() {
        for (int z = 0; z < SIDE; ++z) for (int x = 0; x < SIDE; ++x) {
            int y = SIDE;
            while (y > 0 && shelters(at(x, y - 1, z)) == 0) --y;
            open_from[size_t(z * SIDE + x)] = y == 0 ? -100 : y + shelters(at(x, y - 1, z)) - 2;
        }
        light.work_out(blocks.data(), open_from.data());
    }
};

// Slowly, by going over all cells until nothing gets any brighter.
static std::vector<uint8_t> by_rule(Box &box, bool sun) {
    std::vector<uint8_t> light(Light::CELLS, 0);
    const auto inside = [](int v) { return v > 0 && v < SIDE - 1; };
    for (int z = 1; z < SIDE - 1; ++z) for (int x = 1; x < SIDE - 1; ++x) for (int y = 1; y < SIDE - 1; ++y)
        light[size_t(Light::at(x, y, z))] = uint8_t(sun ? (y >= box.open_from[size_t(z * SIDE + x)] ? BRIGHTEST : 0) : shines(box.at(x, y, z)));
    for (bool again = true; again;) {
        again = false;
        for (int z = 1; z < SIDE - 1; ++z) for (int x = 1; x < SIDE - 1; ++x) for (int y = 1; y < SIDE - 1; ++y) {
            int best = 0;
            const std::array<int, 3> ways[6] = { { 0, 1, 0 }, { 0, -1, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
            for (int way = 0; way < 6; ++way) {
                const auto [i, j, k] = ways[way];
                if (!inside(x + i) || !inside(y + j) || !inside(z + k)) continue;
                if ((closed_faces(box.at(x, y, z), true) >> way & 1) || (closed_faces(box.at(x + i, y + j, z + k), true) >> (way ^ 1) & 1)) continue;
                best = std::max<int>(best, light[size_t(Light::at(x + i, y + j, z + k))]);
            }
            uint8_t &here = light[size_t(Light::at(x, y, z))];
            const int next = best - std::max(1, dims(box.at(x, y, z)));
            if (next > here) { here = uint8_t(next); again = true; }
        }
    }
    return light;
}
static void compare(Box &box) {
    box.work_out();
    for (const bool sun : { true, false }) {
        const std::vector<uint8_t> expected = by_rule(box, sun);
        for (int z = 1; z < SIDE - 1; ++z) for (int x = 1; x < SIDE - 1; ++x) for (int y = 1; y < SIDE - 1; ++y)
            assert((sun ? box.light.sunlight(x, y, z) : box.light.lamplight(x, y, z)) == expected[size_t(Light::at(x, y, z))]);
    }
    // Whoever asks for a single cell gets the same.
    static LightFinder finder;
    for (int n = 0; n < 400; ++n) {
        const int x = 16 + n * 7 % 31, y = 16 + n * 11 % 31, z = 16 + n * 13 % 31;
        const auto found = finder.find([&](int i, int j, int k) { return box.at(i, j, k); }, [&](int i, int j, int k) { return j >= box.open_from[size_t(k * SIDE + i)]; }, x, y, z);
        assert(found[0] == box.light.sunlight(x, y, z) && found[1] == box.light.lamplight(x, y, z));
    }
}

static void check_rules() {
    Box box; // A torch in a dark room.
    std::fill(box.blocks.begin(), box.blocks.end(), uint16_t(STONE));
    for (int z = 10; z < 50; ++z) for (int x = 10; x < 50; ++x) for (int y = 10; y < 20; ++y) box.at(x, y, z) = AIR;
    box.at(30, 10, 30) = TORCH;
    box.work_out();
    for (int step = 0; step < 14; ++step) assert(box.light.lamplight(30 + step, 10, 30) == 14 - step);
    assert(box.light.lamplight(33, 14, 32) == 14 - 9 && box.light.lamplight(30, 9, 30) == 0 && box.light.sunlight(30, 15, 30) == 0);
    // A shaft lets the sun in. It goes down without getting weaker, and then to the sides.
    for (int y = 20; y < SIDE; ++y) box.at(40, y, 40) = AIR;
    box.work_out();
    for (int y = 10; y < SIDE - 1; ++y) assert(box.light.sunlight(40, y, 40) == 15);
    assert(box.light.sunlight(35, 10, 40) == 10 && box.light.sunlight(35, 12, 38) == 8 && box.light.sunlight(20, 10, 40) == 0);
    // Water and leaves take one for each block, also straight down.
    box.at(40, 30, 40) = WATER_TOP;
    box.at(40, 29, 40) = OAK_LEAVES;
    box.work_out();
    assert(box.light.sunlight(40, 31, 40) == 15 && box.light.sunlight(40, 30, 40) == 14 && box.light.sunlight(40, 29, 40) == 13 && box.light.sunlight(40, 25, 40) == 9);
    // Half blocks keep light away through the side that they close, and only there.
    box.at(40, 30, 40) = AIR;
    box.at(40, 29, 40) = OAK_SLAB;
    box.work_out();
    assert(box.light.sunlight(40, 29, 40) == 15 && box.light.sunlight(40, 28, 40) == 0);
    box.at(40, 29, 40) = OAK_SLAB_HUNG;
    box.work_out();
    assert(box.light.sunlight(40, 30, 40) == 15 && box.light.sunlight(40, 29, 40) == 0);
    for (int y = 28; y < 31; ++y) box.at(41, y, 40) = AIR; // Beside it light gets down to the lower half.
    box.work_out();
    assert(box.light.sunlight(41, 30, 40) == 14 && box.light.sunlight(41, 28, 40) == 12 && box.light.sunlight(40, 28, 40) == 11 && box.light.sunlight(40, 29, 40) == 12);
    for (int y = 28; y < 31; ++y) box.at(41, y, 40) = STONE;
    box.at(40, 29, 40) = STONE_STAIRS_NORTH;
    box.work_out();
    assert(box.light.sunlight(40, 29, 40) == 15 && box.light.sunlight(40, 28, 40) == 0);
    for (const uint16_t clear : { OAK_FENCE, COBBLE_WALL, GLASS_PANE, OAK_DOOR_LEFT_WEST, OAK_TRAPDOOR_WEST, LADDER_WEST, OAK_GATE_WEST }) assert(shelters(clear) == 0 && closed_faces(clear, true) == 0);
    assert(shelters(STONE) == 2 && shelters(OAK_SLAB_BOTH) == 2 && shelters(OAK_STAIRS_HUNG_WEST) == 2 && shelters(OAK_STAIRS_WEST) == 1 && shelters(OAK_LEAVES) == 2 && shelters(OAK_WOOD_X) == 2);
    assert(changes_light(OAK_SLAB, OAK_SLAB_HUNG) && changes_light(OAK_STAIRS_WEST, OAK_STAIRS_EAST) && !changes_light(OAK_DOOR_LEFT_WEST, OAK_DOOR_LEFT_OPEN_WEST));
    // Everything that is not a full cube lets light pass, and all that glows has its place here.
    for (int b = 0; b < BLOCK_COUNT; ++b) assert(shines(uint16_t(b)) <= BRIGHTEST && (is_cube(uint16_t(b)) || dims(uint16_t(b)) <= 1));
    assert(shines(LAVA_3) == 15 && dims(WATER_FALL) == 1 && dims(TORCH_EAST) == 0 && dims(KELP) == 1 && !changes_light(GRASS, AIR) && changes_light(AIR, WATER_3));
}

int main() {
    check_rules();
    std::mt19937 random(6);
    for (int round = 0; round < 6; ++round) {
        Box box;
        // Caves of random boxes in rock, under a hilly surface, with lights and half clear blocks in them.
        for (int z = 0; z < SIDE; ++z) for (int x = 0; x < SIDE; ++x) for (int y = 0; y < 30 + (x * round / 7 + z / 5) % 13; ++y) box.at(x, y, z) = STONE;
        for (int n = 0; n < 150; ++n) {
            const int x = int(random() % 60), y = int(random() % 44), z = int(random() % 60), wide = 2 + int(random() % 12), high = 2 + int(random() % 6);
            const uint16_t fill = n % 11 == 0 ? uint16_t(WATER) : n % 13 == 0 ? uint16_t(BIRCH_LEAVES) : uint16_t(AIR);
            for (int k = z; k < std::min(z + wide, SIDE); ++k) for (int i = x; i < std::min(x + wide, SIDE); ++i) for (int j = y; j < std::min(y + high, SIDE); ++j) box.at(i, j, k) = fill;
        }
        const uint16_t lights[] = { TORCH, LAVA_TOP, GLOWSTONE, MAGMA, LICHEN, SOUL_FIRE, WATER_2, STONE, CACTUS };
        for (int n = 0; n < 400; ++n) box.at(int(random() % 64), int(random() % 64), int(random() % 64)) = lights[random() % 9];
        const uint16_t halves[] = { OAK_SLAB, OAK_SLAB_HUNG, OAK_SLAB_BOTH, uint16_t(BRICK_STAIRS_WEST + random() % 8), uint16_t(BRICK_STAIRS_WEST + random() % 8), uint16_t(BRICK_STAIRS_WEST + random() % 8), SCULK_SENSOR };
        for (int n = 0; n < 9000; ++n) box.at(int(random() % 64), int(random() % 64), int(random() % 64)) = halves[random() % 7];
        compare(box);
    }
    std::cout << "Light spreads as it should" << std::endl;
}
