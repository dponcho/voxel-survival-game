# HD 620 rendered diagnostic

December 20, 2026. [Cairn-HD620-Check.zip](https://github.com/dponcho/voxel-survival-game/actions/runs/50674013121/artifacts/17384384677)
is the single-extraction package for the [current laptop check](M1_TESTING.md#current-laptop-check).
The [target decision](M1_OPERATION_OBSERVATION.md#decision-for-the-target)
selects one uncapped 1280 × 720 H2 diagnostic with directional preparation,
32³ mesh blocks, 16³ data blocks and one terrain worker.

## Package verification

[CI 50674013121](https://github.com/dponcho/voxel-survival-game/actions/runs/50674013121) used artifact
`16815123729` from the [verified release](M1_OPERATION_ROUTE.md#verified-controller-and-portable-build).
[The receipt](evidence/m1-hd620-check-2026-12-20.json) records the jobs,
source commit, member count, sizes and digests. A fresh extraction of the
download matched all 118 original player files and both wrapper files.
No engine process, re-export, native rebuild, pilot or additional terrain
observation ran in the packaging job. The Linux job passed 368 Python
tests and twelve native sanitizer suites. Windows passed all five packaging
tests, including the three that require Windows. Ordinary CI routing was
restored. The download expires January 19, 2027.

| File | SHA-256 |
| --- | --- |
| Cairn-HD620-Check.zip | `c7e228d15ee05f92f1f5a231ddc9e08b233bfefea14313b4e917276dd075daef` |
| Player/Cairn.exe | `e9ba4b04bfe7215840d988e205b69437beee95525e28a2a59ce72132bf9f5ed3` |
| Player/Cairn.pck | `50d2b330bc36a2b3abc435d304ee2581e11caecbc26fdcb86bc745d7e6710395` |
| Run-Cairn-Check.cmd | `07d441076ff0e40c785af642bff6070f5faa51033e32c66710be25feea69725c` |

CI `50673577599` withheld its package when the fixture compared literal
path strings. Windows supplied both an 8.3 alias and a long name for the
same directory. The launcher derives the absolute path from its location.
The corrected fixture checks the four arguments and report option, writes
through the supplied path and verifies the destination directory by identity.
The tests cover delayed GUI exit, empty files, partial results, previous
outputs, spaces, punctuation, non-ASCII paths and an unsupported equals sign.
Windows PowerShell compresses only the fresh report directory after exit.
The game can leave title controls visible under its diagnostic panel. No
interaction with them is needed.

## Review on return

Run `python tools/qa/hd620_report.py /path/to/Cairn-Report.zip`. Preserve the
original before any manual review. The reader checks one fixed directory,
release and PCK digests, embedded build, application intervals, full-height
movement, all three operation ledgers, edit outcomes and report finalization.
It retains every interval over 33,333 µs, nearest-rank raw percentiles and
the game's own reasons. An incomplete run is evidence to examine separately.
Never infer a passing zero from a missing metric or remove an unexplained miss.

A negative control using all 10,440 frame rows of the original headless
Windows release correctly returned `target_unverified`. The original
full-height code marks the experiment as unqualified even on a real display.
Check hardware, actual window, geometry, workload, worker count, AC power
and driver, then evaluate the [performance contract](../PERFORMANCE.md).
No single diagnostic establishes normal gameplay, physical presentation,
deferred renderer costs or shipping overhead. M1 remains blocked.
