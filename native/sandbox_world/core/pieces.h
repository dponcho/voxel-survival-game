#pragma once
#include "canvas.h"
#include "squares.h"
#include <memory>
#include <vector>

namespace cairn {
// What people have built, or left behind, in the world. Where such a place is and what it looks
// like follows from the seed alone, and any box of the world can be filled in by itself.
enum StructureKind : uint8_t { VILLAGE, DESERT_TEMPLE, JUNGLE_TEMPLE, IGLOO_HOUSE, SWAMP_HUT, SHIPWRECK, RUINED_PORTAL, MINESHAFT, DESERT_WELL, MONSTER_ROOM, STRONGHOLD, OVERWORLD_KINDS,
    FORTRESS = OVERWORLD_KINDS, END_CITY, STRUCTURE_KINDS };

struct Rect {
    int x = 0, z = 0, wide = 0, deep = 0;
    bool contains(int px, int pz, int margin = 0) const { return px >= x - margin && pz >= z - margin && px < x + wide + margin && pz < z + deep + margin; }
    bool touches(const Rect &other, int margin = 0) const {
        return x - margin < other.x + other.wide && other.x < x + wide + margin && z - margin < other.z + other.deep && other.z < z + deep + margin;
    }
};

// A drawing at a place in the world.
struct Piece {
    std::shared_ptr<const Canvas> plan;
    int x = 0, y = 0, z = 0; // Its lowest western and northern cell.
    int turns = 0;
    Wear wear = Wear::NONE;
    uint16_t foundation = AIR; // This fills the gap down to the ground below what is firm in its lowest layer.
    int wide() const { return turns & 1 ? plan->deep : plan->wide; }
    int deep() const { return turns & 1 ? plan->wide : plan->deep; }
    Rect rect() const { return { x, z, wide(), deep() }; }
    uint16_t block(int wx, int wy, int wz) const { return plan->seen(wx - x, wy - y, wz - z, turns); }
};

// Somebody who is there when a place is seen for the first time, and what they do or how they look.
enum class Dweller : uint8_t { VILLAGER, COW, PIG, SHEEP, CHICKEN, GUARD };
struct Resident { Dweller who; uint8_t look; int x, y, z; };

struct Structure {
    static constexpr int16_t NATURAL = -32768;
    StructureKind kind = VILLAGE;
    Place place;                    // Where to go to see it.
    int from[3] = { 1 << 30, 1 << 30, 1 << 30 }, to[3] = { -(1 << 30), -(1 << 30), -(1 << 30) }; // Everything of it lies in between. The upper ends are outside.
    bool on_surface = true;         // It stands under the open sky. Nothing grows there, and it casts shadows.
    std::vector<Piece> pieces;
    std::vector<Resident> residents;
    // Some have ground of their own: how high it is now in each column, along X first, and what lies
    // on it, or KEEP for what usually does. "taken" says where something stands or somebody walks.
    Rect land;
    std::vector<int16_t> ground;
    std::vector<uint16_t> cover;
    std::vector<uint8_t> taken;

    void reach(int x, int y, int z) {
        const int at[3] = { x, y, z };
        for (int axis = 0; axis < 3; ++axis) { from[axis] = std::min(from[axis], at[axis]); to[axis] = std::max(to[axis], at[axis] + 1); }
    }
    void add(const Piece &piece) {
        pieces.push_back(piece);
        reach(piece.x, piece.y, piece.z);
        reach(piece.x + piece.wide() - 1, piece.y + piece.plan->high - 1, piece.z + piece.deep() - 1);
    }
    size_t column(int x, int z) const { return size_t(z - land.z) * size_t(land.wide) + size_t(x - land.x); }
    bool touches(int x, int z, int wide, int deep) const { return x < to[0] && z < to[2] && x + wide > from[0] && z + deep > from[2]; }
    // Whether something of it stands within so many blocks of a column.
    bool is_built_on(int x, int z, int margin) const {
        if (!on_surface || !touches(x - margin, z - margin, 2 * margin + 1, 2 * margin + 1)) return false;
        if (land.contains(x, z) && (taken[column(x, z)] != 0 || ground[column(x, z)] != NATURAL)) return true;
        return std::any_of(pieces.begin(), pieces.end(), [&](const Piece &p) { return p.rect().contains(x, z, margin); });
    }
};

// ---- Looking at the land, for whoever plans something ----

inline int top_of(SquareCache &squares, int x, int z) {
    const Square &s = squares.around(x, z);
    return s.top_at(x - s.x, z - s.z);
}
inline Biome biome_of_land(SquareCache &squares, int x, int z) {
    const Square &s = squares.around(x, z);
    return s.biome_at(x - s.x, z - s.z);
}
// Since these versions the generator builds what people have left in the overworld, strongholds and
// fortresses, and End cities. Land that an earlier one has made stays as it is, so there is nothing of it there.
constexpr int SINCE_RUINS = 7, SINCE_MAZES = 8, SINCE_CITIES = 9;
// Whether the land in a rectangle has been made since then, or has not been seen at all yet.
inline bool is_fresh(SquareCache &squares, const Rect &r, int since = SINCE_RUINS) {
    for (int sz = floor_div(r.z, Square::SIZE); sz * Square::SIZE < r.z + r.deep; ++sz) for (int sx = floor_div(r.x, Square::SIZE); sx * Square::SIZE < r.x + r.wide; ++sx)
        if (squares.at(sx, sz).version < since) return false;
    return true;
}
struct Lie { int low = WORLD_TOP, high = WORLD_BOTTOM, middle = 0, wet = 0, open = 0; }; // Of all columns, how many lie under water and how many are cave mouths.
inline Lie lie_of(SquareCache &squares, const Rect &r) {
    Lie lie;
    std::vector<int> tops;
    for (int z = r.z; z < r.z + r.deep; ++z) for (int x = r.x; x < r.x + r.wide; ++x) {
        const Square &s = squares.around(x, z);
        const int top = s.top_at(x - s.x, z - s.z);
        lie.low = std::min(lie.low, top);
        lie.high = std::max(lie.high, top);
        lie.open += s.mouth[(z - s.z) * Square::SIZE + x - s.x];
        lie.wet += top < SEA - 1;
        tops.push_back(top);
    }
    std::nth_element(tops.begin(), tops.begin() + long(tops.size() / 2), tops.end());
    lie.middle = tops[tops.size() / 2];
    return lie;
}
// Random numbers for a plan, one after the other.
struct Chance {
    uint32_t state;
    int roll(int sides) { state = mix_bits(state + 0x9E3779B9u); return int((state >> 8) % uint32_t(sides)); }
    int from(int least, int most) { return least + roll(most - least + 1); }
    bool one_in(int count) { return roll(count) == 0; }
};
} // namespace cairn
