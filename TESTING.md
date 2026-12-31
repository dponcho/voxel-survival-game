# Testing and build verification

Design baseline: 2026-09-05; Java core requirements revised 2026-09-26; performance checking revised 2026-12-21. Status: required test plan. Section 3 lists the automated checks that exist today.

## 1. Evidence levels

| Level | Execution environment | Establishes | Does not establish |
| --- | --- | --- | --- |
| Static/native | Codex Cloud and GitHub Actions | Data validity, algorithm properties, supported compiler behaviour | Rendered appearance or laptop fps |
| Engine integration | Matching custom Linux/Windows editor or export, headless | Module availability, imports, world logic, save/reload and process lifecycle | Real GPU rendering correctness/performance |
| Render smoke | Cloud software-GL environment where available | Shaders load, expected objects appear, screenshots lack gross failures | HD 620 driver behaviour or speed |
| Portable artifact | Extracted Windows ZIP in Actions | Packaging, headless launch and dependency audit | Absence of all preinstalled runtime dependencies on a player's machine |
| Target execution | Same downloaded game running on the i7-7600U/HD 620 | Actual driver launch, frame pacing, memory and thermal performance | Every imaginable background task or future world |

The target check is built into the game and runs itself. The user downloads, extracts and launches the same executable used for play; no local test runner, profiler, compiler, scripts or self-hosted Actions agent is required. All development and formal test implementation remain in the cloud. If even running the game's diagnostic mode is outside the available feedback, target performance stays unverified.

## 2. Cloud gates by change type

| Change | Required checks |
| --- | --- |
| Documentation only | Links, internal consistency, explicit status/assumptions; no redundant game test run |
| UI/gameplay scripts | Matching-editor import/parse, affected integration test, Windows export and self-test |
| Native world/mesher/scheduler | Native unit/property tests, affected integration/stress tests, rebuilt custom templates and export; relevant target scenarios before acceptance |
| Generation/content IDs | Cross-platform golden hashes, seed/structure cases, progression/content validation, old-world compatibility |
| Persistence/inventory/crafting | Transaction invariants, replay, crash injection, disk-error cases, old-save fixtures |
| Engine/dependency/renderer change | Clean-cache build, full native/integration suite, package audit, render smoke and full target qualification |
| Release candidate | All mandatory checks, full progression run, soak, exact-build target evidence and package digest |

Measure cloud algorithm benchmarks as regression signals. Use normalized work counts and repeated timings on the same runner class; do not treat a noisy shared runner as an absolute hardware oracle. Flag a reproducible >10% algorithm regression for investigation, but a small percentage change does not excuse an absolute target failure.

## 3. Meaningful native tests

Automated checks today:

| Check | Where it runs | What it covers |
| --- | --- | --- |
| `tests/native/*.cpp` | Linux, with address and undefined-behaviour sanitizers. Every file is picked up automatically | All three worlds are unchanged, and the same however they are cut into pieces; every built biome exists and can be entered; every kind of vein has the shape, the amount and the heights that a simulation of Java Edition's rules gives, and great veins are the same however the land is cut; water has a bed and banks and plants have ground; natural land stays below the detail limit; features hold together and leave room to walk; the Nether can be crossed on foot and the End's island is whole; faces, shades, light and pictures of all block shapes; light against a slow and simple version of itself, and the open sky against the blocks; how far liquids run, what they turn into, what falls and what comes loose; how things that lie around fall, slide, float, join and disappear; how long every kind of block takes with every tool, and what it leaves; every danger, food and effort with its numbers, and how long bushes take for new berries; all recipes, wherever they lie in the grid, and that everything can be had without ever getting something for nothing; how strong every weapon hits after how long, what armour and difficulty leave of it, and being sick or poisoned; how creatures walk, climb, swim, hunt, shoot, flee, burn and burst, and what they leave; who comes where and when, who sleeps and who wakes; how often creatures say something, where their steps, cries and arrows are heard, and where water and lava hum; that the pictures of their parts fit; edit storage; the bytes of a saved column and the numbers of blocks, things and biomes never change; loading order and range; work pacing never stalls; which frames of obsidian make a portal, when its film shatters, and that a new one always comes out on firm ground; that the last eye opens the way into the End, whichever frame it goes into, where one arrives there, and that the way back stands on the ground; which form everything that houses are built from takes wherever it is put, what joins what, how stairs go around corners, walking over all of it and bumping into it, what the crosshair meets, what doors and torches hold on to, and that the picture of every form fits its boxes; every kind of structure in three worlds: the same however the land is cut, nothing in or around it without a hold, no water or lava that would run, doors one can walk to, room for all who live there, and something in every chest; strongholds and fortresses in which nearly every room can be reached on foot, with all twelve frames; End cities in which every room of every tower and the ship can be, with their treasure and guards, and no region so dense that nobody could build there; land of an earlier version, from which villages go on without a seam, beside which nothing stands that it did not know, and which no city touches; how long crops take, what they need and who treads them down; that people go home at night and shut their doors, how monsters come out of a cage, and what a golden apple does; how ender walkers, blazes, charred skeletons and silverfish live and fight, who guards a fortress, and where pearls and eyes of ender come down; how city guards open, shut, stay and move away, how their sparks find a way around a wall and go out, that all of them are there once however often the player leaves, and that every gate of the End stands on the ground and leads to land far out on its side |
| `--self-test` | Editor, both players, and two offline extractions | Native classes, build identity, one terrain worker, the same worlds as on Linux, writable data folder, all sounds in the package |
| `--explore-check` | Editor and both players | Real sessions through the menu, mouse and keyboard: loading, aiming, holding to mine, placing, bridging and building upwards, cutting a tree, walking, sprinting and flying, swimming and climbing out, a flower that loses its ground, water let out of a basin and dammed up again, water at rest that is the same after its land was unloaded, and water that goes on where it was interrupted, lava meeting it, a falling pillar of sand, day and night, a torch that lights up the regions beside its own and leaves no trace when it is gone, a dark hut and the sun through a hole in its roof, no sky shining through the ground, travelling to biomes and to the other two worlds and back, to coordinates on the ground, in the air and inside rock, falling out of the End, a drop that pops out and flies to the player, throwing things, cracks, tools that are slower and faster, wear out and break, every line of the table of dangers in [JAVA_CORE_REFERENCE.md](docs/JAVA_CORE_REFERENCE.md#implemented-so-far) with what it costs in the real world, digging free, climbing, freezing, starving and healing, eating with the button held, picking and planting berries, a survival world without flight and travel, dying with the bag open, leaving while dead and in the middle of a fall, coming back on firm ground where somebody has poured lava, dying in the other two worlds, animals that walk, flee, eat, get shorn, dyed and milked, every kind of blow with what it costs and how it wears the weapon, critical hits, sweeps, blows out of a sprint and those of a tired arm, monsters that find the player and hit, shoot and burst, armour, shield, bow and what is in the other hand, sleeping, being woken, coming back beside a bed, beds that burst, that every block and creature has its sound and every sound its use, what is heard while digging, walking, swimming, fighting, falling and eating and from where, never more than 24 voices, captions, sliders and silence during a pause, a day and a night in which creatures come by themselves, every click and drag in the bag, some thousand clicks at random in all screens with slots after which nothing is missing or doubled, crafting by hand, at a table and with the recipe book, a furnace that smelts, runs out of fuel and goes on where it was in a world that is opened again, single and wide chests, buckets, changing the render distance without a gap showing, an over-detailed region; creating a world, leaving it and coming back to the same place, hour, bag, chests and blocks in all three worlds; refusing files that are damaged, from a newer version or not Cairn's; backups, going back to one, deleting a world; lighting a portal, going through it to the Nether and back, and coming out of a new one when the old one is gone; slabs, stairs, a door, a fence with a gate, a ladder with a trapdoor above it and lying trunks, all put down with the mouse, then opened, walked over and climbed; a field that is tilled, sown, fed, reaped and trodden down; an old chest that is opened once and broken once, webs, golden hearts, a cage in the dark; a village with its people and a mine, both reached from the travel page; eyes of ender that fly towards a stronghold, twelve frames that get their eyes by hand, the End, the way back and home; a pearl thrown on open ground and at a wall; two ender chests with the same in them; a silverfish out of a stone, a look into the eyes of an ender walker, a ball of fire, and withering; a spark that hits, floating at the right speed, milk against it, and a spark put out by hand; an End city with its treasure, and a gate to the outer islands and back |
| `tools/ci/save_check.py` with `--save-check` | Both players | The game moves 600 stones between the world, the ground, the bag and two chests, dies now and then with all it carries, puts a breastplate on and off, lets a dozen sheep fall asleep and wake up, opens thirty-five old chests for the first time, keeps some of the stones in the ender chest, and saves all the time. It is ended by force six times in the middle of that, and another program holds on to its file for a while: no stone, sheep, breastplate or portal is ever lost or doubled, no form of any door or stairs changes, every old chest is either still closed or open with all that belongs in it, and nothing reported as saved is missing. Pieces of the file are damaged: they are built anew, and the player is told. At the end a world of every earlier format in `tests/fixtures/` is opened, and its land and stones must be as they were. `save_check.py fixture <name> <command>` makes such a world; add one whenever the format changes, and play this check by hand after every change of the generator |
| `--performance-check --quick` | Both players | The performance route in short form, at 6 and 24 chunks: moves, edits, no missing terrain, queues drain. Frame times on hosted machines are ignored |

| System | Required cases and invariant |
| --- | --- |
| Coordinates | Floor division/local coordinates at -17, -16, -1, 0, 15, 16 and world limits; reconstruction returns the original coordinate |
| Generation | At least 32 fixed seeds and 1,024 selected chunks; identical canonical block/state hashes on Windows/Linux and repeated runs |
| Request ordering | Sequential, reversed, randomized and concurrent generation; cancellation/restart yields the same final chunks |
| Structures | Anchors on faces/edges/corners and overlapping features; no seams, duplicates or load-order dependence |
| Meshing | Single block, two blocks, solid volume, empty chunk, borders, checkerboard and mixed materials; correct visible faces/winding and bounded output |
| Greedy path, when implemented | Coverage equals a simple reference mesher; no merge across incompatible light/material/AO; tiled UVs remain correct |
| Light | Add/remove emitter, roof opened/closed, chunk unload/reload, boundary propagation; the same as the reference solver |
| Collision | Negative coordinates, seams, crouch clearance, ledges, fast falling, stairs if supported, missing terrain and world boundaries |
| Transactions | Mine/place/craft/drop/collect/death/container transfers preserve item accounting and never apply only one side |
| Scheduling | Queue caps, stale result rejection, epoch reuse, fairness for saves, bounded catch-up and cancellation |
| Persistence | Snapshot plus journal replay equals authoritative state at the same sequence; pruning/migration cannot skip state |
| Content | Unique stable IDs, valid references, finite numeric values, recipe reachability and asset ownership/licences |

Use reference implementations only where they provide an independent oracle. Tests that repeat the production algorithm line-for-line add little confidence. Run sanitizers on the engine-independent native core in Linux CI; enable appropriate assertions in debug integration builds. Release performance tests use release code.

Golden files include format, generator/content hash, seed, coordinates and expected canonical data. Do not hash compressed blobs or unordered container iteration as the determinism oracle. A golden-output change is reviewed as a world-generation change, not automatically accepted to make tests green.

### Prototype 20 coverage

- `test_items.cpp` checks crafting, mixed sand, plank species and dye access. `test_living.cpp`
  covers a busy terrain edit, unloaded falling TNT, the fuse limit and duplicate ignition.
- `_storm_checks` compares shelter, rod attraction, injury, snow depth, melting and chained blasts.
  `_boat_checks` leaves and reopens a world while seated with a lit fuse and stacked snow on shore.
  It checks steering, low bridges, banks, full inventory, retrieving a hull and spyglass zoom.
- `save_check.py` reads all fixtures through format 12. On the target laptop, check the first
  visible bolt, snow settling around a torch, rowing through a narrow channel and zooming while
  looking over water. Watch frame times when several charges go off.

### Prototype 19 coverage

- `test_living.cpp` exercises spreading fire, shelter and field moisture, leaf support at a loading
  boundary, tree footprints and stock limits. `test_creatures.cpp` covers all four breeding pairs,
  food attraction, obstructions and the population cap.
- `_living_checks` in `explore_tests.gd` uses the actual controls to plant, feed and trade, compares
  glass-covered and exposed fires, checks the weather clock, and round-trips animal and villager state.
  The trampling check irrigates its plot so a drying tick cannot mimic a fall.
- `save_check.py` reads fixtures through format 11. On the target machine, check for synchronized
  rain, streaks below solid roofs, light changes in caves, delayed edits during a forest fire and
  the first opening of the trade screen. Compare the usual 720p route in clear weather and a storm.

## 4. Engine integration tests

Create a small headless project route which instantiates native terrain and the project module, pumps the real engine loop, waits on explicit completion conditions and quits with an unambiguous exit code. Fixed sleeps are not readiness checks. Every test has a timeout, useful diagnostics and cleanup limited to its temporary directory.

Cover: create world; generate safe spawn; move and edit across borders; reject invalid/unready edits; save barrier; close; reopen; compare state; load a different world while old tasks are still completing; revisit evicted chunks; and exercise UI/state transitions without an editor session.

Missing data must never become air in collision or mining. Inventory is charged only for accepted placements. A stale meshing result cannot overwrite a newer edit. Reopening the same coordinate in another world cannot reuse an old session's result. These are blocking invariants.

Instantiate every shipping scene and content family through tests or a content-validation scene. Parsing only the main script does not validate all resources. Use warning/error policy appropriate to owned code; retain upstream warnings separately instead of suppressing meaningful project failures.

Review animated presentation in motion over several cycles and during movement,
turns, edits and transitions. Check repetition, synchronized resets, popping,
flicker and input responsiveness as well as still images. Record deliberate
visual compromises with their scope and replacement milestone. An optimization needs a measured benefit and preserved
behaviour, including these motion checks when relevant. No overall test-pass
percentage can override a failed correctness or performance gate.

### Core Java-style behaviour checks

Use [the core reference contract](docs/JAVA_CORE_REFERENCE.md) for movement/sneak ledges, target reach, block hardness/tool drops/durability, stairs/slab collision, 9+27 inventory/armour/offhand, shaped/shapeless 2×2/3×3 crafting and recipe-book assistance. Test furnace input/fuel/output transactions, hunger/saturation/regen, bed obstruction/respawn, death-drop expiry in loaded simulation time, bounded cap saturation without item loss, farming/breeding, local water/lava and falling-block borders. Unloaded crop/furnace work must stay paused. Verify Creative-style flight/instant breaking/catalogue independently of survival consumption.

Compare original rendered block materials, silhouettes, held tools, hotbar/grid and interaction feedback at 720p against the intended reference. Record intentional differences; a matching interface label is not behaviour or visual proof. Automation circuits, enchanting, brewing and boss progression are post-1.0 and are not exit tests for core 1.0.

## 5. Persistence fault injection

`save_check.py` does the most important part of this today; see section 3. It was run by hand with 200 forced ends on 2026-12-22, and it does notice when blocks and player are written in two transactions instead of one. Also tried by hand that day, on Linux: a full disk and files spoiled at random (nothing crashed, the player was told, and saving went on once there was room again), whole sessions under a thread sanitizer, and an old world opened with a generator that builds other land (what had been seen stayed the same to the block). Everything below stays the plan for what the game does not have yet.

Use temporary worlds and a deterministic driver. Inject failure before/after transaction append, commit, snapshot write, pruning watermark, backup and migration. The cloud process controller can terminate the game at declared test hooks; this is never performed against a player's saves.

After restart, assert that all durably acknowledged transactions remain, each mutation is atomic and later undurable work is either entirely present or absent according to committed sequence. Mining must not regenerate a block while retaining its awarded item; crafting and death recovery must not duplicate possessions.

Inject disk-full, write denial, damaged payload checksum, busy database and interrupted backup/migration. Ensure the game does not display “Saved” after a failed barrier. Validate recovery UI and refusal of unsupported future versions. Test competing game processes and verify a world lock prevents a second writer.

Keep fixtures for every supported released save format. Migrate a copy, compare the canonical world/player state and retain the original on failure. Use a consistent database backup mechanism; include WAL behaviour in tests. A killed process is not equivalent to a real power-loss test, so label that limitation and use storage fault simulation for the broader cases.

## 6. Portable Windows artifact checks

For every code-bearing candidate:

1. Export from the exact matching custom editor and template bundle. Record their hashes and module registrations.
2. Verify `Cairn.exe`, `Cairn.pck`, build metadata, notices and required runtime files exist. Confirm PE architecture is x86_64.
3. Audit transitive DLL imports. Compare against the intended Windows system-DLL allowlist; statically link or include approved non-system dependencies. A launch on a runner containing Visual Studio does not prove the VC runtime is bundled.
4. ZIP the distribution, calculate SHA-256, extract into a fresh directory and run the extracted executable's headless self-test with a timeout.
5. Repeat the path checks with spaces, non-ASCII characters and a different working directory. Launch-path resolution must use the executable/project paths, not the shell's current directory.
6. Verify offline operation, absent development tools on the launch path, writable default saves and a clear response when portable-data storage is read-only.
7. Retain the artifact, checksum, test report, build manifest and separate symbols. A release must reuse these exact package bytes.

A standard hosted Windows VM may lack a usable OpenGL context. Headless success remains a logic/package result. If render smoke is unavailable, report it unavailable; do not fall back to claiming headless mode rendered the game. A Linux Mesa/software-GL smoke run is supplemental, with its renderer explicitly recorded.

Ordinary artifacts may expire under repository retention settings. Keep accepted milestone/release packages and their provenance in durable release storage according to repository access settings. Do not make a private project public to obtain different CI limits.

## 7. Built-in performance check

**Performance check** in the main menu plays a fixed two-minute route in the real world at the chosen render distance, with vertical sync off, and gives a plain result. It plays in a world file of its own, so that saving is part of the load, and deletes it afterwards. It sends nothing anywhere. Esc stops it.

| Phase | What happens | Frame limit |
| --- | --- | ---: |
| Warm-up | Ten seconds of walking, not judged | |
| Normal play | One minute of walking at 4.5 m/s, hopping up steps, with 3 block changes per second | 16.667 ms |
| Fast travel | One minute at a constant 6.5 m/s with five changes of direction, two of them full turns, and 4 block changes per second | 33.333 ms |
| Stop | Terrain work must be finished within 5 seconds | |

The route, seed, speeds and edits are fixed in `performance_check.gd`. Movement and edits follow simulation time, so a slow computer cannot do less work and appear faster. A run that gets stuck or makes no edits does not pass.

Creatures come by themselves on this route as anywhere else, animals on the land and monsters in caves, and the report says how many there were. The check plays by day in a creative world, so nobody hunts the player in it. As further systems arrive, add their load to the phase where a player would meet it: rain to fast travel. A later settlement or dense-construction phase is welcome once there is something to build.

## 8. Results and report

[PERFORMANCE.md](PERFORMANCE.md) defines the rule. The check reports:

- **Passed**: frame times, memory and terrain were all within limits.
- **Did not pass**: with the reasons.
- **Please run it once more**: only a few isolated frames were late, or the window lost focus.

Going over a smaller engine target is listed under "worth a look" and does not change the result.

`report.txt` and `report.json` are saved under `performance/` in the game's data folder, with the build, computer, render distance, both phases' frame times, memory, draw calls, missing terrain, edit delays and terrain work. The slowest frames are listed with the second they happened in. The route is always the same, so one that comes back at the same second belongs to the game. Reports hold no user names, paths or world contents. A value of -1 means it could not be measured. A report belongs to the build and render distance named in it. Milestones are judged at six chunks. A debug build or an older commit cannot stand in for a release.

When a phase is added or the route changes, prove once that the check still notices a failure, for example by removing the loading margin and confirming that it reports missing terrain.

## 9. Long-run and adversarial checks

Before M7 completion, run a 30-minute outward journey and a 2-hour automated cloud logic/save soak; perform a sustained target gameplay run to capture thermal/memory behaviour. Reopen worlds five times, retrace edited regions, saturate permitted entities, cancel loading, switch worlds, pause/resume, alt-tab and exercise loss/regain of mouse capture.

Construct a checkerboard volume **beyond** the admitted envelope. Correct behaviour is bounded rejection or a clear overload response, not allocation failure, invisible blocks or a false performance pass. Separately, the densest **permitted** construction must satisfy normal gameplay requirements. Test fluid/light queue saturation and recovery without lost updates.

Pause the application for a long interval, then resume. Do not simulate thousands of catch-up steps in one frame. Quit while saves are pending; terminate the process in a temporary test world; reopen it. Measure actual world-load/save time on cold and warm paths.

## 10. Result policy

Use `passed`, `failed`, `inconclusive` and `not_run`. Include a command/CI run and artifact identity for executed checks. Fix implementation failures before expanding the affected system. Preserve failing seeds and reports as compact regression fixtures where they identify a real bug.

Cloud-only success is reported as **cloud passed; target performance unverified**. Without a target-hardware report, the project may ship a clearly labelled experimental candidate for the user to run, but it must not claim the hard performance requirements are achieved.
