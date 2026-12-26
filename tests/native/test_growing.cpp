#include "../../native/sandbox_world/core/growing.h"
#include <cassert>
#include <iostream>
#include <map>
#include <tuple>

using namespace cairn;

// Some blocks in empty space, of which one part may be out of reach.
struct Garden : Physics::Ground {
    std::map<std::tuple<int, int, int>, uint16_t> blocks;
    bool busy = false, gone = false;
    uint16_t get(int x, int y, int z) override { const auto at = blocks.find({ x, y, z }); return gone ? UNKNOWN : at == blocks.end() ? uint16_t(AIR) : at->second; }
    bool set(int x, int y, int z, uint16_t block) override {
        if (busy) return false;
        blocks[{ x, y, z }] = block;
        return true;
    }
    int count(uint16_t block) const { return int(std::count_if(blocks.begin(), blocks.end(), [&](const auto &b) { return b.second == block; })); }
};

int main() {
    const auto day = [](int, int, int) { return 15; };
    const auto cave = [](int, int, int) { return 8; };
    Garden garden;
    Growing growing;
    Dice dice{ 3 };
    constexpr int BUSHES = 4000;
    for (int n = 0; n < BUSHES; ++n) {
        garden.blocks[{ n, 0, 0 }] = BERRY_BUSH;
        growing.add(n, 0, 0, dice);
        growing.add(n, 0, 0, dice); // It is known already.
    }
    assert(growing.all.size() == BUSHES);
    // After the average time two of three have berries, whatever happened to them before.
    const int average = int(Growing::TICKS);
    for (int t = 0; t < average / 2; ++t) growing.tick(garden, day);
    const double early = garden.count(SWEET_BERRIES) / double(BUSHES);
    growing.all.clear();
    for (int n = 0; n < BUSHES; ++n) if (garden.get(n, 0, 0) == BERRY_BUSH) growing.add(n, 0, 0, dice); // Loaded again.
    for (int t = 0; t < average / 2; ++t) growing.tick(garden, day);
    const double later = garden.count(SWEET_BERRIES) / double(BUSHES);
    assert(std::abs(early - 0.393) < 0.03 && std::abs(later - 0.632) < 0.03 && growing.all.size() == size_t(garden.count(BERRY_BUSH)));

    // In the dark they wait. So they do while a place is busy, and what is gone is forgotten.
    const auto due = [&] { for (Growing::Bush &b : growing.all) b.left = 1; };
    const int before = garden.count(SWEET_BERRIES);
    due();
    growing.tick(garden, cave);
    assert(garden.count(SWEET_BERRIES) == before && !growing.all.empty());
    due();
    garden.busy = true;
    growing.tick(garden, day);
    assert(garden.count(SWEET_BERRIES) == before && !growing.all.empty());
    garden.busy = false;
    std::get<1>(*garden.blocks.find({ growing.all[0].x, 0, 0 })) = STONE;
    growing.tick(garden, day);
    assert(growing.all.empty() && garden.count(SWEET_BERRIES) == BUSHES - 1 && garden.count(STONE) == 1);
    growing.add(7, 0, 0, dice);
    due();
    garden.gone = true;
    growing.tick(garden, day);
    assert(growing.all.empty());
    std::cout << "Bushes bear new berries, " << 100 * early << "% of them after " << average / 2400 << " minutes" << std::endl;
}
