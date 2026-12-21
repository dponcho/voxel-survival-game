# Cairn

A native Windows voxel survival sandbox following Java Edition's core survival
and building conventions, with original content. The authoritative specification
is [GAME_DESIGN.md](GAME_DESIGN.md), with [ARCHITECTURE.md](ARCHITECTURE.md),
[ROADMAP.md](ROADMAP.md), [PERFORMANCE.md](PERFORMANCE.md),
[TESTING.md](TESTING.md) and [AGENTS.md](AGENTS.md).

## Play the P1 prototype

Choose **Explore** from the title screen. Look at an outlined turf block,
hold the left mouse button to collect it, then right-click another face to
place it. Each press mines one block. Use WASD to walk, the mouse to look,
Space to jump, 1 / 2 or the wheel to select stone or turf, and Esc to pause.

This is a temporary world. Up to 64 distinct locations can change, including
restored blocks. Leaving resets terrain and inventory together.

**M1 remains open.** The [HD 620 diagnostic](docs/M1_HD620_CHECK.md#target-review)
met the heavy frame deadline and exceeded terrain timing limits. The
[prototype sequence](ROADMAP.md#playable-prototype-before-m1-qualification)
keeps [qualification](docs/NEXT_TASK.md#outstanding-gates) separate. No laptop
benchmark is required for Explore. The earlier tools are under **Engine checks**.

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
