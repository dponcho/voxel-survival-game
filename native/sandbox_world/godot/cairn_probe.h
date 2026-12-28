#pragma once
#include "core/object/ref_counted.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"

// Reads what the terrain engine is doing, for the performance check and tests.
class CairnProbe : public RefCounted {
    GDCLASS(CairnProbe, RefCounted);

public:
    // Loading may use most of each frame. Playing leaves the frame to the game.
    void set_loading(bool loading);
    // Work waiting or running. Everything has settled when "busy" is zero.
    Dictionary activity() const;
    // Totals since the last reset, with counts of work beyond its target.
    Dictionary terrain_work() const;
    void reset_terrain_work();
    Dictionary memory() const;

    // Render regions in the camera's view that have no finished mesh yet.
    Dictionary missing_terrain(Object *terrain, Object *camera) const;
    // A number that stands for the blocks and the light which the render region around this
    // block shows on the screen. Zero if it is not drawn yet.
    int64_t drawn_content(Object *terrain, Vector3i position) const;

    // Time from an accepted edit to its new meshes reaching the renderer.
    void start_edit_trace();
    void tick_edit_trace();
    void finish_edit_trace();
    Dictionary edit_trace() const;
    Array take_edit_events();

protected:
    static void _bind_methods();
};
