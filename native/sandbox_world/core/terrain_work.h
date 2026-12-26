#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace cairn {
// How much terrain work to take on: main-thread time and upload size per frame,
// and how many blocks and meshes may be in progress at once.
struct Pace {
    uint64_t usec, bytes;
    uint32_t generation_tasks, mesh_tasks;
};
constexpr Pace PLAYING = { 1000, 512 * 1024, 48, 4 };
constexpr Pace LOADING = { 8000, 8 * 1024 * 1024, 512, 32 }; // Behind the loading screen.

// Paces the terrain work done on the main thread and keeps count of it. The
// targets spread work over several frames and raise warnings. They never stop
// terrain from updating: every frame may do one upload and one release.
class TerrainWork {
public:
    enum Kind { UPLOAD, RELEASE, APPLY, KIND_COUNT };
    static constexpr uint64_t OPERATION_TARGET_USEC = 750;
    static constexpr uint64_t USUAL_USEC = 400; // What one more operation is expected to take.
    static constexpr uint64_t CHANGE_TARGET_USEC = 4000; // For a frame that shows the player's own change.
    struct Totals { uint64_t count = 0, usec = 0, max_usec = 0, bytes = 0, long_operations = 0; };

    Pace pace = PLAYING;

    // A long frame has room for more of this work. Slow frames also come just when
    // much of it is needed, so a fixed time per frame would let terrain fall behind.
    void begin_frame(uint64_t now_usec) {
        if (frame_usec > 0) {
            ++busy_frames;
            max_frame_usec = std::max(max_frame_usec, frame_usec);
            frames_over_time += frame_usec > frame_target();
            frames_over_bytes += frame_bytes > pace.bytes;
        }
        frame_usec = frame_bytes = frame_uploads = frame_releases = 0;
        shows_change = false;
        budget_usec = std::clamp((now_usec - started_usec) / 12, pace.usec, 3 * pace.usec);
        started_usec = now_usec;
    }
    bool may_continue() const { return frame_usec == 0 || frame_usec + USUAL_USEC <= budget_usec; }
    bool may_release() const { return frame_releases == 0 || may_continue(); }
    bool may_upload(uint64_t bytes) const {
        return frame_uploads == 0 || (frame_bytes + bytes <= pace.bytes && may_continue());
    }
    // The same question for a region the player just changed, which gets more time.
    bool may_show_change() {
        shows_change = true;
        return frame_uploads == 0 || frame_usec + USUAL_USEC <= frame_target();
    }
    void record(Kind kind, uint64_t usec, uint64_t bytes = 0) {
        frame_usec += usec;
        frame_bytes += bytes;
        frame_uploads += kind == UPLOAD;
        frame_releases += kind == RELEASE;
        Totals &t = totals[kind];
        ++t.count; t.usec += usec; t.bytes += bytes;
        t.max_usec = std::max(t.max_usec, usec);
        t.long_operations += usec > OPERATION_TARGET_USEC;
    }
    void reset_totals() {
        totals = {};
        busy_frames = max_frame_usec = frames_over_time = frames_over_bytes = 0;
    }
    uint64_t frame_time() const { return frame_usec; }

    std::array<Totals, KIND_COUNT> totals{};
    uint64_t busy_frames = 0, max_frame_usec = 0, frames_over_time = 0, frames_over_bytes = 0;

private:
    uint64_t frame_target() const { return shows_change ? std::max(budget_usec, CHANGE_TARGET_USEC) : budget_usec; }

    uint64_t budget_usec = PLAYING.usec, started_usec = 0;
    uint64_t frame_usec = 0, frame_bytes = 0, frame_uploads = 0, frame_releases = 0;
    bool shows_change = false;
};
} // namespace cairn
