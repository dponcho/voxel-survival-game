#pragma once
#include "blocks.h"
#include "liquids.h"
#include "noise.h"
#include "touch.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cairn {
// Turns one render region of blocks into four-cornered faces. Every corner knows how
// much sunlight and lamplight there is (see light.h), and its shade: that comes from the
// way the face points and from the blocks that stand around the corner. The screen puts
// them together, so that the sun can set without any new faces.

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

// What a face is drawn with: solid blocks, pictures with gaps, water, lava and portals.
enum Material : uint8_t { SOLID, CUTOUT, CLEAR, MOLTEN, GATEWAY, MATERIALS };
// The last three have films instead of pictures. These stand in for their numbers.
enum Film : int { STILL, RUNNING };
struct FaceCorner {
    float x, y, z;       // In blocks from the region's corner.
    float u, v;          // In blocks. V also holds the number of the picture, times 64.
    uint8_t r, g, b;     // The biome's colour, for the parts of the picture that take it.
    uint8_t shade;
    uint8_t sun, lamp;   // In quarters of a level of light, from 0 to 60.
};
// Light travels to the screen in U, above the place in the picture: that leaves it exact
// to 1/64 of a block.
constexpr float pack_light(const FaceCorner &c) { return c.u + 64.0f * float(c.sun + 64 * c.lamp); }

// What the mesher needs to know about the place besides its blocks and their light.
struct Surroundings {
    static constexpr int POINTS = REGION + 1;
    uint8_t colours[3][POINTS * POINTS][3]; // Grass, leaves and water at the corners of the columns.
    int height = 0;                         // Of the region's lowest blocks.
    int lowest = -10000;                    // The first height above the lowest ground in its columns.
    bool even = false;                      // Floors and ceilings are equally bright, as in the Nether.
    Surroundings() { std::memset(colours, 255, sizeof colours); }
};

// The numbers of a block's pictures. They are counted in the order in which the
// block list names them, which is also their order in art/blocks.png.
constexpr int MAX_TILES = 3 * BLOCK_COUNT;
struct TileTable {
    const char *names[MAX_TILES]{};
    int count = 0;
    uint16_t top[BLOCK_COUNT]{}, side[BLOCK_COUNT]{}, bottom[BLOCK_COUNT]{};
    TileTable() {
        for (int b = 0; b < BLOCK_COUNT; ++b) {
            top[b] = number(BLOCKS[b].top);
            side[b] = number(BLOCKS[b].side);
            bottom[b] = number(BLOCKS[b].bottom);
        }
    }

private:
    uint16_t number(const char *name) {
        if (name[0] == 0) return 0;
        for (int i = 0; i < count; ++i) if (std::strcmp(names[i], name) == 0) return uint16_t(i);
        names[count] = name;
        return uint16_t(count++);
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
inline constexpr int FACE_ON[4] = { 3, 2, 5, 4 }; // The face on the west, east, north and south side.
constexpr int step_to(int x, int y, int z) { return y + REGION_SIDE * (x + REGION_SIDE * z); }
constexpr uint8_t CORNER_SHADE[4] = { 255, 206, 160, 118 }; // By how many of the three blocks around it stand in the way.
constexpr uint8_t multiply(int a, int b) { return uint8_t((a * b + 127) / 255); }

// These look the same from all sides, in the light and in the dark.
constexpr bool glows(uint16_t b) { return b == GLOWSTONE || b == FUNGUS_LIGHT || b == MAGMA; }
// Pictures without an up or down are turned at random, so that wide ground does not show a grid.
constexpr bool any_way_up(uint16_t b) {
    switch (b) {
        case STONE: case SOIL: case SAND: case RED_SAND: case GRAVEL: case CLAY: case SNOW: case COARSE_SOIL: case TERRACOTTA:
        case WHITE_TERRACOTTA: case ORANGE_TERRACOTTA: case YELLOW_TERRACOTTA: case BROWN_TERRACOTTA: case RED_TERRACOTTA:
        case GREY_TERRACOTTA: case MOSSY_COBBLE: case CALCITE: case OBSIDIAN: case BEDROCK: case ICE: case PACKED_ICE: case NETHER_ROCK: case SOUL_SAND:
        case GLOWSTONE: case MAGMA: case END_STONE: case QUARTZ_ORE: case MUD: case MOSS: case MOSS_COVER: case ROOTED_SOIL: case DRIPSTONE:
        case GRANITE: case DIORITE: case ANDESITE: case TUFF: case COAL_ORE: case COPPER_ORE: case IRON_ORE: case GOLD_ORE: case REDSTONE_ORE:
        case LAPIS_ORE: case DIAMOND_ORE: case EMERALD_ORE: case SCULK: case SOUL_SOIL: case BLACKSTONE: case CRIMSON_CAP: case WARPED_CAP: case FUNGUS_LIGHT:
        case SMOOTH_BASALT: case AMETHYST: case BLUE_ICE: case NETHER_GOLD_ORE: case POWDER_SNOW: return true;
        default: return is_leaves(b) || (b >= MAGENTA_TERRACOTTA && b <= BLACK_CONCRETE);
    }
}
constexpr bool any_way_round(uint16_t b) {
    return any_way_up(b) || b == TURF || b == PODZOL || b == MYCELIUM || b == SNOWY_TURF || b == CRIMSON_TURF || b == WARPED_TURF || b == DEEPSLATE ||
            b == SCULK_CATALYST || b == ANCIENT_DEBRIS || is_lava(b);
}
constexpr bool is_thin_cover(uint16_t b) { return snow_layers(b) || b == MOSS_COVER || is_carpet(b); }
// A branch grows together with these.
constexpr bool joins_branch(uint16_t beside, int face) { return beside == CHORUS_PLANT || beside == CHORUS_FLOWER || (face == 1 && is_cube(beside)); }
} // namespace detail

// Whether a face of block "b" can be seen through the cell beside it.
constexpr bool face_shows(uint16_t b, uint16_t beside, int face) {
    if (closed_faces(beside, false) >> (face ^ 1) & 1) return false;
    if (is_water(b)) return !is_water(beside) && beside != MANGROVE_ROOTS;
    if (is_lava(b)) return !is_lava(beside);
    if (b == beside && (shape_of(b) == Shape::LATTICE || shape_of(b) == Shape::POWDER)) return false; // One bush, tangle of roots or drift of snow.
    return !(face == 0 && detail::is_thin_cover(beside));
}

// Calls add(material, corners) for every face of a region that can be seen. "blocks"
// holds the region with its border, Y running fastest, then X, then Z. "light" does the
// same with a byte for each, sunlight in the upper half of it and lamplight in the lower.
// Without it all is dark, and every block has faces of its own.
template <class Add>
void mesh_region(const uint16_t *blocks, const uint8_t *light, const Surroundings &place, uint32_t position_seed, Add &&add, int only = -1) {
    using namespace detail;
    const TileTable &tile = tiles();
    struct Glow { int sun, lamp; }; // In quarters of a level.
    const auto glow_in = [&](int at) -> Glow { return light ? Glow{ (light[at] >> 4) * 4, (light[at] & 15) * 4 } : Glow{ 0, 0 }; };
    const auto put_glow = [](FaceCorner &c, Glow g) { c.sun = uint8_t(g.sun); c.lamp = uint8_t(g.lamp); };
    // At a corner that four cells touch: this one, one on either side of it, and the one
    // across. Whatever keeps light out counts like the first.
    const auto glow_at_corner = [&](int at, int one, int other) -> Glow {
        if (!light) return { 0, 0 };
        const bool closed_one = is_cube(blocks[at + one]), closed_other = is_cube(blocks[at + other]);
        const int cells[4] = { at, closed_one ? at : at + one, closed_other ? at : at + other, (closed_one && closed_other) || is_cube(blocks[at + one + other]) ? at : at + one + other };
        Glow g{ 0, 0 };
        for (const int cell : cells) { g.sun += light[cell] >> 4; g.lamp += light[cell] & 15; }
        return g;
    };
    const auto shade_of = [&](int face) -> uint8_t { return place.even && face < 2 ? 230 : FACES[face].shade; };
    // The two directions along a face that lead to one of its corners.
    const auto ways_along = [](const FaceShape &f, const int *p, int (&along)[2]) {
        int n = 0;
        for (int axis = 0; axis < 3; ++axis) if (f.out[axis] == 0) {
            int d[3] = {};
            d[axis] = p[axis] ? 1 : -1;
            along[n++] = step_to(d[0], d[1], d[2]);
        }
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
        const int front = front_of(b), along = lies(b);
        const bool is_end = along == 1 ? face == 2 || face == 3 : along == 2 && face > 3;
        const int number = along > 0 ? (is_end ? tile.top[b] : tile.side[b]) : face == 0 || (face == 1 && front >= 0) ? tile.top[b] : face == 1 || (front >= 0 && face == FACE_ON[front]) ? tile.bottom[b] : tile.side[b];
        const uint32_t roll = hash_cell(position_seed + uint32_t(face), x, y + place.height, z);
        // Bark runs along a trunk that lies.
        const int turn = along > 0 ? int(!is_end && !(along == 2 && face < 2)) : (face < 2 ? any_way_round(b) : any_way_up(b)) ? int(roll >> 7 & 3) : 0;
        const Tint tint = BLOCKS[b].tint;
        // A face on the edge of its cell is lit from the next one, any other from its own.
        const bool flush = face == 0 ? high == 1 : face == 1 ? low == 0 : inset == 0;
        const int from = flush && !is_cube(blocks[at + out]) ? at + out : at;
        const int before = flush || b < FIRST_FORMS ? at + out : at; // What stands beside this cell casts the shadows.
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
            c.shade = glows(b) ? 255 : shade_of(face);
            put_glow(c, glows(b) ? Glow{ 0, 60 } : glow_in(from));
            if (!glows(b) && material == SOLID && inset == 0) {
                int along[2];
                ways_along(f, p, along);
                const bool one = is_cube(blocks[before + along[0]]), other = is_cube(blocks[before + along[1]]);
                const int around = one && other ? 3 : int(one) + int(other) + int(is_cube(blocks[before + along[0] + along[1]]));
                c.shade = multiply(c.shade, CORNER_SHADE[around]);
                if (flush ? from != at : before == at) put_glow(c, glow_at_corner(from, along[0], along[1]));
            }
        }
        // The renderer splits a face from its first to its third corner. Turned so that
        // this line joins the two brighter corners, all shadows look alike.
        const auto bright = [&](int i) { return corners[i].shade * (15 + corners[i].sun + corners[i].lamp); };
        if (bright(0) + bright(2) < bright(1) + bright(3)) std::rotate(corners, corners + 1, corners + 4);
        add(material, corners);
    };
    // An upright picture from one side to the other. Seen from both sides.
    const auto add_upright = [&](int x, float y, int z, float x0, float z0, float x1, float z1, int number, Tint tint, Glow glow, int high = 1) {
        FaceCorner corners[4];
        for (int i = 0; i < 4; ++i) {
            const bool right = i == 1 || i == 2, below = i >= 2;
            FaceCorner &c = corners[i];
            c.x = float(x - 1) + (right ? x1 : x0);
            c.y = y + float(below ? 0 : high);
            c.z = float(z - 1) + (right ? z1 : z0);
            picture(c, right ? 1.0f : 0.0f, float(below ? high : 0), number);
            colour(c, tint, x - 1 + int(right ? x1 : x0), z - 1 + int(right ? z1 : z0));
            c.shade = 255;
            put_glow(c, glow);
        }
        add(CUTOUT, corners);
    };
    // Some faces of a box inside one cell, or of one that reaches up through several.
    // Every face shows the part of the picture that lies at its place in the cell.
    const auto add_box = [&](Material material, int x, int y, int z, const float (&from)[3], const float (&to)[3], int faces, const int (&numbers)[3], Tint tint, Glow below, Glow above) {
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
                c.shade = shade_of(face);
                put_glow(c, p[1] ? above : below);
            }
            add(material, corners);
        }
    };
    // Two crossed pictures. The offset moves them off the middle.
    const auto add_crossed = [&](int x, float y, int z, float off_x, float off_z, int number, Tint tint, Glow glow, int high = 1) {
        constexpr float from = 0.146f, to = 0.854f; // One block apart along the diagonal.
        add_upright(x, y, z, from + off_x, from + off_z, to + off_x, to + off_z, number, tint, glow, high);
        add_upright(x, y, z, from + off_x, to + off_z, to + off_x, from + off_z, number, tint, glow, high);
    };
    // A flat picture that covers a square of blocks, seen from above.
    const auto add_flat = [&](Material material, int x, int z, int size, float y, int number, Tint tint, Glow glow) {
        FaceCorner corners[4];
        for (int i = 0; i < 4; ++i) {
            const int *p = FACES[0].corners[i];
            FaceCorner &c = corners[i];
            c.x = float(x - 1 + p[0] * size);
            c.y = y;
            c.z = float(z - 1 + p[2] * size);
            picture(c, float(p[0] * size), float(p[2] * size), number);
            colour(c, tint, x - 1 + p[0] * size, z - 1 + p[2] * size);
            c.shade = 255;
            put_glow(c, glow);
        }
        add(material, corners);
    };

    // A stick two pixels wide and ten high. On a wall it leans away from it.
    const auto add_torch = [&](int x, int y, int z, uint16_t b) {
        constexpr float WIDE = 0.125f, HIGH = 0.625f;
        const int side = clings_to(b), number = tile.side[b];
        float foot[2] = { 0.5f, 0.5f }, head[2] = { 0.5f, 0.5f }; // The middle of its lower and its upper end.
        if (side >= 0) {
            const int axis = side < 2 ? 0 : 1, way = side & 1 ? -1 : 1;
            foot[axis] = 0.5f - float(way) * 0.5f;
            head[axis] = foot[axis] + float(way) * 0.25f;
        }
        const float low = float(y - 1) + (side < 0 ? 0.0f : 0.1875f);
        for (int face = 0; face < 6; ++face) {
            const FaceShape &f = FACES[face];
            FaceCorner corners[4];
            for (int i = 0; i < 4; ++i) {
                const int *p = f.corners[i];
                const float (&end)[2] = p[1] ? head : foot;
                FaceCorner &c = corners[i];
                c.x = float(x - 1) + end[0] + (float(p[0]) - 0.5f) * WIDE;
                c.y = low + (p[1] ? HIGH : 0.0f);
                c.z = float(z - 1) + end[1] + (float(p[2]) - 0.5f) * WIDE;
                const bool right = i == 1 || i == 2, lower = i >= 2;
                // The stick stands in the middle of its picture, and its ends are cut out of it.
                picture(c, right ? 0.5625f : 0.4375f, face == 0 ? (lower ? 0.5f : 0.375f) : face == 1 ? (lower ? 1.0f : 0.875f) : (lower ? 1.0f : 0.375f), number);
                colour(c, Tint::PLAIN, x - 1, z - 1);
                c.shade = 255;
                put_glow(c, glow_in(step_to(x, y, z)));
            }
            add(CUTOUT, corners);
        }
    };
    // Part of something that is built from boxes. Every face shows the part of its picture that lies
    // at its place in the cell. "numbers" are its pictures: above and below, at the sides, and at the
    // ends of a thin board, if those are narrower than "edge". A face at the edge of the cell is lit
    // like that of a cube, and any other one from inside the cell. Of something "clear" one sees the
    // far side through the near one, so the same picture lies on both.
    struct Paint { int top, side, end; float edge; bool clear; };
    const auto add_part = [&](Material material, int x, int y, int z, const Box &box, const Paint &paint, int hidden) {
        const int at = step_to(x, y, z);
        const uint16_t b = blocks[at];
        for (int face = 0; face < 6; ++face) if (!(hidden >> face & 1)) {
            const FaceShape &f = FACES[face];
            const int axis = f.out[0] != 0 ? 0 : f.out[1] != 0 ? 1 : 2, out = at + step_to(f.out[0], f.out[1], f.out[2]);
            const bool flush = f.out[axis] > 0 ? box.to[axis] >= 1 : box.from[axis] <= 0;
            if (flush && (!face_shows(b, blocks[out], face) || (b == blocks[out] && shape_of(b) == Shape::PANE))) continue;
            const bool from_outside = flush && !is_cube(blocks[out]);
            Glow glow[4];
            uint8_t shades[4];
            for (int i = 0; i < 4; ++i) {
                shades[i] = shade_of(face);
                glow[i] = glow_in(from_outside ? out : at);
                if (!from_outside) continue;
                int along[2];
                ways_along(f, f.corners[i], along);
                const bool one = is_cube(blocks[out + along[0]]), other = is_cube(blocks[out + along[1]]);
                shades[i] = multiply(shades[i], CORNER_SHADE[one && other ? 3 : int(one) + int(other) + int(is_cube(blocks[out + along[0] + along[1]]))]);
                glow[i] = glow_at_corner(out, along[0], along[1]);
            }
            const float wide = float(axis == 0 ? box.to[2] - box.from[2] : box.to[0] - box.from[0]);
            const bool is_end = face > 1 && wide < paint.edge;
            FaceCorner corners[4];
            for (int i = 0; i < 4; ++i) {
                const int *p = f.corners[i];
                FaceCorner &c = corners[i];
                const float place_in[3] = { float(p[0] ? box.to[0] : box.from[0]), float(p[1] ? box.to[1] : box.from[1]), float(p[2] ? box.to[2] : box.from[2]) };
                c.x = float(x - 1) + place_in[0];
                c.y = float(y - 1) + place_in[1];
                c.z = float(z - 1) + place_in[2];
                // Where that is on the whole face, from its first corner to the right and down.
                const int across = axis == 0 ? 2 : 0;
                const float u = f.corners[1][across] > f.corners[0][across] ? place_in[across] : 1 - place_in[across];
                const float v = face < 2 ? (f.corners[3][2] > f.corners[0][2] ? place_in[2] : 1 - place_in[2]) : 1 - place_in[1];
                picture(c, paint.clear ? place_in[across] : u, v, face < 2 ? paint.top : is_end ? paint.end : paint.side);
                colour(c, Tint::PLAIN, x - 1 + p[0], z - 1 + p[2]);
                // In between, the light of the four corners of the cell's face blends.
                const float weights[4] = { (1 - u) * (1 - v), u * (1 - v), u * v, (1 - u) * v };
                float shade = 0, sun = 0, lamp = 0;
                for (int k = 0; k < 4; ++k) { shade += weights[k] * shades[k]; sun += weights[k] * float(glow[k].sun); lamp += weights[k] * float(glow[k].lamp); }
                c.shade = uint8_t(shade + 0.5f);
                c.sun = uint8_t(sun + 0.5f);
                c.lamp = uint8_t(lamp + 0.5f);
            }
            add(material, corners);
        }
    };
    // A lamp with a lid and a ring, or with a chain up to what it hangs from.
    const auto add_lantern = [&](int x, int y, int z, uint16_t b) {
        const Paint paint{ tile.bottom[b], tile.side[b], 0, 0, true };
        add_part(CUTOUT, x, y, z, { { 0.3125, 0, 0.3125 }, { 0.6875, 0.4375, 0.6875 } }, paint, 0);
        add_part(CUTOUT, x, y, z, { { 0.375, 0.4375, 0.375 }, { 0.625, 0.5625, 0.625 } }, paint, 0b10);
        add_part(CUTOUT, x, y, z, { { 0.4375, 0.5625, 0.4375 }, { 0.5625, hangs(b) ? 1 : 0.6875, 0.5625 } }, paint, 0b10);
    };
    const auto add_stairs = [&](int x, int y, int z, uint16_t b) {
        const auto get = [&](int i, int j, int k) { return blocks[step_to(i, j, k)]; };
        const bool hung = hangs_upside_down(b);
        const Paint paint{ tile.top[b], tile.side[b], 0, 0, false };
        Boxes boxes;
        boxes_of(get, x, y, z, b, false, boxes);
        // The faces between its parts are hidden: those that lie on the wide half, and around an inner
        // corner the one of the last quarter that leans on the row beside it.
        for (int n = 0; n < boxes.count; ++n) add_part(SOLID, x, y, z, boxes.list[n], paint, n == 0 ? 0 : (hung ? 0b01 : 0b10) | (n == 1 ? 0 : boxes.list[n].from[2] == 0.5 ? 1 << 5 : 1 << 4));
    };
    // Bars from the middle of the cell to some of its sides, or right through it.
    const auto add_arms = [&](Material material, int x, int y, int z, int arms, double half, double low, double high, double middle, const Paint &paint) {
        for (int axis = 0; axis < 2; ++axis) {
            const int both = arms >> 2 * axis & 3, across = axis == 0 ? 2 : 0, along = 2 - across;
            if (both == 0) continue;
            for (int part = 0; part < (middle > 0 ? 2 : 1); ++part) {
                if (middle > 0 && !(both >> part & 1)) continue;
                Box box{ { 0, low, 0 }, { 0, high, 0 } };
                box.from[across] = 0.5 - half;
                box.to[across] = 0.5 + half;
                box.from[along] = middle > 0 ? (part == 0 ? 0 : 0.5 + middle) : both & 1 ? 0 : 0.5 - half;
                box.to[along] = middle > 0 ? (part == 0 ? 0.5 - middle : 1) : both & 2 ? 1 : 0.5 + half;
                // Next to the post one does not see its end.
                add_part(material, x, y, z, box, paint, middle > 0 ? 1 << (axis == 0 ? (part == 0 ? 2 : 3) : (part == 0 ? 4 : 5)) : 0);
            }
        }
    };
    const auto add_fence = [&](int x, int y, int z, uint16_t b) {
        const auto get = [&](int i, int j, int k) { return blocks[step_to(i, j, k)]; };
        const Paint paint{ tile.top[b], tile.side[b], 0, 0, false };
        const int arms = arms_of(get, x, y, z, b);
        if (shape_of(b) == Shape::WALL) {
            const bool post = has_post(get, x, y, z, arms);
            if (post) add_part(SOLID, x, y, z, { { 0.25, 0, 0.25 }, { 0.75, 1, 0.75 } }, paint, 0);
            const bool under = closed_faces(blocks[step_to(x, y + 1, z)], false) & 2, wall_above = shape_of(blocks[step_to(x, y + 1, z)]) == Shape::WALL;
            add_arms(SOLID, x, y, z, arms, 0.1875, 0, under || wall_above ? 1 : 0.875, post ? 0.25 : 0, paint);
            return;
        }
        add_part(SOLID, x, y, z, { { 0.375, 0, 0.375 }, { 0.625, 1, 0.625 } }, paint, 0);
        for (const double low : { 0.375, 0.75 }) add_arms(SOLID, x, y, z, arms, 0.0625, low, low + 0.1875, 0.125, paint);
    };
    const auto add_pane = [&](int x, int y, int z, uint16_t b) {
        const auto get = [&](int i, int j, int k) { return blocks[step_to(i, j, k)]; };
        const Paint paint{ tile.bottom[b], tile.side[b], tile.bottom[b], 0.2f, true };
        const int arms = arms_of(get, x, y, z, b);
        if (arms == 0) return add_part(CUTOUT, x, y, z, { { 0.4375, 0, 0.4375 }, { 0.5625, 1, 0.5625 } }, paint, 0);
        // Where one runs right through, the other joins it in the middle.
        add_arms(CUTOUT, x, y, z, arms, 0.0625, 0, 1, 0, paint);
    };
    const auto add_gate = [&](int x, int y, int z, uint16_t b) {
        const Paint paint{ tile.top[b], tile.side[b], 0, 0, false };
        const int side = side_of(b), way = side < 2 ? 0 : 2, across = 2 - way; // It opens along "way".
        // Between two walls it hangs a little lower.
        bool low = false;
        for (const int d : { -1, 1 }) low = low || shape_of(blocks[step_to(x + (across == 0 ? d : 0), y, z + (across == 0 ? 0 : d))]) == Shape::WALL;
        const double down = low ? 0.1875 : 0;
        const auto put = [&](double a0, double y0, double w0, double a1, double y1, double w1) { // Across, up, and along the way.
            Box box{ { 0, y0 - down, 0 }, { 0, y1 - down, 0 } };
            box.from[across] = a0;
            box.to[across] = a1;
            box.from[way] = w0;
            box.to[way] = w1;
            add_part(SOLID, x, y, z, box, paint, 0);
        };
        constexpr double P = 0.0625;
        for (const double a : { 0.0, 14 * P }) put(a, 5 * P, 7 * P, a + 2 * P, 1, 9 * P);
        if (!is_open(b)) {
            put(6 * P, 6 * P, 7 * P, 10 * P, 15 * P, 9 * P);
            for (const double y0 : { 6 * P, 12 * P }) { put(2 * P, y0, 7 * P, 6 * P, y0 + 3 * P, 9 * P); put(10 * P, y0, 7 * P, 14 * P, y0 + 3 * P, 9 * P); }
            return;
        }
        const bool up = side & 1;
        for (const double a : { 0.0, 14 * P }) {
            const double near_by = up ? 9 * P : 3 * P, tip = up ? 13 * P : P;
            put(a, 6 * P, tip, a + 2 * P, 15 * P, tip + 2 * P);
            for (const double y0 : { 6 * P, 12 * P }) put(a, y0, near_by, a + 2 * P, y0 + 3 * P, near_by + 4 * P);
        }
    };
    // Doors, trapdoors and ladders. The picture of a door is seen from the side where it stands closed,
    // with its hinge on the left.
    const auto add_board = [&](int x, int y, int z, uint16_t b) {
        const int number = tile.side[b];
        const Box box = box_of(b);
        const bool door = shape_of(b) == Shape::DOOR, flat = box.to[0] - box.from[0] == 1 && box.to[2] - box.from[2] == 1;
        const int stands = flat ? -1 : door ? stands_at(b) : shape_of(b) == Shape::LADDER ? clings_to(b) : side_of(b);
        const int at = step_to(x, y, z);
        const Glow glow = glow_in(at);
        // Which corner column of the cell the hinge is in: seen from outside at the side where it stands now.
        bool mirrored = false;
        if (door) mirrored = is_open(b) ? (form_of(b) & 4) == 0 : (form_of(b) & 4) != 0;
        for (int face = 0; face < 6; ++face) {
            const FaceShape &f = FACES[face];
            const int axis = f.out[0] != 0 ? 0 : f.out[1] != 0 ? 1 : 2, out = at + step_to(f.out[0], f.out[1], f.out[2]);
            const bool flush = f.out[axis] > 0 ? box.to[axis] >= 1 : box.from[axis] <= 0;
            if (flush && !face_shows(b, blocks[out], face)) continue;
            if (door && face < 2 && face == int(is_upper_door(b)) && shape_of(blocks[out]) == Shape::DOOR) continue; // Between its two halves.
            const bool front = !flat && face == FACE_ON[stands], back = !flat && face == FACE_ON[stands ^ 1];
            const bool broad = flat ? face < 2 : front || back;
            FaceCorner corners[4];
            for (int i = 0; i < 4; ++i) {
                const int *p = f.corners[i];
                FaceCorner &c = corners[i];
                const float in[3] = { float(p[0] ? box.to[0] : box.from[0]), float(p[1] ? box.to[1] : box.from[1]), float(p[2] ? box.to[2] : box.from[2]) };
                c.x = float(x - 1) + in[0];
                c.y = float(y - 1) + in[1];
                c.z = float(z - 1) + in[2];
                const int across = axis == 0 ? 2 : 0;
                float u = f.corners[1][across] > f.corners[0][across] ? in[across] : 1 - in[across], v = axis == 1 ? in[2] : 1 - in[1];
                if (broad && (front ? mirrored : back && !mirrored) && door) u = 1 - u;
                // The narrow sides show the outermost pixels of the picture.
                if (!broad && !flat) { if (axis == 1) { if (stands < 2) u = 0.5f / 16; else v = 0.5f / 16; } else u = 0.5f / 16 + 1.0f / 16 * float(i == 1 || i == 2); }
                if (!broad && flat) v = 0.5f / 16 + 1.0f / 16 * float(i >= 2);
                picture(c, u, v, number);
                colour(c, Tint::PLAIN, x - 1, z - 1);
                c.shade = shade_of(face);
                put_glow(c, flush && !is_cube(blocks[out]) ? glow_in(out) : glow);
            }
            add(CUTOUT, corners);
        }
    };
    // A chest or half of a wide one, with its latch. The pictures of a wide one show its left
    // half, as seen from the front. The right half is the same turned round.
    const auto add_chest = [&](int x, int y, int z, uint16_t b) {
        constexpr double PIXEL = 1 / 16.0;
        const int front = front_of(b), to_right = side_to_the_right(front), inside = other_half(b);
        const bool wide = inside >= 0, right_half = b >= CHEST_RIGHT_WEST;
        const Glow glow = glow_in(step_to(x, y, z));
        // How far along from one side of the cell to the other, up to 1 at the named side.
        const auto towards = [](const double (&at)[3], int side) { const double a = at[side < 2 ? 0 : 2]; return side & 1 ? a : 1 - a; };
        const auto add_part = [&](const Box &box, bool latch) {
            for (int face = 0; face < 6; ++face) {
                const FaceShape &f = FACES[face];
                if (face == 1 && (latch || is_cube(blocks[step_to(x, y - 1, z)]))) continue;
                if (wide && !latch && face == FACE_ON[inside]) continue;
                const bool ahead = face == FACE_ON[front], behind = face == FACE_ON[front ^ 1];
                const int number = latch ? tile.bottom[is_ender_chest(b) ? b : uint16_t(CHEST_WEST)] : face < 2 ? tile.top[b] : wide && !ahead && !behind ? tile.bottom[b] : tile.side[b];
                FaceCorner corners[4];
                for (int i = 0; i < 4; ++i) {
                    const int *p = f.corners[i];
                    const double at[3] = { p[0] ? box.to[0] : box.from[0], p[1] ? box.to[1] : box.from[1], p[2] ? box.to[2] : box.from[2] };
                    const int along = f.out[0] != 0 ? 2 : 0;
                    double u = f.corners[1][along] > f.corners[0][along] ? at[along] : 1 - at[along], v = 1 - at[1];
                    if (face < 2) { u = towards(at, to_right); v = towards(at, front); }
                    if (wide && (behind ? !right_half : right_half)) u = 1 - u;
                    FaceCorner &c = corners[i];
                    c.x = float(x - 1 + at[0]);
                    c.y = float(y - 1 + at[1]);
                    c.z = float(z - 1 + at[2]);
                    picture(c, float(u), float(v), number);
                    colour(c, Tint::PLAIN, x - 1, z - 1);
                    c.shade = shade_of(face);
                    put_glow(c, glow);
                }
                add(SOLID, corners);
            }
        };
        add_part(box_of(b), false);
        // The latch is two pixels wide, in the middle of the chest.
        const double low = wide ? (right_half ? 0 : 15 * PIXEL) : 7 * PIXEL, high = wide ? low + PIXEL : 9 * PIXEL;
        Box latch{ { 0, 7 * PIXEL, 0 }, { 0, 11 * PIXEL, 0 } };
        const int across = to_right < 2 ? 0 : 2, forward = front < 2 ? 0 : 2;
        latch.from[across] = to_right & 1 ? low : 1 - high;
        latch.to[across] = to_right & 1 ? high : 1 - low;
        latch.from[forward] = front & 1 ? 15 * PIXEL : 0;
        latch.to[forward] = front & 1 ? 1 : PIXEL;
        add_part(latch, true);
    };
    // Half of a bed: a mattress in its frame, and the two legs at its end. The upper edge of the
    // picture for the top points to the head of the bed.
    const auto add_bed = [&](int x, int y, int z, uint16_t b) {
        constexpr double PIXEL = 1 / 16.0, LEG = 3 * PIXEL;
        const int way = bed_way(b), end = is_bed_head(b) ? way : way ^ 1, to_right = side_to_the_right(way ^ 1);
        const Glow glow = glow_in(step_to(x, y, z));
        const auto towards = [](const double (&at)[3], int side) { const double a = at[side < 2 ? 0 : 2]; return side & 1 ? a : 1 - a; };
        const auto add_part = [&](const Box &box, bool leg) {
            for (int face = 0; face < 6; ++face) {
                const FaceShape &f = FACES[face];
                if (leg ? face == 0 || (face == 1 && is_cube(blocks[step_to(x, y - 1, z)])) : face == FACE_ON[end ^ 1]) continue;
                FaceCorner corners[4];
                for (int i = 0; i < 4; ++i) {
                    const int *p = f.corners[i];
                    const double at[3] = { p[0] ? box.to[0] : box.from[0], p[1] ? box.to[1] : box.from[1], p[2] ? box.to[2] : box.from[2] };
                    const double along = f.out[0] != 0 ? at[2] : at[0];
                    FaceCorner &c = corners[i];
                    c.x = float(x - 1 + at[0]);
                    c.y = float(y - 1 + at[1]);
                    c.z = float(z - 1 + at[2]);
                    if (face < 2) picture(c, float(towards(at, to_right)), float(1 - towards(at, way)), leg || face == 1 ? tile.bottom[b] : tile.top[b]);
                    else picture(c, float(along), float(1 - at[1]), leg ? tile.bottom[b] : tile.side[b]);
                    colour(c, Tint::PLAIN, x - 1, z - 1);
                    c.shade = shade_of(face);
                    put_glow(c, glow);
                }
                add(SOLID, corners);
            }
        };
        Box frame = box_of(b);
        frame.from[1] = LEG;
        add_part(frame, false);
        for (const int across : { 0, 1 }) {
            Box leg{ { 0, 0, 0 }, { 0, LEG, 0 } };
            const int forward = way < 2 ? 0 : 2, sideways = 2 - forward;
            leg.from[forward] = end & 1 ? 1 - LEG : 0;
            leg.from[sideways] = across ? 1 - LEG : 0;
            leg.to[forward] = leg.from[forward] + LEG;
            leg.to[sideways] = leg.from[sideways] + LEG;
            add_part(leg, true);
        }
    };
    const auto get = [&](int x, int y, int z) { return blocks[step_to(x, y, z)]; };
    // Water that can be seen from above, and that lies level with everything around it.
    const auto is_open = [&](int at) { return is_water(blocks[at]) && is_source(blocks[at]) && face_shows(WATER, blocks[at + 1], 0); };
    const auto is_calm = [&](int x, int y, int z) {
        const int at = step_to(x, y, z);
        if (!is_open(at) || shape_of(blocks[at]) != Shape::LIQUID) return false;
        for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) {
            const uint16_t beside = blocks[at + step_to(i, 0, k)];
            if (is_water(beside) ? !is_source(beside) || is_water(blocks[at + step_to(i, 1, k)]) : !is_solid(beside)) return false;
        }
        return true;
    };
    // Wide water in even light is drawn in squares of 4 x 4 blocks. This notes for each whether it is that.
    enum Wide : uint8_t { UNKNOWN, WIDE, BROKEN };
    Wide squares[REGION / 4][REGION / 4][REGION]{};
    const auto is_wide = [&](int x, int y, int z) {
        Wide &known = squares[(z - 1) / 4][(x - 1) / 4][y - 1];
        if (known == UNKNOWN) {
            const int first_x = (x - 1) / 4 * 4 + 1, first_z = (z - 1) / 4 * 4 + 1, above = step_to(first_x, y + 1, first_z);
            known = light ? WIDE : BROKEN;
            for (int k = 0; k < 4 && known == WIDE; ++k) for (int i = 0; i < 4 && known == WIDE; ++i) if (!is_calm(first_x + i, y, first_z + k)) known = BROKEN;
            for (int k = -1; k < 5 && known == WIDE; ++k) for (int i = -1; i < 5; ++i) if (light[above + step_to(i, 0, k)] != light[above]) known = BROKEN;
        }
        return known == WIDE;
    };
    const auto add_liquid = [&](int x, int y, int z) {
        const int at = step_to(x, y, z);
        const uint16_t b = blocks[at], above = blocks[at + 1];
        const Liquid kind = liquid_in(b);
        const Material material = kind == Liquid::WATER ? CLEAR : MOLTEN;
        const Tint tint = kind == Liquid::WATER ? Tint::WATER : Tint::PLAIN;
        const bool open = face_shows(b, above, 0);
        if (open && kind == Liquid::WATER && is_wide(x, y, z)) {
            if ((x - 1) % 4 == 0 && (z - 1) % 4 == 0) add_flat(CLEAR, x, z, 4, float(y - 1) + SURFACE, STILL, tint, glow_in(at + 1));
        } else {
            float high[2][2] = { { 1, 1 }, { 1, 1 } }; // At the corners, by X and Z.
            if (liquid_in(above) != kind) for (int i = 0; i < 2; ++i) for (int k = 0; k < 2; ++k) high[i][k] = height_at_corner(get, x + i, y, z + k, kind);
            float run_x, run_z;
            current(get, x, y, z, run_x, run_z);
            for (int face = 0; face < 6; ++face) {
                const FaceShape &f = FACES[face];
                if (face == 0 ? !open : !face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) continue;
                const bool runs = face > 1 || run_x != 0 || run_z != 0;
                const int out = at + step_to(f.out[0], f.out[1], f.out[2]), from = is_cube(blocks[out]) ? at : out;
                FaceCorner corners[4];
                for (int i = 0; i < 4; ++i) {
                    const int *p = f.corners[i];
                    FaceCorner &c = corners[i];
                    c.x = float(x - 1 + p[0]);
                    c.y = float(y - 1) + (p[1] ? high[p[0]][p[2]] : 0.0f);
                    c.z = float(z - 1 + p[2]);
                    // Its film runs along V: with the current, or down a side.
                    if (face > 1) { c.u = f.out[0] ? c.z : c.x; c.v = float(REGION) - c.y; }
                    else if (!runs) { c.u = c.x; c.v = c.z; }
                    else { c.u = c.x * run_z - c.z * run_x; c.v = c.x * run_x + c.z * run_z; }
                    colour(c, tint, x - 1 + p[0], z - 1 + p[2]);
                    c.shade = shade_of(face);
                    int along[2];
                    ways_along(f, p, along);
                    put_glow(c, from == out ? glow_at_corner(from, along[0], along[1]) : glow_in(from));
                }
                if (face < 2 && runs) {
                    // The film repeats after eight blocks. Neither coordinate may be negative.
                    float least_u = corners[0].u, least_v = corners[0].v;
                    for (const FaceCorner &c : corners) { least_u = std::min(least_u, c.u); least_v = std::min(least_v, c.v); }
                    for (FaceCorner &c : corners) { c.u -= std::floor(least_u / 8) * 8; c.v -= std::floor(least_v / 8) * 8; }
                }
                for (FaceCorner &c : corners) picture(c, c.u, c.v, runs ? RUNNING : STILL);
                add(material, corners);
            }
        }
    };
    for (int z = 1; z <= REGION; ++z) for (int x = 1; x <= REGION; ++x) {
        const uint16_t *column = blocks + step_to(x, 0, z);
        for (int y = 1; y <= REGION; ++y) {
            const uint16_t b = column[y];
            if (b == AIR || b >= BLOCK_COUNT) continue;
            const int at = step_to(x, y, z);
            if (only >= 0 && at != only) continue;
            const BlockType &type = BLOCKS[b];
            switch (type.shape) {
                case Shape::CUBE: case Shape::POWDER:
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) add_side(SOLID, x, y, z, b, face, 0, 0, 1);
                    }
                    break;
                case Shape::LIQUID: add_liquid(x, y, z); break;
                case Shape::PLANT: case Shape::TALL_PLANT: {
                    // Small plants stand a little off the middle, each its own way.
                    const uint32_t roll = hash_cell(position_seed, x, z);
                    const bool straight = is_sapling(b) || b == SUGAR_CANE || b == TWISTING_VINES;
                    const float off_x = straight ? 0 : float(int(roll & 7) - 3) / 24.0f, off_z = straight ? 0 : float(int(roll >> 3 & 7) - 3) / 24.0f;
                    for (int part = 0; part < (type.shape == Shape::TALL_PLANT ? 2 : 1); ++part)
                        add_crossed(x, float(y - 1 + part), z, off_x, off_z, part == 1 || type.shape == Shape::PLANT ? tile.top[b] : tile.side[b], type.tint, glow_in(at));
                    break;
                }
                case Shape::WATER_PLANT: {
                    add_liquid(x, y, z);
                    if (y > 1 && b == KELP && column[y - 1] == KELP) break;
                    // Kelp is drawn as one plant from its lowest block in this region up.
                    int high = 1;
                    while (b == KELP && y + high <= REGION && column[y + high] == KELP) ++high;
                    const int stem = b == KELP ? high - int(column[y + high] != KELP) : 0;
                    if (stem > 0) add_crossed(x, float(y - 1), z, 0, 0, tile.side[b], type.tint, glow_in(at + stem / 2), stem);
                    if (stem < high) add_crossed(x, float(y - 1 + stem), z, 0, 0, tile.top[b], type.tint, glow_in(at + stem));
                    break;
                }
                case Shape::HANGING: case Shape::WEB: add_crossed(x, float(y - 1), z, 0, 0, tile.top[b], type.tint, glow_in(at)); break;
                case Shape::CROP:
                    // The soil below is a little lower than its cell, and they reach down to it.
                    for (const float off : { 0.25f, 0.75f }) {
                        add_upright(x, float(y - 1) - 0.0625f, z, off, 0, off, 1, tile.top[b], type.tint, glow_in(at));
                        add_upright(x, float(y - 1) - 0.0625f, z, 0, off, 1, off, tile.top[b], type.tint, glow_in(at));
                    }
                    break;
                case Shape::TILLED: {
                    add_part(SOLID, x, y, z, { { 0, 0, 0 }, { 1, 0.9375, 1 } }, { tile.top[b], tile.side[b], 0, 0, false }, 0b10);
                    if (face_shows(b, blocks[at - 1], 1)) add_side(SOLID, x, y, z, b, 1, 0, 0, 1);
                    break;
                }
                case Shape::LANTERN: add_lantern(x, y, z, b); break;
                case Shape::FRAME: {
                    add_part(SOLID, x, y, z, { { 0, 0, 0 }, { 1, 0.8125, 1 } }, { tile.top[b], tile.side[b], 0, 0, false }, 0b10);
                    if (face_shows(b, blocks[at - 1], 1)) add_side(SOLID, x, y, z, b, 1, 0, 0, 1);
                    // The eye looks out of its socket.
                    if (b == END_FRAME_FILLED) add_part(SOLID, x, y, z, { { 0.25, 0.8125, 0.25 }, { 0.75, 1, 0.75 } }, { tile.top[b], tile.top[b], 0, 0, false }, 0b10);
                    break;
                }
                case Shape::ROD: {
                    // A thin rod on a small foot.
                    const Box rod = box_of(b);
                    const int side = form_of(b) < 4 ? form_of(b) : -1, along = side < 0 ? 1 : side < 2 ? 0 : 2;
                    const bool from_high = side < 0 ? form_of(b) == 5 : (side & 1) != 0;
                    Box foot = rod, stem = rod;
                    for (int a = 0; a < 3; ++a) if (a != along) { stem.from[a] = 0.4375; stem.to[a] = 0.5625; }
                    (from_high ? foot.from : foot.to)[along] = from_high ? 0.9375 : 0.0625;
                    (from_high ? stem.to : stem.from)[along] = from_high ? 0.9375 : 0.0625;
                    const Paint paint{ tile.top[b], tile.side[b], 0, 0, false };
                    add_part(SOLID, x, y, z, foot, paint, 0);
                    add_part(SOLID, x, y, z, stem, paint, 0);
                    break;
                }
                case Shape::SPIKE: {
                    const uint32_t roll = hash_cell(position_seed, x, z);
                    add_crossed(x, float(y - 1), z, float(int(roll & 7) - 3) / 24.0f, float(int(roll >> 3 & 7) - 3) / 24.0f, tile.top[b], type.tint, glow_in(at));
                    break;
                }
                case Shape::PAD:
                    add_crossed(x, float(y - 1), z, 0, 0, tile.side[b], type.tint, glow_in(at));
                    add_flat(CUTOUT, x, z, 1, float(y - 1) + 0.94f, tile.top[b], type.tint, glow_in(at));
                    break;
                case Shape::STALK: {
                    // A whole post at once, from its lowest block in this region up.
                    const uint32_t roll = hash_cell(position_seed, x, z);
                    const float off_x = float(int(roll & 3)) / 16.0f + 0.3125f, off_z = float(int(roll >> 2 & 3)) / 16.0f + 0.3125f;
                    if (b == BAMBOO_TOP) add_crossed(x, float(y - 1), z, off_x + 0.09375f - 0.5f, off_z + 0.09375f - 0.5f, tile.bottom[b], type.tint, glow_in(at));
                    if (y > 1 && shape_of(column[y - 1]) == Shape::STALK) break;
                    int high = 1;
                    while (y + high <= REGION && shape_of(column[y + high]) == Shape::STALK) ++high;
                    const bool ends = shape_of(column[y + high]) != Shape::STALK;
                    const float from[3] = { off_x, 0, off_z }, to[3] = { off_x + 0.1875f, float(high), off_z + 0.1875f };
                    add_box(SOLID, x, y, z, from, to, ends ? 0b111101 : 0b111100, { tile.top[b], tile.bottom[b], tile.side[b] }, type.tint, glow_in(at), glow_in(at + high - 1));
                    break;
                }
                case Shape::BRANCH: {
                    constexpr float LOW = 0.1875f, HIGH = 1 - LOW;
                    const int number = tile.side[b];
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
                        add_box(SOLID, x, y, z, from, to, sides, { number, number, number }, type.tint, glow_in(at), glow_in(at));
                    }
                    add_box(SOLID, x, y, z, { LOW, LOW, LOW }, { HIGH, HIGH, HIGH }, bare, { number, number, number }, type.tint, glow_in(at), glow_in(at));
                    break;
                }
                case Shape::CHEST: add_chest(x, y, z, b); break;
                case Shape::BED: add_bed(x, y, z, b); break;
                case Shape::LATTICE:
                    // Roots do not keep water out, so its surface goes on between them.
                    if (b == MANGROVE_ROOTS && (is_open(at + step_to(1, 0, 0)) || is_open(at - step_to(1, 0, 0)) || is_open(at + step_to(0, 0, 1)) || is_open(at - step_to(0, 0, 1))))
                        add_flat(CLEAR, x, z, 1, float(y - 1) + SURFACE, STILL, Tint::WATER, glow_in(at + 1));
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        if (face_shows(b, blocks[at + step_to(f.out[0], f.out[1], f.out[2])], face)) add_side(CUTOUT, x, y, z, b, face, 0, 0, 1);
                    }
                    break;
                case Shape::SLAB:
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        const uint16_t beside = blocks[at + step_to(f.out[0], f.out[1], f.out[2])];
                        if (face == 0 || (face_shows(b, beside, face) && (face == 1 || beside != b || b < FIRST_FORMS))) add_side(SOLID, x, y, z, b, face, 0, 0, 0.5f);
                    }
                    break;
                case Shape::UPPER_SLAB:
                    for (int face = 0; face < 6; ++face) {
                        const FaceShape &f = FACES[face];
                        const uint16_t beside = blocks[at + step_to(f.out[0], f.out[1], f.out[2])];
                        if (face == 1 || (face_shows(b, beside, face) && (face == 0 || beside != b))) add_side(SOLID, x, y, z, b, face, 0, 0.5f, 1);
                    }
                    break;
                case Shape::STAIRS: add_stairs(x, y, z, b); break;
                case Shape::FENCE: case Shape::WALL: add_fence(x, y, z, b); break;
                case Shape::PANE: add_pane(x, y, z, b); break;
                case Shape::FENCE_GATE: add_gate(x, y, z, b); break;
                case Shape::DOOR: case Shape::TRAPDOOR: case Shape::LADDER: add_board(x, y, z, b); break;
                case Shape::COVER:
                    if (b == LILY_PAD || b == SCULK_VEIN || b == LICHEN || b == LICHEN_ABOVE) {
                        add_flat(CUTOUT, x, z, 1, float(y - 1) + (b == LILY_PAD ? -0.08f : b == LICHEN_ABOVE ? 0.98f : 0.02f), tile.top[b], type.tint, glow_in(at));
                        break;
                    }
                    for (int face = 0; face < 6; ++face) if (face != 1) {
                        const FaceShape &f = FACES[face];
                        const uint16_t beside = blocks[at + step_to(f.out[0], f.out[1], f.out[2])];
                        if (face == 0 || (!is_cube(beside) && beside != b)) add_side(SOLID, x, y, z, b, face, 0, 0, snow_layers(b) ? 0.125f * snow_layers(b) : 0.0625f);
                    }
                    break;
                case Shape::VINE: {
                    constexpr float OFF = 0.04f;
                    const float low = float(y - 1);
                    switch (clings_to(b)) {
                        case 0: add_upright(x, low, z, OFF, 0, OFF, 1, tile.top[b], type.tint, glow_in(at)); break;
                        case 1: add_upright(x, low, z, 1 - OFF, 1, 1 - OFF, 0, tile.top[b], type.tint, glow_in(at)); break;
                        case 2: add_upright(x, low, z, 1, OFF, 0, OFF, tile.top[b], type.tint, glow_in(at)); break;
                        default: add_upright(x, low, z, 0, 1 - OFF, 1, 1 - OFF, tile.top[b], type.tint, glow_in(at));
                    }
                    break;
                }
                case Shape::POD: {
                    float from[3] = { 0.3125f, 0.25f, 0.3125f }, to[3] = { 0.6875f, 0.8125f, 0.6875f };
                    const int side = clings_to(b), axis = side < 2 ? 0 : 2;
                    if (side & 1) { from[axis] = 0.625f; to[axis] = 1; }
                    else { from[axis] = 0; to[axis] = 0.375f; }
                    const int back = axis == 0 ? (side & 1 ? 2 : 3) : (side & 1 ? 4 : 5);
                    add_box(SOLID, x, y, z, from, to, 0b111111 & ~(1 << back), { tile.top[b], tile.top[b], tile.top[b] }, type.tint, glow_in(at), glow_in(at));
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
                case Shape::TORCH: add_torch(x, y, z, b); break;
                case Shape::PORTAL:
                    // Two films a quarter of a block apart, each to be seen from both sides.
                    for (const float deep : { 0.375f, 0.625f }) {
                        FaceCorner corners[4];
                        for (int i = 0; i < 4; ++i) {
                            const bool right = i == 1 || i == 2, below = i >= 2;
                            FaceCorner &c = corners[i];
                            c.x = float(x - 1) + (b == PORTAL_X ? float(right) : deep);
                            c.y = float(y - 1 + int(!below));
                            c.z = float(z - 1) + (b == PORTAL_X ? deep : float(right));
                            picture(c, (b == PORTAL_X ? c.x : c.z) + 8 * deep, float(REGION) - c.y, STILL);
                            colour(c, Tint::PLAIN, x - 1, z - 1);
                            c.shade = 255;
                            put_glow(c, glow_in(at));
                        }
                        add(GATEWAY, corners);
                    }
                    break;
                case Shape::POOL: {
                    // One film that lies flat, seen from above and from below. Without any colour it shows stars instead of a swirl.
                    FaceCorner corners[4];
                    for (int i = 0; i < 4; ++i) {
                        const int *p = FACES[0].corners[i];
                        FaceCorner &c = corners[i];
                        c.x = float(x - 1 + p[0]);
                        c.y = float(y - 1) + 0.75f;
                        c.z = float(z - 1 + p[2]);
                        picture(c, c.x, c.z, STILL);
                        c.r = c.g = 0;
                        c.b = b == END_GATEWAY ? 255 : 0;
                        c.shade = 255;
                        put_glow(c, glow_in(at));
                    }
                    add(GATEWAY, corners);
                    break;
                }
                case Shape::NONE: break;
            }
        }
    }
}

// The most faces these blocks can have in any light.
inline int count_faces(const uint16_t *blocks) {
    static const Surroundings nowhere;
    int faces = 0;
    mesh_region(blocks, nullptr, nowhere, 0, [&](Material, const FaceCorner (&)[4]) { ++faces; });
    return faces;
}
} // namespace cairn
