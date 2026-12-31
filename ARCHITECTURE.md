# Architecture

Design baseline: 2026-09-05; gameplay-state requirements clarified 2026-09-26; streaming policy settled 2026-12-21; world height, biomes and mesher changed 2026-12-22; moving liquids, falling blocks, light, items and crafting added 2026-12-23; survival and creatures 2026-12-24. Status: implementation specification; [docs/M1_RESULT.md](docs/M1_RESULT.md) and [docs/NEXT_TASK.md](docs/NEXT_TASK.md) record what exists. [GAME_DESIGN.md](GAME_DESIGN.md) owns product scope; [PERFORMANCE.md](PERFORMANCE.md) owns budgets; [TESTING.md](TESTING.md) owns evidence requirements.

## 1. Engine decision

Use **Godot 4.x, Compatibility renderer, Zylann Voxel Tools as a compiled engine module**, plus a small project-owned C++ module for world rules and integration. Use typed GDScript for menus, presentation and orchestration. Do not use C# or ship a managed runtime.

The candidate baseline is the published **Godot 4.7.2 + Voxel Tools 1.7** pairing, observed on 2026-09-05. This is a candidate to compile and qualify in M0, not a claim that this project has tested it. Resolve the corresponding exact Godot source revision and Voxel Tools `v1.7` revision to full commit SHAs before the first engine build; retain those values in `build/dependencies.lock.json`. Never synthesize a full SHA from the short hash shown in a release title. [Upstream release](https://github.com/Zylann/godot_voxel/releases/tag/v1.7).

The module edition has a longer development history; upstream describes the extension edition as less tested. A module export requires custom export templates containing the same modules as the editor. A stock template cannot provide the native voxel classes. This is why the cloud pipeline builds the editor and both Windows templates together. [Voxel Tools editions and exports](https://voxel-tools.readthedocs.io/en/latest/getting_the_module/).

Compatibility uses the OpenGL rendering path. No gameplay feature may depend on RenderingDevice, compute shaders or Forward+. The initial Windows driver path is native OpenGL; ANGLE is a separately qualified Compatibility fallback only if the actual laptop requires it. [Godot renderers](https://docs.godotengine.org/en/stable/tutorials/rendering/renderers.html).

| Alternative | Decision and reconsideration trigger |
| --- | --- |
| Voxel Tools GDExtension | Reconsider if it passes the same correctness/HD 620 tests and materially reduces build maintenance; convenience alone does not justify switching |
| Project-owned native mesher inside the module | Add if profiling proves stock meshing or upload granularity prevents the required budgets |
| Entirely custom C++ voxel engine under Godot | Last resort after a bounded comparison demonstrates that the module cannot meet a critical gate; preserve world and gameplay interfaces |
| Scripted voxel engine or one node per block | Rejected: inappropriate data representation and hot-loop overhead for this target |
| Smooth SDF / Transvoxel terrain | Outside the block-based product; no benefit sufficient to justify its different geometry and collision costs |

An engine replacement requires a written benchmark comparison, save-format compatibility plan and successful Windows ZIP export. Do not maintain two production backends speculatively.

## 2. Repository and ownership

Place the six design documents at the repository root. The proposed implementation layout is:

| Path | Responsibility |
| --- | --- |
| `game/project.godot`, `game/export_presets.cfg` | Project configuration and checked-in export presets |
| `game/scenes/`, `game/ui/`, `game/scripts/` | Scene composition, interface and high-level orchestration |
| `game/art/`, `tools/art/` | Original pictures and shaders, and the scripts that draw the pictures: a file for each family of blocks in `blocks/` and for each kind of creature in `creatures/`. `art.py` finds, redraws and previews them; see [docs/ART.md](docs/ART.md) |
| `native/sandbox_world/core/` | Engine-independent generation, commands, persistence model and bounded algorithms |
| `native/sandbox_world/godot/` | Godot registration, Voxel Tools adapters and render integration |
| `native/sandbox_world/config.py`, `SCsub` | Custom Godot module build integration |
| `tests/native/`, `tests/integration/`, `tests/fixtures/` | Executable correctness tests and reference data |
| `benchmarks/scenarios/`, `benchmarks/baselines/` | Versioned workloads and evidence references |
| `build/dependencies.lock.json`, `build/config/` | Exact source/toolchain pins and target build options |
| `build/patches/godot/`, `build/patches/voxel/` | Minimal, reviewable downstream patches when required |
| `tools/ci/` | Idempotent setup, build, test, export, package and verification commands |
| `.github/workflows/` | Cloud CI, cached engine builds, candidate artifacts and releases |

Generated engine sources, `.godot` import caches, object files, templates and packages are build outputs. They are not hand-maintained game source. All native gameplay changes are included in the engine cache key; a gameplay module change must not accidentally reuse an old executable.

Stage upstream Voxel Tools at `engine-src/modules/voxel`, and the project module at `engine-src/modules/sandbox_world`. Declare the module dependency explicitly and test both editor and template registrations. Upstream requires the `voxel` directory name for its module build. [Module build instructions](https://voxel-tools.readthedocs.io/en/latest/development/).

## 3. Runtime boundaries

| Component | Owns | Must not own |
| --- | --- | --- |
| `WorldSession` | World identity, seed/version, lifecycle, authoritative simulation tick | Per-voxel script loops |
| `WorldBackend` | Bounded terrain access, edit admission, snapshots and readiness | Inventory UI or recipe presentation |
| `TerrainAdapter` | Voxel Tools terrain/viewers, mesher integration and native callbacks | A second competing world database |
| `WorldGenerator` | Pure coordinate-based voxel generation | Scene tree, clocks or shared mutable RNG |
| `WorldCommands` | Ordered, validated game-state changes and transaction payloads | Rendering as the source of truth |
| `WorldStore` | Durable transactions, chunk snapshots, migrations and recovery | Main-thread disk waits |
| `SimulationScheduler` | Active entities, fluids, growth and bounded job admission | Unbounded world scans |
| `Diagnostics` | Frame timings, memory, queues, scenario reports and build identity | Automatic uploads of player data |

Proposed application interfaces include `request_region`, `query_readiness`, `try_read_voxel`, `submit_edit`, `poll_completions`, `request_save_barrier` and `get_stats`. These names are project interfaces to implement, not claimed upstream methods. A read reports **ready / missing / out of bounds / error** separately; missing is never interpreted as air.

Use one authoritative voxel store in memory through the terrain backend. Workers may hold bounded immutable snapshots. Do not mirror the whole active world in GDScript dictionaries, nodes or another permanent native array.

## 4. Spatial representation

One voxel is one metre. World coordinates use signed integers; persistence keys include the world identity and integer chunk coordinates. Use mathematical floor division for negative coordinates: voxel -1 maps to chunk -1, local coordinate 15 for a 16-voxel chunk. Casting toward zero is incorrect.

The 1.0 overworld is X/Z [-8192, 8192), Y [-64, 320), with the sea's surface at 63. The Nether and the End have the same width and Y [0, 128). Physics/render transforms use the standard single-precision engine build within those bounds. Do not enable double-precision builds or claim unlimited coordinates. Generation uses sufficiently wide integer intermediates so coordinate hashing cannot overflow signed arithmetic.

| Representation | Baseline |
| --- | --- |
| Data chunk | 16 × 16 × 16 voxels |
| Render chunk | 32 × 32 × 32 voxels, comprising 2 × 2 × 2 data chunks |
| Block type | Unsigned 16-bit ID; zero reserved for air; IDs never silently recycled |
| State | One byte for bounded orientation/variant state where needed |
| Light | Not stored. 16 levels each of sunlight and lamplight, worked out whenever a region is meshed; see section 7 |
| Stateful block metadata | Sparse, versioned records for containers, workstations and plants |
| Mesh neighbourhood | 16 blocks on every side: light reaches 15 of them, faces and corners need one |

Voxel Tools documents 16³ storage chunks and a choice of 16 or 32 for render block size. Larger render blocks trade fewer draw calls for more expensive edits. Arbitrary render block sizes are not assumed. [VoxelTerrain API](https://voxel-tools.readthedocs.io/en/latest/api/VoxelTerrain/).

Empty and uniform channels remain compressed. Unused channels allocate no dense payload. A fully materialized 16³ chunk at four bytes per voxel has 16 KiB of channel payload; metadata, neighbourhood copies, meshes and allocator overhead are separate budgets.

The usual render distance is 96 m, or six chunks, and the player can choose 4 to 24. Request terrain 16 m beyond it, with a one-block data halo for meshing. One viewer covers both. Measure the actual request, including vertical extent and padding. A simple cube bound of 19³ data chunks is 6,859 chunks, or about 107.2 MiB of four-byte payload, before overhead; the resident cap at six chunks is 8,192 chunks. Do not allocate full-height columns on each horizontal request.

Do not assume `view_distance_vertical_ratio` trims `VoxelTerrain`: its documented support is restricted to a `VoxelLodTerrain` mode. Any anisotropic loading policy for this backend needs explicit native support. [VoxelViewer API](https://voxel-tools.readthedocs.io/en/latest/api/VoxelViewer/).

## 5. Deterministic generation

Define generated voxel content as `G(seed, generator_version, content_hash, integer_position)`. The same inputs produce identical block/state data on Windows and Linux, independent of traversal order, thread count, cancellation or cache history. Visual particles and full physics replay are not promised to be cross-platform deterministic.

Implement a fixed, versioned integer hash/PRNG with explicit unsigned wraparound. Use integer or fixed-point lattice noise for terrain decisions, specified rounding and serialized parameters. Do not let compiler-specific floating-point thresholds decide block IDs. Native generator graphs/noise libraries can be benchmarked, but they do not satisfy cross-platform determinism until golden output tests establish it.

Generation passes:

1. Derive coarse regional climate, landform height and surface classification from coordinates.
2. Fill uniform air/solid runs before evaluating detail.
3. Evaluate cave/detail noise only within relevant altitude ranges.
4. Place resources using feature-specific seeds, independent of incidental RNG call order.
5. Enumerate feature anchors in neighbouring macro cells that can intersect this chunk. Clip their contributions locally; resolve overlaps using stable feature priority and ID.
6. Apply saved edits and state after base generation. A restored edit is never overwritten by a late generator result.

As built (generator version 9), the code is in `native/sandbox_world/core/`:

| File | What it decides |
| --- | --- |
| `noise.h` | Hashes and smooth noise in two and three dimensions, integers only |
| `blocks.h` | Every block: name, shape, what colours it, pictures, how hard it is and which tool it needs |
| `biomes.h` | Every biome of Java Edition 1.19 with its colours, the five climate fields, and the tables that turn a climate into a biome |
| `squares.h` | The height and roughness of the land by the same climate, where caves and ravines run, and what grows there |
| `overworld.h` | Fills boxes of blocks from it: ground cover, powder snow, plants, and the search for places |
| `caves.h` | Halls and ponds, the biomes of caves and what grows in them |
| `ores.h` | Veins of ore, lumps of other rock and great veins, with the numbers of Java Edition 1.19 |
| `features.h` | Trees, giant mushrooms, bamboo, cacti, sugar cane, boulders and ice spikes |
| `structures.h` | Where people have built something, and how that is set into the land |
| `canvas.h`, `pieces.h` | Drawings of buildings, turning them, and what a structure consists of |
| `villages.h`, `houses.h` | Villages: their streets, lots and people; their houses in five styles |
| `ruins.h`, `mineshafts.h` | Temples, igloos, huts, wells, ships, ruined portals and rooms with a cage; mines |
| `mazes.h`, `strongholds.h`, `fortresses.h` | How rooms are joined to a maze, and the rooms of strongholds and of the fortresses in the Nether |
| `cities.h` | The towers, bridges and ships of the End, and how they are joined |
| `loot.h` | What lies in the chests there |
| `nether.h`, `the_end.h` | The other two worlds |
| `world.h` | One interface to all three, and the checksum that Linux and Windows compare |

The overworld works in squares of 16 × 16 columns. Climate and the noise behind lumps and overhangs are worked out on a coarse grid and blended. A square holds its heights, biomes, caves and features, and boxes of blocks are cut from it. It never depends on which box asked first. Features that reach into a box come from the squares around it, always in the same order; where two meet, wood wins over leaves and leaves over vines. The terrain worker and the main thread each keep their own recent squares, so neither waits for the other. A cave or ravine that would break through next to water is left closed there, the ground around a pond is levelled, and no tunnel cuts into it. That dates from before water could flow. It is still right: nothing in new land has to run before the player touches it.

**Ores** lie as in Java Edition 1.19. `OVERWORLD_LODES` and `NETHER_LODES` hold what its data files say about each kind of vein: how many there are in a square, at which heights, how large they are, in which biomes, and how many of their blocks are missing next to the open air. A vein is a string of balls along a slanting line. Which cells it fills is worked out once, for 16 heights in one number, and kept for the squares worked on lately (`VeinCache`, 13 MB for 32 × 32 squares), because a piece of land needs the veins of nine squares. Small veins are measured in 1/1024 of a block: a quarter of all veins of size 4 have no block at all, and a coarser measure would halve the emeralds. Great veins are where two fields are both near zero, and a third one says how rich they are; the noise is spread exactly like that of Java Edition. `test_ores.cpp` compares shapes and amounts with a simulation of Java Edition's rules, height by height, and all of this makes a column of land a third slower to build (0.55 ms instead of 0.40 in the cloud).

**Structures** come last. Where they may begin follows Java Edition: `SPREADS` divides the land into fields of so many squares, with one place in each, and then the biome and the land there decide. Mines begin in one square of 250. The drawings are our own and are made by code, not stored: a `Canvas` is a box of blocks with its door to the south, and a `Piece` is a drawing that was turned and put somewhere. `Structures` keeps the latest plans, so that every box finds the same one. A plan looks at the land, never at blocks, and levels the ground of a village by a few blocks. `Setter` then works out every cell from the plan and the natural land alone, because the result must not depend on how the world is cut into boxes. It also sees to it that no room is cut next to water, that nothing is left hanging without its wall, floor or ceiling, and that houses in slopes stand on foundations. Trees that would stand in a building are left out, and of two buildings that meet only the one whose kind comes first is there. If any of the land below was made before there were such buildings, the whole building is left out. `test_structures.cpp` builds 75 of them and looks for all of this.

**Strongholds and fortresses** are mazes: a room is put down, then others at its exits, with Java Edition's odds, as long as they meet nothing (`Maze`). Strongholds lie in Java Edition's rings, 128 of them in endless land and 16 to 18 within the borders of ours. Every one has the hall of the portal, and its plan is only used if that hall lies in new land. Fortresses follow the fields of the Nether. Plants, vines and pools that a fortress would cut through are left out as a whole, again from the plan and the natural land alone. Some stone bricks of a stronghold are blocks of their own that look and are called the same, with a silverfish in them.

**End cities** (`City`) grow from a hall on the ground. Every storey of a tower is the same drawing as the one below, turned once to the right, so the stairs wind up along its walls and leave two sides free for doors. From some of those a bridge leads to a new tower that stands on nothing, if there is room for both; otherwise there is no door. One of the towers is the treasury, and beside not quite half of the cities lies a ship. A city stands where Java Edition's fields put it, or up to 32 blocks beside, because our End has less land. If anything of its land has been seen before there were cities, it is not built at all, for a tower cut in half would be worse than none.

**Land of earlier versions.** The file says for every square which version of the generator has made it. Since version 6 the land itself has stayed the same, so a square of version 6 or later is worked out again when its neighbours need it (`SAME_LAND_SINCE`), and trees and buildings go on from it without a seam. Each kind of building knows since when there have been any (`SINCE_RUINS`, `SINCE_MAZES`, `SINCE_CITIES`), and stays out of squares that are older. Whoever changes the land itself has to raise `SAME_LAND_SINCE` too; older squares then only tell their biomes and heights, and everything ends at them.

**A chest that nobody has opened** is a block of its own, one for each kind of place and each side it can face, and looks like any other. What is in it follows from the seed and its place (`fill_chest()` in `loot.h`, with the odds of Java Edition). Whoever opens, breaks or bursts it turns it into an ordinary chest and takes over what it holds, in the same step. So the file has nothing to remember about it.

To add a structure: a kind at the end of `StructureKind`, a line in `SPREADS` and `STRUCTURE_NAMES`, the version that begins with it as another `SINCE_`, where it may begin in `may_begin()`, and a function that plans it. To add a biome: give it a line in `CAIRN_BIOMES`, a place in the tables of `BiomePicker`, its ground in `skin_block`, its trees in `growth_of` and its plants in `small_plant`. Caves have `cave_climate` and `dress_hollow` instead, and the other two worlds `nether_biome` and `end_biome`. To add a block: a line at the end of `CAIRN_BLOCKS`, a picture in the file of its family in `tools/art/blocks/`, a word of its name in `materials.gd` unless it sounds like stone, what it leaves in `harvest()` if that is not itself, and recipes. **Forms:** since the portals, everything that comes in several forms (the four ways stairs can lead, both halves of a door, open and shut) has one line in the list for each of them, one after the other and under the same name. `FORMS` finds out from the names which belong together: `first_form()` is what one carries, `form_of()` counts from it, and the macros above the list say what each form means. To add another thing to carry: a line at the end of `CAIRN_THINGS` in `items.h` and a picture in `tools/art/draw_items.py`. Then run `python3 tools/art/art.py all`, which redraws every sheet in the right order. Hearts, loaves, bubbles, flames and ice come from `draw_gauges.py`.

Spawn selection is a bounded deterministic search with a safe fallback. Validate essential resources, standing clearance and access to a refuge-sized area. Generation must not recursively load neighbouring chunks or read live scene state.

Saved worlds keep every column that was ever loaded, with the generator version that made it. Any change of what the generator builds, however small, needs a new `GENERATOR_VERSION` in `world.h` in the same commit as the new `REFERENCE_FINGERPRINT`. Land that was seen before stays as it was, and where old and new land meet there can be a step, as in Java Edition.

## 6. Streaming, scheduling and edits

The primary lifecycle is: absent → requested → loading/generating → data ready → mesh pending → render ready → eviction candidate. Dirty data is a separate persistence condition. Every request/result carries world-session epoch, coordinate, revision and cancellation token. Reopening a world or reusing a coordinate cannot accept an old result from another session.

Priority order is: safe player movement and nearby edits; visible missing terrain; imminent direction of travel; nearby active simulation; remaining prefetch; distant maintenance. Persistence has reserved admission so sustained streaming cannot indefinitely postpone a save.

Use the Voxel Tools pool for terrain CPU work, with **one terrain worker on the 2C/4T target initially**. Add one disk worker that mostly waits for I/O. Schedule compression and other CPU-heavy work under the same total concurrency budget. Account for Godot's own worker/render/audio threads; four logical CPUs are not four spare cores. A second terrain worker is an experiment requiring sustained target measurements.

Voxel Tools exposes thread-count controls and a main-thread task time budget. These controls help admission but do not interrupt an expensive mesh upload already in progress. [Thread and main-thread budget documentation](https://voxel-tools.readthedocs.io/en/latest/performance/).

| Queue | Initial maximum | Saturation response |
| --- | --- | --- |
| Admitted terrain CPU work | 64 jobs, including active jobs | Drop stale prefetch requests; retain a compact desired-region description |
| Completed CPU mesh payloads | 16 payloads and 32 MiB, whichever binds first | Stop new distant meshing until uploads drain |
| Changed blocks that are not in the file yet | 262,144 blocks | Refuse further changes; the player reads why saving fails |
| Lighting work | No queue of its own | A region whose light may have changed waits once in the queue of meshes, behind the player's own changes |
| Blocks that are about to run, fall or come loose | 100,000, and 200 falling at a time; 128 things are done per frame | What does not fit is dropped, or waits its turn if it falls. A liquid goes on when something beside it changes or its land is loaded again |
| Heaps of things that lie around | 1,024 in each of the three worlds | The oldest disappears, as all do after five minutes |
| Pieces that fly off blocks | 256 | The oldest disappear. They are only for the eye |

These are project requirements. They are not all stock Voxel Tools settings. M1 must instrument the pinned implementation, identify which internal queues bypass admission, and add minimal native hooks where needed. An unbounded internal queue behind a capped public queue fails this design.

Keep safety data resident around the player, independent of whether a GPU mesh exists. Movement checks a swept readiness volume. If necessary data is missing, halt movement at the last safe boundary and prioritize recovery. Ordinary 6.5 m/s traversal must not routinely hit that boundary; the streaming benchmark checks throughput as well as fps. Teleports and world loads use an explicit loading state until their safety region is ready.

As built, one viewer asks for terrain 16 m beyond the point where fog and the camera's far plane end the view. Those 16 m are the time terrain has to arrive before it can be seen, about 2.5 seconds at 6.5 m/s. At six chunks about 512 render regions and 5,500 data blocks are resident; at 24 chunks, 8,100 and 70,000, most of them air or plain stone. Play starts, and a journey ends, once 128 m around the player are ready; the view then widens to the chosen distance as terrain arrives. A raised render distance is followed the same way, so no gap shows. Data blocks are requested nearest first. Render regions are meshed in this order: those the player just changed, those where water, sand or light has changed, then missing ones from the nearest outwards. Every region touched by a change is meant to appear in the next frame, all at once, so that no hole shows at a border. Behind the loading screen more work is admitted at once.

Limits on terrain work pace it and never stop it. Every frame may finish at least one upload and one release however long they take, and no counter or error state may suspend terrain updates. Going over a limit is counted and reported.

Edits are validated commands: reach, inventory, collision, bounds, readiness and complexity admission. A successful command assigns a revision, changes voxel/inventory state consistently, marks affected border meshes and lighting, and queues its persistence payload. Coalesce repeated edits to the same chunk. Main-thread reads/edits must not wait behind a long worker-held spatial lock; use short snapshots, retry/try-lock paths or narrowly scoped native adaptation where required.

Never discard unsaved state during eviction. Once its complete transaction is durably journalled, in-memory chunk data may be evicted even if snapshot compaction is pending. Reload reconstructs the snapshot plus all later committed records. Bound mesh destruction as well as creation; releasing hundreds of buffers at once is not free.

## 7. Meshing, rendering and lighting

Terrain uses `VoxelTerrain` with hidden-face removal and frustum culling. Since 2026-12-22 the project builds its own meshes in `core/block_mesh.h`: cubes, water and lava with sloping surfaces, crossed plants, flat covers, vines, torches and cacti. Each corner carries a picture, the colour of its biome, a shade from the direction of the face and the blocks around the corner, and its sunlight and lamplight. `CairnMesher` still derives from the stock `VoxelMesherBlocky`, but takes only its way from the blocks to a mesh from there. The stock mesher could not colour blocks by biome or draw water, and left surfaces to be split afterwards. Stairs, fences, doors and the like are drawn from the same boxes that bodies bump into (`boxes_of()` in `core/touch.h`), each with the part of its picture that lies there. A face is left out where `closed_faces()` of the block beside it covers all of it. Equal faces are not merged yet, except on open water in even light.

**Things** outside the terrain use the same corners, pictures and light. `CairnMesher.make_item` makes the mesh of something to carry: many blocks look like themselves, and everything else is cut out of its picture, one pixel thick. The same mesh lies on the ground and in the player's hand. All copies of a kind are drawn in one go, as a `MultiMesh` whose buffer the native code fills. **It needs colours, all white:** without them the Compatibility renderer draws it black. Cracks are the faces of the block itself, drawn once more with one of ten pictures. One layered texture holds the pictures of all blocks and then those of all other things.

**Creatures** are put together from boxes, 16 pixels to a block, that hang on one another (`core/figures.h`). The boxes of all creatures, their flames and the arrows that fly are one `MultiMesh` and so one draw call. Each box brings its place and the number of its part, and the shader finds that part's picture on one sheet. How they walk, nod, draw a bow, tumble or swell follows from a few numbers that each creature keeps, so nothing is animated by hand.

Keep the terrain material families few: opaque, cutout, water, lava and the film of portals. The core block set includes stairs/slabs and bounded water/lava/falling-block behaviour; collision shapes, orientation and fluid/light state must remain data-driven with no node per voxel. Empty surfaces create no draw calls. Prefer opaque geometry for leaves and small plants where it remains attractive; keep cutout coverage bounded. Use minimal unlit shaders over one layered texture, no normal maps or real-time shadows on the target preset, and linear/distance fog. Use ordinary frustum/backface/hidden-face culling first; dynamic occluder baking is not part of the initial implementation.

**Light** follows the rules of Java Edition: two kinds with levels from 0 to 15, sunlight that falls straight down from the sky without getting weaker, and lamplight from blocks that shine. From cell to cell both lose one, or more in what is not quite clear. Half blocks and stairs close whole sides of their cells: no light gets through those, and their own cell is as bright as what it opens to.

| File | What it does |
| --- | --- |
| `core/light.h` | How much each block takes away and gives, and the light in a cube of 64³ blocks |
| `core/skyline.h` | From which height up the sky is open over each column of blocks |
| `game/art/light.gdshaderinc` | What light looks like at this hour, and how the distance fades into the air |
| `game/scripts/sky.gd` | The hours of the day, the dome, sun, moon and stars |

Light is never stored. It follows from the blocks within 15 steps and from the skyline, so whoever draws a region works it out anew, together with the faces. That way there can be no seams, nothing has to be taken back when a lamp goes, and the file does not know about it. The skyline of a square is found when its first cube is loaded: from the generator alone if nobody changed anything there, otherwise from the blocks in the file. Later changes keep it up to date.

After a change that matters to light, all regions within 15 blocks, and along the column if the sky now reaches farther down or less far, are put into the queue of meshes. Each of them compares what it would be made from with what the screen shows, and keeps its mesh if that is the same. A corner has the mean of the four cells around it, as in Java Edition's smooth lighting. Night falls in the shader: only the colour of full sunlight changes, and no mesh.

In caves the distance is black, outside it has the colour of the sky. Which of the two a surface fades into depends on the sunlight on it and around the eyes, so that a cave's mouth shows the day outside. Regions deep underground are not drawn beyond 124 m; the dome is black wherever one of those would be seen through the ground.

If geometry cost makes whole frames late, introduce a native greedy cube-face path. Merge only faces with identical material, orientation, transparency class, tiling semantics and compatible light/AO values. Keep non-cube models on their bounded model path. A large atlas quad needs tile-local repeating coordinates with correct filtering; stretching a single tile across the quad is a visual bug. Test seams and lighting before accepting the optimization.

An upload budget is both time- and byte-limited. A per-frame deadline cannot preempt a driver call. Measure worst-case individual uploads; split oversized work into bounded spatial payloads or revise the mesher before they enter the render thread. If the selected stock backend cannot enforce that policy, the native integration is incomplete. Keep the previous mesh until replacement is ready; revision checks prevent stale replacement. Also measure deferred driver work at frame end.

Arbitrary checkerboard constructions can overwhelm any practical geometry budget. Define and enforce a local exposed-face limit before admitting edits, using the same rules in both game modes. Initial limits are in PERFORMANCE.md. `CairnWorld.try_edit` counts the faces an edit would leave in every region it touches and refuses it with a clear message if one would pass the limit; never silently delete existing geometry. The supported envelope is tested, and out-of-envelope stress must fail gracefully.

## 8. Collision and simulation

Disable classic terrain collision generation. Nothing maintains triangle-mesh colliders: bodies are boxes that slide along the boxes of blocks. Until 2026-12-26 the player used `VoxelBoxMover` and the engine's voxel raycast, which know one box for each block. Stairs and fences need several, and which ones depends on what stands beside them. So the player now moves by the same code as creatures and things: `slide_and_step()` in `core/touch.h`, called through `CairnWorld.move_body()`, and `CairnWorld.look()` finds what the crosshair meets. Whoever walks on the ground steps up 0.6 blocks. `Vector3` has few digits far from the middle of the world, so the player keeps a gap of a millimetre to everything.

Use a 60 Hz fixed player/movement tick with presentation interpolation. The rest of the world, creatures included, moves 20 times a second as in Java Edition, and growth is scheduled work. Do not catch up unlimited missed ticks in one frame. A bounded catch-up cap reports overload; it cannot hide a performance failure by slowing the simulation clock.

**What blocks do by themselves** is in `core/physics.h`, by Java Edition's rules and its 20 ticks a second: water and lava run, look for the way down, dry up and turn each other into rock; sand and gravel fall; plants, vines and torches come loose without their hold. Nothing happens to blocks that were left alone. A change makes a block and the six around it think again a few ticks later, and what they do then is the next change, through the same door as the player's own. So nothing ever scans the world. Falling blocks are no part of the ground until they land, and the file keeps them with the player. It also keeps the cubes of 16³ blocks in which a liquid still had something to do when they were unloaded or the world was saved. There it goes on later. Everywhere else liquids stay exactly as they are, as in Java Edition, even if a nearer way down has opened meanwhile.

**What the player carries** goes by numbers. A block has the same number as in the world, and everything else counts from 4,096. All forms of a block (the sides a furnace can face, the halves of a wide chest) are one item, `item_of()`. A stack is an item, how many of it, and how often a tool was used; in GDScript that is a `Vector3i`.

| File | What it decides |
| --- | --- |
| `core/items.h` | All things that are no blocks, stacks, tools; how long a block takes with what is in the hand; what it leaves |
| `core/recipes.h` | Recipes for the grids, what a furnace makes of something, what burns and for how long |
| `core/drops.h`, `core/chips.h` | What lies around, and the pieces that fly off a block |
| `core/touch.h` | The room a block takes up, for the player, the crosshair, things and pieces alike; what joins what; how bodies slide along it and step up |
| `core/building.h` | Which form a block takes where somebody puts it, and what happens when they open it |
| `core/survival.h` | What a body touches; food; health, hunger, breath, fire and cold, and what every danger costs |
| `core/growing.h` | Fields: when crops grow, when tilled soil dries out or is trodden down, and when a bush bears new berries |
| `core/combat.h` | How soon an arm recovers, what a blow costs, critical hits and sweeps, bows, shields, armour, difficulty |
| `core/creatures.h` | All creatures: how they move, what they have in mind, what hurts them and what they leave |
| `core/paths.h`, `core/rays.h` | How they find a way, and what is in the way of an eye, a blow or an arrow |
| `core/herds.h` | Who comes, who goes, and who sleeps while the player is far away |
| `core/shots.h`, `core/blast.h` | Arrows, eggs, snowballs, pearls, the fire of blazes, the sparks of city guards and eyes of ender; what a burst tears apart and whom it hurts |
| `core/figures.h` | What creatures look like, and how they are drawn |
| `core/noises.h` | What can be heard of the world, and what hums around the player |
| `core/portals.h` | Which frames of obsidian count, and where a new portal comes out; the ring of frames that leads into the End, where one arrives there, the way back, and the gates to the outer islands |
| `game/scripts/bag.gd`, `store.gd` | What the player carries; what is in a chest, or in a furnace and its fire |
| `game/scripts/bag_screen.gd` | Everything that opens with slots, with the rules of the mouse and the recipe book |
| `game/scripts/things.gd`, `hand.gd` | Shows what lies around, and what the player holds or their bare arm |
| `game/scripts/survival.gd`, `veil.gd` | Tells the rules of survival what the player does, and eats; shows flames, ice, darkness and red over the view |
| `game/scripts/fight.gd` | The player's arm, bow, shield and armour, what they hit, and what hits them |
| `game/scripts/rest.gd` | Beds: sleeping, and where the player comes back to |
| `game/scripts/portals.gd` | Flint and steel, eyes of ender, and going through portals |
| `game/scripts/fields.gd` | Hoes, shovels and bone meal |
| `game/scripts/ears.gd`, `materials.gd` | When something is to be heard, and what each block sounds like |
| `game/scripts/sounds.gd` | The voices that play it, volume and captions |

**What houses are built from** follows Java Edition in `core/building.h`: where stairs lead, which half a slab takes, where a door has its hinge. What a piece of fence reaches out to and how stairs go around a corner is never stored; it follows from the blocks beside them each time (`arms_of()`, `quarters_of()`). `bears()` says on which of its sides a block carries something else, `is_tall()` what nobody jumps over. Both halves of a door change in the same step, and one of them alone falls out. To add another kind of stairs, slab, wall or door: a line in the list of the macro that makes them (`CAIRN_STONES`, `CAIRN_WALLS`, …) would shift all numbers after it, so give it lines of its own at the end of `CAIRN_BLOCKS`, with the same macros.

**What lies around** belongs to `CairnWorld` and moves with the same 20 ticks a second as falling sand: things fall, slide, float on water and drift with it, join others of their kind, burn in lava and disappear after five minutes. Where nothing is loaded they wait and do not get older. What a block leaves appears in the same moment as the block goes, so every handover to the file has either the one or the other. The same holds between bag, chest and ground.

**What keeps the player alive** is in `core/survival.h`, by Java Edition's rules and its 20 ticks a second. Every step of the player asks `CairnWorld.feel()` once what the body touches: water, lava, fire, magma, cacti, thorns, vines, powder snow, a block around the eyes, the void. The answer is a set of bits. `CairnLife.tick()` gets them 20 times a second and does the rest: damage with its pause after every hit, breath, burning, cold, hunger and healing. A fall is counted in `survival.gd` and ends in `CairnLife.land()`. To add a danger: a bit in `Feeling` if it is something one touches, a line in `tick()`, an entry at the end of `Harm` (its numbers are saved with a dead player), what the player reads in `CAUSES` of `explore_hud.gd`, and a line in `_harm_checks()`.

How the land slows somebody down works in both kinds of worlds: bushes, powder snow, lava, and climbing on vines. Everything else needs `survival.on`. Survival worlds have it for good. In creative worlds the pause screen switches it.

**Dying** closes what is open, turns everything the player carried into heaps on the ground and marks the player as dead, all within one step, so the next handover to the file has all of it. The dead stay where they are, also in a world that is opened again, until the player comes back at the starting place of the overworld. `find_footing()` looks for firm ground there, whatever has been built or dug in the meantime. Whoever has used a bed comes back beside that instead, as long as it is there and has room around it.

**Portals** are blocks whose film needs its frame, or more of itself, on every side; otherwise it shatters by the rules in `physics.h`. The world remembers where they are, so nobody has to search the land for them: a list for each of the three worlds is saved with the player. Whoever stands in one goes through the usual loading screen. Then `portals.gd` checks that the portal at the other end is still there, takes the next one if it is not, or lets `find_site()` look for solid ground within 16 blocks and builds one. The list, the new blocks and the player's new place reach the file in one step, and a player who quits on the way goes on when the world is opened again.

**The End** has a portal of another kind: a film that lies flat and takes along whoever touches it. The platform on which one arrives, on the coast of the island, is made anew each time. The way back, the same ring of frames in the middle of the island, is not part of the generated land: `raise_way_back()` sets it up as soon as somebody comes near, unless it is there already, so it also appears in worlds from before there was one. Where a player has built something, it moves aside. Coming out of the End works like coming back after death, beside the bed or where the world began. Eight gates to the outer islands stand around it and are set up in the same way (`raise_gate()`). Where each of them leads follows from the seed alone (`World::far_gate()`): to the first level ground on its side that is far enough out and not in a city. So nothing has to be saved about them but whether the player is on the way through one.

**Ender chests** are only doors to one store that belongs to the player (`vault` in `explore.gd`) and is saved with them.

**Creatures** belong to `CairnWorld` as well. `core/creatures.h` keeps them in one list, 256 at most in a world, and each of them feels, thinks and moves once in a tick by Java Edition's rules: cows, pigs, sheep, hens, zombies, skeletons, spiders, cave spiders, silverfish, villagers, and four that have their part from Java Edition and their looks from us: ender walkers, blazes, charred skeletons and city guards. One monster, the smoulder, is our own, a walking heap of stones with embers inside that swells up beside the player and bursts. No creature is a scene node. Looking for a way costs most, so one search looks at 300 cells at most, and once 300 have been looked at in a tick nobody begins another. Whoever has waited longest is first.

**Who is there** follows Java Edition too (`core/herds.h`), in a smaller circle, because fewer creatures fit into a frame here. There monsters appear within 128 blocks of the player, 70 at most. Here it is between 24 and 72 blocks, and 20 at most, which makes it just as likely to meet one. New land gets its herds of animals once, square by square, also in worlds from before there were any. The people and animals of a village move in with the first herds of their square. A cage is noted when its land is loaded, and lets monsters out by the rules of Java Edition while somebody is within 16 blocks and it is dark. In a fortress of the Nether its own guards take the place of whoever else would come there. The guards of End cities move in like villagers, count for no limit, and are the only monsters that stay for good (`is_rooted()`). More than 88 blocks away the other monsters are gone, and animals sleep until the player is within 72 blocks again. For that every area of 64 × 64 blocks knows its sleepers, and which of its 16 squares have had their herds.

**Villagers** have a home, a place beside a bed. By day they stroll within 26 blocks of it, and from evening on they go there and stay. They open doors on their way and shut them behind them (`dwell()`). Monsters leave them alone. There are no trades yet.

**Fields** are looked at as in Java Edition, where three blocks in every cube of 4,096 get a chance in each tick. Here every plant waits for its own next chance, which comes just as often, so nothing searches the land. Crops, tilled soil and bushes are noted when their land is loaded or when somebody plants them. How long one has waited already is not saved, because it says nothing about when its next chance comes.

**Blows** go through `CairnWorld.strike()`, and whatever hits the player comes back in a list from `take_attacks()`. How strong either is stands in `core/combat.h`. A burst first hurts everybody around, then takes the blocks away through the usual door, and tells the game which chests and furnaces were among them (`take_ruins()`), so that what was in them falls out in the same step.

**To add a creature:** a line at the end of `Species` and `SPECIES` (the numbers are saved), its habits in `graze()` or `hunt()`, what it leaves in `loot()`, where it lives in `herds.h`, its boxes in `figures.h` with a drawing for each in `tools/art/creatures/`, its voice in `VOICES` of `ears.gd`, and its checks in `test_creatures.cpp`. A new way to hurt the player is an entry at the end of `Harm`, and a line in `CAUSES`.

**Fire and trees.** The existing physics heap schedules spread and decay on changed cells.
A burning cell gets at most one successful spread per attempt. Only selected fuels can be consumed.
A severed branch wakes leaves reachable through six face steps. Before a leaf drops, a second
search checks for a surviving log. Both searches visit at most 377 cells. An unloaded edge defers
decay. Player-placed foliage uses separate persistent block IDs sharing the ordinary items and art.
Saplings use the field scheduler. A mature sapling plans a tree with the generator's feature builder,
checks obstructions, bodies and available journal space, then writes the footprint under a spatial
lock. Only one tree can succeed per natural growth tick.

**Animals and trading.** Courtship uses the existing path budget and a line of sight check.
Births are queued until after the active creature loop and count against its population cap.
Villagers select a price list from their saved coat. The trading screen tries the payment and
reward on a copy of the slots. It asks the live villager to validate range and stock before
applying the exchange in the same main-thread call. Only active daylight advances restocking.

**Weather.** A separate seeded clock runs in simulation time. The lighting skyline gains a
sparse layer for glass, lightning rods and closed trapdoors. Both weather rendering and the simulation use the
higher of those two boundaries, leaving direct sunlight unchanged. One MultiMesh draws up to 225 streaks or flakes
around the camera. Cached roofs refresh every 0.2 seconds or after moving more than two blocks.
A shader varies fall speed, phase and position by column. Storms dim daylight and allow sleep.
A separate random stream samples a nearby column every 0.1 seconds during precipitation or
every 0.55 seconds otherwise. Natural snow reaches four eighths of a block. Block light of
12 or higher removes a layer. Storms sample a strike within 32 blocks on each horizontal axis,
search cached columns out to a radius of 16 for an exposed rod and use one endpoint for
the bolt, sound delay, injury and ignition of TNT. Roof checks apply to each victim.

**Boats and TNT.** A save holds up to 64 single-seat boats. Loaded boats near the player
use voxel collision for the hull and rider separately. Each dimension has up to 128 lit fuses.
Removing the TNT block must succeed before the fuse starts. Unloaded charges wait. At most
one charge detonates per tick. A blast can light another charge with a shorter fuse.

**Sounds** come about in two places. What the world does by itself, the rules in `core/` note down (`Noises`): a creature groans, is hurt or sets a foot down, an arrow sticks, lava meets water. `CairnWorld.take_noises()` hands the notes over in every tick. What the player does calls `ears.gd` directly. That script knows when Java Edition plays something, how loud and how high, and `sounds.gd` plays it: it picks a variant, varies the pitch, and gives it one of 12 voices for sounds that come from somewhere or 6 for those right at the player. If all are in use, the one that matters least makes room, and never a warning such as the hiss of a smoulder. With what hums all the time (water, lava, fire, the air of the Nether, being under water) that makes 24 voices at most. Water, lava and fire hum from the middle of what there is within 12 blocks: `Murmurs` looks at a fifth of them in every tick, and does not see still water at all. Something with a loudness of 1 fades out evenly over 16 blocks, and something louder over so many times more. The files are in `game/sound`, all equally loud, and `ABOUT` in `sounds.gd` mixes them. All of them are synthesised by `tools/sound`; see [docs/SOUND.md](docs/SOUND.md).

**Chests and furnaces** are blocks whose contents lie in a table by their place (`stores` in `explore_world.gd`). A furnace burns only while its place is loaded, and is looked at only while it has something to do. To show its fire it changes its own block through the usual door, which also lights up the place around it.

Maximum counts, sensing radii and path-search expansions stay explicit. There is no navigation mesh that an edit would have to update: a way is found from the blocks as they are. Growth/workstation catch-up is a bounded arithmetic update, not one iteration per missed tick.

## 9. Persistence and recovery

A world is one SQLite file, `worlds/<name>/world.cairn` in the game's data folder, with its backups beside it. It lies outside the game's own folder, so a new build finds it again.

| File | What it does |
| --- | --- |
| `native/sandbox_world/godot/cairn_save.*` | Reads and writes the file, on a thread of its own |
| `native/sandbox_world/core/saved_column.h` | The bytes of one column of blocks |
| `native/sandbox_world/core/changes.h`, `edit_store.h` | Changed blocks that the file does not have yet |
| `game/scripts/worlds.gd` | Folders, seeds, backups, deleting |
| `game/scripts/world_menu.gd` | The pages of the menu |

**What is kept.** Every column of 16 × 16 blocks that was ever loaded, from bottom to top, as Java Edition keeps them. A later version of the generator therefore only shapes land that nobody has seen. Beside its blocks a column keeps what the generator knew about it: biomes, the height of the land and the kind of its caves. It takes about 4 KB in the file, which makes 16 MB per square kilometre of the overworld. Until version 5 of the generator it was 9 MB, because the rock held far fewer veins.

| Table | Contents |
| --- | --- |
| `world` | Name and value: the world's name, seed, whether it is for survival or creative, when it was made and last played, all generator versions that shaped it, the last build that wrote it, and the player as JSON: which world, place, view, flying, falling and how far already, health, hunger, breath, fire and cold, where they died last, where their bed is, the 36 slots, armour and the other hand, the time of day, the difficulty, blocks on their way down, where liquids are still running, and what lies around, which creatures are awake and which arrows, pearls and eyes are flying or stuck in each of the three worlds, where its portals are, and what is in the ender chests |
| `columns` | Id (which world, z, x), the generator version that made it, one bit for every cube of 16³ the player changed, and the blocks: a palette for each cube, packed cells, zstd, with length and checksum |
| `stores` | Id (which world, y, z, x) and what is in the chest or furnace there: JSON, zstd, with length and checksum. Empty ones are not listed |
| `creatures` | Id (which world, z, x) of an area of 64 × 64 blocks, which of its 16 squares have had their first herds, and who sleeps there: JSON, zstd, with length and checksum |

**One transaction.** About a second after a change, and every 15 seconds otherwise, the game hands over all changed blocks, the state of the player, the contents of every chest and furnace that has changed and every area where somebody fell asleep or woke up, all of the same moment. They reach the file together or not at all, so nothing can be lost or doubled on its way between the land, the ground, the bag and a chest. The journal (WAL with `synchronous=FULL`) is on the disk before a handover counts as written. No block is mined without its item in the same transaction, and that has to stay so: whatever comes later and belongs together goes into this same handover, never into a file of its own.

**Nobody waits.** `CairnSave::write` only swaps two containers. The thread then changes the columns and writes them. Columns the terrain worker built for the first time are queued; the thread builds them once more as a whole and writes them in groups of 32, and rests as long as it worked, so that it takes half of one core at most. Until changed blocks have arrived in the file they stay in memory, and the generator lays them over what it reads. At most 262,144 may wait; then further changes are refused.

**When something goes wrong**

- The file cannot be written (full disk, no permission, another program holds on to it): the player reads why on the screen, and the game keeps trying. On leaving, only the player can decide to give up.
- A piece is damaged: its checksum shows it, it is built anew, and the player is told.
- The file as a whole is damaged: it is refused with the advice to go back to a backup.
- The world is already open in another window, or a newer version of Cairn has played it: it is refused and stays as it is.

**Backups.** On opening a world that was played since the last one, at most about once a day, the thread first writes a compact copy (`VACUUM INTO`, renamed when complete). Three are kept. Going back to one turns the present state into a backup too. Deleting a world moves its folder to the recycle bin.

**Versions.** `CairnSave::FORMAT` numbers the file format, `GENERATOR_VERSION` the generator. Numbers of blocks, things and biomes and the bytes of a column are fixed by checksums in `test_saved_column.cpp`; add new ones at the end. Raise the format for anything an older game could not read or would throw away, such as a new field about the player. Every later version reads all earlier formats; `tests/fixtures/` holds a world of each, and `save_check.py` opens them. A world of an earlier format gets a backup before anything new is written into it. Format 2 (2026-12-23) brought running liquids, torches and cobblestone, and the time of day. Format 3 followed on the same day with items, stacks, things that lie around, and the table `stores`. Whoever carried more in an older world than 36 slots hold keeps it: the rest moves up as slots become free. Format 4 (2026-12-24) says whether a world is for survival, and keeps health, hunger and the like. Worlds from before are creative. Berries that were carried as blocks turn into the things they are now. Format 5 (2026-12-25) brought creatures and the table for the sleeping ones, armour, the other hand, beds, difficulty, and being sick or poisoned. Older worlds are on Normal, and their land gets its first herds when the player is there again. Format 6 (2026-12-26) brought portals, and the list of where they are. Format 7 (the same day) brought stairs, slabs, doors and everything else that houses are built from. Format 8 (the same day) brought chests that nobody has opened, crops, cages, villagers with their homes, and what a golden apple does. Format 9 (the same day) brought the frames and films of the End's portals, blocks with silverfish, nether wart, ender chests and what is in them, withering, and pearls and eyes on their way. Format 10 (the same day) brought city guards, their shells, floating, and the way through a gate. Format 11 (2026-12-29) appends saplings and persistent leaves, stores the weather clock and its random state, and remembers unsettled cells per dimension. Old single-dimension motion belongs to the active world. Active and sleeping creature rows can end with a nested array for courtship, cooldown and trade stock, after any home coordinates. Missing fields start clear and fully stocked.

Format 12 (2026-12-30) appends snow depths, lightning rods, TNT, coloured glass, boats and
the spyglass. Snow depth lives in the column. Active fuses travel with each dimension's
motion record. The session snapshot keeps boat positions, orientation, seat occupancy and
two extra weather random states. Older worlds start with no boats or fuses. Generator 9 stays unchanged.

Crops that are not loaded pause, as furnaces do, and the age of dropped items never follows the system clock. The core reference is a behaviour contract, not compatibility with Minecraft's saves or protocol.

A portable mode that keeps worlds beside the executable is still to come.

## 10. Automated cloud build and ZIP delivery

Everything in this section runs in Codex Cloud or GitHub Actions. The six-document package does not contain an implemented workflow; M0 implements and executes this contract.

`build/dependencies.lock.json` must pin full Godot/Voxel commits, project module source hash, patch hashes, compiler/toolchain version, Windows SDK, Python/SCons versions, dependency archive digests, SQLite revision and build flags. GitHub Actions references use full action SHAs. Resolve pins from verified upstream sources; do not use `latest` or a moving branch as a production dependency. Hosted runner images can change, so record the resolved image/tool versions and fail or deliberately refresh the lock when required tools no longer match.

Use a concrete Windows hosted image initially, such as `windows-2022`, with a selected MSVC toolset. Probe availability at M0 and pin the actual toolchain identity. All setup is automated on that runner. Build three x64 targets from exactly the same source bundle: editor, `template_debug`, `template_release`. A Linux editor with the same modules supports Codex Cloud integration work; it is built/cached by a separate Linux job when needed.

Initial build choices: Compatibility/OpenGL enabled, Vulkan and D3D12 disabled, non-.NET, standard precision, release optimization, no architecture-native instruction requirement. Keep LTO off for the bootstrap because full-engine linking can exceed modest runner memory; enable a measured compatible form only after cold builds pass. Prefer a static runtime; otherwise package every legally redistributable non-system DLL and audit transitive imports. No local VC runtime installation is allowed. Qualify the actual laptop's Windows build and installed graphics driver; the hardware specification alone does not establish those versions. [Windows compilation and templates](https://docs.godotengine.org/en/stable/engine_details/development/compiling/compiling_for_windows.html).

The proposed command shape below is **a cloud implementation template, not an executed build**. M0 checks options against the pinned source and supplies dependency flags required by that revision. It rejects unknown options rather than assuming a successful-looking command configured the build correctly.

```powershell
# Run from the staged engine source directory on the cloud Windows runner.
scons platform=windows arch=x86_64 target=editor vulkan=no d3d12=no opengl3=yes lto=none -j2
scons platform=windows arch=x86_64 target=template_debug vulkan=no d3d12=no opengl3=yes lto=none -j2
scons platform=windows arch=x86_64 target=template_release vulkan=no d3d12=no opengl3=yes lto=none -j2
```

The wrapper checks every exit code, inventories output filenames, checks native class registration and stages the results under stable paths. Do not guess that custom binaries have the official template names. Cache only verified bundles under a key that includes **all** source, toolchain, target and configuration inputs. A cache miss automatically builds; it never requires someone to prepare a workstation. Do not restore executables using broad partial cache keys.

Check in the `Windows Portable` export preset with x86_64 architecture, non-embedded PCK and explicit custom debug/release template paths. Set `renderer/rendering_method="gl_compatibility"` under the project's rendering settings. After import, export with the custom editor; the release template alone cannot perform editor imports. [Godot command-line export](https://docs.godotengine.org/en/stable/tutorials/editor/command_line_tutorial.html).

```powershell
# tools/ci/export_windows.ps1 resolves these absolute paths in the runner.
& $EditorPath --headless --path $GamePath --import
if ($LASTEXITCODE -ne 0) { throw 'Import failed' }
& $EditorPath --headless --path $GamePath --export-release 'Windows Portable' $OutputExe
if ($LASTEXITCODE -ne 0) { throw 'Export failed' }
```

The export wrapper creates the output directory first, validates expected files, copies notices/build metadata, audits dependencies, and packages a **Windows distribution ZIP**. `--export-pack` by itself is not a portable Windows game.

| Workflow | Triggers | Required result |
| --- | --- | --- |
| `ci.yml` | Pull request, push | Static/content checks, native tests, matching-editor import and headless integration |
| `engine.yml` | Reusable call on cache miss or native/dependency change | Verified matching editor and export templates; Linux cloud editor as applicable |
| `windows-build.yml` | Every code-bearing PR/push and manual dispatch | Release export, clean extraction, headless Windows self-test, complete ZIP + diagnostics |
| `release.yml` | Authorized version tag | Rerun required gates, attach exact verified ZIP/checksum/build manifest to a GitHub release |
| `cold-build.yml` | Weekly and dependency changes | Clean-cache source-to-ZIP proof with recorded duration and runner image |

Give ordinary jobs read-only repository permissions. Upload candidate artifacts without publishing source or changing repository visibility. The release job alone receives the scoped permission needed for its intended release. PR code never receives release secrets. Pin/check downloads and keep credentials out of packages.

The ZIP root contains `Cairn.exe`, `Cairn.pck`, `BUILD_INFO.json`, `README.txt`, `LICENSES/`, plus any audited runtime files. Symbols belong in a separate diagnostic artifact. The published checksum is calculated after packaging; release attachment uses those same bytes. No installer, editor, Python, Godot download or online bootstrap is included in the player's launch path.

GitHub-hosted machines can validate builds and logic, but their hardware is not this laptop. Their results cannot certify HD 620 frame pacing. [GitHub-hosted runner reference](https://docs.github.com/en/actions/reference/runners/github-hosted-runners). The actual executable's automatic performance check supplies that evidence; without it, label target performance **unverified**.

## 11. Principal risks and decision gates

| Risk | Resolution required before expansion |
| --- | --- |
| OpenGL upload/deletion stalls | Settled in M1: work is split and paced, and the whole frame decides. Recheck with the in-game performance check as content grows |
| CPU oversubscription/thermal throttling | M1 chose one worker; a sustained target run remains for M7 |
| Geometry explosion | Mesh splitting and an edit limit are in place; add greedy meshing if whole-frame results need it |
| Module build drift or missing runtime dependency | M0 clean-cache build, matching classes and DLL audit |
| Inconsistent saves between systems | One transaction for blocks, player, chests and furnaces, checked by ending the game while it saves (`tools/ci/save_check.py`) |
| False determinism | M2 Windows/Linux golden hashes under reordered and cancelled requests |
| Missing light/queue hooks in upstream API | Settled: the project's own mesher works out light, and patches order the queues |

Changing an engine pin, save format, generation rule or certified profile invalidates the relevant evidence. Record the decision and rerun its gate before claiming it is resolved.
