# Cairn

A native Windows voxel survival sandbox following Java Edition's core survival
and building conventions, with original content. The authoritative specification
is [GAME_DESIGN.md](GAME_DESIGN.md), with [ARCHITECTURE.md](ARCHITECTURE.md),
[ROADMAP.md](ROADMAP.md), [PERFORMANCE.md](PERFORMANCE.md),
[TESTING.md](TESTING.md) and [AGENTS.md](AGENTS.md).

**M1 is waiting for one HD 620 diagnostic.** The current experiment covers
temporary terrain, voxel-box movement, edits and automatic measurements.
Survival gameplay and durable worlds are later milestones.

Download [Cairn-HD620-Check.zip](https://github.com/dponcho/voxel-survival-game/actions/runs/50674013121/artifacts/17384384677),
extract it once and follow the [laptop instructions](docs/M1_TESTING.md#current-laptop-check).
The [gate register](docs/NEXT_TASK.md) records the remaining qualification gaps.

The [core reference contract](docs/JAVA_CORE_REFERENCE.md) records the user-selected
Java Edition direction. Core survival/building comes first; automation circuits,
enchanting, brewing, extra dimensions and bosses are deferred until after 1.0.

## Portable builds

Successful CI runs retain a `Cairn-windows-x86_64-<commit>` artifact containing the
portable ZIP, SHA-256 checksum and build information. Download the artifact, extract
the contained player ZIP, and open `Cairn.exe`. Keep `Cairn.pck` beside it.
There is no player installation, account or first-launch download.

All compiler/tool setup and game execution for development tests run in GitHub
Actions. Source/toolchain hashes are locked in `build/dependencies.lock.json`.
CI restores matching native binaries from an exact cache or qualified artifact.
Game scripts, scenes and assets are exported and tested without changing the native
key. A native source/configuration change or unavailable bundle builds automatically;
an explicit manual cold-proof run can bypass reuse. See the [CI architecture audit](docs/CI_ARCHITECTURE.md)
for invalidation rules, artifact trust and the GDExtension evaluation.
Only authorized `v*` tags invoke release publication; ordinary builds are artifacts.

The package/evidence and symbols are separate artifacts. Cloud headless success
does not establish OpenGL driver compatibility or HD 620 performance.
