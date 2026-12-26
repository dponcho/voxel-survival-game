// Portals: which frames count, what becomes of their film, and where new ones come out.
#include "../../native/sandbox_world/core/physics.h"
#include "../../native/sandbox_world/core/portals.h"
#include "../../native/sandbox_world/core/survival.h"
#include "../../native/sandbox_world/core/world.h"
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <map>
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
    lands();
    std::puts("Portals passed");
}
