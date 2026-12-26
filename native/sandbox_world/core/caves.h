#pragma once
#include "biomes.h"
#include "blocks.h"
#include <algorithm>
#include <cstdlib>

namespace cairn {
// What lies under the overworld: tunnels, ravines, wide halls with pillars and ponds
// in them, and the biomes of caves. Like the land above, all of it is worked out for
// one column of blocks at a time. A column knows its hollows as spans of free cells.
constexpr int TUNNELS = 3; // Networks of them, stacked above each other.
enum Hollow { RAVINE = TUNNELS, HALL, HOLLOWS };
constexpr int LAVA_LEVEL = -54; // Hollows are filled with lava up to here.
constexpr int DEEPSLATE_TOP = 8; // Above this there is no deepslate, and below zero nothing else.

struct Span {
    int16_t floor = 0, top = 0; // The first free cell, and the first solid one above it.
    bool is_open() const { return top > floor; }
};

// Where the biomes of caves lie. As in Java Edition they follow the climate of the
// land above: lush where it is humid, dripstone far inland, and the deep dark
// under mountains.
struct CaveClimate {
    bool lush = false, dripstone = false, dark = false;
    uint8_t light = 0; // Made lush caves a little brighter before the game had real light. Files still keep it.
    Biome at(int y, Biome above) const { return dark && y < 0 ? DEEP_DARK : lush ? LUSH_CAVES : dripstone ? DRIPSTONE_CAVES : above; }
};
constexpr CaveClimate cave_climate(int64_t humidity, int64_t continents, int64_t erosion) {
    CaveClimate c;
    c.lush = humidity > part(0.5) && continents > part(-0.11);
    c.dripstone = !c.lush && continents > part(0.66);
    c.dark = erosion < EROSION_LEVELS[1] && continents > part(-0.11);
    c.light = c.lush ? uint8_t(std::min<int64_t>((humidity - part(0.5)) * 800 >> 16, 48)) : 0;
    return c;
}

// ---- Halls ----------------------------------------------------------------

// Heights are counted in 256ths of a block.
struct Hall {
    int size;   // How high it is between floor and ceiling. Below zero there is none.
    int middle; // The height of its widest part.
    int floor() const { return middle - size * 2 / 5; }
    int ceiling() const { return middle + size * 3 / 5; }
};
constexpr int HALL_ROOM = 24 * 256; // No hall is higher.
inline int64_t hall_noise(uint32_t seed, int x, int z) { return noise2(seed ^ 0x341u, x, z, 150) + noise2(seed ^ 0x342u, x, z, 47) / 3; }
inline int64_t hall_height(uint32_t seed, int x, int z) { return -14 * 256 + (26 * 256 * noise2(seed ^ 0x343u, x, z, 190) >> 16); }
inline Hall hall_of(int64_t noise, int64_t height) { return { int(std::min<int64_t>((noise - part(0.17)) * 110 * 256 >> 16, HALL_ROOM)), int(height) }; }

// Ponds lie in halls, at most one in every cell of a grid. The ground around a pond
// is levelled, so that it holds the water.
struct Pond {
    int x = 0, z = 0, radius = 0; // No pond if zero.
    int level = 0;                // The first free cell above it.
    bool molten = false;          // It is of lava.
    uint32_t roll = 0;
};
constexpr int POND_CELL = 36, POND_REACH = 10, POND_DEPTH = 3; // The reach includes the shore. Two of them never meet.
inline Pond pond_in(uint32_t seed, int cell_x, int cell_z) {
    Pond p;
    p.roll = hash_cell(seed ^ 0x351u, cell_x, cell_z);
    p.x = cell_x * POND_CELL + int(p.roll % (POND_CELL - 2 * POND_REACH));
    p.z = cell_z * POND_CELL + int((p.roll >> 8) % (POND_CELL - 2 * POND_REACH));
    const Hall h = hall_of(hall_noise(seed, p.x, p.z), hall_height(seed, p.x, p.z));
    if (h.size < 9 * 256) return p;
    p.level = h.floor() >> 8;
    p.radius = 3 + int(p.roll >> 16) % 4;
    p.molten = p.level < -16 && p.roll >> 30 == 0;
    return p;
}

// ---- What covers them -----------------------------------------------------

// Writes into one column of blocks, or only into the part of it that is asked for.
struct ColumnWriter {
    uint16_t *cell; // Indexed by height.
    int first, last;
    bool has(int y) const { return y >= first && y <= last; }
    void put(int y, uint16_t block) const { if (has(y)) cell[y] = block; }
    void fill(int from, int to, uint16_t block) const { for (int y = std::max(first, from); y < std::min(last + 1, to); ++y) cell[y] = block; }
};

// Covers the floor and the ceiling of a hollow in one of the cave biomes. There is no
// ceiling where it is open above, and the floor stays as it is where a pond is.
inline void dress_hollow(const ColumnWriter &out, uint32_t seed, Biome biome, int x, int z, Span s, bool open_above, bool pond) {
    if (biome != LUSH_CAVES && biome != DRIPSTONE_CAVES && biome != DEEP_DARK) return;
    const int height = s.top - s.floor, ground = s.floor - 1;
    const uint32_t roll = hash_cell(seed ^ uint32_t(0x361 + s.floor), x, z);
    const int pick = int(roll % 1000), other = int(roll >> 10) % 1000;
    const int64_t patch = noise2(seed ^ 0x362u, x + 5 * s.floor / 16, z, 14) + noise2(seed ^ 0x363u, x, z, 5) / 4;
    if (biome == LUSH_CAVES) {
        if (patch > part(-0.2) && !pond) {
            out.fill(ground - 1, s.floor, MOSS);
            if (height > 2) {
                if (pick < 42) out.put(s.floor, pick < 28 ? AZALEA : FLOWERING_AZALEA);
                else if (pick < 62) out.put(s.floor, SMALL_DRIPLEAF);
                else if (pick < 330) out.put(s.floor, GRASS);
                else if (pick < 370) out.put(s.floor, TALL_GRASS);
                else if (pick < 540) out.put(s.floor, MOSS_COVER);
            }
        }
        if (open_above) return;
        if (patch > part(-0.32)) out.fill(s.top, s.top + 1, MOSS);
        // Vines leave room to walk below them.
        const int longest = std::min(height - 3, 9);
        if (longest <= 0) return;
        if (other < 105) for (int n = 0, length = 1 + int(roll >> 21) % longest; n < length; ++n)
            out.put(s.top - 1 - n, (hash_cell(roll, n, 0) & 3) == 0 ? GLOW_BERRIES : CAVE_VINES);
        else if (other < 116) out.put(s.top - 1, SPORE_BLOSSOM);
        else if (other < 150) out.put(s.top - 1, HANGING_ROOTS);
    } else if (biome == DRIPSTONE_CAVES) {
        if (patch > part(-0.05) && !pond) out.fill(ground - 1, s.floor, DRIPSTONE);
        if (open_above) return;
        if (patch > part(-0.12)) out.fill(s.top, s.top + 2, DRIPSTONE);
        // Stalactites and stalagmites stand in clusters, longest in the middle.
        const int64_t crowd = noise2(seed ^ 0x364u, x, z, 17) - part(0.12);
        if (crowd < 0 || height < 3 || pick >= 380) return;
        const int most = 1 + int(std::min<int64_t>(crowd * 16 >> 16, 5));
        int down = int(roll >> 20) % (most + 1), up = int(roll >> 24) % (most + 1);
        if (pond) up = 0;
        if (down + up >= height) down = up = 0; // One could not pass.
        out.fill(s.top - down, s.top, STALACTITE);
        if (down > 0) out.put(s.top - down, STALACTITE_TIP);
        out.fill(s.floor, s.floor + up, STALAGMITE);
        if (up > 0) out.put(s.floor + up - 1, STALAGMITE_TIP);
    } else if (biome == DEEP_DARK) {
        const int64_t spread = noise2(seed ^ 0x365u, x, z, 26) + noise2(seed ^ 0x366u, x, z, 7) / 3;
        if (pond) return;
        if (spread > part(0.02)) {
            out.put(ground, pick < 4 ? SCULK_CATALYST : SCULK);
            if (height > 2 && pick >= 10 && pick < 34) out.put(s.floor, pick < 14 ? SCULK_SHRIEKER : SCULK_SENSOR);
        } else if (spread > part(-0.1) && pick < 600) out.put(s.floor, SCULK_VEIN);
        if (!open_above && spread > part(0.16)) out.put(s.top, SCULK);
    }
}
} // namespace cairn
