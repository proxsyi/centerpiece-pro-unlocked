# Progress

Live, mechanically-generated metrics for this project — run `python3
tools/progress.py` to refresh. Nothing in the table below is hand-typed; the
script reads `src/*.c` and the fixed command/flash totals it declares and
regenerates this block. See [`ROADMAP.md`](ROADMAP.md) for the six-phase
plan these numbers feed into, and `progress.json` for the machine-readable
version.

Two caveats, stated the same way the numbers are measured:
- **"Functions reconstructed with real names"** measures how much of the
  decompiled pseudocode has been understood well enough to name, not how
  much is buildable. See [`ROADMAP.md`](ROADMAP.md) phase 1.
- **"Write-class operations tested"** is deliberately kept at `0` until one
  is separately, explicitly authorized — see
  [`docs/UPDATE-READINESS.md`](docs/UPDATE-READINESS.md). A rising number
  here is the leading indicator for phases 4 and 5.

<!-- PROGRESS:AUTO:START -->
_Snapshot generated 2026-12-01T19:28:19+00:00 at commit `76a82ae` by `tools/progress.py`. Re-run the script to refresh; don't hand-edit this block._

| Metric | Progress | % |
|---|---|---:|
| Firmware functions reconstructed with real names | 18 / 868 | 2.07% |
| Normal-mode commands confirmed live on hardware | 7 / 38 | 18.42% |
| Flash contents backed up & hash-verified | 259,584 / 262,144 bytes | 99.02% |
| Write-class operations tested on hardware | 0 / 10 | 0.0% |

<!-- PROGRESS:AUTO:END -->
