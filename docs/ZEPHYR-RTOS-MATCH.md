# RTOS kernel identity, resolved: Zephyr (correcting an earlier "FreeRTOS-shaped" finding)

**Status: superseded.** `docs/FREERTOS-QUEUE-MATCH.md` concluded the queue-send primitive at
`0x13dc4` was "FreeRTOS-shaped, not Zephyr-shaped" by comparing it only against FreeRTOS's
`xQueueGenericSend` and Zephyr's `k_queue` (a linked-list structure, which correctly does not
match). That comparison never checked Zephyr's **other** message-queue type, `k_msgq`, which *is*
a byte-ring-buffer with a near-identical field layout to FreeRTOS's — the gap was in which Zephyr
primitive got checked, not evidence against Zephyr itself. This document corrects that.

## How this was resolved

A second automated signature-matching round (sandboxed Claude Code subprocess, no device/repo
write access, same rules as the first round) got Zephyr's RTOS kernel and Cortex-M33 architecture
code to actually **compile** standalone (hand-written Kconfig/devicetree/offsets stubs — no
Zephyr SDK, no network) and re-scored every firmware function against it, FreeRTOS, and
Eclipse ThreadX together, using the same scorer/threshold as the first round's confirmed matches.
Result: Zephyr fits at the instruction level in the context-switch handler, the SVC handler, the
interrupt-init routine, and the message-queue put path — the exact four things earlier manual
research (session history) had flagged as unresolved or wrongly attributed. Full per-instruction
evidence and the tool's own self-reported caveats: the sandbox's `report/FINDINGS_ROUND2.md`
(reproduced in `research/zephyr-rtos-match-20261202/` in this repo).

## Hand-verified matches (read against raw Thumb disassembly, not tool output alone)

| Address | Name applied | Zephyr source | Evidence |
|---|---|---|---|
| `0x0000be74` | `z_arm_interrupt_init` | `arch/arm/core/cortex_m/irq_init.c` | Dice 0.97; loop bound `cmp #0x3c` (60) matches `CONFIG_NUM_IRQS`; `NVIC_SetPriority` inlined |
| `0x0000bf44` | `z_arm_pendsv` | `arch/arm/core/cortex_m/swap_helper.S` | Dice 0.60 (next-best anywhere: 0.38); full lazy-FPU classic PendSV sequence incl. `_kernel.cpus[0].current = _kernel.ready_q.cache`, ICSR `PENDSVCLR` write, TLS-pointer swap |
| `0x0000bfdc` | `z_arm_svc` | `arch/arm/core/cortex_m/svc.S` | Dice 0.97; Zephyr's distinctive dead `beq.n +0` and `[stacked_pc-2]` SVC-number fetch both present; firmware passes 2 args to `z_do_kernel_oops` vs. reference's 3 → **firmware predates `refs/zephyr`'s `4.5.99-dev`**, exact version undetermined |
| `0x00013dc4` | `z_impl_k_msgq_put` | `kernel/msg_q.c` (inlines `put_msg_in_queue`) | Field layout `msg_size/buffer_start/buffer_end/write_ptr` at `+8..+0x20` matches `struct k_msgq` exactly; full-queue-no-wait return `-ENOMSG` (-35), **not** FreeRTOS's `errQUEUE_FULL` (0) — this is the discriminator the earlier doc missed; full-queue-wait path calls `z_pend_curr`; wakeup path fires `z_handle_obj_poll_events(K_POLL_STATE_MSGQ_DATA_AVAILABLE)`, which FreeRTOS queues have no equivalent of |
| `0x0001d5fa` | `add_to_waitq_locked` | `kernel/sched.c` | Dice 0.92; `_THREAD_PENDING` state-bit set, priority-ordered `sys_dlist` insert matching inlined `z_priq_simple_add` |

**What corrected the original mistake:** FreeRTOS's `Queue_t` keeps its three counters at
`+0x38..+0x40`; the firmware's match is at `+8..+0x20` — distinguishable once Zephyr's `k_msgq`
(not `k_queue`) was the actual comparison target.

## Additional matches (tool `HIGH`, cross-corroborated by direct call relationships)

Applied with the same confirmed-match confidence because they call into, or are called by, the
hand-verified set above with argument shapes that line up exactly (not standalone tool output):

| Address | Name applied | Zephyr source |
|---|---|---|
| `0x0000c09c` | `arch_new_thread` | `arch/arm/core/cortex_m/thread.c` — initial stack-frame builder; `xPSR=0x1000000` (Thumb bit), clears `thread+0x88` (`swap_data`, same field `z_impl_k_msgq_put` writes) |
| `0x00013bec` | `k_mem_slab_alloc` | `kernel/mem_slab.c` |
| `0x00013ccc` | `z_impl_k_thread_create` | `kernel/thread.c` |
| `0x000140e4` | `z_impl_k_sem_take` | `kernel/sem.c` |
| `0x00014134` | `submit_to_queue_locked` | `kernel/work.c` |
| `0x000141f4` | `k_work_queue_start` | `kernel/work.c` |
| `0x00014dcc` | `z_impl_k_poll` | `kernel/poll.c` — calls `register_events`/`clear_event_registrations` below exactly where the Zephyr source does |
| `0x0001d584` | `k_work_init_delayable` | `kernel/work.c` |
| `0x0001d98c` | `clear_event_registrations` | `kernel/poll.c` |
| `0x0001da4c` | `register_events` | `kernel/poll.c` |
| `0x0001db3a` | `signal_poll_event` | `kernel/poll.c` |

16 renames total this pass (5 hand-verified + 11 above). A further ~5 tool-flagged candidates in
the same address cluster (`0x13c48`, `0x13e74`, `0x13f28`, `0x14134`'s neighbour `0x143d8`,
`0x14d70`) scored below the margin bar used here (<0.18) and were **left unrenamed** — documented
as leads in `research/zephyr-rtos-match-20261202/CANDIDATES_ROUND2.md`, not matches.

## What this does and does not establish

- **Establishes:** the firmware's RTOS kernel is Zephyr, specifically an **older** version than
  `refs/zephyr`'s `4.5.99-dev` HEAD (per the `z_arm_svc`→`z_do_kernel_oops` argument-count
  difference) — consistent with the legacy-build string tag `0.5.3-5c94586` found separately in
  the flash backup's tail region (`docs/LEGACY-BUILD-BACKUP-TAIL.md`), though that tag is from an
  *older firmware generation*, not proven to be this exact Zephyr version.
- **Does not establish:** the exact Zephyr release/commit. Does not establish ZMK on top of
  Zephyr for the *current* `0.6.2` build (only inferred by product continuity with the legacy
  build's confirmed ZMK symbols) — this file is about the kernel layer only.
- **Supersedes:** `docs/FREERTOS-QUEUE-MATCH.md`'s "FreeRTOS-shaped, not Zephyr-shaped" conclusion
  for `0x13dc4` specifically. That file is kept for its honest record of the investigation and
  now cross-references this one; it is not deleted.
