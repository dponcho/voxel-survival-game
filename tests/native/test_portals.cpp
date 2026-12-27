// Portals: which frames count, what becomes of their film, and where new ones come out.
#include "../../native/sandbox_world/core/physics.h"
#include "../../native/sandbox_world/core/portals.h"
#include "../../native/sandbox_world/core/survival.h"
#include "../../native/sandbox_world/core/world.h"
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>

using namespace cairn;

namespace {
// A small place that is empty except for what is put there.
class Place : public Physics::Ground {
public:
    uint16_t get(int x, int y, int z) override { const auto at = blocks.find({ x, y, z }); return at == blocks.end() ? uint16_t(y < 0 ? STONE : AIR) : at->second; }
    bool set(int x, int y, int z, uint16_t block) override { blocks[{ x, y, z }] = block; return true; }
    auto view() { return [this](int x, int y, int z) { return get(x, y, z); }; }
    void frame(int x, int y, int z, bool along_x, int wide, int high) {
        Portal{ x, y, z, along_x, wide, high }.each_cell([&](int i, int j, int k, bool is_frame) { if (is_frame) set(i, j, k, OBSIDIAN); });
    }
    int count(uint16_t block) const { int n = 0; for (const auto &[at, b] : blocks) n += b == block; return n; }
    std::map<std::tuple<int, int, int>, uint16_t> blocks;
};
bool same(const Portal &a, const Portal &b) { return a.x == b.x && a.y == b.y && a.z == b.z && a.along_x == b.along_x && a.wide == b.wide && a.high == b.high; }

void frames() {
    for (const bool along_x : { true, false }) for (const int wide : { 2, 3, 21 }) for (const int high : { 3, 5, 21 }) {
        Place place;
        place.frame(-7, 4, 9, along_x, wide, high);
        const Portal expected{ -7, 4, 9, along_x, wide, high };
        // From any block inside, without the corners of the frame.
        for (const int a : { 0, wide - 1 }) for (const int b : { 0, high - 1 }) {
            const Portal found = frame_around(place.view(), -7 + (along_x ? a : 0), 4 + b, 9 + (along_x ? 0 : a));
            assert(same(found, expected));
        }
        assert(!frame_around(place.view(), -7, 4, 9, !along_x).is_there());
        // Fire does not matter, anything else does.
        place.set(-7, 4, 9, FIRE);
        assert(frame_around(place.view(), -7, 5, 9).is_there());
        place.set(-7, 4, 9, TORCH);
        assert(!frame_around(place.view(), -7, 5, 9).is_there());
        place.set(-7, 4, 9, AIR);
        // Not one block of the frame may be missing.
        std::vector<std::array<int, 3>> frame;
        expected.each_cell([&](int i, int j, int k, bool is_frame) { if (is_frame) frame.push_back({ i, j, k }); });
        assert(int(frame.size()) == 2 * (wide + high));
        for (const auto &f : frame) {
            place.set(f[0], f[1], f[2], STONE);
            assert(!frame_around(place.view(), -7, 5, 9).is_there());
            place.set(f[0], f[1], f[2], OBSIDIAN);
        }
    }
    for (const auto &[wide, high] : { std::pair{ 1, 3 }, { 2, 2 }, { 22, 5 }, { 4, 22 } }) {
        Place place;
        place.frame(0, 4, 0, true, wide, high);
        assert(!frame_around(place.view(), 0, 4, 0).is_there());
    }
}

void films() {
    for (const bool along_x : { true, false }) {
        Place place;
        place.frame(0, 0, 0, along_x, 3, 4);
        const Portal portal = frame_around(place.view(), 0, 0, 0);
        Physics physics(false);
        const auto run = [&](int ticks) { for (int i = 0; i < ticks; ++i) { physics.tick(place); physics.work(place, 1000); } };
        portal.each_cell([&](int x, int y, int z, bool is_frame) { if (!is_frame) { place.set(x, y, z, portal.film()); physics.notice(place, x, y, z); } });
        run(100);
        assert(is_whole(place.view(), portal) && place.count(portal.film()) == 12 && physics.loose.empty());
        assert(feel(place.view(), 0.5, 0, 0.5, 1.62, true) & IN_PORTAL);
        assert(!(feel(place.view(), 5.5, 0, 5.5, 1.62, true) & IN_PORTAL));
        // Water runs around it, and sand does not stay in it.
        place.set(along_x ? 1 : 2, 1, along_x ? 2 : 1, WATER_TOP);
        physics.notice(place, along_x ? 1 : 2, 1, along_x ? 2 : 1);
        run(200);
        assert(is_whole(place.view(), portal));
        // Without one block of its frame all of it shatters, and leaves nothing to pick up.
        place.set(along_x ? -1 : 0, 2, along_x ? 0 : -1, AIR);
        physics.notice(place, along_x ? -1 : 0, 2, along_x ? 0 : -1);
        run(40);
        assert(place.count(portal.film()) == 0 && physics.loose.size() == 12 && item_of(portal.film()) == AIR);
    }
    assert(!is_solid(PORTAL_X) && !is_loose(PORTAL_X));
}

void flames() {
    // A fire that somebody lights goes out by itself, but not on the rock of the Nether.
    Place place;
    place.set(8, -1, 0, NETHER_ROCK);
    Physics physics(false);
    for (const int x : { 0, 8 }) { place.set(x, 0, 0, FIRE); physics.notice(place, x, 0, 0); }
    int lasted = 0;
    for (; lasted < 2000 && place.get(0, 0, 0) == FIRE; ++lasted) { physics.tick(place); physics.work(place, 1000); }
    assert(lasted >= 200 && lasted <= 501 && place.get(8, 0, 0) == FIRE);
}

void sites() {
    // On open ground right at the place, on both sides free.
    Place open;
    const Site on_ground = find_site(open.view(), 3, 0, -5, true, -20, 100);
    assert(!on_ground.needs_platform && same(on_ground.portal, { 3, 0, -5, true, 2, 3 }));
    // A cliff right behind it, so that a place farther away is better.
    Place cliff;
    for (int x = -40; x < 40; ++x) for (int y = 0; y < 12; ++y) cliff.set(x, y, -4, STONE);
    const Portal off = find_site(cliff.view(), 0, 0, -3, true, -20, 100).portal;
    assert(off.z == -2 || off.z == -6);
    // Nothing but water: a platform in the air, and the frame on it.
    Place sea;
    for (int x = -20; x <= 22; ++x) for (int z = -20; z <= 22; ++z) for (int y = -1; y > -30; --y) sea.set(x, y, z, WATER);
    const Site in_air = find_site(sea.view(), 0, 5, 0, false, -29, 200);
    assert(in_air.needs_platform && in_air.portal.y == 70);
    raise(in_air, [&](int x, int y, int z, uint16_t block) { sea.set(x, y, z, block); });
    assert(is_whole(sea.view(), in_air.portal) && sea.count(OBSIDIAN) == 14 + 4 && sea.count(PORTAL_Z) == 6);
    assert(is_solid(sea.get(-1, 69, 0)) && is_solid(sea.get(1, 69, 1)));
    // What is not loaded is no ground.
    const Site nowhere = find_site([](int, int y, int) { return uint16_t(y < 10 ? 0xFFFF : AIR); }, 0, 12, 0, true, 0, 120);
    assert(nowhere.needs_platform);
}

// The film of a portal into the End is there once the last of twelve frames gets its eye, whichever that is.
void rings() {
    std::vector<std::pair<int, int>> frames;
    each_frame(7, -3, [&](int x, int z) { frames.push_back({ x, z }); });
    assert(frames.size() == 12 && (std::set<std::pair<int, int>>(frames.begin(), frames.end()).size() == 12));
    for (size_t last = 0; last < frames.size(); ++last) {
        Place hall;
        for (const auto &[x, z] : frames) hall.set(x, 0, z, END_FRAME_FILLED);
        hall.set(frames[last].first, 0, frames[last].second, END_FRAME);
        int middle[2]{};
        for (const auto &[x, z] : frames) assert(!ring_around(hall.view(), x, 0, z, middle));
        hall.set(frames[last].first, 0, frames[last].second, END_FRAME_FILLED);
        assert(ring_around(hall.view(), frames[last].first, 0, frames[last].second, middle) && middle[0] == 7 && middle[1] == -3);
        open_ring(middle[0], 0, middle[1], [&](int x, int y, int z, uint16_t block) { hall.set(x, y, z, block); });
        assert(hall.count(END_PORTAL) == 9 && hall.get(7, 0, -3) == END_PORTAL && hall.get(5, 0, -5) == AIR);
    }
}

// The platform in the End and the way back out of it, in the real land of the middle and in the middle of a slope.
void ways_back() {
    std::set<std::pair<int, int>> places;
    WayBack::SPOTS.each(0, 0, [&](int x, int z) { places.insert({ x, z }); return false; });
    assert(places.size() == 49);
    for (const uint32_t seed : { 1u, 738u, 20261221u, 77u }) {
        World world(THE_END, seed, 16);
        const auto ground = [&](int x, int z) { const cairn::Place p = world.ground(x, z); return p.found ? p.y : NO_GROUND; };
        // One arrives on firm ground at the coast.
        const Arrival arrival = Arrival::find(ground);
        assert(arrival.x > 70 && arrival.x <= 100 && arrival.y >= END_LOWEST_TOP);
        int count = 0;
        arrival.raise([&](int x, int y, int z, uint16_t block) {
            ++count;
            assert(std::abs(x - arrival.x) <= 2 && std::abs(z - arrival.z) <= 2 && block == (y == arrival.y - 1 ? OBSIDIAN : AIR) && ground(x, z) <= arrival.y);
        });
        assert(count == 100);
        for (const auto &[x, z] : { std::pair{ 0, 0 }, { 8, 0 }, { -24, 24 } }) {
            const int level = level_around(ground, x, z, WayBack::REACH);
            assert(level != NO_GROUND);
            Place land;
            std::vector<uint16_t> blocks(size_t(16) * 40 * 16);
            const BlockBox box{ x - 8, level - 20, z - 8, 16, 40, 16, blocks.data() };
            world.build(box);
            for (int k = 0; k < 16; ++k) for (int i = 0; i < 16; ++i) for (int j = 0; j < 40; ++j) land.set(box.x + i, box.y + j, box.z + k, box.at(box.x + i, box.y + j, box.z + k));
            WayBack::raise(land.view(), x, level, z, [&](int i, int j, int k, uint16_t block) { land.set(i, j, k, block); });
            int middle[2]{};
            assert(ring_around(land.view(), x + 2, level, z, middle) && middle[0] == x && middle[1] == z);
            assert(land.count(END_PORTAL) == 9 && land.count(END_FRAME_FILLED) == 12 && land.count(END_ROD_UP) == 4);
            // Its floor lies on the ground everywhere, and there is room above it.
            for (int k = -2; k <= 2; ++k) for (int i = -2; i <= 2; ++i) for (int j = 1; j < 4; ++j) assert(is_solid(land.get(x + i, level - j, z + k)));
            assert(has_room_for(land.view(), { { x - 0.3 + 0.5, double(level + 1), z - 0.3 + 0.5 }, { x + 0.8, level + 2.8, z + 0.8 } }));
        }
    }
}

// The gates of the main island stand on firm ground away from the pillars, and every one of them leads to land far out.
void gates() {
    for (const uint32_t seed : { 1u, 738u, 20261221u, 77u, 5u }) {
        World world(THE_END, seed, 16);
        const auto ground = [&](int x, int z) { const cairn::Place p = world.ground(x, z); return p.found ? p.y : NO_GROUND; };
        std::printf("Gates of seed %u lead to", seed);
        for (int n = 0; n < Gate::COUNT; ++n) {
            const int near_x = Gate::PLACES[n][0], near_z = Gate::PLACES[n][1];
            assert(std::abs(std::hypot(near_x, near_z) - Gate::AWAY) < 1);
            const cairn::Place there = world.far_gate(n);
            assert(there.found && std::hypot(there.x, there.z) > Gate::FAR_AWAY - 20 && std::abs(there.x) < WORLD_RADIUS - 100 && std::abs(there.z) < WORLD_RADIUS - 100);
            // On the same side of the middle.
            assert((near_x * there.x + near_z * there.z) / std::hypot(near_x, near_z) / std::hypot(there.x, there.z) > 0.999);
            std::printf(" %d %d%s", there.x, there.z, n + 1 < Gate::COUNT ? "," : "\n");
            for (const auto &[mx, mz] : { std::pair{ near_x, near_z }, { there.x, there.z } }) Gate::SPOTS.each(mx, mz, [&, mx = mx, mz = mz](int x, int z) {
                const int level = level_around(ground, x, z, Gate::REACH);
                if (level == NO_GROUND) { assert(x != mx || z != mz); return false; } // Never at the first place.
                Place land;
                std::vector<uint16_t> blocks(size_t(12) * 30 * 12);
                const BlockBox box{ x - 6, level - 16, z - 6, 12, 30, 12, blocks.data() };
                world.build(box);
                for (int k = 0; k < 12; ++k) for (int i = 0; i < 12; ++i) for (int j = 0; j < 30; ++j) land.set(box.x + i, box.y + j, box.z + k, box.at(box.x + i, box.y + j, box.z + k));
                Gate::raise(land.view(), x, level, z, [&](int i, int j, int k, uint16_t block) { assert(std::max(std::abs(i - x), std::abs(k - z)) <= Gate::REACH && j < level + Gate::HIGH); land.set(i, j, k, block); });
                assert(land.count(END_GATEWAY) == 1 && land.get(x, level, z) == END_GATEWAY && land.count(END_ROD_UP) == 4 && land.count(PURPUR_PILLAR) == 12);
                // Whoever stands beside it has room, steps lead up to the film, and whoever is in it feels that.
                assert(has_room_for(land.view(), { { x + 2.2, double(level), z + 0.2 }, { x + 2.8, level + 1.8, z + 0.8 } }) && is_solid(land.get(x + 2, level - 1, z)));
                for (int k = -1; k <= 1; ++k) for (int i = -1; i <= 1; ++i) assert((i == 0 && k == 0) || shape_of(land.get(x + i, level, z + k)) == Shape::STAIRS);
                assert(feel(land.view(), x + 0.5, level + 0.5, z + 0.5, 1.62, false) & IN_GATEWAY);
                for (int k = -2; k <= 2; ++k) for (int i = -2; i <= 2; ++i) for (int j = 1; j < 3; ++j) assert(is_solid(land.get(x + i, level - j, z + k)));
                return false;
            });
        }
    }
}

// Whoever has thrown a pearl ends up beside the wall, the ceiling or the ground that it has met.
void landings() {
    Place hall;
    for (int x = -10; x <= 10; ++x) for (int z = -10; z <= 10; ++z) { hall.set(x, 4, z, STONE); hall.set(x, -1, z, STONE); }
    for (int z = -10; z <= 10; ++z) for (int y = 0; y < 4; ++y) hall.set(3, y, z, STONE);
    hall.set(0, 0, 5, OAK_FENCE);
    const auto lands = [&](double x, double y, double z, double most) {
        double feet[3] = { x, y, z };
        assert(make_room(hall.view(), feet, 0.6, 1.8));
        assert(has_room_for(hall.view(), { { feet[0] - 0.3, feet[1], feet[2] - 0.3 }, { feet[0] + 0.3, feet[1] + 1.8, feet[2] + 0.3 } }));
        assert(std::sqrt((feet[0] - x) * (feet[0] - x) + (feet[1] - y) * (feet[1] - y) + (feet[2] - z) * (feet[2] - z)) <= most);
        return feet[1];
    };
    lands(0.5, 1, 0.5, 1e-9);
    lands(2.9, 1, 0.5, 0.31);
    assert(lands(0.5, 3.8, 0.5, 1.7) >= 2);
    lands(0.5, 0.02, 0.5, 1e-9);
    lands(0.5, 0.5, 5.1, 1.1);
    double none[3] = { 0.5, 20.5, 0.5 };
    for (int y = 5; y < 40; ++y) for (int x = -3; x <= 3; ++x) for (int z = -3; z <= 3; ++z) hall.set(x, y, z, STONE);
    assert(!make_room(hall.view(), none, 0.6, 1.8));
}

// In real land: a portal comes out near, whole, and whoever steps out has ground.
void lands() {
    int platforms = 0, all = 0;
    for (const uint32_t seed : { 1u, 738u }) for (const Dimension dimension : { OVERWORLD, NETHER }) {
        World world(dimension, seed, 16);
        for (const auto &[x, z] : { std::pair{ 40, 72 }, { -500, 300 }, { 1016, -640 }, { -2000, -2000 } }) {
            constexpr int WIDE = 48;
            const int low = dimension == OVERWORLD ? 0 : 0, high = 128;
            std::vector<uint16_t> blocks(size_t(WIDE) * WIDE * (high - low), AIR);
            const BlockBox box{ x - 24, low, z - 24, WIDE, high - low, WIDE, blocks.data() };
            world.build(box);
            const auto get = [&](int i, int j, int k) { return box.contains(i, j, k) ? box.at(i, j, k) : uint16_t(0xFFFF); };
            const Site site = find_site(get, x, 64, z, true, low, high - 1);
            ++all;
            platforms += site.needs_platform;
            assert(std::abs(site.portal.x - x) <= 16 && std::abs(site.portal.z - z) <= 16);
            raise(site, [&](int i, int j, int k, uint16_t block) { assert(box.contains(i, j, k)); box.at(i, j, k) = block; });
            assert(is_whole(get, site.portal));
            for (const int before : { -1, 1 }) if (site.needs_platform) assert(get(site.portal.x, site.portal.y - 1, site.portal.z + before) == OBSIDIAN);
        }
    }
    std::printf("%d of %d portals needed a platform\n", platforms, all);
}
} // namespace

int main() {
    frames();
    films();
    flames();
    sites();
    rings();
    ways_back();
    gates();
    landings();
    lands();
    std::puts("Portals passed");
}
