#pragma once
#include "mineshafts.h"
#include "pieces.h"
#include "ruins.h"
#include "strongholds.h"
#include "villages.h"
#include <unordered_map>

namespace cairn {
// Where structures are, by the numbers of Java Edition 1.19: the land is divided into fields of so
// many squares of 16 x 16 blocks, with one place in each where a structure may begin, never in the
// last squares of its field. Then it depends on the biome and the land there.
struct Spread {
    int spacing, gap;
    uint32_t salt;
    int reach; // How many blocks beyond its first square it can go on.
};
inline constexpr Spread SPREADS[OVERWORLD_KINDS] = {
    { 34, 8, 0x601u, 112 }, { 32, 8, 0x602u, 32 }, { 32, 8, 0x603u, 32 }, { 32, 8, 0x604u, 32 }, { 32, 8, 0x605u, 32 }, { 24, 4, 0x606u, 48 },
    { 40, 15, 0x607u, 32 }, { 1, 0, 0x608u, 112 }, { 1, 0, 0x609u, 16 }, { 1, 0, 0x60au, 16 }, { 1, 0, 0x60bu, 144 },
};
inline constexpr const char *STRUCTURE_NAMES[STRUCTURE_KINDS] = { "Village", "Desert temple", "Jungle temple", "Igloo", "Swamp hut", "Shipwreck", "Ruined portal", "Mineshaft", "Desert well", "Monster room", "Stronghold", "Nether fortress", "End city" };

// The square of a field in which one may begin.
inline void start_of(StructureKind kind, uint32_t seed, int field_x, int field_z, int &square_x, int &square_z) {
    const Spread &spread = SPREADS[kind];
    const uint32_t roll = hash_cell(seed ^ spread.salt, field_x, field_z);
    square_x = field_x * spread.spacing + int(roll & 0xFFFF) % (spread.spacing - spread.gap);
    square_z = field_z * spread.spacing + int(roll >> 16) % (spread.spacing - spread.gap);
}
// Mines and wells may begin in any square, but few do.
inline bool is_lucky(StructureKind kind, uint32_t seed, int square_x, int square_z) {
    if (kind != MINESHAFT && kind != DESERT_WELL) return true;
    return int(hash_cell(seed ^ SPREADS[kind].salt ^ 0x5000u, square_x, square_z) % 1000) < (kind == MINESHAFT ? 4 : 1); // One of 250 squares, or of 1,000.
}
// Whether luck and the biome allow one there. Looks at nothing that takes long to work out.
inline bool may_begin(StructureKind kind, SquareCache &squares, int square_x, int square_z) {
    constexpr int FARTHEST = (WORLD_RADIUS - 160) / Square::SIZE;
    if (std::abs(square_x) > FARTHEST || std::abs(square_z) > FARTHEST) return false;
    if (!is_lucky(kind, squares.seed, square_x, square_z)) return false;
    if (kind == MONSTER_ROOM || kind == STRONGHOLD) return true;
    const Biome b = biome_of(climate_at(squares.seed, square_x * Square::SIZE + 8, square_z * Square::SIZE + 8));
    switch (kind) {
        case VILLAGE: return b == PLAINS || b == MEADOW || b == DESERT || b == SAVANNA || b == SNOWY_PLAINS || b == TAIGA;
        case DESERT_TEMPLE: case DESERT_WELL: return b == DESERT;
        case JUNGLE_TEMPLE: return b == JUNGLE || b == BAMBOO_JUNGLE;
        case IGLOO_HOUSE: return b == SNOWY_TAIGA || b == SNOWY_PLAINS || b == SNOWY_SLOPES;
        case SWAMP_HUT: return b == SWAMP;
        case SHIPWRECK: return is_ocean(b) || b == BEACH || b == SNOWY_BEACH;
        default: return true;
    }
}
inline bool plan_structure(StructureKind kind, SquareCache &squares, int square_x, int square_z, Structure &out) {
    const int x = square_x * Square::SIZE, z = square_z * Square::SIZE;
    Chance chance{ hash_cell(squares.seed ^ SPREADS[kind].salt ^ 0x9000u, square_x, square_z) };
    out.kind = kind;
    switch (kind) {
        case VILLAGE: return plan_village(squares, x, z, chance, out);
        case DESERT_TEMPLE: return plan_desert_temple(squares, x, z, chance, out);
        case JUNGLE_TEMPLE: return plan_jungle_temple(squares, x, z, chance, out);
        case IGLOO_HOUSE: return plan_igloo(squares, x, z, chance, out);
        case SWAMP_HUT: return plan_swamp_hut(squares, x, z, chance, out);
        case SHIPWRECK: return plan_shipwreck(squares, x, z, chance, out);
        case RUINED_PORTAL: return plan_ruined_portal(squares, x, z, chance, out);
        case MINESHAFT: return plan_mineshaft(squares, x, z, chance, out);
        case DESERT_WELL: return plan_well(squares, x, z, chance, out);
        case MONSTER_ROOM: return plan_monster_rooms(squares, x, z, chance, out);
        case STRONGHOLD: return plan_stronghold(squares.seed, x, z, chance, out) && is_fresh(squares, { out.place.x - 8, out.place.z - 8, 16, 16 }, SINCE_MAZES); // A portal that nobody can get to is of no use.
        default: return false;
    }
}

// Remembers what has been planned lately, and also where nothing is.
class Structures {
public:
    using Found = std::vector<std::shared_ptr<const Structure>>;
    static constexpr size_t MOST = 6000;

    // Null if there is none.
    std::shared_ptr<const Structure> begin_in(StructureKind kind, SquareCache &squares, int square_x, int square_z) {
        if (!is_lucky(kind, squares.seed, square_x, square_z)) return nullptr;
        const uint64_t key = uint64_t(kind) << 56 | uint64_t(uint32_t(square_x) & 0xFFFFFFu) << 24 | uint64_t(uint32_t(square_z) & 0xFFFFFFu);
        if (const auto known = plans.find(key); known != plans.end()) return known->second;
        std::shared_ptr<Structure> plan;
        if (may_begin(kind, squares, square_x, square_z)) {
            plan = std::make_shared<Structure>();
            if (!plan_structure(kind, squares, square_x, square_z, *plan)) plan = nullptr;
        }
        // Where two would stand in each other's way, only the one that comes first in the list is built.
        if (plan && plan->on_surface) for (int k = 0; k < kind && plan; ++k) if (is_on_surface(StructureKind(k))) {
            const Rect here{ plan->from[0] - 2, plan->from[2] - 2, plan->to[0] - plan->from[0] + 4, plan->to[2] - plan->from[2] + 4 };
            each_start(StructureKind(k), squares.seed, here, [&](int sx, int sz) {
                if (!plan) return;
                if (const auto first = begin_in(StructureKind(k), squares, sx, sz); first && first->touches(here.x, here.z, here.wide, here.deep)) plan = nullptr;
            });
        }
        plans.emplace(key, plan);
        return plan;
    }
    // All that reach into a rectangle, always in the same order.
    Found around(SquareCache &squares, int x, int z, int wide, int deep, bool only_on_surface = false) {
        if (plans.size() > MOST) plans.clear();
        Found found;
        const auto look = [&](StructureKind kind, int sx, int sz) { if (auto plan = begin_in(kind, squares, sx, sz); plan && plan->touches(x, z, wide, deep)) found.push_back(std::move(plan)); };
        for (int k = 0; k < STRONGHOLD; ++k) {
            const StructureKind kind = StructureKind(k);
            if (only_on_surface && !is_on_surface(kind)) continue;
            each_start(kind, squares.seed, { x, z, wide, deep }, [&](int sx, int sz) { look(kind, sx, sz); });
        }
        if (only_on_surface) return found;
        // There are so few of these that all of them are known.
        constexpr int REACH = SPREADS[STRONGHOLD].reach;
        for (const SquarePlace &at : strongholds(squares.seed)) if (Rect{ at.x * Square::SIZE - REACH, at.z * Square::SIZE - REACH, 2 * REACH, 2 * REACH }.touches({ x, z, wide, deep })) look(STRONGHOLD, at.x, at.z);
        return found;
    }
    const std::vector<SquarePlace> &strongholds(uint32_t seed) {
        if (mazes.empty()) mazes = stronghold_squares(seed);
        return mazes;
    }

private:
    static bool is_on_surface(StructureKind kind) { return kind < MINESHAFT || kind == DESERT_WELL; }
    // The squares in which one of a kind may begin that would reach into a rectangle.
    template <class Use>
    static void each_start(StructureKind kind, uint32_t seed, const Rect &r, Use &&use) {
        const Spread &spread = SPREADS[kind];
        const int field = spread.spacing * Square::SIZE;
        for (int fz = floor_div(r.z - spread.reach - Square::SIZE, field); fz * field < r.z + r.deep + spread.reach; ++fz) for (int fx = floor_div(r.x - spread.reach - Square::SIZE, field); fx * field < r.x + r.wide + spread.reach; ++fx) {
            int sx, sz;
            start_of(kind, seed, fx, fz, sx, sz);
            if (Rect{ sx * Square::SIZE - spread.reach, sz * Square::SIZE - spread.reach, Square::SIZE + 2 * spread.reach, Square::SIZE + 2 * spread.reach }.touches(r)) use(sx, sz);
        }
    }
    std::unordered_map<uint64_t, std::shared_ptr<const Structure>> plans;
    std::vector<SquarePlace> mazes; // Where the strongholds are.
};
inline Structures::Found structures_near(SquareCache &squares, int x, int z, int wide, int deep, bool only_on_surface = false) {
    if (!squares.structures) squares.structures = std::make_shared<Structures>();
    return squares.structures->around(squares, x, z, wide, deep, only_on_surface);
}

// ---- Into the world -------------------------------------------------------

// Nothing grows where something is built, or so near that it would reach into it.
inline void clear_for_structures(SquareCache &squares, Square &s) {
    s.is_cleared = true;
    constexpr int REACH = 3;
    const Structures::Found found = structures_near(squares, s.x - REACH, s.z - REACH, Square::SIZE + 2 * REACH, Square::SIZE + 2 * REACH, true);
    if (found.empty()) return;
    s.features.erase(std::remove_if(s.features.begin(), s.features.end(), [&](const Feature &f) {
        const int margin = f.kind == SUGAR_CANES || f.kind == CACTUS_COLUMN || f.kind == BAMBOO_POST ? 0 : 2;
        return std::any_of(found.begin(), found.end(), [&](const auto &p) { return p->is_built_on(f.x, f.z, margin); });
    }), s.features.end());
}

// The ground of a structure in one column of a box.
inline void set_ground(SquareCache &squares, const BlockBox &box, const Structure &plan, int x, int z) {
    const size_t at = plan.column(x, z);
    const int now = plan.ground[at];
    if (now == Structure::NATURAL) return;
    const Square &s = squares.around(x, z);
    const int i = x - s.x, k = z - s.z, before = s.top_at(i, k), end = box.y + box.size_y;
    const bool is_taken = plan.taken[at] != 0;
    const auto put = [&](int y, uint16_t block) { if (y >= box.y && y < end) box.at(x, y, z) = block; };
    const uint16_t cover = plan.cover[at];
    // Whoever walks there needs room above their head, and what grew on the old ground is gone, but for the trees.
    for (int y = std::max(now + 1, box.y); y <= std::min(std::max(now + (is_taken ? 4 : 2), before + 2), end - 1); ++y)
        if (uint16_t &cell = box.at(x, y, z); y <= before || !(is_leaves(cell) || is_log(cell))) cell = AIR;
    if (cover != KEEP && is_planks(cover)) return put(now, cover); // A bridge.
    const Block usual = ground_block(s, squares.seed, i, k), below = usual == SAND || usual == RED_SAND || usual == SNOW || usual == MUD ? usual : SOIL;
    for (int y = std::max({ before, now - 24, box.y }); y < std::min(now, end); ++y) box.at(x, y, z) = below;
    put(now, cover == KEEP ? uint16_t(usual) : cover);
    if (now < before && cover == KEEP && below == SOIL) put(now - 1, SOIL);
    if (is_taken || cover != KEEP) return;
    const Biome b = s.biome_at(i, k);
    if (const Block plant = small_plant(squares.seed, b, usual, x, z); plant != AIR && shape_of(plant) == Shape::PLANT) put(now + 1, plant);
    else if (is_snowy(b) && usual != SNOWY_TURF && usual != SNOW && usual != POWDER_SNOW && usual != ICE && usual != PACKED_ICE) put(now + 1, SNOW_COVER);
}
constexpr int FOUNDATIONS = 32; // How deep they go at most.

// One piece in a box. What comes out must not depend on the box: every cell is worked out from the plan
// and the natural land alone, also what lies next to a cell that belongs to another box.
class Setter {
public:
    Setter(SquareCache &squares_, const BlockBox &box_, const Piece &p_) : squares(squares_), box(box_), p(p_) {}

    void set(bool is_deep) {
        if (is_deep) { let_go(); let_fall(); }
        const int x0 = std::max(box.x, p.x), x1 = std::min(box.x + box.size_x, p.x + p.wide()), z0 = std::max(box.z, p.z), z1 = std::min(box.z + box.size_z, p.z + p.deep());
        const int y1 = std::min(box.y + box.size_y, p.y + p.plan->high);
        for (int z = z0; z < z1; ++z) for (int x = x0; x < x1; ++x) {
            if (p.foundation != AIR && box.y < p.y) {
                const uint16_t lowest = p.block(x, p.y, z);
                if (lowest != KEEP && is_solid(lowest) && shape_of(lowest) != Shape::FENCE)
                    for (int y = std::min(p.y, box.y + box.size_y) - 1, ground = std::max({ top_of(squares, x, z) + 1, box.y, p.y - FOUNDATIONS }); y >= ground; --y) box.at(x, y, z) = p.foundation;
            }
            for (int y = std::max(box.y - 1, p.y); y < y1; ++y) {
                const uint16_t block = block_at(x, y, z);
                if (block == KEEP) continue;
                // What stood on ground that is gone now goes with it.
                if (!bears(block, 0) && y + 1 < box.y + box.size_y && p.block(x, y + 1, z) == KEEP) if (uint16_t &above = box.at(x, y + 1, z); needs_ground(above) && !is_water(above)) above = AIR;
                if (y < box.y) continue;
                uint16_t &cell = box.at(x, y, z);
                if (block == AIR && is_water(cell) && p.wear != Wear::OLD) continue;
                if (trails(block) && cell != AIR && !is_loose(cell)) continue; // Vines do not grow in the ground.
                cell = block;
            }
        }
    }

private:
    // Whether the sea, a lake or a river is there in natural land.
    bool is_wet(int x, int y, int z) const {
        if (y >= SEA) return false;
        const Square &s = squares.around(x, z);
        const int i = x - s.x, k = z - s.z;
        return y > s.top_at(i, k) && !s.mouth[size_t(k * Square::SIZE + i)];
    }
    // No room is cut into the water, or so near to it that it would run in.
    bool is_at_water(int x, int y, int z) const {
        if (y >= SEA) return false;
        const auto runs = [&](int i, int j, int k) { const uint16_t b = p.block(i, j, k); return (b == KEEP || b == AIR) && is_wet(i, j, k); };
        return is_wet(x, y, z) || runs(x, y + 1, z) || runs(x - 1, y, z) || runs(x + 1, y, z) || runs(x, y, z - 1) || runs(x, y, z + 1);
    }
    bool holds_lava(int x, int y, int z) const {
        const auto holds = [&](int i, int j, int k) { const uint16_t b = p.block(i, j, k); return b == KEEP ? j <= top_of(squares, i, k) && !is_open(squares, i, j, k) : is_cube(b) || is_lava(b); };
        return holds(x, y - 1, z) && holds(x - 1, y, z) && holds(x + 1, y, z) && holds(x, y, z - 1) && holds(x, y, z + 1) && !is_at_water(x, y, z);
    }
    // What the piece really puts there, or KEEP.
    uint16_t block_at(int x, int y, int z) const {
        const uint16_t block = p.block(x, y, z);
        if (block == KEEP) return KEEP;
        if (p.wear == Wear::OLD) return worn(block, p.wear, hash_cell(squares.seed ^ 0x60fu, x, y, z)); // It has walls all around.
        if (block == AIR) return is_at_water(x, y, z) ? KEEP : block;
        if (p.wear == Wear::NONE) return block;
        if (p.wear == Wear::RUINED) {
            if (block == LAVA_TOP && !holds_lava(x, y, z)) return MAGMA;
            if (is_slab(block) && (is_wet(x, y, z) || is_wet(x, y + 1, z))) return NETHER_ROCK; // Kelp would not hold on to it.
        }
        return worn(block, p.wear, hash_cell(squares.seed ^ 0x60fu, x, y, z));
    }
    // Lichen, crystals and torches fall off a wall, a floor or a ceiling that is cut away, also just outside of the box.
    void let_go() {
        for (int z = std::max(box.z - 1, p.z); z < std::min(box.z + box.size_z + 1, p.z + p.deep()); ++z) for (int x = std::max(box.x - 1, p.x); x < std::min(box.x + box.size_x + 1, p.x + p.wide()); ++x)
            for (int y = std::max(box.y - 1, p.y); y < std::min(box.y + box.size_y + 1, p.y + p.plan->high); ++y) {
                const uint16_t block = block_at(x, y, z);
                if (block == KEEP || is_cube(block)) continue;
                const auto cell = [&](int i, int j, int k) -> uint16_t * { return box.contains(i, j, k) ? &box.at(i, j, k) : nullptr; };
                // Whoever is east of it holds on to its eastern side, and that is west of them.
                const auto beside = [&](int i, int k, int side) { if (uint16_t *one = cell(i, y, k); one != nullptr && !bears(block, 2 + (side ^ 1)) && !trails(*one) && clings_to(*one) == side) *one = AIR; };
                beside(x + 1, z, 0);
                beside(x - 1, z, 1);
                beside(x, z + 1, 2);
                beside(x, z - 1, 3);
                if (uint16_t *one = cell(x, y - 1, z); one != nullptr && !bears(block, 1) && (*one == LICHEN_ABOVE || *one == HANGING_CRYSTALS || *one == HANGING_ROOTS || *one == LANTERN_HUNG)) *one = AIR;
            }
    }
    // Stalagmites and all that grows in caves stands on their floor, and stalactites and vines hang from their ceiling, in
    // columns that a piece may cut off far away from the box.
    void let_fall() {
        for (int z = std::max(box.z, p.z); z < std::min(box.z + box.size_z, p.z + p.deep()); ++z) for (int x = std::max(box.x, p.x); x < std::min(box.x + box.size_x, p.x + p.wide()); ++x) {
            const Square &s = squares.around(x, z);
            for (int n = 0; n < HOLLOWS; ++n) {
                const Span &h = s.hollows[n][size_t((z - s.z) * Square::SIZE + x - s.x)];
                if (!h.is_open() || h.top < p.y || h.floor > p.y + p.plan->high) continue;
                const auto look = [&](int y, bool &is_loose_now, int face) {
                    if (const uint16_t block = y >= p.y && y < p.y + p.plan->high ? block_at(x, y, z) : uint16_t(KEEP); block != KEEP) is_loose_now = !bears(block, face);
                    else if (is_loose_now && box.contains(x, y, z)) if (uint16_t &one = box.at(x, y, z); (face == 0 ? needs_ground(one) : hangs(one)) && !is_water(one)) one = AIR;
                };
                bool up = false, down = false;
                for (int y = h.floor - 1; y <= std::min<int>(h.top, box.y + box.size_y - 1); ++y) look(y, up, 0);
                for (int y = h.top; y >= std::max<int>(h.floor, box.y); --y) look(y, down, 1);
            }
        }
    }

    SquareCache &squares;
    const BlockBox &box;
    const Piece &p;
};

inline void build_structures(SquareCache &squares, const BlockBox &box, const Structures::Found &found) {
    for (const auto &plan : found) {
        if (plan->to[1] < box.y || plan->from[1] - FOUNDATIONS > box.y + box.size_y) continue;
        for (int z = std::max(box.z, plan->land.z); z < std::min(box.z + box.size_z, plan->land.z + plan->land.deep); ++z)
            for (int x = std::max(box.x, plan->land.x); x < std::min(box.x + box.size_x, plan->land.x + plan->land.wide); ++x) set_ground(squares, box, *plan, x, z);
        // The pieces next to the box count too.
        for (const Piece &p : plan->pieces) if (p.rect().touches({ box.x - 1, box.z - 1, box.size_x + 2, box.size_z + 2 }) && (!plan->on_surface || (p.y - FOUNDATIONS <= box.y + box.size_y && p.y + p.plan->high >= box.y)))
            Setter(squares, box, p).set(!plan->on_surface || p.plan->cellar > 0);
    }
}
} // namespace cairn
