#pragma once
#include "world_gen.h"
#include <cstddef>
#include <unordered_map>
#include <vector>

namespace cairn {
// Blocks that differ from the generated world, grouped by 16³ chunk. This is the
// whole difference between a played world and its seed, and it has a fixed cap.
class EditStore {
public:
    static constexpr int CHUNK = 16;
    static constexpr size_t CAPACITY = 262144;

    explicit EditStore(size_t limit = CAPACITY) : capacity(limit) {}

    // Records a block. A block that matches the generated world needs no record.
    bool set(int x, int y, int z, uint16_t value, uint16_t generated) {
        const Key key{ floor_div(x, CHUNK), floor_div(y, CHUNK), floor_div(z, CHUNK) };
        const uint16_t cell = index(x - key.x * CHUNK, y - key.y * CHUNK, z - key.z * CHUNK);
        auto found = chunks.find(key);
        if (found != chunks.end()) {
            auto &cells = found->second;
            for (size_t i = 0; i < cells.size(); ++i) {
                if (cells[i].cell != cell) continue;
                if (value != generated) { cells[i].value = value; return true; }
                cells[i] = cells.back();
                cells.pop_back();
                --count;
                if (cells.empty()) chunks.erase(found);
                return true;
            }
        }
        if (value == generated) return true;
        if (count >= capacity) return false;
        chunks[key].push_back({ cell, value });
        ++count;
        return true;
    }
    bool has_room() const { return count < capacity; }
    size_t size() const { return count; }

    // True if any chunk touching this box holds a record.
    bool near_box(int x, int y, int z, int size_x, int size_y, int size_z) const {
        if (count == 0) return false;
        for (int cz = floor_div(z, CHUNK); cz * CHUNK < z + size_z; ++cz)
            for (int cx = floor_div(x, CHUNK); cx * CHUNK < x + size_x; ++cx)
                for (int cy = floor_div(y, CHUNK); cy * CHUNK < y + size_y; ++cy)
                    if (chunks.find(Key{ cx, cy, cz }) != chunks.end()) return true;
        return false;
    }

    // Calls visit(x, y, z, value) for every record inside the box, in world space.
    template <class Visit>
    void for_box(int x, int y, int z, int size_x, int size_y, int size_z, Visit visit) const {
        if (count == 0) return;
        for (int cz = floor_div(z, CHUNK); cz * CHUNK < z + size_z; ++cz)
            for (int cx = floor_div(x, CHUNK); cx * CHUNK < x + size_x; ++cx)
                for (int cy = floor_div(y, CHUNK); cy * CHUNK < y + size_y; ++cy) {
            const auto found = chunks.find(Key{ cx, cy, cz });
            if (found == chunks.end()) continue;
            for (const Cell &c : found->second) {
                const int wx = cx * CHUNK + c.cell / CHUNK % CHUNK, wy = cy * CHUNK + c.cell % CHUNK,
                        wz = cz * CHUNK + c.cell / (CHUNK * CHUNK);
                if (wx >= x && wy >= y && wz >= z && wx < x + size_x && wy < y + size_y && wz < z + size_z)
                    visit(wx, wy, wz, c.value);
            }
        }
    }

private:
    struct Cell { uint16_t cell, value; };
    struct Key {
        int x, y, z;
        bool operator==(const Key &o) const { return x == o.x && y == o.y && z == o.z; }
    };
    struct Hash {
        size_t operator()(const Key &k) const { return hash_cell(uint32_t(k.y) * 0x9E3779B1u, k.x, k.z); }
    };
    static uint16_t index(int x, int y, int z) { return uint16_t(y + CHUNK * (x + CHUNK * z)); }

    std::unordered_map<Key, std::vector<Cell>, Hash> chunks;
    size_t count = 0, capacity;
};
} // namespace cairn
