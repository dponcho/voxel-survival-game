#pragma once
#include "biomes.h"
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace cairn {
// The Nether of Java Edition 1.8: one closed cavern world over a sea of lava.
// Its rock is a density on a grid of points four blocks apart, and lies wherever
// the density between those points is above zero. Everything is worked out one
// 16-block cube at a time from the seed and world coordinates alone, so the same
// blocks come out however the world is cut into boxes.
constexpr int NETHER_BOTTOM = 0, NETHER_TOP = 128;
constexpr int NETHER_LAVA = 32;     // Lava fills the hollows below this height.
constexpr int NETHER_RADIUS = 8192; // X and Z run from -8192 to 8191.

// The only place that chooses a biome. Those of 1.16 will be added here.
inline Biome nether_biome(uint32_t seed, int x, int z) {
    (void)seed; (void)x; (void)z;
    return NETHER_WASTES;
}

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
};
constexpr int NETHER_LEDGES_APART = 30, NETHER_PILLAR_CELL = 72, NETHER_PILLAR_REACH = 30;

inline NetherColumn nether_column(uint32_t seed, int x, int z) {
    constexpr int U = NETHER_UNIT;
    NetherColumn c;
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

// One 16-block cube, always worked out as a whole.
class NetherChunk {
public:
    static constexpr int SIZE = 16, STEP = 4, POINTS = SIZE / STEP + 1;
    using Columns = NetherColumn[POINTS][POINTS]; // Z, then X.
    static void find_columns(uint32_t seed, int x, int z, Columns &columns) {
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i)
            columns[k][i] = nether_column(seed, x + STEP * i, z + STEP * k);
    }

    NetherChunk(uint32_t world_seed, const Columns &around, int x, int y, int z) : seed(world_seed), columns(around), x0(x), y0(y), z0(z) {
        add_rock(POINTS);
        add_teeth();
        constexpr uint32_t inside = 0x1FFFF; // This chunk and the layer above it.
        uint32_t any = 0, all = inside;
        const uint16_t open = y0 < NETHER_LAVA ? LAVA : AIR;
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
            const uint32_t bits = rock[k][i];
            any |= bits & inside;
            all &= bits;
            for (int j = 0; j < SIZE; ++j) blocks[k][i][j] = bits >> j & 1 ? uint16_t(NETHER_ROCK) : open;
            if (y0 + SIZE == NETHER_LAVA && (bits >> (SIZE - 1) & 3) == 0) blocks[k][i][SIZE - 1] = LAVA_TOP;
        }
        if (any == 0) return; // Open from side to side, with no ceiling right above.
        if (all != inside) {
            add_patches();
            add_glowstone();
        }
        add_ores();
        if (y0 == NETHER_BOTTOM || y0 + SIZE == NETHER_TOP) add_bedrock();
    }
    uint16_t at(int x, int y, int z) const { return blocks[z - z0][x - x0][y - y0]; }

private:
    const uint32_t seed;
    const Columns &columns;
    const int x0, y0, z0;
    static constexpr int TOOTH = 11, MOST_LAYERS = POINTS + 3; // The longest tooth of rock, and the layers of points it takes.
    int points[POINTS][POINTS][MOST_LAYERS]; // Z, then X, then Y.
    int layers = 0;                          // Layers of points already worked out.
    uint32_t rock[SIZE][SIZE]{};             // Z, then X. One bit for each block, from the chunk's floor up to 12 above its top.
    uint16_t blocks[SIZE][SIZE][SIZE];       // Z, then X, then Y.

    // Fills in the rock up to a layer of points and including it.
    void add_rock(int to) {
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) for (int j = layers; j < to; ++j)
            points[k][i][j] = nether_density(seed, columns[k][i], x0 + STEP * i, y0 + STEP * j, z0 + STEP * k);
        for (int k = 0; k < POINTS - 1; ++k) for (int i = 0; i < POINTS - 1; ++i) for (int j = std::max(0, layers - 1); j < to; ++j) {
            const int *corner[4] = { &points[k][i][j], &points[k][i + 1][j], &points[k + 1][i][j], &points[k + 1][i + 1][j] };
            const int up = j == to - 1 ? 0 : 1; // Nothing is known above the last layer: only its own blocks count.
            int solid = 0;
            for (const int *c : corner) solid += (c[0] > 0) + (c[up] > 0);
            if (solid == 0) continue;
            for (int n = 0; n < STEP * STEP; ++n) {
                const int u = n % STEP, v = n / STEP;
                uint32_t bits = up ? 15 : 1;
                if (solid < 8) {
                    const auto level = [&](int layer) {
                        return (corner[0][layer] * (STEP - u) + corner[1][layer] * u) * (STEP - v) + (corner[2][layer] * (STEP - u) + corner[3][layer] * u) * v;
                    };
                    const int low = level(0), high = level(up);
                    bits = low > 0;
                    if (up) for (int s = 1; s < STEP; ++s) bits |= uint32_t(low * (STEP - s) + high * s > 0) << s;
                }
                rock[STEP * k + v][STEP * i + u] |= bits << (STEP * j);
            }
        }
        layers = to;
    }

    // Teeth of rock hang from the ceilings in clusters.
    void add_teeth() {
        if (y0 < NETHER_LAVA) return;
        constexpr int cell = 6, reach = 3;
        int length[SIZE][SIZE]{};
        bool found = false;
        const int first_x = floor_div(x0 - reach, cell), first_z = floor_div(z0 - reach, cell);
        for (int cz = first_z; cz * cell < z0 + SIZE + reach; ++cz) for (int cx = first_x; cx * cell < x0 + SIZE + reach; ++cx) {
            const uint32_t roll = hash_cell(seed ^ 0xCAu, cx, cz);
            const int x = cx * cell + int(roll % cell), z = cz * cell + int(roll / cell % cell);
            const int64_t crowded = noise2(seed ^ 0xCBu, x + 3, z + 21, 52);
            if (crowded < ONE / 8 || int64_t(roll >> 16) > crowded * 3 / 2) continue;
            const int wide = 1 + int(roll >> 10 & 1) + ((roll >> 11 & 3) == 0), deep = 3 + 2 * wide + int(roll >> 13 & 7) % 5;
            for (int k = std::max(z - wide, z0); k <= std::min(z + wide, z0 + SIZE - 1); ++k)
                for (int i = std::max(x - wide, x0); i <= std::min(x + wide, x0 + SIZE - 1); ++i) {
                    const int away = (i - x) * (i - x) + (k - z) * (k - z);
                    const int here = deep - deep * away / (wide * wide + 1) - int(hash_cell(roll, i, k) >> 30);
                    length[k - z0][i - x0] = std::max(length[k - z0][i - x0], std::min(here, TOOTH));
                    found = found || here > 0;
                }
        }
        if (!found) return;
        add_rock(MOST_LAYERS);
        const uint32_t room = y0 == NETHER_LAVA ? ~7u : ~0u; // Three blocks above the lava stay free.
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) for (int n = 0; n < length[k][i]; ++n)
            rock[k][i] |= rock[k][i] >> 1 & room;
    }

    // Soul sand and gravel: beaches around the lava's surface, and some soul sand higher up.
    void add_patches() {
        constexpr int beach = ONE * 28 / 100, high = ONE * 42 / 100, ragged = ONE / 10;
        int soul[POINTS][POINTS], gravel[POINTS][POINTS], most = 0;
        for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) {
            const int x = x0 + STEP * i, z = z0 + STEP * k;
            const int64_t rough = noise2(seed ^ 0xC2u, x + 29, z + 7, 15) / 4;
            soul[k][i] = int(noise2(seed ^ 0xC1u, x + 3, z + 51, 44) + rough);
            gravel[k][i] = int(noise2(seed ^ 0xC3u, x + 37, z + 19, 40) - rough);
            most = std::max({ most, soul[k][i], gravel[k][i] });
        }
        if (most + ragged < beach) return;
        if (layers == POINTS) add_rock(POINTS + 1);
        for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
            const uint32_t r = rock[k][i], skin = r & ~(r >> 1 & r >> 2 & r >> 3) & 0xFFFF; // At most three blocks below the open.
            if (skin == 0 || nether_biome(seed, x0 + i, z0 + k) != NETHER_WASTES) continue;
            const auto here = [&](const int (&grid)[POINTS][POINTS]) {
                const int u = i % STEP, v = k % STEP, *a = &grid[k / STEP][i / STEP], *b = &grid[k / STEP + 1][i / STEP];
                return ((a[0] * (STEP - u) + a[1] * u) * (STEP - v) + (b[0] * (STEP - u) + b[1] * u) * v) / (STEP * STEP);
            };
            const int edge = int(hash_cell(seed ^ 0xC0u, x0 + i, z0 + k) >> 16) * ragged / int(ONE);
            const int s = here(soul) + edge, g = here(gravel) + edge;
            for (int j = 0; j < SIZE; ++j) if (skin >> j & 1) {
                const int y = y0 + j;
                if (y >= NETHER_LAVA - 3 && y <= NETHER_LAVA + 4 && std::max(s, g) > beach) blocks[k][i][j] = s > g ? SOUL_SAND : GRAVEL;
                else if (y > NETHER_LAVA && s > high) blocks[k][i][j] = SOUL_SAND;
            }
        }
    }

    // At most one cluster of glowstone, grown block by block from a ceiling.
    void add_glowstone() {
        uint32_t roll = hash_cell(seed ^ 0xC6u, x0, y0, z0);
        if (y0 < NETHER_LAVA || roll % 100 >= 32) return;
        const int x = 4 + int(roll >> 8 & 7), z = 4 + int(roll >> 12 & 7), size = 12 + int(roll >> 20 & 31);
        int y = SIZE - 1;
        while (y >= 4 && (rock[z][x] >> y & 3) != 2) --y; // Open, with rock right above.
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
            if ((roll & 3) == 0) add_lump(roll, x, y, z, 2, QUARTZ_ORE);
        }
        // Magma glows here and there where the ground meets the lava. A lump can lie on
        // both sides of the surface, so the chunks above and below it find the same one.
        if (y0 + SIZE != NETHER_LAVA && y0 != NETHER_LAVA) return;
        const uint32_t roll = hash_cell(seed ^ 0xC7u, x0, z0);
        const int i = 1 + int(roll >> 4) % 3, k = 1 + int(roll >> 8) % 3, ground = columns[k][i].ground / NETHER_UNIT;
        if (ground >= NETHER_LAVA - 1 && ground <= NETHER_LAVA + 1) add_lump(roll, STEP * i, ground - 1 - y0, STEP * k, 3, MAGMA);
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
void build_nether_box(uint32_t seed, int x, int y, int z, int size_x, int size_y, int size_z, Set set) {
    constexpr int S = NetherChunk::SIZE;
    const int bottom = std::max(y, NETHER_BOTTOM), top = std::min(y + size_y, NETHER_TOP);
    if (bottom >= top) return;
    NetherChunk::Columns columns;
    for (int cz = floor_div(z, S) * S; cz < z + size_z; cz += S) for (int cx = floor_div(x, S) * S; cx < x + size_x; cx += S) {
        NetherChunk::find_columns(seed, cx, cz, columns);
        for (int cy = floor_div(bottom, S) * S; cy < top; cy += S) {
            const NetherChunk chunk(seed, columns, cx, cy, cz);
            for (int k = std::max(z, cz); k < std::min(z + size_z, cz + S); ++k) for (int i = std::max(x, cx); i < std::min(x + size_x, cx + S); ++i)
                for (int j = std::max(bottom, cy); j < std::min(top, cy + S); ++j)
                    if (const uint16_t block = chunk.at(i, j, k)) set(i - x, j - y, k - z, block);
        }
    }
}


// A square of the Nether, divided into patches of ground that can be walked without
// digging or building.
class NetherGround {
public:
    static constexpr int SIDE = 64;

    NetherGround(uint32_t seed, int x, int z) : x0(x), z0(z), blocks(size_t(SIDE) * SIDE * NETHER_TOP, AIR), patch_of(blocks.size(), 0), patches(1) {
        build_nether_box(seed, x0, 0, z0, SIDE, NETHER_TOP, SIDE, [&](int i, int j, int k, uint16_t block) { blocks[cell(i, j, k)] = block; });
        for (int k = 0; k < SIDE; ++k) for (int i = 0; i < SIDE; ++i) for (int j = LOWEST; j <= HIGHEST; ++j)
            if (patch_of[cell(i, j, k)] == 0 && stands(i, j, k)) add_patch(cell(i, j, k));
    }
    // Firm, level ground three blocks wide, away from the lava, as close to a column as
    // there is any. A good place is roomy, with ways out on most sides.
    Place nearest_to(int x, int z, bool good) const {
        Place found;
        int least = INT32_MAX;
        for (int k = 1; k < SIDE - 1; ++k) for (int i = 1; i < SIDE - 1; ++i) for (int j = LOWEST; j <= HIGHEST; ++j) {
            const int dx = x0 + i - x, dz = z0 + k - z, away = dx * dx + dz * dz;
            const Patch &patch = patches[size_t(patch_of[cell(i, j, k)])];
            if (away >= least || patch.size < (good ? 600 : 60) || (good && patch.ways_out() < 3)) continue;
            if (!has_room(i, j, k, good ? 12 : 3)) continue;
            least = away;
            found = { x0 + i, j, z0 + k, true };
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
    bool stands(int i, int j, int k) const {
        if (i < 0 || k < 0 || i >= SIDE || k >= SIDE || j < LOWEST || j > HIGHEST) return false;
        const uint16_t *here = &blocks[cell(i, j, k)];
        return here[0] == AIR && here[1] == AIR && is_solid(here[-1]) && here[-1] != MAGMA;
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
                if (up != 0 && blocks[up > 0 ? cell(x, y + 2, z) : cell(a, b + 2, c)] != AIR) continue;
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
            for (int b = j; b < j + height; ++b) if (blocks[cell(a, b, c)] != AIR) return false;
        }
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
    Place second_best;
    for (int ring = 0; ring <= 8; ++ring) {
        for (int row = -ring; row <= ring; ++row) for (int step = -ring; step <= ring; step += std::abs(row) == ring ? 1 : 2 * ring) {
            const int x = near_x + S * step - S / 2, z = near_z + S * row - S / 2;
            if (std::min(x, z) < -NETHER_RADIUS || std::max(x, z) + S > NETHER_RADIUS) continue;
            const NetherGround ground(seed, x, z);
            const Place best = ground.nearest_to(near_x, near_z, true);
            if (best.found) return best;
            if (!second_best.found) second_best = ground.nearest_to(near_x, near_z, false);
        }
        if (ring > 0 && second_best.found) return second_best;
    }
    return {};
}
// Where to arrive in the nearest patch of a biome.
inline Place find_nether_biome(uint32_t seed, Biome wanted, int near_x, int near_z) {
    return wanted == NETHER_WASTES ? nether_spawn(seed, near_x, near_z) : Place();
}
} // namespace cairn
