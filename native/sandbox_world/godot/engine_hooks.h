#pragma once
// Called from the patched Voxel Tools sources in build/patches/voxel. Everything
// here runs on the main thread unless it is marked atomic.
#include "../core/edit_visibility.h"
#include "../core/mesh_order.h"
#include "../core/block_mesh.h"
#include "../core/terrain_work.h"
#include "../core/viewer_demand.h"
#include "core/os/os.h"
#include "modules/voxel/util/containers/std_vector.h"
#include "modules/voxel/util/math/box3i.h"
#include "scene/resources/mesh.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <utility>

namespace zylann::voxel { class VoxelGenerator; }

namespace cairn {
constexpr uint32_t MAX_RETIRED_MESHES = 128;

// A region deep under the surface holds only caves, and in caves dark air ends the view
// after 96 m (CAVE_VIEW_M in explore.gd). So it is drawn only this near, measured to
// its middle, which can be 28 m behind its nearest block. The sky is black where such a
// region is missing (get_ground in cairn_world.h). If the player has dug there it is
// always drawn, because it may lie open to the sky.
constexpr float BURIED_VIEW_M = 124;
void limit_draw_distance(RID instance, Vector3i region, int region_size, const zylann::voxel::VoxelGenerator *generator);

inline TerrainWork work;
inline EditVisibility edit_visibility;
inline bool by_hand = false; // What changes right now is the player's own work.
inline uint64_t next_revision = 0;
inline uint32_t result_tasks = 0;   // Finished meshes waiting for their upload.
inline uint32_t retired_meshes = 0; // Replaced meshes waiting for their release.
inline uint64_t stale_results = 0;
inline uint64_t unchanged_results = 0; // Regions that turned out to look as before.
inline bool shutting_down = false;
// Situations the limits are meant to rule out. They are counted and reported.
// Terrain keeps updating whatever this says.
inline std::atomic<uint64_t> faults{ 0 };

inline uint64_t now_usec() { return OS::get_singleton()->get_ticks_usec(); }

// Times one piece of terrain work. Work timed inside it is not counted twice.
class TimedWork {
public:
    explicit TimedWork(TerrainWork::Kind work_kind, uint64_t payload = 0) :
            kind(work_kind), bytes(payload), start(now_usec()), before(work.frame_time()) {}
    ~TimedWork() {
        if (cancelled) return;
        const uint64_t elapsed = now_usec() - start, nested = work.frame_time() - before;
        work.record(kind, elapsed > nested ? elapsed - nested : 0, bytes);
    }
    void cancel() { cancelled = true; }
    TimedWork(const TimedWork &) = delete;
    TimedWork &operator=(const TimedWork &) = delete;

private:
    TerrainWork::Kind kind;
    uint64_t bytes, start, before;
    bool cancelled = false;
};

// The render regions and data blocks a viewer needs, measured from its real
// position rather than from the block it stands in.
inline zylann::Box3i viewer_demand_box(Vector3 position, Vector3i radius, int block_size, const zylann::Box3i &bounds) {
    Vector3i first, last;
    for (int axis = 0; axis < 3; ++axis) {
        BlockSpan span;
        if (!viewer_block_span(position[axis], radius[axis], block_size,
                { bounds.position[axis], bounds.position[axis] + bounds.size[axis] }, span)) {
            ++faults;
            return {};
        }
        if (span.empty()) return {};
        first[axis] = span.begin;
        last[axis] = span.end;
    }
    return zylann::Box3i::from_min_max(first, last);
}
inline zylann::Box3i meshing_data_box(const zylann::Box3i &mesh, int render_to_data, const zylann::Box3i &bounds) {
    if (mesh.is_empty()) return {};
    Vector3i first, last;
    for (int axis = 0; axis < 3; ++axis) {
        BlockSpan span;
        if (!meshing_data_span({ mesh.position[axis], mesh.position[axis] + mesh.size[axis] }, render_to_data,
                { bounds.position[axis], bounds.position[axis] + bounds.size[axis] }, span)) {
            ++faults;
            return {};
        }
        if (span.empty()) return {};
        first[axis] = span.begin;
        last[axis] = span.end;
    }
    return zylann::Box3i::from_min_max(first, last);
}

// Puts the data blocks nearest the player first.
inline void sort_nearest(zylann::StdVector<Vector3i> &blocks, Vector3 focus, int block_size) {
    const double origin[] = { focus.x, focus.y, focus.z };
    zylann::StdVector<std::pair<double, Vector3i>> keyed;
    keyed.reserve(blocks.size());
    for (const Vector3i &b : blocks) keyed.push_back({ region_distance_squared(b.x, b.y, b.z, origin, block_size), b });
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    for (size_t i = 0; i < blocks.size(); ++i) blocks[i] = keyed[i].second;
}
} // namespace cairn
