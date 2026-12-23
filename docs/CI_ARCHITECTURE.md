# Native build and Windows export

The native engine is a reusable dependency of the game export. Ordinary GDScript,
scene, asset, project-setting and packaging changes must import/test/export the
game using matching existing binaries. They do not change the native build key.

## Current responsibilities

| Layer | Inputs and result |
| --- | --- |
| Native identity | `native/**`, `build/patches/**`, dependency lock, Windows compiler flags, `engine_recipe.py` and `build_support.py` |
| Native acquisition | Exact cache, then a qualified artifact with the same key; source build only on a genuine miss or an explicit cold-proof request |
| Native qualification | Checks the embedded identity and required native classes in the editor and both export templates before reuse/publication |
| Game export | Downloads the selected bundle, verifies every file, imports current game content, exports debug/release, plays the game's own checks, audits dependencies and tests fresh offline extractions |
| Delivery | Portable Windows x86-64 ZIP, build identity/checksum, separate symbols and test evidence |

`tools/ci/engine_recipe.py` owns compiler setup and compilation. Shared source
acquisition/command helpers live in `build_support.py` and participate in the key.
Export/package logic lives in `pipeline.py`; artifact selection lives in
`native_bundle.py`. Changes to the latter two do not invalidate native code.
The DLL allowlist is an export audit input, not a compiler input.

Git checkout uses LF for implementation text, and identity sorts relative paths
explicitly, so Linux and Windows identify the same native inputs.

The engine job publishes a qualified, content-addressed native artifact for up to
90 days independently of game-test success. It includes the matching editor,
debug/release templates, manifest, notices, symbols and pinned dependency-audit
utility. Existing artifacts with more than seven days remaining are reused
instead of duplicating the large bundle on every game build. The audit utility
never enters the portable player ZIP. Cache hits do not install a compiler or
SCons. A native change costs a full build of all three binaries. With every file
compiled by itself that took 75 to 105 minutes on the runner's four cores. Since
2026-12-22 Godot's files are compiled in groups (`scu_build=yes`), which takes much less.
Test native changes before pushing them.

Ordinary CI, PR readiness and releases now use reuse by default. The cold-proof
workflow is manual-only. Ordinary CI keeps an already running workflow alive
when another commit arrives, allowing the completed native work to be reused.
All actions remain pinned, and workflows use read-only permissions except the
existing authorized tagged-release attachment job.
A failed step shows its reason and the end of its log on the pull request page.

## Trust and unavoidable misses

An artifact is not accepted on its name alone. Its archive digest, manifest,
native identity and every bundled file are checked. Cross-run reuse accepts
qualified default-branch runs or earlier runs of the same pull request from the
same repository. Main never consumes an untrusted PR's binaries. Corrupt inputs
fail visibly rather than silently falling back to an expensive build.

GitHub [isolates cache scopes and may evict caches](https://docs.github.com/en/actions/reference/workflows-and-actions/dependency-caching).
Artifact fallback survives cache eviction while its retention period lasts.
A first native version, an expired/missing bundle, or the first trusted build
after merging a PR-only native version can still require compilation. A checkout
with the same inputs and an available trusted bundle skips compilation. This does
not promise permanent storage or reuse of binaries across trust boundaries.

## GDExtension evaluation

Voxel Tools supports a GDExtension edition that can run with official Godot
binaries. The pinned Voxel Tools 1.7 source includes its extension build entry
point and Windows x86-64 debug/release library configuration. Its published
extension release targets Godot 4.5 or newer. This makes official Godot 4.7.2 plus
a voxel extension a viable experiment, not an already qualified Cairn backend.
See [Voxel Tools releases](https://github.com/Zylann/godot_voxel/releases/tag/v1.7),
[edition guidance](https://voxel-tools.readthedocs.io/en/latest/getting_the_module/)
and [Godot's extension overview](https://docs.godotengine.org/en/stable/tutorials/scripting/gdextension/what_is_gdextension.html).

Cairn currently compiles project classes into Godot and subclasses Voxel Tools'
C++ generator/mesher types. Its patches reach internal scheduling, mesh upload,
mesh release, request revisions and voxel write locks. An unmodified prebuilt
extension does not contain those patches, and the public script API does not
replace them. Simply switching binaries would remove the tested safeguards.

A migration would port Cairn's native classes to extension-compatible bindings
and carry the required hooks in a patched Voxel Tools extension, preferably a
single extension build with explicit C++ ownership. Godot itself could then remain
an official prebuilt dependency. Pin and hash the official editor/templates,
godot-cpp API and extension toolchain; retain debug and release DLLs in exports.
Test registration, generation, boundary edits, collision/readiness, cancellation,
queue/payload limits and clean exit, then repeat the performance check on the
target laptop and the fresh offline ZIP checks. Upstream describes its extension
edition as less tested. No migration is planned.

## Engine patches

`build/patches/godot/` and `build/patches/voxel/` hold the changes made to the pinned
Godot and Voxel Tools sources, in numbered files. Each change names its file, the exact
text it replaces, the new text and the reason. `engine_recipe.py` applies them in order
and stops if any text no longer matches exactly once.

| File | Purpose |
| --- | --- |
| `godot/1-mouse-messages.json` | Read mouse movement message by message on Windows. The bulk reading that Godot 4.7.2 introduced can stop delivering it ([godot#126574](https://github.com/godotengine/godot/issues/126574)). Godot 4.8 has a project setting for this, so drop the patch when moving to it |
| `voxel/1-bounded-work.json` | Spread terrain work over frames; load the nearest terrain first; never wait for the worker |
| `voxel/2-mesh-revisions.json` | Drop outdated mesh results; show the player's changes in the next frame and measure how long they take; let the performance check find gaps |
| `voxel/3-viewer-demand.json` | Measure view distance from the player's real position |
| `voxel/4-buried-regions.json` | Draw caves deep under untouched ground only nearby |

## Trying native changes on Linux

The same sources build on Linux in well under an hour, which is the quickest way to run
and see the game before a Windows build. Stage the pinned Godot source, the patched
voxel module and `native/sandbox_world` as `engine_recipe.py` does, then build
`platform=linuxbsd target=template_debug` with `vulkan=no opengl3=yes scu_build=yes
disable_path_overrides=no`. Run it with `--headless --path game -- --explore-check`, or
under a virtual display with software OpenGL to look at the result. To catch
Windows-only compile errors early, compile the changed files with the Linux-hosted
package of the pinned llvm-mingw release and the flags in `build/config/windows.json`.
Neither replaces the Windows build or says anything about speed on the target laptop.
