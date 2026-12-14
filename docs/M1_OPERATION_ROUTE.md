# M1 bounded operation route

**Implementation checkpoint, December 14, 2026. Candidate verification pending.**
The [saved decision](M1_OPERATION_WITNESS_REVIEW.md) requires finite controller
and reader controls before any prospective observation. No release observation
is requested. No retries, target action, shipping-cost verdict or M2 work.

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

The [request](../build/operation-route-once.json) is disabled. Ordinary CI
only runs controls. A later one-process launcher would need a separate exact
review, an immutable assignment, a declaration binding build, EXE, PCK, native
key and workload, and its own saved-only verification. No such declaration,
assignment or launcher is created here. All old reservations and requests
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

Both saved platform audits must check the same files, binary and source
identities, receipts, raw joins and re-signed semantic attacks. A green
capability result cannot pass an individual failed measurement. Ordinary
integration and packaging remain mandatory. The preceding 819 µs event,
803/763/893 µs ordinary overruns and 16³ H2 edit failures remain historical.
