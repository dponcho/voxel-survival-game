#pragma once
#include "noise.h"

namespace cairn {
// Every biome of Java Edition 1.19, in the order it will be finished: name in code,
// name in the game, the Java version that brought it (1.8 stands for "by then"),
// whether it is built yet, and the colours of its grass, leaves and water.
#define CAIRN_BIOMES(X) \
    X(OCEAN, "Ocean", 8, true, 0x86b75a, 0x639a40, 0x3a6cd0) \
    X(DEEP_OCEAN, "Deep ocean", 8, true, 0x86b75a, 0x639a40, 0x3562c4) \
    X(FROZEN_OCEAN, "Frozen ocean", 8, true, 0x7fae8c, 0x5e9271, 0x3a50bf) \
    X(RIVER, "River", 8, true, 0x86b75a, 0x639a40, 0x3f74d4) \
    X(FROZEN_RIVER, "Frozen river", 8, true, 0x7fae8c, 0x5e9271, 0x3a50bf) \
    X(BEACH, "Beach", 8, true, 0x8dba58, 0x6d9f41, 0x3f74d4) \
    X(SNOWY_BEACH, "Snowy beach", 8, true, 0x7fae8c, 0x5e9271, 0x3a5cc8) \
    X(STONY_SHORE, "Stony shore", 8, true, 0x84b27a, 0x62965a, 0x3a6cd0) \
    X(PLAINS, "Plains", 8, true, 0x8fbb58, 0x6fa243, 0x3f74d4) \
    X(SUNFLOWER_PLAINS, "Sunflower plains", 8, true, 0x93bd56, 0x73a440, 0x3f74d4) \
    X(SNOWY_PLAINS, "Snowy plains", 8, true, 0x7fae8c, 0x5e9271, 0x3a5cc8) \
    X(ICE_SPIKES, "Ice spikes", 8, true, 0x7fae8c, 0x5e9271, 0x3a50bf) \
    X(DESERT, "Desert", 8, true, 0xbdb257, 0xa89c33, 0x3a80c8) \
    X(SWAMP, "Swamp", 8, true, 0x6d7a41, 0x64723a, 0x5a7358) \
    X(FOREST, "Forest", 8, true, 0x7ab65a, 0x589c38, 0x3f74d4) \
    X(FLOWER_FOREST, "Flower forest", 8, true, 0x7ebb58, 0x5ca136, 0x3f78d8) \
    X(BIRCH_FOREST, "Birch forest", 8, true, 0x88b768, 0x69a04a, 0x3f74d4) \
    X(OLD_BIRCH_FOREST, "Old growth birch forest", 8, true, 0x88b768, 0x69a04a, 0x3f74d4) \
    X(DARK_FOREST, "Dark forest", 8, true, 0x5b8a3e, 0x47782a, 0x3a68b8) \
    X(TAIGA, "Taiga", 8, true, 0x83b07e, 0x64975c, 0x3a68c0) \
    X(SNOWY_TAIGA, "Snowy taiga", 8, true, 0x7fae8c, 0x5e9271, 0x3a50bf) \
    X(OLD_PINE_TAIGA, "Old growth pine taiga", 8, true, 0x86b178, 0x679856, 0x3a68c0) \
    X(OLD_SPRUCE_TAIGA, "Old growth spruce taiga", 8, true, 0x83b07e, 0x64975c, 0x3a68c0) \
    X(SAVANNA, "Savanna", 8, true, 0xb9b155, 0xa79c30, 0x4080c4) \
    X(SAVANNA_PLATEAU, "Savanna plateau", 8, true, 0xb9b155, 0xa79c30, 0x4080c4) \
    X(WINDSWEPT_SAVANNA, "Windswept savanna", 8, true, 0xb9b155, 0xa79c30, 0x4080c4) \
    X(WINDSWEPT_HILLS, "Windswept hills", 8, true, 0x87b384, 0x68985f, 0x3a68c0) \
    X(WINDSWEPT_GRAVELLY_HILLS, "Windswept gravelly hills", 8, true, 0x87b384, 0x68985f, 0x3a68c0) \
    X(WINDSWEPT_FOREST, "Windswept forest", 8, true, 0x87b384, 0x68985f, 0x3a68c0) \
    X(JUNGLE, "Jungle", 8, true, 0x5cbf40, 0x35ad1c, 0x2f80c8) \
    X(SPARSE_JUNGLE, "Sparse jungle", 8, true, 0x68c044, 0x42b024, 0x2f80c8) \
    X(BADLANDS, "Badlands", 8, true, 0x918050, 0x9c8150, 0x4a78b8) \
    X(WOODED_BADLANDS, "Wooded badlands", 8, true, 0x918050, 0x9c8150, 0x4a78b8) \
    X(ERODED_BADLANDS, "Eroded badlands", 8, true, 0x918050, 0x9c8150, 0x4a78b8) \
    X(MUSHROOM_FIELDS, "Mushroom fields", 8, true, 0x58be42, 0x33ac1f, 0x4a68b0) \
    X(NETHER_WASTES, "Nether wastes", 8, true, 0xbdb257, 0xa89c33, 0x3f74d4) \
    X(THE_END_BIOME, "The End", 8, true, 0x86b75a, 0x639a40, 0x5a5ab8) \
    X(WARM_OCEAN, "Warm ocean", 13, true, 0x86b75a, 0x639a40, 0x3fbede) \
    X(LUKEWARM_OCEAN, "Lukewarm ocean", 13, true, 0x86b75a, 0x639a40, 0x3f9ce0) \
    X(DEEP_LUKEWARM_OCEAN, "Deep lukewarm ocean", 13, true, 0x86b75a, 0x639a40, 0x3a8ed4) \
    X(COLD_OCEAN, "Cold ocean", 13, true, 0x84b27a, 0x62965a, 0x3658c8) \
    X(DEEP_COLD_OCEAN, "Deep cold ocean", 13, true, 0x84b27a, 0x62965a, 0x3250bc) \
    X(DEEP_FROZEN_OCEAN, "Deep frozen ocean", 13, true, 0x7fae8c, 0x5e9271, 0x3448b4) \
    X(MEADOW, "Meadow", 18, true, 0x7fb96c, 0x5f9f4c, 0x2f68c8) \
    X(GROVE, "Grove", 18, true, 0x7fae8c, 0x5e9271, 0x3a5cc8) \
    X(SNOWY_SLOPES, "Snowy slopes", 18, true, 0x7fae8c, 0x5e9271, 0x3a5cc8) \
    X(FROZEN_PEAKS, "Frozen peaks", 18, true, 0x7fae8c, 0x5e9271, 0x3a5cc8) \
    X(JAGGED_PEAKS, "Jagged peaks", 18, true, 0x7fae8c, 0x5e9271, 0x3a5cc8) \
    X(STONY_PEAKS, "Stony peaks", 18, true, 0x97b75c, 0x7a9f42, 0x3f74d4) \
    X(BAMBOO_JUNGLE, "Bamboo jungle", 14, false, 0x5cbf40, 0x35ad1c, 0x2f80c8) \
    X(SOUL_SAND_VALLEY, "Soul sand valley", 16, false, 0xbdb257, 0xa89c33, 0x3f74d4) \
    X(CRIMSON_FOREST, "Crimson forest", 16, false, 0xbdb257, 0xa89c33, 0x3f74d4) \
    X(WARPED_FOREST, "Warped forest", 16, false, 0xbdb257, 0xa89c33, 0x3f74d4) \
    X(BASALT_DELTAS, "Basalt deltas", 16, false, 0xbdb257, 0xa89c33, 0x3f74d4) \
    X(SMALL_END_ISLANDS, "Small End islands", 9, false, 0x86b75a, 0x639a40, 0x5a5ab8) \
    X(END_MIDLANDS, "End midlands", 9, false, 0x86b75a, 0x639a40, 0x5a5ab8) \
    X(END_HIGHLANDS, "End highlands", 9, false, 0x86b75a, 0x639a40, 0x5a5ab8) \
    X(END_BARRENS, "End barrens", 9, false, 0x86b75a, 0x639a40, 0x5a5ab8) \
    X(LUSH_CAVES, "Lush caves", 18, false, 0x86b75a, 0x639a40, 0x3f74d4) \
    X(DRIPSTONE_CAVES, "Dripstone caves", 18, false, 0x86b75a, 0x639a40, 0x3f74d4) \
    X(MANGROVE_SWAMP, "Mangrove swamp", 19, false, 0x6d7a41, 0x7f9c35, 0x3a7a6a) \
    X(DEEP_DARK, "Deep dark", 19, false, 0x86b75a, 0x639a40, 0x3f74d4)

enum Biome : uint8_t {
#define X(id, name, since, built, grass, leaves, water) id,
    CAIRN_BIOMES(X)
#undef X
    BIOME_COUNT
};
struct BiomeType {
    const char *name;
    int since;
    bool built;
    uint32_t grass, leaves, water;
};
inline constexpr BiomeType BIOMES[BIOME_COUNT] = {
#define X(id, name, since, built, grass, leaves, water) { name, since, built, grass, leaves, water },
    CAIRN_BIOMES(X)
#undef X
};

// A spot to arrive at. Y is the first free block above the ground.
struct Place { int x = 0, y = 0, z = 0; bool found = false; };

// Which of the three worlds a biome belongs to: 0 for the overworld, 1 for the Nether, 2 for the End.
constexpr int dimension_of(Biome b) {
    switch (b) {
        case NETHER_WASTES: case SOUL_SAND_VALLEY: case CRIMSON_FOREST: case WARPED_FOREST: case BASALT_DELTAS: return 1;
        case THE_END_BIOME: case SMALL_END_ISLANDS: case END_MIDLANDS: case END_HIGHLANDS: case END_BARRENS: return 2;
        default: return 0;
    }
}

// The five slow fields that decide both the shape of the land and its biome, as in
// Java Edition since 1.18. All run from about -ONE to ONE.
struct Climate {
    int64_t temperature, humidity;
    int64_t continents; // From deep sea to far inland.
    int64_t erosion;    // From high mountains to flat lowland.
    int64_t ridges;     // Rivers run where this is zero, crests where it is two thirds.
};
// Sums noises of shrinking periods. "scale" sets how far the result spreads.
template <int N>
inline int64_t noise_stack(uint32_t seed, int x, int z, const int (&periods)[N], const int (&weights)[N], int scale) {
    int64_t sum = 0;
    for (int i = 0; i < N; ++i) sum += noise2(seed + uint32_t(i) * 0x9E3779B9u, x + 37 * i, z + 91 * i, periods[i]) * weights[i];
    return sum * scale / 10000;
}
inline Climate climate_at(uint32_t seed, int x, int z) {
    // Bend the coordinates, so that borders and coasts wander.
    const int bx = x + int((70 * noise2(seed ^ 0x101u, x, z, 430) + 22 * noise2(seed ^ 0x102u, x, z, 110) + 6 * noise2(seed ^ 0x103u, x, z, 31)) / ONE);
    const int bz = z + int((70 * noise2(seed ^ 0x104u, x, z, 430) + 22 * noise2(seed ^ 0x105u, x, z, 110) + 6 * noise2(seed ^ 0x106u, x, z, 31)) / ONE);
    Climate c;
    c.temperature = noise_stack(seed ^ 0x111u, bx, bz, { 1700, 520 }, { 100, 35 }, 134);
    c.humidity = noise_stack(seed ^ 0x112u, bx, bz, { 760, 300 }, { 100, 45 }, 128);
    c.continents = noise_stack(seed ^ 0x113u, bx, bz, { 1500, 620, 240, 90 }, { 100, 50, 25, 10 }, 116) + 7000;
    c.erosion = noise_stack(seed ^ 0x114u, bx, bz, { 1300, 540, 200 }, { 100, 50, 20 }, 118);
    c.ridges = noise_stack(seed ^ 0x115u, bx, bz, { 460, 190, 70 }, { 100, 40, 14 }, 118);
    return c;
}
// Folds the ridge field: -ONE in a river bed, ONE on a crest.
inline int64_t peaks_and_valleys(int64_t ridges) {
    const int64_t up = 3 * (ridges < 0 ? -ridges : ridges) - 2 * ONE;
    return ONE - (up < 0 ? -up : up);
}

constexpr int64_t part(double value) { return int64_t(value * 65536.0 + (value < 0 ? -0.5 : 0.5)); }
template <int N>
inline int level_of(int64_t value, const int64_t (&limits)[N]) {
    int level = 0;
    while (level < N && value >= limits[level]) ++level;
    return level;
}
inline constexpr int64_t TEMPERATURE_LEVELS[4] = { part(-0.45), part(-0.15), part(0.2), part(0.55) };
inline constexpr int64_t HUMIDITY_LEVELS[4] = { part(-0.35), part(-0.1), part(0.1), part(0.3) };
inline constexpr int64_t EROSION_LEVELS[6] = { part(-0.78), part(-0.375), part(-0.2225), part(0.05), part(0.45), part(0.55) };
inline constexpr int64_t VALLEY_LEVELS[4] = { part(-0.85), part(-0.2), part(0.2), part(0.7) };
// Mushroom island, deep sea, sea, coast, near, middle and far inland.
inline constexpr int64_t INLAND_LEVELS[6] = { part(-1.05), part(-0.455), part(-0.19), part(-0.11), part(0.03), part(0.3) };

// Which biome a climate gives, by the same rules as Java Edition 1.18 and 1.19. The
// biomes known from 1.8 all have their place in them.
class BiomePicker {
public:
    explicit BiomePicker(const Climate &c) :
            t(level_of(c.temperature, TEMPERATURE_LEVELS)), h(level_of(c.humidity, HUMIDITY_LEVELS)), e(level_of(c.erosion, EROSION_LEVELS)),
            land(level_of(c.continents, INLAND_LEVELS)), valley(level_of(peaks_and_valleys(c.ridges), VALLEY_LEVELS)), other(c.ridges > 0) {}

    Biome pick() const {
        constexpr Biome seas[2][5] = { { DEEP_FROZEN_OCEAN, DEEP_COLD_OCEAN, DEEP_OCEAN, DEEP_LUKEWARM_OCEAN, WARM_OCEAN },
            { FROZEN_OCEAN, COLD_OCEAN, OCEAN, LUKEWARM_OCEAN, WARM_OCEAN } };
        if (land == 0) return MUSHROOM_FIELDS;
        if (land <= AT_SEA) return seas[land - 1][t];
        switch (valley) {
            case 0: return in_valley();
            case 1: return low();
            case 2: return middling();
            case 3: return high();
            default: return peak();
        }
    }

private:
    enum { AT_SEA = 2, ON_COAST = 3, NEAR_COAST = 4, INLAND = 5, FAR_INLAND = 6 };
    int t, h, e, land, valley;
    bool other; // Which of two variants grows here.

    Biome ordinary() const {
        constexpr Biome usual[5][5] = {
            { SNOWY_PLAINS, SNOWY_PLAINS, SNOWY_PLAINS, SNOWY_TAIGA, TAIGA },
            { PLAINS, PLAINS, FOREST, TAIGA, OLD_SPRUCE_TAIGA },
            { FLOWER_FOREST, PLAINS, FOREST, BIRCH_FOREST, DARK_FOREST },
            { SAVANNA, SAVANNA, FOREST, JUNGLE, JUNGLE },
            { DESERT, DESERT, DESERT, DESERT, DESERT } };
        constexpr Biome variant[5][5] = {
            { ICE_SPIKES, SNOWY_PLAINS, SNOWY_TAIGA, SNOWY_TAIGA, TAIGA },
            { PLAINS, PLAINS, FOREST, TAIGA, OLD_PINE_TAIGA },
            { SUNFLOWER_PLAINS, PLAINS, FOREST, OLD_BIRCH_FOREST, DARK_FOREST },
            { SAVANNA, SAVANNA, PLAINS, SPARSE_JUNGLE, BAMBOO_JUNGLE },
            { DESERT, DESERT, DESERT, DESERT, DESERT } };
        return other ? variant[t][h] : usual[t][h];
    }
    Biome badlands() const { return h < 2 ? (other ? ERODED_BADLANDS : BADLANDS) : h < 3 ? BADLANDS : WOODED_BADLANDS; }
    Biome plateau() const {
        constexpr Biome usual[5][5] = {
            { SNOWY_PLAINS, SNOWY_PLAINS, SNOWY_PLAINS, SNOWY_TAIGA, SNOWY_TAIGA },
            { MEADOW, MEADOW, FOREST, TAIGA, OLD_SPRUCE_TAIGA },
            { MEADOW, MEADOW, MEADOW, MEADOW, DARK_FOREST },
            { SAVANNA_PLATEAU, SAVANNA_PLATEAU, FOREST, FOREST, JUNGLE },
            { BADLANDS, BADLANDS, BADLANDS, WOODED_BADLANDS, WOODED_BADLANDS } };
        constexpr Biome variant[5][5] = {
            { ICE_SPIKES, SNOWY_PLAINS, SNOWY_PLAINS, SNOWY_TAIGA, SNOWY_TAIGA },
            { MEADOW, MEADOW, MEADOW, MEADOW, OLD_PINE_TAIGA },
            { MEADOW, MEADOW, FOREST, BIRCH_FOREST, DARK_FOREST },
            { SAVANNA_PLATEAU, SAVANNA_PLATEAU, FOREST, FOREST, JUNGLE },
            { ERODED_BADLANDS, ERODED_BADLANDS, BADLANDS, WOODED_BADLANDS, WOODED_BADLANDS } };
        return other ? variant[t][h] : usual[t][h];
    }
    Biome windswept() const {
        if (t > 2) return ordinary();
        if (h > 2) return WINDSWEPT_FOREST;
        return t < 2 && h < 2 ? WINDSWEPT_GRAVELLY_HILLS : WINDSWEPT_HILLS;
    }
    Biome windswept_savanna_or(Biome b) const { return t > 1 && h < 4 && other ? WINDSWEPT_SAVANNA : b; }
    Biome beach() const { return t == 0 ? SNOWY_BEACH : t == 4 ? DESERT : BEACH; }
    Biome windswept_coast() const { return windswept_savanna_or(other ? ordinary() : beach()); }
    Biome slope() const { return t > 2 ? plateau() : h < 2 ? SNOWY_SLOPES : GROVE; }
    Biome summit() const { return t < 3 ? (other ? FROZEN_PEAKS : JAGGED_PEAKS) : t == 3 ? STONY_PEAKS : badlands(); }
    Biome ordinary_or_badlands() const { return t == 4 ? badlands() : ordinary(); }
    Biome lower_mountain() const { return t == 0 ? slope() : ordinary_or_badlands(); }
    Biome river() const { return t == 0 ? FROZEN_RIVER : RIVER; }
    Biome wetland() const { return t < 3 ? SWAMP : MANGROVE_SWAMP; }

    Biome in_valley() const {
        if (land == ON_COAST && e < 2 && !other) return STONY_SHORE;
        if (land >= INLAND && e < 2) return lower_mountain();
        if (land >= NEAR_COAST && e == 6 && t > 0) return wetland();
        return river();
    }
    Biome low() const {
        if (land == ON_COAST) return e < 3 ? STONY_SHORE : e == 5 ? windswept_coast() : beach();
        if (e == 6 && t > 0) return wetland();
        if (e < 2) return lower_mountain();
        if (e < 4) return land == NEAR_COAST ? ordinary() : ordinary_or_badlands();
        return e == 5 && land == NEAR_COAST ? windswept_savanna_or(ordinary()) : ordinary();
    }
    Biome middling() const {
        if (land == ON_COAST) {
            if (e < 3) return STONY_SHORE;
            if (e == 5) return windswept_coast();
            return e == 3 || other ? ordinary() : beach();
        }
        if (e == 6) return t > 0 ? wetland() : ordinary();
        if (e == 0) return slope();
        if (e == 1) return land < FAR_INLAND ? lower_mountain() : t == 0 ? slope() : plateau();
        if (e == 2) return land == NEAR_COAST ? ordinary() : land == INLAND ? ordinary_or_badlands() : plateau();
        if (e == 3) return land == NEAR_COAST ? ordinary() : ordinary_or_badlands();
        if (e == 5) return land == NEAR_COAST ? windswept_savanna_or(ordinary()) : windswept();
        return ordinary();
    }
    Biome high() const {
        if (e < 2 && land == ON_COAST) return ordinary();
        if (e == 0) return land == NEAR_COAST ? slope() : summit();
        if (e == 1) return land == NEAR_COAST ? lower_mountain() : slope();
        if (e == 2) return land >= INLAND ? plateau() : ordinary();
        if (e == 3) return land == FAR_INLAND ? plateau() : land == INLAND ? ordinary_or_badlands() : ordinary();
        if (e == 5) return land >= INLAND ? windswept() : windswept_savanna_or(ordinary());
        return ordinary();
    }
    Biome peak() const {
        if (e == 0) return summit();
        if (e == 1) return land >= INLAND ? summit() : lower_mountain();
        return high();
    }
};
// The nearest thing for biomes that are planned but not built yet.
inline Biome built_biome(Biome b) {
    switch (b) {
        case BAMBOO_JUNGLE: return JUNGLE;
        case MANGROVE_SWAMP: return SWAMP;
        default: return b;
    }
}
inline Biome biome_of(const Climate &c) { return built_biome(BiomePicker(c).pick()); }
} // namespace cairn
