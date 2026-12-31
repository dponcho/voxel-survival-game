# Roadmap

Design baseline: 2026-09-05; core Java-style product requirements revised 2026-09-26; M1 decided 2026-12-21. This is a sequence, not a calendar. M0 and M1 are done, worlds are saved (M3), structures are what M2 still lacks, and M4 waits only for the laptop's word on creatures. [docs/NEXT_TASK.md](docs/NEXT_TASK.md) says what comes next.

## 1. Delivery rule

Every milestone produces a portable Windows candidate ZIP, build identity, test results, known limitations and the next bounded task. The user only downloads, extracts and runs builds. Codex Cloud and GitHub Actions own source editing, tools, tests and compilation.

Keep the main branch exportable after M0. Finish one working increment before opening the next. Correctness, save integrity and the 720p performance contract remain release gates throughout; content volume is not a substitute for passing them. Prefer the next thing a player can feel. Return to engine work for a problem reproduced in play or found by the performance check.

The product scope is [GAME_DESIGN.md](GAME_DESIGN.md). Implement the architecture in [ARCHITECTURE.md](ARCHITECTURE.md), budgets in [PERFORMANCE.md](PERFORMANCE.md) and checks in [TESTING.md](TESTING.md). Repository agents follow [AGENTS.md](AGENTS.md).

## 2. Milestones

| Milestone | Concrete deliverable | Exit evidence |
| --- | --- | --- |
| **M0 — Cloud build foundation** | Pinned engine/module sources; project module registration; Compatibility project; matching Windows editor/debug/release templates; automated export/package jobs; title screen and self-test entry | A cold-cache source-to-ZIP run succeeds; fresh extraction launches offline; native classes exist in the exported executable; dependency audit passes |
| **M1 — Target-machine engine proof** (done) | Terrain stress tests on the laptop; bounded streaming/meshing; 16-vs-32 render-chunk and one-vs-two worker comparison; voxel-box movement | HD 620 release-build reports pass on whole-frame time, memory and missing terrain. See [M1_RESULT.md](docs/M1_RESULT.md) |
| **P1 — Playable Explore prototype** (done) | Open Explore, walk and jump, aim, mine and rebuild in a temporary world | Verified Windows candidate, visible targeting and mining feedback, border edit and collision checks, no item loss on failed placement, clean session reset |
| **M2 — Deterministic editable world** (under way) | The biomes of Java Edition 1.19, the Nether and the End; caves/deposits, safe spawn, cross-chunk structures; validated edit admission; mesh seams; sunlight/emissive data-to-shader prototype | Windows/Linux golden output matches under reordered/cancelled generation; boundary edits and light removal/reload tests pass; real-world route still fits M1 budgets |
| **M3 — Durable persistence** (done for what exists) | Atomic terrain/inventory/player transactions; chunk snapshots, replay, recovery, version guards, three rotating backups and save UI | Crash/kill/disk-error tests preserve all committed state and never duplicate items; eviction/reload and old-world fixtures pass; saving does not break frame gates |
| **M4 — First playable survival slice** (built, not yet measured on the laptop) | Java-style movement/mining/placement with crack, particle and drop animations, tool tiers/durability, 9+27 inventory, 2×2/3×3 grid crafting, furnace, hunger/food, bed, hostile creature, transactional death drops, save/quit and first-session guidance | A fresh world supports gather → craft → build → survive → save → relaunch; transactions remain correct through death/crafting; ordinary-play benchmark passes |
| **M5 — Complete systemic survival** | Bounded creature AI/breeding, farming/hydration, cooking, loaded-area furnace/crop ticking, armour/combat/shields, weather, local water/lava and falling blocks, sleep/day/night and finished lighting | All scheduled systems obey budgets; loaded/unloaded state is consistent; no unbounded simulation; night/rain/combat/edit/save combined scenario passes |
| **M6 — Complete core progression and content** | Crafting table/furnace, three landmark families, at least five creature roles, full scoped building set and wood/stone/metal progression, original assets/audio and open-ended play | Scripted traversal proves core progression and building/food reachability; a full survival playthrough continues freely; Java core behaviour/visual comparisons and asset/recipe/licence checks pass |
| **M7 — Product hardening** | World manager, Creative-style free-build catalogue/flight, settings/remapping/accessibility, save restore, portable-data mode, diagnostics, polished onboarding | Clean-path/upgrade/input/focus tests pass; 30-minute traversal, 2-hour soak and dense-construction scenarios meet gates; no save loss or sustained memory growth |
| **M8 — 1.0 release candidate** | Final candidate ZIP, notices, release notes, checksums, retained build inputs and exact-build evidence | All scoped systems complete; three target-machine qualification runs pass; cloud gates green; previous saves migrate safely; release uses the exact validated package |

### Prototype 20 · Storms and crafting · 2026-12-30

Snow builds up outdoors and melts by strong lights. Lightning hurts exposed players and animals,
can set off TNT and is drawn to copper rods. The book gains 59 recipes, including seven boats,
a spyglass and stained glass. Format 12 remembers drifts, lit fuses and moored or occupied boats.
Generator 9 is unchanged. The HD 620 still needs a playtest.

### Prototype 19 · Living world · 2026-12-29

This increment of M5 adds showers, snowfall and thunderstorms, fire spread, leaf decay, tree
growth, feeding and breeding, and villager trading. The game checks now play through planting,
shelter, feeding and an exchange. Save format 11 preserves progress across visits, with the same
generator as prototype 18. Target hardware performance remains to be measured. See
[the current handoff](docs/NEXT_TASK.md) for what remains.

## 3. M0: first implementation task

When a repository is connected, implement this task before gameplay:

1. Put these documents at its root and create the minimal source layout.
2. Resolve the candidate Godot/Voxel Tools pair to exact immutable source revisions. Select/pin the cloud toolchain and verify build options against that source.
3. Register a small project-owned native module and assert `VoxelTerrain`, `VoxelMesherBlocky`, `VoxelBoxMover` and the project entry class exist.
4. Build the matching editor and both Windows templates in GitHub Actions, with fully automated setup and cache-miss handling.
5. Export a minimal Compatibility project that opens a title screen, displays build/renderer information and supports the proposed headless self-test route.
6. Extract its resulting ZIP into a clean path, run it headlessly, audit DLL imports, verify the data pack and publish a candidate artifact.
7. Record every command outcome and the source/engine/module hashes. Deliver the candidate, not instructions for the user to install Godot.

M0's source lock, scripts and workflow YAML are implementation deliverables. They do not exist merely because they are specified here. A supplied repository/authorized GitHub connection is needed to run that pipeline; do not invent a successful action run or a download URL.

## 4. M1: decided

M1 asked whether this engine can carry the game on the target laptop before content is built on it. It can. [M1_RESULT.md](docs/M1_RESULT.md) gives the evidence, the chosen profile (32³ render blocks, one terrain worker) and its limits. The experiments, their evidence files and their tools stay on the branch `codex/m1-engine-proof`, at [commit 0ead1cf](https://github.com/dponcho/voxel-survival-game/tree/0ead1cf93c0169d0cf6716bac41703a0ab0a23e1).

The test terrain was simple, and there was no saving, lighting or wildlife. The question therefore comes back whenever a milestone changes what a frame costs, and the performance check in the menu answers it in two minutes. The first generated hills passed it on the laptop on 2026-12-22. The world of biomes that replaced those hills the same day averaged 113 fps there at 12 chunks, with two single late frames. If it fails, find the cause and make one bounded fix. Implement native greedy meshing or finer upload work only when a whole-frame result shows the need. Replacing the voxel backend is the last escalation, after a measured comparison.

### M2 so far

| Part | State |
| --- | --- |
| Seeded terrain by climate, as in Java Edition since 1.18: seas, rivers, plains, hills, mountains, cliffs and overhangs, caves with walk-in mouths, ravines, wide halls with ponds | Done. The same world is verified on Linux and Windows |
| Biomes | Done: all 62 of Java Edition 1.19, 52 in the overworld and five each in the Nether and the End |
| Trees and plants | Done: 16 kinds of trees, giant mushrooms and fungi, bamboo, chorus, cacti, sugar cane, boulders, ice spikes, flowers, grasses, vines, kelp and corals. Leaves stay when the trunk is cut |
| The Nether and the End as worlds of their own | Done. Reached from the pause screen for now |
| Water: lakes, rivers and seas to swim in, ice and icebergs | Done |
| Water and lava that run, sand and gravel that fall (from M5) | Done, by Java Edition's rules |
| Safe spawn | Done: a clearing in a mild biome near the centre |
| Edit admission and detail limit | Done, including unloading and coming back |
| Render distance setting | Done: 4 to 24 chunks, six unless the player changes it |
| Eight ores, deepslate and other rock at the heights of Java Edition | Done |
| Structures such as villages, mineshafts and fortresses | Done: villages, old places, mines, strongholds, fortresses and End cities, and portals to the Nether, the End and its outer islands. Outposts, mansions, monuments, ocean ruins, buried treasure, ancient cities and bastions are still missing |
| Sunlight and lamps, day and night, dark caves, torches | Done, by Java Edition's rules |
| Same output when requests are reordered or cancelled | Done. Each block depends only on the seed and its position, and a test builds all three worlds whole and in uneven pieces |

### M3 so far

| Part | State |
| --- | --- |
| Worlds with a name and a seed, as many as the player likes | Done |
| Land, changed blocks, bag, place and view saved together while playing | Done: one SQLite transaction about a second after a change |
| Land that was seen stays as it was when the generator changes | Done, as in Java Edition: every column that was ever loaded is in the file |
| Backups and going back to one | Done: up to three, one for about every day of play |
| Crashes, busy files, full disks, damaged files, newer versions | Done. Checked by ending the game while it saves, in both Windows players |
| Time of day, blocks on their way down | Done, in the same transaction |
| Chests, furnaces, things that lie around | Done, in the same transaction |
| Creatures, awake and asleep, armour, beds and difficulty | Done, in the same transaction |
| Keeping worlds beside the executable | Not started |

### M4 so far

| Part | State |
| --- | --- |
| Moving, building and bridging with Java Edition's numbers | Done |
| Cracks, flying pieces, drops that pop out and fly to the player | Done |
| 9 + 27 slots, stacks of 64, 16 and one, all clicks and drags | Done |
| Tools of five kinds and five materials that wear out and decide how fast a block breaks and what it leaves; shears | Done |
| Crafting in the 2 × 2 and 3 × 3 grids with a recipe book | 515 recipes so far. [MISSING_RECIPES.md](docs/MISSING_RECIPES.md) lists the 432 things of Java Edition 1.19 that cannot be made yet, by what they wait for. The user wants almost all of them in the end |
| Furnaces, chests, buckets | Done |
| Health, hunger, food, everything in the land that hurts, dying, coming back and what falls out then | Done, by Java Edition's rules. The user finds that there is enough to eat |
| The choice between survival and creative worlds | Done |
| Four animals and four monsters that come by themselves (from M5) | Done, by Java Edition's rules. Animals cannot be fed and bred yet |
| Fighting: an arm that has to recover, critical hits, sweeps, blows out of a sprint, bow, shield, armour, the other hand, difficulty (from M5) | Done, by Java Edition's rules |
| Beds to skip the night and to come back to | Done |
| Guidance for the first hour | Tips on the screen, nothing more |
| Stairs, slabs, doors, fences, ladders (from M6) | Not started. They can come at any time, and 175 recipes wait for them |

## 5. Per-task completion contract

Each implementation task should name one observable result, its touched systems, acceptance checks and an explicit stopping point. Example: “After editing a border voxel, both adjacent meshes update once, survive unload/reload and produce no stale replacement.” Avoid tasks such as “finish the engine” that hide multiple unproven dependencies.

For every completed increment:

- Include its implementation and the tests needed for the actual risk.
- Run affected cloud checks and produce an export if runtime behaviour changed.
- Compare the relevant budgets with the last accepted baseline.
- Update the milestone/evidence record and preserve world/version compatibility.
- Report passed, failed and unverified outcomes separately.

If CI fails, repair the failure before layering on another feature. A claimed milestone cannot depend on an uncommitted fix or an expired, untraceable binary.

## 6. Scope and regression control

The user selected Java Edition as the core reference and deferred automation circuits, enchanting, brewing and boss progression until after 1.0. On 2026-12-22 the user added all biomes up to Java 1.19 with the Nether and the End, and put them before saving. Saving followed the same day, before structures and light. Multiplayer, modding, moving voxel structures and general-purpose fluids remain outside 1.0. The user added a render distance setting on 2026-12-22; six chunks remains the certified distance. Implement [the core reference contract](docs/JAVA_CORE_REFERENCE.md) first. Keep the hardware envelope fixed.

Keep the last accepted build and its test fixture worlds available. Generator upgrades, ID-map changes and save migrations require explicit compatibility evidence. A rollback may restore the previous executable, but it must not overwrite worlds already migrated by a newer build; offer recovery from the retained backup.

A feature that exceeds its allowance first loses optional visual complexity, then receives an implementation optimization. Changes to product scope or the certified envelope are recorded plainly. The 720p/60-normal and 720p/30-heavy requirements do not move to make a milestone appear complete.

## 7. Evidence record to create in M0

Maintain a compact versioned milestone record containing milestone/task, status, game commit, engine/module pins, artifact digest, CI run, tests, performance-report identity, known defects and next task. Use statuses `planned`, `in_progress`, `cloud_passed_target_unverified`, `passed` or `blocked`.

The final release can be built and packaged automatically. Human hardware feedback supplies evidence the cloud cannot reproduce, without moving any development or compilation onto the player's machine.
