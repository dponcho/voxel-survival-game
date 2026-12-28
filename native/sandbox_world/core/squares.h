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

struct Structure;
// Everything the generator knows about a 16 x 16 square of the world. Boxes of
// blocks are cut from it, so it must not depend on which box asked first.
struct Square {
    static constexpr int NEWEST = 1 << 20;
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
    bool is_old = false;               // It comes from a file, and nothing can be built from it.
    int version = NEWEST;              // Of the generator that has made it.
    bool is_cleared = false;           // Nothing grows any more where something is built.
    bool is_surveyed = false;          // Whether "built" is known.
    std::vector<std::shared_ptr<const Structure>> built; // All that people have built in it, or right beside it.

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
    s.is_old = s.is_cleared = s.is_surveyed = false;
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
    s.is_old = s.is_cleared = true;
    s.is_surveyed = false;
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
// What a file knows about a square that another version of the generator has made: which one, and
// its notes, which are valid until somebody asks again. Without notes it is as good as never seen.
struct Memory { int version = Square::NEWEST; const uint8_t *notes = nullptr; };
using Recall = std::function<Memory(int square_x, int square_z)>;
// Since this version the land itself has stayed the same, and only what people have left there has
// been added. So a square of one of these can be worked out again, and trees and buildings go on
// from it into land that nobody has seen yet.
constexpr int SAME_LAND_SINCE = 6;

class Structures;
// Keeps the squares worked on lately, because the boxes above and below each other
// share them. Not for use by two threads at once. Whoever wants blocks from it needs one at
// least 32 squares wide, because a village is planned by looking at the land far around it.
class SquareCache {
public:
    static constexpr int LEAST = 32;
    Recall recall;
    std::shared_ptr<Structures> structures; // What is built there. See structures.h.
    explicit SquareCache(uint32_t world_seed, int side = 64) : seed(world_seed), veins(world_seed, OVERWORLD_LODES, std::min(side, 32)), mask(side - 1), slots(size_t(side) * side) {}
    const uint32_t seed;
    VeinCache veins; // What lies in the rock of the squares.

    // The square stays valid until one a whole cache width away is asked for.
    Square &at(int square_x, int square_z) {
        auto &slot = slots[size_t(square_z & mask) * (mask + 1) + size_t(square_x & mask)];
        if (slot && slot->x == square_x * Square::SIZE && slot->z == square_z * Square::SIZE) return *slot;
        if (!slot) slot = std::make_unique<Square>();
        const Memory known = recall ? recall(square_x, square_z) : Memory();
        if (known.notes != nullptr && known.version < SAME_LAND_SINCE) read_notes(known.notes, square_x, square_z, *slot);
        else build_square(*slot, seed, square_x, square_z);
        slot->version = known.notes != nullptr ? known.version : Square::NEWEST;
        return *slot;
    }
    Square &around(int x, int z) { return at(floor_div(x, Square::SIZE), floor_div(z, Square::SIZE)); }

private:
    int mask;
    std::vector<std::unique_ptr<Square>> slots;
};

// A box of blocks to fill in. Memory order is Y, then X, then Z, as in the engine.
struct BlockBox {
    int x, y, z, size_x, size_y, size_z;
    uint16_t *blocks;
    bool contains(int wx, int wy, int wz) const { return wx >= x && wy >= y && wz >= z && wx < x + size_x && wy < y + size_y && wz < z + size_z; }
    uint16_t &at(int wx, int wy, int wz) const { return blocks[(wy - y) + size_y * ((wx - x) + size_x * (wz - z))]; }
};

// Whether there is air at a place, as far as the sky and the caves go. The undersides of
// overhanging cliffs do not count, and neither does what grows in caves.
inline bool is_open(SquareCache &squares, int x, int y, int z) {
    const Square &s = squares.around(x, z);
    const int i = x - s.x, k = z - s.z, at = k * Square::SIZE + i;
    if (y > s.top_at(i, k)) return y >= SEA || s.mouth[at];
    for (int n = 0; n < HOLLOWS; ++n) if (const Span &h = s.hollows[n][at]; y < h.top && y >= h.floor) return y > LAVA_LEVEL;
    return false;
}
} // namespace cairn
