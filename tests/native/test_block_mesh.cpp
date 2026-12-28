#include "../../native/sandbox_world/core/block_mesh.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <vector>

using namespace cairn;

struct Face { Material material; FaceCorner corners[4]; };
struct Region {
    std::vector<uint16_t> blocks = std::vector<uint16_t>(REGION_CELLS, AIR);
    std::vector<uint8_t> light = std::vector<uint8_t>(REGION_CELLS, 15 << 4); // The sun is everywhere.
    Surroundings place;
    uint16_t &at(int x, int y, int z) { return blocks[size_t(detail::step_to(x, y, z))]; } // From 0 to 33, border included.
    std::vector<Face> faces() const {
        std::vector<Face> result;
        mesh_region(blocks.data(), light.data(), place, 7, [&](Material m, const FaceCorner (&c)[4]) { result.push_back({ m, { c[0], c[1], c[2], c[3] } }); });
        assert(int(result.size()) <= count_faces(blocks.data()));
        return result;
    }
};
// The way a face looks, times its area. The engine shows faces whose corners run clockwise.
static void normal_of(const Face &f, double (&n)[3]) {
    const auto side = [&](int to, double (&d)[3]) { d[0] = f.corners[to].x - f.corners[0].x; d[1] = f.corners[to].y - f.corners[0].y; d[2] = f.corners[to].z - f.corners[0].z; };
    double a[3], b[3];
    side(1, a);
    side(3, b);
    n[0] = b[1] * a[2] - b[2] * a[1];
    n[1] = b[2] * a[0] - b[0] * a[2];
    n[2] = b[0] * a[1] - b[1] * a[0];
}
static int picture_of(const Face &f) {
    const int number = int(f.corners[0].v / 64);
    if (f.material == CLEAR || f.material == MOLTEN || f.material == GATEWAY) { // A film that repeats after eight blocks.
        for (const FaceCorner &c : f.corners) assert(int(c.v / 64) == number && c.v - number * 64 >= 0 && c.v - number * 64 <= REGION && c.u >= 0 && c.u <= REGION);
        assert(number == STILL || number == RUNNING);
        return number;
    }
    for (const FaceCorner &c : f.corners) assert(int(c.v / 64) == number && c.v - number * 64 >= 0 && c.v - number * 64 <= REGION && c.u >= 0 && c.u <= 4);
    assert(number < tiles().count);
    return number;
}

static void cubes() {
    std::mt19937 random(4411);
    Region r;
    for (auto &b : r.blocks) b = random() % 3 ? uint16_t(std::vector<int>{ STONE, TURF, SAND, AIR }[random() % 4]) : uint16_t(AIR);
    int expected = 0;
    for (int z = 1; z <= REGION; ++z) for (int x = 1; x <= REGION; ++x) for (int y = 1; y <= REGION; ++y) if (r.at(x, y, z) != AIR)
        for (const auto &f : detail::FACES) expected += r.at(x + f.out[0], y + f.out[1], z + f.out[2]) == AIR;
    const auto faces = r.faces();
    assert(int(faces.size()) == expected);
    for (const Face &f : faces) {
        double n[3];
        normal_of(f, n);
        // Exactly one block big, and looking out of its own block into free space.
        assert(std::abs(std::abs(n[0]) + std::abs(n[1]) + std::abs(n[2]) - 1) < 1e-6);
        double middle[3] = {};
        for (const FaceCorner &c : f.corners) { middle[0] += c.x / 4; middle[1] += c.y / 4; middle[2] += c.z / 4; }
        const auto beside = [&](double way) { return r.at(int(std::floor(middle[0] + way * n[0])) + 1, int(std::floor(middle[1] + way * n[1])) + 1, int(std::floor(middle[2] + way * n[2])) + 1); };
        assert(beside(-0.5) != AIR && beside(0.5) == AIR && f.material == SOLID);
        picture_of(f);
    }
}

static void shades() {
    Region r;
    r.at(5, 5, 5) = STONE;
    for (const Face &f : r.faces()) for (const FaceCorner &c : f.corners) assert(c.shade == f.corners[0].shade);
    // A wall along one edge darkens the two corners it touches.
    r.at(6, 6, 5) = STONE;
    for (const Face &f : r.faces()) {
        double n[3];
        normal_of(f, n);
        if (n[1] < 0.5 || f.corners[0].y > 5.5) continue;
        for (const FaceCorner &c : f.corners) assert(c.shade == (c.x > 4.5 ? detail::CORNER_SHADE[1] : 255));
    }
}

// Corners take the average of the light around them. What is solid does not count, and a
// face never gets light through a block.
static void light() {
    Region r;
    std::fill(r.light.begin(), r.light.end(), uint8_t(0));
    r.at(5, 5, 5) = STONE;
    const auto shine = [&](int x, int y, int z) -> uint8_t & { return r.light[size_t(detail::step_to(x, y, z))]; };
    for (int z = 4; z < 7; ++z) for (int x = 4; x < 7; ++x) shine(x, 6, z) = uint8_t(4 << 4 | (x == 6 ? 12 : 8));
    const auto top = [&] {
        for (const Face &f : r.faces()) { double n[3]; normal_of(f, n); if (n[1] > 0.5 && f.corners[0].y == 5) return f; }
        assert(false);
        return Face();
    };
    for (const FaceCorner &c : top().corners) assert(c.sun == 16 && c.lamp == (c.x > 4.5 ? 40 : 32));
    r.at(6, 6, 5) = STONE; // Now that side is in the shade of a block, and only the corner cells count.
    for (const FaceCorner &c : top().corners) assert(c.sun == 16 && c.lamp == (c.x > 4.5 ? 3 * 8 + 12 : 32) && c.shade == (c.x > 4.5 ? detail::CORNER_SHADE[1] : 255));
    // U holds both next to the place in the picture, exactly.
    for (const Face &f : r.faces()) for (const FaceCorner &c : f.corners) {
        const float both = std::floor(pack_light(c) / 64);
        assert(pack_light(c) - both * 64 == c.u && int(both) % 64 == c.sun && int(both) / 64 == c.lamp);
    }
    // Plants are lit by the light in their own cell, and lamps look the same everywhere.
    Region other;
    std::fill(other.light.begin(), other.light.end(), uint8_t(3 << 4 | 5));
    other.at(8, 8, 8) = POPPY;
    other.at(12, 8, 8) = GLOWSTONE;
    other.at(14, 8, 8) = MAGMA;
    for (const Face &f : other.faces()) for (const FaceCorner &c : f.corners) assert(c.x > 10 ? c.shade == 255 && c.lamp == 60 : c.sun == 12 && c.lamp == 20);
    // Elsewhere a ceiling is darker than the floor, but not in the Nether.
    for (const bool even : { false, true }) {
        Region place;
        place.place.even = even;
        place.at(8, 8, 8) = STONE;
        int up = 0, down = 0, side = 0;
        for (const Face &f : place.faces()) { double n[3]; normal_of(f, n); (n[1] > 0.5 ? up : n[1] < -0.5 ? down : side) = f.corners[0].shade; }
        assert(even ? up == down && up > side : up > side && side > down);
    }
}

static void water() {
    Region r;
    for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x) { r.at(x, 3, z) = SAND; r.at(x, 4, z) = r.at(x, 5, z) = WATER; r.at(x, 6, z) = WATER_TOP; }
    double surface = 0;
    int seabed = 0;
    for (const Face &f : r.faces()) {
        double n[3];
        normal_of(f, n);
        if (f.material == CLEAR) { surface += n[1]; assert(f.corners[0].y == 5 + SURFACE && picture_of(f) == STILL); }
        else if (n[1] > 0) ++seabed;
    }
    assert(surface == REGION * REGION && seabed == REGION * REGION); // One surface, and the ground shows through it.
    assert(r.faces().size() == size_t(2 * REGION * REGION + REGION * REGION / 16)); // Drawn in squares of 4 x 4,
    r.light[size_t(detail::step_to(5, 7, 5))] = 1; // but not where the light is uneven.
    assert(r.faces().size() == size_t(2 * REGION * REGION + REGION * REGION / 16 + 4 * 15));
    r.light[size_t(detail::step_to(5, 7, 5))] = 15 << 4;
    // A post in the water breaks up the square around it. Water against stone has no side.
    r.at(10, 6, 10) = STONE;
    surface = 0;
    int sides = 0;
    for (const Face &f : r.faces()) if (f.material == CLEAR) { double n[3]; normal_of(f, n); surface += n[1]; sides += std::abs(n[1]) < 0.5; }
    assert(surface == REGION * REGION - 1 && sides == 0);
    r.at(10, 6, 10) = AIR; // A hole has four sides of water.
    sides = 0;
    for (const Face &f : r.faces()) if (f.material == CLEAR) { double n[3]; normal_of(f, n); sides += std::abs(n[1]) < 0.5; }
    assert(sides == 4);
    // Roots do not keep water out: it has no sides around them, and its surface goes on.
    r.at(10, 6, 10) = r.at(10, 5, 10) = r.at(10, 7, 10) = MANGROVE_ROOTS;
    surface = 0;
    sides = 0;
    for (const Face &f : r.faces()) if (f.material == CLEAR) { double n[3]; normal_of(f, n); surface += n[1]; sides += std::abs(n[1]) < 0.5; }
    assert(surface == REGION * REGION && sides == 0);
}

// Running water slopes from cell to cell without a gap, and its film follows it.
static void running_water() {
    std::mt19937 random(8);
    for (int round = 0; round < 20; ++round) {
        Region r;
        const bool lava = round % 4 == 3;
        for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x) {
            r.at(x, 3, z) = STONE;
            const uint32_t roll = random();
            r.at(x, 4, z) = roll % 7 == 0 ? uint16_t(AIR) : roll % 7 == 1 ? uint16_t(STONE) : roll % 7 == 2 ? uint16_t(lava ? LAVA_TOP : WATER_TOP) : flowing(lava ? Liquid::LAVA : Liquid::WATER, 1 + int(roll >> 8) % 8);
            if (roll >> 16 & 1 && liquid_in(r.at(x, 4, z)) != Liquid::NONE) r.at(x, 5, z) = lava ? LAVA_FALL : WATER_FALL;
        }
        std::map<std::pair<int, int>, std::set<float>> heights; // At every corner between cells, of the lower layer.
        int tops = 0, sides = 0, open = 0, edges = 0;
        for (const Face &f : r.faces()) {
            if (f.material != (lava ? MOLTEN : CLEAR)) continue;
            double n[3];
            normal_of(f, n);
            picture_of(f);
            const bool side = std::abs(n[1]) < 1e-6;
            assert(side ? picture_of(f) == RUNNING : n[1] > 0);
            const bool upper = std::any_of(std::begin(f.corners), std::end(f.corners), [](const FaceCorner &c) { return c.y > 4.0f; });
            if (upper) continue;
            ++(side ? sides : tops);
            for (const FaceCorner &c : f.corners) if (c.y > 3) heights[{ int(c.x), int(c.z) }].insert(c.y);
        }
        for (const auto &[at, found] : heights) assert(found.size() == 1);
        const auto wet = [&](int x, int y, int z) { return liquid_in(r.at(x, y, z)) != Liquid::NONE; };
        for (int z = 1; z <= REGION; ++z) for (int x = 1; x <= REGION; ++x) if (wet(x, 4, z)) {
            open += !wet(x, 5, z);
            for (const auto &[i, k] : { std::pair(1, 0), std::pair(-1, 0), std::pair(0, 1), std::pair(0, -1) }) edges += r.at(x + i, 4, z + k) == AIR;
        }
        assert(tops == open && sides == edges);
    }
    // A film on the way down a slope: V grows with the current.
    Region slope;
    for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x) { slope.at(x, 3, z) = STONE; if (x > 0 && x < 9) slope.at(x, 4, z) = x == 1 ? uint16_t(WATER_TOP) : flowing(Liquid::WATER, 9 - x); }
    for (const Face &f : slope.faces()) {
        double n[3];
        normal_of(f, n);
        if (f.material != CLEAR || n[1] < 0.5) continue;
        for (int i = 1; i < 4; ++i) assert((f.corners[i].x > f.corners[0].x) == (f.corners[i].v > f.corners[0].v));
        assert(picture_of(f) == RUNNING);
    }
}

static void other_shapes() {
    const auto alone = [](uint16_t block) { Region r; r.at(8, 8, 8) = block; return r.faces(); };
    assert(alone(GRASS).size() == 2 && alone(SUNFLOWER).size() == 4 && alone(VINE_NORTH).size() == 1 && alone(LILY_PAD).size() == 1);
    assert(alone(CACTUS).size() == 6 && alone(SNOW_COVER).size() == 5 && alone(WATER_TOP).size() == 6);
    assert(alone(GLOW_BERRIES).size() == 2 && alone(STALACTITE).size() == 2 && alone(BIG_DRIPLEAF).size() == 3 && alone(SCULK_VEIN).size() == 1);
    for (const uint16_t plant : { GRASS, POPPY, LARGE_FERN, VINE_EAST, LILY_PAD, SCULK_VEIN, WEEPING_VINES, BIG_DRIPLEAF, AZALEA }) for (const Face &f : alone(plant)) assert(f.material == CUTOUT);
    // A torch is a closed stick inside its cell. On a wall it begins there and leans away.
    for (const uint16_t torch : { TORCH, TORCH_WEST, TORCH_EAST, TORCH_NORTH, TORCH_SOUTH }) {
        const auto faces = alone(torch);
        assert(faces.size() == 6);
        double sum[3] = {}, low[2] = {}, high[2] = {};
        for (const Face &f : faces) {
            double n[3];
            normal_of(f, n);
            for (int axis = 0; axis < 3; ++axis) sum[axis] += n[axis];
            for (const FaceCorner &c : f.corners) { auto &end = c.y > 7.5f ? high : low; end[0] += (c.x - 7) / 12; end[1] += (c.z - 7) / 12; assert(c.y >= 7 && c.y <= 8 && c.shade == 255); }
        }
        const int side = clings_to(torch), axis = side < 2 ? 0 : 1;
        assert(std::abs(sum[0]) + std::abs(sum[1]) + std::abs(sum[2]) < 1e-5);
        if (side < 0) assert(std::abs(low[0] - 0.5) < 1e-5 && std::abs(high[0] - 0.5) < 1e-5);
        else assert(std::abs(low[axis] - (side & 1)) < 1e-5 && std::abs(high[axis] - (side & 1 ? 0.75 : 0.25)) < 1e-5 && std::abs(high[1 - axis] - 0.5) < 1e-5);
    }
    // Snow hides the top of the block it lies on, and plants hide nothing.
    Region r;
    r.at(8, 7, 8) = TURF;
    r.at(8, 8, 8) = SNOW_COVER;
    assert(r.faces().size() == 5 + 5);
    r.at(8, 8, 8) = POPPY;
    assert(r.faces().size() == 6 + 2);
    // Only what grows takes the colour of the biome.
    r.place.colours[0][0][0] = 1;
    std::fill_n(&r.place.colours[0][0][0], sizeof r.place.colours, uint8_t(9));
    for (const Face &f : r.faces()) assert(picture_of(f) == tiles().top[POPPY] ? f.corners[0].r == 255 : f.corners[0].r == 9);
}

// Posts and branches are closed, and every face of them looks outwards.
static void posts() {
    // The faces around a line up through a cell: how many there are, and the area that faces each way.
    const auto check = [](const Region &r, size_t count, double top) {
        double up = 0, sides[3] = {};
        const auto faces = r.faces();
        size_t solid = 0;
        for (const Face &f : faces) {
            picture_of(f);
            if (f.material != SOLID) continue;
            ++solid;
            double n[3];
            normal_of(f, n);
            up += std::max(0.0, n[1]);
            for (int axis = 0; axis < 3; ++axis) sides[axis] += n[axis];
        }
        assert(solid == count && std::abs(up - top) < 1e-5 && std::abs(sides[0]) < 1e-5 && std::abs(sides[2]) < 1e-5);
    };
    Region r;
    for (int y = 4; y < 12; ++y) r.at(8, y, 8) = BAMBOO;
    constexpr double stalk = 0.1875 * 0.1875, branch = 0.625 * 0.625;
    check(r, 5, stalk); // All eight are one post with a top.
    r.at(8, 12, 8) = BAMBOO_TOP;
    check(r, 5, stalk);
    assert(r.faces().size() == 5 + 2);
    Region tall; // The post goes on in the region above and the one below.
    for (int y = 0; y < REGION_SIDE; ++y) tall.at(3, y, 3) = BAMBOO;
    check(tall, 4, 0);
    Region tree;
    tree.at(8, 8, 8) = CHORUS_PLANT;
    check(tree, 6, branch);
    tree.at(8, 9, 8) = CHORUS_PLANT;
    check(tree, 2 * (5 + 4), branch);
    tree.at(9, 9, 8) = CHORUS_PLANT; // An arm to the side adds the tops of its two halves.
    check(tree, (5 + 4) + (4 + 8) + (5 + 4), branch + (branch + 2 * 0.1875 * 0.625));
    // Plants in the water add no faces to it, and kelp is one stem with a tip however high it grows.
    Region sea;
    for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x) { sea.at(x, 0, z) = SAND; for (int y = 1; y < 20; ++y) sea.at(x, y, z) = WATER; sea.at(x, 20, z) = WATER_TOP; }
    const size_t before = sea.faces().size();
    sea.at(4, 1, 4) = SEAGRASS;
    assert(sea.faces().size() == before + 2);
    for (int y = 1; y < 15; ++y) sea.at(9, y, 9) = KELP;
    assert(sea.faces().size() == before + 2 + 4);
    // The upper side of a slab is half way up. Roots hide nothing, but show no faces between each other.
    Region other;
    other.at(8, 8, 8) = SCULK_SENSOR;
    for (const Face &f : other.faces()) for (const FaceCorner &c : f.corners) assert(c.y == 7.0f || c.y == 7.5f);
    other.at(8, 8, 8) = STONE;
    other.at(9, 8, 8) = MANGROVE_ROOTS;
    assert(other.faces().size() == 6 + 5);
    other.at(10, 8, 8) = MANGROVE_ROOTS;
    assert(other.faces().size() == 6 + 4 + 5);
}

// The film of a portal is seen from both sides of its frame, and not from its edges.
static void portals() {
    for (const uint16_t film : { PORTAL_X, PORTAL_Z }) {
        Region r;
        r.at(8, 8, 8) = film;
        const auto faces = r.faces();
        assert(faces.size() == 2);
        for (const Face &f : faces) {
            double n[3];
            normal_of(f, n);
            assert(f.material == GATEWAY && picture_of(f) == STILL && std::abs(std::abs(n[film == PORTAL_X ? 2 : 0]) - 1) < 1e-6);
        }
    }
}

// The portal of a stronghold lies flat a little below the top of its frame, and only the colour tells it from a gateway.
static void pools() {
    for (const uint16_t film : { END_PORTAL, END_GATEWAY }) {
        Region r;
        r.at(8, 8, 8) = film;
        const auto faces = r.faces();
        assert(faces.size() == 1 && faces[0].material == GATEWAY);
        double n[3];
        normal_of(faces[0], n);
        assert(std::abs(n[1]) > 1 - 1e-6);
        for (const FaceCorner &c : faces[0].corners) assert(std::abs(c.y - 7.75) < 1e-6 && c.r == 0 && c.g == 0 && c.b == (film == END_GATEWAY ? 255 : 0));
    }
}

static void pictures() {
    const TileTable &t = tiles();
    assert(t.count > 90 && t.count < 1000); // With more, the place in a picture would get lost in its number.
    for (int b = 1; b < BLOCK_COUNT; ++b) {
        assert(is_portal(uint16_t(b)) || is_pool(uint16_t(b)) ? BLOCKS[b].top[0] == 0 : std::string(t.names[t.top[b]]) == BLOCKS[b].top);
        if (BLOCKS[b].side[0]) assert(std::string(t.names[t.side[b]]) == BLOCKS[b].side);
        assert(BLOCKS[b].hardness >= -1 && BLOCKS[b].name[0]);
    }
    assert(is_loose(GRASS) && !is_loose(POPPY) && needs_ground(POPPY) && needs_ground(CACTUS) && !needs_ground(STONE) && is_solid(CACTUS) && !is_cube(CACTUS));
    assert(hangs(GLOW_BERRIES) && !needs_ground(GLOW_BERRIES) && hangs(STALACTITE_TIP) && !hangs(STALAGMITE) && needs_ground(STALAGMITE) && is_solid(STALACTITE));
    for (int b = 0; b < BLOCK_COUNT; ++b) assert(!(hangs(uint16_t(b)) && needs_ground(uint16_t(b))));
}

int main() {
    cubes();
    shades();
    light();
    water();
    running_water();
    other_shapes();
    posts();
    portals();
    pools();
    pictures();
    std::cout << "Block faces, shades and pictures verified\n";
}
