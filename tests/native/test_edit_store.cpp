#include "../../native/sandbox_world/core/edit_store.h"
#include <cassert>
#include <iostream>
#include <map>
#include <random>
#include <tuple>

using namespace cairn;

int main() {
    // Asking whether anything has changed near a box answers by whole chunks.
    EditStore near_store;
    assert(!near_store.near_box(-100, -100, -100, 200, 200, 200));
    near_store.set(-1, 5, 20, 1); // In the chunk from (-16, 0, 16) to (-1, 15, 31).
    assert(near_store.near_box(-1, 5, 20, 1, 1, 1) && near_store.near_box(-40, 0, 0, 25, 1, 17) && !near_store.near_box(0, 0, 16, 32, 16, 16));
    assert(!near_store.near_box(-16, 16, 16, 16, 16, 16) && !near_store.near_box(-48, 0, 16, 32, 16, 16));
    // Compare against a plain map through random edits.
    using Blocks = std::map<std::tuple<int, int, int>, uint16_t>;
    EditStore store;
    Blocks expected;
    std::mt19937 random(907);
    for (int step = 0; step < 60000; ++step) {
        const int x = int(random() % 60) - 30, y = int(random() % 60) - 30, z = int(random() % 60) - 30;
        const uint16_t value = random() % 4;
        assert(store.set(x, y, z, value));
        expected[{ x, y, z }] = value;
    }
    const auto all = [](const EditStore &from) {
        Blocks found;
        from.for_all([&](int x, int y, int z, uint16_t value) { assert(found.emplace(std::make_tuple(x, y, z), value).second); });
        return found;
    };
    assert(store.size() == expected.size() && all(store) == expected);
    for (int trial = 0; trial < 300; ++trial) {
        const int x = int(random() % 80) - 40, y = int(random() % 80) - 40, z = int(random() % 80) - 40;
        const int sx = 1 + random() % 34, sy = 1 + random() % 34, sz = 1 + random() % 34;
        Blocks found, inside;
        store.for_box(x, y, z, sx, sy, sz, [&](int a, int b, int c, uint16_t value) { assert(found.emplace(std::make_tuple(a, b, c), value).second); });
        for (const auto &[at, value] : expected) {
            const auto [a, b, c] = at;
            if (a >= x && b >= y && c >= z && a < x + sx && b < y + sy && c < z + sz) inside[at] = value;
        }
        assert(found == inside);
    }
    // At the limit, blocks that are already there can still be changed.
    EditStore small(2);
    assert(small.set(0, 0, 0, 1) && small.set(-1, -1, -1, 2) && !small.set(5, 5, 5, 1) && small.size() == 2);
    assert(small.set(0, 0, 0, 3) && small.size() == 2);
    // Handing everything over leaves an empty store with the same limit.
    EditStore writing(2);
    writing.swap(small);
    assert(small.size() == 0 && all(small).empty() && all(writing) == (Blocks{ { { 0, 0, 0 }, 3 }, { { -1, -1, -1 }, 2 } }));
    assert(small.set(5, 5, 5, 1) && small.set(6, 5, 5, 1) && !small.set(7, 5, 5, 1));
    writing.clear();
    assert(writing.size() == 0 && !writing.near_box(-9, -9, -9, 20, 20, 20));
    std::cout << "Edit storage matches its reference, with a firm limit\n";
}
