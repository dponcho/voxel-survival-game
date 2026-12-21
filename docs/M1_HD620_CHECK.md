# HD 620 rendered diagnostic

December 20, 2026. [Cairn-HD620-Check.zip](https://github.com/dponcho/voxel-survival-game/actions/runs/50674013121/artifacts/17384384677)
was used for the [completed laptop check](M1_TESTING.md#current-laptop-check).
The [target decision](M1_OPERATION_OBSERVATION.md#decision-for-the-target)
selects one uncapped 1280 × 720 H2 diagnostic with directional preparation,
32³ mesh blocks, 16³ data blocks and one terrain worker.

## Package verification

[CI 50674013121](https://github.com/dponcho/voxel-survival-game/actions/runs/50674013121) used artifact
`16815123729` from the [verified release](M1_OPERATION_ROUTE.md#verified-controller-and-portable-build).
[The receipt](evidence/m1-hd620-check-2026-12-20.json) records the jobs,
source commit, member count, sizes and digests. A fresh extraction of the
download matched all 118 original player files and both wrapper files.
No engine process, re-export, native rebuild, pilot or additional terrain
observation ran in the packaging job. The Linux job passed 368 Python
tests and twelve native sanitizer suites. Windows passed all five packaging
tests, including the three that require Windows. Ordinary CI routing was
restored. The download expires January 19, 2027.

| File | SHA-256 |
| --- | --- |
| Cairn-HD620-Check.zip | `c7e228d15ee05f92f1f5a231ddc9e08b233bfefea14313b4e917276dd075daef` |
| Player/Cairn.exe | `e9ba4b04bfe7215840d988e205b69437beee95525e28a2a59ce72132bf9f5ed3` |
| Player/Cairn.pck | `50d2b330bc36a2b3abc435d304ee2581e11caecbc26fdcb86bc745d7e6710395` |
| Run-Cairn-Check.cmd | `07d441076ff0e40c785af642bff6070f5faa51033e32c66710be25feea69725c` |

CI `50673577599` withheld its package when the fixture compared literal
path strings. Windows supplied both an 8.3 alias and a long name for the
same directory. The launcher derives the absolute path from its location.
The corrected fixture checks the four arguments and report option, writes
through the supplied path and verifies the destination directory by identity.
The tests cover delayed GUI exit, empty files, partial results, previous
outputs, spaces, punctuation, non-ASCII paths and an unsupported equals sign.
Windows PowerShell compresses only the fresh report directory after exit.
The game can leave title controls visible under its diagnostic panel. No
interaction with them is needed.

## Reproduce the saved review

Run `python tools/qa/hd620_report.py /path/to/Cairn-Report.zip`. Preserve the
original before any manual review. The reader checks one fixed directory,
release and PCK digests, embedded build, application intervals, full-height
movement, all three operation ledgers, edit outcomes and report finalization.
It retains every interval over 33,333 µs, nearest-rank raw percentiles and
the game's own reasons. An incomplete run is evidence to examine separately.
Never infer a passing zero from a missing metric or remove an unexplained miss.

A negative control using all 10,440 frame rows of the original headless
Windows release correctly returned `target_unverified`. The original
full-height code marks the experiment as unqualified even on a real display.
Check hardware, actual window, geometry, workload, worker count, AC power
and driver, then evaluate the [performance contract](../PERFORMANCE.md).
No single diagnostic establishes normal gameplay, physical presentation,
deferred renderer costs or shipping overhead. M1 remains blocked.

## Target review

**December 20, 2026. Received and verified privately. M1 remains blocked.**
The reported executable, PCK, build, renderer, actual window, hardware and
worker count match. The independent reader reproduced fixed work, motion,
reload, all edit outcomes, coverage, phase accounting and final drain. The
application intervals met the heavy deadline, including edit settlement.
Measured resource peaks were within their limits. This forensic run cannot
establish normal gameplay, displayed frame pacing, driver allocations,
retention or incremental shipping cost.

Initial preparation repeatedly exceeded the individual upload limit. The
same payload size behaved differently during travel. Exceedances also
occurred in frames with only one upload, so limiting uploads to one per
frame cannot guarantee the operation budget. Travel retained upload and
completed-task application failures, and retirement retained a surface
removal failure. All three phases violated the cumulative terrain time
limit. Payload guards held. No raw measurements or report identities are
published. No repeat of this candidate is requested.

The [reader](../tools/qa/hd620_report.py) now separates the number of rows
containing an overrun from bounds on the number of calls exceeding the
limit. Multiple operations can occupy one native frame. Only rows with
one upload enter the size-specific comparison. These clocks cannot isolate
driver stalls, CPU demand or scheduling delays.

## Upload size decision

**December 21, 2026. Reject the 512-triangle split before a player build.**
The [offline check](../tests/native/test_upload_screen.cpp) counts exposed
cube faces using the full-height generator and neighbouring voxels. It
reconstructs indexed quad streams with the production remapper at both caps.
One material serves both cube types. Each split becomes one surface in
the region's mesh. The pinned Godot Compatibility path tests the instance
box against the camera planes and submits each surviving surface for the
colour pass. See `RendererSceneCull::InstanceBounds` in
`servers/rendering/renderer_scene_cull.h` and the surface loop in
`drivers/gles3/rasterizer_scene_gles3.cpp` at the [locked revision](../build/dependencies.lock.json).

| Fixed H2 geometry | 1,024 triangles | 512 triangles |
| --- | ---: | ---: |
| Largest batch input | 140 KiB | 70 KiB |
| Preparation uploads | 659 | 1,157 |
| Terrain colour draws projected at tick 1,220 | 229 | 404 |

The prepared 96 m viewers at X = 10 and 42 reproduce the
[recorded baseline](M1_PREPARATION_FAILED_PREFIX_REVIEW.md#what-the-direct-preparation-owners-establish)
of 659 uploads and 73,972,640 bytes. Both caps retain all 528,376 triangles
and identical total input bytes. Loaded surfaces and visible draws differ.

For the draw check, use only the base viewer on the +X leg at
`(10 + 6.5 × 1220 / 60, 65.65, 10)`, with pitch −0.18 radians, 75° vertical
field of view, 16:9 aspect and 96 m far plane. Tight bounds of 73 nonempty
meshes pass all six plane tests, accounting for 184,968 triangles. Omitting
the isolated edits at Y = 70 cannot remove faces from the base terrain,
whose highest occupied voxel is Y = 67. Terrain alone would exceed the
[400-draw heavy scene limit](../PERFORMANCE.md#4-geometry-and-active-work-envelope)
before the interface or actors.

This is a draw projection. No split player ran and its timing is unknown.
The change would leave the separate data application and cleanup failures
unaddressed. Keep the current cap, all original failures and every budget.

## Original experiment proposal

Test whether smaller uploads reduce the duration of synchronous work
without sacrificing geometry, increasing the draw budget or delaying edits.
Use an opt-in 512-triangle batch alongside the current 1,024-triangle
default. This is a hypothesis. Identical payloads varied across phases,
and small uploads also exceeded the limit.

1. Start at the indexed split in `CairnMesher::build`. Preserve material
   order, triangle indices, winding, tangents, AO, UV seams and revision
   ownership. Exercise exact boundaries, remainder batches, dense fixtures
   and multiple materials. Check the pinned engine's surface limit before
   staging the variant. Reject any geometry loss, unsafe count or extra
   unbounded allocation.
2. Compare equal work under the same 32³, one-worker directional profile.
   Preserve the render radius, fog, visual content, admission and byte
   guards. Measure extra surface count, draws, total and peak upload time,
   retirement, queues, loading, coverage, edits and all phase failures.
   Keep the previous mesh visible until the complete replacement is ready.
3. Verify the implementation with native controls and matching cloud
   binaries before any target comparison. Require a release player and
   retained evidence for both settings. Reject a regression or a hidden
   failure. Headless timing cannot select the rendered winner.

Keep the existing assignment consumed. Never use a clean comparison to
erase earlier failures or turn a diagnostic into a shipping-cost verdict.
