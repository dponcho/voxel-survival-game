#include "../../native/sandbox_world/core/terrain_work.h"
#include <cassert>
#include <iostream>
#include <utility>

using cairn::TerrainWork;

int main() {
    TerrainWork work;
    work.pace = { 1000, 1000, 1, 1 };
    uint64_t now = 0;
    const auto next_frame = [&](uint64_t usec = 10000) { work.begin_frame(now += usec); };
    next_frame();
    assert(work.may_continue() && work.may_upload(5000) && work.may_release());
    work.record(TerrainWork::APPLY, 900);
    // The time is used up, but one upload and one release still go ahead.
    assert(!work.may_continue() && work.may_upload(5000) && work.may_release());
    work.record(TerrainWork::UPLOAD, 2000, 5000);
    work.record(TerrainWork::RELEASE, 10);
    assert(!work.may_upload(1) && !work.may_release());

    // However slow every operation is, a queue of them always empties.
    int uploads = 40, releases = 40, frames = 0;
    while (uploads > 0 || releases > 0) {
        next_frame();
        assert(++frames <= 40);
        work.record(TerrainWork::APPLY, 100000);
        while (uploads > 0 && work.may_upload(1 << 30)) { work.record(TerrainWork::UPLOAD, 100000, 1 << 30); --uploads; }
        while (releases > 0 && work.may_release()) { work.record(TerrainWork::RELEASE, 100000); --releases; }
    }

    next_frame();
    work.reset_totals();
    for (int i = 0; i < 3; ++i) work.record(TerrainWork::UPLOAD, 200 + 300 * i, 400);
    assert(work.totals[TerrainWork::UPLOAD].count == 3 && work.totals[TerrainWork::UPLOAD].usec == 1500);
    assert(work.totals[TerrainWork::UPLOAD].max_usec == 800 && work.totals[TerrainWork::UPLOAD].long_operations == 1);
    next_frame();
    assert(work.busy_frames == 1 && work.max_frame_usec == 1500 && work.frames_over_time == 1 && work.frames_over_bytes == 1);
    next_frame(); // An idle frame counts for nothing.
    assert(work.busy_frames == 1);
    // Small operations share a frame until the next one might not fit.
    int fitted = 0;
    while (work.may_upload(50) && fitted < 100) { work.record(TerrainWork::UPLOAD, 50, 50); ++fitted; }
    assert(fitted == 13);
    // A slow frame takes on up to three times as much.
    for (const auto &c : { std::pair<uint64_t, int>{ 5000, 4 }, { 16667, 5 }, { 30000, 11 }, { 900000, 14 } }) {
        next_frame(c.first);
        for (fitted = 0; work.may_upload(1) && fitted < 100; ++fitted) work.record(TerrainWork::UPLOAD, 200, 1);
        assert(fitted == c.second);
    }

    // A region the player changed gets more of the frame, and nothing else does.
    next_frame();
    work.reset_totals();
    int shown = 0;
    while (work.may_show_change() && shown < 100) { work.record(TerrainWork::UPLOAD, 400, 5000); ++shown; }
    assert(shown == 10 && !work.may_upload(1) && !work.may_continue());
    next_frame();
    assert(work.busy_frames == 1 && work.frames_over_time == 0);
    std::cout << "Terrain work is paced and never stalls\n";
}
