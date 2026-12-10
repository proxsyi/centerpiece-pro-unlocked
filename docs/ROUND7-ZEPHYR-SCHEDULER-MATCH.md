# Round 7 — Zephyr scheduler and semaphore matches

**Status:** local-only, static analysis; 2026-12-03. No device commands, firmware writes, commit, or push.

## Result

The project counter now reports **229/916 named functions (25.00%)**, up from the previously verified 213/915 snapshot. Fifteen existing `FUN_*` definitions received names and one 8-byte callback wrapper at `0x0001d6de` was added as a named definition. The denominator therefore increased by one. The project unit test passed (1/1); `tools/progress.py`, `tools/treemap.py`, and `git diff --check` completed successfully.

`MANIFEST.csv` now matches all **916** source address/name/size entries, with zero mismatches. This also corrected the five prior stale rows at `0x0001d542`, `0x0001d878`, `0x0001d8ac`, `0x0001d93a`, and `0x0001d952`.

## Names applied

| Address | Bytes | Name | Structural evidence in the firmware |
|---|---:|---|---|
| `0x00014098` | 72 | `z_impl_k_sem_give` | Semaphore count/limit handling and waiter handoff. |
| `0x00014414` | 110 | `move_thread_to_end_of_prio_q` | Removes/requeues a ready thread at its priority-queue tail and refreshes the scheduler cache. |
| `0x0001469c` | 56 | `z_impl_k_thread_resume` | Clears suspended state, readies the thread when eligible, and follows the reschedule path. |
| `0x000146d8` | 114 | `z_impl_k_thread_suspend` | Timeout/state handling and scheduler removal/cache update match the suspend path. |
| `0x000147ac` | 120 | `z_impl_k_yield` | Equal-priority ready-queue reordering followed by rescheduling. |
| `0x00014828` | 124 | `z_tick_sleep` | Tick-duration sleep/timeout path. |
| `0x000148b0` | 44 | `z_impl_k_sleep` | Public sleep wrapper and timeout conversion. |
| `0x0001d3f4` | 14 | `z_impl_k_mutex_init` | Initializes mutex fields and linked-list sentinels. |
| `0x0001d402` | 32 | `z_impl_k_sem_init` | Validates initial count against limit; initializes count, limit, and wait-queue state. |
| `0x0001d5c4` | 16 | `sys_dlist_remove` | Loads neighboring links, reconnects them, and clears the removed node links. |
| `0x0001d5d4` | 20 | `unpend_thread_no_timeout` | Unlinks the thread, clears the pending bit, and clears its wait-object pointer. |
| `0x0001d5e8` | 18 | `z_sched_prio_cmp` | Signed priority comparison and difference result. |
| `0x0001d66a` | 36 | `z_unpend_thread_no_timeout` | Guarded wrapper around the no-timeout unpend helper. See the version caveat below. |
| `0x0001d6de` | 8 | `z_thread_timeout` | Sets `r1=1`, subtracts `0x18` from `r0`, then tail-branches to `0x0001d68e`; see the callback evidence below. |
| `0x0001d6e6` | 46 | `z_unpend1_no_timeout` | Selects the first eligible wait-queue thread and unpends it without timeout processing. |
| `0x0001d7a8` | 32 | `z_unpend_all` | Walks the wait list, unpends each thread, and readies it. |

These mappings were evaluated from the firmware's decompiled bodies and callers against the relevant functions in official Zephyr v2.7.0 and v3.2.0 source snapshots. The guarded wrapper at `0x0001d66a` was additionally compared with the pinned official checkout commit noted below because that guard is absent from the two tags. The exact Zephyr revision used to build the firmware is **not established**; these are high-confidence symbol/role matches, not proof of exact source provenance or runtime execution. Hashes, source locations, and bounded disassembly evidence are in [`research/round7-zephyr-scheduler-20261203/EVIDENCE.md`](../research/round7-zephyr-scheduler-20261203/EVIDENCE.md).

### Version-specific branch guard

At `0x0001d66a`, Thumb instructions load the thread's wait-object field at `+8`, skip the helper call when it is zero, and otherwise call `0x0001d5d4`. That guard is absent from the checked v2.7.0/v3.2.0 inline wrapper bodies. It is present in the official Zephyr checkout pinned at commit `b28c9f8c57d9915f66b4430d73e4bf6a61d3116e` (`kernel/sched.c`, lines 301–308; file SHA-256 recorded in the evidence file). This supports the wrapper's symbol role while leaving the firmware's exact source revision unknown.

### Deliberately left unnamed

`0x0001d74c` remains `FUN_0001d74c`: its observed 48-byte body conditionally invokes the unpend helper but does not perform the timeout-abort operation present in the checked v2.7.0/v3.2.0 `z_unpend_thread` implementations. The exact symbol is unresolved, so it was not renamed to improve the count. The earlier `0x0001d3e4` priority helper also remains unnamed as documented in Round 6.

## Validation and limits

- Raw firmware: 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`; analysis used Thumb mode and image/file-offset mapping. Cited byte-range hashes were recomputed after the source edits.
- `python3 -m unittest discover -s tests -v`: **1 test passed**.
- `python3 tools/progress.py`: **229/916 (25.0%)**.
- `python3 tools/treemap.py`: generated the 21-module dashboard.
- `git diff --check`: passed.
- No target runtime test or firmware build was performed. The generated commit-history series remains commit-derived and ends at `f99f986`; no commit was created for this local-only checkpoint.
