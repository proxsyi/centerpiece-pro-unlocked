# Round 6: Zephyr scheduler priority-helper candidate

## Status

`0x0001d3e4` remains `FUN_0001d3e4` and is **not counted as named**. Static behavior strongly matches Zephyr's priority-setting utility, called `z_set_prio` in Zephyr v2.7.0 and v3.2.0, but the firmware has an unexplained equal-priority fast path not present in either reference. The exact firmware Zephyr revision is unknown. Do not rename on the current evidence.

## Firmware evidence

The analyzed image is `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Thumb-mode disassembly (zero-linked image assumption) shows:

- At `0x1d3e4`, load signed priority byte `[r0 + 0x0e]`, compare with `r1`; if equal, return `0`. Otherwise tail-branch to `0x145ec`.
- At `0x145ec`, the routine saves/masks/restores `BASEPRI`. It treats a thread as ready when the tested state bits at `+0x0d` are clear and the pointer at `+0x18` is null. A non-ready thread gets its signed priority byte at `+0x0e` updated and returns `0`. A ready thread is removed from the linked ready list, assigned the requested signed priority, inserted in priority order, calls `update_cache(1)` at `0x14662`, and returns `1`.
- Three direct call instructions in valid code paths were confirmed: `0x13fa4`, `0x13fee`, and `0x1404e`. The first preserves the boolean return in `r5`; the second tests it before a reschedule path. At `0x1404e`, the actual argument registers are `r0 = *(param + 8)` and `r1 = *(param + 0x10)`; the return is followed by `z_unpend_first_thread`. Although Ghidra prints five arguments at this last call, the raw instructions set only the two relevant argument registers, and the target reads only `r0`/`r1`.

These call sites resolve the earlier apparent ABI discrepancy: the helper is invoked as a two-argument function, and its return participates in later scheduling. This is strong evidence for its *role*, not proof of an exact original symbol.

## Upstream comparisons

- Zephyr v2.7.0 `kernel/sched.c`, `z_set_prio`, lines 753–780: ready threads are dequeued, reprioritized, requeued, and cause `update_cache(1)`; non-ready threads have their priority assigned directly; the function returns whether later scheduling is needed.
- Zephyr v3.2.0 `kernel/sched.c`, `z_set_prio`, lines 882–909: the same core contract and ready/non-ready behavior.
- The local newer comparison checkout (commit `b28c9f8c57d9915f66b4430d73e4bf6a61d3116e`; `sched.c` SHA-256 `660227863b977a7b7eb44e46052b2684487333da69cc89c8c8593ed509e485c1`) calls the corresponding helper `z_thread_prio_set` at lines 411–468 and includes SMP/pending-thread cases absent from the firmware.

The target's equal-priority branch at `0x1d3e4` returns before taking the critical section or touching the ready queue. Neither pinned older upstream function has that branch. It is behaviorally meaningful for an already-ready thread because the upstream body requeues it even when the new priority equals the old one. The branch could reflect a firmware-specific edit or a different revision, but the current artifacts do not resolve which. Therefore, the exact upstream identity remains unproven and the `FUN_` name is retained.

## Verification limits

- Static disassembly and source comparison only; no runtime or device operation.
- The image's zero-linked Thumb mapping is the repository's established analysis assumption, not independently re-proven here.
- The upstream sources are comparison baselines, not evidence of the firmware's exact Zephyr release.
- Exact struct provenance and the source/version responsible for the equality fast path remain unresolved.
- REA cross-reference service was not used; direct calls were enumerated from a full-image `objdump` listing and validated in surrounding instruction sequences.

Detailed hashes, source offsets, and extraction records: `research/round6-zephyr-priority-20261203/PARENT-VERIFICATION.md`.

No source or manifest rename was made. No device operation, commit, or push occurred. The named-function progress remains 198/914 (21.66%), 31 additional names short of the 25% threshold.
