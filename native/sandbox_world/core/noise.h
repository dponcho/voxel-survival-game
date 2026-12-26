#pragma once
#include <cstdint>

namespace cairn {
// Random numbers and smooth noise. The same seed must build the same blocks on
// every machine, so everything here is integer arithmetic. 65536 stands for one.
constexpr int64_t ONE = 65536;

inline int floor_div(int n, int d) { return n / d - (n % d < 0); }

inline uint32_t mix_bits(uint32_t h) {
    h ^= h >> 15; h *= 0x2C1B3C6Du;
    h ^= h >> 12; h *= 0x297A2D39u;
    return h ^ (h >> 15);
}
inline uint32_t hash_cell(uint32_t seed, int x, int z) {
    return mix_bits(seed ^ (uint32_t(x) * 0x9E3779B1u) ^ (uint32_t(z) * 0x85EBCA77u));
}
inline uint32_t hash_cell(uint32_t seed, int x, int y, int z) {
    return mix_bits(hash_cell(seed, x, z) ^ (uint32_t(y) * 0xC2B2AE3Du));
}

// 6t^5 - 15t^4 + 10t^3 for t from 0 to ONE.
inline int64_t fade(int64_t t) {
    const int64_t inner = (t * (6 * t - 15 * ONE) >> 16) + 10 * ONE;
    return ((t * t >> 16) * t >> 16) * inner >> 16;
}
inline int64_t lerp(int64_t a, int64_t b, int64_t t) { return a + ((b - a) * t >> 16); }
// How far a place lies within a period, from 0 to below ONE. Dividing 64 bits takes the
// processors of older laptops three times as long as this, and all of the land is made of it.
inline int64_t share_of(int within, int period) { return int64_t((uint32_t(within) << 16) / uint32_t(period)); }

// Smooth gradient noise: hills and hollows about half a period wide, zero on
// average. Values stay within -ONE and ONE, and are mostly within half of that.
inline int64_t noise2(uint32_t seed, int x, int z, int period) {
    // Sixteen directions, as unit vectors.
    static constexpr int32_t gx[16] = { 65536, 60547, 46341, 25080, 0, -25080, -46341, -60547, -65536, -60547, -46341, -25080, 0, 25080, 46341, 60547 };
    const int cx = floor_div(x, period), cz = floor_div(z, period);
    const int64_t fx = share_of(x - cx * period, period), fz = share_of(z - cz * period, period);
    const auto corner = [&](int i, int j) {
        const uint32_t h = hash_cell(seed, cx + i, cz + j) >> 28;
        return (gx[h] * (fx - i * ONE) + gx[(h + 12) & 15] * (fz - j * ONE)) >> 16;
    };
    const int64_t u = fade(fx), v = fade(fz);
    const int64_t n = lerp(lerp(corner(0, 0), corner(1, 0), u), lerp(corner(0, 1), corner(1, 1), u), v);
    return n * 92682 >> 16; // The largest possible value is the square root of a half.
}

// The same in three dimensions, with its own period for height.
inline int64_t noise3(uint32_t seed, int x, int y, int z, int period, int period_y) {
    const int cx = floor_div(x, period), cy = floor_div(y, period_y), cz = floor_div(z, period);
    const int64_t fx = share_of(x - cx * period, period), fy = share_of(y - cy * period_y, period_y), fz = share_of(z - cz * period, period);
    // Twelve directions, towards the middles of a cube's edges.
    const auto corner = [&](int i, int j, int k) {
        const uint32_t h = (hash_cell(seed, cx + i, cy + j, cz + k) >> 16) * 12 >> 16;
        const int64_t a = fx - i * ONE, b = fy - j * ONE, c = fz - k * ONE;
        const int64_t first = h < 8 ? a : b, second = h < 4 ? b : c;
        return ((h & 1) ? -first : first) + ((h & 2) ? -second : second);
    };
    const int64_t u = fade(fx), v = fade(fy), w = fade(fz);
    const int64_t low = lerp(lerp(corner(0, 0, 0), corner(1, 0, 0), u), lerp(corner(0, 0, 1), corner(1, 0, 1), u), w);
    const int64_t high = lerp(lerp(corner(0, 1, 0), corner(1, 1, 0), u), lerp(corner(0, 1, 1), corner(1, 1, 1), u), w);
    return lerp(low, high, v);
}
} // namespace cairn
