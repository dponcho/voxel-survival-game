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
    near_store.set(-1, 5, 20, 1, 0); // In the chunk from (-16, 0, 16) to (-1, 15, 31).
    assert(near_store.near_box(-1, 5, 20, 1, 1, 1) && near_store.near_box(-40, 0, 0, 25, 1, 17) && !near_store.near_box(0, 0, 16, 32, 16, 16));
    assert(!near_store.near_box(-16, 16, 16, 16, 16, 16) && !near_store.near_box(-48, 0, 16, 32, 16, 16));
    near_store.set(-1, 5, 20, 0, 0);
    assert(!near_store.near_box(-1, 5, 20, 1, 1, 1));
    // Compare against a plain map through random edits, many of them undone.
    EditStore store;
    std::map<std::tuple<int, int, int>, uint16_t> expected;
    std::mt19937 random(907);
    const auto generated = [](int x, int y, int z) { return uint16_t((x * 7 + y * 3 + z * 5) & 3); };
    for (int step = 0; step < 60000; ++step) {
        const int x = int(random() % 60) - 30, y = int(random() % 60) - 30, z = int(random() % 60) - 30;
        const uint16_t value = random() % 4;
        assert(store.set(x, y, z, value, generated(x, y, z)));
        if (value == generated(x, y, z)) expected.erase({ x, y, z });
        else expected[{ x, y, z }] = value;
    }
    assert(store.size() == expected.size());
    for (int trial = 0; trial < 300; ++trial) {
        const int x = int(random() % 80) - 40, y = int(random() % 80) - 40, z = int(random() % 80) - 40;
        const int sx = 1 + random() % 34, sy = 1 + random() % 34, sz = 1 + random() % 34;
        std::map<std::tuple<int, int, int>, uint16_t> found;
        store.for_box(x, y, z, sx, sy, sz, [&](int a, int b, int c, uint16_t value) {
            assert(a >= x && b >= y && c >= z && a < x + sx && b < y + sy && c < z + sz);
            assert(found.emplace(std::make_tuple(a, b, c), value).second);
        });
        size_t inside = 0;
        for (const auto &[at, value] : expected) {
            const auto [a, b, c] = at;
            if (a < x || b < y || c < z || a >= x + sx || b >= y + sy || c >= z + sz) continue;
            ++inside;
            assert(found.at(at) == value);
        }
        assert(found.size() == inside);
    }
    // At the limit, existing changes can still be altered or undone.
    EditStore small(2);
    assert(small.set(0, 0, 0, 1, 0) && small.set(-1, -1, -1, 2, 0) && !small.has_room());
    assert(!small.set(5, 5, 5, 1, 0) && small.size() == 2);
    assert(small.set(0, 0, 0, 3, 0) && small.set(0, 0, 0, 0, 0) && small.size() == 1);
    assert(small.set(5, 5, 5, 1, 0) && small.size() == 2);
    std::cout << "Edit storage matches its reference, with undo and a firm limit\n";
}
