# Round 26 — Zephyr static-thread initialization and uptime ticks

Applied two exact matches in `queue_scheduler.c`:

- `0x00013d24` → `z_init_static_threads`. Matches both pinned Zephyr v2.7.0/v3.2.0 `kernel/thread.c`: iterates static-thread records with the 48-byte stride, calls `z_setup_new_thread` with the 10 initialization fields, stores each record into the thread's `init_data`, locks scheduling, starts immediate threads or schedules delayed starts, then unlocks. **Historical caller note:** at the Round 26 checkpoint no direct caller was found in the decompiled source/call scan. Rounds 246–248 later established a candidate-static caller: thread setup passes entry `0x13a08` through `z_thread_entry` to `BLX r5` at `0x9f14`, and the candidate entry contains `BL 0x13d24` at `0x13a20`. This does not prove startup, thread execution, or initializer invocation on hardware.
- `0x0001d8a4` → `z_impl_k_uptime_ticks`. Raw Thumb is a no-argument call to the already-named `sys_clock_tick_get` followed by a register-preserving return. That exactly matches the pinned Zephyr v2.7.0/v3.2.0 `kernel/timeout.c` implementation `return sys_clock_tick_get();`. Corrected the decompiler's lost 64-bit return type; both real callers consume the result.

The earlier batch suggested `0x000139a4` as `z_sys_init_run_level` and `0x00013ad0` as `z_cstart`; both were independently rejected rather than added. `0x000139a4` resembles Zephyr's init-entry traversal and status updates, but makes an additional `FUN_00017b88(iVar4)` call on each entry that has no corresponding operation in the pinned implementations. `0x00013ad0` performs startup work resembling `z_cstart`, but invokes init levels 1 and 2 before `z_sched_init`, unlike the pinned `z_cstart` order. Both remain `FUN_` until the differences are resolved against an exact source implementation.

The adjacent `0x0001d68e` routine was **not** renamed: despite a prior proposal, its two-argument ABI and behavior do not match the pinned one-argument `z_thread_timeout`; the already-named wrapper at `0x0001d6de` performs the timeout-pointer-to-thread conversion.

Progress: 395/916 (43.12%). Validation: progress script passed, Python unit tests 1/1 passed, `git diff --check` clean. Source/manifest reconciliation: 916 entries in each, zero missing, extra, or mismatched names; zero stale old-name tokens for these changes.

Static/offline only; no firmware build, device interaction, or flash.
