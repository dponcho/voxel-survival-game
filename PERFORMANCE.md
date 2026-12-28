# Performance contract

Design baseline: 2026-09-05; decision rule revised 2026-12-21.

**What decides.** Performance is judged on what a player would notice: whole-frame time, memory and missing terrain. The user chose this rule on 2026-12-21. The smaller engine limits in sections 3 and 4 and the latency goals in section 6 stay in force as targets that pace the work. Going over one is reported as worth a look and never decides a result by itself. The 720p, 60 fps and 30 fps requirements are unchanged. [M1_RESULT.md](docs/M1_RESULT.md) applies the rule to the engine experiment.

## 1. Fixed target and meaning of a pass

| Requirement | Value |
| --- | --- |
| CPU | Intel Core i7-7600U, 2 physical cores / 4 logical threads |
| GPU | Intel HD Graphics 620, shared system memory |
| RAM | 8 GB installed, including OS and graphics needs |
| Platform | Native Windows x64, Godot Compatibility |
| Rendering | 1280 × 720, 100% internal render scale |
| Normal gameplay | 60 fps; application frame deadline 16.667 ms |
| Heavy chunk streaming | At least 30 fps; application frame deadline 33.333 ms |

Normal gameplay includes movement through already prepared and normally streaming terrain, mining, building, inventory use, ordinary combat, day/night transitions and automatic saves. Heavy streaming is the defined virgin-terrain sprint and repeated-turn workload in TESTING.md. Classify phases before a run; a slow frame does not retroactively make ordinary gameplay “heavy.”

For an uncapped workload run, require average fps at or above the target **and** p99 frame time within its deadline **and no game-attributable frame beyond the deadline**. Report p50, p95, p99, p99.9, maximum and every deadline miss. An acceptable average or p99 cannot conceal a failed minimum. The normal budget is stricter than a 30-fps floor: gameplay work must fit its 60-fps deadline.

A run whose only fault is a few isolated late frames is repeated once, because the operating system can cause them; it is not trimmed or passed. If late frames come back in the second run, treat them as the game's and find the cause. When pacing at 60 Hz is measured, count a refresh as missed when an interval passes 1.5 refresh periods. The target screen refreshes every 16.658 ms, so comparing intervals with 16.667 ms only measures timer jitter. A cloud benchmark is never target-hardware certification.

Explicit world-opening, teleport and migration screens are not gameplay phases. Label and time them separately. Streaming at ordinary movement speeds may not be hidden by repeatedly entering loading screens, pausing simulation or reducing speed. A protective stop at genuinely missing terrain prevents a fall but is still a streaming-throughput failure in the standard route.

Missing terrain means a render region within the render distance that has no finished mesh, or a player held back because terrain is not there. Neither may happen on the check's route.

No finite benchmark proves every possible operating-system event or construction will meet a deadline. Release acceptance means the defined supported envelope has passed, with its limits disclosed. The requested targets must not be softened to average-only metrics or hidden resolution reductions.

## 2. HD 620 reference profile

| Setting | Initial reference value |
| --- | --- |
| Render method | `gl_compatibility` |
| Resolution / scale | 1280 × 720 / 1.0 |
| Display pacing | 60-Hz target; uncapped/VSync-off only for workload diagnosis |
| Render distance | Six chunks (96 m). See below for others |
| Distance fog | Over the last fifth of the render distance, opaque where the camera stops drawing. Black in the dark of caves, from 38 to 96 m |
| Loading radius | 16 m beyond the render distance, plus one data block around every meshed region |
| Data / render block | 16³ / 32³, chosen in M1 |
| Terrain CPU workers | One, chosen in M1 |
| Terrain triangle colliders | Disabled; voxel/AABB contact instead |
| Shadows | Disabled |
| Lighting | Sunlight and lamplight are worked out when a mesh is built and kept in its corners. Unshaded materials; no light node per lamp. The hour of the day is one colour in the shader |
| Anti-aliasing | Off initially; no rendering below 720p |
| Post effects | SSAO, glow, SSR, depth of field, motion blur and volumetric effects off |
| Texture policy | 16 px pictures as layers of one texture, nearest filtering, and smaller copies for distant blocks |
| Water | One see-through layer, drawn in squares of 4 × 4 blocks; no reflections or refractions |
| Particles / audio | Pooled and capped |

The reference radius does not shrink during certification. Optional stronger-hardware presets are separate profiles. An emergency profile may sacrifice distance or effects to remain responsive, but its results do not prove this profile passed. Never silently lower 720p, skip gameplay simulation or change fixed tick rates to manufacture a pass.

Voxel Tools provides minimum/ratio/margin thread controls and `voxel/threads/main/time_budget_ms`. The project settings yield one terrain worker, which the startup check verifies. Terrain aims for a twelfth of each frame on the main thread, between 1 and 3 ms, and for 8 ms behind the loading screen. A fixed time per frame would let terrain fall behind just when frames are slow. These controls do not bound one non-preemptible operation. [Voxel Tools performance controls](https://voxel-tools.readthedocs.io/en/latest/performance/).

### Render distance

The user asked for this setting on 2026-12-22, so that faster computers can show more. The player chooses 4 to 24 chunks. The limits in this document are certified on the HD 620 at six chunks. The performance check judges any other distance by the same frame, memory and missing-terrain limits, and names the distance in its report. The triangle, draw-call and resident counts in section 4 apply to six chunks.

The most of eight views in one place, measured in a Linux build of the world of biomes:

| Chunks | Distance | Plains at the start: draw calls, triangles, graphics memory | Middle of a jungle |
| ---: | ---: | ---: | ---: |
| 4 | 64 m | 198, 154,000, 38 MiB | 316, 263,000, 50 MiB |
| 6 | 96 m | 342, 282,000, 57 MiB | 522, 452,000, 85 MiB |
| 8 | 128 m | 487, 409,000, 78 MiB | 694, 607,000, 113 MiB |
| 10 | 160 m | 658, 555,000, 104 MiB | 902, 789,000, 145 MiB |
| 12 | 192 m | 835, 695,000, 132 MiB | 1,167, 1,005,000, 180 MiB |
| 16 | 256 m | 1,221, 981,000, 204 MiB | 1,692, 1,433,000, 262 MiB |
| 24 | 384 m | 2,414, 1,895,000, 409 MiB | 3,109, 2,637,000, 495 MiB |

That is two to four times what the bare hills cost before. On 2026-12-22 the laptop averaged 113 fps in normal play and 95 in fast travel at 12 chunks, with up to 1.06 million triangles in view, 777 MB of memory and no missing terrain. The bare hills had reached 76 fps at 24 chunks with 1.27 million. On 2026-12-23, with light, it averaged 85 fps in normal play and 75 in fast travel at 14 chunks, with 1.2 to 1.28 million triangles in 1,420 to 1,520 draw calls, 937 MB of memory and no missing terrain. In normal play the 99th percentile was 15.9 ms, and 25 of 5,078 frames were late, the slowest with 47.5 ms, so the check asked to be run once more. None was late in fast travel. Two things pay for part of the difference: no light is worked out per pixel any more, and a corner takes 24 bytes instead of 28. The Nether is drawn to 160 m at most, where its fog ends.

On 2026-12-24, with crafting and survival (prototype 10), the laptop averaged 82.6 fps in normal play and 73.6 in fast travel at 14 chunks, with 1.21 and 1.28 million triangles in 1,428 and 1,527 draw calls, 934 MB of memory and no missing terrain. In normal play the 99th percentile was 15.7 ms, and 17 of 4,954 frames were late, one of them with 49.2 ms and the others with less than 20, so the check asked to be run once more. None was late in fast travel. So crafting and survival together cost two to three percent. Earlier that day a run with crafting had shown only 66.8 and 60.2 fps, but its window was maximised to 1920 × 974, which is 1.8 times as many points to draw. The limits in this document are meant for 1280 × 720. Since prototype 10 `report.txt` names the window and says so if it is larger.

What creatures cost there has not been measured yet.

Regions deeper than the ground around them hold nothing but caves. From the surface nobody sees farther than 52 m into one, and in the dark black air ends the view after 96 m. So they are drawn only within 124 m, measured to their middle. A region the player has dug into is always drawn.

Light changed little of this: in nine places at six chunks it added at most 2.3% triangles, most of them for the sky, and 0.6% graphics memory. It costs time where regions are built. On the cloud machine used for development the light of a region takes 0.6 ms on average and 3.0 at worst, as much as its faces, so a new world starts after 0.65 instead of 0.43 seconds at six chunks, and everything within 24 chunks is there after 7.6 instead of 5.2. Frame times stayed the same. With a hundred springs running down at once, a block the player places still shows within 22 ms, because the player's own changes are built first. On the laptop a change shows within 30 to 32 ms in 95 of 100 cases.

If a long render distance is too slow, look at the trees first: they are 60% of what a jungle shows and a third of the plains. Merging equal faces that lie side by side, up to 4 × 4, would leave about 77% of a jungle's faces and 66% of the plains'. Caves near the surface are only about a tenth.

## 3. Frame and worker allocations

All values are **engineering targets**, not measured costs, and they never decide a result by themselves. CPU and GPU stages overlap; adding their times is not a valid estimate of fps. The whole-frame gate remains authoritative.

| Main-thread category | Normal allocation | Heavy allocation |
| --- | ---: | ---: |
| Player contact, input and authoritative commands | 1.2 ms | 1.5 ms |
| Active simulation and scheduler | 0.8 ms | 1.0 ms |
| Terrain upload/apply/destruction | 1.0 ms | 2.0 ms |
| Render culling/submission | 3.0 ms | 4.0 ms |
| Engine, interface, audio bookkeeping | 1.5 ms | 2.0 ms |
| Unallocated main-thread reserve | 2.5 ms | 3.5 ms |
| **Main-thread work target** | **10.0 ms** | **14.0 ms** |
| **GPU work target** | **12.0 ms** | **22.0 ms** |
| **Application deadline** | **16.667 ms** | **33.333 ms** |

Retain reserve for driver behaviour, thermal throttling and unmodelled work. Do not allocate every fraction of the theoretical frame to features before measuring the exported build.

One terrain worker has a target average service utilization below 70% during ordinary travel. Record service time and arrival rate for generation and meshing separately. Sustained queue growth is a failure even when immediate fps remains good. No frame-thread waits on a worker, file flush, large allocation or bulk spatial write lock are allowed in gameplay.

Terrain-work targets:

- Check both elapsed time and admitted bytes before starting more work in a frame. The first upload and the first release always go ahead, so the queues always drain. A region the player just changed may take up to 4 ms of its frame, so that the change shows in the next frame.
- Split mesh uploads at 1,024 triangles, about 60 KiB. Aim for 0.75 ms per operation. Longer ones are counted.
- Aim for 512 KiB of new uploads per frame during play.
- Limit resource destruction using the same main-thread allowance and account for work deferred inside the renderer.
- Do not assume changing a budget property splits a large stock mesh. Missing subdivision/admission hooks are native implementation work.

Pushing work to a thread does not remove its CPU, memory-bandwidth or power cost. The GPU and CPU share both system memory bandwidth and the laptop's power/thermal constraints. Benchmark their sustained combination, not isolated peak throughput.

## 4. Geometry and active-work envelope

| Counter | Normal scenario | Heavy / enforced ceiling |
| --- | ---: | ---: |
| Submitted triangles, all scene passes | 350,000 | 550,000 |
| Draw calls, including actors/interface | 450 | 650 |
| Resident data chunks | Within demand | 8,192 |
| Resident render regions | Within demand | 512 |
| Resident render objects after payload splitting | Within demand | 768 |
| Terrain material families | 4 | 4 |
| Creatures awake in one world | 40 | 256 |
| Heaps of things that lie around in one world | 64 | 1,024 |
| Visible particles | 128 | 256 |
| Simultaneous audio voices | 16 | 24 |
| Cells looked at for ways, per tick of 1/20 s | 300 | 600 |
| Arrows, eggs and snowballs in one world | 16 | 128 |
| Blocks that run, fall or come loose, per frame | 128 | 128 |
| Blocks falling at a time | 200 | 200 |

The first two rows were 250,000 and 250 until trees arrived on 2026-12-22. By then the laptop had shown at longer render distances that it can draw several times as much and still average over 60 fps. The whole-frame limits did not move. They hold on the route of the performance check, which leads through plains, two kinds of forest and a jungle.

Things that lie around cost little: on the cloud machine used for development 256 heaps take 0.23 ms of each frame, for falling, sliding, joining and showing them, and 256 flying pieces hardly add to it. A breaking block takes 0.15 ms for its 64 pieces. Only heaps within 32 m are shown, all of one kind in one draw call. How light it is around a heap is looked up for one heap per frame, because it takes about 0.1 ms. While nothing lies around, none of this takes any time.

Creatures cost about as little. On the same machine a tick with 40 of them, which comes in every third frame, takes 0.13 ms, and showing them 0.12 ms in every frame, all in one draw call. With 100 it is 0.29 and 0.22 ms. In a night on the plains, with everybody after the player, a tick took 0.17 ms in the middle, 0.34 at the 95th percentile and 2.2 at worst, when several looked for long ways at once. A burst takes 0.4 to 0.8 ms, and the regions around it are then built anew like after any other change.

CPU-time budgets override cell/count budgets when a cell is more expensive than expected. Deferred work remains represented by bounded dirty-region state, so reaching a cap neither loses updates nor allocates another unbounded queue.

Creatures are awake within 72 m, and more than 88 m away animals sleep and monsters are gone. At most 20 monsters are awake at a time. On the plains at the start 16 animals were within that circle. Inert stateful blocks update on demand; they are not individual frame callbacks. Limit a mining/placement command to its validated area, and coalesce edit bursts before remeshing.

Initial construction guard: at most **16,384 exposed cube faces per 32³ render region**, plus equivalent measured cost for custom models. Track the aggregate view envelope as well; a local cap alone does not ensure the total triangle/draw budget. Maintain conservative region summaries and check every maximum-radius observation window affected by an edit, not only the player's current view. Start with 280,000 terrain triangles per such window, reserving the remaining normal allowance for actors and other geometry; generated terrain must satisfy the same envelope. Admission predicts affected border regions and draw-resource counts. Refuse an edit that exceeds the supported construction envelope rather than accepting it and omitting geometry. Dense permitted construction must still pass the normal frame gate; heavy allowances cover transient streaming work. If this starting cap is too high, reduce it before certification or improve the mesher; do not silently reinterpret existing worlds.

The project's mesher merges only open water in even light. Merging equal faces of solid blocks is an optimization to implement and test if needed, not a property assumed in these numbers. The densest natural region found in 1,500 random places had 11,000 faces. Of the buildings, the fortresses of the Nether are densest: 14,694 faces in one of 37,328 regions, where all others stay below 12,300. The towers of End cities keep apart for that reason.

## 5. RAM and graphics-memory budgets

GB installed on a spec sheet is not equivalent to available game memory. Use MiB/GiB in reports. Count engine overhead, snapshots, driver resources and staging copies as well as raw voxel data.

| CPU-side tracked allocation | Initial cap |
| --- | ---: |
| Engine, imported assets, UI and audio | 256 MiB |
| Voxel payload and chunk metadata | 192 MiB |
| Retained CPU mesh buffers | 128 MiB |
| Entities, block metadata, simulation | 64 MiB |
| In-flight jobs and temporary buffers | 64 MiB |
| Storage caches and transaction buffers | 64 MiB |
| Native allocator/other reserve | 256 MiB |
| **Tracked CPU total** | **1,024 MiB** |

| Process/resource gate | Normal | Peak including heavy streaming |
| --- | ---: | ---: |
| Process private committed bytes | ≤1.5 GiB | ≤2.0 GiB |
| Process working set | ≤1.25 GiB | ≤1.5 GiB |
| GPU resources attributed to game | ≤256 MiB target | ≤384 MiB ceiling |
| Packaged game ZIP | ≤250 MiB target | ≤500 MiB release ceiling |

Private bytes, working set and GPU/shared-memory counters overlap differently by driver. Report them separately; do not sum working set and private bytes as independent allocations. Track resource payload estimates when exact driver attribution is unavailable and label the estimate. A low voxel payload count alone does not establish a low-RAM game.

The 8,192-chunk cap at 16 KiB dense channel payload is 128 MiB before metadata. Uniform compression should lower ordinary use; the budget must survive non-uniform edited terrain. Queue/payload caps from ARCHITECTURE.md are part of the 64 MiB in-flight allocation, not additional allowances.

A 30-minute outward journey must plateau in RAM as old chunks unload; revisiting regions must not grow duplicate cache entries. After five world open/close cycles, quiescent tracked allocations return within 10% or 32 MiB of their initial baseline, whichever is larger. Investigate process/driver retention separately. No persistent positive growth trend or paging-driven hitching passes solely because a short test stayed below 2 GiB.

## 6. Throughput, latency and persistence

| Requirement | Initial acceptance threshold |
| --- | --- |
| Nearby mine/place visual acknowledgement | p95 ≤100 ms; maximum 200 ms under the defined edit workload |
| Required movement data | Ready ahead of the player's swept path; zero emergency stops on standard benchmark routes |
| Continuous 6.5 m/s virgin-terrain sprint | No unbounded backlog; visual frontier stays behind fog boundary |
| Direction reversal | No stale mesh, collision gap or runaway queue after repeated 180° turns |
| Backlog recovery after movement stops | Return to steady state within 5 seconds in the standard route |
| Durable save batching | Changed blocks reach the file about a second later; further changes are refused once 262,144 blocks are waiting |
| Save and Quit | Target ≤5 seconds for benchmark worlds, with visible progress; no false success on timeout |
| First playable new world | Target ≤20 seconds after launch/import-free startup on the actual drive |
| Existing-world load | Target ≤10 seconds for benchmark worlds |

The save/load/latency thresholds are additional engineering goals. They do not replace the hard gameplay frame requirements. Record the user's drive type and free space when available; the supplied CPU/RAM specification does not identify disk performance. Do not certify only an empty world or a warmed disk cache.

Saving runs on its own thread, which rests as long as it worked. On the cloud machine used for development a new column of 16 × 16 blocks costs it 1.3 ms, mostly for building the column once more. All 2,900 columns within 24 chunks are in the file 8 seconds after a new world was opened. At 11 m/s and 24 chunks about 33 new columns arrive per second. Loading land from the file takes as long as building it. The whole route at 16 chunks on a single processor core had the same frame times with saving as without. The game does not wait for the disk either: with every read slowed to 10 ms and every sync to 120 ms, as on an old hard disk, frames took no longer and no terrain was missing at 11 m/s and 16 chunks, over new land and over saved land. Only opening a world took 2.5 seconds instead of 0.8. None of this was measured on the laptop yet.

## 7. Degradation order and failure handling

First stop admitting distant speculative work. Then cancel stale jobs, coalesce repeated edits, delay cosmetic particles and distant nonessential updates, and drain bounded queues. Keep safety data, save durability and input responsive. Never allocate indefinitely in an attempt to catch up.

If rendering or workload budgets still fail, optimize the identified cost or reduce the supported content envelope through an explicit design change. Do not change resolution, the certified visual radius, gameplay speed or simulation correctness inside a run. A protective pause or reduced-distance emergency mode is labelled as recovery, not a passing performance result.

## 8. Qualification procedure

**Performance check** in the main menu is the measurement. It plays a fixed two-minute route through the real world with real edits and vertical sync off, judges frame time, memory and missing terrain, and lists every target it went over. Run it from the exported release build on AC power with the normal power profile and the game in front. Nothing needs to be installed.

Run it on the target laptop when a milestone changes what a frame costs: terrain, rendering, simulation or saving. M8 needs three passes of the final build, including one after a fresh start and one after sustained play. Keep failed and repeated runs.

Changing the engine/driver path, mesher, worker count, rendering settings, world generator or content envelope makes earlier results history. Work above the whole-frame limits returns to optimization before more content is layered on.
