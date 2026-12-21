# Playable prototype and M1 gate register

Branch: `codex/m1-engine-proof`. Model: **GPT-6.1 Sol Max**.
**M1 remains blocked. No target profile has qualified.**

[CI 50116570178](https://github.com/dponcho/voxel-survival-game/actions/runs/50116570178)
completed the [single prepared observation](M1_OPERATION_OBSERVATION.md).
The [saved proof](evidence/m1-operation-observation-2026-12-17.json) reproduces
all three phases, 288 submitted edits, zero coverage alarms and a 608 µs
maximum operation against 750 µs. This was headless. Keep every historical
failure. The one-time request is disabled and its assignment is consumed.

**December 20. [HD 620 review complete](M1_HD620_CHECK.md#target-review).**
The exact prepared 32³ release met the observed heavy application deadline,
edit, coverage and measured resource checks. Synchronous terrain work exceeded
its limits during loading, travel and cleanup. Detailed results stay private.

**December 21. [Smaller uploads rejected](M1_HD620_CHECK.md#upload-size-decision).**
The geometry check projects 404 terrain draws at one H2 pose against 400
for the entire scene. Keep the 1,024-triangle default. No new binary,
timing claim or laptop rerun. Terrain timing is the known failure in the
latest route. The [other qualification gates](#outstanding-gates) remain open.

## P1 playable prototype

**December 21. [Windows prototype](https://github.com/dponcho/voxel-survival-game/actions/runs/50838548576/artifacts/17455753486) available.**
[Source](https://github.com/dponcho/voxel-survival-game/commit/c0c4c8683158ab51aa05ba79dbb4ad81a7145cd6) on the draft branch.
[Windows build](https://github.com/dponcho/voxel-survival-game/actions/runs/50838548576) `9330b63ef2c527a905c0d407bd920e5e819652f3`.
The engine key remains `8899ff20`. The matching editor and Windows debug
and release players each passed all 24 [headless Explore checks](../TESTING.md#p1-temporary-explore-session).
These include a border mesh update, interrupted mining, block transfer,
refused placement, collision, jumping and a clean second session. Both
fresh offline launches passed. No rendered play or M1 qualification claim.

The independently downloaded 118-file portable ZIP (30,419,707 bytes)
matches SHA-256 `74b1a5221a15094c6aca7adb2b3ec40694d0343aadc3cc028c5c53c80ebdc623`.
All 140 pack entries and the embedded build identity verified. The
[Windows evidence](https://github.com/dponcho/voxel-survival-game/actions/runs/50838548576/artifacts/17456786717)
includes three Explore results, eight self-tests and the package audit. The player
artifact contains the inner player ZIP, checksum and build information.

**Next recommendation for GPT-6.1 Sol Max.** Use the first hands-on feedback
to prioritize one improvement to aiming, movement or construction on the
[temporary P1 terrain](../ROADMAP.md#playable-prototype-before-m1-qualification).
Keep the existing M1 checks separate. No further engine tuning or laptop
benchmark is scheduled.

P1 v1 uses a 4.5 m block ray ([reach reference](https://minecraft.wiki/w/Interaction_range))
and retains the Explore walk speed of 3 m/s. Its 6.9 m/s jump with 18 m/s²
gravity, 0.35 s turf and 0.75 s stone mining, automatic pickup, two slots
and 64 distinct edits are prototype settings. M4 owns final movement,
tools, drop rules and inventory. No generator, save, native dependency,
renderer budget or benchmark scenario changes.

## Historical decisions

**December 17 controller verification complete.** [CI 49381077138](https://github.com/dponcho/voxel-survival-game/actions/runs/49381077138)
passed the [controller, package and saved audits](M1_OPERATION_ROUTE.md#verified-controller-and-portable-build).
[Raw evidence](evidence/m1-operation-route-cloud-2026-12-17.json) retains 24
live controller cases and 306 rejected corruptions, the two preceding control
families, all 50 scenario summaries and three agreeing complete audits.
Native key `8899ff20`. Neither 16³ H2 edit p95 failure (166 / 173 ms) nor any
of the eight FIFO baseline failures is waived. Prior terrain overruns stand.

**Prospective review complete.** The [exact decision](M1_OPERATION_ROUTE_REVIEW.md)
freezes [one declaration](evidence/m1-operation-route-declaration-2026-12-17.json)
for the verified 32³ one-worker Windows release. The review ran no engine.
The preflight and assignment led to the single consumed process above.

**Retirement-lifetime correction and actual destruction proof complete.**
[CI 40440351282](https://github.com/dponcho/voxel-survival-game/actions/runs/40440351282) passes 280 Python regressions on each platform, eleven native
sanitizer suites, matching native qualification, both real-entry lifetime
controls, required integration/package checks and downloaded Windows/Linux
audits. Both rejected controls keep the empty ArrayMesh alive at the deletion
endpoint; both corrected controls find it already destroyed before the ending
clock. Ten cases and seventeen saved semantic corruptions per binary verify
single charging, surface postponement, external ownership, refusal/resume,
non-ArrayMesh and null behavior. Read [the exact result, candidate and raw proof](M1_MESH_RETIREMENT_LIFETIME.md).
Native key `a10b5a4e`; no numerical limit or save/generator compatibility change.
The initial compile and Windows fixture failures are retained. No attribution
route or replacement process ran; all consumed requests/reservations remain.
Broader diagnostics retain a 1,488 µs debug kind-2 retirement and an 824 µs
release upload against the unchanged 750 µs limit. Lifetime-control validity
does not qualify these operation budgets or target performance.

**Saved retirement review complete; one bounded next implementation selected.**
The [review, reproduction and finite acceptance checks](M1_MESH_RETIREMENT_REVIEW.md)
reproduce the exact portable/native/PCK identity, both ten-case lifetime controls,
all 34 corruptions and the complete Windows/Linux/local saved audits. All 95
affected Python regressions pass. The original 819 µs prefix event, one valid
bare trial, missing quartet and two current broader failures remain unchanged.
This review runs zero engines and changes no runtime, inventory, codec or candidate.

**Operation-event CPU-witness capability, candidate and exact saved review complete.**
[CI 42681602647](https://github.com/dponcho/voxel-survival-game/actions/runs/42681602647)
passes 303 Python regressions on each platform, twelve sanitizer suites, exact
native reuse/requalification, editor import/parser checks, both live controls,
required integration/package/offline checks and complete Windows/Linux/local
saved audits. Fifteen cases and twenty corruptions per binary retain first
failure/later maximum, raw counter errors, actual destruction and union charging.
Each recorder uses 40,456 bytes and serializes 105,839 bytes of process evidence.
The deliberate guard failures, counter errors and two-event overflow remain
invalid observations. Both old lifetime controls and all 34 corruptions pass.
Read [the exact candidate, results and raw proof](M1_OPERATION_WITNESSES.md#executed-result--november-9-2026).

The archive repair clears the original Windows `backslash` regression while
retaining original-name/header/CRC/expansion rejection. The old failed run
`40560322527` is preserved. Native key `ff3a8494` was reused, not recompiled.
Current broader diagnostics retain kind-2 deletion overruns of 803 / 763 / 893 µs
against 750 µs, and 166 ms H2 edit p95 bounds for both 16³ profiles against 100 ms.
No performance gate is waived. Generator/save compatibility is unchanged.

The [exact saved review and finite next acceptance checks](M1_OPERATION_WITNESS_REVIEW.md)
reproduce all fifty embedded blobs, 25 source snapshots, four exact archives,
both control families and writer receipts, all 74 semantic corruptions, and
complete Windows/Linux/fresh-local audits. All 317 Python regressions pass,
including fourteen new review cases. It also retains eight FIFO comparison
baseline edit p95 failures separately from the two ordinary H2 profile failures.
No engine ran; runtime/native/PCK/inventory/codec bytes are unchanged.

The November review selected the now-verified real-route
controller and saved reader around the existing recorder. The November proof
reader/writer require the deliberately invalid fifteen-case fixture and cannot
validate a sparse non-injected terrain route. Prove finite stop/write-failure,
counter/unavailability/overflow and first-failure/maxima paths in editor/release
controls, then verify matching binaries, portable candidate and complete audits.
Keep launch disabled. Add only minimal recorder-status access if needed for
fail-stop. Preserve all original budgets and the 256 KiB total evidence cap;
do not move required evidence to uncounted sidecars. Read the linked finite
acceptance checks before editing. No prospective observation is declared now.

Further main-loop owner expansion is deferred. Exact old raw topology places
98.875–99.298% of uncaptured gap cycles between VoxelEngine-process exit and
preparation-query entry, but identifies no intervening causal owner. The new
capability does not retroactively add CPU witnesses to earlier failed events.
No attribution route or replacement process is declared. The saved review
accepts the capability but requires the route controller/reader prerequisite
before a later prospective observation. Both requests and
all consumed pilots remain false; never reuse the permanent reservation. No
laptop action or M2 work is requested now.

The conditional planning estimate recorded after the retirement review was
**12–20 further completed task turns** for full M1 qualification, including
laptop report/review exchanges. This capability result does not revise it. The
[breakdown and assumptions](M1_MESH_RETIREMENT_REVIEW.md#remaining-turn-estimate)
retain target viability, diagnostic-cost evidence, retention and three complete
qualification runs as open gates. Significant target failures can take longer.

**Prior saved failed-prefix review.**
The [review and acceptance checks](M1_PREPARATION_FAILED_PREFIX_REVIEW.md)
reproduce all 66 audit entries, the original candidate and failed prefix. Its
source-level ArrayMesh finding led to the now-executed correction above. Direct
preparation owners still leave most main-thread demand in uncaptured same-thread
gaps, and no captured main span owns the original 819 µs retirement event. Its
CPU/OS/driver cause remains unavailable. The prior review passed 75 affected
Python regressions without an engine; this increment adds the matching runtime
proof while preserving that original evidence.

**Declared process and independent saved verification complete.**
[CI 40259410841](https://github.com/dponcho/voxel-survival-game/actions/runs/40259410841)
ran exactly one process. Warmup-0 and bare-0 passed; bare-1 completed all fixed
work but failed retirement deletion at **819 µs against 750 µs**. It stopped
before bare-2/3, with no retry or replacement. All three ownership/disposal
witnesses and prefix publications reconcile, retaining 144,055 spans. The
result is invalid for attribution/cost; no complete bare quartet exists.

[Saved-only CI 40389612694](https://github.com/dponcho/voxel-survival-game/actions/runs/40389612694)
passes 263 Python regressions, eleven native sanitizer suites and Windows/Linux
replays. Both downloaded reports and a fresh exact-archive local replay agree
with the original Windows audit and eight rejected corruptions. The original
CI remains failed: its first Linux transfer lacked two workflow source snapshots.
Only exact preflight/Git-bound source bytes were recovered in derived copies;
measured files and original verdicts are unchanged. Read
[the result and self-contained record](M1_PREPARATION_DEMAND_RUN.md#single-process-result).
Both launch and saved-recheck requests are now false. Keep the permanent
run-bound reservation; never repeat the consumed process. The saved review above
selects a narrow retirement-lifetime correction; no new attribution process is declared.

**Historical saved owner launch review complete; route declaration withheld then.** The exact
candidate and four saved controls reproduce, including all 84 saved corruptions.
Historical source review found that a failed `sequence-prefix.json` write
could start the next trial. The required correction and its subsequent review are verified below. Read [the decision and next acceptance checks](M1_PREPARATION_OWNER_LAUNCH_REVIEW.md).
This review ran no engine and changed no runtime or candidate bytes.

**Prefix stopping correction and matching candidate verified.**
[CI 40247195315](https://github.com/dponcho/voxel-survival-game/actions/runs/40247195315) passes 232 Python regressions per platform,
eleven native sanitizer suites, both actual-controller controls, required
integration/package checks and downloaded Windows/Linux audits. The frozen
rejected tail starts another setup after real prefix I/O failure; the corrected
path stops, retains immutable trial evidence and rejects continuation. Native
key 777879f5 was reused/requalified. Read [the result and exact proof](M1_PREPARATION_PREFIX_STOP.md).
That implementation increment ran no attribution route and created no
declaration. Its corrected saved review and prospective decision are above.

**Common-observer attribution implementation and finite process complete.**
[CI 39179723675](https://github.com/dponcho/voxel-survival-game/actions/runs/39179723675)
passes matching Windows binaries, required integration/package checks and
downloaded Windows/Linux audits. Five trials pass all work/operation/attribution
guards; 204,693 spans and fifteen joined writers reconcile. Recorded native work
is identical by section, but the larger preparation process variation is not
isolated by captured observer spans. The descriptive null width is 1.788237675%;
this perturbing mode cannot qualify cost in any event. The one-shot flag is
disabled in `f48992c`; **do not repeat it**. Read
[the result, exact candidate and saved next decision](M1_SHIPPING_OBSERVER_ATTRIBUTION.md#result).
**The saved preparation-demand decision is now complete.** Direct shared
main-thread bounds and exact inner root/gap partitions localize substantial
preparation variation to main-thread work outside captured roots. Specific
engine owners and terrain-worker demand remain unavailable. The
[decision and reproducible evidence](M1_PREPARATION_DEMAND_DECISION.md) selected
explicit recorder disposal as a prerequisite, now verified below. No new route
or laptop action follows automatically.

**Explicit disposal capability is complete.** Source
`d1bb1320f41263ba3c0abd07886ce69e4d95336e`, native key
`ec74fbdda9015e0c1ae3bd75594fad2c35e8d89a91d0196ba5436b0007bc581d`,
[CI 39300074494](https://github.com/dponcho/voxel-survival-game/actions/runs/39300074494).
All 203 pure regressions on both platforms, ten native sanitizer suites,
matching editor/debug/release, real disposal controls, integration/package and
downloaded Windows/Linux audits pass. Both recorders are destroyed before their
ending observations, retaining original traces and failure codes. Controls take
3,930 / 3,163 µs and reject fifteen saved corruptions per binary. The
[verified candidate, proof and next gate](M1_OBSERVER_DISPOSAL.md) are recorded.
No attribution/cost route ran; all three pilot inputs remain false.

Read this register, `AGENTS.md`, active M1 in `ROADMAP.md`, and the relevant
contract sections in `PERFORMANCE.md` / `TESTING.md`. Read historical experiment
records only when the active defect requires them. The full preceding narrative
is [archived](archive/NEXT_TASK_2026-10-13.md); the adopted review decisions are in
[M1_REVIEW_RESPONSE.md](M1_REVIEW_RESPONSE.md).

**V2 implementation and its one finite cloud sequence are complete.**
[CI `39088740702`](https://github.com/dponcho/voxel-survival-game/actions/runs/39088740702)
passes matching native/export/package checks and downloaded Windows/Linux audits.
Five trials pass all work/I/O/resource/edit/coverage/operation guards; the null
range width is **2.850549401%** and section drift **1.073468789%**, failing their
strict below-1% limits. The sequence stopped before positive/shipping quartets.
No shipping-cost estimate or qualification follows. Do not repeat the pilot.
[Result, exact candidate and saved next decision](M1_SHIPPING_CPU_CYCLES.md).

**Saved null review complete; prospective observer-attribution prerequisite
chosen.** The raw null range cannot both include zero and remain below 1% width
under any symmetric drift/marker expansion. All five trials have matching
recorded native work; saved spans do not isolate the cause. The
[review and finite next implementation](M1_SHIPPING_NULL_REVIEW.md) preserve
the failed result and select bounded common-observer attribution before another
cost qualification attempt. No engine ran for the review.

## Outstanding gates

| Gate / requirement | Evidence and remaining defect | Finite next action | Stop and decide |
| --- | --- | --- | --- |
| Ordinary priority admission | Cloud comparison complete in CI `38912228615`: all four priority runs have zero coverage alarms, 80 submitted edits, passing operation guards and full drain. FIFO retains 35–38 alarms and four timeouts. Production remains FIFO. | Carry the opt-in policy into relevant target proof; do not repeat the completed ordinary matrix. | This closes the bounded cloud comparison, not global adoption or target qualification. Selection/resource witnesses remain unavailable with their observers disabled. |
| Complete synchronous terrain budget | CI `40440351282` closes the local ArrayMesh lifetime gap with actual editor/release endpoint controls and exact candidate audits. Its broader diagnostics retain 1,488 µs debug H2 kind-2 retirement and 824 µs release AB-H1-on-2 preparation upload failures against 750 µs. The consumed preparation process in CI `40259410841` retains an 819 µs retirement deletion (750 µs limit). The prefix-controls candidate in CI `40247195315` retains 1221 µs upload (release-m1-heavy-ab-raw, AB-H1-on-1, preparation). The preceding owner-controls candidate in CI `40216786118` retains 809 / 865 µs deletion overruns. The preceding disposal candidate in CI `39300074494` retains a 905 µs deletion overrun. All fifteen observer phases pass in CI `39179723675`; its historical broader suite retains a 1,332 µs upload and 756 µs deletion. Earlier preflight 1,088 / 802 µs, counter-candidate 1,025 / 810 µs, earlier 753 / 794 µs and five preceding failures remain historical evidence. | CI `49381077138` verifies the controller with no new ordinary overruns. Earlier 803 / 763 / 893 µs overruns remain. CI `50116570178` peaked at 608 µs. The rendered target failed operation and cumulative time limits. The 512-triangle split fails the draw projection. Keep both timing gates open. | Two legal 600 µs operations fail a normal 1 ms frame; nested work is charged once and phase carry persists. Actual broader/target budgets remain open; renderer-deferred work stays unverified. |
| Representative world demand / direction | Cloud proof complete in CI `38922744175`: 32³/one worker, full `Y[-64,192)`, actual +X/-X/+Z travel and edited-data/mesh reload. Both prepared cases have zero alarms/readiness stops and 288 submitted edits; baseline has 521 alarms. Peaks: 392 meshes / 5,104 data, within 512 / 8,192. | Retain this opt-in case for any subsequently authorized pilot/target comparison; do not repeat the completed four-case cloud matrix. | Cloud correctness does not select a production profile or qualify rendered geometry/GPU/frame performance. Unchanged 16³ interior demand still needs 2,197 regions against the 512 cap. |
| Shipping diagnostic overhead <1% | V2 remains failed/inconclusive: width 2.850549401%, section drift 1.073468789%. Attribution CI `39179723675` retains five valid trials and descriptive width 1.788237675%. Saved direct main bounds/gaps now localize substantial preparation variation outside captured roots; disposal capability now passes CI `39300074494`, while specific representative owner/worker demand and complete observer cost remain unavailable; four-owner controls/candidate now pass CI `40216786118`; the historical prefix-write continuation gap is corrected and verified in CI `40247195315`; the corrected saved review closes that prerequisite. Its declared process is now consumed: three completed trials, third failed at 819 µs retirement deletion; all ownership/publication evidence reconciles. | Controller and saved reader verified. Keep shipping cost separate from the perturbing route. Preparation gap topology remains noncausal; a later observation requires its own prospective declaration. No automatic observer expansion or calibration retry. | All declared sequences are consumed and all pilot requests are false. Any later finite attribution route needs its own prospective declaration. No positive/shipping trial, fitted correction, numerical limit change or profile matrix. The separate rendered diagnostic cannot qualify this gate. |
| Target frame / edit / coverage / resource / operation viability | The [prepared 32³ diagnostic](M1_HD620_CHECK.md#target-review) met the observed heavy frame, edit and coverage checks but failed synchronous terrain budgets. Prior failures stand. | Retain separate upload, application and retirement failures. No unchanged target repeat. | Pass the existing 720p normal/heavy frame, 100/200 ms edit, resource/readiness/coverage and terrain-operation gates. Failures identify the next concrete implementation defect. No unchanged four-profile rerun by default. |
| Complete M1 qualification | Physical pacing/attribution, driver-deferred/allocation accounting, retention, profile selection and three complete qualification runs remain open. | Freeze a viable candidate; complete only the missing observations and declared repeats. | M1 qualifies only when all required evidence passes. Missing metrics remain unavailable; an inconclusive result requires an explicit next decision, never a passing zero. |

## Immediate work and adoption boundary

The full-height/directional cloud experiment is complete. Both prepared cases
pass coverage, edits, observed resources, all operation guards and complete drain.
The baseline's 521 alarms remain failed measurements. Read
[the result and exact candidate](M1_FULL_HEIGHT.md); the earlier native staging
run alone is not this route's verification.

The v1 shipping/forensic inventory and matched fixed-work complete-trial
method are implemented. The finite cloud pilot completed nine trials and stopped
without the shipping quartet. Read [the exact result and candidate](M1_SHIPPING_DIAGNOSTICS.md#result).
Native closure, final edit acknowledgement, setup, writers, retirement and report
costs are retained; all safeguards and thresholds remain active. Two operation
overruns invalidate controls, and paced elapsed time does not resolve about 1.60 s
of actual added work. No target run or overhead qualification follows.

The QA-only follow-up corrects a verification defect: complete failed measurements
can have verified evidence, but remain invalid and inconclusive. All seven report
folders, original candidate identity and saved corruption tests are audited from
downloaded evidence without another engine run. The original failed CI remains
historical evidence, not a green runtime pass.

**Measurement-policy decision adopted; native counter prerequisite complete.**
[The v2 decision](M1_DIAGNOSTIC_COST_POLICY.md) explicitly changes the optional
1% cost estimand from whole-trial elapsed time to whole-process raw CPU-cycle
demand, retaining the complete lifecycle, shared observers and independent
elapsed/frame/operation gates. Raw cycles are not converted into seconds.
The failed v1 measurements and old executable inventory remain unchanged.

**Completed counter-only task.** `CairnProbe.cpu_cycle_observation()` retains
process/current-thread raw cycle bounds, each read's monotonic wall bracket,
availability/errors and exact decimal strings. One bounded matching-editor/
release hash/wait/joined-worker smoke passed per binary, including UINT64_MAX
serialization, real failed calls and process retention after worker exit.
Fixtures took 55,111 / 55,887 µs; 24 saved counter faults were rejected. New
editor/debug/release binaries and a portable candidate passed full required
integration/package checks and downloaded Windows/Linux audits. That increment
ran no v1/v2 route pilot. Read [the exact proof and artifact](M1_CPU_CYCLE_CAPABILITY.md).

**Completed v2 bounded task.** Policy `m1-shipping-diagnostics-2`, method
`m1-shipping-cpu-cycles-1` and inventory `m1-shipping-inventory-2` are implemented
under separate identifiers. Native SHA work, exact decimal/rational readers,
shared process-cycle brackets, five sections, complete setup/writer/retirement/
report-flush lifecycle and measured terminal markers are retained. Ordinary
snapshots, terrain clocks, pins, workloads, saves and numerical limits are unchanged.
A new exact-key editor/debug/release build and portable candidate pass required
integration and independent audits. All 28 pure method cases per binary and
native API/failure checks pass; the actual known-positive route remains unrun.

The only release sequence completed five valid trials: one warm-up and null
quartet. Each has 4,320 ticks, 288 accepted/submitted edits, 72 saves, zero
readiness/coverage alarms and full drain; all fifteen native phases pass. The
empirical null range is **[-2.217168530%, +0.633380871%]**. It contains zero,
but width **2.850549401%** and matching-section drift **1.073468789%** are not
below 1%. Marker uncertainty is 0.011690191%. The positive request was never
created and neither later quartet ran. Integrity is verified; measurement
validity and the 1% cost gate remain unqualified. All original files and fourteen
new saved faults are audited; no engine ran during rechecks. Read
[the result and exact evidence](M1_SHIPPING_CPU_CYCLES.md).

**Completed saved-review task.** The new reader verifies the original artifact's
75 raw files and reproduces its audit exactly. The raw null range is
[-1.132009550%, -0.451778109%]; including zero by symmetric expansion needs at
least 0.451778109%, while strict width <1% allows less than 0.159884280%.
Narrower counter brackets or reducing drift just below its separate 1% limit
cannot rescue this quartet. More than 99% of the section drift sums is already
present in midpoint differences. All five trials have identical recorded native
generation/meshing/upload counts and bytes, while preparation phase frames vary
777–824. Existing nested zero-request witnesses cover only the native call;
total shared-observer CPU cost and the cause of variation remain unavailable.
The [review, exact record and decision](M1_SHIPPING_NULL_REVIEW.md) retain all
measurements and prohibit a fitted correction, section removal, callback
normalization, cycle/time conversion or adding thread totals to process demand.

**Completed bounded attribution task.** Method
`m1-shipping-observer-attribution-1` has a separate inventory, native raw ledger,
writer witnesses, exact readers and matching portable candidate. All 188 Python
regressions and nine sanitizer suites pass. Real editor/release API checks and
twenty saved semantic faults are rejected on each platform. The only process completed five
valid trials, preserving every original work and operation guard. The eighty raw
files and original audit reproduce without an engine. Read
[the exact proof](evidence/m1-shipping-observer-cloud-2026-10-19.json).

Captured main scopes span 16.251262–16.346668% of complete process demand; these
are not incremental optional shipping costs. In the two preparation pairs,
process midpoint changes are −171,038,473 / +170,207,007 cycles while captured
main changes are −812,875 / +3,114,940. Terrain-worker demand and engine work
between readiness polls remain unisolated. Added recorder allocation disposal
occurs after its originating final boundary and has unavailable cost. The
descriptive range [−0.791083678%, +0.997153998%] has width 1.788237675%; this
perturbing mode cannot qualify cost regardless of that range. No positive
request or positive/shipping trials ran. Do not infer a causal per-frame cost,
fit a correction, normalize callbacks, remove preparation or subtract thread
spans from the process total.

**Completed saved preparation-demand decision.** The independent reader
reproduces the original audit and all 80 raw file hashes without an engine.
Whole-main preparation midpoint changes are −164,283,288 / +177,716,544 cycles,
alongside process changes −171,038,473 / +170,207,007. Exact inner main gaps
change −163,467,792 / +174,602,376 cycles; no thread/process subtraction or
frame normalization is used. Seven focused regressions pass. Read
[the ownership, lifetime, controls and finite future design](M1_PREPARATION_DEMAND_DECISION.md).

**Completed disposal capability.** `observer_dispose()` refuses active/open,
retained-owner and foreign-thread calls and witnesses last-owner destruction.
It preserves failed prefixes and copies immutable state. The old finish API,
v1/v2 modes, codecs/readers, native work, saves and historical verdicts remain.
Both controls reclaim 33,555,256 bytes of requested ledger/vector storage;
allocator/OS retention stays unavailable. The [self-contained proof](evidence/m1-observer-disposal-cloud-2026-10-19.json)
replays both controls and fifteen faults per binary without an artifact or engine.

**Completed bounded task: four direct preparation owner scopes, controls and
matching candidate.** Source `2288a01`, workflow recovery `378de8f`, native key
`777879f5d9b2bd461e37dcac74102b5adc370381342d60250fcebed7002c360a`,
[CI 40216786118](https://github.com/dponcho/voxel-survival-game/actions/runs/40216786118).
All 213 Python regressions per platform, eleven native sanitizer suites,
matching editor/debug/release, both real-entry controls, required integration/
package checks and downloaded Windows/Linux audits pass. Both controls retain
actual function entries, worker incarnation/OS ownership, handover, early returns,
failed prefixes and complete session/recorder destruction; 21 saved corruptions
are rejected per binary. Read [the result and exact candidate](M1_PREPARATION_OWNER_SCOPES.md#result)
and [self-contained proof](evidence/m1-preparation-owner-cloud-2026-10-25.json).

The first scene-context failure and two superseded admission builds remain in
the linked checkpoints. CI `39998646163` passed controls/integration and offline
extractions but hit its 35-minute job cap during symbol compression, before
publication/audits. Recovery increases only that orchestration limit to 60
minutes and reuses/requalifies the exact native bundle. Original control bytes,
cancellation and historical failures remain; no gate or runtime cap was relaxed.
No route has run and all three consumed pilot inputs remain false.

**Completed saved task: proof review and prospective finite-route decision.**
The [review](M1_PREPARATION_OWNER_LAUNCH_REVIEW.md) verifies the downloaded ZIP,
native/PCK/source identity and all four embedded controls. Seven new regressions
and ten affected reader regressions pass. Its [derived record](evidence/m1-preparation-owner-launch-review-2026-10-25.json)
verifies all 48 files / 1,624,650 bytes and 84 rejected semantic corruptions, retaining
the exact source/line witness. No runtime fault fixture or engine ran. Decision:
do not create a declaration for this candidate. A failed post-boundary
`sequence-prefix.json` write sets only the sticky I/O flag after trial validity
is copied; the inherited scheduler can start another trial. At that review, the
reader did not reconcile prefix publication. The capability proof and its original
passing CI remain valid within their declared scope.

**Completed bounded task: prefix-publication stopping, reader and matching candidate.**
The [verified correction](M1_PREPARATION_PREFIX_STOP.md) stops the real inherited
handover before any next recorder/terrain setup, preserves immutable completed/
terminal observations, and records later batch publication separately. Both
matching binaries reproduce the rejected tail and pass seven corrected cases;
twelve saved corruptions per binary and twelve reader regressions pass. Native
key `777879f5` is unchanged; the new PCK passes required integration/package and
downloaded Windows/Linux checks in CI `40247195315`.

**Completed saved task: corrected proof review and prospective declaration.**
The [reproducible review](M1_PREPARATION_PREFIX_LAUNCH_REVIEW.md) verifies the exact
downloaded candidate, all four current controls, every embedded file, 66 saved
corruptions and the source stopping/measurement boundaries. Eleven new review
regressions and the 22 affected reader regressions pass. It closes the original
prefix continuation defect and records the exact prospective declaration.
No runtime/inventory/native/candidate change or engine process ran.

**Completed bounded task: launcher and single declared cloud process.**
The [frozen declaration](evidence/m1-preparation-demand-declaration-2026-10-25.json)
is consumed by run `40259410841`, assignment commit
`8ab1624e0a74f153b6189afa837fb24f6688d8c9`. The exact frozen portable candidate,
exit/timeout, immutable trial evidence, batch publication and all first failures
are retained and independently audited. There was one spawn, exit 0, no timeout,
and three completed trials; bare-1's 819 µs retirement deletion fails the unchanged
750 µs limit. No further trial, new native build, export or engine was run.
The original failed Linux transfer and both zero-process preflights remain
historical failures. Saved-only CI `40389612694` and the downloaded local replay
verify the same original measurements with two explicitly recovered source files.

**Completed saved task: failed-prefix/direct-owner review and finite decision.**
The [reproducible review](M1_PREPARATION_FAILED_PREFIX_REVIEW.md) verifies the
original archive and all 66 audit entries, recovers only two exact source
snapshots, reproduces the sequence/eight corruptions and retains the failed
third trial. Only one valid bare trial exists. Direct generation/meshing work
matches, while most directly bounded main preparation demand remains in gaps
outside the captured roots. No event-specific CPU/OS/driver diagnosis follows
for the 819 µs kind-2 retirement failure. Source review separately proves the
empty-ArrayMesh local-owner lifetime can extend beyond the deletion endpoint.
All 75 affected Python regressions pass, including eight new saved-review cases.
No engine ran; runtime and candidate bytes are unchanged.

**Next bounded task: last mesh-owner destruction inside deletion accounting.**
Follow [the exact finding and acceptance checks](M1_PREPARATION_FAILED_PREFIX_REVIEW.md#finite-decision-and-next-acceptance-checks).
Correct only the local/task-owned reference lifetime in `FreeMeshTask::run()`
so its synchronous release/destruction finishes before `record_deletion()` ends
the existing operation bracket. Preserve external owners and one-surface/
postponement behavior. Prove the rejected old lifetime and corrected order with
bounded controls on the actual production path: empty/surfaced ArrayMesh,
shared owner, applicable non-ArrayMesh/null handling, postponement and real
last-owner destruction. A destructor witness must precede the corrected endpoint;
retain honest failures and independently reject forged order/ownership/charge.

Keep the 750 µs individual limit, 1/2 ms native-frame budgets, nested union
charging and phase carry. The process bounds must still include all synchronous
work; renderer-deferred cost stays unverified. This correction does not prove
that the separate 819 µs surface-removal overrun is solved. Produce matching
native editor/debug/release and a new portable candidate with existing required
correctness/package checks and downloaded Windows/Linux saved audits. Use only
finite capability controls; no attribution route or declaration in that task.

Preserve all original measurements, including the 819 µs failure, historical
1,221 µs upload and 809 / 865 / 905 µs deletion failures. Keep
`m1-preparation-demand-attribution-1`, inventory
`m1-preparation-demand-inventory-1`, raw version 2 / `CAIRNOB2`, old codecs,
32³/one worker, full height/radii, 4,320 ticks / 103,680 actor ticks / 288 edits /
72 saves, 32 MiB wire cap, eight lanes/depth eight, numerical 1% and every
existing deadline/work/operation/resource/readiness/coverage/edit gate.
Both preparation requests and all three older consumed pilot inputs stay false;
the permanent reservation is never updated, deleted or reused. No retry, fitted
correction, frame normalization, span clipping, process/thread subtraction,
payload/threshold relaxation, laptop action or M2 expansion follows.
Use **GPT-6.1 Sol Max**.

The completed ordinary proof and the five broader operation failures are in
[M1_ORDINARY_ADMISSION.md](M1_ORDINARY_ADMISSION.md). The earlier startup-validator
defect is fixed; all dedicated startup checks remain. This result advances the
bounded cloud proof, not M1 qualification.

Priority remains opt-in. Preserve the existing 16³ routes' four preparation
viewers, exact H2 outward route/camera, 80 due edits and 20 proxy saves. The
512-region cap, 96 m visuals/fog, 128 m data envelope, worker/job/resource limits
and collision safety remain unchanged for the new fixture too. Declare any new
preparation demand within those caps. Do not claim exact mesh resource/selection
witnesses when their observers are disabled. The ordinary ledgers establish only their declared submission and
coverage observations. No trace-disabled elapsed time is a causal overhead estimate.

The full-height arithmetic rejects the unchanged 16³ cuboid policy. The new 32³
runtime result establishes this bounded cloud case's correctness, not target
speed or global profile adoption. Its real movement reversal/cross-axis route is
separate from the unchanged outward H1/H2 workloads and historical records.

## Prospective policy changes

The user-authorized review adopts the below-1% gate for optional diagnostics in
ordinary shipping play, with separate perturbing forensic modes and an explicitly
inventoried incremental-cost estimand. The legacy classifier outputs and historical
verdicts remain intact; they do not certify the successor method. The shipping
configuration is implemented as opt-in v1 fixture modes. The v1 cloud sensitivity
pilot is inconclusive; the target sensitivity pilot has not run. The October 17
[v2 decision](M1_DIAGNOSTIC_COST_POLICY.md) prospectively replaces only the cost
estimand/method; v2 is implemented with an inconclusive five-trial null result; positive
sensitivity and shipping-cost qualification remain unverified.
The October 18 [saved review](M1_SHIPPING_NULL_REVIEW.md) retains that method and
threshold and selects a separate finite observer-attribution prerequisite;
it does not authorize another shipping qualification sequence.
The [v1 method/stop rule](M1_REVIEW_RESPONSE.md#prospective-diagnostic-policy-adopted-by-this-review)
remains historical, with its outcomes preserved.

A separate architecture-viability checkpoint may permit bounded M2 generator/M3
persistence correctness after a representative exact-build target profile passes
frame, coverage/readiness, edit, terrain-operation and resource gates. The frozen
candidate still must complete M1 qualification, and real generator/storage
integration needs performance requalification. Present slab/cloud evidence has
not reached that checkpoint; no immediate M2/content expansion is authorized by
this register. Survival gameplay stays at M4 and later.

## Evidence and verification routing

Current corrected preparation controller: `501d3a3d4bf13f69fc33213ca8e809fa44fee83e`,
successful CI `40247195315`, exported build `73fad4ab0ed4da9d66fb071c7be15596a9f0e705`.
[Player artifact `12619403556`](https://github.com/dponcho/voxel-survival-game/actions/runs/40247195315/artifacts/12619403556):
30,315,398-byte inner ZIP, SHA-256
`1d96bf5d77141bc46fdc48b526c42c6ac353fde91f84c49ded523cfa3fc90262`. Native key remains `777879f5`.
[Exact controls/candidate proof](evidence/m1-preparation-prefix-cloud-2026-10-25.json); no attribution
route or declaration in that implementation increment. The [corrected saved review](M1_PREPARATION_PREFIX_LAUNCH_REVIEW.md) now binds
[frozen declaration](evidence/m1-preparation-demand-declaration-2026-10-25.json)
SHA-256 `17cf4e05bfa024aa93c3fcc8b5aebb061db69acf5aca7789e5dfa52d6757daad`;
its one process is consumed in CI `40259410841`, with saved-only verification
in CI `40389612694`. The [committed result](evidence/m1-preparation-demand-cloud-2026-10-25.json)
retains the failed third trial and unchanged candidate. Historical attribution runtimes below retain their
original identities and failed/inconclusive verdicts.

Historical common-observer attribution runtime source: `1146807240df15bd32c798f77de266b71b6683bf`,
successful CI `39179723675`, exported build
`f0b23851d57f3acbacd5f2ad844106a91b5be039`, native key
`7a22ed313f593db4b88a75cd7abfb3031f5c60ffbbe7e7161d85733dac468571`.
[Player artifact `12157020368`](https://github.com/dponcho/voxel-survival-game/actions/runs/39179723675/artifacts/12157020368):
30,259,378-byte inner ZIP, SHA-256
`5c7bdd5e6fe77b0388926f95b0f3cb5e80029152a6544247d619cc3d78f9b8f4`.
The [proof record](evidence/m1-shipping-observer-cloud-2026-10-19.json) retains
all exact trial data, eighty raw-file identities, audits and sampled owners.
CI `39165715618` remains a failed preflight before any attribution launch; the
[reader-correction record](evidence/m1-observer-preflight-reader-2026-10-19.json)
retains its original idle segments and broader failures. Source/native/runtime
checks passed after correction; do not rerun either stopped route for prose.

Latest v2 runtime: `7153ee46cb42ae925e08d48b2973d12adf4c58ee`, successful CI
`39088740702`, exported build `41aa6e1cee6d3fea3a5e16d3c64e46fc8c1221eb`.
Native key: `9a92d280a853f8982e65a44b27c5ded11b7888883fb132686b5fd3acd31922cd`.
[Player artifact `12123649793`](https://github.com/dponcho/voxel-survival-game/actions/runs/39088740702/artifacts/12123649793):
30,222,870-byte inner ZIP, SHA-256
`3e884fecd26b6b406943904fd1d197ca9789467f19bbcf6a3a64f2df3a21a57b`.
[Committed full trial/evidence record](evidence/m1-shipping-cpu-cycles-cloud-2026-10-18.json).
[Saved null review](evidence/m1-shipping-cycles-null-review-2026-10-18.json)
verifies all 75 original files and reproduces that audit without an engine.
All 64 affected shipping-method/reader regressions pass, including eight new
review tests for exact range feasibility, cancellation, work counters and
raw-file integrity; the original readers remain unchanged.
157 Actions Python tests, eight native sanitizer suites, both matching v2 API/
method controls, both counter capability smokes, required integration/offline
checks, eight self-tests and 100 PCK entries pass. The preceding QA passed 162
Python tests and exactly reproduced downloaded Windows/Linux results without an engine.
All 50 prior + 24 counter + 14 v2 saved faults are rejected. That v2 candidate
has no broader operation overruns in that v2 run; its 16³ release H2 edit p95 remains failed
at 166 / 173 ms, and full-height baselines retain 520 alarms each. Prepared cases
have zero alarms and all 288 submitted edits. Preserve historical failures too.
No runtime rerun follows from a QA/evidence-only change.

Preceding counter-capability implementation: `8f1bc6636d4a2ff2fc716a24263557c591af44ed`,
verification head `1841e4c17cc91bfa10e5b24e1aec8fbdd3c5eb91`, successful CI
`39073452514`, exported build `b3ae6b70579507088522b8a16f483c65b0489e96`.
Native key is `2045ec77931e23130c773d1c2e2645ce6a925b1eccc1e8f8347df7758e50faf3`.
[Portable artifact `12119108758`](https://github.com/dponcho/voxel-survival-game/actions/runs/39073452514/artifacts/12119108758):
30,178,896-byte inner ZIP, SHA-256
`ded598c70f1698d21ceba1ec37999b91f8d9c174f41a5f373a727deaaf64a937`.
The [committed record](evidence/m1-cpu-cycle-capability-cloud-2026-10-18.json)
retains raw counters, exact audits, matching hashes and all retained failures.
141 Python regressions, seven native sanitizer suites, both bounded capability
smokes, the existing integration suite, eight self-tests, 91 PCK entries and
50 prior plus 24 new saved faults pass their declared checks. This is capability/
correctness/package evidence, not a diagnostic cost or target-performance pass.
The standard prepared full-height cases retain zero coverage alarms and all 288
submitted edits; baselines retain 520 alarms each. Broader deletion and 16³ H2
edit-latency failures remain recorded. Do not rebuild/rerun this completed
counter-only increment solely for evidence or prose changes.

Preceding fully green route implementation: `5d84c4917878146ec4cba34c347157bccbc1d520`,
CI `38922744175`, exported build `4e028d5b1cf762596d2da809385c9135367acfa7`.
It includes full-height/directional demand, the complete terrain ledger and
the ordinary comparison. The [candidate/evidence record](M1_FULL_HEIGHT.md)
gives exact artifact links, digests, limits and retained failures. Matching
native editor/debug/release binaries were compiled in CI `38918074711`, then
reused and requalified; 100 Python regressions, six native sanitizer suites,
all four new runtime cases, full integration/package checks and both saved
audits pass. All 50 saved mutations are rejected; target flags remain unqualified.
The [preceding candidate](M1_ORDINARY_ADMISSION.md) remains historical evidence.

Historical v1 diagnostic runtime: `e208cbbbc9ded194d80e38a038a528ecf45b25a1`, CI
`38985239110`, exported build `5a5012534afdc64c444e148b2a4a92804650e570`.
Static/native/export/integration/package checks passed; the diagnostic pilot job
failed on its correctly unqualified measurements and originally skipped the final
audit. The earlier QA-only follow-up changes only readers/launcher/tests and documentation.
It audits the original published player and raw evidence in Codex Cloud, with no
game source, native key, inventory, threshold or package-byte changes. The
[committed audit](evidence/m1-shipping-saved-audit-2026-10-17.json) and
[candidate/result](M1_SHIPPING_DIAGNOSTICS.md#result) are the authoritative record.
Do not repeat the expensive runtime suite for that evidence-only correction.

Run permanent pure logic regressions for affected logic. Native, scheduling and
instrumentation changes retain full integration/package checks. Research controls
remain archived and risk-selected; do not remove expensive suites without stage
timing and a demonstrated equivalent path. No engine installation or build is
requested on the user's machine; cloud owns compilation and portable packaging.
