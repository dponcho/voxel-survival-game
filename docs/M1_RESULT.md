# M1 result: the engine is good enough

Decided 2026-12-21. **M1 passes**, judged on whole-frame performance, memory and
missing terrain. The profile is 32³ render regions with one terrain worker.

## What changed

M1 had been blocked for nearly three months. Its limit of 0.75 ms for a single terrain
operation and its 1% limit on the cost of measuring were being applied as if they
decided the milestone. PERFORMANCE.md always described its smaller time budgets as
engineering starting points and the whole frame as authoritative. On December 21 the
user chose to judge M1 on the whole frame. The smaller limits still pace the work and
are reported when exceeded.

## Evidence from the target laptop

All runs used exported release builds on the Core i7-7600U with HD Graphics 620 at
1280 × 720.

| Run | Average fps by scenario | Slowest frame | Late frames | Peak private memory |
| --- | ---: | ---: | ---: | ---: |
| September 25, 32³, one worker | 226–264 | 15.6 ms | 0 | 179 MiB |
| September 25, 32³, one worker, second run | 234–265 | 15.8 ms | 0 | 179 MiB |
| September 25, 16³, one worker | 242–266 | 15.4 ms | 0 | 180 MiB |
| September 25, 32³, two workers | 232–269 | 17.5 ms | 1 | 181 MiB |
| September 25, 16³, two workers | 240–262 | 13.7 ms | 0 | 180 MiB |

In both runs of the chosen profile every gameplay scenario, including the heavy ones,
stayed inside the 60 fps deadline, and the player was never held back by missing terrain.
With vertical sync on, the longest frame was 22.3 ms, so by the rule in
[PERFORMANCE.md](../PERFORMANCE.md) no screen refresh was missed.
Single terrain uploads of up to 12 ms were recorded, all before measured play began. See
the [reviewed September reports](https://github.com/dponcho/voxel-survival-game/blob/0ead1cf93c0169d0cf6716bac41703a0ab0a23e1/docs/M1_TARGET_REVIEW.md).

On December 20 the same profile ran a heavy route through full-height terrain. It met
the 30 fps deadline and the coverage, edit and resource checks. It did not measure
ordinary play. The laptop's raw numbers from that run are private and are not in the
repository. See the [archived summary](https://github.com/dponcho/voxel-survival-game/blob/0ead1cf93c0169d0cf6716bac41703a0ab0a23e1/docs/M1_HD620_CHECK.md#target-review).

## Why this profile

Every profile was far inside the limits. 16³ regions ran a few percent faster, but seeing
the full height of the world takes about 3,400 of them, against a limit of 512. 32³
regions fit. A second worker gave no clear gain and the only late frame.

## What it does not prove

- The September terrain was simple, and the laptop has not run the generated hills yet.
  They should not be heavier to draw. The check's route reaches 190 draw calls and 136,000
  triangles, against 213 and 189,000 in September's heaviest scene.
- There was no saving, lighting, wildlife or weather. Each will use some of the margin.
- Two hours of play, heat and battery power are untested.

**Performance check** in the main menu answers the question again whenever a milestone
changes the cost of a frame. M8 still needs three passes of the final build.

## Kept for reference

The experiments, evidence files and their tools stay on the branch
`codex/m1-engine-proof`, at [commit 0ead1cf](https://github.com/dponcho/voxel-survival-game/tree/0ead1cf93c0169d0cf6716bac41703a0ab0a23e1).
Nothing in the current branch depends on them.
