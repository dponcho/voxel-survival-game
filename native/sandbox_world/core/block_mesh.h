#pragma once
#include "blocks.h"
#include "noise.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cairn {
// Turns one render region of blocks into four-cornered faces. Nothing is lit while
// the game runs: the shade of a face comes from the way it points, the blocks
// around it and how deep it lies, and is stored in its corners.

constexpr int REGION = 32;                 // Blocks along a render region.
constexpr int REGION_SIDE = REGION + 2;    // The same with a border of one block on every side.
constexpr int REGION_CELLS = REGION_SIDE * REGION_SIDE * REGION_SIDE;
// The most faces one render region may hold. An edit that would pass it is refused
// before anything changes (see CairnWorld::try_edit).
constexpr int MAX_FACES = 16384;
constexpr int FACES_PER_UPLOAD = 512;      // 1,024 triangles.
constexpr int VERTEX_BYTES = 24;           // Position, picture and colour, as the renderer keeps them.
constexpr uint64_t mesh_payload_bytes(uint32_t vertices, uint32_t indices) {
    return uint64_t(vertices) * VERTEX_BYTES + uint64_t(indices) * sizeof(int32_t);
}

// What a face is drawn with.
enum Material : uint8_t { SOLID, CUTOUT, CLEAR, MATERIALS };
struct FaceCorner {
    float x, y, z;       // In blocks from the region's corner.
    float u, v;          // In blocks. V also holds the number of the picture, times 64.
    uint8_t r, g, b;     // The biome's colour, for the parts of the picture that take it.
    uint8_t shade;
};

// What the mesher needs to know about the place besides its blocks.
struct Surroundings {
    static constexpr int POINTS = REGION + 1, COLUMNS = REGION_SIDE;
    uint8_t colours[3][POINTS * POINTS][3]; // Grass, leaves and water at the corners of the columns.
    int16_t sky[COLUMNS * COLUMNS];         // From this height up, light falls straight down. Border included.
    int sea = -10000;                       // The first level above the sea.
    int height = 0;                         // Of the region's lowest blocks.
    uint8_t dark[COLUMNS * COLUMNS];        // The shade far below the surface. 255 is no darker at all.
    Surroundings() {
        std::memset(dark, 175, sizeof dark);
        std::memset(colours, 255, sizeof colours);
        std::fill_n(sky, COLUMNS * COLUMNS, int16_t(-10000));
    }
};

// The numbers of a block's pictures. They are counted in the order in which the
// block list names them, which is also their order in art/blocks.png.
constexpr int MAX_TILES = 3 * BLOCK_COUNT;
struct TileTable {
    const char *names[MAX_TILES]{};
    int count = 0;
    uint8_t top[BLOCK_COUNT]{}, side[BLOCK_COUNT]{}, bottom[BLOCK_COUNT]{};
    TileTable() {
        for (int b = 0; b < BLOCK_COUNT; ++b) {
            top[b] = number(BLOCKS[b].top);
            side[b] = number(BLOCKS[b].side);
            bottom[b] = number(BLOCKS[b].bottom);
        }
    }

private:
    uint8_t number(const char *name) {
        if (name[0] == 0) return 0;
        for (int i = 0; i < count; ++i) if (std::strcmp(names[i], name) == 0) return uint8_t(i);
        names[count] = name;
        return uint8_t(count++);
    }
};
inline const TileTable &tiles() {
    static const TileTable table;
    return table;
}

namespace detail {
// The six ways a face can point, with its corners clockwise from the top left as
// seen from outside.
struct FaceShape {
    int out[3];
    int corners[4][3];
    uint8_t shade;
};
inline constexpr FaceShape FACES[6] = {
    { { 0, 1, 0 }, { { 0, 1, 0 }, { 1, 1, 0 }, { 1, 1, 1 }, { 0, 1, 1 } }, 255 },
    { { 0, -1, 0 }, { { 0, 0, 1 }, { 1, 0, 1 }, { 1, 0, 0 }, { 0, 0, 0 } }, 140 },
    { { 1, 0, 0 }, { { 1, 1, 1 }, { 1, 1, 0 }, { 1, 0, 0 }, { 1, 0, 1 } }, 176 },
    { { -1, 0, 0 }, { { 0, 1, 0 }, { 0, 1, 1 }, { 0, 0, 1 }, { 0, 0, 0 } }, 176 },
    { { 0, 0, 1 }, { { 0, 1, 1 }, { 1, 1, 1 }, { 1, 0, 1 }, { 0, 0, 1 } }, 212 },
    { { 0, 0, -1 }, { { 1, 1, 0 }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } }, 212 },
};
constexpr int step_to(int x, int y, int z) { return y + REGION_SIDE * (x + REGION_SIDE * z); }
constexpr uint8_t CORNER_SHADE[4] = { 255, 206, 160, 118 }; // By how many of the three blocks around it stand in the way.
constexpr uint8_t multiply(int a, int b) { return uint8_t((a * b + 127) / 255); }

constexpr bool glows(uint16_t b) {
    switch (b) {
        case GLOWSTONE: case MAGMA: case FUNGUS_LIGHT: case GLOW_BERRIES: case FIRE: case SOUL_FIRE: case CRYSTALS: case HANGING_CRYSTALS: case SEA_PICKLES:
        case LICHEN: case LICHEN_WEST: case LICHEN_EAST: case LICHEN_NORTH: case LICHEN_SOUTH: case LICHEN_ABOVE: return true;
        default: return is_lava(b);
    }
}
// Pictures without an up or down are turned at random, so that wide ground does not show a grid.
constexpr bool any_way_up(uint16_t b) {
    switch (b) {
        case STONE: case SOIL: case SAND: case RED_SAND: case GRAVEL: case CLAY: case SNOW: case COARSE_SOIL: case TERRACOTTA:
        case WHITE_TERRACOTTA: case ORANGE_TERRACOTTA: case YELLOW_TERRACOTTA: case BROWN_TERRACOTTA: case RED_TERRACOTTA:
        case GREY_TERRACOTTA: case MOSSY_COBBLE: case CALCITE: case OBSIDIAN: case BEDROCK: case ICE: case PACKED_ICE: case NETHER_ROCK: case SOUL_SAND:
        case GLOWSTONE: case MAGMA: case END_STONE: case QUARTZ_ORE: case MUD: case MOSS: case MOSS_COVER: case ROOTED_SOIL: case DRIPSTONE:
        case GRANITE: case DIORITE: case ANDESITE: case TUFF: case COAL_ORE: case COPPER_ORE: case IRON_ORE: case GOLD_ORE: case REDSTONE_ORE:
        case LAPIS_ORE: case DIAMOND_ORE: case EMERALD_ORE: case SCULK: case SOUL_SOIL: case BLACKSTONE: case CRIMSON_CAP: case WARPED_CAP: case FUNGUS_LIGHT:
        case SMOOTH_BASALT: case AMETHYST: case BLUE_ICE: case NETHER_GOLD_ORE: return true;
        default: return is_leaves(b);
    }
}
constexpr bool any_way_round(uint16_t b) {
    return any_way_up(b) || b == TURF || b == PODZOL || b == MYCELIUM || b == SNOWY_TURF || b == CRIMSON_TURF || b == WARPED_TURF || b == DEEPSLATE ||
            b == SCULK_CATALYST || b == ANCIENT_DEBRIS || is_lava(b);
}
constexpr bool is_thin_cover(uint16_t b) { return b == SNOW_COVER || b == MOSS_COVER; }
// A branch grows together with these.
constexpr bool joins_branch(uint16_t beside, int face) { return beside == CHORUS_PLANT || beside == CHORUS_FLOWER || (face == 1 && is_cube(beside)); }
} // namespace detail

// Whether a face of block "b" can be seen through the cell beside it.
constexpr bool face_shows(uint16_t b, uint16_t beside, int face) {
    if (is_cube(beside)) return false;
    if (shape_of(b) == Shape::LIQUID) return is_water(b) ? !is_water(beside) && beside != MANGROVE_ROOTS : !is_lava(beside);
    if (b == beside && shape_of(b) == Shape::LATTICE) return false; // One bush or tangle of roots.
    return !(face == 0 && detail::is_thin_cover(beside));
}

// Calls add(material, corners) for every face of a region that can be seen. "blocks"
// holds the region with its border, Y running fastest, then X, then Z.
template <class Add>
void mesh_region(const uint16_t *blocks, const Surroundings &place, uint32_t position_seed, Add &&add) {
    using namespace detail;
    const TileTable &tile = tiles();
    const auto cell_shade = [&](int x, int y, int z) -> int {
        // "x" to "z" count from the border. Rock and seawater overhead take away light.
        const int world_y = place.height + y - 1, column = z * Surroundings::COLUMNS + x, down = place.sky[column] - world_y;
        int shade = 255;
        if (down > 3) shade = std::max<int>(place.dark[column], 255 - 5 * (down - 3));
        const uint16_t b = blocks[step_to(x, y, z)];
        if (is_water(b) && down <= 0) shade = std::min(shade, std::max(70, 235 - 8 * (place.sea - 1 - world_y)));
        return shade;
    };
    const auto colour = [&](FaceCorner &c, Tint tint, int column_x, int column_z) {
        const uint8_t *rgb = tint == Tint::PLAIN ? nullptr : place.colours[int(tint) - 1][column_z * Surroundings::POINTS + column_x];
        c.r = rgb ? rgb[0] : 255;
        c.g = rgb ? rgb[1] : 255;
        c.b = rgb ? rgb[2] : 255;
    };
    const auto picture = [](FaceCorner &c, float u, float v, int number) {
        c.u = u;
        c.v = v + float(number * 64);
    };

    // One side of a cube, or of something that fills less than its cell.
    const auto add_side = [&](Material material, int x, int y, int z, uint16_t b, int face, float inset, float low, float high) {
        const FaceShape &f = FACES[face];
        const int at = step_to(x, y, z), out = step_to(f.out[0], f.out[1], f.out[2]);
        const int number = face == 0 ? tile.top[b] : face == 1 ? tile.bottom[b] : tile.side[b];
        const uint32_t roll = hash_cell(position_seed + uint32_t(face), x, y + place.height, z);
        const int turn = (face < 2 ? any_way_round(b) : any_way_up(b)) ? int(roll >> 7 & 3) : 0;
        const Tint tint = BLOCKS[b].tint;
        const int base = glows(b) ? 255 : multiply(f.shade, cell_shade(x + f.out[0], y + f.out[1], z + f.out[2]));
        FaceCorner corners[4];
        for (int i = 0; i < 4; ++i) {
            const int *p = f.corners[i];
            FaceCorner &c = corners[i];
            const auto place_at = [&](int axis) { return float(p[axis]) + (f.out[axis] != 0 ? -float(f.out[axis]) * inset : 0.0f); };
            c.x = float(x - 1) + place_at(0);
            c.y = float(y - 1) + (p[1] ? high : low);
            c.z = float(z - 1) + place_at(2);
            const int t = (i + turn) & 3;
            const float top = face < 2 ? 0.0f : 1.0f - high, bottom = face < 2 ? 1.0f : 1.0f - low;
            picture(c, t == 1 || t == 2 ? 1.0f : 0.0f, t >= 2 ? bottom : top, number);
            colour(c, tint, x - 1 + p[0], z - 1 + p[2]);
            int shade = base;
            if (!glows(b) && material == SOLID && inset == 0) {
                // The two directions along the face that lead to this corner.
                int along[2], n = 0;
                for (int axis = 0; axis < 3; ++axis) if (f.out[axis] == 0) {
                    int d[3] = {};
                    d[axis] = p[axis] ? 1 : -1;
                    along[n++] = step_to(d[0], d[1], d[2]);
                }
                const bool one = is_cube(blocks[at + out + along[0]]), other = is_cube(blocks[at + out + along[1]]);
                const int around = one && other ? 3 : int(one) + int(other) + int(is_cube(blocks[at + out + along[0] + along[1]]));
                shade = multiply(shade, CORNER_SHADE[around]);
            }
            c.shade = uint8_t(shade);
        }
        // The renderer splits a face from its first to its third corner. Turned so that
        // this line joins the two brighter corners, all shadows look alike.
        if (corners[0].shade + corners[2].shade < corners[1].shade + corners[3].shade) std::rotate(corners, corners + 1, corners + 4);
        add(material, corners);
    };
    // An upright picture from one side to the other. Seen from both sides.
    const auto add_upright = [&](int x, float y, int z, float x0, float z0, float x1, float z1, int number, Tint tint, int shade, int high = 1) {
        FaceCorner corners[4];
        for (int i = 0; i < 4; ++i) {
            const bool right = i == 1 || i == 2, below = i >= 2;
            FaceCorner &c = corners[i];
            c.x = float(x - 1) + (right ? x1 : x0);
            c.y = y + float(below ? 0 : high);
            c.z = float(z - 1) + (right ? z1 : z0);
            picture(c, right ? 1.0f : 0.0f, float(below ? high : 0), number);
            colour(c, tint, x - 1 + int(right ? x1 : x0), z - 1 + int(right ? z1 : z0));
            c.shade = uint8_t(shade);
        }
        add(CUTOUT, corners);
    };
    // Some faces of a box inside one cell, or of one that reaches up through several.
    // Every face shows the part of the picture that lies at its place in the cell.
    const auto add_box = [&](Material material, int x, int y, int z, const float (&from)[3], const float (&to)[3], int faces, const int (&numbers)[3], Tint tint, int shade_low, int shade_high) {
        for (int face = 0; face < 6; ++face) if (faces >> face & 1) {
            const FaceShape &f = FACES[face];
            FaceCorner corners[4];
            for (int i = 0; i < 4; ++i) {
                const int *p = f.corners[i];
                FaceCorner &c = corners[i];
                const float at[3] = { p[0] ? to[0] : from[0], p[1] ? to[1] : from[1], p[2] ? to[2] : from[2] };
                c.x = float(x - 1) + at[0];
                c.y = float(y - 1) + at[1];
                c.z = float(z - 1) + at[2];
                const float along = f.out[0] ? at[2] : at[0]; // Mirrored on two of the sides, which does not show.
                picture(c, along, face < 2 ? at[2] : std::ceil(to[1]) - at[1], numbers[std::min(face, 2)]);
                colour(c, tint, x - 1 + p[0], z - 1 + p[2]);
                c.shade = multiply(f.shade, p[1] ? shade_high : shade_low);
            }
            add(material, corners);
        }
    };
    // Two crossed pictures. The offset moves them off the middle.
    const auto add_crossed = [&](int x, float y, int z, float off_x, float off_z, int number, Tint tint, int shade, int high = 1) {
        constexpr float from = 0.146f, to = 0.854f; // One block apart along the diagonal.
        add_upright(x, y, z, from + off_x, from + off_z, to + off_x, to + off_z, number, tint, shade, high);
        add_upright(x, y, z, from + off_x, to + off_z, to + off_x, from + off_z, number, tint, shade, high);
    };
    // A flat picture that covers a square of blocks, seen from above.
    const auto add_flat = [&](Material material, int x, int z, int size, float y, int number, Tint tint, int shade) {
        FaceCorner corners[4];
        for (int i = 0; i < 4; ++i) {
            const int *p = FACES[0].corners[i];
            FaceCorner &c = corners[i];
            c.x = float(x - 1 + p[0] * size);
            c.y = y;
            c.z = float(z - 1 + p[2] * size);
            picture(c, float(p[0] * size), float(p[2] * size), number);
            colour(c, tint, x - 1 + p[0] * size, z - 1 + p[2] * size);
            c.shade = uint8_t(shade);
        }
        add(material, corners);
    };

    constexpr float WATER_LEVEL = 0.875f;
    const auto is_open_water = [&](int at) { return blocks[at] == WATER_TOP && !is_cube(blocks[at + 1]); };
    for (int z = 1; z <= REGION; ++z) for (int x = 1; x <= REGION; ++x) {
        const uint16_t *column = blocks + step_to(x, 0, z);
        for (int y = 1; y <= REGION; ++y) {
            const uint16_t b = column[y];
            if (b == AIR || b >= BLOCK_COUNT) continue;
            const int at = step_to(x, y, z);
            const BlockType &type = BLOCKS[b];
            switch (type.shape) {
                case Shape::CUBE:
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) add_side(SOLID, x, y, z, b, face, 0, 0, 1);
                    }
                    break;
                case Shape::LIQUID: {
                    const Material material = is_water(b) ? CLEAR : SOLID;
                    const float level = b == WATER_TOP || b == LAVA_TOP ? WATER_LEVEL : 1.0f;
                    if (material == CLEAR && is_open_water(at)) {
                        // Wide water is drawn in squares of 4 x 4 blocks.
                        const int first_x = (x - 1) / 4 * 4 + 1, first_z = (z - 1) / 4 * 4 + 1;
                        bool wide = true;
                        for (int k = 0; k < 4 && wide; ++k) for (int i = 0; i < 4 && wide; ++i) wide = is_open_water(step_to(first_x + i, y, first_z + k));
                        if (!wide || (x == first_x && z == first_z))
                            add_flat(CLEAR, x, z, wide ? 4 : 1, float(y - 1) + level, tile.top[b], type.tint, cell_shade(x, y + 1, z));
                    } else if (face_shows(b, blocks[at + 1], 0)) add_side(material, x, y, z, b, 0, 0, 0, level);
                    for (int face = 1; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) add_side(material, x, y, z, b, face, 0, 0, level);
                    }
                    break;
                }
                case Shape::PLANT: case Shape::TALL_PLANT: {
                    // Small plants stand a little off the middle, each its own way.
                    const uint32_t roll = hash_cell(position_seed, x, z);
                    const bool straight = b == SUGAR_CANE || b == TWISTING_VINES;
                    const float off_x = straight ? 0 : float(int(roll & 7) - 3) / 24.0f, off_z = straight ? 0 : float(int(roll >> 3 & 7) - 3) / 24.0f;
                    const int shade = glows(b) ? 255 : cell_shade(x, y, z);
                    for (int part = 0; part < (type.shape == Shape::TALL_PLANT ? 2 : 1); ++part)
                        add_crossed(x, float(y - 1 + part), z, off_x, off_z, part == 1 || type.shape == Shape::PLANT ? tile.top[b] : tile.side[b], type.tint, shade);
                    break;
                }
                case Shape::WATER_PLANT: {
                    if (y > 1 && b == KELP && column[y - 1] == KELP) break;
                    // Kelp is drawn as one plant from its lowest block in this region up.
                    int high = 1;
                    while (b == KELP && y + high <= REGION && column[y + high] == KELP) ++high;
                    const int stem = b == KELP ? high - int(column[y + high] != KELP) : 0;
                    if (stem > 0) add_crossed(x, float(y - 1), z, 0, 0, tile.side[b], type.tint, cell_shade(x, y + stem / 2, z), stem);
                    if (stem < high) add_crossed(x, float(y - 1 + stem), z, 0, 0, tile.top[b], type.tint, glows(b) ? 255 : cell_shade(x, y + stem, z));
                    break;
                }
                case Shape::HANGING: add_crossed(x, float(y - 1), z, 0, 0, tile.top[b], type.tint, glows(b) ? 255 : cell_shade(x, y, z)); break;
                case Shape::SPIKE: {
                    const uint32_t roll = hash_cell(position_seed, x, z);
                    add_crossed(x, float(y - 1), z, float(int(roll & 7) - 3) / 24.0f, float(int(roll >> 3 & 7) - 3) / 24.0f, tile.top[b], type.tint, cell_shade(x, y, z));
                    break;
                }
                case Shape::PAD: {
                    const int shade = cell_shade(x, y, z);
                    add_crossed(x, float(y - 1), z, 0, 0, tile.side[b], type.tint, shade);
                    add_flat(CUTOUT, x, z, 1, float(y - 1) + 0.94f, tile.top[b], type.tint, shade);
                    break;
                }
                case Shape::STALK: {
                    // A whole post at once, from its lowest block in this region up.
                    const uint32_t roll = hash_cell(position_seed, x, z);
                    const float off_x = float(int(roll & 3)) / 16.0f + 0.3125f, off_z = float(int(roll >> 2 & 3)) / 16.0f + 0.3125f;
                    if (b == BAMBOO_TOP) add_crossed(x, float(y - 1), z, off_x + 0.09375f - 0.5f, off_z + 0.09375f - 0.5f, tile.bottom[b], type.tint, cell_shade(x, y, z));
                    if (y > 1 && shape_of(column[y - 1]) == Shape::STALK) break;
                    int high = 1;
                    while (y + high <= REGION && shape_of(column[y + high]) == Shape::STALK) ++high;
                    const bool ends = shape_of(column[y + high]) != Shape::STALK;
                    const float from[3] = { off_x, 0, off_z }, to[3] = { off_x + 0.1875f, float(high), off_z + 0.1875f };
                    add_box(SOLID, x, y, z, from, to, ends ? 0b111101 : 0b111100, { tile.top[b], tile.bottom[b], tile.side[b] }, type.tint, cell_shade(x, y, z), cell_shade(x, y + high - 1, z));
                    break;
                }
                case Shape::BRANCH: {
                    constexpr float LOW = 0.1875f, HIGH = 1 - LOW;
                    const int shade = cell_shade(x, y, z), number = tile.side[b];
                    int bare = 0;
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (!joins_branch(blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) { bare |= 1 << face; continue; }
                        // An arm to the edge of the cell.
                        float from[3] = { LOW, LOW, LOW }, to[3] = { HIGH, HIGH, HIGH };
                        int sides = 0b111111;
                        for (int axis = 0; axis < 3; ++axis) if (f.out[axis] != 0) {
                            if (f.out[axis] > 0) { from[axis] = HIGH; to[axis] = 1; }
                            else { from[axis] = 0; to[axis] = LOW; }
                            sides &= ~(axis == 1 ? 0b11 : axis == 0 ? 0b1100 : 0b110000);
                        }
                        add_box(SOLID, x, y, z, from, to, sides, { number, number, number }, type.tint, shade, shade);
                    }
                    add_box(SOLID, x, y, z, { LOW, LOW, LOW }, { HIGH, HIGH, HIGH }, bare, { number, number, number }, type.tint, shade, shade);
                    break;
                }
                case Shape::LATTICE:
                    // Roots do not keep water out, so its surface goes on between them.
                    if (b == MANGROVE_ROOTS && (is_open_water(at + step_to(1, 0, 0)) || is_open_water(at - step_to(1, 0, 0)) || is_open_water(at + step_to(0, 0, 1)) || is_open_water(at - step_to(0, 0, 1))))
                        add_flat(CLEAR, x, z, 1, float(y - 1) + WATER_LEVEL, tile.top[WATER_TOP], Tint::WATER, 255);
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) add_side(CUTOUT, x, y, z, b, face, 0, 0, 1);
                    }
                    break;
                case Shape::SLAB:
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (face == 0 || face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) add_side(SOLID, x, y, z, b, face, 0, 0, 0.5f);
                    }
                    break;
                case Shape::COVER:
                    if (b == LILY_PAD || b == SCULK_VEIN || b == LICHEN || b == LICHEN_ABOVE) {
                        add_flat(CUTOUT, x, z, 1, float(y - 1) + (b == LILY_PAD ? -0.08f : b == LICHEN_ABOVE ? 0.98f : 0.02f), tile.top[b], type.tint, b == LILY_PAD ? 235 : glows(b) ? 255 : cell_shade(x, y, z));
                        break;
                    }
                    for (int face = 0; face < 6; ++face) if (face != 1) {
                        const FaceShape &f = FACES[face];
                        const uint16_t beside = blocks[at + step_to(f.out[0], f.out[1], f.out[2])];
                        if (face == 0 || (!is_cube(beside) && beside != b)) add_side(SOLID, x, y, z, b, face, 0, 0, b == SNOW_COVER ? 0.125f : 0.0625f);
                    }
                    break;
                case Shape::VINE: {
                    constexpr float OFF = 0.04f;
                    const int shade = glows(b) ? 255 : cell_shade(x, y, z);
                    const float low = float(y - 1);
                    switch (clings_to(b)) {
                        case 0: add_upright(x, low, z, OFF, 0, OFF, 1, tile.top[b], type.tint, shade); break;
                        case 1: add_upright(x, low, z, 1 - OFF, 1, 1 - OFF, 0, tile.top[b], type.tint, shade); break;
                        case 2: add_upright(x, low, z, 1, OFF, 0, OFF, tile.top[b], type.tint, shade); break;
                        default: add_upright(x, low, z, 0, 1 - OFF, 1, 1 - OFF, tile.top[b], type.tint, shade);
                    }
                    break;
                }
                case Shape::POD: {
                    float from[3] = { 0.3125f, 0.25f, 0.3125f }, to[3] = { 0.6875f, 0.8125f, 0.6875f };
                    const int side = clings_to(b), axis = side < 2 ? 0 : 2;
                    if (side & 1) { from[axis] = 0.625f; to[axis] = 1; }
                    else { from[axis] = 0; to[axis] = 0.375f; }
                    const int back = axis == 0 ? (side & 1 ? 2 : 3) : (side & 1 ? 4 : 5), shade = cell_shade(x, y, z);
                    add_box(SOLID, x, y, z, from, to, 0b111111 & ~(1 << back), { tile.top[b], tile.top[b], tile.top[b] }, type.tint, shade, shade);
                    break;
                }
                case Shape::CACTUS:
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        const uint16_t beside = blocks[at + step_to(f.out[0], f.out[1], f.out[2])];
                        if (face < 2 && (is_cube(beside) || beside == b)) continue;
                        add_side(SOLID, x, y, z, b, face, face < 2 ? 0 : 0.0625f, 0, 1);
                    }
                    break;
                case Shape::NONE: break;
            }
        }
    }
}

inline int count_faces(const uint16_t *blocks) {
    static const Surroundings nowhere;
    int faces = 0;
    mesh_region(blocks, nowhere, 0, [&](Material, const FaceCorner (&)[4]) { ++faces; });
    return faces;
}
} // namespace cairn
