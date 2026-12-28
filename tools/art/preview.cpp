// Draws land, blocks and creatures without the engine, for tools/art/art.py, which compiles
// and calls it. Blocks, light, faces and figures come from the game's own code. The part that
// a graphics card has in the game is repeated here: the shaders in game/art, in the same words.
#include "../../native/sandbox_world/core/block_mesh.h"
#include "../../native/sandbox_world/core/creatures.h"
#include "../../native/sandbox_world/core/figures.h"
#include "../../native/sandbox_world/core/light.h"
#include "../../native/sandbox_world/core/world.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace cairn;

struct V3 {
    double x = 0, y = 0, z = 0;
    V3 operator+(V3 o) const { return { x + o.x, y + o.y, z + o.z }; }
    V3 operator-(V3 o) const { return { x - o.x, y - o.y, z - o.z }; }
    V3 operator*(double f) const { return { x * f, y * f, z * f }; }
};
static double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static V3 unit(V3 a) { return a * (1 / std::sqrt(std::max(dot(a, a), 1e-12))); }
static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float smooth(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }

// ---- Pictures. Each comes with its smaller copies, made as in explore_art.gd. ----

struct Picture {
    struct Level { int wide, high; std::vector<uint8_t> rgba; };
    std::vector<Level> levels;
    const uint8_t *at(int level, int x, int y) const {
        const Level &l = levels[size_t(level)];
        return &l.rgba[size_t(4 * (((y % l.high + l.high) % l.high) * l.wide + (x % l.wide + l.wide) % l.wide))];
    }
    void shrink(bool keeps_gaps) {
        while (levels.back().wide > 1) {
            const Level &from = levels.back();
            Level to{ from.wide / 2, from.high / 2, {} };
            for (int y = 0; y < to.high; ++y) for (int x = 0; x < to.wide; ++x) for (int c = 0; c < 4; ++c) {
                int sum = 0;
                for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) sum += from.rgba[size_t(4 * ((2 * y + j) * from.wide + 2 * x + i) + c)];
                to.rgba.push_back(uint8_t((sum + 2) / 4));
            }
            levels.push_back(std::move(to));
        }
        if (!keeps_gaps) return;
        double share = 0;
        for (size_t i = 3; i < levels[0].rgba.size(); i += 4) share += levels[0].rgba[i] > 127;
        share /= double(levels[0].rgba.size() / 4);
        for (size_t n = 1; n < levels.size(); ++n) {
            std::vector<uint8_t> &data = levels[n].rgba;
            std::vector<size_t> strongest(data.size() / 4);
            for (size_t i = 0; i < strongest.size(); ++i) strongest[i] = i;
            std::stable_sort(strongest.begin(), strongest.end(), [&](size_t a, size_t b) { return data[a * 4 + 3] > data[b * 4 + 3]; });
            for (size_t i = 0; i < strongest.size(); ++i) data[strongest[i] * 4 + 3] = i < size_t(std::lround(double(strongest.size()) * share)) ? 255 : 0;
        }
    }
};
static std::vector<Picture> pictures;
static Picture skins, films[2];

static Picture read_sheet(FILE *file) {
    int32_t size[2];
    if (std::fread(size, 4, 2, file) != 2) std::exit(2);
    Picture p;
    p.levels.push_back({ size[0], size[1], std::vector<uint8_t>(size_t(4 * size[0] * size[1])) });
    if (std::fread(p.levels[0].rgba.data(), 1, p.levels[0].rgba.size(), file) != p.levels[0].rgba.size()) std::exit(2);
    return p;
}
static void read_sheets(const char *path) {
    FILE *file = std::fopen(path, "rb");
    if (!file) std::exit(2);
    const Picture sheet = read_sheet(file);
    skins = read_sheet(file);
    for (Picture &film : films) { film = read_sheet(file); film.shrink(false); }
    std::fclose(file);
    for (int top = 0; top < sheet.levels[0].high; top += 16) for (int left = 0; left < sheet.levels[0].wide; left += 16) {
        Picture tile;
        tile.levels.push_back({ 16, 16, {} });
        bool only_ends = true, gaps = false;
        for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
            const uint8_t *p = sheet.at(0, left + x, top + y);
            tile.levels[0].rgba.insert(tile.levels[0].rgba.end(), p, p + 4);
            only_ends = only_ends && (p[3] == 0 || p[3] == 255);
            gaps = gaps || p[3] == 0;
        }
        tile.shrink(only_ends && gaps);
        pictures.push_back(std::move(tile));
    }
}

// ---- The screen ----

static int W, H;
static std::vector<float> depth, screen; // One over the distance ahead, and red, green and blue from 0 to 1.
static V3 eye, ahead, right_of, up_of;
static double zoom; // Half the height of the screen in pixels, over the tangent of half its angle.
static float day_colour[3] = { 1, 1, 1 }, rest_colour[3] = {}, air[3], zenith[3];
static float air_from = 100, air_to = 128;
static bool has_sky = true;

static float strong(float level) { return level / (4 - 3 * level); }
static void light_of(float sun, float lamp, float (&out)[3]) { // As take_light() in light.gdshaderinc, at half brightness.
    const float l = 1.5f * strong(lamp / 60), s = strong(sun / 60), glow[3] = { l, l * (0.36f * l + 0.64f), l * (0.6f * l * l + 0.4f) };
    for (int c = 0; c < 3; ++c) {
        const float light = mix(std::min(rest_colour[c] + day_colour[c] * s + glow[c], 1.0f), 0.75f, 0.04f), dark = 1 - light;
        out[c] = mix(mix(light, 1 - dark * dark * dark * dark, 0.5f), 0.75f, 0.04f);
    }
}

struct Point { V3 at; float u, v, light[3]; };
struct Look { const Picture *picture; Material material; bool both_sides, creature; float tint[3], red, white, shine[3]; };

static void triangle(const Point (&in)[3], const Look &look) {
    // To the screen's axes, cut where it passes the eye.
    struct P { double x, y, z; float a[5]; };
    P raw[3], cut[4];
    int n = 0;
    for (int i = 0; i < 3; ++i) {
        const V3 d = in[i].at - eye;
        raw[i] = { dot(d, right_of), dot(d, up_of), dot(d, ahead), { in[i].u, in[i].v, in[i].light[0], in[i].light[1], in[i].light[2] } };
    }
    constexpr double NEAR_M = 0.05;
    for (int i = 0; i < 3; ++i) {
        const P &a = raw[i], &b = raw[(i + 1) % 3];
        if (a.z >= NEAR_M) cut[n++] = a;
        if ((a.z >= NEAR_M) != (b.z >= NEAR_M)) {
            const double t = (NEAR_M - a.z) / (b.z - a.z);
            P m{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, NEAR_M, {} };
            for (int k = 0; k < 5; ++k) m.a[k] = float(a.a[k] + (b.a[k] - a.a[k]) * t);
            cut[n++] = m;
        }
    }
    for (int third = 2; third < n; ++third) {
        const P *p[3] = { &cut[0], &cut[third - 1], &cut[third] };
        double sx[3], sy[3], sw[3];
        for (int i = 0; i < 3; ++i) { sw[i] = 1 / p[i]->z; sx[i] = W / 2.0 + zoom * p[i]->x * sw[i]; sy[i] = H / 2.0 - zoom * p[i]->y * sw[i]; }
        const double area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
        if (std::abs(area) < 1e-9 || (area < 0 && !look.both_sides)) continue; // Clockwise faces look at us.
        const int left = std::max(0, int(std::floor(std::min({ sx[0], sx[1], sx[2] }) - 0.5))), to = std::min(W - 1, int(std::ceil(std::max({ sx[0], sx[1], sx[2] })))),
                  top = std::max(0, int(std::floor(std::min({ sy[0], sy[1], sy[2] }) - 0.5))), end = std::min(H - 1, int(std::ceil(std::max({ sy[0], sy[1], sy[2] }))));
        // Everything over the distance ahead is even across the screen: a value and its two slopes.
        const auto plane = [&](double a, double b, double c, double (&out)[3]) {
            out[1] = ((b - a) * (sy[2] - sy[0]) - (c - a) * (sy[1] - sy[0])) / area;
            out[2] = ((c - a) * (sx[1] - sx[0]) - (b - a) * (sx[2] - sx[0])) / area;
            out[0] = a - out[1] * sx[0] - out[2] * sy[0];
        };
        double one[3], value[5][3], side[3][3];
        plane(sw[0], sw[1], sw[2], one);
        for (int k = 0; k < 5; ++k) plane(p[0]->a[k] * sw[0], p[1]->a[k] * sw[1], p[2]->a[k] * sw[2], value[k]);
        plane(1, 0, 0, side[0]);
        plane(0, 1, 0, side[1]);
        plane(0, 0, 1, side[2]);
        const auto &most = look.picture->levels;
        for (int y = top; y <= end; ++y) for (int x = left; x <= to; ++x) {
            const double px = x + 0.5, py = y + 0.5;
            if (side[0][0] + side[0][1] * px + side[0][2] * py < 0 || side[1][0] + side[1][1] * px + side[1][2] * py < 0 || side[2][0] + side[2][1] * px + side[2][2] * py < 0) continue;
            const double w = one[0] + one[1] * px + one[2] * py;
            float &nearest = depth[size_t(y * W + x)];
            if (float(w) <= nearest) continue;
            const double z = 1 / w, u = (value[0][0] + value[0][1] * px + value[0][2] * py) * z, v = (value[1][0] + value[1][1] * px + value[1][2] * py) * z;
            float texel[4];
            const int wide = most[0].wide, high = most[0].high;
            if (most.size() == 1) {
                const uint8_t *t = look.picture->at(0, int(std::floor(u)), int(std::floor(v)));
                for (int c = 0; c < 4; ++c) texel[c] = t[c] / 255.0f;
            } else {
                // How many of its pixels one of ours covers decides between which two copies we are.
                const double ux = (value[0][1] - u * one[1]) * z * wide, uy = (value[0][2] - u * one[2]) * z * wide, vx = (value[1][1] - v * one[1]) * z * high, vy = (value[1][2] - v * one[2]) * z * high;
                const double level = std::clamp(0.5 * std::log2(std::max({ ux * ux + vx * vx, uy * uy + vy * vy, 1e-9 })), 0.0, double(most.size() - 1));
                const int lower = int(level), upper = std::min(lower + 1, int(most.size()) - 1);
                const uint8_t *a = look.picture->at(lower, int(std::floor(u * most[size_t(lower)].wide)), int(std::floor(v * most[size_t(lower)].high))),
                              *b = look.picture->at(upper, int(std::floor(u * most[size_t(upper)].wide)), int(std::floor(v * most[size_t(upper)].high)));
                for (int c = 0; c < 4; ++c) texel[c] = mix(a[c], b[c], float(level - lower)) / 255.0f;
            }
            if (look.creature ? texel[3] < 0.4f : look.material == CUTOUT && texel[3] < 0.5f) continue;
            const double sideways = (px - W / 2.0) / zoom * z, upwards = (H / 2.0 - py) / zoom * z;
            const float fog = smooth(air_from, air_to, float(std::sqrt(z * z + sideways * sideways + upwards * upwards)));
            const float takes = look.material == SOLID && !look.creature ? std::clamp(texel[3] * 2 - 1, 0.0f, 1.0f) : 1.0f;
            float *out = &screen[size_t(3 * (y * W + x))];
            for (int c = 0; c < 3; ++c) {
                const float light = float((value[2 + c][0] + value[2 + c][1] * px + value[2 + c][2] * py) * z);
                float colour = texel[c];
                if (look.creature) {
                    colour *= look.tint[c] * (texel[3] < 0.9f || look.white > 1.5f ? 1.0f : light);
                    colour = mix(colour, light * (c == 0 ? 1.0f : c == 1 ? 0.12f : 0.08f), 0.42f * look.red);
                    if (look.white < 1.5f) colour = mix(colour, 1, look.white);
                } else colour *= mix(1, look.tint[c], takes) * (look.material == MOLTEN ? 1.0f : light);
                colour = mix(colour, air[c], fog);
                out[c] = look.material == CLEAR && !look.creature ? mix(out[c], colour, 0.72f) : colour;
            }
            if (look.material != CLEAR || look.creature) nearest = float(w);
        }
    }
}

static void paint_sky() {
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const V3 way = unit(ahead * zoom + right_of * (x + 0.5 - W / 2.0) + up_of * (H / 2.0 - y - 0.5));
        for (int c = 0; c < 3; ++c) screen[size_t(3 * (y * W + x) + c)] = has_sky ? mix(air[c], zenith[c], smooth(0.02f, 0.55f, float(way.y))) : air[c];
    }
}

// ---- Land, and stands on which things are shown ----

struct Faces { V3 corner; std::vector<std::array<FaceCorner, 4>> of[MATERIALS]; };

class Land {
public:
    using Cube = std::vector<uint16_t>; // 32 along each side, in the generator's order: up first, then X, then Z.
    explicit Land(World *w) : world(w) {}
    void clear() { cubes.clear(); around.clear(); }
    void set(int x, int y, int z, int block) { cube(floor_div(x, REGION), floor_div(y, REGION), floor_div(z, REGION))[size_t(place(x & 31, y & 31, z & 31))] = uint16_t(block); }
    int get(int x, int y, int z) { return cube(floor_div(x, REGION), floor_div(y, REGION), floor_div(z, REGION))[size_t(place(x & 31, y & 31, z & 31))]; }
    uint8_t light_at(int x, int y, int z) { // Sunlight and lamplight from 0 to 15, one after the other.
        light_around({ floor_div(x, REGION) * REGION, floor_div(y, REGION) * REGION, floor_div(z, REGION) * REGION });
        return light.both((x & 31) + 16, (y & 31) + 16, (z & 31) + 16);
    }
    Faces mesh(int rx, int ry, int rz, int biome) {
        Faces out;
        const int origin[3] = { rx * REGION, ry * REGION, rz * REGION };
        out.corner = { double(origin[0]), double(origin[1]), double(origin[2]) };
        light_around({ origin[0], origin[1], origin[2] });
        blocks.resize(REGION_CELLS);
        glow.resize(REGION_CELLS);
        bool empty = true;
        for (int z = 0; z < REGION_SIDE; ++z) for (int x = 0; x < REGION_SIDE; ++x) for (int y = 0; y < REGION_SIDE; ++y) {
            const size_t to = size_t(detail::step_to(x, y, z));
            blocks[to] = around[size_t(Light::at(x + 15, y + 15, z + 15))];
            glow[to] = light.both(x + 15, y + 15, z + 15);
            empty = empty && blocks[to] == AIR;
        }
        if (empty) return out;
        Surroundings surroundings;
        if (world) world->describe(origin[0], origin[1], origin[2], surroundings);
        if (!world) {
            const uint32_t colours[3] = { BIOMES[biome].grass, BIOMES[biome].leaves, BIOMES[biome].water };
            for (int kind = 0; kind < 3; ++kind) for (auto &colour : surroundings.colours[kind]) for (int part = 0; part < 3; ++part) colour[part] = uint8_t(colours[kind] >> (16 - 8 * part));
        }
        mesh_region(blocks.data(), glow.data(), surroundings, hash_cell(1, origin[0], origin[2]), [&](Material material, const FaceCorner (&c)[4]) { out.of[material].push_back({ c[0], c[1], c[2], c[3] }); });
        return out;
    }

private:
    static int place(int x, int y, int z) { return y + REGION * (x + REGION * z); }
    Cube &cube(int x, int y, int z) {
        const auto [found, is_new] = cubes.try_emplace({ x, y, z });
        if (is_new) {
            found->second.assign(size_t(REGION * REGION * REGION), AIR);
            if (world) world->build({ x * REGION, y * REGION, z * REGION, REGION, REGION, REGION, found->second.data() });
        }
        return found->second;
    }
    void light_around(std::array<int, 3> origin) {
        if (lit == origin && !around.empty()) return;
        lit = origin;
        around.resize(Light::CELLS);
        open_from.resize(Light::SIDE * Light::SIDE);
        const int x0 = origin[0] - 16, y0 = origin[1] - 16, z0 = origin[2] - 16;
        for (int k = 0; k < 64; k += 16) for (int i = 0; i < 64; i += 16) {
            for (int j = 0; j < 64; j += 16) {
                const Cube &from = cube(floor_div(x0 + i, REGION), floor_div(y0 + j, REGION), floor_div(z0 + k, REGION));
                for (int c = 0; c < 16; ++c) for (int a = 0; a < 16; ++a)
                    std::memcpy(&around[size_t(Light::at(i + a, j, k + c))], &from[size_t(place((x0 + i + a) & 31, (y0 + j) & 31, (z0 + k + c) & 31))], 16 * sizeof(uint16_t));
            }
            int16_t line[256];
            if (world) world->skyline(floor_div(x0 + i, 16), floor_div(z0 + k, 16), line);
            for (int c = 0; c < 16; ++c) for (int a = 0; a < 16; ++a) {
                int open = world ? line[c * 16 + a] : 1;
                if (!world) for (int y = 40; y > 0; --y) if (get(x0 + i + a, y, z0 + k + c) != AIR) { open = y + 1; break; }
                open_from[size_t((k + c) * 64 + i + a)] = open - y0;
            }
        }
        light.work_out(around.data(), open_from.data());
    }
    World *world;
    std::map<std::array<int, 3>, Cube> cubes;
    std::array<int, 3> lit{ 1 << 30, 0, 0 };
    std::vector<uint16_t> around, blocks;
    std::vector<uint8_t> glow;
    std::vector<int> open_from;
    Light light;
};

static void draw(const Faces &faces, Material material) {
    for (const auto &face : faces.of[material]) {
        Point c[4];
        const int number = int(std::floor(face[0].v / 64));
        const bool film = material == CLEAR || material == MOLTEN;
        Look look{ film ? &films[material == MOLTEN] : &pictures[size_t(number)], material, material == CUTOUT || material == CLEAR, false, { face[0].r / 255.0f, face[0].g / 255.0f, face[0].b / 255.0f }, 0, 0, {} };
        for (int i = 0; i < 4; ++i) {
            const FaceCorner &f = face[size_t(i)];
            c[i].at = faces.corner + V3{ f.x, f.y, f.z };
            c[i].u = film ? f.u / 8 : f.u;
            c[i].v = film ? std::fmod(f.v, 64.0f) / 8 : f.v - 64.0f * float(number);
            light_of(f.sun, f.lamp, c[i].light);
            for (float &part : c[i].light) part *= f.shade / 255.0f;
        }
        triangle({ c[0], c[1], c[2] }, look);
        triangle({ c[0], c[2], c[3] }, look);
    }
}

// The six sides of every box, unfolded as in creature.gdshader.
static void draw(const Figures &figures, V3 origin) {
    for (size_t row = 0; row < figures.rows.size(); row += Figures::NUMBERS) {
        const float *n = &figures.rows[row];
        const V3 axis[3] = { { n[0], n[4], n[8] }, { n[1], n[5], n[9] }, { n[2], n[6], n[10] } }, middle = origin + V3{ n[3], n[7], n[11] };
        const int part = int(n[16]);
        const double wide = PARTS[part].wide, high = PARTS[part].high, deep = PARTS[part].deep;
        Look look{ &skins, SOLID, true, true, { n[12], n[13], n[14] }, n[15], n[19], {} };
        float light[3];
        light_of(n[17], n[18], light);
        for (int face = 0; face < 6; ++face) {
            const int along = face / 2, one = (along + 1) % 3, two = (along + 2) % 3;
            const double end = face % 2 ? 0.5 : -0.5;
            const V3 out = unit(axis[along] * (2 * end));
            if (dot(eye - (middle + axis[along] * end), out) <= 0) continue;
            const double bright = std::min(1.0, 0.45 + 0.6 * std::max(dot(out, { -0.259, 0.864, -0.432 }), 0.0) + 0.25 * std::max(dot(out, { 0.337, 0.842, 0.421 }), 0.0));
            Point c[4];
            for (int i = 0; i < 4; ++i) {
                double v[3];
                v[along] = end;
                v[one] = i == 1 || i == 2 ? 0.5 : -0.5;
                v[two] = i >= 2 ? 0.5 : -0.5;
                c[i].at = middle + axis[0] * v[0] + axis[1] * v[1] + axis[2] * v[2];
                const double x = 0.5 - v[0] * 0.998, y = 0.5 - v[1] * 0.998, z = 0.5 - v[2] * 0.998;
                double left, top;
                if (along == 1) { left = deep + x * wide + (end < 0 ? wide : 0); top = z * deep; }
                else {
                    left = along == 2 ? (end < 0 ? deep + x * wide : 2 * deep + wide + (1 - x) * wide) : end > 0 ? z * deep : deep + wide + (1 - z) * deep;
                    top = deep + y * high;
                }
                c[i].u = float(LAYOUT.left[part] + left);
                c[i].v = float(LAYOUT.top[part] + top);
                for (int k = 0; k < 3; ++k) c[i].light[k] = light[k] * float(bright);
            }
            triangle({ c[0], c[1], c[2] }, look);
            triangle({ c[0], c[2], c[3] }, look);
        }
    }
}

static void look_from(V3 from, double yaw, double pitch, double degrees) {
    eye = from;
    ahead = { -std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch) };
    right_of = { std::cos(yaw), 0, -std::sin(yaw) };
    up_of = cross(right_of, ahead);
    zoom = H / 2.0 / std::tan(degrees * 3.14159265358979 / 360);
}
static bool in_view(const Faces &f) {
    const V3 to = f.corner + V3{ 16, 16, 16 } - eye;
    const double z = dot(to, ahead), reach = 27.8, w = W / 2.0 / zoom, h = H / 2.0 / zoom;
    return z > -reach && std::abs(dot(to, right_of)) < z * w + reach * std::sqrt(1 + w * w) && std::abs(dot(to, up_of)) < z * h + reach * std::sqrt(1 + h * h);
}
static Creature stand_up(int species, V3 at, double yaw, uint8_t both) {
    Creature c;
    c.species = Species(species);
    c.number = uint32_t(species + 1);
    c.x = at.x;
    c.y = at.y;
    c.z = at.z;
    c.yaw = c.body = c.head = float(yaw);
    c.health = SPECIES[species].health;
    c.stride = 1.2f;
    c.swing = species == 14 ? 1 : 0.35f; // City guards open their petals. By number, because older versions do not have them.
    c.sun = both >> 4;
    c.lamp = both & 15;
    c.before = c.pose();
    return c;
}
static void render(Land &land, std::vector<Faces> &regions, const std::vector<Creature> &creatures) {
    (void)land;
    paint_sky();
    std::sort(regions.begin(), regions.end(), [](const Faces &a, const Faces &b) {
        const V3 half{ 16, 16, 16 }, p = a.corner + half - eye, q = b.corner + half - eye;
        return dot(p, p) < dot(q, q);
    });
    for (const Material material : { SOLID, CUTOUT, MOLTEN }) for (const Faces &f : regions) if (in_view(f)) draw(f, material);
    Figures figures;
    figures.ticks = 40;
    const double origin[3] = { std::floor(eye.x), std::floor(eye.y), std::floor(eye.z) };
    for (const Creature &c : creatures) figures.show(c, { { origin[0], origin[1], origin[2] }, { eye.x, eye.y, eye.z }, { ahead.x, ahead.y, ahead.z }, 1 });
    draw(figures, { origin[0], origin[1], origin[2] });
    for (auto f = regions.rbegin(); f != regions.rend(); ++f) if (in_view(*f)) draw(*f, CLEAR);
}

// Looks at everything between two corners from far away with a narrow view, so that it fills the picture.
static void look_at_all(V3 low, V3 high, double yaw, double pitch) {
    look_from({}, yaw, pitch, 6);
    double least[2] = { 1e9, 1e9 }, most[2] = { -1e9, -1e9 };
    for (const double x : { low.x, high.x }) for (const double y : { low.y, high.y }) for (const double z : { low.z, high.z }) {
        const double on[2] = { dot({ x, y, z }, right_of), dot({ x, y, z }, up_of) };
        for (int a = 0; a < 2; ++a) { least[a] = std::min(least[a], on[a]); most[a] = std::max(most[a], on[a]); }
    }
    const double away = std::max((most[0] - least[0]) * 1.04 * zoom / W, (most[1] - least[1]) * 1.04 * zoom / H);
    eye = right_of * ((least[0] + most[0]) / 2) + up_of * ((least[1] + most[1]) / 2) + ahead * (dot((low + high) * 0.5, ahead) - away);
}
// Icons of 32 x 32 pixels, from the corner between south and east, half as steep as a wall is high.
static int draw_icons(const std::vector<int> &wanted, const char *out) {
    constexpr int SIDE = 32, ACROSS = 16;
    constexpr double PIXELS = 19.8, FAR_OFF = 200;
    const int rows = (int(wanted.size()) + ACROSS - 1) / ACROSS;
    std::vector<uint8_t> sheet(size_t(rows * SIDE * ACROSS * SIDE * 4), 0);
    W = H = SIDE;
    Land land(nullptr);
    for (size_t n = 0; n < wanted.size(); ++n) {
        const uint16_t block = uint16_t(wanted[n]);
        const bool two = shape_of(block) == Shape::FENCE || shape_of(block) == Shape::WALL; // These are known by what joins them.
        land.clear();
        for (int i = 0; i < (two ? 2 : 1); ++i) land.set(8 + i, 8, 8, block);
        depth.assign(size_t(W * H), 0);
        screen.assign(size_t(3 * W * H), 0);
        ahead = { -0.6123724, -0.5, -0.6123724 };
        right_of = { 0.7071068, 0, -0.7071068 };
        up_of = { -0.3535534, 0.8660254, -0.3535534 };
        zoom = PIXELS * FAR_OFF;
        eye = V3{ two ? 9.0 : 8.5, 8.5, 8.5 } - ahead * FAR_OFF;
        const Faces faces = land.mesh(0, 0, 0, PLAINS);
        for (const Material material : { SOLID, CUTOUT }) draw(faces, material);
        for (int y = 0; y < SIDE; ++y) for (int x = 0; x < SIDE; ++x) if (depth[size_t(y * W + x)] > 0) {
            uint8_t *to = &sheet[size_t(4 * ((int(n) / ACROSS * SIDE + y) * ACROSS * SIDE + int(n) % ACROSS * SIDE + x))];
            for (int c = 0; c < 3; ++c) to[c] = uint8_t(std::clamp(screen[size_t(3 * (y * W + x) + c)], 0.0f, 1.0f) * 255 + 0.5f);
            to[3] = 255;
        }
    }
    FILE *file = std::fopen(out, "wb");
    if (!file) return 2;
    std::fwrite(sheet.data(), 1, sheet.size(), file);
    std::fclose(file);
    return 0;
}

// ---- What art.py asks for: preview SHEETS OUT WIDTH HEIGHT NIGHT AIR ZENITH land|stand|scene|icons ... ----

int main(int count, char **words) {
    int next = 1;
    const auto word = [&]() -> std::string { if (next >= count) std::exit(3); return words[next++]; };
    const auto number = [&]() { return std::atof(word().c_str()); };
    const std::string sheets = word(), out = word();
    W = int(number());
    H = int(number());
    const bool night = number() != 0;
    for (float *colour : { air, zenith }) {
        const long value = std::strtol(word().c_str(), nullptr, 16);
        for (int c = 0; c < 3; ++c) colour[c] = float(value >> (16 - 8 * c) & 255) / 255;
    }
    if (night) for (int c = 0; c < 3; ++c) day_colour[c] = c == 2 ? 0.24f : 0.115f; // As light_at() in sky.gd at midnight.
    read_sheets(sheets.c_str());
    depth.assign(size_t(W * H), 0);
    screen.assign(size_t(3 * W * H), 0);
    const std::string what = word();
    std::vector<Faces> regions;
    std::vector<Creature> creatures;
    std::unique_ptr<World> world;
    std::unique_ptr<Land> land;
    if (what == "icons") {
        std::vector<int> wanted;
        while (next < count) wanted.push_back(int(number()));
        has_sky = false;
        air_from = 1e6;
        air_to = 2e6;
        return draw_icons(wanted, out.c_str());
    }
    if (what == "scene") {
        // Blocks from a file, each with its place, seen from outside or from the place given last.
        land = std::make_unique<Land>(nullptr);
        const int biome = int(number());
        const double yaw = number() * 3.14159265358979 / 180, pitch = number() * 3.14159265358979 / 180;
        FILE *file = std::fopen(word().c_str(), "r");
        if (!file) return 2;
        V3 low{ 1e9, 1e9, 1e9 }, high{ -1e9, -1e9, -1e9 };
        for (int x, y, z, block; std::fscanf(file, "%d %d %d %d", &x, &y, &z, &block) == 4;) {
            land->set(x, y, z, block);
            low = { std::min(low.x, double(x)), std::min(low.y, double(y)), std::min(low.z, double(z)) };
            high = { std::max(high.x, x + 1.0), std::max(high.y, y + 1.0), std::max(high.z, z + 1.0) };
        }
        std::fclose(file);
        has_sky = false;
        air_from = 1e6;
        air_to = 2e6;
        if (next < count) {
            const V3 from{ number(), number(), number() };
            look_from(from, yaw, pitch, 75);
        } else look_at_all(low, high, yaw, pitch);
        const auto region = [](double at) { return floor_div(int(std::floor(at)), REGION); };
        for (int z = region(low.z); z <= region(high.z); ++z) for (int x = region(low.x); x <= region(high.x); ++x) for (int y = region(low.y); y <= region(high.y); ++y) regions.push_back(land->mesh(x, y, z, biome));
    } else if (what == "land") {
        const Biome biome = Biome(int(number()));
        const int near_x = int(number()), near_z = int(number()), view_m = int(number());
        const bool chooses = number() != 0;
        double yaw = number() * 3.14159265358979 / 180;
        const double pitch = number() * 3.14159265358979 / 180, up = number();
        const double fixed[3] = { number(), number(), number() }; // The eyes, if the height is not 0.
        const Dimension dimension = Dimension(dimension_of(biome));
        world = std::make_unique<World>(dimension, 738, 64);
        land = std::make_unique<Land>(world.get());
        Place p = world->arrive_in(biome, near_x, near_z);
        if (!p.found) { std::fprintf(stderr, "There is no such biome near this place\n"); return 4; }
        const bool cave = dimension == OVERWORLD && is_cave_biome(biome);
        const float rest[3][3] = { { 0, 0, 0 }, { 0.17f, 0.125f, 0.095f }, { 0.29f, 0.30f, 0.28f } };
        for (int c = 0; c < 3; ++c) {
            rest_colour[c] = cave ? 0.3f : rest[dimension][c]; // Caves are black without a torch, so they get some light here.
            if (dimension != OVERWORLD) day_colour[c] = 0;
        }
        has_sky = dimension == OVERWORLD && !cave;
        air_to = float(dimension == NETHER ? std::min(view_m, 160) : view_m);
        air_from = air_to * (dimension == NETHER ? 0.1f : dimension == THE_END ? 0.4f : 0.8f);
        V3 from{ p.x + 0.5, p.y + 1.62, p.z + 0.5 };
        const auto free_at = [&](V3 at) { return land->get(int(std::floor(at.x)), int(std::floor(at.y)), int(std::floor(at.z))) == AIR; };
        for (double risen = 0; risen < up && free_at(from + V3{ 0, 0.75, 0 }); risen += 0.5) from.y += 0.5;
        if (fixed[1] != 0) from = { fixed[0], fixed[1], fixed[2] };
        if (chooses) {
            // Where one can see far, but not into nothing.
            double best = -1;
            for (int turn = 0; turn < 16; ++turn) {
                double sum = 0;
                for (const double sideways : { -0.45, -0.15, 0.15, 0.45 }) for (const double tilt : { -0.25, -0.1, 0.05 }) {
                    const double angle = turn * 6.2831853 / 16 + sideways;
                    const V3 way{ -std::sin(angle) * std::cos(tilt), std::sin(tilt), -std::cos(angle) * std::cos(tilt) };
                    double far = 1;
                    while (far < 40 && free_at(from + way * far)) far += 1;
                    sum += far < 5 ? far - 20 : std::min(far, 28.0);
                }
                if (sum > best || turn == 0) { best = sum; yaw = turn * 6.2831853 / 16; }
            }
        }
        look_from(from, yaw, pitch, 75);
        const int cx = floor_div(int(std::floor(eye.x)), REGION), cy = floor_div(int(std::floor(eye.y)), REGION), cz = floor_div(int(std::floor(eye.z)), REGION), reach = view_m / REGION;
        const Extent e = extent_of(dimension);
        for (int z = -reach; z <= reach; ++z) for (int x = -reach; x <= reach; ++x) for (int y = -2; y <= 2; ++y) {
            if (x * x + z * z > (reach + 1) * (reach + 1) || (cy + y) * REGION < e.bottom || (cy + y) * REGION >= e.top) continue;
            Faces probe;
            probe.corner = { double((cx + x) * REGION), double((cy + y) * REGION), double((cz + z) * REGION) };
            if (in_view(probe)) regions.push_back(land->mesh(cx + x, cy + y, cz + z, biome));
        }
        // The creatures stand in a row on the ground ahead.
        const int herd = count - next;
        for (int i = 0; i < herd; ++i) {
            const double away = 5 + 1.5 * (i % 2), aside = (i - (herd - 1) / 2.0) * 1.9;
            V3 at = eye + V3{ -std::sin(yaw), 0, -std::cos(yaw) } * away + right_of * aside;
            int y = int(std::floor(eye.y));
            const int x = int(std::floor(at.x)), z = int(std::floor(at.z));
            while (is_solid(uint16_t(land->get(x, y, z)))) ++y;
            while (y > e.bottom && !is_solid(uint16_t(land->get(x, y - 1, z)))) --y;
            creatures.push_back(stand_up(int(number()), { x + 0.5, double(y), z + 0.5 }, yaw + 3.14159 + (i % 2 ? -0.7 : 0.6), land->light_at(x, y, z)));
        }
        std::printf("%.1f %.2f %.1f looking %.0f\n", eye.x, eye.y, eye.z, yaw * 180 / 3.14159265);
    } else {
        // A stand: every block as a small wall or bed of itself, every creature from in front and from behind.
        land = std::make_unique<Land>(nullptr);
        const int biome = int(number()), across = int(number());
        double x = 0, tallest = 1;
        has_sky = false;
        air_from = 1e6;
        air_to = 2e6;
        while (next < count) {
            const std::string kind = word();
            const int which = int(number());
            if (kind == "creature") {
                const double wide = std::max(SPECIES[which].wide, 0.6) * 2.1;
                for (const double turn : { 3.14159 + 0.65, 0.55 }) {
                    creatures.push_back(stand_up(which, { x + wide / 2, 0, -1 }, turn, 15 << 4));
                    x += wide;
                }
                tallest = std::max(tallest, double(SPECIES[which].high) + 0.2);
                x += 0.8;
                continue;
            }
            const int upper = int(number()), ground = int(number()), high = kind == "wall" ? across == 4 ? 3 : 2 : 1, left = int(x);
            const int front = int(std::lround(x * std::tan(0.5))) - 1; // So that all stand on one line across the screen.
            for (int i = 0; i < across; ++i) for (int k = 0; k < 2; ++k) {
                if (kind == "wall") { for (int y = 0; y < high; ++y) land->set(left + i, y, front - k, which); continue; }
                if (kind == "front") { for (int y = 0; y < 2; ++y) land->set(left + i, y, front - k, k == 0 ? which : upper); continue; }
                if (kind == "hangs") { land->set(left + i, 2, front - k, ground); land->set(left + i, 1, front - k, which); continue; }
                land->set(left + i, 0, front - k, ground);
                if (kind == "bed") { if (i % 2 == 0) land->set(left + i, 1, front - k, k == 0 ? which : upper); continue; }
                if (kind == "one" && (i + k) % 2 != 0) continue;
                land->set(left + i, 1, front - k, which);
                if (upper > 0) land->set(left + i, 2, front - k, upper);
            }
            tallest = std::max(tallest, kind == "wall" ? double(high) : upper > 0 && kind == "on" ? 3.0 : kind == "hangs" ? 3.0 : 2.0);
            x += across + 1;
        }
        x -= creatures.empty() ? 1 : 0.8;
        // Far away with a narrow view, from the left and from above, so that three sides show.
        const double pitch = -0.42, yaw = creatures.empty() ? -0.5 : 0, degrees = 14;
        look_from({}, yaw, pitch, degrees);
        double low[2] = { 1e9, 1e9 }, most[2] = { -1e9, -1e9 };
        const double lean = creatures.empty() ? std::tan(0.5) : 0, last = x - across;
        for (const double i : { 0.0, x }) for (const double j : { 0.0, tallest }) for (const double k : { -2.0, 0.0 }) {
            const V3 at{ i, j, k + (i > 0 ? std::round(last * lean) : 0) };
            const double on[2] = { dot(at, right_of), dot(at, up_of) };
            for (int a = 0; a < 2; ++a) { low[a] = std::min(low[a], on[a]); most[a] = std::max(most[a], on[a]); }
        }
        const double away = std::max((most[0] - low[0]) * 1.04 * zoom / W, (most[1] - low[1]) * 1.06 * zoom / H);
        eye = right_of * ((low[0] + most[0]) / 2) + up_of * ((low[1] + most[1]) / 2) + ahead * (dot(V3{ x / 2, 1, x / 2 * lean - 1 }, ahead) - away);
        for (int r = 0; r <= int(x) / REGION; ++r) for (const int s : { -1, 0 }) regions.push_back(land->mesh(r, 0, s, biome));
        // Figures leave out what is far away, so for them the eye comes closer. All of it is drawn from where it is.
        if (!creatures.empty()) {
            render(*land, regions, {});
            Figures figures;
            figures.ticks = 40;
            for (const Creature &c : creatures) {
                const V3 close = V3{ c.x, c.y + 1, c.z } - ahead * 5;
                figures.show(c, { { 0, 0, 0 }, { close.x, close.y, close.z }, { ahead.x, ahead.y, ahead.z }, 1 });
            }
            draw(figures, {});
            creatures.clear();
            regions.clear();
        }
    }
    if (!regions.empty()) render(*land, regions, creatures);
    std::vector<uint8_t> bytes(screen.size());
    for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = uint8_t(std::clamp(screen[i], 0.0f, 1.0f) * 255 + 0.5f);
    FILE *file = std::fopen(out.c_str(), "wb");
    if (!file) return 2;
    std::fwrite(bytes.data(), 1, bytes.size(), file);
    std::fclose(file);
    return 0;
}
