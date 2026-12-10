# Round 30 — `k_event_wait_internal`

## Result

`0x0001dbfc` in `src/queue_scheduler.c` renamed to `k_event_wait_internal`; caller in `src/module_0001c000_0001dfff.c` (`FUN_0001dcb8`, a thin `options<<1` wrapper) updated.

The delegated audit for this address (batch `deleg_029bcb2b`) left it unresolved because it hadn't pulled `kernel/events.c` from the already-pinned Zephyr checkout within its time budget. Independently pulling that one file and comparing closed it out.

## Evidence

Raw Thumb and the decompiled body match Zephyr v3.2.0 `kernel/events.c`'s static `k_event_wait_internal(event, events, options, timeout)` field-for-field:

- `param_2==0` early-return 0 == upstream's `if (events == 0) return 0;`.
- `options & K_EVENT_WAIT_RESET` (tested via `param_3<<0x1e` sign-bit trick, i.e. bit 1) clearing `event->events` == upstream's reset branch.
- ANY/ALL branching on `options & K_EVENT_WAIT_MASK` (bit 0) == `are_wait_conditions_met()` inlined.
- `K_NO_WAIT` short-circuit on `param_5|param_6==0` (a 64-bit `k_timeout_t` split across a register pair, i.e. `CONFIG_TIMEOUT_64BIT`) == upstream's `K_TIMEOUT_EQ(timeout, K_NO_WAIT)` branch.
- `thread->events`/`thread->event_options` saved at struct offsets `+0x68`/`+0x6c` before calling `z_pend_curr(&event->lock, key, &event->wait_q, timeout)`.
- **Struct layout is byte-exact**: pinned `include/zephyr/kernel.h`'s `struct k_event { _wait_q_t wait_q; uint32_t events; struct k_spinlock lock; }` places `wait_q` at offset 0 (an 8-byte `sys_dlist_t`), `events` at offset 8, and `lock` at offset `0xc` — exactly the offsets used in the raw code (`param_1+8` for events, `param_1+0xc` for the spinlock, `param_1` itself passed as `&wait_q`).
- Return value `param_2 & uVar5` == upstream's `return rv & events;`.
- Raw objdump at `0x1dbfc`–`0x1dc80` confirms the BASEPRI-based non-SMP spinlock idiom (`mrs r1,BASEPRI` saved as `key`, restored unconditionally on all exit paths) and the stack-passed 64-bit timeout argument (`strd r9,r8,[sp]` before `bl z_pend_curr`), consistent with AAPCS double-word alignment pushing the 4th (64-bit) argument fully to the stack.

## Limits

Static/offline only. `k_event_wait_internal` is `static` in upstream Zephyr (internal linkage, no exported symbol) — named per the project's existing precedent for other static internal Zephyr functions (e.g. `unschedule_locked`). No device interaction, build, flash, commit, or push occurred.
