#pragma once
#include "creatures.h"

namespace cairn {
// Explosions, by the rules of Java Edition: in every direction something flies out from the
// middle that loses its force in the air and more of it in blocks, and tears apart what it
// still can. Whoever stands near is hurt and thrown away, unless something is in between.

// How well a block withstands that.
constexpr float resistance_of(uint16_t block) {
    if (block == AIR || is_portal(block)) return 0;
    if (is_pool(block) || is_end_frame(block)) return 3600000;
    if (is_infested(block)) return 0.75f;
    if (is_ender_chest(block)) return 600;
    if (lies(block)) return resistance_of(first_form(block));
    if (block >= FIRST_FORMS) {
        const BlockType &type = BLOCKS[block];
        if (block == CRYING_OBSIDIAN) return 1200;
        if (is_loot(block)) return 2.5f;
        if (is_cage(block)) return 5;
        if (shape_of(block) == Shape::LANTERN) return 3.5f;
        if (first_form(block) == END_STONE_BRICK_STAIRS_WEST || first_form(block) == END_STONE_BRICK_SLAB || block == END_STONE_BRICK_WALL) return 9;
        if (type.tool == Tool::AXE) return shape_of(block) == Shape::LADDER ? 0.4f : 3;
        return type.tool != Tool::PICKAXE || type.hardness < 100 ? float(type.hardness) / 100 : opens(block) ? 5 : 6;
    }
    if (liquid_in(block) != Liquid::NONE) return 100;
    switch (block) {
        case BEDROCK: return 3600000;
        case OBSIDIAN: case ANCIENT_DEBRIS: return 1200;
        case END_STONE: case END_STONE_BRICKS: return 9;
        case STONE: case COBBLE: case MOSSY_COBBLE: case GRANITE: case DIORITE: case ANDESITE: case POLISHED_GRANITE: case POLISHED_DIORITE: case POLISHED_ANDESITE: case TUFF:
        case DEEPSLATE: case COBBLED_DEEPSLATE: case POLISHED_DEEPSLATE: case DEEPSLATE_BRICKS: case DEEPSLATE_TILES: case STONE_BRICKS: case MOSSY_STONE_BRICKS: case CRACKED_STONE_BRICKS:
        case BLACKSTONE: case POLISHED_BLACKSTONE: case BLACKSTONE_BRICKS: case BRICKS: case NETHER_BRICKS: case SMOOTH_STONE: case SMOOTH_SANDSTONE: case SMOOTH_RED_SANDSTONE: case SMOOTH_QUARTZ:
        case COAL_BLOCK: case IRON_BLOCK: case GOLD_BLOCK: case DIAMOND_BLOCK: case EMERALD_BLOCK: case REDSTONE_BLOCK: case COPPER_BLOCK: case RAW_IRON_BLOCK: case RAW_COPPER_BLOCK: case RAW_GOLD_BLOCK: case CUT_COPPER: case PURPUR: return 6;
        case BASALT: case POLISHED_BASALT: case SMOOTH_BASALT: case TERRACOTTA: case WHITE_TERRACOTTA: case ORANGE_TERRACOTTA: case YELLOW_TERRACOTTA: case BROWN_TERRACOTTA: case RED_TERRACOTTA: case GREY_TERRACOTTA: return 4.2f;
        case DEEP_COAL_ORE: case DEEP_COPPER_ORE: case DEEP_IRON_ORE: case DEEP_GOLD_ORE: case DEEP_REDSTONE_ORE: case DEEP_LAPIS_ORE: case DEEP_DIAMOND_ORE: case DEEP_EMERALD_ORE: return 3;
        case DRIPSTONE: return 1;
        default: return block >= MAGENTA_TERRACOTTA && block <= BLACK_TERRACOTTA ? 4.2f : is_planks(block) ? 3 : std::max(BLOCKS[block].hardness, 0) / 100.0f;
    }
}

class Blast {
public:
    static constexpr int SIDE = 16, REACH = 12; // Rays along an edge of the cube they go through, and how far any of them can get.
    struct Cell { int x, y, z; uint16_t block; };

    // Which blocks one of this power tears apart.
    static std::vector<Cell> find(Physics::Ground &ground, const Burst &at, Dice &dice) {
        constexpr int ACROSS = 2 * REACH + 1;
        std::vector<char> known(size_t(ACROSS) * ACROSS * ACROSS, 0);
        std::vector<Cell> found;
        const int middle[3] = { int(std::floor(at.x)), int(std::floor(at.y)), int(std::floor(at.z)) };
        for (int i = 0; i < SIDE; ++i) for (int j = 0; j < SIDE; ++j) for (int k = 0; k < SIDE; ++k) {
            if (i > 0 && i < SIDE - 1 && j > 0 && j < SIDE - 1 && k > 0 && k < SIDE - 1) continue;
            double way[3] = { i / 7.5 - 1, j / 7.5 - 1, k / 7.5 - 1 };
            const double length = std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
            for (double &w : way) w = w / length * 0.3;
            double x = at.x, y = at.y, z = at.z;
            for (float force = at.power * (0.7f + 0.6f * float(dice.roll(10000)) / 10000); force > 0; force -= 0.225f) {
                const int cell[3] = { int(std::floor(x)), int(std::floor(y)), int(std::floor(z)) };
                const int a = cell[0] - middle[0] + REACH, b = cell[1] - middle[1] + REACH, c = cell[2] - middle[2] + REACH;
                if (a < 0 || b < 0 || c < 0 || a >= ACROSS || b >= ACROSS || c >= ACROSS) break;
                const uint16_t block = ground.get(cell[0], cell[1], cell[2]);
                if (block == Physics::Ground::UNKNOWN) break;
                if (block != AIR) force -= (resistance_of(block) + 0.3f) * 0.3f;
                if (char &seen = known[size_t(a + ACROSS * (b + ACROSS * c))]; force > 0 && block != AIR && seen == 0) {
                    seen = 1;
                    found.push_back({ cell[0], cell[1], cell[2], block });
                }
                x += way[0];
                y += way[1];
                z += way[2];
            }
        }
        return found;
    }
    // The share of a body that can be seen from there.
    static double exposed(Physics::Ground &ground, const Burst &at, const Box &body) {
        const auto get = [&ground](int i, int j, int k) { return ground.get(i, j, k); };
        double step[3], shift[3];
        for (int a = 0; a < 3; ++a) {
            step[a] = 1 / ((body.to[a] - body.from[a]) * 2 + 1);
            shift[a] = a == 1 ? 0 : (1 - std::floor(1 / step[a]) * step[a]) / 2;
        }
        int seen = 0, all = 0;
        for (double i = 0; i <= 1; i += step[0]) for (double j = 0; j <= 1; j += step[1]) for (double k = 0; k <= 1; k += step[2]) {
            const double share[3] = { i, j, k };
            double from[3], way[3];
            for (int a = 0; a < 3; ++a) from[a] = body.from[a] + (body.to[a] - body.from[a]) * share[a] + shift[a];
            way[0] = at.x - from[0];
            way[1] = at.y + 0.05 - from[1]; // Not along the ground itself.
            way[2] = at.z - from[2];
            seen += first_solid(get, from, way).happens() ? 0 : 1;
            ++all;
        }
        return double(seen) / all;
    }
    // What it costs somebody whose feet and eyes are there, and how it throws them.
    struct Effect { float points; double push[3]; };
    static Effect on(Physics::Ground &ground, const Burst &at, double x, double y, double z, double eyes, const Box &body) {
        const double reach = 2 * at.power, a = x - at.x, b = y - at.y, c = z - at.z, away = std::sqrt(a * a + b * b + c * c) / reach;
        if (away > 1) return { 0, {} };
        const double up = b + eyes, length = std::sqrt(a * a + up * up + c * c);
        if (length == 0) return { 0, {} };
        const double impact = (1 - away) * exposed(ground, at, body);
        return { float(int((impact * impact + impact) / 2 * 7 * reach + 1)), { a / length * impact, up / length * impact, c / length * impact } };
    }
    // Hurts and throws everybody around. The blocks are still there meanwhile.
    static void strike(Creatures::Stage &s, Creatures &creatures, const Burst &at) {
        for (Creature &c : creatures.all) {
            const Effect e = on(s.ground, at, c.x, c.y, c.z, c.eyes(), c.box());
            if (e.points <= 0) continue;
            creatures.hurt(s, c, at.by, e.points);
            for (int a = 0; a < 3; ++a) c.speed[a] += e.push[a];
        }
        if (!s.player.is_there || !s.player.is_prey) return;
        const Player &p = s.player;
        const Effect e = on(s.ground, at, p.x, p.y, p.z, p.eyes, p.box());
        const double from[3] = { at.x, at.y, at.z };
        if (e.points > 0) s.attacks.push_back({ at.by, e.points, { at.x, at.y, at.z }, { e.push[0], e.push[1], e.push[2] }, p.shields(from) });
    }
};
} // namespace cairn
