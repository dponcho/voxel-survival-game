#pragma once
#include "features.h"
#include "physics.h"

namespace cairn {
// Use the same crowns and trunks as the generator, but put nothing in the
// ground until the entire footprint is known to fit. Never grow through
// buildings, other planted saplings or a hedge.
struct Tree {
    struct Part { int x, y, z; uint16_t block; };
    std::vector<Part> parts;

    bool plan(Physics::Ground &ground, int x, int y, int z, uint32_t roll) {
        parts.clear();
        const uint16_t plant = ground.get(x, y, z);
        const bool azalea = plant == AZALEA || plant == FLOWERING_AZALEA;
        if (!azalea && !is_sapling(plant)) return false;
        const uint16_t seed = azalea ? plant : seedling(plant);
        const auto fits = [&](int i, int k) {
            const uint16_t b = ground.get(i, y, k), soil = ground.get(i, y - 1, k);
            return (azalea ? b == plant : is_sapling(b) && seedling(b) == seed) &&
                    (takes_root(soil) || ((seed == MANGROVE_SAPLING || azalea) && soil == CLAY));
        };
        if (!fits(x, z)) return false;
        bool wide = false;
        if (seed == DARK_OAK_SAPLING || seed == SPRUCE_SAPLING || seed == JUNGLE_SAPLING) {
            for (int i = x - 1; i <= x && !wide; ++i) for (int k = z - 1; k <= z; ++k) {
                if (!fits(i, k) || !fits(i + 1, k) || !fits(i, k + 1) || !fits(i + 1, k + 1)) continue;
                x = i; z = k; wide = true;
                break;
            }
            if (!wide && seed == DARK_OAK_SAPLING) return false;
        }
        FeatureKind kind;
        switch (seed) {
            case OAK_SAPLING: kind = roll % 10 == 0 ? BIG_OAK : OAK; break;
            case BIRCH_SAPLING: kind = BIRCH; break;
            case SPRUCE_SAPLING: kind = wide ? (roll & 1 ? MEGA_SPRUCE : MEGA_PINE) : (roll & 1 ? SPRUCE : PINE); break;
            case JUNGLE_SAPLING: kind = wide ? MEGA_JUNGLE : JUNGLE_TREE; break;
            case DARK_OAK_SAPLING: kind = DARK_OAK_TREE; break;
            case ACACIA_SAPLING: kind = ACACIA_TREE; break;
            case MANGROVE_SAPLING: kind = MANGROVE; break;
            default: kind = AZALEA_TREE; break;
        }
        bool clear = true, took_seed = false;
        build_feature({ kind, x, y, z, roll }, [&](int dx, int dy, int dz, uint16_t b) {
            if (!clear || dy < 0) return;
            const int i = x + dx, j = y + dy, k = z + dz;
            const bool base = dy == 0 && dx >= 0 && dx <= int(wide) && dz >= 0 && dz <= int(wide);
            const uint16_t old = ground.get(i, j, k);
            if (!base && old != AIR && old != GRASS && old != TALL_GRASS && old != FERN && old != SNOW_COVER && !trails(old) &&
                    !(is_leaves(old) && !is_kept(old))) {
                clear = false;
                return;
            }
            if (dx == 0 && dy == 0 && dz == 0) took_seed = true;
            if (old != b) parts.push_back({ i, j, k, b });
        });
        if (!clear) { parts.clear(); return false; }
        // A mangrove stands on arched roots, with air where the shoot stood.
        if (!took_seed) parts.push_back({ x, y, z, AIR });
        return true;
    }
};
} // namespace cairn
