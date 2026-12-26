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
        growing.add(n, 0, 0, BERRY_BUSH, dice);
        growing.add(n, 0, 0, BERRY_BUSH, dice); // It is known already.
    }
    assert(growing.all.size() == BUSHES);
    // After the average time two of three have berries, whatever happened to them before.
    const int average = int(Growing::A_CHANCE * Growing::BUSH_CHANCES);
    for (int t = 0; t < average / 2; ++t) growing.tick(garden, day, dice);
    const double early = garden.count(SWEET_BERRIES) / double(BUSHES);
    growing.all.clear();
    for (int n = 0; n < BUSHES; ++n) if (garden.get(n, 0, 0) == BERRY_BUSH) growing.add(n, 0, 0, BERRY_BUSH, dice); // Loaded again.
    for (int t = 0; t < average / 2; ++t) growing.tick(garden, day, dice);
    const double later = garden.count(SWEET_BERRIES) / double(BUSHES);
    assert(std::abs(early - 0.393) < 0.03 && std::abs(later - 0.632) < 0.03 && growing.all.size() == size_t(garden.count(BERRY_BUSH)));

    // In the dark they wait. So they do while a place is busy, and what is gone is forgotten.
    const auto due = [&] { for (Growing::Plant &b : growing.all) b.left = 1; };
    const int before = garden.count(SWEET_BERRIES);
    due();
    growing.tick(garden, cave, dice);
    assert(garden.count(SWEET_BERRIES) == before && !growing.all.empty());
    due();
    garden.busy = true;
    growing.tick(garden, day, dice);
    assert(garden.count(SWEET_BERRIES) == before && !growing.all.empty());
    garden.busy = false;
    std::get<1>(*garden.blocks.find({ growing.all[0].x, 0, 0 })) = STONE;
    growing.tick(garden, day, dice);
    assert(growing.all.empty() && garden.count(SWEET_BERRIES) == BUSHES - 1 && garden.count(STONE) == 1);
    growing.add(7, 0, 0, BERRY_BUSH, dice);
    due();
    garden.gone = true;
    growing.tick(garden, day, dice);
    assert(growing.all.empty());

    // A field around a cell of water. What lies within four blocks of it drinks, and the rest dries
    // out and is soil again, unless something grows there.
    Garden field;
    Growing care;
    constexpr int HALF = 6;
    for (int z = -HALF; z <= HALF; ++z) for (int x = -HALF; x <= HALF; ++x) {
        field.blocks[{ x, 0, z }] = x == 0 && z == 0 ? WATER_TOP : MOIST_FARMLAND;
        if (z == HALF) field.blocks[{ x, 1, z }] = WHEAT_0;
        care.add(x, 0, z, MOIST_FARMLAND, dice);
        care.add(x, 1, z, field.get(x, 1, z), dice);
    }
    for (int t = 0; t < 120000; ++t) care.tick(field, cave, dice);
    for (int z = -HALF; z <= HALF; ++z) for (int x = -HALF; x <= HALF; ++x) if (x != 0 || z != 0) {
        const bool near = std::abs(x) <= 4 && std::abs(z) <= 4;
        assert(field.get(x, 0, z) == (near ? MOIST_FARMLAND : z == HALF ? FARMLAND : SOIL));
        if (z == HALF) assert(field.get(x, 1, z) == WHEAT_0); // It is too dark.
    }
    // How long crops take from the seed to the harvest: a whole field on moist soil, rows with nothing
    // between them, and one that stands on dry soil by itself. By Java Edition's rule their chance is
    // one of six, three and eight or nine.
    const auto grow = [&](uint16_t first, int steps, bool moist, int kind) {
        Garden bed;
        Growing tending;
        int count = 0;
        for (int z = 0; z < 30; ++z) for (int x = 0; x < 30; ++x) {
            bed.blocks[{ x, 0, z }] = kind == 2 ? (x % 3 == 0 && z % 3 == 0 ? FARMLAND : STONE) : moist ? MOIST_FARMLAND : FARMLAND;
            if (z > 0 && x > 0 && z < 29 && x < 29 && (kind == 0 || (kind == 1 && z % 2 == 1) || (kind == 2 && x % 3 == 0 && z % 3 == 0))) { bed.blocks[{ x, 1, z }] = first; ++count; }
        }
        for (auto &b : bed.blocks) if (is_crop(b.second)) tending.add(std::get<0>(b.first), 1, std::get<2>(b.first), b.second, dice);
        double sum = 0;
        for (int t = 1, ripe = 0; ripe < count; ++t) {
            tending.tick(bed, day, dice);
            const int now = count - int(tending.all.size());
            sum += double(t) * (now - ripe);
            ripe = now;
            assert(t < 4000000);
        }
        for (auto &b : bed.blocks) assert(!is_crop(b.second) || b.second == first + steps);
        return sum / count / (Growing::A_CHANCE * steps);
    };
    const double whole = grow(WHEAT_0, 7, true, 0), rows = grow(CARROTS_0, 7, true, 1), alone = grow(POTATOES_0, 7, false, 2), beets = grow(BEETROOTS_0, 3, true, 1);
    assert(std::abs(whole - 6) < 0.6 && std::abs(rows - 3) < 0.4 && std::abs(alone - 13) < 1.5 && std::abs(beets - 4.5) < 0.6);
    // Bone meal, and feet that land on tilled soil.
    for (int n = 0; n < 200; ++n) {
        const int fed = Growing::fed(WHEAT_1, dice) - WHEAT_1, beet = Growing::fed(BEETROOTS_1, dice) - BEETROOTS_1;
        assert(fed >= 2 && fed <= 5 && beet >= 0 && beet <= 1 && Growing::fed(CARROTS_6, dice) == CARROTS_7);
        assert(!Growing::tramples(FARMLAND, 0.5, dice) && Growing::tramples(MOIST_FARMLAND, 1.6, dice) && !Growing::tramples(SOIL, 5, dice));
    }
    std::cout << "Crops need " << whole << " chances for a step in a whole field, " << rows << " in rows, " << alone << " alone on dry soil, and beetroots " << beets << std::endl;
    std::cout << "Bushes bear new berries, " << 100 * early << "% of them after " << average / 2400 << " minutes" << std::endl;
}
