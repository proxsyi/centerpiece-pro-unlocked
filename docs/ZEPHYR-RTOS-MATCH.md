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
| `0x0000c17c` | `arch_cpu_idle` | `arch/arm/core/aarch32/cpu_idle.S` | Exact raw Thumb sequence (`cpsid i`, clear `BASEPRI`, `isb`, `dsb`, `wfi`, `cpsie i`, `isb`, return) matches both pinned v2.7.0 and v3.2.0 assembly; caller `0x1d3cc` raises `BASEPRI_MAX` then calls it in an idle loop, with no return-value use |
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
| `0x0000c09c` | `arch_new_thread` | `arch/arm/core/cortex_m/thread.c` — initial stack-frame builder; `xPSR=0x1000000` (Thumb bit), clears the first word at `thread+0x88`, consistent with the Cortex-M thread-architecture block. It is not `swap_data`; in both pinned AArch32 headers `basepri` is the first `_thread_arch` field and `swap_return_value` follows at relative `+4`. |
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

## Strong but unresolved lead: `0x0000c128`

`0x0000c128` remains `FUN_0000c128`; the evidence strongly resembles Zephyr's
`arch_switch_to_main_thread`, but an additional target-specific side effect and return path are not
explained well enough for an exact rename.

- Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256
  `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Function bytes `[0x0c128, 0x0c170)`, 72 bytes, SHA-256
  `4bbe916cc138e1a459b4f12c1a19f820cfbf170e14dabbdc6a69f3df9959d3eb`.
- The raw body initializes FPSCR to zero, clears CONTROL.FPCA, sets PSP from argument 2,
  enables interrupts, clears BASEPRI, executes ISB, and calls the entry trampoline with the
  entry function and three zero arguments. Its direct caller at `0x13ad0` constructs a thread,
  marks it ready, and at `0x13b82` passes `r0=thread`, `r1=the returned initial stack pointer`,
  and `r2=entry` to `0x0c128`. The direct call-and-argument setup bytes
  `[0x13b72, 0x13b86)` hash to
  `22141ab3b8b3ca5d2965775571e24d1cf5b8cac5fecace893946f7c4e2596f20`.
- In pinned v2.7.0, `arch/arm/core/aarch32/thread.c` (`arch_switch_to_main_thread` lines 511–583;
  `z_arm_prepare_switch_to_main` lines 495–509) has the same three-argument ABI and core sequence:
  prepare FPSCR/CONTROL when FPU-sharing is configured, set the current thread, set PSP, enable
  interrupts, clear BASEPRI, ISB, then call `z_thread_entry(_main, 0, 0, 0)`. The file SHA-256 is
  `52422dca31cc58464c5df03a3b7bf6bb11e480e14b5f65875a6873d9a128c4fe`.
- In pinned v3.2.0, the corresponding lines are 530–604 and 506–528; the file SHA-256 is
  `0d0f0ecd7923658fd00e555b8dfbb1639dbafee068ec48319d7da4625b00fe1e`. Both are comparison
  references, not proof of the firmware's exact Zephyr revision.
- Unresolved: the firmware additionally loads `thread+0x84` and stores it to global
  `0x20007588`; that store is not explained by the checked upstream routine or by a verified
  field/use mapping. After the trampoline returns, the target clears a thread byte, writes
  priority `0x10`, returns, and the caller proceeds to `SVC #24`; this differs from the pinned
  routine's `CODE_UNREACHABLE` after the noreturn thread-entry call. The raw tail writes `0x10` to
  address `0xe000ed10`; the exact relationship of the trampoline, cleanup, and global stack-pointer
  store remains unproven. `arch_user_mode_enter`
  is not a fit: it has a four-argument user-entry ABI and different behavior in both pinned tags.

Until those extra effects are reconciled, retain the `FUN_` identifier. Do not infer an exact
firmware Zephyr version from this comparison.
