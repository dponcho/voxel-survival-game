#pragma once
#include "houses.h"

namespace cairn {
// Villages, about as many and as large as in Java Edition 1.19, but laid out in Cairn's own way: a round
// place in the middle, streets that follow the land from there, and houses along both sides, each with
// its door to the street. The ground is levelled where they stand, and slopes from there to the land around.
class Village {
public:
    static constexpr int REACH = 68, RIM = 8, WIDE = 2 * (REACH + RIM) + 1; // How far streets lead from the middle, and how far beyond that the ground may change.

    Village(SquareCache &land, Chance &luck, Structure &plan) : squares(land), chance(luck), out(plan) {}

    bool build(int x, int z) {
        const Biome b = biome_of_land(squares, x + 8, z + 8);
        kind = b == DESERT ? DESERT_VILLAGE : b == SAVANNA ? SAVANNA_VILLAGE : b == TAIGA ? TAIGA_VILLAGE : b == SNOWY_PLAINS ? SNOWY_VILLAGE : PLAINS_VILLAGE;
        // The place in the middle wants level ground.
        Rect middle;
        Lie lie;
        bool found = false;
        for (int n = 0; n < 16 && !found; ++n) {
            middle = { x + 8 - MIDDLE_SIZE / 2 + (n == 0 ? 0 : chance.from(-20, 20)), z + 8 - MIDDLE_SIZE / 2 + (n == 0 ? 0 : chance.from(-20, 20)), MIDDLE_SIZE, MIDDLE_SIZE };
            lie = lie_of(squares, middle);
            found = lie.wet == 0 && lie.open == 0 && lie.high - lie.low <= 3 && is_fresh(squares, middle);
        }
        if (!found) return false;
        const int cx = middle.x + MIDDLE_SIZE / 2, cz = middle.z + MIDDLE_SIZE / 2;
        out.land = { cx - REACH - RIM, cz - REACH - RIM, WIDE, WIDE };
        const size_t columns = size_t(WIDE) * WIDE;
        out.ground.assign(columns, Structure::NATURAL);
        out.cover.assign(columns, KEEP);
        out.taken.assign(columns, 0);
        natural.resize(columns);
        blocked.assign(columns, 0);
        for (int k = 0; k < WIDE; ++k) for (int i = 0; i < WIDE; ++i) {
            const Square &s = squares.around(out.land.x + i, out.land.z + k);
            const int a = out.land.x + i - s.x, c = out.land.z + k - s.z;
            natural[size_t(k) * WIDE + size_t(i)] = int16_t(s.top_at(a, c));
            blocked[size_t(k) * WIDE + size_t(i)] = s.version < SINCE_RUINS || s.mouth[c * Square::SIZE + a];
        }
        level(middle, lie.middle);
        out.add({ middle_drawing(kind, uint32_t(chance.roll(1 << 20))), middle.x, lie.middle, middle.z, 0, Wear::NONE, foundation() });

        // Streets, the main ones first.
        const int skipped = chance.roll(7); // Sometimes one side has none.
        for (int side = 0; side < 4; ++side) if (side != skipped)
            pave({ cx + (MIDDLE_SIZE / 2 + 1) * DX[side], cz + (MIDDLE_SIZE / 2 + 1) * DZ[side], side, chance.from(28, 58), lie.middle, 0, -1, 0 });
        for (size_t n = 0; n < branches.size(); ++n) pave(branches[n]);
        wish();
        for (Street &street : streets) for (const int hand : { 0, 1 }) settle(street, hand);
        if (homes < 4) return false;
        cut_back();
        for (const Street &street : streets) light_up(street);
        slope();
        for (size_t at = 0; at < columns; ++at) if (out.ground[at] != Structure::NATURAL) {
            const int px = out.land.x + int(at % WIDE), pz = out.land.z + int(at / WIDE);
            out.reach(px, std::min<int>(out.ground[at], natural[at]), pz);
            out.reach(px, std::max<int>(out.ground[at], natural[at]) + 2, pz);
        }
        for (const Piece &p : out.pieces) {
            bool is_taken = false;
            for (const Spot &spot : p.plan->spots) {
                // Somebody lives in every house, but not in every bed.
                if (Dweller(spot.who) == Dweller::VILLAGER) {
                    if (is_taken && chance.roll(3) != 0) continue;
                    is_taken = true;
                }
                int i = spot.x, k = spot.z;
                p.plan->turn(i, k, p.turns);
                out.residents.push_back({ Dweller(spot.who), spot.look, p.x + i, p.y + spot.y, p.z + k });
            }
        }
        // Whoever comes to see it arrives in a street.
        const Street &first = streets.front();
        const int along = std::min<int>(2, int(first.height.size()) - 1);
        out.place = { first.x + DX[first.side] * along, 0, first.z + DZ[first.side] * along, true };
        return true;
    }

private:
    static constexpr int DX[4] = { -1, 1, 0, 0 }, DZ[4] = { 0, 0, -1, 1 };
    struct Way { int x, z, side, length, level, depth, parent, at; }; // It leaves another street so many blocks from its beginning.
    struct Street { int x, z, side; std::vector<int16_t> height; int parent, at, last; }; // "last" is how far somebody needs it.

    SquareCache &squares;
    Chance &chance;
    Structure &out;
    VillageKind kind = PLAINS_VILLAGE;
    std::vector<int16_t> natural;
    std::vector<uint8_t> blocked;
    std::vector<Way> branches;
    std::vector<Street> streets;
    std::vector<std::pair<HouseKind, uint32_t>> wishes;
    int homes = 0;

    uint16_t foundation() const { return kind == DESERT_VILLAGE ? uint16_t(SANDSTONE) : uint16_t(STYLES[kind].base); }
    bool is_inside(int x, int z) const { return out.land.contains(x, z, -RIM); }
    bool is_free(int x, int z) const { return is_inside(x, z) && out.taken[out.column(x, z)] == 0 && blocked[out.column(x, z)] == 0; }
    int top(int x, int z) const { return natural[out.column(x, z)]; }
    void set(int x, int z, int height, uint16_t cover) {
        const size_t at = out.column(x, z);
        out.taken[at] = 1;
        out.ground[at] = int16_t(height);
        out.cover[at] = cover;
    }
    void level(const Rect &r, int height) { for (int z = r.z; z < r.z + r.deep; ++z) for (int x = r.x; x < r.x + r.wide; ++x) set(x, z, height, KEEP); }

    // A street three blocks wide. It rises and falls by one block at a time, crosses narrow water on planks,
    // and ends where the land gets too steep or something is in the way.
    void pave(const Way w) { // A copy, because it adds to the list that it comes from.
        const int dx = DX[w.side], dz = DZ[w.side], ax = dz != 0, az = dx != 0;
        std::vector<int16_t> height;
        std::vector<uint8_t> wet;
        int before = w.level, last_dry = -1;
        for (int n = 0; n < w.length; ++n) {
            const int x = w.x + dx * n, z = w.z + dz * n;
            bool free = true;
            for (int side = -2; side <= 2 && free; ++side) free = is_inside(x + ax * side, z + az * side) && (is_free(x + ax * side, z + az * side) || (w.depth > 0 && n < 2 && blocked[out.column(x + ax * side, z + az * side)] == 0));
            if (!free) break;
            // The land here and a little farther on.
            int sum = 0, count = 0, water = 0;
            for (int ahead = 0; ahead < 3; ++ahead) for (int side = -1; side <= 1; ++side) {
                const int px = x + dx * ahead + ax * side, pz = z + dz * ahead + az * side;
                if (!is_inside(px, pz)) continue;
                sum += std::max(top(px, pz), SEA - 1);
                water += ahead == 0 && top(px, pz) < SEA - 1;
                ++count;
            }
            const int wanted = floor_div(2 * sum + count, 2 * count), now = std::clamp(wanted, before - 1, before + 1);
            if (std::abs(now - wanted) > 3) break;
            height.push_back(int16_t(now));
            wet.push_back(water > 0);
            if (water == 0) last_dry = n;
            else if (n - last_dry > 14) break;
            before = now;
        }
        height.resize(size_t(last_dry + 1));
        if (int(height.size()) < (w.depth == 0 ? 10 : 9)) return;
        const Style &s = STYLES[kind];
        const uint16_t planks = kind == SAVANNA_VILLAGE ? uint16_t(ACACIA_PLANKS) : kind == PLAINS_VILLAGE || kind == DESERT_VILLAGE ? uint16_t(OAK_PLANKS) : uint16_t(SPRUCE_PLANKS);
        for (int n = 0; n < int(height.size()); ++n) for (int side = -1; side <= 1; ++side) {
            const int x = w.x + dx * n + ax * side, z = w.z + dz * n + az * side;
            // Trodden paths are a little ragged.
            const bool is_bare = s.path == TRODDEN_PATH && side != 0 && hash_cell(squares.seed ^ 0x611u, x, z) % 100 < 12;
            set(x, z, height[size_t(n)], wet[size_t(n)] ? planks : is_bare ? KEEP : s.path);
        }
        if (w.depth < 2) for (int n = chance.from(10, 16); n + 6 < int(height.size()); n += chance.from(15, 24)) {
            const int first = w.side < 2 ? 2 : 0;
            for (const int turn : { 0, 1 }) if (chance.roll(100) < (w.depth == 0 ? 55 : 35)) {
                const int side = first + turn;
                branches.push_back({ w.x + dx * n + 2 * DX[side], w.z + dz * n + 2 * DZ[side], side, chance.from(16, 38), height[size_t(n)], w.depth + 1, int(streets.size()), n });
            }
        }
        streets.push_back({ w.x, w.z, w.side, std::move(height), w.parent, w.at, -1 });
    }

    // What the village would like to have, in the order in which it gets built.
    void wish() {
        const auto add = [&](HouseKind what, int count) { for (; count > 0; --count) wishes.push_back({ what, uint32_t(chance.roll(1 << 20)) }); };
        add(COTTAGE, chance.from(3, 6));
        add(HOUSE, chance.from(2, 5));
        add(LONG_HOUSE, chance.from(1, 3));
        add(TOWER_HOUSE, chance.from(1, 3));
        add(FARM, chance.from(2, 5));
        add(PEN, chance.from(1, 3));
        if (chance.roll(100) < 60) add(SMITHY, 1);
        if (chance.roll(100) < 60) add(CHAPEL, 1);
        if (chance.roll(100) < 50) add(LIBRARY, 1);
        int trades[TRADES];
        for (int n = 0; n < TRADES; ++n) trades[n] = n;
        for (int n = 0, count = chance.from(2, 5); n < count; ++n) {
            std::swap(trades[n], trades[n + chance.roll(TRADES - n)]);
            wishes.push_back({ SHOP, uint32_t(chance.roll(1 << 16) * TRADES + trades[n]) });
        }
        for (size_t n = wishes.size(); n > 1; --n) std::swap(wishes[n - 1], wishes[size_t(chance.roll(int(n)))]);
    }
    // Houses along one side of a street.
    void settle(Street &street, int hand) {
        const int dx = DX[street.side], dz = DZ[street.side], away = (street.side < 2 ? 2 : 0) + hand; // The side of the street on which they stand.
        for (int n = 1; n + 5 < int(street.height.size()) && !wishes.empty();) {
            bool built = false;
            for (size_t w = 0; w < std::min<size_t>(wishes.size(), 5) && !built; ++w) {
                const HouseKind what = wishes[w].first;
                const HouseSize &size = HOUSE_SIZES[what];
                if (n + size.wide > int(street.height.size()) + 3) continue;
                const Drawing plan = house_drawing(kind, what, wishes[w].second);
                const int turns = turns_to(away ^ 1);
                // Its first corner in the direction of the street, and the one on the far side.
                const int a0x = street.x + dx * n + 2 * DX[away], a0z = street.z + dz * n + 2 * DZ[away];
                const int a1x = a0x + dx * (size.wide - 1) + DX[away] * (size.deep - 1), a1z = a0z + dz * (size.wide - 1) + DZ[away] * (size.deep - 1);
                const Rect r{ std::min(a0x, a1x), std::min(a0z, a1z), std::abs(a1x - a0x) + 1, std::abs(a1z - a0z) + 1 };
                int door_x = plan->door, door_z = plan->deep - 1;
                plan->turn(door_x, door_z, turns);
                door_x += r.x;
                door_z += r.z;
                const int at = std::clamp((door_x - street.x) * dx + (door_z - street.z) * dz, 0, int(street.height.size()) - 1), height = street.height[size_t(at)];
                if (!fits(r, height)) continue;
                level(r, height);
                set(door_x, door_z, height, STYLES[kind].path);
                out.add({ plan, r.x, height, r.z, turns, Wear::NONE, foundation() });
                street.last = std::max(street.last, at + 1);
                homes += what != FARM && what != PEN;
                wishes.erase(wishes.begin() + long(w));
                n += size.wide + chance.roll(3);
                built = true;
            }
            if (!built) n += 2;
        }
    }
    // Streets end soon after their last house. Those that lead nowhere do not get built.
    void cut_back() {
        for (size_t n = streets.size(); n-- > 0;) {
            Street &street = streets[n];
            const int length = int(street.height.size()), keep = street.last < 0 ? 0 : std::min(length, street.last + 3);
            if (keep > 0 && street.parent >= 0) streets[size_t(street.parent)].last = std::max(streets[size_t(street.parent)].last, street.at + 1);
            for (int i = keep; i < length; ++i) for (int side = -1; side <= 1; ++side) {
                const size_t at = out.column(street.x + DX[street.side] * i + (street.side > 1) * side, street.z + DZ[street.side] * i + (street.side < 2) * side);
                out.taken[at] = 0;
                out.ground[at] = Structure::NATURAL;
                out.cover[at] = KEEP;
            }
            street.height.resize(size_t(keep));
        }
        streets.erase(std::remove_if(streets.begin(), streets.end(), [](const Street &street) { return street.height.empty(); }), streets.end());
    }
    // Whether the ground there can be levelled to this height without tearing up the land.
    bool fits(const Rect &r, int height) const {
        int wet = 0;
        for (int z = r.z; z < r.z + r.deep; ++z) for (int x = r.x; x < r.x + r.wide; ++x) {
            if (!is_free(x, z) || std::abs(top(x, z) - height) > 5) return false;
            wet += top(x, z) < SEA - 1;
        }
        return wet * 8 < r.wide * r.deep;
    }
    void light_up(const Street &street) {
        const int dx = DX[street.side], dz = DZ[street.side], first = street.side < 2 ? 2 : 0;
        static const Drawing lamps[VILLAGE_KINDS] = { lamp_drawing(PLAINS_VILLAGE), lamp_drawing(DESERT_VILLAGE), lamp_drawing(SAVANNA_VILLAGE), lamp_drawing(TAIGA_VILLAGE), lamp_drawing(SNOWY_VILLAGE) };
        int hand = chance.roll(2);
        for (int n = 4; n < int(street.height.size()); ++n) for (int attempt = 0; attempt < 2; ++attempt, hand ^= 1) {
            const int x = street.x + dx * n + 2 * DX[first + hand], z = street.z + dz * n + 2 * DZ[first + hand], height = street.height[size_t(n)];
            if (!is_free(x, z) || std::abs(top(x, z) - height) > 3 || top(x, z) < SEA - 1) continue;
            level({ x, z, 1, 1 }, height);
            out.add({ lamps[kind], x, height, z, 0, Wear::NONE, AIR });
            hand ^= 1;
            n += 8;
            break;
        }
    }
    // Around what has been levelled the ground rises or falls by one block at a time until it meets the land.
    void slope() {
        std::vector<int> edge, next;
        for (int at = 0; at < WIDE * WIDE; ++at) if (out.taken[size_t(at)] != 0) edge.push_back(at);
        for (int ring = 1; ring < RIM && !edge.empty(); ++ring) {
            next.clear();
            for (const int from : edge) for (int side = 0; side < 4; ++side) {
                const int i = from % WIDE + DX[side], k = from / WIDE + DZ[side], at = k * WIDE + i;
                if (i < 0 || k < 0 || i >= WIDE || k >= WIDE || out.ground[size_t(at)] != Structure::NATURAL || blocked[size_t(at)] != 0) continue;
                next.push_back(at);
            }
            std::sort(next.begin(), next.end());
            next.erase(std::unique(next.begin(), next.end()), next.end());
            std::vector<std::pair<int, int16_t>> changes;
            for (const int at : next) {
                int low = 1 << 20, high = -(1 << 20);
                for (int side = 0; side < 4; ++side) {
                    const int i = at % WIDE + DX[side], k = at / WIDE + DZ[side];
                    if (i < 0 || k < 0 || i >= WIDE || k >= WIDE) continue;
                    const int height = out.ground[size_t(k * WIDE + i)];
                    if (height == Structure::NATURAL) continue;
                    low = std::min(low, height);
                    high = std::max(high, height);
                }
                const int was = natural[size_t(at)];
                if (was < SEA - 1 && low <= SEA) continue; // Shores stay as they are.
                const int now = high - 1 > low + 1 ? (high + low) / 2 : std::clamp(was, high - 1, low + 1);
                if (now != was) changes.push_back({ at, int16_t(now) });
            }
            edge.clear();
            for (const auto &change : changes) { out.ground[size_t(change.first)] = change.second; edge.push_back(change.first); }
        }
    }
};
inline bool plan_village(SquareCache &squares, int x, int z, Chance &chance, Structure &out) { return Village(squares, chance, out).build(x, z); }
} // namespace cairn
