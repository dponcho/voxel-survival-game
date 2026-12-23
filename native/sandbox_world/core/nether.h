#pragma once
#include "biomes.h"
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <utility>
#include <vector>

namespace cairn {
// The Nether of Java Edition 1.16 to 1.19: one closed cavern world over a sea of
// lava, with five biomes. Its rock is a density on a grid of points four blocks
// apart, and lies wherever the density between those points is above zero. It is
// worked out one square of 16 x 16 columns at a time from the seed and world
// coordinates alone, so the same blocks come out however the world is cut into boxes.
constexpr int NETHER_BOTTOM = 0, NETHER_TOP = 128;
constexpr int NETHER_LAVA = 32;     // Lava fills the hollows below this height.
constexpr int NETHER_RADIUS = 8192; // X and Z run from -8192 to 8191.

// As in Java Edition, two slow noises stand for temperature and humidity, and the
// nearest of five points decides.
struct NetherClimate { int64_t temperature, humidity; };
inline NetherClimate nether_climate(uint32_t seed, int x, int z) {
    const auto field = [&](uint32_t salt) {
        return (100 * noise2(seed ^ salt, x + 47, z + 11, 480) + 35 * noise2(seed ^ (salt + 1), x + 7, z + 29, 170) + 10 * noise2(seed ^ (salt + 2), x + 3, z + 5, 40)) * 92 / 10000;
    };
    return { field(0xD1u), field(0xD5u) };
}
// "inside" is zero on the border to another biome and grows by about 1000 at most with
// every block away from it.
struct NetherChoice { Biome biome; int64_t inside; };
inline NetherChoice nether_choice(const NetherClimate &c) {
    struct Point { Biome biome; int64_t temperature, humidity, offset; };
    static constexpr Point points[] = { { NETHER_WASTES, 0, 0, 0 }, { SOUL_SAND_VALLEY, 0, part(-0.5), 0 }, { CRIMSON_FOREST, part(0.44), 0, 0 },
        { WARPED_FOREST, 0, part(0.5), part(0.01) }, { BASALT_DELTAS, part(-0.5), 0, part(0.01) } };
    Biome nearest = NETHER_WASTES;
    int64_t least = INT64_MAX, second = INT64_MAX;
    for (const Point &p : points) {
        const int64_t t = c.temperature - p.temperature, h = c.humidity - p.humidity, away = (t * t + h * h) / ONE + p.offset;
        if (away < least) { second = least; least = away; nearest = p.biome; }
        else second = std::min(second, away);
    }
    return { nearest, second - least };
}
constexpr int NETHER_STEP = 4; // The noises are worked out this far apart and blended.
// Blends a value that is known at the four corners of a cell of the grid.
template <class T>
inline int64_t nether_blend(const T &a, const T &b, const T &c, const T &d, int u, int v) {
    return ((a * (NETHER_STEP - u) + b * u) * (NETHER_STEP - v) + (c * (NETHER_STEP - u) + d * u) * v) / (NETHER_STEP * NETHER_STEP);
}
inline NetherChoice nether_choice(uint32_t seed, int x, int z) {
    const int u = x & (NETHER_STEP - 1), v = z & (NETHER_STEP - 1);
    NetherClimate c[4];
    for (int n = 0; n < 4; ++n) c[n] = nether_climate(seed, x - u + NETHER_STEP * (n & 1), z - v + NETHER_STEP * (n >> 1));
    return nether_choice({ nether_blend(c[0].temperature, c[1].temperature, c[2].temperature, c[3].temperature, u, v),
        nether_blend(c[0].humidity, c[1].humidity, c[2].humidity, c[3].humidity, u, v) });
}
inline Biome nether_biome(uint32_t seed, int x, int z) { return nether_choice(seed, x, z).biome; }

// Heights and densities are counted in 4096ths of a block. Close to a floor or a
// ceiling a density is about the distance to it.
constexpr int NETHER_UNIT = 4096;
constexpr int nether_units(int64_t noise, int blocks) { return int(noise * blocks >> 4); }
// Smooth noise on a grid turned by a 3-4-5 triangle, so that not everything lines
// up with the axes.
inline int64_t nether_turned(uint32_t seed, int x, int z, int period) {
    return noise2(seed, 4 * x + 3 * z, 4 * z - 3 * x, 5 * period);
}
// The greater of two densities, with the corner between them filled in. This makes
// slopes that can be climbed where a floor meets a wall.
inline int nether_join(int a, int b, int soft) {
    const int64_t gap = std::max(0, soft - std::abs(a - b));
    return std::max(a, b) + int(gap * gap / (4 * soft));
}

// Everything that depends on X and Z alone.
struct NetherColumn {
    int ground, roof;      // The sea bed or the shore, and the highest ceiling.
    int wall;              // How much rock there is between them. Below zero there is more open than rock.
    int ledge, ledge_size; // The height of one ledge, and how far all of them stand out from the walls.
    int path, path_height; // How much a path decides here, from 0 to ONE, and where its floor is.
    int pillar_away;       // Squared distance to the nearest pillar, in blocks.
    int pillar_radius, pillar_waist, pillar_flare; // How thick it is at its thinnest, where that is, and how slowly it widens.
    NetherClimate climate;
};
constexpr int NETHER_LEDGES_APART = 30, NETHER_PILLAR_CELL = 72, NETHER_PILLAR_REACH = 30;

inline NetherColumn nether_column(uint32_t seed, int x, int z) {
    constexpr int U = NETHER_UNIT;
    NetherColumn c;
    c.climate = nether_climate(seed, x, z);
    // Wide halls and narrow country take turns over some hundred blocks.
    const int64_t vast = nether_turned(seed ^ 0xA0u, x + 5, z + 93, 420);
    // Ground close to the lava's surface is pressed flat, which makes wide shores.
    const int64_t bumps = noise2(seed ^ 0xA2u, x + 11, z + 5, 47);
    const int rise = -9 * U - nether_units(vast, 6) + nether_units(nether_turned(seed ^ 0xA1u, x + 31, z + 77, 130), 26) + nether_units(bumps, 9);
    c.ground = 34 * U + (std::abs(rise) <= 8 * U ? rise / 4 : rise > 0 ? rise - 6 * U : rise + 6 * U);
    c.ground = std::max(c.ground, 8 * U);
    // Masses of rock hang down from the roof and the walls in clusters.
    const int64_t dents = noise2(seed ^ 0xA5u, x + 19, z + 67, 37);
    const int64_t sharp = std::max<int64_t>(0, noise2(seed ^ 0xA6u, x + 7, z + 13, 17) + noise2(seed ^ 0xA7u, x + 37, z + 3, 70) / 2 - ONE / 5);
    const int hanging = std::min(nether_units(sharp * sharp >> 16, 60), 9 * U);
    c.roof = 102 * U + nether_units(vast, 8) + nether_units(nether_turned(seed ^ 0xA4u, x + 3, z + 41, 110), 28) + nether_units(dents, 11) - 3 * hanging;
    c.wall = -5 * U - nether_units(vast, 8) + hanging;
    // The ledges lie above each other and all climb and sink together, by more than
    // the distance between two of them: a long walk leads from one to the next.
    c.ledge = 50 * U + nether_units(nether_turned(seed ^ 0xA8u, x + 91, z + 29, 190), 44);
    c.ledge_size = std::max(0, 4 * U + nether_units(noise2(seed ^ 0xA9u, x + 43, z + 3, 120), 5));
    // Paths follow the contour lines of two noises and so cross each other: natural
    // bridges where it is open, tunnels through the walls, causeways over the lava.
    const int64_t line = std::min(std::abs(nether_turned(seed ^ 0xAAu, x + 83, z + 61, 128)), std::abs(noise2(seed ^ 0xABu, x + 13, z + 101, 150)));
    c.path = int(std::clamp<int64_t>(ONE * 5 / 4 - 9 * line, 0, ONE));
    c.path_height = std::clamp(43 * U + nether_units(nether_turned(seed ^ 0xACu, x + 57, z + 21, 210), 66), 35 * U, 84 * U);
    c.roof = std::max(c.roof, c.path_height + 12 * U - int(ONE - c.path)); // A low roof makes way.
    c.roof = std::min(c.roof, 117 * U);
    // A pillar in three of four cells of a grid. The noise from above bends it out of round.
    c.pillar_away = NETHER_PILLAR_REACH * NETHER_PILLAR_REACH;
    c.pillar_radius = c.pillar_waist = c.pillar_flare = 0;
    const int px = x + int(bumps * 12 >> 16), pz = z + int(dents * 12 >> 16);
    const int cell_x = floor_div(px, NETHER_PILLAR_CELL), cell_z = floor_div(pz, NETHER_PILLAR_CELL);
    for (int k = cell_z - 1; k <= cell_z + 1; ++k) for (int i = cell_x - 1; i <= cell_x + 1; ++i) {
        const uint32_t roll = hash_cell(seed ^ 0xADu, i, k);
        const int dx = px - i * NETHER_PILLAR_CELL - 8 - int(roll % 56), dz = pz - k * NETHER_PILLAR_CELL - 8 - int((roll >> 8) % 56);
        const int away = dx * dx + dz * dz;
        if (roll >> 30 == 0 || away >= c.pillar_away) continue;
        c.pillar_away = away;
        c.pillar_radius = int(roll >> 16 & 15) - 5; // Below zero the middle is missing: one half stands, one hangs.
        c.pillar_waist = 50 + int(roll >> 20 & 31);
        c.pillar_flare = 80 + int(roll >> 25 & 3) * 40;
    }
    return c;
}

inline int nether_density(uint32_t seed, const NetherColumn &c, int x, int y, int z) {
    constexpr int U = NETHER_UNIT;
    const int height = y * U, ground = c.ground - height, roof = height - c.roof;
    if (std::max(ground, roof) > 6 * U) return std::max(ground, roof); // Rock, whatever the noise says.
    int rock = c.wall + nether_units(noise3(seed ^ 0xB1u, 4 * x + 3 * z + 17, y + 9, 4 * z - 3 * x + 71, 5 * 104, 78), 44) +
            nether_units(noise3(seed ^ 0xB2u, x + 5, y + 3, z + 37, 40, 28), 19);
    if (c.pillar_away < NETHER_PILLAR_REACH * NETHER_PILLAR_REACH) {
        const int off = y - c.pillar_waist, radius = c.pillar_radius + std::min(off * off / c.pillar_flare, 9);
        if (radius > 0) rock = nether_join(rock, (radius * radius - c.pillar_away) * U / (2 * radius), 5 * U);
    }
    // More rock below the top of a ledge and less above it: a flat top, a sharp edge
    // and an underside that slopes back to the wall.
    constexpr int apart = NETHER_LEDGES_APART * U;
    const int gap = (c.ledge - height) % apart, below = gap < 0 ? gap + apart : gap; // How far below the next top.
    const int ledge = below < 4 * U ? below : below > apart - 4 * U ? below - apart :
            4 * U - int(int64_t(below - 4 * U) * 8 / (NETHER_LEDGES_APART - 8));
    rock = nether_join(rock + int(int64_t(ledge) * c.ledge_size / (4 * U)), roof, 4 * U);
    if (c.path > 0) {
        // Firm below the path's floor and open above it, fading out 12 blocks away.
        const int under = c.path_height - height, off = std::abs(under);
        const int firm = std::min(off, 5 * U), hold = std::clamp(3 * U - off / 4, 0, U);
        rock += int((int64_t(under < 0 ? -firm : firm) - rock) * c.path / ONE * hold / U);
    }
    rock = nether_join(rock, ground, 6 * U);
    // Uneven surfaces. The finest noise fades out away from them, to leave no crumbs in the air.
    const int close = 3 * U - std::abs(rock);
    return close > 0 ? rock + int(noise3(seed ^ 0xB3u, x + 23, y + 1, z + 9, 15, 12) * close * 2 / ONE) : rock;
}

// One bit for every block of a column, from the bottom up.
struct NetherBits {
    uint64_t low = 0, high = 0;
    bool at(int y) const { return (y < 64 ? low >> y : high >> (y - 64)) & 1; }
    // 64 of them from this height up. Above and below the world everything is rock.
    uint64_t from(int y) const {
        if (y < 0) return low << -y | ((uint64_t(1) << -y) - 1);
        if (y < 64) return y == 0 ? low : low >> y | high << (64 - y);
        return y == 64 ? high : high >> (y - 64) | ~(~uint64_t(0) >> (y - 64));
    }
    void add(uint64_t bits, int y) { // Few bits, and none of them outside the world.
        if (y >= 64) high |= bits << (y - 64);
        else {
            low |= bits << y;
            if (y > 0) high |= bits >> (64 - y);
        }
    }
};
// The first height from this one up where the rock begins or ends.
inline int nether_next(const NetherBits &rock, int y, bool wanted) {
    while (y < NETHER_TOP && rock.at(y) != wanted) ++y;
    return y;
}

// What stands on the ground and can reach across the border of a square.
enum NetherFeatureKind : uint8_t { CRIMSON_TREE, WARPED_TREE, BASALT_PILLAR, RIBS, TUSKS };
struct NetherFeature {
    int x, y, z; // The block it stands on.
    int height;
    uint32_t roll;
    NetherFeatureKind kind;
};
constexpr int NETHER_FEATURE_REACH = 7;

// A huge fungus: a stem under a cap that is hollow at the bottom, with lights inside.
// The rim of the cap hangs down in places, and from a crimson one vines hang as well.
template <class Set>
void build_nether_tree(const NetherFeature &f, Set set) {
    const bool crimson = f.kind == CRIMSON_TREE;
    const Block stem = crimson ? CRIMSON_STEM : WARPED_STEM, cap = crimson ? CRIMSON_CAP : WARPED_CAP;
    const int thick = f.roll >> 28 == 0 && f.height > 7, deep = std::min(f.height - 1, 4 + int(f.roll >> 8 & 0xFF) % (1 + f.height / 3)), first = f.height - deep + 1;
    for (int dy = 1; dy < f.height; ++dy) for (int dz = -thick; dz <= thick; ++dz) for (int dx = -thick; dx <= thick; ++dx)
        if (dx * dz == 0 || (hash_cell(f.roll, dx, dy, dz) & 7) == 0) set(dx, dy, dz, stem);
    const auto hang = [&](int dx, int dy, int dz, uint32_t roll) {
        const int length = 1 + int(roll % 5) + ((roll >> 8 & 7) == 0 ? 4 : 0);
        for (int n = 1; n <= length; ++n) set(dx, dy - n, dz, WEEPING_VINES);
    };
    const auto radius_at = [&](int dy) { return (dy >= f.height - int(hash_cell(f.roll, dy, 0) % 3) ? 1 : deep > 6 && dy < first + 2 ? 3 : 2) + thick; };
    for (int dy = first; dy <= f.height; ++dy) {
        const int radius = radius_at(dy), above = radius_at(dy + 1);
        for (int dz = -radius; dz <= radius; ++dz) for (int dx = -radius; dx <= radius; ++dx) {
            const uint32_t roll = hash_cell(f.roll, dx, dy, dz), percent = roll % 100;
            const int ring = std::max(std::abs(dx), std::abs(dz));
            Block block = cap;
            if (ring == radius || dy == f.height) block = percent < (std::abs(dx) == std::abs(dz) ? 70u : 96u) ? cap : percent == 98 ? FUNGUS_LIGHT : AIR;
            else if (dy < first + 3 && ring < above) {
                // Only what hangs from the solid part, one or two blocks deep.
                const uint32_t column = hash_cell(f.roll ^ 1u, dx, dz);
                block = first + 2 - dy < ((column & 7) < 4 ? 1 + int(column >> 3 & 1) : 0) ? ((roll >> 8 & 3) != 0 ? FUNGUS_LIGHT : cap) : AIR;
            }
            if (block != AIR) set(dx, dy, dz, block);
            if (block != cap) continue;
            if (crimson && (roll >> 8) % 100 < 9) hang(dx, dy, dz, roll >> 16);
            if (dy > first || ring < radius) continue;
            const int drop = (roll >> 12 & 15) < 9 ? 0 : 1 + int(roll >> 16 & 3) % 3;
            for (int n = 1; n <= drop && dy - n > 0; ++n) set(dx, dy - n, dz, cap);
            if (crimson && drop > 0 && dy - drop > 2 && (roll >> 24) % 11 == 0) hang(dx, dy - drop, dz, roll >> 16);
        }
    }
}
// A pillar of basalt from the ground to the ceiling. It is thicker at both ends.
template <class Set>
void build_nether_pillar(const NetherFeature &f, Set set) {
    for (int dy = 1; dy <= f.height; ++dy) set(0, dy, 0, BASALT);
    for (int n = 0; n < 8; ++n) {
        static constexpr int around[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
        const uint32_t roll = hash_cell(f.roll, n, 1);
        const int above = n < 4 ? 2 + int(roll % 11) : int(roll % 4), below = n < 4 ? 1 + int(roll >> 8 & 3) : int(roll >> 8 & 1);
        for (int dy = -2; dy <= f.height; ++dy) if (dy <= below || dy > f.height - above) set(around[n][0], dy, around[n][1], BASALT);
    }
}
// What is left of something huge: a spine with ribs, or two rows of tusks. Some of
// it has broken off, but no piece floats.
template <class Set>
void build_nether_bones(const NetherFeature &f, Set set) {
    const bool turned = f.roll & 1;
    const auto bone = [&](int along, int dy, int across) { set(turned ? across : along, dy, turned ? along : across, BONE); };
    const auto top_at = [&](int along) { return f.height - std::abs(along) / 3; }; // The spine is bent.
    const int half = 3 + int(f.roll >> 4 & 3) % 3;
    for (int n = -half; n <= half; ++n) {
        const int top = top_at(n);
        if (f.kind == RIBS) for (const int dy : { top, top_at(n - 1) }) bone(n, dy, 0);
        if (n % (f.kind == RIBS ? 2 : 3) != 0) continue;
        for (const int side : { -1, 1 }) {
            const uint32_t roll = hash_cell(f.roll, n, side);
            const bool broken = (roll & 3) == 0 && n != 0;
            const int rest = broken ? 1 + int(roll >> 2 & 1) : top;
            if (f.kind == RIBS) {
                for (int dy = -5; dy <= std::min(rest, top - 1); ++dy) bone(n, dy, 3 * side); // Down a slope too.
                if (!broken) for (const auto &at : { std::pair<int, int>{ 1, 0 }, { 2, 0 }, { 2, -1 } }) bone(n, top + at.second, at.first * side);
            } else {
                for (int dy = -5; dy <= std::min(rest, 2); ++dy) bone(n, dy, 4 * side);
                for (int dy = 2; dy <= rest; ++dy) bone(n, dy, 3 * side);
                if (!broken) bone(n, rest, 2 * side);
            }
        }
    }
}
// Calls set(dx, dy, dz, block) for every block of a feature, some of them more than once.
template <class Set>
void build_nether_feature(const NetherFeature &f, Set set) {
    if (f.kind == CRIMSON_TREE || f.kind == WARPED_TREE) build_nether_tree(f, set);
    else if (f.kind == BASALT_PILLAR) build_nether_pillar(f, set);
    else build_nether_bones(f, set);
}

// Everything about 16 x 16 columns from the bottom to the top of the world, always
// worked out as a whole.
struct NetherSquare {
    static constexpr int SIZE = 16, STEP = NETHER_STEP, POINTS = SIZE / STEP + 1, LAYERS = NETHER_TOP / STEP + 1;
    int x = INT32_MIN, z = INT32_MIN;
    NetherBits rock[SIZE * SIZE]; // Z, then X, here and below.
    uint8_t biome[SIZE * SIZE];
    uint8_t raised[SIZE * SIZE];  // By how much basalt columns lift the ground.
    uint8_t pool[SIZE * SIZE];    // Where lava would stand in the ground: 1 for its rim, 2 for the lava.
    int16_t patch[SIZE * SIZE], other_patch[SIZE * SIZE]; // Two noises for patches of all kinds. 4096 stands for one.
    std::vector<NetherFeature> features;

    void build(uint32_t seed, int square_x, int square_z) {
        x = square_x * SIZE;
        z = square_z * SIZE;
        NetherColumn columns[POINTS][POINTS];
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) columns[k][i] = nether_column(seed, x + STEP * i, z + STEP * k);
        add_rock(seed, columns);
        add_teeth(seed);
        NetherChoice choice[SIZE * SIZE];
        bool deltas = false;
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
            const int at = k * SIZE + i;
            const NetherColumn *a = &columns[k / STEP][i / STEP], *b = &columns[k / STEP + 1][i / STEP];
            const auto here = [&](int64_t NetherClimate::*field) { return nether_blend(a[0].climate.*field, a[1].climate.*field, b[0].climate.*field, b[1].climate.*field, i % STEP, k % STEP); };
            choice[at] = nether_choice({ here(&NetherClimate::temperature), here(&NetherClimate::humidity) });
            biome[at] = choice[at].biome;
            deltas = deltas || biome[at] == BASALT_DELTAS;
        }
        add_patches(seed);
        std::fill_n(raised, SIZE * SIZE, uint8_t(0));
        std::fill_n(pool, SIZE * SIZE, uint8_t(0));
        if (deltas) add_basalt_columns(seed);
        features.clear();
        add_features(seed, choice);
    }

private:
    void add_rock(uint32_t seed, const NetherColumn (&columns)[POINTS][POINTS]) {
        int points[POINTS][POINTS][LAYERS];
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) for (int j = 0; j < LAYERS; ++j)
            points[k][i][j] = nether_density(seed, columns[k][i], x + STEP * i, STEP * j, z + STEP * k);
        for (NetherBits &column : rock) column = NetherBits();
        for (int k = 0; k < POINTS - 1; ++k) for (int i = 0; i < POINTS - 1; ++i) for (int j = 0; j < LAYERS - 1; ++j) {
            const int *corner[4] = { &points[k][i][j], &points[k][i + 1][j], &points[k + 1][i][j], &points[k + 1][i + 1][j] };
            int solid = 0;
            for (const int *c : corner) solid += (c[0] > 0) + (c[1] > 0);
            if (solid == 0) continue;
            for (int n = 0; n < STEP * STEP; ++n) {
                const int u = n % STEP, v = n / STEP;
                uint64_t bits = 15;
                if (solid < 8) {
                    const auto level = [&](int layer) {
                        return (corner[0][layer] * (STEP - u) + corner[1][layer] * u) * (STEP - v) + (corner[2][layer] * (STEP - u) + corner[3][layer] * u) * v;
                    };
                    const int low = level(0), high = level(1);
                    bits = low > 0;
                    for (int s = 1; s < STEP; ++s) bits |= uint64_t(low * (STEP - s) + high * s > 0) << s;
                }
                rock[(STEP * k + v) * SIZE + STEP * i + u].add(bits, STEP * j);
            }
        }
    }

    // Calls visit(column, x, z, squared distance) for the columns of this square around a place.
    template <class Visit>
    void around(int at_x, int at_z, int radius, Visit visit) {
        for (int k = std::max(at_z - radius, z); k <= std::min(at_z + radius, z + SIZE - 1); ++k)
            for (int i = std::max(at_x - radius, x); i <= std::min(at_x + radius, x + SIZE - 1); ++i)
                visit((k - z) * SIZE + i - x, i, k, (i - at_x) * (i - at_x) + (k - at_z) * (k - at_z));
    }

    // Teeth of rock hang from the ceilings in clusters.
    void add_teeth(uint32_t seed) {
        constexpr int cell = 6, reach = 3, longest = 11;
        int length[SIZE * SIZE]{};
        for (int cz = floor_div(z - reach, cell); cz * cell < z + SIZE + reach; ++cz) for (int cx = floor_div(x - reach, cell); cx * cell < x + SIZE + reach; ++cx) {
            const uint32_t roll = hash_cell(seed ^ 0xCAu, cx, cz);
            const int at_x = cx * cell + int(roll % cell), at_z = cz * cell + int(roll / cell % cell);
            const int64_t crowded = noise2(seed ^ 0xCBu, at_x + 3, at_z + 21, 52);
            if (crowded < ONE / 8 || int64_t(roll >> 16) > crowded * 3 / 2) continue;
            const int wide = 1 + int(roll >> 10 & 1) + ((roll >> 11 & 3) == 0), deep = 3 + 2 * wide + int(roll >> 13 & 7) % 5;
            around(at_x, at_z, wide, [&](int at, int i, int k, int away) {
                length[at] = std::max(length[at], std::min(deep - deep * away / (wide * wide + 1) - int(hash_cell(roll, i, k) >> 30), longest));
            });
        }
        constexpr uint64_t room = ~uint64_t(0) << (NETHER_LAVA + 3); // Three blocks above the lava stay free.
        for (int at = 0; at < SIZE * SIZE; ++at) for (int n = 0; n < length[at]; ++n) {
            NetherBits &r = rock[at];
            r.low |= (r.low >> 1 | r.high << 63) & room;
            r.high |= r.high >> 1;
        }
    }

    void add_patches(uint32_t seed) {
        int64_t a[POINTS][POINTS], b[POINTS][POINTS];
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) {
            const int at_x = x + STEP * i, at_z = z + STEP * k;
            const int64_t rough = noise2(seed ^ 0xC2u, at_x + 29, at_z + 7, 15) / 4;
            a[k][i] = noise2(seed ^ 0xC1u, at_x + 3, at_z + 51, 44) + rough;
            b[k][i] = noise2(seed ^ 0xC3u, at_x + 37, at_z + 19, 40) - rough;
        }
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
            const auto here = [&](const int64_t (&grid)[POINTS][POINTS]) {
                const int64_t *p = &grid[k / STEP][i / STEP], *q = &grid[k / STEP + 1][i / STEP];
                return int16_t((nether_blend(p[0], p[1], q[0], q[1], i % STEP, k % STEP) + (hash_cell(seed ^ 0xC0u, x + i, z + k) >> 16) / 10) / 16);
            };
            patch[k * SIZE + i] = here(a);
            other_patch[k * SIZE + i] = here(b);
        }
    }

    // Clusters of basalt columns stand on the ground of the deltas, highest in the
    // middle. Pools of lava lie between them.
    void add_basalt_columns(uint32_t seed) {
        constexpr int cell = 11, reach = 7;
        int height[SIZE * SIZE]{};
        for (int cz = floor_div(z - reach, cell); cz * cell < z + SIZE + reach; ++cz) for (int cx = floor_div(x - reach, cell); cx * cell < x + SIZE + reach; ++cx) {
            const uint32_t roll = hash_cell(seed ^ 0xCDu, cx, cz);
            if ((roll & 7) < 2) continue;
            const int at_x = cx * cell + int(roll >> 3 & 7), at_z = cz * cell + int(roll >> 6 & 7), top = 2 + int((roll >> 9 & 15) * (roll >> 13 & 15) / 25);
            around(at_x, at_z, reach, [&](int at, int i, int k, int away) {
                const int here = top - (away < 4 ? 0 : away < 9 ? 1 : away < 16 ? 3 : away < 26 ? 5 : 7) - int(hash_cell(roll, i, k) >> 24) % 3;
                height[at] = std::max(height[at], here);
            });
        }
        for (int at = 0; at < SIZE * SIZE; ++at) {
            if (biome[at] != BASALT_DELTAS) continue;
            const int64_t wet = noise2(seed ^ 0xCEu, x + at % SIZE, z + at / SIZE, 13);
            if (height[at] == 0) { pool[at] = wet > ONE / 6 ? 2 : wet > ONE / 12 ? 1 : 0; continue; }
            raised[at] = uint8_t(height[at]);
            // Every floor of the column rises, but leaves room to pass.
            NetherBits &r = rock[at];
            for (int y = nether_next(r, 8, false); y < NETHER_TOP;) {
                const int ceiling = nether_next(r, y, true), up = std::min(height[at], ceiling - y - 5);
                if (up > 0) r.add((uint64_t(1) << up) - 1, y);
                y = nether_next(r, ceiling, false);
            }
        }
    }

    void add_features(uint32_t seed, const NetherChoice (&choice)[SIZE * SIZE]) {
        constexpr int64_t well_inside = 5200; // Then no part of a feature crosses into another biome.
        constexpr int cell = 7;
        for (int cz = floor_div(z, cell); cz * cell < z + SIZE; ++cz) for (int cx = floor_div(x, cell); cx * cell < x + SIZE; ++cx) {
            const uint32_t roll = hash_cell(seed ^ 0xCFu, cx, cz);
            const int i = cx * cell + int(roll % 5) - x, k = cz * cell + int(roll >> 4 & 0xFF) % 5 - z;
            if (i < 0 || k < 0 || i >= SIZE || k >= SIZE) continue;
            const int at = k * SIZE + i;
            if (choice[at].inside < well_inside) continue;
            const Biome b = choice[at].biome;
            if (b == NETHER_WASTES || b == BASALT_DELTAS) continue;
            // One try for every floor of the column.
            const NetherBits &r = rock[at];
            for (int y = nether_next(r, NETHER_LAVA + 1, false); y < NETHER_TOP;) {
                const int ceiling = nether_next(r, y, true), room = ceiling - y;
                const uint32_t dice = hash_cell(roll, y, 7);
                const auto add = [&](NetherFeatureKind kind, int height) { features.push_back({ x + i, y - 1, z + k, height, mix_bits(dice), kind }); };
                if (r.at(y - 1) && ceiling < NETHER_TOP) {
                    if (b == SOUL_SAND_VALLEY) {
                        if ((dice & 63) < 13 && room >= 9 && room <= 64) add(BASALT_PILLAR, room);
                        else if ((dice & 63) < 16 && room >= 12) add(dice >> 6 & 1 ? RIBS : TUSKS, 5 + int(dice >> 7 & 1));
                    } else if ((dice & 7) < 5 && room >= 7) {
                        const int height = 4 + int(dice >> 3 & 0xFF) % 10, tall = (dice >> 11 & 15) == 0 ? 2 * height : height;
                        // Now and then a fungus of the other forest.
                        add((b == CRIMSON_FOREST) == ((dice >> 15 & 63) != 0) ? CRIMSON_TREE : WARPED_TREE, std::min({ tall, room - 2, 20 }));
                    }
                }
                y = nether_next(r, ceiling, false);
            }
        }
    }
};

// Keeps the squares worked on lately, because the cubes above each other share them
// and features reach into their neighbours. Not for use by two threads at once.
class NetherSquares {
public:
    // Never fewer than 4 x 4 squares: a cube looks at all those around its own.
    explicit NetherSquares(uint32_t world_seed, int side = 8) : seed(world_seed), mask(std::max(side, 4) - 1), slots(size_t(mask + 1) * (mask + 1)) {}
    const uint32_t seed;

    // The square stays valid until one a whole cache width away is asked for.
    const NetherSquare &around(int x, int z) {
        const int square_x = floor_div(x, NetherSquare::SIZE), square_z = floor_div(z, NetherSquare::SIZE);
        auto &slot = slots[size_t(square_z & mask) * (mask + 1) + size_t(square_x & mask)];
        if (!slot) slot = std::make_unique<NetherSquare>();
        if (slot->x != square_x * NetherSquare::SIZE || slot->z != square_z * NetherSquare::SIZE) slot->build(seed, square_x, square_z);
        return *slot;
    }
    bool is_rock(int x, int y, int z) {
        const NetherSquare &s = around(x, z);
        return s.rock[(z - s.z) * NetherSquare::SIZE + x - s.x].at(y);
    }

private:
    int mask;
    std::vector<std::unique_ptr<NetherSquare>> slots;
};

// The finished blocks of one 16-block cube, always worked out as a whole.
class NetherCube {
public:
    static constexpr int SIZE = NetherSquare::SIZE;

    NetherCube(NetherSquares &around, int x, int y, int z) : squares(around), square(around.around(x, z)), seed(around.seed), x0(x), y0(y), z0(z) {
        bool open = false;
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) open = add_column(i, k) || open;
        add_ores();
        if (open) {
            add_glowstone();
            add_features();
            for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) add_plants(i, k);
        }
        if (y0 == NETHER_BOTTOM || y0 + SIZE == NETHER_TOP) add_bedrock();
    }
    uint16_t at(int x, int y, int z) const { return blocks[z - z0][x - x0][y - y0]; }

private:
    NetherSquares &squares;
    const NetherSquare &square;
    const uint32_t seed;
    const int x0, y0, z0;
    uint16_t blocks[SIZE][SIZE][SIZE]; // Z, then X, then Y.
    static constexpr int BEACH = 4096 * 28 / 100, HIGH = 4096 * 42 / 100;

    static int column(int i, int k) { return k * SIZE + i; }
    // The block at the top of the ground. It decides what grows there as well.
    uint16_t ground(int i, int k, int y) const {
        const int at = column(i, k), a = square.patch[at], b = square.other_patch[at];
        const bool shore = y >= NETHER_LAVA - 3 && y <= NETHER_LAVA + 4;
        switch (square.biome[at]) {
            case SOUL_SAND_VALLEY: return shore && b > BEACH ? GRAVEL : a > b ? SOUL_SAND : SOUL_SOIL;
            case CRIMSON_FOREST: return y < NETHER_LAVA - 1 || a > HIGH ? NETHER_ROCK : b > HIGH + 300 ? CRIMSON_CAP : CRIMSON_TURF;
            case WARPED_FOREST: return y < NETHER_LAVA - 1 || a > HIGH ? NETHER_ROCK : b > HIGH + 300 ? WARPED_CAP : WARPED_TURF;
            case BASALT_DELTAS:
                if (square.pool[at] != 0 && y > NETHER_LAVA) {
                    const bool level = holds_lava(i, k, y);
                    if (level || square.pool[at] == 2) return level && square.pool[at] == 2 ? LAVA_TOP : MAGMA;
                }
                return shore && b > BEACH + 300 && square.raised[at] == 0 ? GRAVEL : square.raised[at] > 1 || a > b - 700 ? BASALT : BLACKSTONE;
            default:
                if (std::max(a, b) > BEACH && shore) return a > b ? SOUL_SAND : GRAVEL;
                return a > HIGH && y > NETHER_LAVA ? SOUL_SAND : NETHER_ROCK;
        }
    }
    // Lava must not run out: there has to be rock below it and on every side.
    bool holds_lava(int i, int k, int y) const {
        const int x = x0 + i, z = z0 + k;
        return squares.is_rock(x, y - 1, z) && squares.is_rock(x, y - 2, z) && squares.is_rock(x - 1, y, z) && squares.is_rock(x + 1, y, z) && squares.is_rock(x, y, z - 1) && squares.is_rock(x, y, z + 1);
    }

    // Rock, lava and the cover of the ground and the ceilings. Returns whether any of it is open.
    bool add_column(int i, int k) {
        const int at = column(i, k);
        const Biome b = Biome(square.biome[at]);
        const uint64_t rock = square.rock[at].from(y0 - SIZE); // Bit 16 is the lowest block of the cube.
        uint16_t *cell = blocks[k][i];
        const uint16_t open = y0 < NETHER_LAVA ? LAVA : AIR;
        for (int j = 0; j < SIZE; ++j) cell[j] = rock >> (j + SIZE) & 1 ? uint16_t(NETHER_ROCK) : open;
        if (y0 + SIZE == NETHER_LAVA && (rock >> (2 * SIZE - 1) & 3) == 0) cell[SIZE - 1] = LAVA_TOP;
        const uint64_t inside = uint64_t(0xFFFF) << SIZE;
        if ((rock & inside << 1) == inside << 1 && (rock & inside) == inside && (rock & inside >> 1) == inside >> 1) return false;
        // The ground with a few blocks below it, then the ceilings.
        const uint64_t floor = rock & ~(rock >> 1), ceiling = rock & ~(rock << 1);
        const int deep = b == NETHER_WASTES || b == SOUL_SAND_VALLEY ? 3 : b == BASALT_DELTAS ? 4 + square.raised[at] : 1;
        uint64_t cover = 0;
        for (int n = 0; n < deep; ++n) cover |= floor >> n;
        cover &= rock & inside;
        for (int j = 0; cover >> SIZE >> j != 0; ++j) if (cover >> SIZE >> j & 1) {
            const uint16_t block = ground(i, k, y0 + j);
            const bool top = floor >> (j + SIZE) & 1; // Pools are one block deep.
            cell[j] = !top && (block == LAVA_TOP || block == MAGMA) ? uint16_t(BASALT) : block;
        }
        if (b == NETHER_WASTES || b == WARPED_FOREST) return true;
        cover = ceiling | ceiling << 1;
        if (b == CRIMSON_FOREST) cover = square.other_patch[at] > 700 ? ceiling : 0;
        cover &= rock & inside & ~(floor | floor >> 1);
        for (int j = 0; cover >> SIZE >> j != 0; ++j) if (cover >> SIZE >> j & 1 && cell[j] == NETHER_ROCK)
            cell[j] = b == CRIMSON_FOREST ? uint16_t(CRIMSON_CAP) : b == BASALT_DELTAS ? uint16_t(square.patch[at] > square.other_patch[at] - 700 ? BASALT : BLACKSTONE) : ground(i, k, NETHER_TOP);
        return true;
    }

    // At most one cluster of glowstone, grown block by block from a ceiling.
    void add_glowstone() {
        uint32_t roll = hash_cell(seed ^ 0xC6u, x0, y0, z0);
        if (y0 < NETHER_LAVA || roll % 100 >= 32) return;
        const int x = 4 + int(roll >> 8 & 7), z = 4 + int(roll >> 12 & 7), size = 12 + int(roll >> 20 & 31);
        const uint64_t rock = square.rock[column(x, z)].from(y0);
        int y = SIZE - 1;
        while (y >= 4 && (rock >> y & 3) != 2) --y; // Open, with rock right above.
        if (y < 4) return; // No ceiling here, or no room to hang in.
        blocks[z][x][y] = GLOWSTONE;
        const auto shines = [&](int i, int j, int k) {
            return i >= 0 && j >= 0 && k >= 0 && i < SIZE && j < SIZE && k < SIZE && blocks[k][i][j] == GLOWSTONE;
        };
        for (int n = 0, count = 1; n < 400 && count < size; ++n) {
            roll = mix_bits(roll + 0x9E3779B9u);
            const int i = x + int(roll & 3) + int(roll >> 2 & 3) - 3, k = z + int(roll >> 4 & 3) + int(roll >> 6 & 3) - 3;
            const int j = y - int((roll >> 8 & 255) * (roll >> 16 & 255) * 7 >> 16);
            if (i < 0 || k < 0 || i >= SIZE || k >= SIZE || j < 0 || y0 + j < NETHER_LAVA + 3 || blocks[k][i][j] != AIR) continue;
            const int beside = shines(i - 1, j, k) + shines(i + 1, j, k) + shines(i, j - 1, k) + shines(i, j + 1, k) + shines(i, j, k - 1) + shines(i, j, k + 1);
            if (beside == 0 || beside > 2) continue; // Arms, not a ball.
            blocks[k][i][j] = GLOWSTONE;
            ++count;
        }
    }

    // A rough ball of another block inside the rock.
    void add_lump(uint32_t roll, int x, int y, int z, int radius, uint16_t block) {
        for (int k = std::max(z - radius, 0); k <= std::min(z + radius, SIZE - 1); ++k)
            for (int i = std::max(x - radius, 0); i <= std::min(x + radius, SIZE - 1); ++i)
                for (int j = std::max(y - radius, 0); j <= std::min(y + radius, SIZE - 1); ++j) {
                    const int away = (i - x) * (i - x) + (j - y) * (j - y) + (k - z) * (k - z);
                    const int limit = int(hash_cell(roll, i, j - y, k) % uint32_t(radius * radius));
                    if (blocks[k][i][j] == NETHER_ROCK && away <= limit) blocks[k][i][j] = block;
                }
    }
    void add_ores() {
        for (int n = 0; n < 8; ++n) {
            const uint32_t roll = hash_cell(seed ^ 0xC5u, 2 * x0 + (n & 1), 2 * y0 + (n >> 1 & 1), 2 * z0 + (n >> 2));
            const int x = 8 * (n & 1) + 2 + int(roll >> 3 & 3), y = 8 * (n >> 1 & 1) + 2 + int(roll >> 5 & 3), z = 8 * (n >> 2) + 2 + int(roll >> 7 & 3);
            const uint16_t kind = square.biome[column(x, z)] == BASALT_DELTAS && (roll >> 9 & 3) != 0 ? BLACKSTONE : (roll >> 11 & 15) < 5 ? NETHER_GOLD_ORE : QUARTZ_ORE;
            if ((roll & 3) == 0) add_lump(roll, x, y, z, kind == BLACKSTONE ? 3 : 2, kind);
        }
        // Ancient debris hides in the rock, mostly far down and never next to the open.
        const uint32_t vein = hash_cell(seed ^ 0xC8u, x0, y0, z0);
        if (vein % 100 < (y0 < 32 ? 60u : 9u)) for (int n = 0; n <= int(vein >> 8 & 0xFF) % 3; ++n) {
            const int i = 2 + int(vein >> 16 & 0xF) % 11 + (n & 1), j = 2 + int(vein >> 20 & 0xF) % 11, k = 2 + int(vein >> 24 & 0xF) % 11 + (n >> 1);
            const auto is_rock = [&](int a, int b, int c) { return blocks[c][a][b] == NETHER_ROCK || blocks[c][a][b] == ANCIENT_DEBRIS; };
            if (is_rock(i, j, k) && is_rock(i - 1, j, k) && is_rock(i + 1, j, k) && is_rock(i, j - 1, k) && is_rock(i, j + 1, k) && is_rock(i, j, k - 1) && is_rock(i, j, k + 1))
                blocks[k][i][j] = ANCIENT_DEBRIS;
        }
        // Magma glows here and there where the ground meets the lava. A lump can lie on
        // both sides of the surface, so the cubes above and below it find the same one.
        if (y0 + SIZE != NETHER_LAVA && y0 != NETHER_LAVA) return;
        const uint32_t roll = hash_cell(seed ^ 0xC7u, x0, z0);
        const int i = 4 + int(roll >> 4) % 3 * 4, k = 4 + int(roll >> 8) % 3 * 4;
        const NetherBits &rock = square.rock[column(i, k)];
        int top = NETHER_LAVA + 1;
        while (top >= NETHER_LAVA - 1 && (!rock.at(top) || rock.at(top + 1))) --top;
        if (top >= NETHER_LAVA - 1) add_lump(roll, i, top - 1 - y0, k, 3, MAGMA);
    }

    // Where two features meet, the stronger block stays.
    static constexpr int strength(uint16_t block) {
        switch (block) {
            case AIR: return 0;
            case WEEPING_VINES: return 1;
            case CRIMSON_CAP: case WARPED_CAP: return 2;
            case FUNGUS_LIGHT: return 3;
            case BONE: return 4;
            case CRIMSON_STEM: case WARPED_STEM: case BASALT: return 5;
            default: return 9; // The ground, the ceilings and glowstone.
        }
    }
    void add_features() {
        for (int sz = -1; sz <= 1; ++sz) for (int sx = -1; sx <= 1; ++sx) for (const NetherFeature &f : squares.around(x0 + sx * SIZE, z0 + sz * SIZE).features) {
            constexpr int reach = NETHER_FEATURE_REACH;
            if (f.x + reach < x0 || f.z + reach < z0 || f.x - reach >= x0 + SIZE || f.z - reach >= z0 + SIZE || f.y + f.height < y0 || f.y - 10 >= y0 + SIZE) continue;
            build_nether_feature(f, [&](int dx, int dy, int dz, uint16_t block) {
                const int i = f.x + dx - x0, j = f.y + dy - y0, k = f.z + dz - z0;
                if (i < 0 || j < 0 || k < 0 || i >= SIZE || j >= SIZE || k >= SIZE) return;
                uint16_t &cell = blocks[k][i][j];
                // The surface of the rock counts as rock even where it is basalt.
                if (strength(block) > strength(cell) && !square.rock[column(i, k)].at(y0 + j)) cell = block;
            });
        }
    }

    // What grows on the ground and hangs from the ceilings of one column.
    void add_plants(int i, int k) {
        const int at = column(i, k), x = x0 + i, z = z0 + k;
        const uint64_t rock = square.rock[at].from(y0 - SIZE);
        const uint32_t roll = hash_cell(seed ^ 0xD9u, x, z);
        const Biome b = Biome(square.biome[at]);
        uint16_t *cell = blocks[k][i];
        if (y0 >= NETHER_LAVA) {
            const int tall = b == WARPED_FOREST && square.patch[at] < -900 && (roll & 7) == 0 ? 1 + int(roll >> 3 & 15) % 9 : 0;
            for (uint64_t floors = rock & ~(rock >> 1) & 0x7FFFFFFF; floors != 0; floors &= floors - 1) {
                int bit = 0;
                while ((floors >> bit & 1) == 0) ++bit;
                const int y = y0 - SIZE + bit; // The top block of the ground.
                if (y < NETHER_LAVA - 1) continue;
                if (tall > 0) {
                    for (int n = 1; n <= tall && (rock >> (bit + n) & 1) == 0; ++n)
                        if (y + n >= y0 && y + n < y0 + SIZE && cell[y + n - y0] == AIR) cell[y + n - y0] = TWISTING_VINES;
                } else if (y + 1 >= y0 && y + 1 < y0 + SIZE && cell[y + 1 - y0] == AIR) cell[y + 1 - y0] = plant_on(ground(i, k, y), b, mix_bits(roll + uint32_t(y)), at);
            }
        }
        if (b != CRIMSON_FOREST || y0 < NETHER_LAVA) return;
        // Vines hang from the ceilings, longest where there is most wart.
        const int thick = square.other_patch[at];
        if (thick < 700 || int(roll >> 8 & 0xFF) > 16 + thick / 80) return;
        const int bulge = thick > 900 ? int(roll >> 16 & 7) % 3 : 0, length = bulge + 1 + int(roll >> 20 & 0xFF) % (2 + thick / 260);
        for (uint64_t ceilings = rock & ~(rock << 1) & ~uint64_t(0x1FFFF); ceilings != 0; ceilings &= ceilings - 1) {
            int bit = SIZE;
            while ((ceilings >> bit & 1) == 0) ++bit;
            if (bit > 2 * SIZE + length) break;
            for (int n = 1; n <= length && (rock >> (bit - n) & 1) == 0; ++n) {
                const int j = bit - n - SIZE;
                if (y0 + j < NETHER_LAVA + 2) break;
                if (j >= 0 && j < SIZE && cell[j] == AIR) cell[j] = n <= bulge ? CRIMSON_CAP : WEEPING_VINES;
            }
        }
    }
    uint16_t plant_on(uint16_t soil, Biome b, uint32_t roll, int at) const {
        const uint32_t dice = roll % 1000;
        const int a = square.patch[at];
        switch (soil) {
            case CRIMSON_TURF: return dice < 230 ? CRIMSON_ROOTS : dice < 262 ? CRIMSON_FUNGUS : dice < 265 ? WARPED_FUNGUS : dice < 267 ? FIRE : AIR;
            case WARPED_TURF: return a > 300 && dice < 330 ? NETHER_SPROUTS : dice < 190 ? WARPED_ROOTS : dice < 225 ? WARPED_FUNGUS : dice < 228 ? CRIMSON_ROOTS : AIR;
            case SOUL_SAND: case SOUL_SOIL: return b == SOUL_SAND_VALLEY && square.other_patch[at] < -900 && dice < 60 ? SOUL_FIRE : AIR;
            case NETHER_ROCK:
                if (b != NETHER_WASTES) return AIR;
                return a < -1100 && dice < 90 ? FIRE : dice > 996 ? BROWN_MUSHROOM : dice > 994 ? RED_MUSHROOM : AIR;
            default: return AIR;
        }
    }

    // Four ragged layers at the bottom and at the top. The outermost has no gaps.
    void add_bedrock() {
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) for (uint32_t j = 0; j < 4; ++j) {
            const int y = y0 == NETHER_BOTTOM ? NETHER_BOTTOM + int(j) : NETHER_TOP - 1 - int(j);
            if (hash_cell(seed ^ 0xC9u, x0 + i, y, z0 + k) >> 30 >= j) blocks[k][i][y - y0] = BEDROCK;
        }
    }
};

// Calls set(x, y, z, block) for everything but air in a box, relative to its corner.
template <class Set>
void build_nether_box(NetherSquares &squares, int x, int y, int z, int size_x, int size_y, int size_z, Set set) {
    constexpr int S = NetherCube::SIZE;
    const int bottom = std::max(y, NETHER_BOTTOM), top = std::min(y + size_y, NETHER_TOP);
    if (bottom >= top) return;
    for (int cz = floor_div(z, S) * S; cz < z + size_z; cz += S) for (int cx = floor_div(x, S) * S; cx < x + size_x; cx += S)
        for (int cy = floor_div(bottom, S) * S; cy < top; cy += S) {
            const NetherCube cube(squares, cx, cy, cz);
            for (int k = std::max(z, cz); k < std::min(z + size_z, cz + S); ++k) for (int i = std::max(x, cx); i < std::min(x + size_x, cx + S); ++i)
                for (int j = std::max(bottom, cy); j < std::min(top, cy + S); ++j)
                    if (const uint16_t block = cube.at(i, j, k)) set(i - x, j - y, k - z, block);
        }
}

// A square of the Nether, divided into patches of ground that can be walked without
// digging or building.
class NetherGround {
public:
    static constexpr int SIDE = 64;

    NetherGround(NetherSquares &squares, int x, int z) : x0(x), z0(z), blocks(size_t(SIDE) * SIDE * NETHER_TOP, AIR), patch_of(blocks.size(), 0), patches(1) {
        build_nether_box(squares, x0, 0, z0, SIDE, NETHER_TOP, SIDE, [&](int i, int j, int k, uint16_t block) { blocks[cell(i, j, k)] = block; });
        for (int k = 0; k < SIDE; ++k) for (int i = 0; i < SIDE; ++i) for (int j = LOWEST; j <= HIGHEST; ++j)
            if (patch_of[cell(i, j, k)] == 0 && stands(i, j, k)) add_patch(cell(i, j, k));
    }
    // Firm, level ground three blocks wide, away from the lava, as close to a column as
    // there is any. A good place is roomy, with ways out on most sides. allowed(x, z)
    // says where to look.
    template <class Allowed>
    Place nearest_to(int x, int z, bool good, int room, Allowed allowed) const {
        Place found;
        int least = INT32_MAX;
        for (int k = 1; k < SIDE - 1; ++k) for (int i = 1; i < SIDE - 1; ++i) {
            const int dx = x0 + i - x, dz = z0 + k - z, away = dx * dx + dz * dz;
            if (away >= least) continue;
            for (int j = LOWEST; j <= HIGHEST; ++j) {
                const Patch &patch = patches[size_t(patch_of[cell(i, j, k)])];
                if (patch.size < (good ? 600 : 60) || (good && patch.ways_out() < 3) || !has_room(i, j, k, good ? room : 3) || !allowed(x0 + i, z0 + k)) continue;
                least = away;
                found = { x0 + i, j, z0 + k, true };
                break;
            }
        }
        return found;
    }

private:
    static constexpr int LOWEST = NETHER_LAVA + 1, HIGHEST = NETHER_TOP - 16;
    struct Patch {
        int size = 0;
        bool out[4]{}; // The sides of the square it reaches.
        int ways_out() const { return out[0] + out[1] + out[2] + out[3]; }
    };
    const int x0, z0;
    std::vector<uint16_t> blocks;
    std::vector<int> patch_of; // For every block. Zero is no patch.
    std::vector<Patch> patches;

    static size_t cell(int i, int j, int k) { return size_t(k * SIDE + i) * NETHER_TOP + size_t(j); }
    // What one walks through unharmed.
    static bool is_free(uint16_t block) { return !is_solid(block) && !is_lava(block) && block != FIRE && block != SOUL_FIRE; }
    bool stands(int i, int j, int k) const {
        if (i < 0 || k < 0 || i >= SIDE || k >= SIDE || j < LOWEST || j > HIGHEST) return false;
        const uint16_t *here = &blocks[cell(i, j, k)];
        return is_free(here[0]) && is_free(here[1]) && is_solid(here[-1]) && here[-1] != MAGMA;
    }
    void add_patch(size_t first) {
        Patch patch;
        std::vector<size_t> next{ first };
        patch_of[first] = int(patches.size());
        for (size_t n = 0; n < next.size(); ++n) {
            const int y = int(next[n] % NETHER_TOP), x = int(next[n] / NETHER_TOP) % SIDE, z = int(next[n] / NETHER_TOP) / SIDE;
            patch.out[0] |= x == 0;
            patch.out[1] |= x == SIDE - 1;
            patch.out[2] |= z == 0;
            patch.out[3] |= z == SIDE - 1;
            for (int way = 0; way < 4; ++way) for (int up = -1; up <= 1; ++up) {
                const int a = x + (way == 0) - (way == 1), b = y + up, c = z + (way == 2) - (way == 3);
                if (!stands(a, b, c) || patch_of[cell(a, b, c)] != 0) continue;
                // A step takes one more free block above its lower side.
                if (up != 0 && !is_free(blocks[up > 0 ? cell(x, y + 2, z) : cell(a, b + 2, c)])) continue;
                patch_of[cell(a, b, c)] = int(patches.size());
                next.push_back(cell(a, b, c));
            }
        }
        patch.size = int(next.size());
        patches.push_back(patch);
    }
    bool has_room(int i, int j, int k, int height) const {
        for (int c = k - 1; c <= k + 1; ++c) for (int a = i - 1; a <= i + 1; ++a) {
            if (!stands(a, j, c)) return false;
            for (int b = j; b < j + height; ++b) if (!is_free(blocks[cell(a, b, c)])) return false;
        }
        if (blocks[cell(i, j, k)] != AIR) return false;
        if (j > NETHER_LAVA + 8) return true;
        for (int c = std::max(k - 4, 0); c <= std::min(k + 4, SIDE - 1); ++c)
            for (int a = std::max(i - 4, 0); a <= std::min(i + 4, SIDE - 1); ++a)
                if (is_lava(blocks[cell(a, NETHER_LAVA - 1, c)])) return false;
        return true;
    }
};

// Where to arrive in the Nether, as close to a place as possible: from there one
// can walk on, nearly always for many hundred blocks.
inline Place nether_spawn(uint32_t seed, int near_x, int near_z) {
    constexpr int S = NetherGround::SIDE;
    near_x = std::clamp(near_x, S / 2 - NETHER_RADIUS, NETHER_RADIUS - S / 2);
    near_z = std::clamp(near_z, S / 2 - NETHER_RADIUS, NETHER_RADIUS - S / 2);
    NetherSquares squares(seed);
    Place second_best;
    for (int ring = 0; ring <= 8; ++ring) {
        for (int row = -ring; row <= ring; ++row) for (int step = -ring; step <= ring; step += std::abs(row) == ring ? 1 : 2 * ring) {
            const int x = near_x + S * step - S / 2, z = near_z + S * row - S / 2;
            if (std::min(x, z) < -NETHER_RADIUS || std::max(x, z) + S > NETHER_RADIUS) continue;
            const NetherGround ground(squares, x, z);
            const auto anywhere = [](int, int) { return true; };
            const Place best = ground.nearest_to(near_x, near_z, true, 12, anywhere);
            if (best.found) return best;
            if (!second_best.found) second_best = ground.nearest_to(near_x, near_z, false, 3, anywhere);
        }
        if (ring > 0 && second_best.found) return second_best;
    }
    return {};
}
// Where to arrive in the nearest patch of a biome, some way from its border.
inline Place find_nether_biome(uint32_t seed, Biome wanted, int near_x, int near_z) {
    constexpr int step = 32, last = NETHER_RADIUS - NetherGround::SIDE, half = NetherGround::SIDE / 2;
    constexpr int64_t well_inside = 7000;
    const auto fits = [&](int x, int z) {
        const NetherChoice c = nether_choice(seed, x, z);
        return c.biome == wanted && c.inside >= well_inside;
    };
    NetherSquares squares(seed);
    int looked = 0;
    for (int ring = 0; ring <= 2 * NETHER_RADIUS / step; ++ring) for (int row = -ring; row <= ring; ++row)
        for (int column = -ring; column <= ring; column += std::abs(row) == ring ? 1 : 2 * ring) {
            const int x = near_x + step * column, z = near_z + step * row;
            if (std::abs(x) > last || std::abs(z) > last || !fits(x, z)) continue;
            const NetherGround ground(squares, x - half, z - half);
            // The forests and the deltas have less room than the open valleys.
            for (const bool good : { true, false }) if (const Place p = ground.nearest_to(x, z, good, 4, fits); p.found) return p;
            if (++looked > 60) return {};
        }
    return {};
}
} // namespace cairn
