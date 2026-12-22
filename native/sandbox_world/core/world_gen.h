#pragma once
#include <algorithm>
#include <cstdint>

namespace cairn {
// World generator, version 1. The same seed must build the same blocks on every
// machine, so everything here is integer arithmetic. Existing worlds depend on
// these constants: a change to any of them needs a new version number.
constexpr int GENERATOR_VERSION = 1;

enum Block : uint16_t { AIR = 0, STONE = 1, TURF = 2, SOIL = 3, BLOCK_COUNT = 4 };

constexpr int WORLD_BOTTOM = -64;
constexpr int WORLD_TOP = 192;
constexpr int WORLD_RADIUS = 8192; // X and Z run from -8192 to 8191.

inline int floor_div(int n, int d) { return n / d - (n % d < 0); }

inline uint32_t hash_cell(uint32_t seed, int x, int z) {
    uint32_t h = seed ^ (uint32_t(x) * 0x9E3779B1u) ^ (uint32_t(z) * 0x85EBCA77u);
    h ^= h >> 15; h *= 0x2C1B3C6Du;
    h ^= h >> 12; h *= 0x297A2D39u;
    return h ^ (h >> 15);
}

// Smooth value noise from 0 to 65535. One block along X or Z changes it by at
// most 1.5 / period of the full range.
inline int64_t smooth_noise(uint32_t seed, int x, int z, int period) {
    const int cx = floor_div(x, period), cz = floor_div(z, period);
    const auto fade = [period](int64_t t) {
        return (65536 * (3 * t * t * period - 2 * t * t * t)) / (int64_t(period) * period * period);
    };
    const auto corner = [&](int i, int j) { return int64_t(hash_cell(seed, cx + i, cz + j) >> 16); };
    const int64_t wx = fade(x - cx * period), wz = fade(z - cz * period);
    const int64_t near_row = (corner(0, 0) * (65536 - wx) + corner(1, 0) * wx) / 65536;
    const int64_t far_row = (corner(0, 1) * (65536 - wx) + corner(1, 1) * wx) / 65536;
    return (near_row * (65536 - wz) + far_row * wz) / 65536;
}
// The same noise on a grid turned by a 3-4-5 triangle, so that layers do not all
// line up with the axes. One block changes it by at most 2.1 / period.
inline int64_t turned_noise(uint32_t seed, int x, int z, int period) {
    return smooth_noise(seed, 4 * x + 3 * z, 4 * z - 3 * x, 5 * period);
}

constexpr int CAVE_LAYERS = 3;
// Everything the generator knows about one X/Z column.
struct Column {
    int height = 0;         // First air block above the untouched ground.
    int soil = 0;           // Soil thickness, including turf. Zero is bare stone.
    int cave_floor[CAVE_LAYERS]{};
    int cave_top[CAVE_LAYERS]{};  // Equal to the floor where there is no cave.
    int ground = 0;         // Where the player stands: below height in a cave mouth.
};

inline Column world_column(uint32_t seed, int x, int z) {
    Column c;
    // Each layer climbs at most its amplitude times the slope above: 40 * 1.5 / 128
    // + 14 * 2.1 / 64 + 1.5 / 24 = 0.99. Below one, neighbouring columns never
    // differ by more than one block, so every hillside can be walked. The offsets
    // keep the layers' flat spots apart; they would otherwise meet at the centre.
    c.height = 42 + int((40 * smooth_noise(seed ^ 0x51u, x + 71, z + 37, 128) +
            14 * turned_noise(seed ^ 0x52u, x + 23, z + 9, 64) + smooth_noise(seed ^ 0x53u, x + 5, z + 11, 24)) / 65536);
    const bool bare = 3 * turned_noise(seed ^ 0x54u, x + 17, z + 31, 44) + smooth_noise(seed ^ 0x56u, x + 3, z + 7, 13) > 200000;
    c.soil = bare ? 0 : 3 + int(2 * smooth_noise(seed ^ 0x55u, x + 9, z + 2, 16) / 65536);
    c.ground = c.height;
    // Three stacked cave networks. A tunnel follows a contour line of smooth
    // noise, and its floor obeys the same one-block rule as the surface.
    constexpr int base[CAVE_LAYERS] = { 30, -4, -52 };
    for (int i = 0; i < CAVE_LAYERS; ++i) {
        const uint32_t s = seed ^ (0x100u * uint32_t(i + 1));
        c.cave_floor[i] = base[i] + int((44 * smooth_noise(s ^ 1u, x + 29, z + 53, 96) + 6 * smooth_noise(s ^ 2u, x + 13, z + 5, 32)) / 65536);
        c.cave_top[i] = c.cave_floor[i];
        const int64_t line = (3 * smooth_noise(s ^ 3u, x + 31, z + 19, 72) + smooth_noise(s ^ 4u, x + 11, z + 15, 28)) / 4;
        const int64_t away = line > 32768 ? line - 32768 : 32768 - line;
        constexpr int64_t half_width = 1900;
        if (away >= half_width || c.cave_floor[i] >= c.ground) continue;
        c.cave_top[i] = c.cave_floor[i] + 3 + int((half_width - away) * 4 / half_width);
        // A roof thinner than two blocks is left open, which makes a cave mouth.
        if (c.cave_top[i] > c.ground - 2) c.ground = c.cave_floor[i];
    }
    return c;
}

inline uint16_t column_block(const Column &c, int y) {
    if (y < WORLD_BOTTOM || y >= WORLD_TOP || y >= c.ground) return AIR;
    for (int i = 0; i < CAVE_LAYERS; ++i) if (y >= c.cave_floor[i] && y < c.cave_top[i]) return AIR;
    if (y >= c.height - c.soil) return y == c.height - 1 ? TURF : SOIL;
    return STONE;
}
inline uint16_t world_block(uint32_t seed, int x, int y, int z) {
    return column_block(world_column(seed, x, z), y);
}

// The nearest level, grassy five-block square to the world's centre.
struct Spawn { int x = 0, y = 0, z = 0; bool found = false; };
inline Spawn world_spawn(uint32_t seed) {
    for (int ring = 0; ring <= 256; ++ring) for (int z = -ring; z <= ring; ++z)
            for (int x = -ring; x <= ring; x += (z == -ring || z == ring || ring == 0) ? 1 : 2 * ring) {
        const Column here = world_column(seed, x, z);
        bool level = true;
        for (int j = -2; j <= 2 && level; ++j) for (int i = -2; i <= 2 && level; ++i) {
            const Column c = world_column(seed, x + i, z + j);
            level = c.soil > 0 && c.ground == c.height && c.height == here.height;
        }
        if (level) return { x, here.height, z, true };
    }
    return {};
}

// A checksum over sample chunks from three seeds, both sides of zero and the far
// corners. Tests compare it on Linux and Windows against the value below.
inline uint64_t world_fingerprint() {
    uint64_t hash = 0xCBF29CE484222325u;
    static constexpr int corner[][2] = { { 0, 0 }, { -48, -16 }, { 4096, -4099 }, { WORLD_RADIUS - 32, -WORLD_RADIUS }, { -WORLD_RADIUS, WORLD_RADIUS - 32 } };
    for (const uint32_t seed : { 1u, 20261221u, 0xFFFFFFFFu }) for (const auto &at : corner)
        for (int z = 0; z < 32; ++z) for (int x = 0; x < 32; ++x) {
            const Column c = world_column(seed, at[0] + x, at[1] + z);
            for (int y = WORLD_BOTTOM; y < 128; ++y) hash = (hash ^ column_block(c, y)) * 0x100000001B3u;
        }
    return hash;
}
constexpr uint64_t REFERENCE_FINGERPRINT = 0x7a0fee5ca31b8353u;
} // namespace cairn
