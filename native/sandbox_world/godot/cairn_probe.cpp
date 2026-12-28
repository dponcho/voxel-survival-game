#include "cairn_probe.h"
#include "engine_hooks.h"
#include "modules/voxel/engine/voxel_engine.h"
#include "modules/voxel/terrain/fixed_lod/voxel_terrain.h"
#include "scene/3d/camera_3d.h"
#ifdef WINDOWS_ENABLED
#include <windows.h>
// psapi.h needs windows.h first.
#include <psapi.h>
#endif

using zylann::voxel::VoxelEngine;
using zylann::voxel::VoxelTerrain;

void CairnProbe::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_loading", "loading"), &CairnProbe::set_loading);
    ClassDB::bind_method(D_METHOD("activity"), &CairnProbe::activity);
    ClassDB::bind_method(D_METHOD("terrain_work"), &CairnProbe::terrain_work);
    ClassDB::bind_method(D_METHOD("reset_terrain_work"), &CairnProbe::reset_terrain_work);
    ClassDB::bind_method(D_METHOD("memory"), &CairnProbe::memory);
    ClassDB::bind_method(D_METHOD("missing_terrain", "terrain", "camera"), &CairnProbe::missing_terrain);
    ClassDB::bind_method(D_METHOD("drawn_content", "terrain", "position"), &CairnProbe::drawn_content);
    ClassDB::bind_method(D_METHOD("start_edit_trace"), &CairnProbe::start_edit_trace);
    ClassDB::bind_method(D_METHOD("tick_edit_trace"), &CairnProbe::tick_edit_trace);
    ClassDB::bind_method(D_METHOD("finish_edit_trace"), &CairnProbe::finish_edit_trace);
    ClassDB::bind_method(D_METHOD("edit_trace"), &CairnProbe::edit_trace);
    ClassDB::bind_method(D_METHOD("take_edit_events"), &CairnProbe::take_edit_events);
}

void CairnProbe::set_loading(bool loading) {
    cairn::work.pace = loading ? cairn::LOADING : cairn::PLAYING;
    VoxelEngine::get_singleton().set_main_thread_time_budget_usec(cairn::work.pace.usec);
}

Dictionary CairnProbe::activity() const {
    const auto stats = VoxelEngine::get_singleton().get_stats();
    Dictionary d;
    d["generation"] = stats.generation_tasks;
    d["meshing"] = stats.meshing_tasks;
    d["uploads"] = cairn::result_tasks;
    d["releases"] = cairn::retired_meshes;
    d["busy"] = int64_t(stats.generation_tasks) + stats.meshing_tasks + stats.main_thread_tasks + cairn::retired_meshes;
    return d;
}

Dictionary CairnProbe::terrain_work() const {
    static const char *names[] = { "upload", "release", "apply" };
    Dictionary d;
    for (int kind = 0; kind < cairn::TerrainWork::KIND_COUNT; ++kind) {
        const auto &t = cairn::work.totals[kind];
        Dictionary k;
        k["count"] = int64_t(t.count);
        k["usec"] = int64_t(t.usec);
        k["max_usec"] = int64_t(t.max_usec);
        k["bytes"] = int64_t(t.bytes);
        k["over_target"] = int64_t(t.long_operations);
        d[names[kind]] = k;
    }
    d["busy_frames"] = int64_t(cairn::work.busy_frames);
    d["max_frame_usec"] = int64_t(cairn::work.max_frame_usec);
    d["frames_over_time"] = int64_t(cairn::work.frames_over_time);
    d["frames_over_bytes"] = int64_t(cairn::work.frames_over_bytes);
    d["stale_results"] = int64_t(cairn::stale_results);
    d["unchanged_results"] = int64_t(cairn::unchanged_results);
    d["faults"] = int64_t(cairn::faults.load());
    return d;
}
void CairnProbe::reset_terrain_work() { cairn::work.reset_totals(); }

Dictionary CairnProbe::memory() const {
    Dictionary d;
#ifdef WINDOWS_ENABLED
    PROCESS_MEMORY_COUNTERS_EX process = {};
    process.cb = sizeof(process);
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&process), sizeof(process))) {
        d["private_bytes"] = int64_t(process.PrivateUsage);
        d["working_set"] = int64_t(process.WorkingSetSize);
    }
    MEMORYSTATUSEX machine = {};
    machine.dwLength = sizeof(machine);
    if (GlobalMemoryStatusEx(&machine)) d["machine_bytes"] = int64_t(machine.ullTotalPhys);
#endif
    return d;
}

int64_t CairnProbe::drawn_content(Object *terrain_object, Vector3i position) const {
    auto *terrain = Object::cast_to<VoxelTerrain>(terrain_object);
    ERR_FAIL_NULL_V(terrain, 0);
    return int64_t(terrain->get_cairn_content(zylann::math::floordiv(position, terrain->get_mesh_block_size())));
}

Dictionary CairnProbe::missing_terrain(Object *terrain_object, Object *camera_object) const {
    Dictionary d;
    auto *terrain = Object::cast_to<VoxelTerrain>(terrain_object);
    auto *camera = Object::cast_to<Camera3D>(camera_object);
    ERR_FAIL_COND_V(terrain == nullptr || camera == nullptr || !terrain->is_inside_tree() || !camera->is_inside_tree(), d);
    ERR_FAIL_COND_V_MSG(terrain->get_global_transform() != Transform3D(), d, "Expects untransformed terrain");
    const Vector3 eye = camera->get_camera_transform().origin;
    const double origin[] = { eye.x, eye.y, eye.z }, reach = camera->get_far();
    const Vector<Plane> planes = camera->get_frustum();
    const int side = terrain->get_mesh_block_size();
    const auto world = terrain->get_bounds().downscaled(side);
    const auto near_eye = zylann::Box3i::from_min_max(Vector3i(((eye - Vector3(reach, reach, reach)) / side).floor()),
            Vector3i(((eye + Vector3(reach, reach, reach)) / side).ceil())).clipped(world);
    int checked = 0, missing = 0;
    double nearest = reach;
    near_eye.for_each_cell([&](Vector3i region) {
        const double distance = Math::sqrt(cairn::region_distance_squared(region.x, region.y, region.z, origin, side));
        if (distance >= reach) return; // Hidden by the air and the far plane.
        const Vector3 half = Vector3(side, side, side) * 0.5, centre = Vector3(region * side) + half;
        for (const Plane &p : planes)
            if (p.distance_to(centre) > Math::abs(p.normal.x) * half.x + Math::abs(p.normal.y) * half.y + Math::abs(p.normal.z) * half.z) return;
        ++checked;
        if (terrain->has_cairn_mesh_result(region)) return;
        ++missing;
        nearest = MIN(nearest, distance);
    });
    d["checked"] = checked;
    d["missing"] = missing;
    d["nearest"] = nearest;
    return d;
}

void CairnProbe::start_edit_trace() { cairn::edit_visibility.reset(true); }
void CairnProbe::tick_edit_trace() { cairn::edit_visibility.tick(cairn::now_usec()); }
void CairnProbe::finish_edit_trace() { cairn::edit_visibility.stop(cairn::now_usec()); }
Dictionary CairnProbe::edit_trace() const {
    const auto &s = cairn::edit_visibility;
    Dictionary d;
    d["accepted"] = int64_t(s.accepted);
    d["shown"] = int64_t(s.submitted);
    d["superseded"] = int64_t(s.superseded);
    d["cancelled"] = int64_t(s.cancelled);
    d["timed_out"] = int64_t(s.timed_out);
    d["unmeasured"] = int64_t(s.unavailable + s.overflow);
    d["pending"] = int64_t(s.pending());
    d["p95_usec"] = int64_t(s.p95_upper_usec());
    d["max_usec"] = int64_t(s.max_usec);
    return d;
}
Array CairnProbe::take_edit_events() {
    static const char *outcomes[] = { "invalid", "shown", "superseded", "cancelled", "timed_out", "unmeasured" };
    Array result;
    cairn::EditEvidence e;
    while (cairn::edit_visibility.pop(e)) {
        Array regions;
        for (unsigned int i = 0; i < e.target_count; ++i) regions.push_back(Vector3i(e.targets[i].x, e.targets[i].y, e.targets[i].z));
        Dictionary d;
        d["block"] = Vector3i(e.x, e.y, e.z);
        d["usec"] = int64_t(e.end_usec - e.accepted_usec);
        d["outcome"] = outcomes[e.outcome];
        d["regions"] = regions;
        result.push_back(d);
    }
    return result;
}
