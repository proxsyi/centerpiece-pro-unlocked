# Summary

**What it is.** `report/tools/` is a Python signature matcher: it compiles reference libraries (littlefs, NXP mcux-sdk LPC55S69 drivers, FreeRTOS-Kernel) for Cortex-M33 Thumb at four optimisation settings, reduces each function — and each firmware function cut from the `.bin` via `MANIFEST.csv` — to a register-agnostic mnemonic+constant token stream, scores all pairs (LCS Dice + IDF-weighted distinctive-constant evidence), applies a tuned decision rule and writes the reports.

**Re-run.**
```sh
cd <sandbox>
bash report/tools/run_all.sh        # compile refs, tokenize, score, tune, write reports (~1 min)
python3 -I report/tools/report.py --show 0x1c3e0   # raw disassembly of a firmware function + its best match
```
Needs only `python3` (stdlib) and `arm-none-eabi-gcc/objdump`. Intermediate caches live in `report/work/`.

**Measured on the known-true set (the 18 rows of the three MATCH reports).**

- Documented symbol ranked top-1: **17/18**; accepted as HIGH with the right symbol: **13/17** (recall 76%, one disputed row excluded).
- Wrong-symbol HIGH on those: **0**. HIGH on 18 known-different firmware functions: **0**. Wilson 95% upper bound on FP rate over those 35 labeled functions: 10% — small sample.
- Larger synthetic self-test (different optimisation level, 459 symbols): precision 98.8%, recall 55%.
- Thresholds were tuned on these same sets: numbers are optimistic.

**Disagreement with an existing report.** `0x1c6e0`, documented as `lfs_bd_crc`, matches upstream `lfs_dir_commitprog` (Dice 1.00); hand inspection of the machine code agrees with the tool. Not overridden — flagged in FINDINGS.md §1 for the owner.

**Result.** **64 new high-confidence candidate matches** (firmware functions with no upstream name today), plus 14 re-confirmations of already-named functions; 154 lower-confidence leads in CANDIDATES.md. By library: littlefs=41, mcux-sdk=23.

**Confidence, honestly.** Medium-high for the littlefs / clock / SCTimer / USART / LPADC matches that combine a high Dice with many shared distinctive constants; lower for short functions (<30 tokens) and for any match whose evidence column is near 0. Nothing here has been human-verified or checked against a call graph or data tables. No FreeRTOS, Zephyr or CMSIS-RTX match was established (Zephyr/RTX were not compilable from the local clones; see FINDINGS.md §5).

**Process notes.** Python was used (as the task specified) although the global coding rules prefer Rust by default; no VCS commands were run. The global rules' release/version/tag requirements were not applied: this is a throwaway sandbox with no repository.

