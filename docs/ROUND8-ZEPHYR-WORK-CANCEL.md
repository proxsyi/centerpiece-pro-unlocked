# Round 8 — Zephyr work-cancellation helpers

**Date:** 2026-12-03  
**Scope:** static/offline analysis only; no device interaction.  
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Verified mappings

| Firmware address | Name | Evidence |
|---|---|---|
| `0x1d422` | `flag_test_and_clear` | Reads a 32-bit flags word, clears `1 << bit`, returns the prior bit value. Callers at `0x1d438` and `0x1d464` use the helper as a bit test-and-clear. This matches Zephyr `kernel/work.c`'s helper in v2.7.0 and v3.2.0. |
| `0x1d456` | `notify_queue_locked` | Null-checks the queue, forms `queue + 0xe0`, passes `(wait_q, 0, NULL)` to `0x1d7ea`, and returns its boolean result. Raw caller `0x14134` passes the work queue after linking work into its pending list. Both pinned Zephyr `kernel/work.c` versions implement the same `queue != NULL` / `z_sched_wake(&queue->notifyq, 0, NULL)` helper; the queue's `notifyq` offset is consistent with the firmware's initialization and both pinned `struct k_work_q` layouts. |
| `0x1d464` | `cancel_async_locked` | Removes a queued work node using its queue's head/tail links, then returns `flags & 0xf`, adding the canceling bit when the work remains busy. Field offsets and effect order match the Zephyr helper in both pinned references. |
| `0x1d564` | `k_work_cancel` | Thumb instructions preserve the incoming work pointer in `r0`, raise BASEPRI to 32, issue ISB, call `0x1d464`, restore BASEPRI, issue ISB, and return the helper result in `r0`. This matches the Zephyr public `k_work_cancel` wrapper. |
| `0x1d7ea` | `z_sched_wake` | Takes a wait-queue pointer, return value, and swap-data argument; selects the first waiting thread, writes the two return fields, unpends it, aborts its timeout, readies it, and returns whether a thread was woken. Its field offsets, result, call sequence, and lock/BASEPRI behavior match the pinned Zephyr `kernel/sched.c` implementation. |

The caller at `0x3184` invokes `0x1d564` on five distinct work-item globals. Another source call site invokes it with `DAT_00006bb8`. These pointer arguments are consistent with the `struct k_work *` ABI. The `k_work_cancel` wrapper/helper distinction is corrected across source, call sites, and manifest; the queue-notification and scheduler-wake names are reconciled as well.

## Pinned comparison references

Read from the official Zephyr repository at `https://github.com/zephyrproject-rtos/zephyr.git`:

- Tag `v2.7.0`, commit `3f826560aaf81a444018293bd6acce3c339fe150`, `kernel/work.c` blob `6682b97a07e3026d140b2277aa9f936aed70e913`, file SHA-256 `498dd9705d55ab4e29304fd61dc69ca01b55b270185deb740de181e7430f9bcf`. Relevant lines: `flag_test_and_clear` 39, `cancel_async_locked` 472, `k_work_cancel` 524, `unschedule_locked` 899, `k_work_cancel_delayable` 1003.
- Tag `v3.2.0`, commit `4256cd41df6c60f1832fd2deb14edc30ac7debab`, `kernel/work.c` blob `6ef001f24b49c71d1a75a845ac5ffdd0e265640d`, file SHA-256 `4cd07ae62b80ad5e8e56018a91f7658bd656be19ae47d55fb790451e3fe931fa`. Relevant lines: `flag_test_and_clear` 39, `cancel_async_locked` 491, `k_work_cancel` 543, `unschedule_locked` 915, `k_work_cancel_delayable` 1019.

The verified `notify_queue_locked` call at `0x1d456` passes the queue's `notifyq` pointer and `(0, NULL)` to `z_sched_wake` at `0x1d7ea`. The firmware's `k_work_queue_start` initialization places the pending list at `+0xd8`, initializes the notification wait-queue head at `+0xe0`, the drain queue at `+0xe8`, and the flags at `+0xf0`; these offsets align with the pinned `struct k_work_q` field order. In v2.7.0 and v3.2.0, `notify_queue_locked` is at `kernel/work.c:221`, and `z_sched_wake` is at `kernel/sched.c:1649` and `:1868`, respectively. The pinned `struct k_work_q` definitions are in `include/kernel.h:3633` (v2.7.0, `notifyq` at 3645) and `include/zephyr/kernel.h:3811` (v3.2.0, `notifyq` at 3823). SHA-256 values for those scheduler and header files: v2.7.0 `kernel/sched.c` `b97d07afd8ab441ec993ab8aff80082304a1f5c89443f61304bea6d758047849`, `include/kernel.h` `78648d09ac716fecd1f6c8d6940a78f406efc29a8fab0a53884a3472197cb87a`; v3.2.0 `kernel/sched.c` `8f756436d7041298a926630fc56b0c0dd21b6e3ff66bbfef42b67921d127516c`, `include/zephyr/kernel.h` `3aba3c2301cfef6791544b522f107f0395670142eb89720c2fd3a059ce6b3360`. `z_sched_wake`'s pinned source selects the best priority waiter; the firmware reads the priority-ordered wait-queue head directly, then stores the return values, unpends it, aborts its timeout, readies it, and returns whether it woke one. The firmware's `add_to_waitq_locked` at `0x1d5fa` orders waiters by the priority byte, which supports the head-selection equivalence. Its raw stores (`r1` to thread offset `+0x8c`, `r2` to `+0x14`) correspond to `arch_thread_return_value_set` and `thread->base.swap_data` in `z_thread_return_value_set_with_data`: v2.7.0 `kernel/include/kernel_internal.h:131-137`, SHA-256 `9d8488f3510df6cc59a121d2abe6102dc77632760e954ea9905c2b02b86d9116`; v3.2.0 lines `134-140`, SHA-256 `8a18345c1e944d040b44ea003f64127a277c06fd8f43cf6fb11f2bdeb4c31f18`.

**Thread-field layout cross-check (independent review follow-up).** In the firmware, `arch_new_thread` at `0x0c09c` zeros `thread + 0x88`; the Cortex-M context-save path uses architecture slots beginning at `+0x90`. Both pinned AArch32 headers define `_thread_arch.basepri` at relative offset `0` and `swap_return_value` at `+4` (`include/arch/arm/aarch32/thread.h:60-66`, v2.7.0 SHA-256 `0159300ff4285b30e5e6e1ec23e51d6c4650d3968ce1c9d035958ab1d8573e06`; `include/zephyr/arch/arm/aarch32/thread.h:60-66`, v3.2.0 SHA-256 `55cdcab5e26dcc1b7942a3c8e53de89e9378fc35fa291b7f282885e6ef6b9dcb`). This makes the firmware store at `thread + 0x8c` consistent with `arch.swap_return_value`. The two kernel headers also define `swap_data` as a member of `_thread_base` (`include/kernel/thread.h:43-113`, v2.7.0 SHA-256 `7d3b7ed87428b45d1cd7f2d47007d5db038296f4e33a22b4254d9599b5161df1`; `include/zephyr/kernel/thread.h:57-127`, v3.2.0 SHA-256 `f0b9460ab1abf5264ebfb999e39540e6fb017104a261f6e73a8be4b9df66e7bd`), consistent with the firmware's separate store at `thread + 0x14`. The comparison build's generated `offsets.h` places `thread.arch` at `+0xb0` under a different configuration; it is not used as firmware-specific absolute-offset evidence. This resolves the independent review's field-layout caveat for the two stores, without establishing the firmware's exact Zephyr revision.

The two `kernel/work.c` snapshots agree on the cancellation, notification, and wrapper shapes; the exact byte ranges and source hashes are recorded here. These matches support the symbol identities but do **not** establish the firmware's exact Zephyr revision.

## Firmware byte-range identity

Ranges use the raw image's zero-based offsets; Thumb mode was used for disassembly. SHA-256 was recomputed from the pinned firmware bytes on 2026-12-03:

| Range | Size | SHA-256 |
|---|---:|---|
| `[0x1d422, 0x1d438)` | 22 | `3743791bc895f1170736ce6578080e308fe2cb499671e4869d934683b4b9175c` |
| `[0x1d456, 0x1d464)` | 14 | `4a9d7d3dcf8b62a7f7f647002e1c01ec5397d67f41d9f7b1fd65c27f77b772fb` |
| `[0x1d464, 0x1d4ca)` | 102 | `be006fba2aa6b5cff0fa0d358ae8120a3dc9b3d3146d8dbc6b26b9864e894647` |
| `[0x1d564, 0x1d584)` | 32 | `0261982eb60475bff3d6bf0d35acc87f2ca23d2ad0c97257c6690e35f2ecaa3a` |
| `[0x1d7ea, 0x1d832)` | 72 | `a512bc4f99ba82dd1cd69810e229aa0d7642702820d5e1cce4fca3881d953d00` |

## Deliberately unresolved

- `0x1d438` clears the delayed-work bit and calls `z_abort_timeout`, returning whether that abort returned zero. This is consistent with Zephyr's `unschedule_locked` role, but the pinned v2.7.0/v3.2.0 helper returns whether the delayed bit was set. Kept as `FUN_0001d438` rather than forcing an exact symbol.
- `0x1d59c` composes that timeout path with the confirmed cancellation helper under a BASEPRI lock, so delayable-work cancellation is a plausible role. Its caller at `0x170e4` compares the returned work-state flags against `-0x77`, which is outside the helper's `0..15` result range. Kept as `FUN_0001d59c` pending explanation of the caller/result mismatch.

## Verification boundary

Progress is generated from source definitions and the manifest by `python3 tools/progress.py`. This round makes four previously unnamed definitions named (`0x1d422`, `0x1d456`, `0x1d464`, `0x1d7ea`) while correcting the prior `0x1d564` attribution; the denominator is unchanged. Verified progress is 234/916 (25.55%); 224 more names are required to reach 50%. No firmware was built or flashed, and no device command was sent.
