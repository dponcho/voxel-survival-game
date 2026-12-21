# Prepared 32³ terrain observation

[CI 50116570178](https://github.com/dponcho/voxel-survival-game/actions/runs/50116570178)
completed the [December 17 declaration](M1_OPERATION_ROUTE_REVIEW.md) exactly
once. The Windows release process exited 0 in 78.656 seconds. The permanent
assignment at `f69dbad63f30f88b674004b4f15eca8eb3a7bad4` remains consumed.
The branch request is off. Never repeat this process, including after expiry.

## What was measured

The one-worker, full-height route travelled 468 m over three legs, with
4,320 ticks, 103,680 actor ticks, 72 proxy saves and 288/288 submitted edits.
The edit p95 upper bound was 56 ms and the maximum was 96.802 ms. There were
no readiness stops or coverage alarms. The route peaked at 392 meshes and
5,104 data regions. All five queues drained.

| Operation | Event | Phase | Peak µs | Limit µs |
| --- | ---: | --- | ---: | ---: |
| Upload | 25694 | Work | 196 | 750 |
| Mesh removal | 30552 | Retirement | 608 | 750 |
| Reference release | 31224 | Retirement | 54 | 750 |
| Data apply | 3609 | Preparation | 266 | 750 |

Peak total terrain time was 1,589 µs against 2,000 µs. The largest upload
was 143,360 bytes against 262,144, and the largest frame total was 573,440
against 1,048,576. The recorder completed 21,824 operations and cancelled
9,407. It kept 52 of 128 slots with zero counter, context or overflow errors.
All ten engine files total 114,933 of 262,144 bytes. This sparse record
preserves maxima without recording every duration.

## Reproduction

[The saved evidence](evidence/m1-operation-observation-2026-12-17.json)
includes the original preflight, assignment, command, process receipt,
engine output, Windows audit, downloaded Linux replay and Actions metadata.
Run `python tools/qa/operation_route_result.py` with no engine. The saved
reader independently rechecks the controls and observations, rejects eight
re-signed changes and compares the recomputed audit with both originals.

For the full artifact comparison use the source at this evidence commit.
Add `--player /path/to/Cairn-windows-x86_64.zip --archives /path/to/archives`
with the two player sidecars beside the ZIP and these unmodified Actions
downloads under the archive directory.

| Archive | ID |
| --- | ---: |
| preflight.zip | 17144719852 |
| windows.zip | 17146695682 |
| linux.zip | 17144588333 |

## Decision for the target

The declared success branch applies. Keep the previously observed terrain
overruns, the 16³ failures and the unresolved shipping overhead gate. One
instrumented headless observation cannot estimate recurrence or measure the
laptop's renderer. No production profile is selected.

Package the exact [verified release](M1_OPERATION_ROUTE.md) for **one**
rendered, uncapped 1280 × 720 run of the existing directional full-height
H2 diagnostic on the i7-7600U / HD 620 laptop. Keep the 32³ render blocks,
one worker, 96 m visual radius, 24 actors, 4 edits/s and 72 simulated
seconds. Use its ordinary per-frame and operation files, without activating
the consumed observer. Inspect the original timings, missing data, hardware,
edit outcomes, coverage, resource peaks, operation guards and drain. Keep
failed or partial reports. Determine the first supported bottleneck before
any further measurement. This cannot qualify normal gameplay, pacing,
diagnostic cost, the production renderer or M1.
