# Round 9 — Cortex-M CPU idle routine

**Date:** 2026-12-03  
**Scope:** static/offline firmware analysis only; no device interaction.  
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact mapping

| Firmware address | Name | Evidence |
|---|---|---|
| `0x0000c17c` | `arch_cpu_idle` | The 26-byte raw Thumb sequence exactly matches the Cortex-M mainline branch of Zephyr's `arch_cpu_idle` assembly in both pinned comparison tags. The function has no arguments; its caller at `0x1d3cc` (`idle`) ignores the return value. |
| `0x0001d3cc` | `idle` | Infinite loop: raise `BASEPRI` to `0x20` (the firmware's consistent `arch_irq_lock()`-equivalent constant, reused across other already-matched Zephyr functions), `ISB`, call `arch_cpu_idle()`, repeat. This is the simplified (no SMP, no `CONFIG_PM`, `CONFIG_PREEMPT_ENABLED` configuration) shape of Zephyr's `kernel/idle.c` `idle(void*,void*,void*)` thread entry; Ghidra inferred zero parameters because the body never reads its arguments. No static caller/thread-entry pointer to this address was found in the decompiled sources or as a raw little-endian Thumb-function-pointer constant anywhere in the firmware image (searched both 4-byte-aligned and unaligned); the entry is plausibly assigned via a literal pool inside a not-yet-decompiled initialization routine. |

Raw instructions at `0x0c17c`:

```text
cpsid i
movs/eors r0, r0
msr BASEPRI, r0
isb sy
dsb sy
wfi
cpsie i
isb sy
bx lr
```

The firmware caller at `0x1d3cc` sets `r2 = 32`, reads `BASEPRI`, writes `BASEPRI_MAX`, executes `ISB`, calls `0x0c17c`, and branches back to the start of its idle loop. The setup and use match the upstream idle path: mask interrupts, invoke CPU idle, then resume after an interrupt. The caller does not inspect `r0`, consistent with the upstream `void arch_cpu_idle(void)` ABI. The target's `eors r0,r0` leaves zero in `r0`, but that does not make the API return-valued; the reconstructed C signature was corrected to `void`.

## Pinned comparison references

These are comparison references, not proof of the firmware's exact Zephyr revision.

| Tag / commit | Source | SHA-256 | Relevant lines |
|---|---|---|---|
| `v2.7.0` / `3f826560aaf81a444018293bd6acce3c339fe150` | `arch/arm/core/aarch32/cpu_idle.S` | `dafcaf33098a5946055dc925e5ab89af38b58cc017a34d12747e405d383566ae` | `arch_cpu_idle` begins at 53; mainline sequence spans 65–110 |
| `v3.2.0` / `4256cd41df6c60f1832fd2deb14edc30ac7debab` | `arch/arm/core/aarch32/cpu_idle.S` | `31f59e18baf8592a0a6bb35cb2810b3e9fe4efe9a060622e7f370f70ba56c749` | `arch_cpu_idle` begins at 51; mainline sequence spans 63–108 |

The surrounding kernel idle-loop pattern also agrees: Zephyr `kernel/idle.c` takes the architecture interrupt lock and calls `k_cpu_idle()`; the firmware caller at `0x1d3cc` establishes the `BASEPRI_MAX` lock and calls the matched architecture routine. Pinned `kernel/idle.c` hashes: v2.7.0 `8509d185341b577a21ed5245eeb7a365c2da735b42fced0dee2ef889f9123af0` (relevant lines 88–99), v3.2.0 `1a12295b6b173b4e593ff33aa4d12b9810d495f9f30b3f66e0a15ad4acb7e3cd` (lines 57–86).

## Firmware byte-range identity

Ranges are zero-based offsets in the hash-pinned firmware image; Thumb mode was used for disassembly.

| Range | Size | SHA-256 |
|---|---:|---|
| `[0x0c17c, 0x0c196)` | 26 | `b5bde76dbafea9b0ba6c4f25528bf6cbd6f12e693b0b390003c7261c9b2a4f7e` |
| `[0x1d3cc, 0x1d3e4)` | 24 | `4b9f96b573f487a8856c322f04aa9975a7307809e8ebdf26224351a826b7ce22` |

## Disconfirming checks and limits

- The current firmware's exact Zephyr release/commit remains unknown; v2.7.0 and v3.2.0 are pinned comparison versions only.
- The decompiler had inferred a privilege check and a value-returning prototype. The raw target bytes contain the exact unconditional mainline idle instruction sequence, and the only direct caller ignores `r0`; the source reconstruction now follows that instruction-level evidence and upstream `void` prototype.
- No additional Cortex-M candidates from this audit batch were named. The reviewed `0xc0dc`, `0xc128`, `0xc198`, `0xd044`, and `0xd1c8` leads remain unresolved; similarity scores alone do not establish their identity.

## Verification boundary

`0x1d3cc` (`idle`) and `0x1d3b6` (`arch_is_in_isr`) are two additional named functions this round, on top of `0x0c17c` (`arch_cpu_idle`) from earlier in this round. `python3 tools/progress.py` reports 237/916 (25.87%); the source and manifest inventory reconcile exactly across all 916 addresses. The project counter classifies 17 `thunk_FUN_*` labels as named because they are not exact `FUN_########` placeholders. Excluding those thunk labels yields 220 descriptive names. Under the project metric, 221 more named labels are required to reach 50%; under the stricter non-thunk count, 238 more descriptive names are required. The unit test suite passes (1/1) and `git diff --check` passes. No firmware was built or flashed; no device command, commit, or push occurred.

## Exact mapping: `arch_is_in_isr`

| Firmware address | Name | Evidence |
|---|---|---|
| `0x0001d3b6` | `arch_is_in_isr` | Raw Thumb bytes `[0x1d3b6, 0x1d3c2)` (12 bytes) are exactly `mrs r0, IPSR; subs r0, #0; it ne; movne r0, #1; bx lr` — i.e. `return __get_IPSR() != 0`. This matches both pinned `arch/arm/include/aarch32/cortex_m/exc.h` implementations of `arch_is_in_isr` verbatim (`return (__get_IPSR()) ? (true) : (false);`, line 46–49 in both v2.7.0 and v3.2.0). Four direct callers (`rpc_registry.c:732`, `module_0000a000_0000bfff.c:63,70,752`, `module_00014000_00015fff.c:227`) all branch on the result to pick an ISR-safe vs. normal-context code path, matching upstream usage (e.g. the `module_0000a000_0000bfff.c:752` caller sits immediately before a direct call to the already-named `z_impl_k_sem_give`). |

Function byte range `[0x1d3b6, 0x1d3c2)`, 12 bytes, SHA-256 `57f4bb44a72c1a1e670fc8bc7937c21785be6c88d337af659c5b667978528975`.
