#pragma once
#include "block_mesh.h"
#include "skyline.h"
#include "structures.h"
#include <functional>
#include <vector>

namespace cairn {
// ---- Blocks ---------------------------------------------------------------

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
        for (int sx = floor_div(x - MAX_FEATURE_REACH, Square::SIZE); sx * Square::SIZE < x + size_x + MAX_FEATURE_REACH; ++sx) {
            Square &s = squares.at(sx, sz);
            if (!s.is_cleared) clear_for_structures(squares, s);
            for (const Feature &f : s.features) {
                const int reach = FEATURE_REACH[f.kind].across;
                if (f.x + reach >= x && f.z + reach >= z && f.x - reach < x + size_x && f.z - reach < z + size_z) visit(f);
            }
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

inline void build_overworld_box(SquareCache &squares, const BlockBox &box);
// From which height up nothing takes light away from the columns of a square, along X
// first. It gives what a look at all the blocks would give, only much quicker.
inline void overworld_skyline(SquareCache &squares, int square_x, int square_z, Skyline &open_from, Roofs *roofs = nullptr) {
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
    // Buildings have too many shapes for that. Where one stands, all blocks are looked at after all.
    if (structures_near(squares, s.x, s.z, SIZE, SIZE, true).empty()) return;
    look_for_sky(WORLD_BOTTOM, (WORLD_TOP - WORLD_BOTTOM) / CUBE, [&](int number, uint16_t *blocks) {
        std::fill_n(blocks, CUBE_CELLS, uint16_t(AIR));
        build_overworld_box(squares, { s.x, WORLD_BOTTOM + number * CUBE, s.z, SIZE, SIZE, SIZE, blocks });
    }, open_from, roofs);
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
    // The game asks for one square at a time, from the bottom to the top.
    if (box.size_x != SIZE || box.size_z != SIZE || (box.x & (SIZE - 1)) != 0 || (box.z & (SIZE - 1)) != 0) return build_structures(squares, box, structures_near(squares, box.x - 1, box.z - 1, box.size_x + 2, box.size_z + 2));
    Square &s = squares.at(floor_div(box.x, SIZE), floor_div(box.z, SIZE));
    if (!s.is_surveyed) {
        s.built = structures_near(squares, box.x - 1, box.z - 1, SIZE + 2, SIZE + 2);
        s.is_surveyed = true;
    }
    if (!s.built.empty()) build_structures(squares, box, Structures::Found(s.built));
}

// ---- Finding places -------------------------------------------------------

// Whether something is built in a column of land, or right beside it.
inline bool is_built_on(SquareCache &squares, int x, int z) {
    const Structures::Found found = structures_near(squares, x - 1, z - 1, 3, 3, true);
    return std::any_of(found.begin(), found.end(), [&](const auto &p) { return p->is_built_on(x, z, 1); });
}
// Dry, firm, level ground under open sky with nothing growing on it.
inline bool is_clearing(SquareCache &squares, int x, int z) {
    const auto top = [&](int wx, int wz) { const Square &s = squares.around(wx, wz); return s.mouth[(wz - s.z) * Square::SIZE + wx - s.x] ? -10000 : s.top_at(wx - s.x, wz - s.z); };
    const int here = top(x, z);
    if (here < SEA - 1 || drift_depth(squares.seed, squares.around(x, z).biome_at(x & 15, z & 15), x, z) > 0) return false;
    for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) if (top(x + i, z + k) != here) return false;
    bool clear = true;
    features_near(squares, x - 1, z - 1, 3, 3, [&](const Feature &) { clear = false; });
    return clear && !is_built_on(squares, x, z);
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
        return open && !is_built_on(squares, wx, wz);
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
