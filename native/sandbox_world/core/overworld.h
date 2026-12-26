#pragma once
#include "biomes.h"
#include "block_mesh.h"
#include "blocks.h"
#include "caves.h"
#include "features.h"
#include "light.h"
#include "geodes.h"
#include "ores.h"
#include "saved_column.h"
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <memory>
#include <vector>

namespace cairn {
constexpr int WORLD_BOTTOM = -64;
constexpr int WORLD_TOP = 320;
constexpr int WORLD_RADIUS = 8192; // X and Z run from -8192 to 8191.
constexpr int SEA = 63;            // The first level above the water.
constexpr int CAVE_BIOME_DEPTH = 12; // Below the surface.

constexpr bool is_snowy(Biome b) {
    return b == SNOWY_PLAINS || b == SNOWY_TAIGA || b == FROZEN_RIVER || b == ICE_SPIKES || b == GROVE || b == SNOWY_SLOPES || b == JAGGED_PEAKS || b == FROZEN_PEAKS || b == SNOWY_BEACH;
}

constexpr bool is_mountainous(Biome b) {
    return b == WINDSWEPT_HILLS || b == WINDSWEPT_GRAVELLY_HILLS || b == WINDSWEPT_FOREST || b == MEADOW || b == GROVE || b == SNOWY_SLOPES ||
            b == FROZEN_PEAKS || b == JAGGED_PEAKS || b == STONY_PEAKS;
}
constexpr bool is_swamp(Biome b) { return b == SWAMP || b == MANGROVE_SWAMP; }

// ---- The shape of the land ------------------------------------------------

// How high the ground lies, by how far inland it is, how worn down and how close
// to a river or a crest. Rows go from high mountains to flat lowland, columns from
// a river bed over its bank to a crest. In between, heights are blended.
inline constexpr int64_t INLAND_KNOTS[9] = { part(-1.09), part(-1.02), part(-0.5), part(-0.4), part(-0.215), part(-0.15), part(-0.05), part(0.16), part(0.46) };
inline constexpr int64_t EROSION_KNOTS[7] = { part(-0.88), part(-0.58), part(-0.3), part(-0.08), part(0.25), part(0.46), part(0.55) };
inline constexpr int64_t VALLEY_KNOTS[5] = { part(-1.0), part(-0.85), part(-0.2), part(0.45), part(1.0) };
inline constexpr int16_t SEA_HEIGHTS[5] = { 700, 330, 330, 470, 490 }; // In tenths of a block.
inline constexpr int16_t LAND_HEIGHTS[4][7][5] = {
    { { 540, 615, 670, 780, 920 }, { 540, 615, 655, 720, 820 }, { 540, 615, 648, 680, 740 }, { 540, 615, 641, 660, 690 },
            { 540, 615, 638, 650, 670 }, { 540, 615, 642, 680, 740 }, { 540, 615, 634, 640, 650 } },
    { { 570, 660, 840, 1120, 1400 }, { 560, 640, 760, 920, 1080 }, { 550, 630, 690, 760, 840 }, { 550, 630, 670, 720, 780 },
            { 550, 630, 655, 680, 720 }, { 550, 630, 672, 740, 830 }, { 600, 622, 632, 642, 655 } },
    { { 720, 800, 1080, 1500, 1900 }, { 660, 720, 920, 1200, 1480 }, { 560, 640, 800, 940, 1040 }, { 550, 634, 710, 800, 880 },
            { 550, 634, 668, 710, 760 }, { 560, 640, 712, 820, 940 }, { 600, 622, 632, 644, 660 } },
    { { 840, 940, 1260, 1720, 2220 }, { 740, 820, 1080, 1420, 1760 }, { 570, 660, 920, 1080, 1160 }, { 560, 640, 750, 880, 980 },
            { 550, 634, 680, 730, 790 }, { 570, 650, 740, 880, 1020 }, { 600, 622, 633, 645, 665 } }
};

// Finds the two knots around a value and how far it lies between them.
inline int between(const int64_t *knots, int count, int64_t value, int64_t &share) {
    if (value <= knots[0]) { share = 0; return 0; }
    if (value >= knots[count - 1]) { share = ONE; return count - 2; }
    int i = 0;
    while (value >= knots[i + 1]) ++i;
    share = (value - knots[i]) * ONE / (knots[i + 1] - knots[i]);
    return i;
}
inline int64_t clamp_share(int64_t value, int64_t zero_at, int64_t one_at) {
    return std::clamp<int64_t>((value - zero_at) * ONE / (one_at - zero_at), 0, ONE);
}

// The land at one corner of a four-block grid. Heights are in 1/256 of a block.
struct Corner {
    int32_t base;  // The ground before any detail.
    int32_t rough; // How far lumps and overhangs move it up or down.
    int32_t sharp; // The height of jagged rock on the highest crests.
};
inline Corner land_at(const Climate &climate) {
    const int64_t valley = peaks_and_valleys(climate.ridges), erosion = climate.erosion, inland = climate.continents;
    int64_t to_inland, to_erosion, to_valley;
    const int i = between(INLAND_KNOTS, 9, inland, to_inland), e = between(EROSION_KNOTS, 7, erosion, to_erosion), v = between(VALLEY_KNOTS, 5, valley, to_valley);
    const auto height = [&](int knot) -> int64_t {
        if (knot < 5) return SEA_HEIGHTS[knot] * ONE;
        const auto &land = LAND_HEIGHTS[knot - 5];
        return lerp(lerp(land[e][v] * ONE, land[e][v + 1] * ONE, to_valley), lerp(land[e + 1][v] * ONE, land[e + 1][v + 1] * ONE, to_valley), to_erosion);
    };
    int64_t base = lerp(height(i), height(i + 1), to_inland) / 10;

    // Mountains are lumpy, lowland is smooth. In a narrow belt of erosion the land is
    // torn into cliffs and overhangs, on one side of the ridge field only.
    constexpr int64_t lumps[7] = { 13, 11, 7, 5, 4, 6, 2 };
    int64_t rough = lerp(lumps[e] * ONE, lumps[e + 1] * ONE, to_erosion);
    const int64_t torn = std::min({ clamp_share(erosion, part(0.40), part(0.47)), clamp_share(erosion, part(0.60), part(0.54)),
        clamp_share(climate.ridges, 0, part(0.12)), clamp_share(inland, part(-0.02), part(0.08)), clamp_share(valley, part(-0.8), part(-0.3)) });
    rough += 30 * torn;
    base += 13 * torn;
    // Rivers keep their beds, and the sea floor and beaches stay gentle.
    rough = rough * (ONE / 4 + clamp_share(valley, part(-0.95), part(-0.55)) * 3 / 4) >> 16;
    if (inland < part(-0.05)) rough = std::min<int64_t>(rough, lerp(3 * ONE, 9 * ONE, clamp_share(inland, part(-0.15), part(-0.05))) + (inland < part(-0.3) ? 3 * ONE : 0));
    const int64_t crest = clamp_share(valley, part(0.5), ONE) * clamp_share(erosion, part(-0.36), part(-0.66)) >> 16;
    const int64_t sharp = 36 * (crest * clamp_share(inland, 0, part(0.2)) >> 16);
    return { int32_t(base >> 8), int32_t(rough >> 8), int32_t(sharp >> 8) };
}
// The noise behind lumps and overhangs, from -ONE to ONE.
inline int64_t lump_noise(uint32_t seed, int x, int y, int z) {
    const int64_t n = 100 * noise3(seed ^ 0x201u, x, y, z, 124, 76) + 55 * noise3(seed ^ 0x202u, x, y, z, 54, 38) + 28 * noise3(seed ^ 0x203u, x, y, z, 25, 20);
    return std::clamp<int64_t>(n / 90, -ONE, ONE);
}

constexpr int GRID = 4, LAYER = 8; // Lump noise is worked out this far apart and blended.

// Everything the generator knows about a 16 x 16 square of the world. Boxes of
// blocks are cut from it, so it must not depend on which box asked first.
struct Square {
    static constexpr int SIZE = 16, CORNERS = SIZE / GRID + 3, WIDE = SIZE + 2;
    int x = 0, z = 0;                  // Its first block.
    Corner corners[CORNERS * CORNERS]; // From four blocks before it to four after it.
    int lump_bottom = 0, lump_layers = 0;
    std::vector<int32_t> lumps;        // Noise per layer and corner.
    int16_t top[WIDE * WIDE];          // The highest solid block, with a border of one block around the square.
    uint8_t biome[SIZE * SIZE];
    bool mouth[SIZE * SIZE];           // A cave is open to the sky here, and its floor is the top.
    Span hollows[HOLLOWS][SIZE * SIZE];
    Span shell[SIZE * SIZE];           // A hall as it would be without its pillars.
    int8_t pond[SIZE * SIZE];          // How deep the pond on the floor of a hall is. On its shore minus one, and elsewhere zero.
    bool molten[SIZE * SIZE];          // It is a pond of lava.
    CaveClimate caves[SIZE * SIZE];
    int lowest = 0, highest = 0;       // Of all tops.
    int deep = 0;                      // Below this there is only stone, with caves in it.
    bool snowy = false;                // Snow falls on some of its columns.
    std::vector<Feature> features;
    std::vector<int16_t> canopy;       // The top of the trees over each column. Filled in when snow needs it.

    int top_at(int i, int k) const { return top[(k + 1) * WIDE + i + 1]; }
    Biome biome_at(int i, int k) const { return Biome(biome[k * SIZE + i]); }
    // How high the land is here, not counting anything smaller than a hill.
    int surface_at(int i, int k) const { return int(blend(i, k, [&](int at) { return corners[at].base; }) >> 8); }
    // The biome at a height. Caves have their own, from some way below the ground.
    Biome biome_at(int i, int y, int k) const {
        const Biome above = biome_at(i, k);
        return y < surface_at(i, k) - CAVE_BIOME_DEPTH ? caves[k * SIZE + i].at(y, above) : above;
    }
    // Blends a value of the four corners around a column.
    template <class Get>
    int64_t blend(int i, int k, Get get) const {
        const int gi = (i + GRID) / GRID, gk = (k + GRID) / GRID, u = (i + GRID) % GRID, w = (k + GRID) % GRID, at = gk * CORNERS + gi;
        return (int64_t(get(at)) * (GRID - u) * (GRID - w) + int64_t(get(at + 1)) * u * (GRID - w) +
                int64_t(get(at + CORNERS)) * (GRID - u) * w + int64_t(get(at + CORNERS + 1)) * u * w) / (GRID * GRID);
    }
};

// One column of a square: where it is solid, before caves are cut.
class Column {
public:
    Column(const Square &square, uint32_t seed, int column_i, int column_k) : s(square), i(column_i), k(column_k) {
        base = s.blend(i, k, [&](int at) { return s.corners[at].base; });
        rough = s.blend(i, k, [&](int at) { return s.corners[at].rough; });
        // Small bumps, so that steps in a slope do not follow it like lines on a map.
        base += (200 * noise2(seed ^ 0x213u, s.x + i, s.z + k, 13) >> 16);
        const int64_t sharp = s.blend(i, k, [&](int at) { return s.corners[at].sharp; });
        if (sharp > 256) {
            const auto ridge = [&](uint32_t salt, int period) { const int64_t n = noise2(seed ^ salt, s.x + i, s.z + k, period); return ONE - 3 * (n < 0 ? -n : n); };
            base += sharp * (3 * ridge(0x211u, 44) + ridge(0x212u, 17)) / 4 / ONE;
        }
        high = int((base + rough) >> 8) + 1;
        low = int((base - rough) >> 8) - 1;
    }
    bool solid(int y) {
        if (y >= high) return false;
        if (y <= low) return true;
        const int layer = floor_div(y - s.lump_bottom, LAYER);
        if (layer != known) {
            constexpr int PLANE = Square::CORNERS * Square::CORNERS;
            known = layer;
            const int32_t *n = &s.lumps[size_t(layer) * PLANE];
            under = s.blend(i, k, [&](int at) { return n[at]; });
            over = s.blend(i, k, [&](int at) { return n[at + PLANE]; });
        }
        const int up = y - s.lump_bottom - layer * LAYER;
        return (int64_t(y) << 8) < base + (rough * (under * (LAYER - up) + over * up) / LAYER >> 16);
    }
    int top() {
        int y = high - 1;
        while (!solid(y)) --y;
        return y;
    }
    int high, low; // Always open from "high" up, always solid from "low" down.

private:
    const Square &s;
    int i, k, known = -1000;
    int64_t base, rough, under = 0, over = 0;
};

// The rock pillars of eroded badlands: how many blocks they add on top.
inline int pillar_height(uint32_t seed, int x, int z) {
    const int64_t n = noise2(seed ^ 0x221u, x, z, 15) + noise2(seed ^ 0x222u, x, z, 7) / 4;
    if (n < part(0.25)) return 0;
    return int(std::clamp<int64_t>(clamp_share(n, part(0.25), part(0.45)) * 26, 0, std::max<int64_t>(14 * ONE + 10 * noise2(seed ^ 0x223u, x, z, 60), 0)) >> 16);
}
// Swamps are riddled with shallow pools. Mangroves stand in wider and deeper ones.
inline int pool_depth(uint32_t seed, Biome b, int x, int z) {
    if (!is_swamp(b)) return 0;
    const int64_t n = noise2(seed ^ 0x321u, x, z, 13);
    return b == SWAMP ? n > part(0.02) : (n > part(-0.12)) + (n > part(0.2));
}
struct Berg { int bottom = 0, top = 0; }; // Ice from the bottom up to below the top.
inline Berg iceberg_at(uint32_t seed, Biome b, int x, int z) {
    if (b != FROZEN_OCEAN && b != DEEP_FROZEN_OCEAN) return {};
    const int64_t n = noise2(seed ^ 0x231u, x, z, 46) + noise2(seed ^ 0x232u, x, z, 19) / 3;
    if (n < part(0.42)) return {};
    const int rise = int(clamp_share(n, part(0.42), part(0.8)) * (b == FROZEN_OCEAN ? 9 : 22) >> 16) + 1;
    return { SEA - 2 - 2 * rise, SEA + rise };
}
inline bool has_ice_sheet(uint32_t seed, Biome b, int x, int z) {
    return is_snowy(b) || ((b == FROZEN_OCEAN || b == DEEP_FROZEN_OCEAN) && noise2(seed ^ 0x233u, x, z, 38) + noise2(seed ^ 0x234u, x, z, 13) / 3 > part(b == FROZEN_OCEAN ? -0.12 : 0.1));
}

// ---- What covers the ground -----------------------------------------------

inline Block terracotta_band(uint32_t seed, int y) {
    const uint32_t h = hash_cell(seed ^ 0x301u, (y + int(hash_cell(seed ^ 0x302u, y >> 2, 0) & 1)) >> 1, 0) % 100;
    return h < 34 ? TERRACOTTA : h < 54 ? ORANGE_TERRACOTTA : h < 66 ? YELLOW_TERRACOTTA : h < 76 ? BROWN_TERRACOTTA : h < 88 ? RED_TERRACOTTA : h < 95 ? WHITE_TERRACOTTA : GREY_TERRACOTTA;
}
// One run of solid ground below open air or water.
struct Skin {
    Biome biome;
    int top;       // Its highest block.
    bool wet;      // Water lies on it.
    bool steep;
    int64_t patch; // Slow noise, for patches of other ground.
    uint32_t grain; // A random number of this column.
    int drift;     // How deep the snow is that one sinks into.
};
// The block "depth" blocks below the top of such a run, down to plain stone.
inline Block skin_block(uint32_t seed, const Skin &s, int y, int depth) {
    const int soil = 3 + int(s.grain >> 5 & 1);
    const auto layers = [&](Block cover, Block under) { return depth == 0 ? cover : depth <= soil ? under : STONE; };
    const auto sand = [&](Block grains, Block rock) { return depth <= soil ? grains : depth <= soil + 5 ? rock : STONE; };
    if (s.wet) {
        if (depth > soil) return s.biome == DESERT && depth < soil + 5 ? SANDSTONE : STONE;
        switch (s.biome) {
            case WARM_OCEAN: case LUKEWARM_OCEAN: case DEEP_LUKEWARM_OCEAN: case BEACH: case DESERT: return SAND;
            case BADLANDS: case WOODED_BADLANDS: case ERODED_BADLANDS: return RED_SAND;
            case SWAMP: return s.patch > part(0.2) ? CLAY : SOIL;
            case MANGROVE_SWAMP: return MUD;
            case STONY_SHORE: return s.patch > 0 ? GRAVEL : STONE;
            case OCEAN: case DEEP_OCEAN: case COLD_OCEAN: case DEEP_COLD_OCEAN: case FROZEN_OCEAN: case DEEP_FROZEN_OCEAN:
                return s.patch > part(0.3) ? SAND : s.patch < part(-0.42) ? SOIL : GRAVEL;
            default: return s.patch > part(0.36) ? CLAY : s.patch > part(-0.12) ? SAND : s.patch > part(-0.35) ? GRAVEL : SOIL;
        }
    }
    switch (s.biome) {
        case DESERT: return sand(SAND, SANDSTONE);
        case BEACH: case WARM_OCEAN: case LUKEWARM_OCEAN: case OCEAN: case SNOWY_BEACH: return sand(SAND, SANDSTONE);
        case STONY_SHORE: return s.patch > part(0.3) && depth <= soil ? GRAVEL : STONE;
        case BADLANDS: case ERODED_BADLANDS: case WOODED_BADLANDS: {
            if (s.biome == WOODED_BADLANDS && s.top > 84 && !s.steep && depth <= soil)
                return depth > 0 ? COARSE_SOIL : s.patch > part(-0.1) ? TURF : COARSE_SOIL;
            if (s.top < 72 + int(s.patch * 6 >> 16) && !s.steep && depth <= soil) return RED_SAND;
            return y < SEA - 8 ? STONE : terracotta_band(seed, y);
        }
        case MUSHROOM_FIELDS: return layers(MYCELIUM, SOIL);
        case MANGROVE_SWAMP: return layers(MUD, MUD);
        case BAMBOO_JUNGLE: return layers(s.patch > part(-0.08) ? PODZOL : TURF, SOIL);
        case SNOWY_PLAINS: case SNOWY_TAIGA: case FROZEN_RIVER: return layers(SNOWY_TURF, SOIL);
        case ICE_SPIKES: return layers(SNOW, SOIL);
        case GROVE: return s.steep && s.patch > 0 ? STONE : depth < s.drift ? POWDER_SNOW : layers(SNOW, s.patch > part(-0.2) ? SNOW : SOIL);
        case SNOWY_SLOPES: return s.steep ? STONE : depth < s.drift ? POWDER_SNOW : depth <= soil ? SNOW : STONE;
        case JAGGED_PEAKS: return s.steep ? STONE : depth <= soil ? SNOW : STONE;
        case FROZEN_PEAKS: return s.steep ? (s.patch > 0 ? PACKED_ICE : STONE) : depth <= soil ? (s.patch > part(0.25) ? PACKED_ICE : s.patch < part(-0.4) ? ICE : SNOW) : STONE;
        case STONY_PEAKS: return (y + int(s.patch * 5 >> 16)) % 11 < 2 ? CALCITE : STONE;
        case WINDSWEPT_HILLS: case WINDSWEPT_FOREST: return s.patch > part(0.3) || (s.steep && s.patch > part(-0.2)) ? STONE : layers(TURF, SOIL);
        case WINDSWEPT_GRAVELLY_HILLS: return s.patch > part(0.18) ? STONE : s.patch < part(-0.3) ? layers(TURF, SOIL) : depth <= soil ? GRAVEL : STONE;
        case WINDSWEPT_SAVANNA: return s.patch > part(0.28) ? STONE : s.patch < part(-0.2) ? layers(COARSE_SOIL, SOIL) : layers(TURF, SOIL);
        case OLD_PINE_TAIGA: case OLD_SPRUCE_TAIGA: return layers(s.patch > part(0.28) ? COARSE_SOIL : s.patch > part(-0.25) ? PODZOL : TURF, SOIL);
        default: return s.steep && s.top > 130 ? STONE : layers(TURF, SOIL);
    }
}
constexpr bool is_frozen(Biome b) { return is_snowy(b) || b == FROZEN_OCEAN || b == DEEP_FROZEN_OCEAN; }
constexpr bool feeds_plants(uint16_t block) { return block == TURF || block == SOIL || block == COARSE_SOIL || block == PODZOL || block == SNOWY_TURF || block == MYCELIUM || block == MUD; }

// ---- What grows on it -----------------------------------------------------

// Trees and other large things: in how many of 1000 cells of 4 x 4 blocks, and
// which kinds in what proportion.
struct Growth { int share; FeatureKind kinds[4]; int weights[4]; };
// Of 100 oaks and birches, how many carry a nest of bees.
constexpr int nests_in(Biome b) { return b == MEADOW ? 100 : b == PLAINS || b == SUNFLOWER_PLAINS ? 8 : b == FLOWER_FOREST ? 2 : 0; }
inline Growth growth_of(Biome b) {
    switch (b) {
        case FOREST: return { 600, { OAK, BIRCH, BIG_OAK }, { 78, 17, 5 } };
        case FLOWER_FOREST: return { 330, { OAK, BIRCH, BIG_OAK }, { 75, 20, 5 } };
        case BIRCH_FOREST: return { 580, { BIRCH }, { 1 } };
        case OLD_BIRCH_FOREST: return { 560, { TALL_BIRCH, BIRCH }, { 3, 1 } };
        case DARK_FOREST: return { 520, { DARK_OAK_TREE, OAK, BIRCH, RED_GIANT_MUSHROOM }, { 80, 9, 7, 4 } };
        case TAIGA: case SNOWY_TAIGA: return { 540, { SPRUCE, PINE }, { 2, 1 } };
        case GROVE: return { 480, { SPRUCE, PINE }, { 3, 2 } };
        case OLD_PINE_TAIGA: case OLD_SPRUCE_TAIGA: return { 330, { SPRUCE, PINE, BOULDER }, { 8, 8, 3 } };
        case JUNGLE: return { 600, { JUNGLE_TREE, JUNGLE_BUSH, BIG_OAK }, { 46, 46, 8 } };
        case SPARSE_JUNGLE: return { 110, { JUNGLE_TREE, JUNGLE_BUSH, BIG_OAK }, { 40, 50, 10 } };
        case BAMBOO_JUNGLE: return { 90, { JUNGLE_BUSH, JUNGLE_TREE, BIG_OAK }, { 70, 15, 15 } };
        case SAVANNA: case SAVANNA_PLATEAU: case WINDSWEPT_SAVANNA: return { 75, { ACACIA_TREE, OAK }, { 4, 1 } };
        case SWAMP: return { 135, { SWAMP_OAK }, { 1 } };
        case MANGROVE_SWAMP: return { 270, { TALL_MANGROVE, MANGROVE }, { 3, 1 } };
        case PLAINS: case SUNFLOWER_PLAINS: return { 5, { OAK, BIG_OAK }, { 2, 1 } };
        case MEADOW: return { 4, { BIRCH, BIG_OAK }, { 1, 1 } };
        case WINDSWEPT_HILLS: case WINDSWEPT_GRAVELLY_HILLS: return { 30, { SPRUCE, OAK }, { 2, 1 } };
        case WINDSWEPT_FOREST: return { 210, { SPRUCE, OAK }, { 2, 1 } };
        case WOODED_BADLANDS: return { 280, { OAK }, { 1 } };
        case SNOWY_PLAINS: return { 12, { SPRUCE }, { 1 } };
        case MUSHROOM_FIELDS: return { 70, { RED_GIANT_MUSHROOM, BROWN_GIANT_MUSHROOM }, { 1, 1 } };
        case DESERT: return { 80, { CACTUS_COLUMN }, { 1 } };
        case BADLANDS: case ERODED_BADLANDS: return { 45, { CACTUS_COLUMN }, { 1 } };
        case RIVER: return { 8, { OAK }, { 1 } };
        default: return { 0, {}, {} };
    }
}
// The same for the giants, in 1000 cells of 8 x 8 blocks.
inline Growth giants_of(Biome b) {
    switch (b) {
        case OLD_PINE_TAIGA: return { 480, { MEGA_PINE, MEGA_SPRUCE }, { 9, 1 } };
        case OLD_SPRUCE_TAIGA: return { 480, { MEGA_SPRUCE, MEGA_PINE }, { 9, 1 } };
        case JUNGLE: return { 420, { MEGA_JUNGLE }, { 1 } };
        case SPARSE_JUNGLE: return { 20, { MEGA_JUNGLE }, { 1 } };
        case BAMBOO_JUNGLE: return { 170, { MEGA_JUNGLE }, { 1 } };
        case ICE_SPIKES: return { 640, { ICE_SPIKE, TALL_ICE_SPIKE }, { 9, 1 } };
        default: return { 0, {}, {} };
    }
}
constexpr bool is_wide(FeatureKind k) { return k == DARK_OAK_TREE || k == MEGA_JUNGLE || k == MEGA_PINE || k == MEGA_SPRUCE; }

// Pumpkins lie in rare patches, melons in many a jungle.
constexpr bool has_melons(Biome b) { return b == JUNGLE || b == SPARSE_JUNGLE || b == BAMBOO_JUNGLE; }
inline bool has_pumpkin(uint32_t seed, Biome b, int x, int z) {
    const uint32_t field = hash_cell(seed ^ 0x406u, floor_div(x, 40), floor_div(z, 40));
    if (field % (has_melons(b) ? 5 : 22) != 0 || b == MUSHROOM_FIELDS || is_snowy(b)) return false;
    const int dx = floor_div(x, 40) * 40 + 8 + int(field >> 8) % 24 - x, dz = floor_div(z, 40) * 40 + 8 + int(field >> 16) % 24 - z;
    return dx * dx + dz * dz < 22 && hash_cell(seed ^ 0x401u, x, z) % 1000 > 860;
}
// The small plant in the cell above the ground, or AIR. Now and then it is a pumpkin or a melon.
inline Block small_plant(uint32_t seed, Biome b, Block ground, int x, int z) {
    const uint32_t h = hash_cell(seed ^ 0x401u, x, z);
    const int roll = int(h % 1000), pick = int(h >> 12 & 1023);
    const auto one_of = [&](std::initializer_list<Block> list) { return list.begin()[size_t(pick) * list.size() >> 10]; };
    if (!feeds_plants(ground)) {
        const bool dry = ground == SAND || ground == RED_SAND || ground == TERRACOTTA || ground == ORANGE_TERRACOTTA;
        return dry && (b == DESERT || b == BADLANDS || b == ERODED_BADLANDS || b == WOODED_BADLANDS) && roll < 13 ? DEAD_BUSH : AIR;
    }
    if (has_pumpkin(seed, b, x, z)) return has_melons(b) ? MELON : PUMPKIN;
    // Berry bushes grow in thickets, more of them where it does not snow.
    if (b == TAIGA || b == SNOWY_TAIGA || b == OLD_PINE_TAIGA || b == OLD_SPRUCE_TAIGA) {
        const uint32_t thicket = hash_cell(seed ^ 0x407u, floor_div(x, 48), floor_div(z, 48));
        const int dx = floor_div(x, 48) * 48 + 8 + int(thicket >> 8) % 32 - x, dz = floor_div(z, 48) * 48 + 8 + int(thicket >> 16 & 0xFF) % 32 - z;
        if (thicket % (b == TAIGA ? 3 : 12) == 0 && dx * dx + dz * dz < 40 && roll > 650) return SWEET_BERRIES;
    }
    // Flowers stand in patches of a kind.
    const int64_t patch = noise2(seed ^ 0x402u, x, z, 13);
    const uint32_t kind = hash_cell(seed ^ 0x403u, floor_div(x, 24), floor_div(z, 24));
    const auto meadow_flower = [&] {
        constexpr Block common[5] = { DANDELION, POPPY, BLUET, DAISY, CORNFLOWER }, tulips[4] = { RED_TULIP, ORANGE_TULIP, WHITE_TULIP, PINK_TULIP };
        return kind % 5 == 0 ? tulips[(pick & 3)] : common[(kind >> 8 & 3) == 3 ? pick % 5 : (kind >> 10) % 5];
    };
    switch (b) {
        case PLAINS: case SUNFLOWER_PLAINS:
            if (b == SUNFLOWER_PLAINS && roll < 45) return SUNFLOWER;
            if (patch > part(0.34) && roll < 210) return meadow_flower();
            return roll < 150 ? GRASS : roll < 162 ? TALL_GRASS : AIR;
        case MEADOW:
            if (roll < 70) return one_of({ DANDELION, POPPY, ALLIUM, BLUET, DAISY, CORNFLOWER });
            return roll < 290 ? GRASS : roll < 310 ? TALL_GRASS : AIR;
        case FLOWER_FOREST:
            if (roll < 150) {
                constexpr Block bands[13] = { POPPY, ALLIUM, BLUET, RED_TULIP, ORANGE_TULIP, WHITE_TULIP, PINK_TULIP, DAISY, CORNFLOWER, LILY_OF_THE_VALLEY, DANDELION, LILAC, PEONY };
                return bands[std::clamp<int64_t>((noise2(seed ^ 0x404u, x, z, 52) + ONE / 2) * 13 >> 16, 0, 12)];
            }
            return roll < 215 ? GRASS : AIR;
        case FOREST: case BIRCH_FOREST: case OLD_BIRCH_FOREST: case WINDSWEPT_FOREST:
            if (patch > part(0.4) && roll < 60) return meadow_flower();
            return roll < 62 ? GRASS : roll < 67 ? one_of({ LILAC, ROSE_BUSH, PEONY, LILY_OF_THE_VALLEY }) : roll < 69 ? one_of({ BROWN_MUSHROOM, RED_MUSHROOM }) : AIR;
        case DARK_FOREST:
            return roll < 45 ? GRASS : roll < 51 ? one_of({ LILAC, ROSE_BUSH, PEONY, LILY_OF_THE_VALLEY }) : roll < 66 ? one_of({ BROWN_MUSHROOM, RED_MUSHROOM }) : AIR;
        case TAIGA: return roll < 80 ? FERN : roll < 110 ? GRASS : roll < 120 ? LARGE_FERN : roll < 123 ? BROWN_MUSHROOM : AIR;
        case OLD_PINE_TAIGA: case OLD_SPRUCE_TAIGA:
            return roll < 110 ? FERN : roll < 150 ? GRASS : roll < 165 ? LARGE_FERN : roll < 171 ? DEAD_BUSH : roll < 183 ? one_of({ BROWN_MUSHROOM, BROWN_MUSHROOM, RED_MUSHROOM }) : AIR;
        case SWAMP: return roll < 110 ? GRASS : roll < 122 ? BLUE_ORCHID : roll < 128 ? BROWN_MUSHROOM : roll < 131 ? RED_MUSHROOM : roll < 134 ? DEAD_BUSH : AIR;
        case MANGROVE_SWAMP: return roll < 60 ? GRASS : roll < 66 ? DEAD_BUSH : AIR;
        case JUNGLE: case SPARSE_JUNGLE: return roll < 190 ? GRASS : roll < 240 ? FERN : roll < 250 ? TALL_GRASS : AIR;
        case BAMBOO_JUNGLE: return roll < 130 ? GRASS : roll < 200 ? FERN : roll < 225 ? LARGE_FERN : AIR;
        case SAVANNA: case SAVANNA_PLATEAU: case WINDSWEPT_SAVANNA: return roll < 260 ? GRASS : roll < 315 ? TALL_GRASS : AIR;
        case WINDSWEPT_HILLS: case WINDSWEPT_GRAVELLY_HILLS: return roll < 45 ? GRASS : AIR;
        case WOODED_BADLANDS: return roll < 60 ? GRASS : roll < 75 ? DEAD_BUSH : AIR;
        case MUSHROOM_FIELDS: return roll < 28 ? one_of({ BROWN_MUSHROOM, RED_MUSHROOM }) : AIR;
        case SNOWY_PLAINS: case SNOWY_TAIGA: return roll < 14 ? GRASS : AIR;
        case RIVER: case BEACH: return roll < 90 ? GRASS : AIR;
        default: return AIR;
    }
}

// What grows on the bed of seas, rivers and swamps. "top" is the highest block of the bed.
inline void plant_seabed(const ColumnWriter &out, uint32_t seed, Biome b, int x, int z, int top) {
    const int room = SEA - 2 - top; // Cells above the bed that are under water all the way up.
    if (room < 1) return;
    const uint32_t roll = hash_cell(seed ^ 0x411u, x, z);
    const int pick = int(roll % 1000);
    const auto grass = [&](int share) { if (pick < share) out.put(top + 1, SEAGRASS); };
    const auto kelp = [&](int share) {
        if (noise2(seed ^ 0x412u, x, z, 28) < part(0.12)) return false;
        if (pick < share) out.fill(top + 1, top + 1 + std::min(room, 3 + int(roll >> 12) % 17), KELP);
        return true;
    };
    switch (b) {
        case WARM_OCEAN: {
            if (noise2(seed ^ 0x413u, x, z, 40) < part(-0.05)) return grass(130);
            // A reef: knobs of coral, each of one colour, with fans on and between them.
            const uint32_t knob = hash_cell(seed ^ 0x414u, floor_div(x + int(noise2(seed ^ 0x415u, x, z, 11) * 6 >> 16), 7), floor_div(z + int(noise2(seed ^ 0x416u, x, z, 11) * 6 >> 16), 7));
            const int64_t rise = noise2(seed ^ 0x417u, x, z, 8) - part(0.1);
            const int height = rise > 0 ? std::min(room - 1, 1 + int(rise * (6 + int(knob >> 8 & 7)) >> 16) + int(roll >> 12 & 1)) : 0;
            out.fill(top + 1, top + 1 + height, uint16_t(BLUE_CORAL + knob % 5));
            if (pick < 330) out.put(top + 1 + height, uint16_t(BLUE_FAN + (roll >> 14) % 5));
            else if (pick < 385) out.put(top + 1 + height, SEA_PICKLES);
            return;
        }
        case LUKEWARM_OCEAN: case DEEP_LUKEWARM_OCEAN: if (!kelp(60)) grass(330); return;
        case OCEAN: case DEEP_OCEAN: case COLD_OCEAN: case DEEP_COLD_OCEAN: if (!kelp(170)) grass(150); return;
        case RIVER: return grass(260);
        case SWAMP: case MANGROVE_SWAMP: return grass(200);
        default: return;
    }
}

// Powder snow lies in long strips on the snowy slopes of mountains and in their groves. It
// is one block deep at their edges and up to four in the middle.
inline int drift_depth(uint32_t seed, Biome b, int x, int z) {
    if (b != GROVE && b != SNOWY_SLOPES) return 0;
    const int64_t n = noise2(seed ^ 0x316u, x, z, 44) + noise2(seed ^ 0x317u, x, z, 15) / 5;
    const int64_t inside = std::min(n - part(0.18), part(0.31) - n); // Along a contour of the noise.
    return inside <= 0 ? 0 : inside < part(0.022) ? 1 : 3 + int(hash_cell(seed ^ 0x318u, x, z) & 1);
}
inline Skin skin_of(const Square &s, uint32_t seed, int i, int k, int top) {
    const int x = s.x + i, z = s.z + k, here = s.top_at(i, k);
    int drop = 0;
    for (const int d : { s.top_at(i - 1, k), s.top_at(i + 1, k), s.top_at(i, k - 1), s.top_at(i, k + 1) }) drop = std::max(drop, here - d);
    return { s.biome_at(i, k), top, top < SEA - 1, drop > 2, noise2(seed ^ 0x311u, x, z, 34) + noise2(seed ^ 0x312u, x, z, 9) / 3, hash_cell(seed ^ 0x313u, x, z),
        s.mouth[k * Square::SIZE + i] ? 0 : drift_depth(seed, s.biome_at(i, k), x, z) };
}
inline Block ground_block(const Square &s, uint32_t seed, int i, int k) {
    const int top = s.top_at(i, k);
    return s.mouth[k * Square::SIZE + i] ? STONE : skin_block(seed, skin_of(s, seed, i, k, top), top, 0);
}

inline void plant_features(Square &s, uint32_t seed) {
    const auto plant = [&](const Growth &g, uint32_t roll, int i, int k) {
        if (int(roll % 1000) >= g.share) return;
        int total = 0, kind = 0;
        for (const int w : g.weights) total += w;
        for (int left = int(mix_bits(roll) % uint32_t(total)); left >= g.weights[kind]; ++kind) left -= g.weights[kind];
        const FeatureKind what = g.kinds[kind];
        int base = s.top_at(i, k);
        if (is_wide(what)) for (const int t : { s.top_at(i + 1, k), s.top_at(i, k + 1), s.top_at(i + 1, k + 1) }) {
            if (std::abs(t - base) > 2) return;
            base = std::min(base, t);
        }
        const int wade = what == SWAMP_OAK ? 1 : what == MANGROVE || what == TALL_MANGROVE ? 3 : 0; // How deep it can stand in water.
        if (base < SEA - 1 - wade) return;
        const Block ground = ground_block(s, seed, i, k);
        if (what == CACTUS_COLUMN) {
            // A cactus needs free cells on all four sides.
            for (const int t : { s.top_at(i - 1, k), s.top_at(i + 1, k), s.top_at(i, k - 1), s.top_at(i, k + 1) }) if (t > base) return;
            if (ground != SAND && ground != RED_SAND) return;
        } else if (what == ICE_SPIKE || what == TALL_ICE_SPIKE) {
            if (ground != SNOW) return;
        } else if (!feeds_plants(ground) && ground != SNOW) return;
        const bool nest = (what == OAK || what == BIG_OAK || what == BIRCH) && int(roll >> 10) % 100 < nests_in(s.biome_at(i, k));
        s.features.push_back({ uint8_t(what), s.x + i, base + 1, s.z + k, mix_bits(roll ^ 0x5bd1e995u), nest });
    };
    for (int k = 0; k < Square::SIZE; k += 8) for (int i = 0; i < Square::SIZE; i += 8) {
        const uint32_t roll = hash_cell(seed ^ 0x501u, s.x + i, s.z + k);
        plant(giants_of(s.biome_at(i + 3, k + 3)), roll, i + int(roll >> 20 & 3) + 1, k + int(roll >> 22 & 3) + 1);
    }
    const size_t giants = s.features.size();
    for (int k = 0; k < Square::SIZE; k += 4) for (int i = 0; i < Square::SIZE; i += 4) {
        const uint32_t roll = hash_cell(seed ^ 0x502u, s.x + i, s.z + k);
        const int a = i + int(roll >> 20) % 3, b = k + int(roll >> 24) % 3;
        // Sugar cane lines the water.
        const int top = s.top_at(a, b);
        if (top == SEA - 1 && !is_frozen(s.biome_at(a, b)) && int(roll >> 10 & 1023) < 260) {
            const auto wet = [&](int di, int dk) { return s.top_at(a + di, b + dk) < SEA - 1; };
            const Block ground = ground_block(s, seed, a, b);
            if ((wet(-1, 0) || wet(1, 0) || wet(0, -1) || wet(0, 1)) && (feeds_plants(ground) || ground == SAND)) {
                s.features.push_back({ SUGAR_CANES, s.x + a, SEA, s.z + b, mix_bits(roll) });
                continue;
            }
        }
        bool taken = false; // By the trunk of a giant.
        for (size_t g = 0; g < giants && !taken; ++g) taken = std::abs(s.features[g].x - s.x - a) < 4 && std::abs(s.features[g].z - s.z - b) < 4;
        // Azalea trees give away the lush caves below them.
        const int at = b * Square::SIZE + a;
        const bool azalea = s.caves[at].lush && s.hollows[HALL][at].is_open() && (roll >> 8 & 31) == 0;
        if (!taken) plant(azalea ? Growth{ 1000, { AZALEA_TREE }, { 1 } } : growth_of(s.biome_at(a, b)), roll, a, b);
    }
    // Bamboo grows in thickets where the ground is podzol, with ways through between them.
    for (int k = 0; k < Square::SIZE; k += 2) for (int i = 0; i < Square::SIZE; i += 2) if (s.biome_at(i, k) == BAMBOO_JUNGLE) {
        const uint32_t roll = hash_cell(seed ^ 0x503u, s.x + i, s.z + k);
        const int a = i + int(roll >> 30 & 1), b = k + int(roll >> 31);
        if (std::any_of(s.features.begin(), s.features.end(), [&](const Feature &f) { return f.kind == SUGAR_CANES && f.x == s.x + a && f.z == s.z + b; })) continue;
        const int64_t patch = skin_of(s, seed, a, b, s.top_at(a, b)).patch;
        plant({ int(clamp_share(patch, part(-0.3), part(0.2)) * 780 >> 16), { BAMBOO_POST }, { 1 } }, roll, a, b);
    }
}

inline void build_square(Square &s, uint32_t seed, int square_x, int square_z) {
    constexpr int N = Square::CORNERS, SIZE = Square::SIZE;
    s.x = square_x * SIZE;
    s.z = square_z * SIZE;
    s.features.clear();
    s.canopy.clear();
    Climate climate[N * N];
    int low = WORLD_TOP, high = WORLD_BOTTOM;
    for (int k = 0; k < N; ++k) for (int i = 0; i < N; ++i) {
        climate[k * N + i] = climate_at(seed, s.x + (i - 1) * GRID, s.z + (k - 1) * GRID);
        const Corner &c = s.corners[k * N + i] = land_at(climate[k * N + i]);
        low = std::min(low, ((c.base - c.rough - c.sharp) >> 8) - 2);
        high = std::max(high, ((c.base + c.rough + c.sharp) >> 8) + 2);
    }
    s.lump_bottom = floor_div(low, LAYER) * LAYER;
    s.lump_layers = floor_div(high, LAYER) + 2 - floor_div(low, LAYER);
    s.lumps.resize(size_t(s.lump_layers) * N * N);
    for (int j = 0; j < s.lump_layers; ++j) for (int k = 0; k < N; ++k) for (int i = 0; i < N; ++i)
        s.lumps[size_t(j) * N * N + size_t(k * N + i)] = int32_t(lump_noise(seed, s.x + (i - 1) * GRID, s.lump_bottom + j * LAYER, s.z + (k - 1) * GRID));

    s.deep = SEA - 8; // Terracotta reaches down to here.
    // The rock below the lowest water of each column. A cave that broke through it
    // would leave water standing in the air.
    constexpr int DRY = 10000;
    int bed[Square::WIDE * Square::WIDE];
    for (int k = -1; k <= SIZE; ++k) for (int i = -1; i <= SIZE; ++i) {
        Column c(s, seed, i, k);
        const auto field = [&](int64_t Climate::*f) { return s.blend(i, k, [&](int at) { return climate[at].*f; }); };
        const Biome b = biome_of({ field(&Climate::temperature), field(&Climate::humidity), field(&Climate::continents), field(&Climate::erosion), field(&Climate::ridges) });
        int top = c.top();
        if (top == SEA - 1 || top == SEA) if (const int pool = pool_depth(seed, b, s.x + i, s.z + k)) top = SEA - 1 - pool;
        if (b == ERODED_BADLANDS && top >= SEA) top += pillar_height(seed, s.x + i, s.z + k);
        s.top[(k + 1) * Square::WIDE + i + 1] = int16_t(top);
        s.deep = std::min(s.deep, c.low - 10);
        int &rock = bed[(k + 1) * Square::WIDE + i + 1] = top < SEA - 1 ? top : DRY;
        for (int y = std::min(top, SEA - 1); y > c.low; --y) if (!c.solid(y)) rock = y - 1; // Water under an overhang.
        if (i < 0 || k < 0 || i >= SIZE || k >= SIZE) continue;
        s.biome[k * SIZE + i] = b;
        s.caves[k * SIZE + i] = cave_climate(field(&Climate::humidity), field(&Climate::continents), field(&Climate::erosion));
    }

    // The noise behind tunnels, ravines and halls, on a coarse grid. A tunnel follows a
    // contour line of smooth noise. Ravines follow one too, but only here and there.
    struct Grid { int32_t at[25]; };
    Grid tunnel_floor[TUNNELS], tunnel_line[TUNNELS], ravine_line, ravine_bend, ravine_depth, hall_size, hall_middle, pillars;
    for (int k = 0; k < 5; ++k) for (int i = 0; i < 5; ++i) {
        const int at = k * 5 + i, x = s.x + i * GRID, z = s.z + k * GRID;
        for (int n = 0; n < TUNNELS; ++n) {
            // The lower networks climb and sink so far that they meet the one above and the halls.
            constexpr int base[TUNNELS] = { 50, 14, -26 }, swing[TUNNELS] = { 30, 58, 40 }, period[TUNNELS] = { 96, 150, 120 };
            const uint32_t salt = seed ^ (0x1000u * uint32_t(n + 1));
            tunnel_floor[n].at[at] = int32_t(base[n] * 256 + (swing[n] * noise2(salt ^ 1u, x, z, period[n]) + 5 * noise2(salt ^ 2u, x, z, 32)) * 256 / ONE);
            tunnel_line[n].at[at] = int32_t(noise2(salt ^ 3u, x, z, 84) + noise2(salt ^ 4u, x, z, 30) / 4);
        }
        // The upper network follows the land up into the hills.
        tunnel_floor[0].at[at] += std::max(0, s.corners[(k + 1) * N + i + 1].base - 69 * 256);
        ravine_line.at[at] = int32_t(noise2(seed ^ 0x331u, x, z, 230));
        ravine_bend.at[at] = int32_t(noise2(seed ^ 0x332u, x, z, 26) / 24);
        ravine_depth.at[at] = int32_t(std::min<int64_t>(256 * (noise2(seed ^ 0x333u, x, z, 170) - part(0.4)) / 700, 256 * 36));
        hall_size.at[at] = int32_t(hall_noise(seed, x, z));
        hall_middle.at[at] = int32_t(hall_height(seed, x, z));
        pillars.at[at] = int32_t(noise2(seed ^ 0x346u, x, z, 26));
    }
    std::vector<Pond> ponds;
    for (int cz = floor_div(s.z - POND_REACH, POND_CELL); cz * POND_CELL < s.z + SIZE + POND_REACH; ++cz)
        for (int cx = floor_div(s.x - POND_REACH, POND_CELL); cx * POND_CELL < s.x + SIZE + POND_REACH; ++cx)
            if (Pond p = pond_in(seed, cx, cz); p.radius > 0) {
                // Lush caves have no lava. A pond can reach beyond them, so its middle decides.
                if (p.molten) {
                    const Climate c = climate_at(seed, p.x, p.z);
                    p.molten = !cave_climate(c.humidity, c.continents, c.erosion).lush;
                }
                ponds.push_back(p);
            }

    int16_t natural[Square::WIDE * Square::WIDE];
    std::copy(std::begin(s.top), std::end(s.top), natural);
    s.lowest = WORLD_TOP;
    s.highest = WORLD_BOTTOM;
    s.snowy = false;
    for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
        const int at = k * SIZE + i, x = s.x + i, z = s.z + k, gi = i / GRID, gk = k / GRID, u = i % GRID, w = k % GRID;
        const auto blend = [&](const Grid &grid) {
            const int32_t *g = &grid.at[gk * 5 + gi];
            return (g[0] * (GRID - u) * (GRID - w) + g[1] * u * (GRID - w) + g[5] * (GRID - u) * w + g[6] * u * w) / (GRID * GRID);
        };
        int16_t &top = s.top[(k + 1) * Square::WIDE + i + 1];
        int highest_roof = DRY, around = DRY; // The lowest ground around.
        for (int b = 0; b < 3; ++b) for (int a = 0; a < 3; ++a) {
            const int beside = (k + b) * Square::WIDE + i + a;
            highest_roof = std::min(highest_roof, bed[beside] - 3);
            around = std::min<int>(around, natural[beside]);
        }

        // A hall, with uneven ground and ceiling, and pillars that widen at both ends.
        const Hall hall = hall_of(blend(hall_size), blend(hall_middle));
        s.hollows[HALL][at] = s.shell[at] = {};
        s.pond[at] = 0;
        int level = DRY, depth_here = 0; // Of a pond that reaches this far.
        for (const Pond &p : ponds) {
            const int64_t away = (int64_t(x - p.x) * (x - p.x) + int64_t(z - p.z) * (z - p.z)) << 16, edge = 256 * p.radius + (noise2(seed ^ 0x352u, x, z, 9) * 380 >> 16);
            if (level != DRY || away >= (edge + 512) * (edge + 512)) continue;
            level = p.level;
            for (int64_t e = edge; e > 0 && away < e * e && depth_here < POND_DEPTH; e -= 512) ++depth_here;
            s.molten[at] = p.molten;
        }
        if (hall.size > 3 * 256) {
            int floor = (hall.floor() + int(noise2(seed ^ 0x344u, x, z, 19) * 640 >> 16)) >> 8;
            int roof = (hall.ceiling() + int(noise2(seed ^ 0x345u, x, z, 11) * 1000 >> 16)) >> 8;
            roof = std::min({ roof, around - 9, highest_roof });
            if (level != DRY) floor = depth_here > 0 ? level : std::max(floor, level);
            if (roof - floor >= 3) s.shell[at] = { int16_t(floor), int16_t(roof) };
            const int pillar = std::max(0, int((blend(pillars) - part(0.2)) * 170 >> 16));
            floor += pillar * 2 / 5;
            roof -= pillar * 3 / 5;
            if (roof - floor >= 3) {
                s.hollows[HALL][at] = { int16_t(floor), int16_t(roof) };
                if (level != DRY && floor == level) s.pond[at] = int8_t(depth_here > 0 ? depth_here : -1);
            }
        }

        s.mouth[at] = false;
        const auto dig = [&](int n, int floor, int roof) {
            s.hollows[n][at] = {};
            if (roof <= floor || floor >= top || floor < WORLD_BOTTOM + 6 || roof > highest_roof) return;
            if (floor < level && roof > level - POND_DEPTH - 2 && level != DRY) return; // It would drain the pond.
            s.hollows[n][at] = { int16_t(floor), int16_t(roof) };
            if (roof <= std::min<int>(top, around) - 1) return;
            // So thin a roof is left open, which makes a cave mouth.
            top = int16_t(floor - 1);
            s.mouth[at] = true;
        };
        const int64_t depth = blend(ravine_depth);
        if (depth > 0) {
            // The slope of the noise turns its value into a distance, so a ravine is
            // equally wide all along: up to 5 blocks to each side if it is deep. It
            // ends where the noise is level.
            const int32_t *g = &ravine_line.at[gk * 5 + gi];
            const int64_t sx = (g[1] + g[6] - g[0] - g[5]) / (2 * GRID), sz = (g[5] + g[6] - g[0] - g[1]) / (2 * GRID), slope = sx * sx + sz * sz;
            const int64_t deep = depth * std::min<int64_t>(slope, 450 * 450) / (450 * 450), half = 512 + deep / 12;
            const int64_t cut = blend(ravine_line) + blend(ravine_bend), limit = half * half / 256 * slope / 256; // Both sides of this are squared.
            const int64_t out = cut * cut < limit ? cut * cut * 256 / limit : 256;
            const int ravine = int(deep * (256 - out * out / 256) >> 16); // Steep at the edges and flat in the middle.
            dig(RAVINE, top + 1 - ravine, ravine > 2 ? top + 1 : -DRY);
        } else s.hollows[RAVINE][at] = {};
        Span *in_middle = nullptr; // The tunnel above, if this is the middle of it.
        for (int n = 0; n < TUNNELS; ++n) {
            constexpr int half_width = 2900;
            const int away = std::abs(blend(tunnel_line[n])), floor = blend(tunnel_floor[n]) >> 8;
            dig(n, floor, away < half_width ? floor + 3 + (half_width - away) * 4 / half_width : -DRY);
            Span &here = s.hollows[n][at];
            if (away >= half_width / 2 || !here.is_open()) continue;
            // Where two tunnels cross close above each other, a shaft joins them.
            if (in_middle != nullptr && level == DRY && in_middle->floor > here.top && in_middle->floor <= here.top + 16) {
                if (s.mouth[at] && top == in_middle->floor - 1) top = int16_t(here.floor - 1);
                in_middle->floor = here.floor;
            }
            in_middle = &here;
        }
        s.lowest = std::min<int>(s.lowest, top);
        s.highest = std::max<int>({ s.highest, top, iceberg_at(seed, s.biome_at(i, k), s.x + i, s.z + k).top });
        s.snowy = s.snowy || is_snowy(s.biome_at(i, k));
    }
    plant_features(s, seed);
}

// ---- Squares from a file --------------------------------------------------

// What a file says about a square besides its blocks. A later version of the generator
// may shape the land differently, and could not work any of this out again. The biomes
// come first, one byte for every column. All three worlds have those.
constexpr size_t BIOME_NOTES = Square::SIZE * Square::SIZE;
constexpr size_t SQUARE_NOTES = BIOME_NOTES * 3 + 2 * Square::WIDE * Square::WIDE + 4 * Square::CORNERS * Square::CORNERS;
inline void write_notes(const Square &s, Bytes &out) {
    out.insert(out.end(), std::begin(s.biome), std::end(s.biome));
    for (const CaveClimate &c : s.caves) out.push_back(uint8_t(c.lush | c.dripstone << 1 | c.dark << 2));
    for (const CaveClimate &c : s.caves) out.push_back(c.light);
    for (const int16_t top : s.top) put_number(out, uint16_t(top), 2);
    for (const Corner &c : s.corners) put_number(out, uint32_t(c.base), 4);
}
// Enough of the square to tell its biomes and colours. Nothing can be built from it.
inline void read_notes(const uint8_t *notes, int square_x, int square_z, Square &s) {
    s = Square();
    s.x = square_x * Square::SIZE;
    s.z = square_z * Square::SIZE;
    const uint8_t *caves = notes + BIOME_NOTES, *light = caves + BIOME_NOTES, *tops = light + BIOME_NOTES, *bases = tops + 2 * Square::WIDE * Square::WIDE;
    std::copy_n(notes, BIOME_NOTES, s.biome);
    for (size_t n = 0; n < BIOME_NOTES; ++n) s.caves[n] = { (caves[n] & 1) != 0, (caves[n] & 2) != 0, (caves[n] & 4) != 0, light[n] };
    for (int n = 0; n < Square::WIDE * Square::WIDE; ++n) s.top[n] = int16_t(get_number(tops + 2 * n, 2));
    for (int n = 0; n < Square::CORNERS * Square::CORNERS; ++n) s.corners[n] = { int32_t(get_number(bases + 4 * n, 4)), 0, 0 };
    s.lowest = *std::min_element(std::begin(s.top), std::end(s.top));
    s.highest = *std::max_element(std::begin(s.top), std::end(s.top));
    s.deep = std::min(SEA - 8, s.lowest - 10);
}
// Gives the notes of a square that another version of the generator made, or null. They
// are valid until it is asked again.
using Recall = std::function<const uint8_t *(int square_x, int square_z)>;

// Keeps the squares worked on lately, because the boxes above and below each other
// share them. Not for use by two threads at once.
class SquareCache {
public:
    Recall recall;
    explicit SquareCache(uint32_t world_seed, int side = 64) : seed(world_seed), veins(world_seed, OVERWORLD_LODES, std::min(side, 32)), mask(side - 1), slots(size_t(side) * side) {}
    const uint32_t seed;
    VeinCache veins; // What lies in the rock of the squares.

    // The square stays valid until one a whole cache width away is asked for.
    Square &at(int square_x, int square_z) {
        auto &slot = slots[size_t(square_z & mask) * (mask + 1) + size_t(square_x & mask)];
        if (slot && slot->x == square_x * Square::SIZE && slot->z == square_z * Square::SIZE) return *slot;
        if (!slot) slot = std::make_unique<Square>();
        if (const uint8_t *notes = recall ? recall(square_x, square_z) : nullptr) read_notes(notes, square_x, square_z, *slot);
        else build_square(*slot, seed, square_x, square_z);
        return *slot;
    }
    Square &around(int x, int z) { return at(floor_div(x, Square::SIZE), floor_div(z, Square::SIZE)); }

private:
    int mask;
    std::vector<std::unique_ptr<Square>> slots;
};

// ---- Blocks ---------------------------------------------------------------

// A box of blocks to fill in. Memory order is Y, then X, then Z, as in the engine.
struct BlockBox {
    int x, y, z, size_x, size_y, size_z;
    uint16_t *blocks;
    bool contains(int wx, int wy, int wz) const { return wx >= x && wy >= y && wz >= z && wx < x + size_x && wy < y + size_y && wz < z + size_z; }
    uint16_t &at(int wx, int wy, int wz) const { return blocks[(wy - y) + size_y * ((wx - x) + size_x * (wz - z))]; }
};

// Where two features meet, or a feature meets a plant or water, the stronger stays.
inline int strength(uint16_t block) {
    switch (shape_of(block)) {
        case Shape::NONE: return 0;
        case Shape::PLANT: case Shape::TALL_PLANT: case Shape::COVER: return block == SUGAR_CANE ? 3 : 1;
        case Shape::VINE: case Shape::HANGING: case Shape::POD: return 2;
        case Shape::LIQUID: case Shape::WATER_PLANT: case Shape::STALK: return 3;
        default: return is_leaves(block) ? 3 : block == ROOTED_SOIL ? 5 : 4;
    }
}
// What becomes of a cell when a feature grows into it. Mud holds together with the roots in it.
inline uint16_t grown(uint16_t cell, uint16_t block) {
    if (cell == MUD && block == MANGROVE_ROOTS) return MUDDY_ROOTS;
    return strength(block) > strength(cell) ? block : cell;
}
// Calls visit(feature) for all features that can reach into this rectangle, always in the same order.
template <class Visit>
void features_near(SquareCache &squares, int x, int z, int size_x, int size_z, Visit visit) {
    for (int sz = floor_div(z - MAX_FEATURE_REACH, Square::SIZE); sz * Square::SIZE < z + size_z + MAX_FEATURE_REACH; ++sz)
        for (int sx = floor_div(x - MAX_FEATURE_REACH, Square::SIZE); sx * Square::SIZE < x + size_x + MAX_FEATURE_REACH; ++sx)
            for (const Feature &f : squares.at(sx, sz).features) {
                const int reach = FEATURE_REACH[f.kind].across;
                if (f.x + reach >= x && f.z + reach >= z && f.x - reach < x + size_x && f.z - reach < z + size_z) visit(f);
            }
}

// The geodes that lie in a box of the world or right beside it. Mostly there are none.
inline std::vector<Geode> geodes_near(SquareCache &squares, const BlockBox &box) {
    std::vector<Geode> found;
    constexpr int CELL = Geode::CELL, REACH = Geode::REACH, AROUND = REACH + 1, LOWEST = LAVA_LEVEL + REACH + 2, HIGHEST = 30;
    if (box.y > HIGHEST + AROUND || box.y + box.size_y <= LOWEST - AROUND) return found;
    for (int cz = floor_div(box.z - AROUND, CELL); cz * CELL < box.z + box.size_z + AROUND; ++cz) for (int cx = floor_div(box.x - AROUND, CELL); cx * CELL < box.x + box.size_x + AROUND; ++cx) {
        Geode g;
        g.roll = hash_cell(squares.seed ^ 0x373u, cx, cz);
        const uint32_t place = mix_bits(g.roll ^ 0x9E3779B9u);
        g.x = cx * CELL + AROUND + int(place & 0xFF) % (CELL - 2 * AROUND);
        g.z = cz * CELL + AROUND + int(place >> 8 & 0xFF) % (CELL - 2 * AROUND);
        g.y = LOWEST + int(place >> 16 & 0xFF) % (HIGHEST - LOWEST + 1);
        if (g.x + AROUND < box.x || g.z + AROUND < box.z || g.x - AROUND >= box.x + box.size_x || g.z - AROUND >= box.z + box.size_z) continue;
        for (const int a : { -AROUND, 0, AROUND }) for (const int b : { -AROUND, 0, AROUND }) g.y = std::min(g.y, squares.around(g.x + a, g.z + b).deep - AROUND);
        if (g.y < LOWEST || g.y - AROUND >= box.y + box.size_y || g.y + AROUND < box.y) continue;
        // None fills a cave. Most are cracked, but not where anything could fall or run into the gap.
        g.cracked = place >> 24 < 240;
        int open = 0;
        for (int z = g.z - AROUND; z <= g.z + AROUND; ++z) for (int x = g.x - AROUND; x <= g.x + AROUND; ++x) {
            const Square &s = squares.around(x, z);
            const int at = (z - s.z) * Square::SIZE + x - s.x, away = (x - g.x) * (x - g.x) + (z - g.z) * (z - g.z), half = away < 36 ? 6 - away / 8 : 0;
            for (int n = 0; n < HOLLOWS && half > 0; ++n) if (const Span &h = s.hollows[n][at]; h.is_open()) open += std::max(0, std::min<int>(h.top, g.y + half) - std::max<int>(h.floor, g.y - half));
            const CaveClimate &c = s.caves[at];
            g.cracked = g.cracked && !c.lush && !c.dripstone && !(c.dark && g.y < AROUND) && !(s.pond[at] > 0 && std::abs(s.hollows[HALL][at].floor - g.y) < AROUND + POND_DEPTH + 1) &&
                    !(s.mouth[at] && s.top_at(x - s.x, z - s.z) <= g.y + AROUND);
        }
        if (open <= 90) found.push_back(g); // A tenth of it.
    }
    return found;
}

// Glow lichen grows in patches on the rock of deep caves: on the walls, and where they
// are bare on floors and ceilings. It clings only to walls in the same square, which
// all boxes that contain it know.
inline void grow_lichen(const ColumnWriter &out, const Square &s, uint32_t seed, const std::vector<Geode> &geodes, int i, int k, const Span &hollow, bool bare_floor, bool bare_ceiling) {
    const auto is_rock = [&](int a, int b, int y) {
        if (a < 0 || b < 0 || a >= Square::SIZE || b >= Square::SIZE || y > s.top_at(a, b)) return false;
        const int at = b * Square::SIZE + a;
        for (int n = 0; n < HOLLOWS; ++n) if (const Span &h = s.hollows[n][at]; h.is_open() && y >= h.floor - (n == HALL ? std::max<int>(s.pond[at], 0) : 0) && y < h.top) return false;
        return true;
    };
    const int x = s.x + i, z = s.z + k;
    for (int y = std::max<int>(out.first, hollow.floor); y <= std::min({ out.last, hollow.top - 1, s.deep - 1 }); ++y) {
        if (hash_cell(seed ^ 0x374u, x >> 2, y >> 2, z >> 2) % 100 >= 8 || out.cell[y] != AIR) continue;
        if (std::any_of(geodes.begin(), geodes.end(), [&](const Geode &g) { return g.is_near(x, y, z, 1); })) continue;
        const uint32_t roll = hash_cell(seed ^ 0x375u, x, y, z);
        if (roll % 100 >= 60) continue;
        for (int n = 0; n < 4; ++n) {
            const int side = (int(roll >> 8) + n) & 3;
            if (!is_rock(i + (side == 1) - (side == 0), k + (side == 3) - (side == 2), y)) continue;
            out.cell[y] = uint16_t(LICHEN_WEST + side);
            break;
        }
        if (out.cell[y] != AIR) continue;
        if (bare_floor && y == hollow.floor) out.cell[y] = LICHEN;
        else if (bare_ceiling && y == hollow.top - 1) out.cell[y] = LICHEN_ABOVE;
    }
}

// Hollows out one column that is filled with rock so far, and covers floors and ceilings.
inline void cut_hollows(const BlockBox &box, const Square &s, uint32_t seed, const std::vector<Geode> &geodes, int i, int k) {
    const int x = s.x + i, z = s.z + k, at = k * Square::SIZE + i, surface = s.surface_at(i, k);
    const ColumnWriter out{ &box.at(x, box.y, z) - box.y, std::max(box.y, WORLD_BOTTOM), std::min(box.y + box.size_y, WORLD_TOP) - 1 };
    const auto biome_of_floor = [&](int floor) { return floor < surface - CAVE_BIOME_DEPTH ? s.caves[at].at(floor, OCEAN) : OCEAN; };
    const Span &shell = s.shell[at], &hall = s.hollows[HALL][at];
    if (shell.is_open()) {
        // Pillars are of the same rock as the cave around them.
        const Biome b = biome_of_floor(shell.floor);
        const int open_from = hall.is_open() ? hall.floor : shell.top;
        if (b == DRIPSTONE_CAVES) out.fill(shell.floor, shell.top, DRIPSTONE);
        else if (b == LUSH_CAVES) out.fill(shell.floor, std::min(open_from, shell.floor + 5), MOSS);
    }
    // Hollows that meet are one, and so is everything above the floor of a cave mouth.
    Span spans[HOLLOWS];
    int count = 0;
    for (int n = 0; n < HOLLOWS; ++n) if (s.hollows[n][at].is_open()) spans[count++] = s.hollows[n][at];
    std::sort(spans, spans + count, [](const Span &a, const Span &b) { return a.floor < b.floor; });
    for (int n = 0; n < count;) {
        Span whole = spans[n++];
        for (; n < count && (spans[n].floor <= whole.top || spans[n].floor > s.top_at(i, k) + 1); ++n) whole.top = std::max(whole.top, spans[n].top);
        // The lowest ones stand in lava.
        out.fill(whole.floor, std::min<int>(whole.top, LAVA_LEVEL), LAVA);
        if (whole.floor <= LAVA_LEVEL && whole.top > LAVA_LEVEL) out.put(LAVA_LEVEL, LAVA_TOP);
        out.fill(std::max<int>(whole.floor, LAVA_LEVEL + 1), whole.top, AIR);
        const bool open_above = s.mouth[at] && whole.floor == s.top_at(i, k) + 1;
        const int pond = hall.is_open() && whole.floor == hall.floor ? s.pond[at] : 0;
        const Biome b = biome_of_floor(whole.floor);
        if (whole.floor > LAVA_LEVEL) dress_hollow(out, seed, b, x, z, whole, open_above, pond != 0);
        if (pond > 0) {
            out.fill(whole.floor - pond - 2, whole.floor - pond, b == LUSH_CAVES ? CLAY : b == DRIPSTONE_CAVES ? DRIPSTONE : GRAVEL);
            out.fill(whole.floor - pond, whole.floor - 1, s.molten[at] ? LAVA : WATER);
            out.put(whole.floor - 1, s.molten[at] ? LAVA_TOP : WATER_TOP);
        } else if (pond < 0 && b == LUSH_CAVES) {
            const uint32_t roll = hash_cell(seed ^ 0x353u, x, z);
            out.put(whole.floor - 1, CLAY);
            if (roll % 100 < 16) out.put(whole.floor, BIG_DRIPLEAF);
        }
        const bool bare = b == OCEAN;
        grow_lichen(out, s, seed, geodes, i, k, whole, bare && pond <= 0 && whole.floor > LAVA_LEVEL, bare && !open_above);
    }
}

inline void fill_column(const BlockBox &box, const Square &s, uint32_t seed, const std::vector<Geode> &geodes, int i, int k) {
    const int wx = s.x + i, wz = s.z + k, at = k * Square::SIZE + i, top = s.top_at(i, k);
    const int first = std::max(box.y, WORLD_BOTTOM), last = std::min(box.y + box.size_y, WORLD_TOP) - 1;
    uint16_t *cell = &box.at(wx, box.y, wz) - box.y; // Indexed by height.
    const Biome b = s.biome_at(i, k);
    int y = std::min(last, s.deep - 1);
    if (last >= s.deep) {
        Column c(s, seed, i, k);
        const int natural = c.top();
        const bool mouth = s.mouth[at];
        if (!mouth) for (int w = std::max(first, top + 1); w <= std::min(last, SEA - 1); ++w)
            cell[w] = w < SEA - 1 ? WATER : has_ice_sheet(seed, b, wx, wz) ? ICE : WATER_TOP;
        // Follow the column down from the open. Every run of rock below air or water
        // gets its own cover, except the floor of a deep cave mouth.
        bool open = !mouth || top > natural - 4;
        int run = natural;
        Skin skin = skin_of(s, seed, i, k, natural);
        for (y = std::max(top, natural); y >= std::max(first, s.deep); --y) {
            const bool added = y > natural; // A pillar.
            if (y > top) continue; // Taken away again by a pool or a cave mouth.
            if (!added && !c.solid(y)) {
                open = true;
                if (y <= last && y < SEA) cell[y] = y == SEA - 1 ? WATER_TOP : WATER;
                continue;
            }
            if (open) {
                open = false;
                run = y;
                if (y != natural) skin = skin_of(s, seed, i, k, y);
            }
            if (y <= last) cell[y] = skin_block(seed, skin, y, run - y);
        }
        const Berg berg = iceberg_at(seed, b, wx, wz);
        const bool blue = berg.top > 0 && noise2(seed ^ 0x235u, wx, wz, 9) > part(0.2); // Below the water some of it is blue.
        for (int w = std::max({ first, berg.bottom, top + 1 }); w <= std::min(last, berg.top - 1); ++w) cell[w] = w == berg.top - 1 ? SNOW : blue && w < SEA - 4 ? BLUE_ICE : PACKED_ICE;
        if (!mouth && top >= SEA - 1 && top + 1 >= first && top + 1 <= last && cell[top + 1] == AIR) {
            const Block ground = skin_block(seed, skin_of(s, seed, i, k, top), top, 0), plant = small_plant(seed, b, ground, wx, wz);
            if (plant != AIR) cell[top + 1] = plant;
            else if (is_snowy(b) && ground != SNOWY_TURF && ground != SNOW && ground != POWDER_SNOW && ground != ICE && ground != PACKED_ICE) cell[top + 1] = SNOW_COVER;
        } else if (!mouth && top < SEA - 1) {
            const ColumnWriter out{ cell, first, last };
            if (is_swamp(b) && hash_cell(seed ^ 0x405u, wx, wz) % 1000 < 70) out.put(SEA, LILY_PAD);
            plant_seabed(out, seed, b, wx, wz, top);
        }
    }
    const int slate = int(hash_cell(seed ^ 0x315u, wx, wz) % DEEPSLATE_TOP); // Below this all rock is deepslate.
    for (y = std::min(y, top); y >= first; --y) cell[y] = y < slate ? DEEPSLATE : STONE;
    if (first <= top || s.mouth[at]) cut_hollows(box, s, seed, geodes, i, k);
    for (int w = first; w <= std::min(last, WORLD_BOTTOM + int(hash_cell(seed ^ 0x314u, wx, wz) & 3)); ++w) cell[w] = BEDROCK;
}

// Whether there is air at a place, as far as the sky and the caves go. The undersides of
// overhanging cliffs do not count, and neither does what grows in caves.
inline bool is_open(SquareCache &squares, int x, int y, int z) {
    const Square &s = squares.around(x, z);
    const int i = x - s.x, k = z - s.z, at = k * Square::SIZE + i;
    if (y > s.top_at(i, k)) return y >= SEA || s.mouth[at];
    for (int n = 0; n < HOLLOWS; ++n) if (const Span &h = s.hollows[n][at]; y < h.top && y >= h.floor) return y > LAVA_LEVEL;
    return false;
}

// Ores and lumps of other rock, up to a height above which there is no rock.
inline void lay_ores(SquareCache &squares, const BlockBox &box, int highest) {
    constexpr int SIZE = Square::SIZE;
    const int first_y = std::max(box.y, WORLD_BOTTOM), size_y = std::min({ box.y + box.size_y - 1, WORLD_TOP - 1, highest }) - first_y + 1;
    if (size_y <= 0) return;
    const uint16_t *cells = box.blocks, *cells_end = cells + size_t(box.size_x) * box.size_y * box.size_z;
    if (std::none_of(cells, cells_end, [](uint16_t cell) { return ROCKS[cell] != Rock::NONE; })) return;
    GreatVeins::lay(squares.seed, box.x, first_y, box.z, box.size_x, size_y, box.size_z, [&](int x, int y, int z, uint16_t block) {
        uint16_t &cell = box.at(x, y, z);
        if (cell == STONE || cell == DEEPSLATE) cell = block;
    });
    const auto is_home = [&](const Lode &lode, int x, int y, int z) {
        const Square &s = squares.around(x, z);
        const Biome b = s.biome_at(x - s.x, y, z - s.z);
        switch (lode.home) {
            case Lode::MOUNTAINS: return is_mountainous(b);
            case Lode::BADLANDS: return b == BADLANDS || b == ERODED_BADLANDS || b == WOODED_BADLANDS;
            case Lode::LUSH: return b == LUSH_CAVES;
            case Lode::DRIPPING: return b == DRIPSTONE_CAVES || b == DEEP_DARK;
            default: return b != DRIPSTONE_CAVES && b != DEEP_DARK;
        }
    };
    for (int sz = floor_div(box.z, SIZE); sz * SIZE < box.z + box.size_z; ++sz) for (int sx = floor_div(box.x, SIZE); sx * SIZE < box.x + box.size_x; ++sx) {
        const int x = std::max(box.x, sx * SIZE), z = std::max(box.z, sz * SIZE), size_x = std::min(box.x + box.size_x, sx * SIZE + SIZE) - x, size_z = std::min(box.z + box.size_z, sz * SIZE + SIZE) - z;
        squares.veins.lay(x, first_y, z, size_x, size_y, size_z, [&](int wx, int wz) { return &box.at(wx, box.y, wz) - box.y; }, is_home,
                [&](int wx, int wy, int wz) {
                    return is_open(squares, wx, wy + 1, wz) || is_open(squares, wx, wy - 1, wz) || is_open(squares, wx - 1, wy, wz) || is_open(squares, wx + 1, wy, wz) ||
                            is_open(squares, wx, wy, wz - 1) || is_open(squares, wx, wy, wz + 1);
                },
                [](uint16_t &cell, const Lode &lode, auto is_shy) {
                    const Rock rock = ROCKS[cell];
                    if (rock != Rock::NONE && !is_shy()) cell = rock == Rock::STONE ? lode.in_stone : lode.in_slate;
                });
    }
}

// The top of the trees over each column of a square, for the snow that lies on them.
inline void measure_canopy(SquareCache &squares, Square &s) {
    if (!s.canopy.empty()) return;
    s.canopy.assign(Square::SIZE * Square::SIZE, int16_t(WORLD_BOTTOM));
    features_near(squares, s.x, s.z, Square::SIZE, Square::SIZE, [&](const Feature &f) {
        if (f.kind == ICE_SPIKE || f.kind == TALL_ICE_SPIKE) return; // No snow stays on ice.
        build_feature(f, [&](int dx, int dy, int dz, uint16_t block) {
            const int i = f.x + dx - s.x, k = f.z + dz - s.z;
            if (i < 0 || k < 0 || i >= Square::SIZE || k >= Square::SIZE || !is_cube(block)) return;
            int16_t &canopy = s.canopy[size_t(k * Square::SIZE + i)];
            canopy = std::max<int16_t>(canopy, int16_t(f.y + dy));
        });
    });
}

// From which height up nothing takes light away from the columns of a square, along X
// first. It gives what a look at all the blocks would give, only much quicker.
inline void overworld_skyline(SquareCache &squares, int square_x, int square_z, int16_t *open_from) {
    constexpr int SIZE = Square::SIZE;
    const Square &s = squares.at(square_x, square_z);
    for (int k = 0; k < SIZE; ++k) for (int i = 0; i < SIZE; ++i) {
        const int top = s.top_at(i, k), at = k * SIZE + i;
        const Biome b = s.biome_at(i, k);
        const Berg berg = iceberg_at(squares.seed, b, s.x + i, s.z + k);
        const bool sea = top < SEA - 1 && !s.mouth[at];
        const bool pumpkin = !sea && !s.mouth[at] && has_pumpkin(squares.seed, b, s.x + i, s.z + k) && feeds_plants(skin_block(squares.seed, skin_of(s, squares.seed, i, k, top), top, 0));
        open_from[at] = int16_t(std::max(berg.top, sea ? SEA : top + 1 + pumpkin));
    }
    features_near(squares, s.x, s.z, SIZE, SIZE, [&](const Feature &f) {
        build_feature(f, [&](int dx, int dy, int dz, uint16_t block) {
            const int i = f.x + dx - s.x, k = f.z + dz - s.z;
            if (i < 0 || k < 0 || i >= SIZE || k >= SIZE || dims(block) == 0) return;
            int16_t &from = open_from[k * SIZE + i];
            from = std::max(from, int16_t(f.y + dy + 1));
        });
    });
}

// Fills in a box that starts out as air. Any split of the world into boxes gives
// the same blocks.
inline void build_overworld_box(SquareCache &squares, const BlockBox &box) {
    constexpr int SIZE = Square::SIZE;
    const uint32_t seed = squares.seed;
    const int end_x = box.x + box.size_x, end_y = box.y + box.size_y, end_z = box.z + box.size_z;
    const auto each_square = [&](auto visit) {
        for (int sz = floor_div(box.z, SIZE); sz * SIZE < end_z; ++sz) for (int sx = floor_div(box.x, SIZE); sx * SIZE < end_x; ++sx) visit(squares.at(sx, sz));
    };
    const auto each_column = [&](const Square &s, auto visit) {
        for (int k = std::max(0, box.z - s.z); k < std::min(SIZE, end_z - s.z); ++k)
            for (int i = std::max(0, box.x - s.x); i < std::min(SIZE, end_x - s.x); ++i) visit(i, k);
    };
    int highest = WORLD_BOTTOM - 1;
    const std::vector<Geode> geodes = geodes_near(squares, box);
    each_square([&](Square &s) {
        if (box.y > s.highest + 1 && box.y > SEA) return;
        each_column(s, [&](int i, int k) { fill_column(box, s, seed, geodes, i, k); });
        highest = std::max(highest, s.highest);
    });
    lay_ores(squares, box, highest);
    for (const Geode &g : geodes) {
        constexpr int REACH = Geode::REACH;
        for (int z = std::max(box.z, g.z - REACH); z < std::min(end_z, g.z + REACH + 1); ++z) for (int x = std::max(box.x, g.x - REACH); x < std::min(end_x, g.x + REACH + 1); ++x)
            for (int y = std::max(box.y, g.y - REACH); y < std::min(end_y, g.y + REACH + 1); ++y) if (const uint16_t block = g.block(x, y, z); block != BLOCK_COUNT) box.at(x, y, z) = block;
    }
    features_near(squares, box.x, box.z, box.size_x, box.size_z, [&](const Feature &f) {
        const Reach &reach = FEATURE_REACH[f.kind];
        if (f.y - reach.down >= end_y || f.y + reach.up < box.y) return;
        build_feature(f, [&](int dx, int dy, int dz, uint16_t block) {
            if (!box.contains(f.x + dx, f.y + dy, f.z + dz)) return;
            uint16_t &cell = box.at(f.x + dx, f.y + dy, f.z + dz);
            cell = grown(cell, block);
        });
    });
    each_square([&](Square &s) {
        if (!s.snowy) return;
        measure_canopy(squares, s);
        each_column(s, [&](int i, int k) {
            // Snow lies on the trees, and it falls into cave mouths. Where leaves reach into the
            // ground there is that instead, and nothing lies on powder snow.
            const int at = k * SIZE + i, y = std::max<int>(s.canopy[size_t(at)], s.mouth[at] ? s.top_at(i, k) : WORLD_BOTTOM) + 1;
            if (y <= WORLD_BOTTOM + 1 || y < box.y || y >= end_y || !is_snowy(s.biome_at(i, k))) return;
            if (y == s.top_at(i, k) + 1 && ground_block(s, seed, i, k) == POWDER_SNOW) return;
            uint16_t &cell = box.at(s.x + i, y, s.z + k);
            if (cell == AIR) cell = SNOW_COVER;
        });
    });
}

// ---- Finding places -------------------------------------------------------

// Dry, firm, level ground under open sky with nothing growing on it.
inline bool is_clearing(SquareCache &squares, int x, int z) {
    const auto top = [&](int wx, int wz) { const Square &s = squares.around(wx, wz); return s.mouth[(wz - s.z) * Square::SIZE + wx - s.x] ? -10000 : s.top_at(wx - s.x, wz - s.z); };
    const int here = top(x, z);
    if (here < SEA - 1 || drift_depth(squares.seed, squares.around(x, z).biome_at(x & 15, z & 15), x, z) > 0) return false;
    for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) if (top(x + i, z + k) != here) return false;
    bool clear = true;
    features_near(squares, x - 1, z - 1, 3, 3, [&](const Feature &) { clear = false; });
    return clear;
}
// Calls visit(x, z) on squares of growing size around a place until it returns true.
template <class Visit>
bool search_around(int x, int z, int rings, int step, Visit visit) {
    for (int ring = 0; ring <= rings; ++ring) for (int k = -ring; k <= ring; ++k)
        for (int i = -ring; i <= ring; i += (k == -ring || k == ring || ring == 0) ? 1 : 2 * ring) {
            const int wx = x + i * step, wz = z + k * step;
            if (std::abs(wx) < WORLD_RADIUS - 32 && std::abs(wz) < WORLD_RADIUS - 32 && visit(wx, wz)) return true;
        }
    return false;
}
// Where to arrive near a place, if possible in the same biome: in a clearing, or
// else anywhere under open sky, on dry ground or else on the water, and not in deep snow.
inline Place landing_near(SquareCache &squares, int x, int z) {
    const auto biome = [&](int wx, int wz) { const Square &s = squares.around(wx, wz); return s.biome_at(wx - s.x, wz - s.z); };
    const auto is_open = [&](int wx, int wz) {
        const Square &s = squares.around(wx, wz);
        bool open = !s.mouth[(wz - s.z) * Square::SIZE + wx - s.x];
        // Wide crowns grow into each other and still leave gaps, so every block counts.
        features_near(squares, wx, wz, 1, 1, [&](const Feature &f) {
            if (open) build_feature(f, [&](int dx, int, int dz, uint16_t) { open = open && (f.x + dx != wx || f.z + dz != wz); });
        });
        return open;
    };
    const auto is_dry = [&](int wx, int wz) { const Square &s = squares.around(wx, wz); return s.top_at(wx - s.x, wz - s.z) >= SEA - 1; };
    const auto is_firm = [&](int wx, int wz) { return drift_depth(squares.seed, biome(wx, wz), wx, wz) == 0; };
    const Biome wanted = biome(x, z);
    Place p;
    for (const int rule : { 0, 1, 2, 3 }) {
        p.found = search_around(x, z, 24, 1, [&](int wx, int wz) {
            p.x = wx; p.z = wz;
            return (rule == 3 || biome(wx, wz) == wanted) && (rule == 0 ? is_clearing(squares, wx, wz) : (rule > 1 || is_dry(wx, wz)) && is_firm(wx, wz) && is_open(wx, wz));
        });
        if (p.found) break;
    }
    const Square &s = squares.around(p.x, p.z);
    p.y = std::max({ s.top_at(p.x - s.x, p.z - s.z), SEA - 1, iceberg_at(squares.seed, s.biome_at(p.x - s.x, p.z - s.z), p.x, p.z).top - 1 }) + 1;
    return p;
}
// The nearest spot well inside a biome.
inline Place find_biome(uint32_t seed, Biome wanted, int x, int z) {
    Place p;
    // Large patches first. Rare biomes get a second look on a finer grid.
    for (const int step : { 48, 16 }) {
        const auto is_there = [&](int wx, int wz) { return biome_of(climate_at(seed, wx, wz)) == wanted; };
        if (search_around(x, z, 2 * WORLD_RADIUS / step, step, [&](int wx, int wz) {
                p.x = wx; p.z = wz;
                return is_there(wx, wz) && is_there(wx + step / 2, wz) && is_there(wx - step / 2, wz) && is_there(wx, wz + step / 2) && is_there(wx, wz - step / 2);
            })) { p.found = true; return p; }
    }
    return p;
}
constexpr bool is_cave_biome(Biome b) { return b == LUSH_CAVES || b == DRIPSTONE_CAVES || b == DEEP_DARK; }
// Where to arrive in the nearest hall of a biome of caves: on level, dry ground.
inline Place find_cave(SquareCache &squares, Biome wanted, int near_x, int near_z) {
    Place p;
    const auto is_good = [&](int x, int z) {
        const Square &s = squares.around(x, z);
        const int i = x - s.x, k = z - s.z, at = k * Square::SIZE + i;
        const Span hall = s.hollows[HALL][at];
        if (hall.top - hall.floor < 6 || s.pond[at] != 0 || s.biome_at(i, hall.floor, k) != wanted) return false;
        uint16_t blocks[4 * 3 * 3]{};
        const BlockBox box{ x - 1, hall.floor - 1, z - 1, 3, 4, 3, blocks };
        build_overworld_box(squares, box);
        for (int c = z - 1; c <= z + 1; ++c) for (int a = x - 1; a <= x + 1; ++a) {
            if (!is_cube(box.at(a, hall.floor - 1, c))) return false;
            for (int y = hall.floor; y < hall.floor + 3; ++y) if (is_solid(box.at(a, y, c)) || shape_of(box.at(a, y, c)) == Shape::LIQUID) return false;
        }
        p = { x, hall.floor, z, true };
        return true;
    };
    // Look for halls first: that takes only a few noises.
    search_around(near_x, near_z, 2 * WORLD_RADIUS / 32, 32, [&](int x, int z) {
        const Hall h = hall_of(hall_noise(squares.seed, x, z), hall_height(squares.seed, x, z));
        if (h.size < 10 * 256) return false;
        const Climate c = climate_at(squares.seed, x, z);
        return cave_climate(c.humidity, c.continents, c.erosion).at(h.floor() >> 8, OCEAN) == wanted && search_around(x, z, 10, 1, is_good);
    });
    return p;
}
constexpr bool is_mild(Biome b) {
    return b == PLAINS || b == SUNFLOWER_PLAINS || b == FOREST || b == FLOWER_FOREST || b == BIRCH_FOREST || b == OLD_BIRCH_FOREST || b == MEADOW || b == TAIGA || b == SAVANNA;
}
inline Place overworld_spawn(SquareCache &squares) {
    Place p;
    search_around(0, 0, 120, 16, [&](int wx, int wz) {
        if (!is_mild(squares.around(wx, wz).biome_at(wx & 15, wz & 15)) || !is_clearing(squares, wx, wz)) return false;
        p = landing_near(squares, wx, wz);
        return true;
    });
    return p;
}

// ---- Colours ----------------------------------------------------

// Describes the columns of one render region to the mesher: how the biomes colour
// grass, leaves and water, blended across borders, and where the sky begins.
inline void describe_overworld(SquareCache &squares, int x, int y, int z, Surroundings &place) {
    constexpr int STEP = 4, POINTS = REGION / STEP + 1, WIDE = POINTS + 2;
    place.height = y;
    place.lowest = WORLD_TOP;
    for (int k = 0; k < REGION_SIDE; ++k) for (int i = 0; i < REGION_SIDE; ++i) {
        const Square &s = squares.around(x + i - 1, z + k - 1);
        place.lowest = std::min(place.lowest, s.top_at(x + i - 1 - s.x, z + k - 1 - s.z) + 1);
    }
    int raw[WIDE * WIDE][3][3], smooth[POINTS * POINTS][3][3];
    for (int k = 0; k < WIDE; ++k) for (int i = 0; i < WIDE; ++i) {
        const int wx = x + (i - 1) * STEP, wz = z + (k - 1) * STEP;
        const Square &s = squares.around(wx, wz);
        const BiomeType &b = BIOMES[s.biome_at(wx - s.x, wz - s.z)];
        int kind = 0;
        for (const uint32_t c : { b.grass, b.leaves, b.water }) {
            for (int part = 0; part < 3; ++part) raw[k * WIDE + i][kind][part] = int(c >> (16 - 8 * part) & 255);
            ++kind;
        }
    }
    for (int k = 0; k < POINTS; ++k) for (int i = 0; i < POINTS; ++i) for (int kind = 0; kind < 3; ++kind) for (int part = 0; part < 3; ++part) {
        int sum = 0;
        for (int b = 0; b < 3; ++b) for (int a = 0; a < 3; ++a) sum += raw[(k + b) * WIDE + i + a][kind][part];
        smooth[k * POINTS + i][kind][part] = sum;
    }
    for (int k = 0; k < Surroundings::POINTS; ++k) for (int i = 0; i < Surroundings::POINTS; ++i) {
        const int gi = std::min(i / STEP, POINTS - 2), gk = std::min(k / STEP, POINTS - 2), u = i - gi * STEP, w = k - gk * STEP;
        for (int kind = 0; kind < 3; ++kind) for (int part = 0; part < 3; ++part) {
            const auto at = [&](int a, int b) { return smooth[(gk + b) * POINTS + gi + a][kind][part]; };
            place.colours[kind][k * Surroundings::POINTS + i][part] =
                    uint8_t((at(0, 0) * (STEP - u) * (STEP - w) + at(1, 0) * u * (STEP - w) + at(0, 1) * (STEP - u) * w + at(1, 1) * u * w) / (9 * STEP * STEP));
        }
    }
}
} // namespace cairn
