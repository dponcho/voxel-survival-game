#pragma once
#include "edit_store.h"
#include <mutex>

namespace cairn {
// The blocks the player changed in one world that its file does not have yet. "writing"
// are those on their way there. Until they have arrived they count as well. Whoever
// touches either of them holds the lock. Only the thread that writes may read "writing"
// without it, because nobody else ever fills or clears it meanwhile.
struct Changes {
    std::mutex mutex;
    EditStore fresh, writing;

    // Calls visit(x, y, z, block) for the changes inside a box, the latest last.
    template <class Visit>
    void for_box(int x, int y, int z, int size_x, int size_y, int size_z, Visit visit) const {
        writing.for_box(x, y, z, size_x, size_y, size_z, visit);
        fresh.for_box(x, y, z, size_x, size_y, size_z, visit);
    }
    bool near_box(int x, int y, int z, int size_x, int size_y, int size_z) const {
        return writing.near_box(x, y, z, size_x, size_y, size_z) || fresh.near_box(x, y, z, size_x, size_y, size_z);
    }
};
} // namespace cairn
