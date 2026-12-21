# M1 bounded operation route

**Controller verified December 17, 2026.** The [saved decision](M1_OPERATION_WITNESS_REVIEW.md)
required finite controls before considering one representative observation.
[CI 49381077138](https://github.com/dponcho/voxel-survival-game/actions/runs/49381077138)
passed the controller and portable build checks. [Saved evidence](evidence/m1-operation-route-cloud-2026-12-17.json)
reproduces the three independent audits. This checkpoint ran no representative
observation. M1 remains blocked.

## One workload

The [contract](../game/diagnostics/operation_route.json) fixes one release
process with full-height fixture 3, one worker, 32³ render blocks, the 96/128 m
envelope, directional preparation and priority work. It inherits the actual
full-height movement, collision, edit, priority and proxy workload. Preparation,
work including final edit acknowledgement, and retirement including the five
native queues have separate 180/174/180 s caps. The workload is 4,320 fixed
ticks across +X, −X and +Z, 103,680 actor ticks, 288 edits and 72 proxy saves.
The controller checks every tick's accepted movement, preparation lag, actor
and command counts. It retains the actual settings, three leg endpoints,
worst position error, frame misses, edit coordinates, both border targets and
their submitted revisions, edit clocks and final resource/queue state.
The reader reconstructs movement hashes, border cells, revision monotonicity
and the 100/200 ms edit limits. It verifies terminal sample clocks against the
proxy lifetime, persistent native totals and maxima at each handover, and
same-thread read order across events and the surrounding prefix writers.
Raw per-tick positions are not serialized.
All diagnostic results remain unqualified for target performance and shipping
cost. No generator, save, codec, dependency, admission or scheduling change.

At this checkpoint the [request](../build/operation-route-once.json) is disabled. Ordinary CI
only runs controls. A later one-process launcher would need a separate exact
review, an immutable assignment, a declaration binding build, EXE, PCK, native
key and workload, and its own saved-only verification. The controller checkpoint creates none of these. All old reservations and requests
remain as recorded.

## Boundaries and failures

The sparse opt-in recorder still uses four raw same-thread reads per completed
operation, two per cancelled attempt and no reads while inactive. The status
poll copies only new record identifiers and live failure/count latches. Polls
precede simulation and process work and guard each phase close. A synchronous
native operation or dispatch already in progress cannot be preempted. Retain
the first failed operation even if another operation sets a later maximum
before control returns. Stop before the next controller step. The 750 µs
individual guard, latched 1/2 ms frame time, 256 KiB single upload and
512 KiB/1 MiB frame bytes remain unchanged. Parent time includes its children,
charged once. No CPU-to-time conversion or causal OS/GPU attribution.

Each phase writes an immutable prefix before handover. Prefixes contain
native start/end counters, complete phase totals, selected event and parent IDs,
frame completion offsets, both boundary segments and the selected segments.
Other frames contribute to native aggregates. The recorder retains 128 records
and never evicts the first failure. A failed open preserves the failed prefix
or original binary inside the terminal report without retry. Failure of the
terminal writer leaves an incomplete, unusable process. No replacement.

The saved reader counts the entire directory against 262,144 bytes. Prefixes
share 65,536 bytes. The trace is at most 38,144 bytes. The proxy worker
overwrites one bounded workload file (at most 33,000 bytes) with three empty
sink streams, all counted. JSON output uses the remaining allowance with
8,192 bytes reserved for the terminal receipt. Writer observations enclose
serialization, open, write, flush, close and resource release. The terminal
receipt excludes its own write. No supplemental evidence stream or per-tick
file is required. An unavailable counter remains null.

## Acceptance

One fresh process for each of twelve controls in each matching editor and
release binary. The controller tests exercise actual upload and retirement,
inclusive application, first failure followed by a larger maximum and a
discarded event, two 550 µs application brackets across a normal-to-heavy
handover, single and cumulative payload faults, failed and unavailable
counters, 129 actual releases against the retain-all cap, an expired deadline,
native writer failure, second-prefix failure and simultaneous guard and
prefix failure. Synthetic costs and payloads are control inputs only. Every
terminal path must refuse re-entry. The controls do not create a terrain route.

Both saved platform audits check the same files, binary and source
identities, receipts, raw joins and re-signed semantic attacks. A green
capability result cannot pass an individual failed measurement. Ordinary
integration and packaging remain mandatory. The preceding 819 µs event,
803/763/893 µs ordinary overruns and 16³ H2 edit failures remain historical.

## Verified controller and portable build

Source `3024422ed16611599cbf9d973461c3eec5ae3daf` and Actions checkout
`b5fbcd47a5f8bb6d7cc420bbd61f5364b74783cf` have the same Git tree,
`6cd8d57977e0fc594f6a47f97f72611abe249376`. CI ran 337 Python tests on
each platform and twelve native sanitizer suites. The editor, debug template
and release template passed qualification again with native key
`8899ff20ff321e35a33f89a135976330012f4c6a85e815154c0b96f5b0d59c2b`.
CI reused the cache and [native bundle from run 49374819111](https://github.com/dponcho/voxel-survival-game/actions/runs/49374819111/artifacts/16811295615).
Import, script parsing, integration, offline extraction and eight identity
checks passed. The independent reader checked 130 PCK entries and 38 PE
imports. No change to saves, generation, CPU or upload limits.

| Verified input | Identity |
| --- | --- |
| [Portable ZIP](https://github.com/dponcho/voxel-survival-game/actions/runs/49381077138/artifacts/16815123729) | 30,395,067 bytes, SHA-256 `43dc2d7b62f8e56b6a4616128d5e5ed877fe150cfe67f17dd1b7d7f6d0137b3d` |
| Cairn.exe | `e9ba4b04bfe7215840d988e205b69437beee95525e28a2a59ce72132bf9f5ed3` |
| Cairn.pck | `50d2b330bc36a2b3abc435d304ee2581e11caecbc26fdcb86bc745d7e6710395` |
| [Windows reports](https://github.com/dponcho/voxel-survival-game/actions/runs/49381077138/artifacts/16815344351) | `16815344351` |
| [Native qualification](https://github.com/dponcho/voxel-survival-game/actions/runs/49381077138/artifacts/16813576333) | `16813576333` |
| [Linux replay](https://github.com/dponcho/voxel-survival-game/actions/runs/49381077138/artifacts/16815853520) | `16815853520` |

| Control result | Editor | Release |
| --- | ---: | ---: |
| Controller processes / rejected corruptions | 12 / 153 | 12 / 153 |
| Injected first failure / later maximum (µs) | 2,285 / 4,988 | 2,315 / 4,987 |
| Two operations across the same 1,000 µs frame (µs) | 550 + 550 | 552 + 550 |
| Overflow retained / attempted | 128 / 129 | 128 / 129 |
| Largest complete control directory (bytes) | 62,665 | 62,568 |

Both binaries refused continuation after every terminal path. Each individual
fault kept event 1 as the first failure, event 2 as the maximum and left the
third completion unselected. Time, payload, failed counters, unavailable counters,
overflow, timeout and failed writes retained their respective failure verdicts.
The previous 30 witness and 20 lifetime cases and 74 corruptions also reproduce.
Across all three families this gives 74 cases and 380 rejected corruptions.

### Remaining failures

All three complete audits agree on 98 ordinary scenarios, 284 native phases
and 37,370 operation rows. No synchronous operation overrun appeared in this
run. Earlier overruns remain on record. The one- and two-worker 16³ H2 edit
p95 upper bounds were **166 and 173 ms** against 100 ms. Their maxima were
165,693 and 172,565 µs against 200,000 µs. Eight separate FIFO comparison
baselines missed the p95 limit at 125–132 ms.

In the existing 32³ full-height comparison both baselines recorded 521
coverage alarms each. With directional preparation both recorded zero alarms,
288 submitted edits each and 56 ms p95. Their maxima were 97,040 and 96,753 µs.
These headless comparisons do not establish target frame pacing, renderer
costs, shipping diagnostic cost or sustained HD 620 performance.

### Reproduction

The proof contains 195 files (11,028,552 bytes before compression) including
all 50 original scenario summaries, the raw controls, dispatch logs and
complete Windows, Linux and local audit results. The reader bounds expansion,
recounts the failures from the summaries and replays all controls without
launching an engine. Each process retains its own original 256 KiB limit.

```bash
python tools/qa/operation_route_review.py --check docs/evidence/m1-operation-route-cloud-2026-12-17.json
```

To repeat the full audit from the four exact Actions downloads on this
checkout, add `--archives DIRECTORY` with the outer downloads named
`player.zip`, `export.zip`, `qualification.zip` and `linux.zip`. Their digests
and sizes are in the proof. The archive check unpacks into a fresh directory,
uses the checked-in readers and compares the entire result, normalizing only
the platform-specific messages from intentional missing-file tests.
