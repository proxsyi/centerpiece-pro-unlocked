# Round 6 parent verification: scheduler priority-helper candidate

Date of retrieval and verification: 2026-12-03 (UTC). Scope is static/local only. The source comparison is a candidate identity analysis, not proof of exact source provenance.

## Pinned artifacts and extraction

| Artifact | SHA-256 | Source/range | Extraction |
|---|---|---|---|
| Firmware image `cp-pro-mcu-0.6.2-362dfdd.bin` | `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` | Repository `firmware/` | `shasum -a 256`; raw Thumb disassembly with GNU objdump 2.47.20260726 |
| Zephyr v2.7.0 `kernel/sched.c` | `b97d07afd8ab441ec993ab8aff80082304a1f5c89443f61304bea6d758047849` | Official tag URL: `https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v2.7.0/kernel/sched.c`; `z_set_prio` function lines 756–780, byte offsets 19,409–20,034 (half-open) | Retrieved with `curl -fsSL`; hash computed on exact raw file; source excerpt read locally |
| Zephyr v3.2.0 `kernel/sched.c` | `8f756436d7041298a926630fc56b0c0dd21b6e3ff66bbfef42b67921d127516c` | Official tag URL: `https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/v3.2.0/kernel/sched.c`; `z_set_prio` function lines 885–909, byte offsets 22,535–23,114 (half-open) | Retrieved with `curl -fsSL`; hash computed on exact raw file; source excerpt read locally |
| Local newer Zephyr comparison `kernel/sched.c` | `660227863b977a7b7eb44e46052b2684487333da69cc89c8c8593ed509e485c1` | Checkout `b28c9f8c57d9915f66b4430d73e4bf6a61d3116e`; `z_thread_prio_set` lines 411–468 | Existing local reference symlink; read with `read_file`; checkout provenance is the repo commit, not the firmware's revision |

The official-source excerpt retained in this report is limited to each function signature, `bool z_set_prio(struct k_thread *thread, int prio)` (7 words). The full upstream files are **not** included in the repository; URLs, original SHA-256 hashes, line ranges, byte ranges, and extraction method are recorded so a reviewer can re-fetch and verify them.

## Independent firmware checks

- Full firmware listing was generated using `arm-none-eabi-objdump -D -b binary -marm -Mforce-thumb` (GNU Binutils 2.47.20260726); all listing lines matching `bl 0x1d3e4` were extracted and the three candidate call sites were inspected with surrounding instructions.
- At `0x13fa4`, the target's returned `r0` is copied to `r5`. At `0x13fee`, the returned `r0` controls a conditional branch into rescheduling. At `0x1404e`, `r0` and `r1` are loaded from context offsets `+8` and `+0x10`, respectively, immediately before the call; no setup for `r2`/`r3` is needed by the target, and its return is ignored before `z_unpend_first_thread`.
- Entry `0x1d3e4` is an actual two-argument wrapper: it compares signed `[r0+0x0e]` against `r1`, returns zero on equality, and otherwise branches to `0x145ec`.
- The ready path at `0x145ec` preserves the existing BASEPRI value, masks interrupts, mutates the ready-list links, stores the new priority, inserts into the ordered list, invokes `update_cache(1)`, restores BASEPRI, and returns one. The non-ready path writes the priority and returns zero. This control-flow summary is based on the instruction listing, not only Ghidra pseudocode.

## Disposition

The two-argument ABI, boolean scheduling result, ready-list reorder, cache refresh, and direct caller behavior all support the Zephyr `z_set_prio` *role*. The upstream v2.7.0 and v3.2.0 implementations both lack the target's early equal-priority return. Since that branch skips observable queue work and can change equal-priority ordering, it is not dismissed as a compiler artifact. Without an exact firmware source revision or another matching source variant that contains it, the identity is still insufficient for a source-symbol rename. Keep `0x0001d3e4` as `FUN_0001d3e4`; do not count it toward coverage.

No device was opened or commanded. No additional source, manifest, or firmware changes were made for this Round 6 investigation; the pre-existing local Round 5 source/manifest changes remain uncommitted. No commit or push occurred. The temporary full upstream downloads used to calculate hashes live under `/Users/cashm/.hermes/cache/scratch/cpro-priority-source-check/`, outside this repository.
